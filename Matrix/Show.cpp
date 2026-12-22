// Show.cpp: implementation of the Show class.
//
//////////////////////////////////////////////////////////////////////

#include "Show.h"
#include <algorithm>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "../resource.h"

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

int Show::iShowType=0;
int Show::m_iPrintManagerCount=0;
int Show::iWindowIDCounter=0;
int Show::s_facesDoneCount=0;

Show::Show(int w, int h) : CScreen(w,h)
{
	m_ptrLines = new CStringLine[Width];
	for (int x=0; x<Width;x++)
		m_ptrLines[x].SetHeight(Height);
	m_rainRunning=false;
	intPause=iShowType=0;
	ResetPrintManager();
	initMessage();
	iID=iWindowIDCounter++;

	int cells=Width*Height;
	m_faceLevel=new unsigned char[cells];
	m_dither=new float[cells];
	m_pic=NULL;
	m_seg=0; m_segStart=0; m_segDur=0; m_segZoom=false;
	m_camX=m_camY=m_camW=m_camAngle=0;
	m_tiltVx=m_tiltAx=0; m_tiltLast=0;
	m_segPaused=0;
	m_faceGlyph=new unsigned char[cells];
	m_faceShown=new unsigned char[cells];
	m_wipeY=new float[Width];
	m_wipeSpeed=new float[Width];
	m_facesStart=0;
	m_facesClearing=false;
	m_facesDone=false;
	m_tiltLastX=0;
	initFaces();
}

Show::~Show()
{
	delete[] m_ptrLines;
	delete[] m_faceLevel;
	delete[] m_dither;
	delete[] m_pic;
	delete[] m_faceGlyph;
	delete[] m_faceShown;
	delete[] m_wipeY;
	delete[] m_wipeSpeed;
}

void Show::ResetPrintManager()
{
	m_iPrintManagerCount=0;
}

//###################### Show Funktionen ###############################
/*
          HIER SIND DIE MATRIX SHOW FUNCTIONS!!!!

*/

#define RAIN_START_SPREAD	100		// frames (50 ms) over which the first drops enter the screen

void Show::startRain()
{
	if (m_rainRunning)
		return;
	for (int x=0;x<Width;x++)
		m_ptrLines[x].Restart(rand()%RAIN_START_SPREAD);
	m_rainRunning=true;
}

bool Show::ShowTheMatrix(bool timeout)
{
	startRain();
	static int iTimer=-1;
	int y,type;
	SetCrypto(true);

	UpdateArea->left=0;
	UpdateArea->top	=0;
	UpdateArea->right=Width;
	UpdateArea->bottom=Height;

	for (int x=0;x<Width;x++)
	{
		VPrint(x,0,m_ptrLines[x].DisplayString(),0);
		y=2*Height-m_ptrLines[x].GetPosY();

		if (y<=0) continue;		// drop not on screen yet
		type=m_ptrLines[x].GetBlinkType();
		switch(type)
		{
		case 0:
			SetIntensity(x,y-1, 2);
			break;
		case 1:
			SetIntensity(x,y, 2);
			AddChar(x,y,rand()%25);
			break;
		case 2:
			SetIntensity(x,y, 3);
			break;
		case 3:
			SetIntensity(x,y, 3);
			AddChar(x,y,rand()%25);
			break;
		default:
			break;
		}
	}

// wake the glitch
	if (glitch.iTimer==0 && glitch.iSleep!=0 && timeGetTime()>glitch.iSleep)
	{
		glitch.iTimer=-1;
		glitch.iSleep=0;
	}
	//	init the glitch
	if (glitch.iTimer==-1 && glitch.iSleep==0)
	{
		glitch.iTimer=timeGetTime();
		glitch.xc=rand()%Width;
		glitch.yc=rand()%Height;
		glitch.w=10;
		glitch.h=3;
	}

	if (glitch.iSleep==0 && timeGetTime()-glitch.iTimer>10){
		glitch.w*=1.2;
		glitch.h=glitch.w/1.5;
		glitch.iTimer=timeGetTime();
		if (glitch.w>2*Width){
			glitch.iTimer=0;
			glitch.iSleep=timeGetTime()+6000+( (rand()%10000) -5000) ;
		}
	}
	// drawing the glitch....
	if (CRegistry::MatrixShow[REGISTRY_MTX_GLITCH])
	{
		for (int a=0; a<3; a++)
		{
			for (int x=-a;x<glitch.w+a;x++){
				SetIntensity(glitch.xc-glitch.w/2+x,glitch.yc-glitch.h/2-a,3-a);
				SetIntensity(glitch.xc-glitch.w/2+x,glitch.yc+glitch.h/2+a,3-a);
			}
			for (int x=-a;x<glitch.h+a;x++){
				SetIntensity(glitch.xc-glitch.w/2-a,glitch.yc-glitch.h/2+x,3-a);
				SetIntensity(glitch.xc+glitch.w/2+a,glitch.yc-glitch.h/2+x,3-a);
			}
		}
		for (int a=1; a<3; a++)
		{
			for (int x=a;x<glitch.w-a;x++){
				SetIntensity(glitch.xc-glitch.w/2+x,glitch.yc-glitch.h/2+a,3-a);
				SetIntensity(glitch.xc-glitch.w/2+x,glitch.yc+glitch.h/2-a,3-a);
			}
			for (int x=a;x<glitch.h-a;x++){
				SetIntensity(glitch.xc-glitch.w/2+a,glitch.yc-glitch.h/2+x,3-a);
				SetIntensity(glitch.xc+glitch.w/2-a,glitch.yc-glitch.h/2+x,3-a);
			}
		}
	}
	Print (-1,-1,"");
	if (timeout){
		if (iTimer==-1)
			iTimer=timeGetTime();
		if (timeGetTime()-iTimer>12000)
		{
			iTimer=-1;
			Print(0,0,"");
			return true;
		} else
			return false;
	}else{
		iTimer=-1;
		return false;
	}
	SetCrypto(false);
}

