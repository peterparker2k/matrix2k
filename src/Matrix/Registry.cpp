// Registry.cpp: Implementierung der Klasse CRegistry.
//
//////////////////////////////////////////////////////////////////////

#include "Registry.h"
#include "Colours.h"
#include <lmcons.h>
//////////////////////////////////////////////////////////////////////
// Konstruktion/Destruktion
//////////////////////////////////////////////////////////////////////
// all switches: name in the registry, index in MatrixShow, default
static const struct { const char* name; int index; int standard; } SWITCHES[]={
	{ "SFX",		REGISTRY_SFX,		TRUE },
	{ "TITLE",		REGISTRY_TITLE,		TRUE },
	{ "PHONE",		REGISTRY_PHONE,		TRUE },
	{ "MESSAGE",	REGISTRY_MESSAGE,	TRUE },
	{ "CODE",		REGISTRY_CODE,		TRUE },
	{ "FACE",		REGISTRY_FACE,		TRUE },
	{ "FLARES",		REGISTRY_FLARES,	TRUE },
	{ "CLONE",		REGISTRY_CLONE,		TRUE },
	{ "VIRTUAL",	REGISTRY_VIRTUAL,	FALSE },
	{ "MSG_CUSTOM",	REGISTRY_MSG_CUSTOM,FALSE },
	{ "MSG_USER",	REGISTRY_MSG_USER,	FALSE },
	{ "MSG_ORIG",	REGISTRY_MSG_ORIG,	TRUE },
	{ "ACT_TIME",	REGISTRY_ACT_TIME,	FALSE },
	{ "MTX_GLITCH",	REGISTRY_MTX_GLITCH,FALSE },
	{ "RAIN_1999",	REGISTRY_RAIN_1999,	FALSE },
};
const int SWITCH_COUNT=sizeof(SWITCHES)/sizeof(SWITCHES[0]);

// all numbers: name, variable, allowed range
static const struct { const char* name; int* value; int lo, hi; } NUMBERS[]={
	{ "COLOUR",			&CRegistry::Colour,			0,					COLOUR_CUSTOM },
	{ "COLOUR_CUSTOM",	&CRegistry::CustomColour,	0,					0xFFFFFF },
	{ "FACE_MODE",		&CRegistry::FaceMode,		0,					2 },
	{ "FACE_TILT",		&CRegistry::FaceTilt,		0,					1 },
	{ "FACE_SECONDS",	&CRegistry::FaceSeconds,	FACE_SECONDS_MIN,	FACE_SECONDS_MAX },
	{ "FACE_HOLD",		&CRegistry::FaceHoldMs,		0,					20000 },
	{ "RAIN_GLOW",		&CRegistry::RainGlow,		0,					100 },
	{ "RAIN_FADE",		&CRegistry::RainFade,		0,					100 },
	{ "RAIN_DIM",		&CRegistry::RainDim,		0,					100 },
	{ "RAIN_FLIP",		&CRegistry::RainFlip,		0,					100 },
	{ "RAIN_TWIN",		&CRegistry::RainTwin,		0,					100 },
	{ "RAIN_DENSITY",	&CRegistry::RainDensity,	1,					FILM_DENSITY_MAX },
};
const int NUMBER_COUNT=sizeof(NUMBERS)/sizeof(NUMBERS[0]);

#define FACEPOINTS_DEFAULT "125,53,5;134,49,45;229,66,37;34,61,33"

int  CRegistry::MatrixShow[REGISTRY_SWITCHES];	// filled by InitDefaults
char CRegistry::Message[1024];
char CRegistry::TelNo[11];
std::string CRegistry::FacePoints=FACEPOINTS_DEFAULT;
int CRegistry::Colour=0;
int CRegistry::CustomColour=RGB(0,220,200);
int CRegistry::FaceMode=0;
int CRegistry::FaceTilt=1;
int CRegistry::FaceSeconds=90;
int CRegistry::FaceHoldMs=1500;
// the film rain as it looks in the opening of the film
int CRegistry::RainGlow=75;
int CRegistry::RainFade=50;
int CRegistry::RainDim=40;
int CRegistry::RainFlip=33;
int CRegistry::RainTwin=20;
int CRegistry::RainDensity=15;

// The read functions keep the current value if it is missing or not valid
static void readNumber(HKEY key, const char* name, int& value, int lo, int hi)
{
	DWORD val=0, type=0, size=sizeof(val);
	if (RegQueryValueEx(key,name,0,&type,(LPBYTE)&val,&size)==ERROR_SUCCESS && type==REG_DWORD
	    && (int)val>=lo && (int)val<=hi)
		value=(int)val;
}
static bool readText(HKEY key, const char* name, std::string& text)
{
	char buf[1024];
	DWORD type=0, size=sizeof(buf)-1;
	if (RegQueryValueEx(key,name,0,&type,(LPBYTE)buf,&size)!=ERROR_SUCCESS || type!=REG_SZ)
		return false;
	buf[size]=0;			// older versions saved the text without the final 0
	text=buf;
	return true;
}
static void writeNumber(HKEY key, const char* name, int value)
{
	DWORD val=value;
	RegSetValueEx(key,name,0,REG_DWORD,(CONST BYTE*)&val,sizeof(val));
}
static void writeText(HKEY key, const char* name, const char* text)
{
	RegSetValueEx(key,name,0,REG_SZ,(CONST BYTE*)text,(DWORD)strlen(text)+1);
}

