// Registry.h: Schnittstelle für die Klasse CRegistry.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_REGISTRY_H__55F37108_856C_45F0_9109_F16A401421F3__INCLUDED_)
#define AFX_REGISTRY_H__55F37108_856C_45F0_9109_F16A401421F3__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include <windows.h>
#include <regstr.h>
#include <string>
#include "FilmRain.h"
#define REGSTR_PATH ("Software\\burning_Thornbush\\Matrix Screensaver")

#define REGISTRY_TITLE		0
#define REGISTRY_PHONE		1
#define REGISTRY_MESSAGE	2
#define REGISTRY_CODE		3
#define REGISTRY_FACE		4	// Faces show
#define REGISTRY_CLONE		5
#define REGISTRY_VIRTUAL	6
#define REGISTRY_SFX		7
#define REGISTRY_MSG_CUSTOM	8
#define REGISTRY_MSG_USER	9
#define REGISTRY_MSG_ORIG	10
#define REGISTRY_ACT_TIME	11
#define REGISTRY_MTX_GLITCH	12
#define REGISTRY_FLARES		13
#define REGISTRY_RAIN_1999	14	// the rain of the 1999 version: the characters fall with their string
#define REGISTRY_SWITCHES	15

#define FACE_SECONDS_MIN	20
#define FACE_SECONDS_MAX	600


class CRegistry  
{
public:
	static char* getMessage();

	static int MatrixShow[REGISTRY_SWITCHES] ;
	static char TelNo[11];		// up to 10 digits
	static std::string FacePoints;	// Faces camera points "x,y,r;x,y,r;..." in picture pixels
	static int Colour;			// index in COLOUR_PRESETS or COLOUR_CUSTOM
	static int CustomColour;	// COLORREF
	static int FaceMode;		// FACE_MODE_MIXED / _PAN / _ZOOM
	static int FaceTilt;		// camera banks into curves
	static int FaceSeconds;		// time until the clearing rain starts
	static int FaceHoldMs;		// pause on each point
	static void InitFaceDefaults();
	// film rain: how often things happen, per cent (density: 1..FILM_DENSITY_MAX)
	static int RainGlow, RainFade, RainDim, RainFlip, RainTwin, RainDensity;
	static void InitRainDefaults();
	static FilmRainSettings RainSettings();
	static char Message[1024];
	static void InitDefaults();
	static void WriteRegistry();
	static bool ReadRegistry();
	CRegistry();
	virtual ~CRegistry();

};

#endif // !defined(AFX_REGISTRY_H__55F37108_856C_45F0_9109_F16A401421F3__INCLUDED_)