bool Show::ShowPhone()
{
# define MESSAGENUM 4
	int		absLen,len[MESSAGENUM],tempLen;
	int	numberPos[11]={8,10,12,16,18,20,24,26,28,30,32};

	static bool DialOn=false;	//flag for SOUNDFX
	static bool SearchOn=false;		//flag for SOUNDFX
	static int foundNumber=0;		// Number of found digits..

	static int iTimer=-1;

	std::string	Message1=	"Call trans opt:";
	std::string	Message2=	"> received.";
	std::string	Message3=	"02-19-98  13:24:18  REC:Log";
	std::string	Message4=	"> Searching...";
	std::string	Message5=	"Found:  X X X   X X X   X X X X   ";
	std::string	Message6=	"Found:  3 5 2   5 5 5   0 6 9 0   ";
	std::string	NumString=  " Num:.. 0 0 0   0 0 0   0 0 0 0   ";
	std::string	strNumber=  "                                  ";
	std::string*	Field [MESSAGENUM]={&Message1, &Message2, &Message3, &Message4};


	if (CRegistry::MatrixShow[REGISTRY_ACT_TIME])
		Message3=getActualTimeString();

	unsigned int	matchTimer[]={1700,2600,3400,3900,4600,5600,6800,7400,8000,8500};

	// Falls der String kürzer als 10 ist, alle ausgaben kürzen..
	int SearchReady=strlen(CRegistry::TelNo);
	Message5[numberPos[SearchReady]]='\0';
	NumString[numberPos[SearchReady]]='\0';
	Message6[numberPos[SearchReady]]='\0';

	// Erstmal den Registry String in die Message6 kopieren...
	for (int x=0;x<SearchReady;x++)
	{
		Message6[numberPos[x]]=CRegistry::TelNo[x];
	}

	if (iShowType==iOldType)
	{
		UpdateArea->left=0;
		UpdateArea->top	=0;
		UpdateArea->right=34;
		UpdateArea->bottom=Height;
	}

	if (foundNumber!=SearchReady)
	{
		SetCrypto(false);
		absLen=m_iPrintManagerCount;		// Anzahl der Zeichen die ausgegeben werden..
		for (int a=0; a<MESSAGENUM ; a++)
		{
			tempLen=Field[a]->length();
			if (absLen>tempLen)
			{
				len[a]=tempLen;
				absLen-=tempLen;
			}
			else
			{
				len[a]=absLen;
				absLen=0;
			}
			PrintLen(0,a,*Field[a],len[a],0);
		}
		if (len[MESSAGENUM-1]==tempLen)	//Wenn alle Strings gedruckt worden sind.....
		{
			if (iTimer==-1)
				iTimer=timeGetTime();
			if (!SearchOn) {
				PlaySound(NULL, GetModuleHandle(NULL) ,SND_RESOURCE | SND_ASYNC);
				if (CRegistry::MatrixShow[REGISTRY_SFX])
					PlaySound(MAKEINTRESOURCE (ID_SOUND_SEARCH), GetModuleHandle(NULL) ,SND_RESOURCE | SND_ASYNC | SND_LOOP);
				SearchOn=true;
			}
			Scroll(MESSAGENUM+1);
			Print(0, Height-1,NumString,1);
			Print(0,4,Message5,1);

			for (int a=0; a<1000;a++)			//Number racing Glitter FX
			{
				SetIntensity(rand()%20+numberPos[foundNumber], rand()%(Height-5)+6,rand()%4);
			}

			for (int a=0;a<SearchReady;a++)
			{
				if (a<foundNumber)
					strNumber[0]=Message6[numberPos[a]];
				else
					strNumber[0]=((rand()%10)+'0');

				PrintLen(numberPos[a], Height-1,strNumber,1,1);
			}

			for (int a=0;a<foundNumber;a++)
			{
				strNumber[0]=Message6[numberPos[a]];
				for (int b=5;b<Height;b++)
					PrintLen(numberPos[a], b,strNumber,1,1);
			}

			if (iID==0)
			{
				if (timeGetTime()-iTimer > matchTimer[foundNumber])
				{
					strNumber[0]=Message6[numberPos[foundNumber]];
					for (int a=5;a<Height;a++)
						PrintLen(numberPos[foundNumber], a,strNumber,1,1);

					foundNumber++;
					if (foundNumber>SearchReady) foundNumber=SearchReady;

					PlaySound(NULL, GetModuleHandle(NULL) ,SND_RESOURCE | SND_ASYNC);
					if (CRegistry::MatrixShow[REGISTRY_SFX])
						PlaySound(MAKEINTRESOURCE (ID_SOUND_FIND), GetModuleHandle(NULL) ,SND_RESOURCE | SND_ASYNC);
					SearchOn=false;
				}
			}
			PrintLen(0,4,Message6,numberPos[foundNumber],2);
		} else {
			if (!DialOn) {
				PlaySound(NULL, GetModuleHandle(NULL) ,SND_RESOURCE | SND_ASYNC);
				if (CRegistry::MatrixShow[REGISTRY_SFX])
					PlaySound(MAKEINTRESOURCE (ID_SOUND_DIAL), GetModuleHandle(NULL) ,SND_RESOURCE | SND_ASYNC);
				DialOn=true;
			}
		}
		SetIntensity(0,1,3);
		SetIntensity(0,3,3);
		if (iID==0)
			m_iPrintManagerCount++;
	}

	if (foundNumber==SearchReady)
	{
		DialOn=false;
		SearchOn=false;
		iTimer=-1;
		foundNumber=0;
		Clear();
		ResetPrintManager();
		return true;
	}else return false;
}

