// Screen.h: Schnittstelle für die Klasse CScreen.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_SCREEN_H__C8FAE5F3_3AF1_11D3_B83F_0000E8699C86__INCLUDED_)
#define AFX_SCREEN_H__C8FAE5F3_3AF1_11D3_B83F_0000E8699C86__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "StringLine.h"
#include "Registry.h"

#include <string>
#include <vector>

#define CHARWIDTH	16
#define CHARHEIGHT	24
#define CURSOR_PHASES	9		// animation steps of the blinking cursor

// --- font layout of sprites.bmp (16 grey levels) ---
// glyphs: 120 cells, FONT_COLS per row, in Translate() order
// (0..24 Matrix glyphs, 25.. normal characters)
#define FONT_COLS		17
#define FONT_GLYPHS		120
#define FONT_ROWS		((FONT_GLYPHS+FONT_COLS-1)/FONT_COLS)	// 8
#define FONT_W			(FONT_COLS*CHARWIDTH)					// 272
#define FONT_H			(FONT_ROWS*CHARHEIGHT)					// 192
// picture for the Faces show, below the glyphs
#define PICTURE_Y		FONT_H
#define PICTURE_W		272
#define PICTURE_H		191

// --- cell encoding: (glyph << LEVEL_BITS) | level ---
#define LEVEL_BITS		4
#define LEVELS			(1<<LEVEL_BITS)		// 16 brightness levels, 0 = darkest
#define LEVEL_MASK		(LEVELS-1)
// the shows use the old intensities 0..3: levels 7,8,11,15 have exactly their brightness
#define INTENSITY_TO_LEVEL(i)	((i)<=0 ? 7 : (i)==1 ? 8 : (i)==2 ? 11 : 15)
#define LEVEL_TO_INTENSITY(l)	((l)<=7 ? 0 : (l)<=10 ? 1 : (l)<=14 ? 2 : 3)
// cursor glyphs
#define GLYPH_CURSOR	114
#define GLYPH_CURSOR_END 116
#define GLYPH_SPACE		25		// Translate(' '): empty cell
#define MATRIX_GLYPHS	25		// glyphs 0..24 are Matrix glyphs

class CScreen
{
public:
	int GetIntensity(int x, int y);
	void SetLevel(int x, int y, int level);		// 0..LEVELS-1
	int GetLevel(int x, int y);
	static void  SetColour(COLORREF colour);		// colour of everything that is drawn from now on
	static DWORD LevelColour(int level, int grey);	// colour of a glyph pixel, grey 0..15
	void AddChar(int x,int y,int wert);
	int m_iCursor_Y;
	int m_iCursor_X;
	int GetChar(int x, int y);
	void SetCell(int x, int y, int cell);		// raw (glyph<<LEVEL_BITS)|level
	void SetIntensity(int x,int y, int hell);
	int GetWidth();
	int GetHeight();
	bool SetCrypto(bool newCrypto);
	void Print(int x, int y, std::string str,int intensity=0);
	void PrintLen(int x, int y, std::string str, int len,int intensity=-1);
	void VPrint(int x, int y, std::string str,int intensity=0);
	void ShowScreen(HWND wnd, HDC spriteDC, int cursorPhase, int screen_index);	// cursorPhase: 0..CURSOR_PHASES-1
	void Scroll(int Line);
	void Clear();
	virtual void transformMultiScreen();
	RECT clipRectangle(RECT src, RECT clip);
	void SetChar(int x, int y, int wert, int intensity=0);
	CScreen(int x, int y);
	virtual ~CScreen();

private:
	int* m_ptrMemory;
	// --- fast renderer: off-screen 32bpp buffer + dirty-cell tracking ---
	int*      m_ptrShown;      // what is currently in the back buffer per cell
	HDC       m_backDC;
	HBITMAP   m_backBmp;
	HGDIOBJ   m_backOld;
	DWORD*    m_backBits;      // Width*CHARWIDTH x Height*CHARHEIGHT, top-down
	DWORD*    m_fontBits;      // LEVELS coloured glyph sets, FONT_W x FONT_H each, stacked, 32bpp top-down
	int       m_fontW, m_fontH;
	bool      initRenderer(HWND wnd, HDC spriteDC);
	void      blitGlyph(int cx, int cy, int glyph, int level);
	RECT      m_flareArea;     // cells lit by flares in the previous frame
	RECT      flareCells();    // cells covered by the current flares
	void      blendFlares(const RECT& cells);
protected:
	// a streak of light over one text row, added to the picture for one frame only
	struct Flare {
		int   row;
		float x;				// brightest point, in pixels
		float left, right;		// reach to both sides, in pixels
		float strength;			// 0..1
	};
	std::vector<Flare> m_flares;
	RECT* UpdateArea;
	std::vector<RECT*> monitor_dimensions;
	bool IsVisible(int x, int y);
	bool m_bolCryptic;
	int Translate(int Zeichen);
	int Height;
	int Width;
};

#endif // !defined(AFX_SCREEN_H__C8FAE5F3_3AF1_11D3_B83F_0000E8699C86__INCLUDED_)
