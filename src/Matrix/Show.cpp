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
bool Show::s_rainEnding=false;
int Show::s_rainOutCount=0;

Show::Show(int w, int h) : CScreen(w,h)
{
	m_ptrLines = new CStringLine[Width];
	for (int x=0; x<Width;x++)
		m_ptrLines[x].SetHeight(Height);
	m_film.init(Width,Height,MATRIX_GLYPHS);
	m_swRow=m_swLeft=m_swTotal=0;
	flareReset();
	iOldType=-1;
	m_rainRunning=false;
	m_rainOutBegun=m_rainOutDone=false;
	intPause=iShowType=0;
	ResetPrintManager();
	initMessage();
	iID=iWindowIDCounter++;

	int cells=Width*Height;
	m_faceLevel=new unsigned char[cells];
	m_dither=new float[cells];
	m_faceLight=new float[cells];
	for (int i=0;i<cells;i++) m_faceLight[i]=0;
	m_pic=NULL;
	m_faceGlyph=new unsigned char[cells];
	m_faceDense=new unsigned char[cells];
	m_faceUseDense=new bool[cells];
	m_faceShown=new unsigned char[cells];
	m_gaps=new Gap[Width];
	m_facesStart=0;
	m_facesClearing=false;
	m_facesDone=false;
	initFaces();
}

Show::~Show()
{
	delete[] m_ptrLines;
	delete[] m_faceLevel;
	delete[] m_dither;
	delete[] m_faceLight;
	delete[] m_pic;
	delete[] m_faceGlyph;
	delete[] m_faceDense;
	delete[] m_faceUseDense;
	delete[] m_faceShown;
	delete[] m_gaps;
}

void Show::ResetPrintManager()
{
	m_iPrintManagerCount=0;
}

//###################### Show Funktionen ###############################
/*
          HIER SIND DIE MATRIX SHOW FUNCTIONS!!!!

*/

// Filling and clearing the screen takes the same time on every screen size.
// All times in frames (50 ms).
#define FILL_SPREAD			90		// the drops enter the screen within this time
#define FILL_FALL_MIN		40		// time of the fastest and the slowest drop
#define FILL_FALL_MAX		120		// from the top to the bottom

// rows per frame of a drop that fills or clears the screen
float Show::fillSpeed()
{
	return Height/(float)(FILL_FALL_MIN+rand()%(FILL_FALL_MAX-FILL_FALL_MIN+1));
}

void Show::startRain()
{
	if (m_rainRunning)
		return;
	for (int x=0;x<Width;x++)
		m_ptrLines[x].Restart(rand()%FILL_SPREAD,fillSpeed());
	m_film.restart(FILL_SPREAD,Height/(float)FILL_FALL_MAX,Height/(float)FILL_FALL_MIN);
	m_rainRunning=true;
}

// The film rain: the characters stand still, writers walk down the columns.
void Show::stepFilmRain()
{
	m_film.step(CRegistry::RainSettings());
}

// Lets the rain run out before a show that starts on a black screen.
// Call it every frame instead of the rain show; true: the screen is empty.
bool Show::rainOut()
{
	// Clone mode: an empty screen waits until every screen is empty, because
	// the show order (iShowType) is shared by all of them.
	if (m_rainOutDone && s_rainOutCount>0)
		return false;
	m_rainOutDone=false;		// count is back at 0: a new run has started
	s_rainEnding=true;
	if (!m_rainOutBegun){
		m_rainOutBegun=true;
		for (int x=0;x<Width;x++) m_ptrLines[x].Finish(fillSpeed());
		m_film.finish(Height/(float)FILL_FALL_MAX);
	}
	bool empty=true;
	SetCrypto(true);
	if (filmRain()){
		drawFilmRain();
		empty=m_film.empty();
	}else for (int x=0;x<Width;x++){
		drawRainColumn(x);
		if (m_ptrLines[x].GetPosY()>0) empty=false;
	}
	SetCrypto(false);
	Print(-1,-1,"");			// no cursor
	if (!empty)
		return false;
	m_rainOutBegun=false;
	m_rainOutDone=true;
	m_rainRunning=false;		// the next rain starts at the top
	if (++s_rainOutCount<iWindowIDCounter)
		return false;			// others are still running out
	s_rainOutCount=0;			// last one: on to the next show
	s_rainEnding=false;
	return true;
}