void Show::initMessage()		//Registry Text vorbereiten: \r\n entfernen und durch \0 erstezen und in ein Array packen...
{
	std::string NewMessage;
	int tempLen=strlen(CRegistry::getMessage())+1;
	int index=0;

	if (tempLen<=0)
		MessageRows=-1;
	else
	{
		int index=0;	// remember start of next Line..
		for (int a=0; a<tempLen; a++)	// replace all \r\n  to \0 and pack it in std::string
		{
			if (CRegistry::Message[a]=='\n' || CRegistry::Message[a]=='\0')
			{
				bool blnCR=false;
				if (a>0)
					blnCR=(CRegistry::Message[a-1]=='\r');
				if (blnCR)
					a--;

				char cRemember=CRegistry::Message[a];
				CRegistry::Message[a]='\0';
				std::string tmp="";
				tmp.append(CRegistry::Message+index);
				if (tmp.length()>0)
					MessageText.push_back(tmp);

				CRegistry::Message[a]=cRemember;

				if (blnCR)
					a++;

				index=a+1;
			}
		}
	}
	MessageRows=MessageText.size();
	EmptyLine=new char[Width];		//Leerzeile erzeugen, die über den ganzen Screen reicht...
	for (int a=0;a<Width; a++)
		EmptyLine[a]=' ';
}

bool Show::ShowMessage()
{
	int	  absLen,tempLen,len;
	static long iTimer=-1;

	int	matchTimer[]={450,120,200,35,950,30,180,400,20,350};
// use this line for rapid typing..
//	int	matchTimer[]={45,12,20,35,90,30,18,40,20,35};

	if (iShowType==iOldType)
	{
		UpdateArea->left=0;
		UpdateArea->top	=0;
		UpdateArea->right=Width;
		UpdateArea->bottom=7;
	}

	if (m_iPrintManagerCount==0 && iTimer==-1)
		iTimer=timeGetTime();

	SetCrypto(false);
	absLen=m_iPrintManagerCount;
	Print(0,0,EmptyLine,0);
	for (int a=0; a<MessageRows; a++)
	{
		tempLen=MessageText[a].length();
		if (absLen>tempLen)
		{
			len=0;
			absLen-=tempLen;
		}
		else
		{
			// the last row will be printed at all
			if ((absLen>0) &&
				(iID==0) &&
				(intPause!=3000) &&
				(a==MessageRows-1) &&
				(CRegistry::MatrixShow[REGISTRY_MSG_CUSTOM]==false))
			{
				intPause=3000;// 3 sec pause for playing sample ...
				len=MessageText[a].length()-1;
				iTimer=timeGetTime();
				m_iPrintManagerCount+=len;
				if (CRegistry::MatrixShow[REGISTRY_SFX])
					PlaySound(MAKEINTRESOURCE (ID_SOUND_KNOCK), GetModuleHandle(NULL) ,SND_RESOURCE | SND_ASYNC);

			} else
			{
				if (intPause==-1)
				{
					intPause=matchTimer[m_iPrintManagerCount%10];
					iTimer=timeGetTime();
				}
				len=absLen;
				absLen=0;
			}
			PrintLen(0,0,MessageText[a],len,0);
		}
	}
	if (iID==0){	// only the first window controls the keyboard input..
		if ((int)(timeGetTime()-iTimer)>intPause)
		{
			m_iPrintManagerCount++;

			if (CRegistry::MatrixShow[REGISTRY_SFX])
				PlaySound(MAKEINTRESOURCE (ID_SOUND_FIND), GetModuleHandle(NULL) ,SND_RESOURCE | SND_ASYNC);
			intPause=-1;
		}
	}

	tempLen=0;
	for (int  a=0; a<MessageRows ; a++)
		tempLen+=MessageText[a].length();

	if (m_iPrintManagerCount > tempLen && iID==0)
	{
		Clear();
		ResetPrintManager();
		Print(0,0," ");
		iTimer=-1;
		return true;
	}else
		return false;
}

