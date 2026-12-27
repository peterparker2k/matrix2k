// Screen.cpp: Implementierung der Klasse CScreen.
//
//////////////////////////////////////////////////////////////////////

//#include "screensave.h"
#include "Colours.h"
#include <climits>
#include <algorithm>
#include <math.h>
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
	SetRectEmpty(&m_flareArea);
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
			*laufpointer++=Translate((int)(' ')) | INTENSITY_TO_LEVEL(0);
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
	if (intensity<0 || intensity>=4)
		intensity=rand()%4;
	wert|=INTENSITY_TO_LEVEL(intensity);

	if (IsVisible(x,y))
		m_ptrMemory[x + y*Width] = wert;
}

void CScreen::Scroll(int Line)
{
	for (int y=Line;y<Height-1; y++){
		int RowOffset=y*Width;
		for (int x=0;x<Width;x++)
			m_ptrMemory[x + RowOffset]=m_ptrMemory[x + (RowOffset+Width)];
	}
}

// Original colour gradient "our green": index 0..31 = brightness 0..255.
// Measured from the four colour blocks of the old Sprtdata.bmp.
static const unsigned char s_green[32][3]={	// R,G,B
	{0,0,0},	{4,7,6},	{7,13,10},	{10,18,12},
	{13,24,16},	{14,31,19},	{9,47,14},	{7,56,14},
	{3,67,14},	{3,67,18},	{2,76,21},	{2,84,19},
	{2,92,20},	{1,99,18},	{2,102,24},	{2,109,21},

	{2,117,24},	{0,130,15},	{0,138,11},	{0,145,2},
	{0,152,0},	{0,163,0},	{0,173,0},	{0,184,0},
	{0,192,0},	{0,200,0},	{0,206,0},	{0,214,0},
	{0,222,0},	{0,231,0},	{0,242,0},	{0,254,0}
};
static unsigned char s_gradient[32][3];		// gradient in use, filled by SetColour
static float s_flare[3];					// colour of the flare ends

void CScreen::SetColour(COLORREF colour)
{
	int rgb[3]={ GetRValue(colour), GetGValue(colour), GetBValue(colour) };
	int top=std::max(rgb[0],std::max(rgb[1],rgb[2]));
	if (top==0) rgb[0]=rgb[1]=rgb[2]=top=1;		// black makes no sense: take white
	bool green= colour==COLOUR_GREEN;
	for (int c=0;c<3;c++){
		// a dark colour is brought to full brightness, its tone stays
		for (int t=0;t<32;t++)
			s_gradient[t][c]= green ? s_green[t][c] : (unsigned char)(s_green[t][1]*rgb[c]/top);
		s_flare[c]=rgb[c]/(float)top;
	}
	if (green) s_flare[2]=0.42f;				// bluish ends, like the old flare bars
}

// brightness (0..255) of a fully lit glyph pixel per level: even steps of 16
// from almost black up, so the dark half of the Faces picture gets as many
// steps as the bright half. 128, 149, 198 and 254 are the four old colours.
static const int s_levelPeak[LEVELS]={ 16, 32, 48, 64, 80, 96, 112, 128,
                                       149, 160, 176, 198, 208, 224, 240, 254 };

// The brightest level fades to white: most in the core of a character, not
// at its soft edges. That gives the glowing characters of the film.
#define GLOW_WHITE	0.6f

DWORD CScreen::LevelColour(int level, int grey)
{
	int t=(grey*s_levelPeak[level]*31 + 15*255/2)/(15*255);	// 0..31
	const unsigned char* c=s_gradient[t];
	if (level<LEVELS-1)
		return (c[0]<<16)|(c[1]<<8)|c[2];
	float white=GLOW_WHITE*grey/15.0f;
	int rgb[3];
	for (int i=0;i<3;i++)
		rgb[i]=(int)(c[i]+(255-c[i])*white+0.5f);
	return (rgb[0]<<16)|(rgb[1]<<8)|rgb[2];
}

