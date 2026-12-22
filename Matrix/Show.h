// Show.h: interface for the Show class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_SHOW_H__7CACA21A_0638_410E_A20B_B4508D0835AD__INCLUDED_)
#define AFX_SHOW_H__7CACA21A_0638_410E_A20B_B4508D0835AD__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "Screen.h"
#include "MatrixGlitch.h"	// Added by ClassView

class Show : public CScreen
{
public:
	Show(int w, int h);
	virtual ~Show();

	char* EmptyLine;
	void ResetPrintManager();
	void TheMatrixShow(int dTime);
	bool ShowTitle(bool fullscreen=true);
	bool ShowMessage();
	bool ShowPhone();
	bool ShowTheMatrix(bool timeout=true);
	bool ShowFaces();
private:
	MatrixGlitch glitch;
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
	CStringLine *m_ptrLines;
	bool m_rainRunning;				// false: the next rain show starts with an empty screen
	void startRain();				// lets the rain begin at the top, if it is not running yet
	// --- Faces show ---
	void initFaces();
	void renderFaces();				// camera view of the picture -> m_faceLevel
	// camera
	struct FacePoint { float x,y,w; };	// centre and view width in picture px
	std::vector<FacePoint> m_points;
	float* m_pic;					// picture, contrast-stretched, 0..1
	float* m_dither;				// per-frame work buffer
	float m_wFull;					// view width that shows the whole picture
	int   m_seg;					// current move: from m_points[m_seg] to the next
	DWORD m_segStart;
	float m_segDur;					// ms incl. hold
	bool  m_segZoom;				// zoom move (van Wijk & Nuij) or plain pan
	float m_zRho, m_zR0, m_zU1, m_zS;	// zoom move parameters
	float m_camX, m_camY, m_camW, m_camAngle;
	float m_tiltVx, m_tiltAx;		// tilt: smoothed screen velocity / acceleration
	DWORD m_tiltLast;
	float m_tiltLastX;				// camera x of the previous frame, per screen
	DWORD m_segPaused;				// ms into the current move when the last run ended
	void startSegment(DWORD now, bool chooseType=true);
	void updateCamera(DWORD now);
	int  drawRainColumn(int x);		// one column of the code rain incl. its bright head; returns rows redrawn
	unsigned char* m_faceLevel;		// per cell: 0 = black, 1..LEVELS = glyph level+1
	unsigned char* m_faceGlyph;		// per cell: fixed Matrix glyph of the picture
	unsigned char* m_faceShown;		// per cell: already revealed by the rain
	float* m_wipeY;					// clear phase: row of the clearing drop per column
	float* m_wipeSpeed;
	DWORD m_facesStart;				// timeGetTime() at show start, 0 = not running
	bool  m_facesClearing;
	bool  m_facesDone;				// this screen is cleared and waits for the others
	static int s_facesDoneCount;	// Clone mode: screens that finished clearing
};

#endif // !defined(AFX_SHOW_H__7CACA21A_0638_410E_A20B_B4508D0835AD__INCLUDED_)