bool Show::ShowTitle(bool fullscreen)	//Fullscreen means without matrix in Background...
{
# define MESSAGENUM3 6
	std::string	Message1="T h e  M a t r i x  -  R e l o a d e d#";
	std::string	Message2="Multi-Monitor Screensaver 2003-2020";
	std::string	Message3="Movies by the Wachowski Brothers";
	std::string	Message4="Send Comments to:";
	std::string	Message5="burning_Thornbush@yahoo.com";
	std::string	Message6="https://github.com/peterparker2k/matrix2k";
	std::string	ClearMsg="                                          ";
	int		absLen,len,tempLen;

	static bool SoundStarted=false;		// flag for Sound FX

	std::string*	Field [MESSAGENUM3]={&Message1, &Message2, &Message3, &Message4, &Message5, &Message6};

	if (fullscreen)
	{
		UpdateArea->left=0;
		UpdateArea->top	=Height/2-2;
		UpdateArea->right=Width;
		UpdateArea->bottom=Height/2+3;
	} else {
		UpdateArea->left=0;
		UpdateArea->top	=0;
		UpdateArea->right=Width;
		UpdateArea->bottom=Height;
	}

	if (fullscreen && !SoundStarted)
	{
		if (CRegistry::MatrixShow[REGISTRY_SFX])
		{
			PlaySound(NULL, GetModuleHandle(NULL) ,SND_RESOURCE | SND_ASYNC);
			PlaySound(MAKEINTRESOURCE (ID_SOUND_TITLE), GetModuleHandle(NULL) ,SND_RESOURCE | SND_ASYNC);
			SoundStarted=true;
		}
	}

	absLen=m_iPrintManagerCount;
	Print((Width-ClearMsg.length())/2,Height/2,ClearMsg,0);
	for (int a=0; a<MESSAGENUM3 ; a++)
	{
		tempLen=Field[a]->length();
		if (absLen>tempLen)
		{
			len=0;
			absLen-=tempLen;
		}
		else
		{
			if ((tempLen==absLen) && (intPause==-1)) // Wenn ende der Pause und Ende der MessageZeile
				intPause=30;
			len=absLen;
			SetCrypto(false);

			PrintLen((Width-Field[a]->length())/2 ,Height/2 ,*Field[a] ,len,0);

			if (len!=tempLen)	//Flash Malen...
			{
				int charHell=15;
				for (int ch=len;ch>=1;ch--)
				{
					SetIntensity((Width-Field[a]->length())/2+ch ,Height/2 ,charHell/4);
					if (charHell>0) charHell--;
				}
			}

			if (tempLen==absLen)	//In der Pause...
			{
				int HellWert=0;
//				if (intPause>15)
					HellWert= (intPause<15) ? (intPause)/5 : 3-((intPause-15)/5);
				PrintLen((Width-Field[a]->length())/2 ,Height/2 ,*Field[a] ,len ,HellWert);
			}
			absLen=0;
			SetCrypto(true);
		}
	}

	if ((intPause--)<1) //Ende der Pause erreicht...?
	{
		if (iID==0)
			m_iPrintManagerCount++;
		intPause=-1;
	}

	tempLen=0;
	for (int a=0;a<MESSAGENUM3; a++)
		tempLen+=Field[a]->length();

	if (m_iPrintManagerCount>tempLen)
	{
		SoundStarted=false;
		Print(0,0," ");
		ResetPrintManager();
		return true;
	}else return false;
}


//###################### Faces Show ###############################
// The picture from sprites.bmp, fitted whole onto the screen, made of Matrix
// glyphs in the generated brightness levels. The rain reveals it, keeps falling
// over it, and after FACES_DURATION a last rain clears the screen top down.

#define FACES_DURATION	90000	// ms until the clearing rain starts
#define WIPE_TRAIL		4		// bright cells behind a clearing drop
#define FACES_FADEIN	15000	// ms for the picture to fade in under the rain

#define CAM_SPEED		0.15f	// path length units (view widths) per second
#define CAM_HOLD		1500	// ms pause on each point
#define CAM_TILT_MAX	8.0f	// degrees
#define CAM_TILT_GAIN	40.0f	// degrees per (view widths / s^2) of sideways acceleration
#define PI_F			3.14159265f