// Trinitys message to Neo, or to the user
static std::string messageTo(const std::string& name)
{
	return "Hello "+name+"...\r\nThe Matrix has you...\r\nFollow the white rabbit\r\nKnock, knock, "+name+"..    \r\n";
}

CRegistry::CRegistry()
{

}

CRegistry::~CRegistry()
{

}

bool CRegistry::ReadRegistry()
{
	HKEY sKey;
	if (RegOpenKeyEx(HKEY_CURRENT_USER, REGSTR_PATH,0,KEY_ALL_ACCESS, &sKey)!=ERROR_SUCCESS)
		return false;

	for (int i=0;i<SWITCH_COUNT;i++)
		readNumber(sKey,SWITCHES[i].name,MatrixShow[SWITCHES[i].index],0,1);
	for (int i=0;i<NUMBER_COUNT;i++)
		readNumber(sKey,NUMBERS[i].name,*NUMBERS[i].value,NUMBERS[i].lo,NUMBERS[i].hi);

	std::string text;
	readText(sKey,"FACE_POINTS",FacePoints);		// an empty list is allowed: only the whole picture
	if (readText(sKey,"TEXT",text))
		lstrcpyn(Message,text.c_str(),sizeof(Message));
	if (readText(sKey,"TELNO",text))
		lstrcpyn(TelNo,text.c_str(),sizeof(TelNo));
	RegCloseKey(sKey);

	int correct=MatrixShow[REGISTRY_MSG_CUSTOM]+MatrixShow[REGISTRY_MSG_USER]+MatrixShow[REGISTRY_MSG_ORIG];
	if (correct!=1)
	{
		MatrixShow[REGISTRY_MSG_CUSTOM]=false;
		MatrixShow[REGISTRY_MSG_USER]=false;
		MatrixShow[REGISTRY_MSG_ORIG]=true;
	}

	if (MatrixShow[REGISTRY_CLONE]==MatrixShow[REGISTRY_VIRTUAL])
	{
		MatrixShow[REGISTRY_CLONE]=true;
		MatrixShow[REGISTRY_VIRTUAL]=false;
	}
	return true;
}

void CRegistry::WriteRegistry()
{
	HKEY sKey;
	if (RegCreateKeyEx(HKEY_CURRENT_USER, REGSTR_PATH,0,NULL, REG_OPTION_NON_VOLATILE, KEY_ALL_ACCESS, NULL, &sKey, NULL)!=ERROR_SUCCESS)
		return;

	for (int i=0;i<SWITCH_COUNT;i++)
		writeNumber(sKey,SWITCHES[i].name,MatrixShow[SWITCHES[i].index]);
	for (int i=0;i<NUMBER_COUNT;i++)
		writeNumber(sKey,NUMBERS[i].name,*NUMBERS[i].value);

	writeText(sKey,"FACE_POINTS",FacePoints.c_str());
	if (MatrixShow[REGISTRY_MSG_CUSTOM])
		writeText(sKey,"TEXT",Message);
	writeText(sKey,"TELNO",TelNo);
	RegCloseKey(sKey);
}

void CRegistry::InitFaceDefaults()
{
	FacePoints=FACEPOINTS_DEFAULT;
	FaceMode=0;
	FaceTilt=1;
	FaceSeconds=90;
	FaceHoldMs=1500;
}

void CRegistry::InitRainDefaults()
{
	MatrixShow[REGISTRY_RAIN_1999]=FALSE;
	RainGlow=75;
	RainFade=50;
	RainDim=40;
	RainFlip=33;
	RainTwin=20;
	RainDensity=15;
}

FilmRainSettings CRegistry::RainSettings()
{
	FilmRainSettings s={ RainGlow, RainFade, RainDim, RainFlip, RainTwin, RainDensity };
	return s;
}

void CRegistry::InitDefaults()
{
	for (int i=0;i<SWITCH_COUNT;i++)
		MatrixShow[SWITCHES[i].index]=SWITCHES[i].standard;
	InitFaceDefaults();
	InitRainDefaults();
	Colour=0;
	strcpy(Message, messageTo("Neo").c_str());
	strcpy(TelNo, "3525550690");
}

char* CRegistry::getMessage()
{
	if (MatrixShow[REGISTRY_MSG_ORIG])
		strcpy(Message,messageTo("Neo").c_str());
	if (MatrixShow[REGISTRY_MSG_USER])
	{
		char user[UNLEN+1]="Neo";
		DWORD len=sizeof(user);
		GetUserName(user, &len);
		strcpy(Message,messageTo(user).c_str());
	}
	return Message;
}
