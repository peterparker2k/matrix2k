// Show.h: interface for the Show class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_SHOW_H__7CACA21A_0638_410E_A20B_B4508D0835AD__INCLUDED_)
#define AFX_SHOW_H__7CACA21A_0638_410E_A20B_B4508D0835AD__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "Screen.h"
#include "FaceCamera.h"
#include "FilmRain.h"

class Show : public CScreen
{
public:
	Show(int w, int h);
	virtual ~Show();

	std::string EmptyLine;
	void ResetPrintManager();
	void TheMatrixShow(int dTime);
	bool ShowTitle(bool fullscreen=true);
	bool ShowMessage();
	bool ShowPhone();
	bool ShowTheMatrix(bool timeout=true);
	bool ShowFaces();
private:
	struct {						// the growing frame in the Matrix Code
		unsigned int iSleep=0;
		int iTimer=-1;
		int xc=0,yc=0,w=0,h=0;
	} glitch;
	std::string getActualTimeString();
	void nextShow(bool blnClearScreen=true);
	static int iShowType;
	static int iWindowIDCounter;
	int iID;
	int intPause;
	std::vector<std::string> MessageText;
	void initMessage();
	int iOldType;
	int MessageRows;
	static int m_iPrintManagerCount;
	CStringLine *m_ptrLines;		// the rain of the 1999 version
	FilmRain m_film;				// the rain as the film draws it
	static bool filmRain() { return !CRegistry::MatrixShow[REGISTRY_RAIN_1999]; }
	void stepFilmRain();			// next frame of m_film with the current settings
	void drawFilmRain();			// ... and onto the screen
	static bool s_rainEnding;		// the rain is running out before a show without rain
	static int s_rainOutCount;		// Clone mode: screens that are empty already
	bool m_rainOutBegun, m_rainOutDone;	// this screen: on its way / empty and waiting for the others
	bool rainOut();					// call per frame; true when the screen is empty
	// the telephone or the message comes next: these start on a black screen
	static bool typedShowFollows() { return CRegistry::MatrixShow[REGISTRY_PHONE] || CRegistry::MatrixShow[REGISTRY_MESSAGE]; }
	bool m_rainRunning;				// false: the next rain show starts with an empty screen
	void startRain();				// lets the rain begin at the top, if it is not running yet
	float fillSpeed();
	// --- flares on typed text ---
	void flareLine(int row, int left, int len, int total);	// call per frame for the line being typed
	void flareFrame();				// turns the state below into this frame's flares
	void flareReset();
	int   m_flRow, m_flLeft, m_flLen;	// line being typed and how much of it was there
	float m_flGlow;					// short flare at the cursor, 1 = just typed
	int   m_swRow, m_swLeft, m_swTotal;	// long flare sweeping over a finished line
	DWORD m_swStart;				// 0 = none
	// --- Faces show ---
	void initFaces();
	void renderFaces();				// camera view of the picture -> m_faceLevel
	FaceCamera m_cam;				// camera on its route over the picture
	float* m_pic;					// picture, contrast-stretched, 0..1
	float* m_dither;				// per-frame work buffer
	// empty bars: a stretch of black follows every rain string down the picture
	struct Gap {
		int   lastHead;				// head row of the string in the previous frame
		int   framesPerRow, frames;	// measured speed of the string
		float length;				// rows of the bar behind the current string
		float freeRow, freeLength, freeSpeed;	// bar of the string before, still falling
	};
	Gap* m_gaps;
	void moveGap(int x, int headRow);
	bool inGap(int x, int y, int headRow);
	int  drawRainColumn(int x);		// one column of the code rain incl. its bright head; returns rows redrawn
	unsigned char* m_faceLevel;		// per cell: 0 = black, 1..LEVELS = glyph level+1
	float* m_faceLight;				// per cell: light the picture wants here
	int nearestLevel(int glyph, float light);	// 0 = black, else level+1
	unsigned char* m_faceGlyph;		// per cell: fixed Matrix glyph of the picture
	unsigned char* m_faceDense;		// per cell: a denser glyph for spots too bright for the first one
	bool* m_faceUseDense;			// per cell: the denser glyph is in use
	int PictureGlyph(int i) { return m_faceUseDense[i] ? m_faceDense[i] : m_faceGlyph[i]; }
	void pickGlyphs(int i);
	// glyph brightness table: average light of each glyph, 0 = black, 1..LEVELS = level+1
	float m_glyphLight[MATRIX_GLYPHS][LEVELS+1];
	float m_meanLight[LEVELS+1];	// average over all glyphs: the brightness the picture aims for
	std::vector<int> m_denseGlyphs;	// glyphs that can show the brightest spots
	void initGlyphTable(const DWORD* sheet, int sheetW);
	unsigned char* m_faceShown;		// per cell, film rain: 0 = not written yet .. 255 = fully there;
									// 1999 rain: start delay of its fade-in
	DWORD m_facesStart;				// timeGetTime() at show start, 0 = not running
	bool  m_facesClearing;
	bool  m_facesDone;				// this screen is cleared and waits for the others
	static int s_facesDoneCount;	// Clone mode: screens that finished clearing
};

#endif // !defined(AFX_SHOW_H__7CACA21A_0638_410E_A20B_B4508D0835AD__INCLUDED_)