// Reads the picture, stretches its contrast and parses the camera points.
void Show::initFaces()
{
	int cells=Width*Height;
	memset(m_faceLevel,0,cells);
	for (int i=0;i<cells;i++) m_faceGlyph[i]=(unsigned char)(rand()%MATRIX_GLYPHS);

	HBITMAP bmp=(HBITMAP)LoadImage(GetModuleHandle(NULL),MAKEINTRESOURCE(IDB_SPRITES),IMAGE_BITMAP,0,0,LR_CREATEDIBSECTION);
	if (!bmp) return;
	BITMAP bm; GetObject(bmp,sizeof(bm),&bm);
	if (bm.bmHeight<PICTURE_Y+PICTURE_H || bm.bmWidth<PICTURE_W){ DeleteObject(bmp); return; }
	BITMAPINFO bi; ZeroMemory(&bi,sizeof(bi));
	bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
	bi.bmiHeader.biWidth=bm.bmWidth;
	bi.bmiHeader.biHeight=-bm.bmHeight;	// top-down
	bi.bmiHeader.biPlanes=1;
	bi.bmiHeader.biBitCount=32;
	bi.bmiHeader.biCompression=BI_RGB;
	DWORD* pix=new DWORD[bm.bmWidth*bm.bmHeight];
	HDC dc=GetDC(NULL);
	GetDIBits(dc,bmp,0,bm.bmHeight,pix,&bi,DIB_RGB_COLORS);
	ReleaseDC(NULL,dc);
	DeleteObject(bmp);

	// grey 0..15, stretched between the 1% and 99% brightness
	int hist[16]={0};
	m_pic=new float[PICTURE_W*PICTURE_H];
	for (int y=0;y<PICTURE_H;y++)
		for (int x=0;x<PICTURE_W;x++){
			int g=((pix[(y+PICTURE_Y)*bm.bmWidth+x]>>8)&0xFF)/17;
			if (g>15) g=15;
			m_pic[y*PICTURE_W+x]=(float)g; hist[g]++;
		}
	delete[] pix;
	int total=PICTURE_W*PICTURE_H, acc=0, lo=0, hi=15;
	for (int g=0;g<16;g++){ acc+=hist[g]; if (acc<total/100) lo=g+1; }
	acc=0;
	for (int g=15;g>=0;g--){ acc+=hist[g]; if (acc<total/100) hi=g-1; }
	if (hi<=lo){ lo=0; hi=15; }
	for (int i=0;i<total;i++){
		float v=(m_pic[i]-lo)/(hi-lo);
		m_pic[i]= v<0?0:(v>1?1:v);
	}

	// view widths: a point's circle must stay visible at the screen's aspect
	float aspect=(float)(Width*CHARWIDTH)/(Height*CHARHEIGHT);
	m_wFull=std::max((float)PICTURE_W,PICTURE_H*aspect);
	m_points.clear();
	const char* p=CRegistry::FacePoints.c_str();
	while (*p){
		float x,y,r; int n=0;
		if (sscanf(p,"%f,%f,%f%n",&x,&y,&r,&n)==3 && r>0){
			FacePoint fp; fp.x=x; fp.y=y;
			fp.w= aspect>=1 ? 2*r*aspect : 2*r;
			if (fp.w>m_wFull) fp.w=m_wFull;
			m_points.push_back(fp);
			p+=n;
		}
		while (*p && *p!=';') p++;
		if (*p==';') p++;
	}
	// the route always ends on the whole picture before it starts over
	FacePoint full; full.x=PICTURE_W/2.0f; full.y=PICTURE_H/2.0f; full.w=m_wFull;
	m_points.push_back(full);
	m_seg=0;
	m_camX=m_points[0].x; m_camY=m_points[0].y; m_camW=m_points[0].w;
}

// Sets up the move from m_points[m_seg] to the next point.
// Mixed mode: short hops pan, long ones zoom out and in again.
void Show::startSegment(DWORD now, bool chooseType)
{
	int n=m_points.size();
	const FacePoint& a=m_points[m_seg%n];
	const FacePoint& b=m_points[(m_seg+1)%n];
	float dx=b.x-a.x, dy=b.y-a.y;
	float dist=sqrtf(dx*dx+dy*dy);
	float wAvg=(a.w+b.w)/2;
	float panLen=dist/wAvg + fabsf(logf(b.w/a.w));

	float pZoom=(dist/wAvg-0.4f)/1.0f;			// 0 below 0.4 view widths, 1 above 1.4
	if (chooseType)		// a resumed move keeps its pan/zoom type
		m_segZoom= n>1 && dist>1 && (rand()%1000)/1000.0f < pZoom;

	float len=panLen;
	if (m_segZoom){
		// van Wijk & Nuij smooth zoom-pan; raise rho until it stays inside the picture
		m_zU1=dist;
		for (m_zRho=1.42f; ; m_zRho*=1.2f){
			float rho2=m_zRho*m_zRho;
			float b0=(b.w*b.w-a.w*a.w+rho2*rho2*dist*dist)/(2*a.w*rho2*dist);
			float b1=(b.w*b.w-a.w*a.w-rho2*rho2*dist*dist)/(2*b.w*rho2*dist);
			m_zR0=logf(-b0+sqrtf(b0*b0+1));
			float r1=logf(-b1+sqrtf(b1*b1+1));
			m_zS=(r1-m_zR0)/m_zRho;
			float peak = (m_zR0<0 && m_zR0+m_zRho*m_zS>0) ? a.w*coshf(m_zR0) : std::max(a.w,b.w);
			if (peak<=m_wFull || m_zRho>20) break;
		}
		len=m_zS;
	}
	m_segStart=now;
	m_segDur=CAM_HOLD + len/CAM_SPEED*1000.0f;
}

