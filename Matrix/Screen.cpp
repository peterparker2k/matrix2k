// Screen.cpp: Implementierung der Klasse CScreen.
//
//////////////////////////////////////////////////////////////////////

//#include "screensave.h"
#include "Bob.h"
#include <climits>
#include <algorithm>
#include <string.h>
#include "Screen.h"
#include "../ScreensaverApp.h"


//////////////////////////////////////////////////////////////////////
// Konstruktion/Destruktion
//////////////////////////////////////////////////////////////////////
//int CScreen::m_iPrintManagerCount=0;

CScreen::CScreen(int xw, int yh)
{
	Height	=	yh;
	Width	=	xw;
	int Mem	=	Width*Height;
	m_ptrMemory = new int[Mem];
	m_ptrShown  = new int[Mem];
	for (int i=0;i<Mem;i++) m_ptrShown[i]=-1;	// force full first paint
	m_backDC=NULL; m_backBmp=NULL; m_backOld=NULL;
	m_backBits=NULL; m_fontBits=NULL; m_fontW=m_fontH=0;
	m_iCursor_X=m_iCursor_Y=-1;
	SetCrypto(false);				//Wenn Crypto , dann erzeugt V/Print nur seltsame Zeichen auf dem Screen..
	Clear();
	UpdateArea= new RECT();
	UpdateArea->left=0;
	UpdateArea->top=0;
	UpdateArea->right=Width;
	UpdateArea->bottom=Height;

}

CScreen::~CScreen()
{
	delete[] m_ptrMemory;
	delete[] m_ptrShown;
	delete[] m_fontBits;
	if (m_backDC){ SelectObject(m_backDC,m_backOld); DeleteObject(m_backBmp); DeleteDC(m_backDC); }
	Width=0;
	Height=0;
}


void CScreen::Clear()
{
	int* laufpointer=m_ptrMemory;
	*laufpointer=0;
	for (int x=0; x<Width;x++)
		for (int y=0;y<Height;y++)
			*laufpointer++=Translate((int)(' '));
}

/* Transform the different Monitors into CScreen Space
    This avoids heavy draw outside any screen
    if screensizes are not equal or not aligned
*/
void CScreen::transformMultiScreen(){
    RECT maxDimensions;
    maxDimensions.left = maxDimensions.top = INT_MAX;
    maxDimensions.right = maxDimensions.bottom = 0;
    for(auto minfo:ScreensaverApp::getDisplays()){
        RECT tmp = RECT(minfo->rcMonitor);
        tmp.bottom+=tmp.top;		// convert from x/y, w,h to x1/y1, x2/y2
        tmp.right+=tmp.left;
        if (tmp.left<maxDimensions.left)
            maxDimensions.left=tmp.left;
        if (tmp.top<maxDimensions.top)
            maxDimensions.top=tmp.top;
        if (tmp.right>maxDimensions.right)
            maxDimensions.right=tmp.right;
        if (tmp.bottom>maxDimensions.bottom)
            maxDimensions.bottom=tmp.bottom;
    }
    for(auto minfo:ScreensaverApp::getDisplays()){
        RECT* charArea = new RECT();
        RECT tmp = RECT(minfo->rcMonitor);
        if (CRegistry::MatrixShow[REGISTRY_VIRTUAL]){
            charArea->left = (tmp.left - maxDimensions.left)/CHARWIDTH;
            charArea->top = (tmp.top - maxDimensions.top)/CHARHEIGHT;
        }else{
            charArea->left = 0;
            charArea->top = 0;
        }
        charArea->right = tmp.right/CHARWIDTH + charArea->left;
        charArea->bottom =tmp.bottom/CHARHEIGHT + charArea->top;
        monitor_dimensions.push_back(charArea);
    }
}
RECT CScreen::clipRectangle(RECT src, RECT clip){
    RECT retval = src;
    retval.left = std::max(src.left, clip.left);
    retval.top = std::max(src.top, clip.top);
    retval.right = std::min(src.right, clip.right);
    retval.bottom = std::min(src.bottom, clip.bottom);
    return retval;
}

void inline  CScreen::SetChar(int x, int y, int wert, int intensity)
{
	wert=Translate(wert);
	if (intensity<4)
		wert+=intensity;
	else
		wert+=rand()%4;

	if (IsVisible(x,y))
		m_ptrMemory[x + y*Width] = wert;
}