void Show::drawFilmRain()
{
	stepFilmRain();
	for (int y=0;y<Height;y++)
		for (int x=0;x<Width;x++){
			int level=m_film.level(x,y);
			SetCell(x,y, level==FilmRain::NONE ? GLYPH_SPACE<<LEVEL_BITS
			                                   : (m_film.glyph(x,y)<<LEVEL_BITS)|level);
		}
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

	if (filmRain())
		drawFilmRain();
	else for (int x=0;x<Width;x++)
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
		if (glitch.w>2*Width && glitch.h>2*Height){		// completely off the screen, portrait screens too
			glitch.iTimer=0;
			glitch.iSleep=timeGetTime()+6000+( (rand()%10000) -5000) ;
		}
	}
	// drawing the glitch....
	if (CRegistry::MatrixShow[REGISTRY_MTX_GLITCH] && glitch.iSleep==0)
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
		if (timeGetTime()-iTimer>120000)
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

//###################### Flares ###############################
// Racing light on the typed text: a short flare right behind the cursor while
// characters appear, and a long one that sweeps over a line once it is finished.

#define FLARE_SWEEP		600		// ms for the long flare to cross a line

void Show::flareReset()
{
	m_flRow=m_flLeft=m_flLen=-1;
	m_flGlow=0;
	m_swStart=0;
}

void Show::flareLine(int row, int left, int len, int total)
{
	if (row!=m_flRow || left!=m_flLeft || len<m_flLen){		// another line
		if (row==m_swRow) m_swStart=0;		// it replaces the text under the sweep
		m_flRow=row; m_flLeft=left; m_flLen=0;
	}
	if (len>m_flLen){
		m_flGlow=1;
		if (len==total){
			m_swRow=row; m_swLeft=left; m_swTotal=total;
			m_swStart=timeGetTime() & ~1;		// even, so never in the future
		}
	}
	m_flLen=len;
}