void Show::updateCamera(DWORD now)
{
	int n=m_points.size();
	if (m_segStart==0){
		startSegment(now, m_segPaused==0);
		m_segStart=now-m_segPaused;		// continue mid-move where the last run stopped
		m_segPaused=0;
	}
	while (now-m_segStart>=m_segDur){
		m_segStart+=(DWORD)m_segDur;
		m_seg=(m_seg+1)%n;
		startSegment(m_segStart);
	}
	const FacePoint& a=m_points[m_seg%n];
	const FacePoint& b=m_points[(m_seg+1)%n];
	float t=now-m_segStart;
	float u=0;
	if (t>CAM_HOLD && m_segDur>CAM_HOLD){
		u=(t-CAM_HOLD)/(m_segDur-CAM_HOLD);
		u=u*u*(3-2*u);					// ease in and out
	}
	if (!m_segZoom){
		m_camX=a.x+(b.x-a.x)*u;
		m_camY=a.y+(b.y-a.y)*u;
		m_camW=a.w*powf(b.w/a.w,u);		// zoom changes evenly on screen
	}else{
		float rho2=m_zRho*m_zRho;
		float sv=u*m_zS;
		float uu=a.w/rho2*coshf(m_zR0)*tanhf(m_zRho*sv+m_zR0) - a.w/rho2*sinhf(m_zR0);
		float f=uu/m_zU1;
		m_camX=a.x+(b.x-a.x)*f;
		m_camY=a.y+(b.y-a.y)*f;
		m_camW=a.w*coshf(m_zR0)/coshf(m_zRho*sv+m_zR0);
		if (u>=1){ m_camX=b.x; m_camY=b.y; m_camW=b.w; }
	}
	if (m_camW>m_wFull) m_camW=m_wFull;

	// tilt: bank into sideways acceleration, measured in view widths (screen space)
	if (m_tiltLast!=0 && now>m_tiltLast){
		float dt=(now-m_tiltLast)/1000.0f;
		float vx=(m_camX-m_tiltLastX)/m_camW/dt;
		float ax=(vx-m_tiltVx)/dt;
		m_tiltVx=vx;
		m_tiltAx+=(ax-m_tiltAx)*0.08f;			// smooth
		float target=-CAM_TILT_GAIN*m_tiltAx;
		if (target> CAM_TILT_MAX) target= CAM_TILT_MAX;
		if (target<-CAM_TILT_MAX) target=-CAM_TILT_MAX;
		m_camAngle+=(target-m_camAngle)*0.1f;
	}
	m_tiltLastX=m_camX;
	m_tiltLast=now;
}

// Samples the picture through the camera onto the character grid
// (bilinear, rotated by the tilt) and dithers it into black + LEVELS levels.
void Show::renderFaces()
{
	if (!m_pic) return;
	float scrW=(float)(Width*CHARWIDTH), scrH=(float)(Height*CHARHEIGHT);
	float k=m_camW/scrW;						// picture px per screen px
	float ang=m_camAngle*PI_F/180.0f;
	float ca=cosf(ang)*k, sa=sinf(ang)*k;
	for (int cy=0;cy<Height;cy++){
		float dy=(cy+0.5f)*CHARHEIGHT-scrH/2;
		for (int cx=0;cx<Width;cx++){
			float dx=(cx+0.5f)*CHARWIDTH-scrW/2;
			float px=m_camX+dx*ca-dy*sa - 0.5f;
			float py=m_camY+dx*sa+dy*ca - 0.5f;
			float v=-1;
			if (px>=0 && py>=0 && px<PICTURE_W-1 && py<PICTURE_H-1){
				int ix=(int)px, iy=(int)py;
				float fx=px-ix, fy=py-iy;
				const float* q=m_pic+iy*PICTURE_W+ix;
				v=(q[0]*(1-fx)+q[1]*fx)*(1-fy) + (q[PICTURE_W]*(1-fx)+q[PICTURE_W+1]*fx)*fy;
				v*=LEVELS;
			}
			m_dither[cy*Width+cx]=v;
		}
	}
	// Floyd-Steinberg, outside the picture stays black
	for (int cy=0;cy<Height;cy++)
		for (int cx=0;cx<Width;cx++){
			int i=cy*Width+cx;
			float want=m_dither[i];
			if (want<0){ m_faceLevel[i]=0; continue; }
			if (want>LEVELS) want=LEVELS;
			int q=(int)(want+0.5f);
			m_faceLevel[i]=(unsigned char)q;
			float err=want-q;
			if (cx+1<Width && m_dither[i+1]>=0)					m_dither[i+1]		+=err*7/16;
			if (cy+1<Height){
				if (cx>0 && m_dither[i+Width-1]>=0)				m_dither[i+Width-1]	+=err*3/16;
				if (m_dither[i+Width]>=0)						m_dither[i+Width]	+=err*5/16;
				if (cx+1<Width && m_dither[i+Width+1]>=0)		m_dither[i+Width+1]	+=err*1/16;
			}
		}
}