void CScreen::Scroll(int Line)
{
	int Offset=Line*Width;
	int Size=(Height-Line)*Width;
	for (int y=Line;y<Height-1; y++){
		int RowOffset=y*Width;
		for (int x=0;x<Width;x++)
			m_ptrMemory[x + RowOffset]=m_ptrMemory[x + (RowOffset+Width)];
	}
}

// Converts the sprite sheet to a plain 32bpp array once and creates the
// off-screen buffer. Glyphs are then copied with memcpy instead of one GDI
// BitBlt per character onto the screen (which was ~21000 calls/frame at 4K).
bool CScreen::initRenderer(HWND wnd, HDC spriteDC)
{
	HBITMAP spr=(HBITMAP)GetCurrentObject(spriteDC, OBJ_BITMAP);
	BITMAP bm;
	if (!spr || !GetObject(spr,sizeof(bm),&bm)) return false;
	m_fontW=bm.bmWidth; m_fontH=bm.bmHeight;

	BITMAPINFO bi; ZeroMemory(&bi,sizeof(bi));
	bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
	bi.bmiHeader.biWidth=m_fontW;
	bi.bmiHeader.biHeight=-m_fontH;		// top-down
	bi.bmiHeader.biPlanes=1;
	bi.bmiHeader.biBitCount=32;
	bi.bmiHeader.biCompression=BI_RGB;
	m_fontBits=new DWORD[m_fontW*m_fontH];
	// the bitmap is selected into spriteDC; GetDIBits wants it deselected
	HBITMAP tmp=CreateCompatibleBitmap(spriteDC,1,1);
	HGDIOBJ old=SelectObject(spriteDC,tmp);
	GetDIBits(spriteDC,spr,0,m_fontH,m_fontBits,&bi,DIB_RGB_COLORS);
	SelectObject(spriteDC,old);
	DeleteObject(tmp);

	HDC dc=GetDC(wnd);
	bi.bmiHeader.biWidth=Width*CHARWIDTH;
	bi.bmiHeader.biHeight=-(Height*CHARHEIGHT);
	m_backBmp=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,(void**)&m_backBits,NULL,0);
	m_backDC=CreateCompatibleDC(dc);
	ReleaseDC(wnd,dc);
	if (!m_backBmp || !m_backDC) return false;
	m_backOld=SelectObject(m_backDC,m_backBmp);
	return true;
}

inline void CScreen::blitGlyph(int cx, int cy, int sx, int sy)
{
	if (sx<0 || sy<0 || sx+CHARWIDTH>m_fontW || sy+CHARHEIGHT>m_fontH) return;
	const int stride=Width*CHARWIDTH;
	DWORD* dst=m_backBits + (cy*CHARHEIGHT)*stride + cx*CHARWIDTH;
	const DWORD* src=m_fontBits + sy*m_fontW + sx;
	for (int r=0;r<CHARHEIGHT;r++){
		memcpy(dst,src,CHARWIDTH*sizeof(DWORD));
		dst+=stride; src+=m_fontW;
	}
}

void CScreen::ShowScreen(CBob* Letter, CBob* Cursor, int screen_index)
{
	if (!m_backDC && !initRenderer(Letter->destination, Letter->sourceDC))
		return;

	std::vector<RECT*> toShow;
	if (screen_index<0){
		toShow = monitor_dimensions;
	}else {
		toShow.push_back(monitor_dimensions[screen_index]);
	}

	HDC dc=GetDC(Letter->destination);
	for(auto mon_rect:toShow){
		RECT r = clipRectangle(*UpdateArea, *mon_rect);
		r.right=std::min<LONG>(r.right,Width);
		r.bottom=std::min<LONG>(r.bottom,Height);
		if (r.left>=r.right || r.top>=r.bottom) continue;

		// bounding box of changed cells
		int dl=INT_MAX, dt=INT_MAX, dr=-1, db=-1;
		for (int i=r.top; i<r.bottom; i++){
			int* mem  = m_ptrMemory + i*Width;
			int* shown= m_ptrShown  + i*Width;
			for (int a=r.left; a<r.right; a++){
				int character=mem[a];
				bool isCursor=(m_iCursor_X==a && m_iCursor_Y==i);
				// the cursor animates, so its cell is always redrawn
				int key = isCursor ? (int)(0x40000000 | Cursor->ActualFrame) : character;
				if (shown[a]==key) continue;
				shown[a]=key;
				if (isCursor){
					blitGlyph(a,i,Cursor->BobRect.left,Cursor->BobRect.top);
				}else{
					int xpos=((character>>2)%40)*CHARWIDTH;
					int ypos=((character & 0x03)*3 + (character/160))*CHARHEIGHT;
					blitGlyph(a,i,xpos,ypos);
				}
				if (a<dl) dl=a; if (a>dr) dr=a;
				if (i<dt) dt=i; if (i>db) db=i;
			}
		}
		if (dr<0) continue;		// nothing changed on this monitor
		GdiFlush();
		BitBlt(dc, dl*CHARWIDTH, dt*CHARHEIGHT,
		       (dr-dl+1)*CHARWIDTH, (db-dt+1)*CHARHEIGHT,
		       m_backDC, dl*CHARWIDTH, dt*CHARHEIGHT, SRCCOPY);
	}
	ReleaseDC(Letter->destination, dc);
}