// Reads the 16-grey glyph area of sprites.bmp once, generates LEVELS coloured
// glyph sets from the gradient and creates the off-screen buffer.
// Glyphs are then copied with memcpy instead of one GDI BitBlt per character.
bool CScreen::initRenderer(HWND wnd, HDC spriteDC)
{
	HBITMAP spr=(HBITMAP)GetCurrentObject(spriteDC, OBJ_BITMAP);
	BITMAP bm;
	if (!spr || !GetObject(spr,sizeof(bm),&bm)) return false;
	if (bm.bmWidth<FONT_W || bm.bmHeight<FONT_H) return false;

	BITMAPINFO bi; ZeroMemory(&bi,sizeof(bi));
	bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
	bi.bmiHeader.biWidth=bm.bmWidth;
	bi.bmiHeader.biHeight=-bm.bmHeight;		// top-down
	bi.bmiHeader.biPlanes=1;
	bi.bmiHeader.biBitCount=32;
	bi.bmiHeader.biCompression=BI_RGB;
	DWORD* grey=new DWORD[bm.bmWidth*bm.bmHeight];
	// the bitmap is selected into spriteDC; GetDIBits wants it deselected
	HBITMAP tmp=CreateCompatibleBitmap(spriteDC,1,1);
	HGDIOBJ old=SelectObject(spriteDC,tmp);
	GetDIBits(spriteDC,spr,0,bm.bmHeight,grey,&bi,DIB_RGB_COLORS);
	SelectObject(spriteDC,old);
	DeleteObject(tmp);

	// generate the levels: grey 0..15 * level peak -> gradient colour
	m_fontW=FONT_W; m_fontH=FONT_H*LEVELS;
	m_fontBits=new DWORD[m_fontW*m_fontH];
	for (int l=0;l<LEVELS;l++){
		DWORD lut[16];
		for (int g=0;g<16;g++)
			lut[g]=LevelColour(l,g);
		DWORD* dst=m_fontBits + l*FONT_H*FONT_W;
		for (int y=0;y<FONT_H;y++){
			const DWORD* src=grey + y*bm.bmWidth;
			for (int x=0;x<FONT_W;x++){
				int g=((src[x]>>8)&0xFF)/17;		// grey palette: 0,17,..,255
				*dst++=lut[g>15?15:g];
			}
		}
	}
	delete[] grey;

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

inline void CScreen::blitGlyph(int cx, int cy, int glyph, int level)
{
	if (glyph<0 || glyph>=FONT_GLYPHS) glyph=0;
	level&=LEVEL_MASK;
	const int sx=(glyph%FONT_COLS)*CHARWIDTH;
	const int sy=level*FONT_H + (glyph/FONT_COLS)*CHARHEIGHT;
	const int stride=Width*CHARWIDTH;
	DWORD* dst=m_backBits + (cy*CHARHEIGHT)*stride + cx*CHARWIDTH;
	const DWORD* src=m_fontBits + sy*m_fontW + sx;
	for (int r=0;r<CHARHEIGHT;r++){
		memcpy(dst,src,CHARWIDTH*sizeof(DWORD));
		dst+=stride; src+=m_fontW;
	}
}

RECT CScreen::flareCells()
{
	RECT all; SetRectEmpty(&all);
	for (size_t n=0;n<m_flares.size();n++){
		const Flare& f=m_flares[n];
		RECT c;
		c.left  =std::max(0,(int)floorf((f.x-f.left)/CHARWIDTH));
		c.right =std::min(Width,(int)floorf((f.x+f.right)/CHARWIDTH)+1);
		c.top   =f.row;
		c.bottom=f.row+1;
		if (f.row>=0 && f.row<Height && c.left<c.right)
			UnionRect(&all,&all,&c);
	}
	return all;
}

// Adds the light of the flares to the freshly drawn glyphs: white in the
// middle, falling off to the chosen colour like the bars of the old sprite sheet. The light
// is weighted by the glyph pixels, so the text itself flares up; only a faint
// glow falls on the black around it.
void CScreen::blendFlares(const RECT& cells)
{
	const int stride=Width*CHARWIDTH;
	for (size_t n=0;n<m_flares.size();n++){
		const Flare& f=m_flares[n];
		if (f.row<cells.top || f.row>=cells.bottom) continue;
		int x0=std::max((int)(f.x-f.left), (int)cells.left*CHARWIDTH);
		int x1=std::min((int)(f.x+f.right),(int)cells.right*CHARWIDTH);
		for (int x=x0;x<x1;x++){
			float d= x<f.x ? (f.x-x)/f.left : (x-f.x)/f.right;	// 0 in the middle .. 1 at the end
			if (d>=1) continue;
			float core=std::max(0.0f,std::min(1.0f,(0.3f-d)/0.1f));	// white part
			float fall=std::min(1.0f,(1-d)/0.75f);
			fall*=fall;
			float white=255*core*f.strength;
			float tint =255*fall*f.strength;
			DWORD* p=m_backBits + f.row*CHARHEIGHT*stride + x;
			for (int y=0;y<CHARHEIGHT;y++, p+=stride){
				int px[3]={ (int)(*p>>16)&0xFF, (int)(*p>>8)&0xFF, (int)*p&0xFF };
				float glow=0.12f*(1-fabsf(2*y-CHARHEIGHT+1.0f)/CHARHEIGHT);
				float text=std::min(1.0f,std::max(px[0],std::max(px[1],px[2]))/128.0f);
				glow=std::min(1.0f-text,glow);			// beside the text, never white
				for (int c=0;c<3;c++){
					float t=tint*s_flare[c];
					px[c]=std::min(255,(int)(px[c]+std::max(white,t)*text+t*glow));
				}
				*p=(px[0]<<16)|(px[1]<<8)|px[2];
			}
		}
	}
}

void CScreen::ShowScreen(HWND wnd, HDC spriteDC, int cursorPhase, int screen_index)
{
	if (!m_backDC && !initRenderer(wnd, spriteDC))
		return;

	std::vector<RECT*> toShow;
	if (screen_index<0){
		toShow = monitor_dimensions;
	}else {
		toShow.push_back(monitor_dimensions[screen_index]);
	}

	// cells under a flare, now or in the last frame, have to be drawn afresh
	RECT lit=flareCells(), again, area;
	UnionRect(&again,&lit,&m_flareArea);
	m_flareArea=lit;
	for (int i=again.top;i<again.bottom;i++)
		for (int a=again.left;a<again.right;a++)
			m_ptrShown[a+i*Width]=-2;
	UnionRect(&area,UpdateArea,&again);

	HDC dc=GetDC(wnd);
	for(auto mon_rect:toShow){
		RECT r = clipRectangle(area, *mon_rect);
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
				int key = isCursor ? (int)(0x40000000 | cursorPhase) : character;
				if (shown[a]==key) continue;
				shown[a]=key;
				if (isCursor){
					// blinking block: pulses through the levels, then the end glyph
					static const int cursorLevel[CURSOR_PHASES]={7,8,11,15,11,8,7,7,7};	// old intensities 0,1,2,3,2,1,0,0,0
					blitGlyph(a,i,cursorPhase<7 ? GLYPH_CURSOR : GLYPH_CURSOR_END,cursorLevel[cursorPhase]);
				}else{
					blitGlyph(a,i,character>>LEVEL_BITS,character&LEVEL_MASK);
				}
				if (a<dl) dl=a;
				if (a>dr) dr=a;
				if (i<dt) dt=i;
				if (i>db) db=i;
			}
		}
		if (dr<0) continue;		// nothing changed on this monitor
		blendFlares(r);
		GdiFlush();
		BitBlt(dc, dl*CHARWIDTH, dt*CHARHEIGHT,
		       (dr-dl+1)*CHARWIDTH, (db-dt+1)*CHARHEIGHT,
		       m_backDC, dl*CHARWIDTH, dt*CHARHEIGHT, SRCCOPY);
	}
	ReleaseDC(wnd, dc);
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
	Returnwert=(translation+25)<<LEVEL_BITS;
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
			wert= m_ptrMemory[x + y*Width] & ~LEVEL_MASK;
			wert|=INTENSITY_TO_LEVEL(hell);
			m_ptrMemory[x + y*Width]=wert;
		}
	}
}
int CScreen::GetIntensity(int x, int y)
{
	int retVal=0;
	if (IsVisible(x,y))
		retVal= LEVEL_TO_INTENSITY(m_ptrMemory[x + y*Width] & LEVEL_MASK);
	return retVal;
}

void CScreen::SetLevel(int x, int y, int level)
{
	if (IsVisible(x,y) && level>=0 && level<LEVELS)
		m_ptrMemory[x + y*Width]=(m_ptrMemory[x + y*Width] & ~LEVEL_MASK) | level;
}
int CScreen::GetLevel(int x, int y)
{
	return IsVisible(x,y) ? (m_ptrMemory[x + y*Width] & LEVEL_MASK) : 0;
}

int CScreen::GetChar(int x, int y)
{
	return m_ptrMemory[x + y*Width];
}

void CScreen::SetCell(int x, int y, int cell)
{
	if (IsVisible(x,y))
		m_ptrMemory[x + y*Width]=cell;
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
		// same result as the old 2-bit encoding: (glyph*4+intensity+wert)%25
		int v=m_ptrMemory[x + y*Width];
		int old=(v>>LEVEL_BITS)*4 + LEVEL_TO_INTENSITY(v & LEVEL_MASK);
		old=(old+wert)%25;
		m_ptrMemory[x + y*Width]=((old>>2)<<LEVEL_BITS) | INTENSITY_TO_LEVEL(old&3);
	}
}