// the code rain of one column, as in ShowTheMatrix (without the glitch)
int Show::drawRainColumn(int x)
{
	const char* str=m_ptrLines[x].DisplayString();
	int rows=(int)strlen(str);			// VPrint only redraws this many rows
	if (rows>Height) rows=Height;
	VPrint(x,0,str,0);
	int y=2*Height-m_ptrLines[x].GetPosY();
	if (y<=0) return 0;			// drop not on screen yet
	switch(m_ptrLines[x].GetBlinkType())
	{
	case 0:	SetIntensity(x,y-1,2);								break;
	case 1:	SetIntensity(x,y,2); AddChar(x,y,rand()%25);		break;
	case 2:	SetIntensity(x,y,3);								break;
	case 3:	SetIntensity(x,y,3); AddChar(x,y,rand()%25);		break;
	}
	return std::min(rows+1,Height);	// +1: the bright head sits just below the redrawn part
}

bool Show::ShowFaces()
{
	// Clone mode: a cleared screen stays black until every screen is cleared,
	// because the show order (iShowType) is shared by all of them.
	if (m_facesDone && s_facesDoneCount>0)
		return false;
	m_facesDone=false;		// count is back at 0: a new run has started
	startRain();

	if (m_facesStart==0){
		m_facesStart=timeGetTime();
		m_facesClearing=false;
		// per cell a random start delay for the fade-in (0..255 = 0..40% of it)
		for (int i=0;i<Width*Height;i++) m_faceShown[i]=(unsigned char)(rand()%256);
	}
	// fade-in progress 0..1 for the whole picture
	float fade=(timeGetTime()-m_facesStart)/(float)FACES_FADEIN;
	if (fade>1) fade=1;
	updateCamera(timeGetTime());
	renderFaces();
	SetCrypto(true);
	UpdateArea->left=0;
	UpdateArea->top	=0;
	UpdateArea->right=Width;
	UpdateArea->bottom=Height;

	for (int x=0;x<Width;x++)
	{
		int rainRows=drawRainColumn(x);	// below: old leftovers, not live rain
		// row of the bright head; runs on below the screen once the drop has left it
		int headRow=2*Height-m_ptrLines[x].GetPosY();
		// combine rain and picture: each cell shows the brighter of the two
		for (int y=0;y<Height;y++){
			int i=y*Width+x;
			int cell=GetChar(x,y);
			// this cell's fade: starts after its delay, then rises to full
			float delay=m_faceShown[i]/255.0f*0.4f;
			float f=(fade-delay)/(1.0f-0.4f);
			if (f<0) f=0; if (f>1) f=1;
			int pic=(int)(m_faceLevel[i]*f+0.5f);	// 0 = black, else level+1
			if (y<rainRows && (cell>>LEVEL_BITS)!=GLYPH_SPACE){	// live rain trail here
				// the bright head stays; behind it the trail loses one level per row,
				// otherwise it would light up the dark parts of the picture.
				// While fading in (f<1) the full Matrix Code trail blends over to that.
				int rain=(cell&LEVEL_MASK)+1;			// 0 = black, else level+1
				if (rain<=INTENSITY_TO_LEVEL(0)+1){
					int tail=rain-(headRow-y);
					if (tail<0) tail=0;
					rain=(int)(rain*(1-f)+tail*f+0.5f);
				}
				if (pic>rain) rain=pic;
				SetCell(x,y, rain>0 ? (cell&~LEVEL_MASK)|(rain-1) : GLYPH_SPACE<<LEVEL_BITS);
			}else if (pic>0){
				if (rand()%400==0)				// a few picture glyphs change now and then
					m_faceGlyph[i]=(unsigned char)(rand()%MATRIX_GLYPHS);
				SetCell(x,y,(m_faceGlyph[i]<<LEVEL_BITS)|(pic-1));
			}else if (f>0){
				// black here now: remove what the moving picture left behind
				// (f==0: not faded in yet, the old rain may still stand)
				SetCell(x,y,GLYPH_SPACE<<LEVEL_BITS);
			}
		}
	}

	// --- clear phase: one last drop per column, black above it ---
	if (!m_facesClearing && timeGetTime()-m_facesStart>FACES_DURATION){
		m_facesClearing=true;
		for (int x=0;x<Width;x++){
			m_wipeY[x]=-(float)(rand()%(Height/2+1)) - 1;
			m_wipeSpeed[x]=0.4f+(rand()%100)/100.0f;	// rows per frame
		}
	}
	if (m_facesClearing){
		bool done=true;
		for (int x=0;x<Width;x++){
			m_wipeY[x]+=m_wipeSpeed[x];
			int head=(int)m_wipeY[x];
			if (head-WIPE_TRAIL<Height) done=false;
			for (int y=0;y<Height && y<=head;y++){
				int behind=head-y;			// 0 = the drop itself
				if (behind>=WIPE_TRAIL)
					SetCell(x,y,GLYPH_SPACE<<LEVEL_BITS);
				else
					SetCell(x,y,((rand()%MATRIX_GLYPHS)<<LEVEL_BITS) | INTENSITY_TO_LEVEL(3-behind));
			}
		}
		if (done){
			m_facesStart=0;
			m_facesClearing=false;
			// remember where in the current move we are; the next run continues there
			m_segPaused= m_segStart ? timeGetTime()-m_segStart : 0;
			m_segStart=0;
			m_tiltLast=0; m_tiltVx=m_tiltAx=0;
			Clear();
			Print(-1,-1,"");		// no cursor on the black screen
			SetCrypto(false);
			m_facesDone=true;
			m_rainRunning=false;	// screen is black: the next rain starts at the top
			if (++s_facesDoneCount<iWindowIDCounter)
				return false;		// others are still clearing
			s_facesDoneCount=0;		// last one: on to the next show
			return true;
		}
	}
	Print(-1,-1,"");		// no cursor
	return false;
}

