// PreviewRain.h: the code rain in small, for the preview monitor in the Windows
// screensaver settings and for the "Rain" tab of our own settings. It is the
// real rain engine on a small grid. Real glyphs would be far too big there, so
// every character is a pattern of 2x2 pixels.
//////////////////////////////////////////////////////////////////////
#ifndef PREVIEWRAIN_H_INCLUDED
#define PREVIEWRAIN_H_INCLUDED

#include <windows.h>
#include <vector>
#include "FilmRain.h"
#include "Screen.h"		// for the colours

class PreviewRain
{
public:
	// Draws one frame; w and h are the size of the preview window.
	// classic: the 1999 rain, where the characters fall with their string.
	void paint(HDC hdc, int w, int h, FilmRainSettings s, bool classic)
	{
		if (w<=0 || h<=0) return;
		if (w!=m_w || h!=m_h) init(w,h);
		if (classic){					// the 1999 rain knows none of these
			s.glow=100;
			s.fade=s.dim=s.flip=s.twin=0;
			s.density=FILM_DENSITY_MAX;
		}
		m_rain.step(s);
		m_pixels.assign(m_pixW*m_pixH,0);
		for (int y=0;y<m_rows;y++)
			for (int x=0;x<m_cols;x++){
				int level=m_rain.level(x,y);
				if (level==FilmRain::NONE) continue;
				int bits=m_rain.glyph(x,y)+1;
				if (classic){
					int k=m_rain.rowsBehindHead(x,y);
					bits=(x*31+k*17)%15+1;			// depends on the place in the string, not on the cell
					level= k==0 ? LEVELS-1 : 7;
				}
				DWORD colour=CScreen::LevelColour(level,15);
				for (int i=0;i<4;i++){
					int px=x*CELL+(i&1), py=y*CELL+(i>>1);
					if ((bits>>i&1) && px<m_pixW && py<m_pixH)
						m_pixels[py*m_pixW+px]=colour;
				}
			}
		BITMAPINFO bi; ZeroMemory(&bi,sizeof(bi));
		bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
		bi.bmiHeader.biWidth=m_pixW;
		bi.bmiHeader.biHeight=-m_pixH;		// top-down
		bi.bmiHeader.biPlanes=1;
		bi.bmiHeader.biBitCount=32;
		bi.bmiHeader.biCompression=BI_RGB;
		StretchDIBits(hdc,0,0,m_pixW*m_zoom,m_pixH*m_zoom,0,0,m_pixW,m_pixH,
		              &m_pixels[0],&bi,DIB_RGB_COLORS,SRCCOPY);
	}

private:
	enum { CELL=3 };				// 2x2 pixels and a gap
	FilmRain m_rain;
	int m_w=0, m_h=0, m_zoom=1;		// zoom: whole-number enlargement for big previews
	int m_pixW=0, m_pixH=0, m_cols=0, m_rows=0;
	std::vector<DWORD> m_pixels;

	void init(int w, int h)
	{
		m_w=w; m_h=h;
		m_zoom=w/250+1;
		m_pixW=(w+m_zoom-1)/m_zoom;
		m_pixH=(h+m_zoom-1)/m_zoom;
		m_cols=m_pixW/CELL+1;
		m_rows=m_pixH/CELL+1;
		m_rain.init(m_cols,m_rows,15);		// 15 patterns: every 2x2 pattern but the empty one
		m_rain.restart(60,m_rows/90.0f,m_rows/30.0f);
	}
};

#endif