int CScreen::Translate(int Zeichen)
{
	int		Returnwert;
	char TranslationMap[]=" ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-+*/.,;:<> $_§'!%[]{}()@#~|&";
	int translation=0;
	char TransByte=(char)(Zeichen);
	while (TranslationMap[translation]!=0)	//Texte werden normal ausgegeben
	{
		if (TranslationMap[translation]==TransByte) break;
		translation++;
	}
	if (m_bolCryptic)
		while (translation>0)
			translation-=25;	//Texte werden verschluesselt!
	Returnwert=(translation+25)<<2;
	return (Returnwert);
}

void CScreen::Print(int x, int y, std::string  str, int intensity)
{
	if (IsVisible(x,y))
	{
		int index=0;
		while ((str[index]!=0) && (x<Width))
		{
			SetChar(x++,y,(int)(str[index++]), intensity);
		}
	}
	m_iCursor_X=x;
	m_iCursor_Y=y;
}
void CScreen::VPrint(int x, int y, std::string  str, int intensity)
{
	if (IsVisible(x,y))
	{
		int index=0;
		while ((str[index]!=0) && (y<Height))
		{
			SetChar(x,y++,(int)(str[index++]), intensity);
		}
		m_iCursor_X=x;
		m_iCursor_Y=y;
	}
}
void CScreen::PrintLen(int x, int y, std::string  str,int Len, int intensity)
{
	int count=0;
	if (Len>0)
	{
		int index=0;
		while ((count<Len) && (x<Width)  && (str[index]!=0))
		{
			if (intensity==-1)
			{
				SetChar(x,y,(int)(str[index++]), GetIntensity(x,y));
				x++;
			}
			else
				SetChar(x++,y,(int)(str[index++]), intensity);
			count++;
		}
		m_iCursor_X=x;
		m_iCursor_Y=y;
	}
}

bool CScreen::SetCrypto(bool newCrypto)
{
	bool oldcrypto;
	oldcrypto=m_bolCryptic;
	m_bolCryptic=newCrypto;
return (oldcrypto);
}

int CScreen::GetHeight()
{
return (Height);
}

int CScreen::GetWidth()
{
return (Width);
}

void CScreen::SetIntensity(int x, int y, int hell)
{
	if (IsVisible(x,y))
	{
		int wert=0;
		if (hell<4 && hell>=0)
		{
			wert= m_ptrMemory[x + y*Width] & 0xFFFC;
			wert+=hell;
			m_ptrMemory[x + y*Width]=wert;
		}
	}
}
int CScreen::GetIntensity(int x, int y)
{
	int retVal=0;
	if (IsVisible(x,y))
		retVal= m_ptrMemory[x + y*Width] & 0x0003;
	return retVal;
}

int CScreen::GetChar(int x, int y)
{
	return m_ptrMemory[x + y*Width];
}

bool CScreen::IsVisible(int x, int y)
{
	bool Vis=false;
	if ((x>=0) && (x<Width) && (y>=0) && (y<Height))
		Vis=true;
	return Vis;
}

void CScreen::AddChar(int x, int y, int wert)
{
	if (IsVisible(x,y))
	{
		m_ptrMemory[x + y*Width]+=wert;
		m_ptrMemory[x + y*Width]=m_ptrMemory[x + y*Width] %25;
	}
}