////////////////////////////////////////////////////////////////////////////////////////////

void Show::TheMatrixShow(int dTime)
{
	bool nextType;
	switch(iShowType)
	{
		case 0:
			if (CRegistry::MatrixShow[REGISTRY_TITLE]) {
				m_rainRunning=false;
				nextType	=	ShowTitle(true);
				if (nextType )
				{
						nextShow();
						iShowType=1;
				}
				break;
			} else
				iShowType=1;
		case 1:
			if (CRegistry::MatrixShow[REGISTRY_PHONE]){
				m_rainRunning=false;
				nextType	=	ShowPhone();
				if (nextType )
				{
						nextShow();
						iShowType=2;
				}
				break;
			} else
				iShowType=2;
		case 2:
			if (CRegistry::MatrixShow[REGISTRY_MESSAGE]){
				m_rainRunning=false;
				nextType	=	ShowMessage();
				if (nextType )
				{
						nextShow();
						iShowType=3;
				}
				break;
			} else
				iShowType=3;
		case 3:
			if (CRegistry::MatrixShow[REGISTRY_CODE]) {
				nextType	=	ShowTheMatrix();
				if (nextType )
				{
						// keep the rain on screen when Faces or Code+Title follows:
						// Faces grows out of the running rain (soft blend-in)
						nextShow(!CRegistry::MatrixShow[REGISTRY_TITLE] && !CRegistry::MatrixShow[REGISTRY_FACE]);
						iShowType=4;
				}
				break;
			} else
				iShowType=4;
		case 4:
			if (CRegistry::MatrixShow[REGISTRY_FACE]) {
				nextType	=	ShowFaces();
				if (nextType )
				{
						nextShow();
						iShowType=5;
				}
				break;
			} else
				iShowType=5;
		case 5:
			if (CRegistry::MatrixShow[REGISTRY_CODE] && CRegistry::MatrixShow[REGISTRY_TITLE]) {
				ShowTheMatrix(false);
				nextType	=	ShowTitle(false);
				if (nextType )
				{
						nextShow();
						iShowType=1;
				}
			}
			else
				iShowType=-1;	//Wird in if am Ende wieder auf 0 gesetzt...
	}

	if (iShowType>5)
		iShowType=1;
	if (iShowType <0)
		iShowType=0;
	if (iShowType!=iOldType)
	{
		// Matrix Code -> Faces: no clear, the rain carries over
		bool rainCarriesOver = (iOldType==3 && iShowType==4);
		iOldType=iShowType;
		nextShow(!rainCarriesOver);
	}
}

void Show::nextShow(bool blnClearScreen)
{
	if (blnClearScreen)
		Clear();
	ResetPrintManager();
}

std::string Show::getActualTimeString()
{
	std::string retVal="";
	char* strstd="02-19-98  13:24:18  REC:Log    ";
	char* strTmp=new char[strlen(strstd)];
	SYSTEMTIME myTime;
	GetLocalTime(&myTime);
	wsprintf(strTmp,"%02d-%02d-%02d  %02d:%02d:%02d  REC:Log",myTime.wMonth,myTime.wDay,myTime.wYear,myTime.wHour,myTime.wMinute, myTime.wSecond);
	retVal=strTmp;
	delete strTmp;
	return retVal;
}