void Show::flareFrame()
{
	if (!CRegistry::MatrixShow[REGISTRY_FLARES]) return;
	if (m_flGlow>0.04f){
		// it stretches and flickers a little, and leaves a short afterglow to the left
		Flare f;
		float stretch=0.85f+(rand()%31)/100.0f;
		f.row=m_flRow;
		f.x=(m_flLeft+m_flLen-0.5f)*CHARWIDTH;
		f.left=5.5f*CHARWIDTH*stretch;
		f.right=1.5f*CHARWIDTH*stretch;
		f.strength=m_flGlow*(0.85f+(rand()%16)/100.0f);
		m_flares.push_back(f);
		m_flGlow*=0.8f;
	}
	if (m_swStart!=0){
		float u=(timeGetTime()-m_swStart)/(float)FLARE_SWEEP;
		if (u>=1)
			m_swStart=0;
		else{
			// from just before the line to just behind it
			Flare f;
			float reach=6.5f*CHARWIDTH*(0.9f+(rand()%21)/100.0f);
			f.row=m_swRow;
			f.x=(m_swLeft-4+(m_swTotal+8)*u)*CHARWIDTH;
			f.left=reach*1.2f;
			f.right=reach*0.8f;
			f.strength=0.85f+(rand()%16)/100.0f;
			m_flares.push_back(f);
		}
	}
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
			if (len[a]>0 && absLen==0)		// the line being typed right now
				flareLine(a,0,len[a],tempLen);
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
			flareLine(4,0,numberPos[foundNumber],-1);		// every digit found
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
	int tempLen=strlen(CRegistry::getMessage())+1;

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
	EmptyLine.assign(Width,' ');	//Leerzeile erzeugen, die über den ganzen Screen reicht...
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
			if (len>0)
				flareLine(0,0,len,tempLen);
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
	std::string	Message2="Multi-Monitor Screensaver 2003-2027";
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
			if (len>0)
				flareLine(Height/2,(Width-(int)Field[a]->length())/2,len,tempLen);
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
// over it. After CRegistry::FaceSeconds the picture fades out and the rain runs out.

#define GAP_MIN			0.2f	// length of the empty bar behind a string,
#define GAP_MAX			0.7f	// as part of the screen height
#define RAIN_GAIN_HEAD	2.2f	// light of the rain strings compared to the picture: near the head
#define RAIN_GAIN_MIN	1.3f	// and one screen height above it
#define FACES_FADEIN	15000	// ms for the picture to fade in under the rain
#define FACES_FADEOUT	3000	// ms at the end
// film rain: the writers write the picture
#define FACES_WRITE_FRAMES	200		// a writer that writes the picture crosses the screen at least this fast
#define FACES_WRITE_ROWS	3		// rows behind a writer that count as "just written"
#define FACES_WRITE_STEP	32		// a written cell reaches its brightness in 255/32 frames

#define PI_F			3.14159265f

// Measures how bright every glyph really looks at every level: the average
// light of its pixels. A dense glyph gives many times the light of a thin one
// at the same level, so the level alone would make the picture uneven.
void Show::initGlyphTable(const DWORD* sheet, int sheetW)
{
	float light[LEVELS][16];			// light of one pixel; screens are not linear (2.2)
	for (int l=0;l<LEVELS;l++)
		for (int g=0;g<16;g++){
			DWORD c=LevelColour(l,g);
			light[l][g]= 0.2126f*powf(((c>>16)&0xFF)/255.0f,2.2f)
			           + 0.7152f*powf(((c>> 8)&0xFF)/255.0f,2.2f)
			           + 0.0722f*powf(( c     &0xFF)/255.0f,2.2f);
		}
	memset(m_glyphLight,0,sizeof(m_glyphLight));
	memset(m_meanLight,0,sizeof(m_meanLight));
	for (int n=0;n<MATRIX_GLYPHS;n++){
		const DWORD* cell=sheet + (n/FONT_COLS)*CHARHEIGHT*sheetW + (n%FONT_COLS)*CHARWIDTH;
		int count[16]={0};
		for (int y=0;y<CHARHEIGHT;y++)
			for (int x=0;x<CHARWIDTH;x++)
				count[std::min<int>(15,((cell[y*sheetW+x]>>8)&0xFF)/17)]++;
		for (int l=0;l<LEVELS;l++){
			float sum=0;
			for (int g=0;g<16;g++) sum+=count[g]*light[l][g];
			m_glyphLight[n][l+1]=sum/(CHARWIDTH*CHARHEIGHT);
			m_meanLight[l+1]+=m_glyphLight[n][l+1]/MATRIX_GLYPHS;
		}
	}
	m_denseGlyphs.clear();
	for (int n=0;n<MATRIX_GLYPHS;n++)
		if (m_glyphLight[n][LEVELS-1]>=m_meanLight[LEVELS-1])
			m_denseGlyphs.push_back(n);
}

int Show::nearestLevel(int glyph, float light)
{
	const float* have=m_glyphLight[glyph];
	int q=0;
	// The picture stops one level below the brightest: that one fades to white
	// for the glowing writers and would look like glossy highlights on a face.
	while (q<LEVELS-1 && light>(have[q]+have[q+1])/2) q++;
	return q;
}

void Show::pickGlyphs(int i)
{
	m_faceGlyph[i]=(unsigned char)(rand()%MATRIX_GLYPHS);
	m_faceDense[i]= m_denseGlyphs.empty() ? m_faceGlyph[i]
	              : (unsigned char)m_denseGlyphs[rand()%m_denseGlyphs.size()];
	m_faceUseDense[i]=false;
}

// Reads the picture, stretches its contrast and parses the camera points.
void Show::initFaces()
{
	int cells=Width*Height;
	memset(m_faceLevel,0,cells);
	for (int i=0;i<cells;i++) pickGlyphs(i);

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
	initGlyphTable(pix,bm.bmWidth);
	for (int i=0;i<cells;i++) pickGlyphs(i);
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

	float aspect=(float)(Width*CHARWIDTH)/(Height*CHARHEIGHT);
	m_cam.setup(FaceCamera::parse(CRegistry::FacePoints),PICTURE_W,PICTURE_H,aspect,
	            CRegistry::FaceMode,CRegistry::FaceTilt!=0,(float)CRegistry::FaceHoldMs);
}

// Samples the picture through the camera onto the character grid
// (bilinear, rotated by the tilt). Every cell keeps its glyph and gets the level
// at which this glyph gives the wanted light; the rest is dithered away.
#define OUTSIDE		-1000.0f		// marks cells beside the picture
void Show::renderFaces()
{
	if (!m_pic) return;
	float scrW=(float)(Width*CHARWIDTH), scrH=(float)(Height*CHARHEIGHT);
	float k=m_cam.w/scrW;						// picture px per screen px
	float ang=m_cam.angle*PI_F/180.0f;
	float ca=cosf(ang)*k, sa=sinf(ang)*k;
	for (int cy=0;cy<Height;cy++){
		float dy=(cy+0.5f)*CHARHEIGHT-scrH/2;
		for (int cx=0;cx<Width;cx++){
			float dx=(cx+0.5f)*CHARWIDTH-scrW/2;
			float px=m_cam.x+dx*ca-dy*sa - 0.5f;
			float py=m_cam.y+dx*sa+dy*ca - 0.5f;
			float v=OUTSIDE;
			if (px>=0 && py>=0 && px<PICTURE_W-1 && py<PICTURE_H-1){
				int ix=(int)px, iy=(int)py;
				float fx=px-ix, fy=py-iy;
				const float* q=m_pic+iy*PICTURE_W+ix;
				v=(q[0]*(1-fx)+q[1]*fx)*(1-fy) + (q[PICTURE_W]*(1-fx)+q[PICTURE_W+1]*fx)*fy;
				// white in the picture is the brightest level the picture uses
				// (nearestLevel), not the white glow level above it
				v*=LEVELS-1;
				int lv=std::min((int)v,LEVELS-2);
				v=m_meanLight[lv]+(m_meanLight[lv+1]-m_meanLight[lv])*(v-lv);
			}
			m_dither[cy*Width+cx]=v;
		}
	}
	// Floyd-Steinberg, outside the picture stays black
	for (int cy=0;cy<Height;cy++)
		for (int cx=0;cx<Width;cx++){
			int i=cy*Width+cx;
			float want=m_dither[i];
			if (want==OUTSIDE){ m_faceLevel[i]=0; m_faceLight[i]=OUTSIDE; continue; }
			m_faceLight[i]=want;
			if (rand()%200==0)				// a few picture glyphs change now and then
				pickGlyphs(i);
			// too bright for a thin glyph: use the denser one, until it is clearly dark enough again
			float most=m_glyphLight[m_faceGlyph[i]][LEVELS-1];	// the brightest level the picture uses
			if (want>most) m_faceUseDense[i]=true;
			else if (want<most*0.7f) m_faceUseDense[i]=false;

			int q=nearestLevel(PictureGlyph(i),want);
			m_faceLevel[i]=(unsigned char)q;
			float err=want-m_glyphLight[PictureGlyph(i)][q];
			if (q==LEVELS-1 && err>0) err=0;	// as bright as it gets: do not pass the rest on
			if (cx+1<Width && m_dither[i+1]!=OUTSIDE)					m_dither[i+1]		+=err*7/16;
			if (cy+1<Height){
				if (cx>0 && m_dither[i+Width-1]!=OUTSIDE)				m_dither[i+Width-1]	+=err*3/16;
				if (m_dither[i+Width]!=OUTSIDE)							m_dither[i+Width]	+=err*5/16;
				if (cx+1<Width && m_dither[i+Width+1]!=OUTSIDE)			m_dither[i+Width+1]	+=err*1/16;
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

// The string of a column covers the rows headRow-Height .. headRow-1. Its bar hangs
// right above it. When a new string starts at the top, the old bar falls on alone.
void Show::moveGap(int x, int headRow)
{
	Gap& g=m_gaps[x];
	g.freeRow+=g.freeSpeed;
	if (headRow<g.lastHead){			// a new string has started
		g.freeRow=(float)(g.lastHead-Height);
		g.freeLength=g.length;
		g.freeSpeed=1.0f/g.framesPerRow;
		g.length=Height*(GAP_MIN+(GAP_MAX-GAP_MIN)*(rand()%101)/100.0f);
		g.frames=0;
	}else if (headRow>g.lastHead){
		g.framesPerRow=std::max(1,g.frames);
		g.frames=0;
	}
	g.frames++;
	g.lastHead=headRow;
}

bool Show::inGap(int x, int y, int headRow)
{
	const Gap& g=m_gaps[x];
	int end=headRow-Height;				// first row of the string
	if (y<end && y>=end-g.length) return true;
	return y<g.freeRow && y>=g.freeRow-g.freeLength;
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
		if (filmRain()){
			// nothing of the picture is there yet: the writers write it. Every
			// column gets one right away, so no part has to wait long.
			memset(m_faceShown,0,Width*Height);
			m_film.hurry(Height/(float)FACES_WRITE_FRAMES);
		}else{
			// per cell a random start delay for the fade-in (0..255 = 0..40% of it)
			for (int i=0;i<Width*Height;i++) m_faceShown[i]=(unsigned char)(rand()%256);
		}
		for (int x=0;x<Width;x++){
			Gap g={ 0, 2, 0, Height*(GAP_MIN+(GAP_MAX-GAP_MIN)*(rand()%101)/100.0f), 0, 0, 0 };
			m_gaps[x]=g;
		}
	}
	// fade-in progress 0..1 for the whole picture
	float fade=(timeGetTime()-m_facesStart)/(float)FACES_FADEIN;
	if (fade>1) fade=1;
	// the end: no new strings, the last ones run out while the picture fades away
	int over=(int)(timeGetTime()-m_facesStart)-CRegistry::FaceSeconds*1000;
	if (over>0){
		if (!m_facesClearing){
			for (int x=0;x<Width;x++) m_ptrLines[x].Finish(fillSpeed());
			m_film.finish(Height/(float)FILL_FALL_MAX);
		}
		m_facesClearing=true;
		fade=1-over/(float)FACES_FADEOUT;
	}
	bool done=m_facesClearing && fade<=0;
	m_cam.update(timeGetTime());
	renderFaces();
	SetCrypto(true);
	UpdateArea->left=0;
	UpdateArea->top	=0;
	UpdateArea->right=Width;
	UpdateArea->bottom=Height;

	bool film=filmRain();
	int elapsed=(int)(timeGetTime()-m_facesStart);
	float endFade= !m_facesClearing ? 1 : (fade>0 ? fade : 0);
	int unwritten=0;
	if (film){
		stepFilmRain();
		if (!m_film.empty()) done=false;			// streaks are still falling
	}
	for (int x=0;x<Width;x++)
	{
		int rainRows=0, headRow=0;
		if (!film){
			rainRows=drawRainColumn(x);	// below: old leftovers, not live rain
			// row of the bright head; runs on below the screen once the drop has left it
			headRow=2*Height-m_ptrLines[x].GetPosY();
			moveGap(x,headRow);
			if (m_ptrLines[x].GetPosY()>0) done=false;	// this string is still falling
		}
		// combine rain and picture: each cell shows the brighter of the two
		for (int y=0;y<Height;y++){
			int i=y*Width+x;
			// what the rain has in this cell
			bool live, bar, plain;		// plain: a normal character, no bright head
			int glyph, rain;			// rain: 0 = black, else level+1
			float close;				// 1 at the head .. 0 one screen above
			if (film){
				int level=m_film.level(x,y);
				live= level!=FilmRain::NONE;
				glyph=m_film.glyph(x,y);
				rain=level+1;
				plain=!m_film.isHead(x,y);
				close=1-m_film.rowsBehindHead(x,y)/(float)Height;
				bar=m_film.inBar(x,y);
			}else{
				int cell=GetChar(x,y);
				glyph=cell>>LEVEL_BITS;
				rain=(cell&LEVEL_MASK)+1;
				live= y<rainRows && glyph!=GLYPH_SPACE;
				plain= rain<=INTENSITY_TO_LEVEL(0)+1;
				close=1-(headRow-y)/(float)Height;
				bar=inGap(x,y,headRow);
			}
			float f;					// how much of the picture is there in this cell, 0..1
			if (film){
				// A writer that comes by writes the picture into the cell. A cell
				// that no writer has reached after a while appears by itself.
				unsigned char& shown=m_faceShown[i];
				if (shown==0 && !m_facesClearing){
					bool late= elapsed>FACES_FADEIN*(0.6f+0.4f*((i*37+11)%101)/100.0f);
					if ((live && m_film.rowsBehindHead(x,y)<=FACES_WRITE_ROWS) || late)
						shown=1;
					else
						unwritten++;
				}
				if (shown>0 && shown<255)
					shown=(unsigned char)std::min(255,shown+FACES_WRITE_STEP);
				f=shown/255.0f*endFade;
			}else{
				// this cell's fade: starts after its delay, then rises to full
				float delay=m_faceShown[i]/255.0f*0.4f;
				f=(fade-delay)/(1.0f-0.4f);
				if (f<0) f=0;
				if (f>1) f=1;
			}
			int pic=(int)(m_faceLevel[i]*f+0.5f);	// 0 = black, else level+1
			if (live){											// live rain trail here
				// The bright head stays as it is. Behind it runs the whole string, and
				// the picture decides how bright its characters are: a bit brighter than
				// the picture itself, most of all near the head, but black stays black.
				// Beside the picture it is normal code rain.
				// While fading in (f<1) the Matrix Code trail blends over to that.
				if (plain && m_faceLight[i]!=OUTSIDE){
					if (close<0) close=0;
					float gain=RAIN_GAIN_MIN+(RAIN_GAIN_HEAD-RAIN_GAIN_MIN)*close;
					int lit= glyph<MATRIX_GLYPHS ? nearestLevel(glyph,m_faceLight[i]*gain) : 0;
					rain=(int)(rain*(1-f)+lit*f+0.5f);
				}
				SetCell(x,y, rain>0 ? (glyph<<LEVEL_BITS)|(rain-1) : GLYPH_SPACE<<LEVEL_BITS);
			}else if (bar){
				SetCell(x,y,GLYPH_SPACE<<LEVEL_BITS);
			}else if (pic>0){
				SetCell(x,y,(PictureGlyph(i)<<LEVEL_BITS)|(pic-1));
			}else if (film || f>0 || m_facesClearing){
				// black here now: remove what the moving picture left behind
				// (f==0: not faded in yet, the old rain may still stand)
				SetCell(x,y,GLYPH_SPACE<<LEVEL_BITS);
			}
		}
	}

	if (film && unwritten==0)
		m_film.calm();				// the picture is written: back to the normal rain

	if (done){
		m_facesStart=0;
		m_facesClearing=false;
		m_cam.pause(timeGetTime());		// the next run continues the route here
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
	Print(-1,-1,"");		// no cursor
	return false;
}

////////////////////////////////////////////////////////////////////////////////////////////

void Show::TheMatrixShow(int /*dTime*/)
{
	bool nextType;
	m_flares.clear();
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
			// fall through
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
			// fall through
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
			// fall through
		case 3:
			if (CRegistry::MatrixShow[REGISTRY_CODE]) {
				if (s_rainEnding){				// the rain runs out, then the next show
					if (rainOut()){
						nextShow();
						iShowType=4;
					}
					break;
				}
				nextType	=	ShowTheMatrix();
				if (nextType )
				{
					// keep the rain on screen when Faces or Code+Title follows:
					// Faces grows out of the running rain
					bool rainStays= CRegistry::MatrixShow[REGISTRY_TITLE] || CRegistry::MatrixShow[REGISTRY_FACE];
					if (!rainStays && typedShowFollows())
						rainOut();				// starts it
					else{
						nextShow(!rainStays);
						iShowType=4;
					}
				}
				break;
			} else
				iShowType=4;
			// fall through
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
			// fall through
		case 5:
			if (CRegistry::MatrixShow[REGISTRY_CODE] && CRegistry::MatrixShow[REGISTRY_TITLE]) {
				if (s_rainEnding){				// the rain runs out, then the next show
					if (rainOut()){
						nextShow();
						iShowType=1;
					}
					break;
				}
				ShowTheMatrix(false);
				nextType	=	ShowTitle(false);
				if (nextType )
				{
					if (typedShowFollows())
						rainOut();				// starts it
					else{
						nextShow();
						iShowType=1;
					}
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
		flareReset();
	}
	flareFrame();
}

void Show::nextShow(bool blnClearScreen)
{
	if (blnClearScreen){
		Clear();
		m_iCursor_X=m_iCursor_Y=-1;		// no leftover cursor from the last show
	}
	ResetPrintManager();
}

std::string Show::getActualTimeString()
{
	char strTmp[64];		// "02-19-98  13:24:18  REC:Log"
	SYSTEMTIME myTime;
	GetLocalTime(&myTime);
	wsprintf(strTmp,"%02d-%02d-%02d  %02d:%02d:%02d  REC:Log",myTime.wMonth,myTime.wDay,myTime.wYear,myTime.wHour,myTime.wMinute, myTime.wSecond);
	return strTmp;
}
