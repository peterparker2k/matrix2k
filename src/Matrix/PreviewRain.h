// PreviewRain.h: code rain for the small preview monitor in the Windows
// screensaver settings. Real glyphs would be far too big there, so every
// "character" is a random pattern of 2x2 pixels.
//////////////////////////////////////////////////////////////////////
#ifndef PREVIEWRAIN_H_INCLUDED
#define PREVIEWRAIN_H_INCLUDED

#include <windows.h>
#include <stdlib.h>
#include <vector>
#include "Screen.h"		// for the colours

class PreviewRain
{
public:
	// draws one frame; w and h are the size of the preview window
	void paint(HDC hdc, int w, int h)
	{
		if (w<=0 || h<=0) return;
		if (w!=m_w || h!=m_h) init(w,h);
		m_pixels.assign(m_pixW*m_pixH,0);
		for (int x=0;x<m_cols;x++){
			Drop& d=m_drops[x];
			int before=(int)d.head;
			d.head+=d.speed;
			for (int y=before+1;y<=(int)d.head;y++)		// new characters under the head
				if (y>=0 && y<m_rows) m_cells[y*m_cols+x]=pattern();
			for (int i=0;i<d.length;i++){
				int y=(int)d.head-i;
				if (y<0 || y>=m_rows) continue;
				if (rand()%60==0) m_cells[y*m_cols+x]=pattern();
				// bright head, then a trail that fades to black
				int level= i==0 ? LEVELS-1 : (LEVELS-4)*(d.length-i)/d.length;
				drawCell(x,y,m_cells[y*m_cols+x],CScreen::LevelColour(level,15));
			}
			if ((int)d.head-d.length>=m_rows) restart(d,rand()%10);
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
	struct Drop { float head, speed; int length; };
	int m_w=0, m_h=0, m_zoom=1;		// zoom: whole-number enlargement for big previews
	int m_pixW=0, m_pixH=0, m_cols=0, m_rows=0;
	std::vector<DWORD> m_pixels;
	std::vector<unsigned char> m_cells;		// 4 bits per cell, one per pixel
	std::vector<Drop> m_drops;

	static unsigned char pattern(){ return (unsigned char)(1+rand()%15); }	// never empty

	void restart(Drop& d, int delay)
	{
		d.head=(float)-delay;
		d.speed=0.25f+(rand()%75)/100.0f;		// rows per frame
		d.length=m_rows/3+rand()%(m_rows/2+1)+2;
	}

	void init(int w, int h)
	{
		srand(GetTickCount());
		m_w=w; m_h=h;
		m_zoom=w/200+1;
		m_pixW=(w+m_zoom-1)/m_zoom;
		m_pixH=(h+m_zoom-1)/m_zoom;
		m_cols=m_pixW/CELL+1;
		m_rows=m_pixH/CELL+1;
		m_cells.assign(m_cols*m_rows,0);
		m_drops.resize(m_cols);
		for (int x=0;x<m_cols;x++) restart(m_drops[x],rand()%m_rows);
	}

	void drawCell(int cx, int cy, unsigned char bits, DWORD colour)
	{
		for (int i=0;i<4;i++){
			int x=cx*CELL+(i&1), y=cy*CELL+(i>>1);
			if ((bits>>i&1) && x<m_pixW && y<m_pixH)
				m_pixels[y*m_pixW+x]=colour;
		}
	}
};

#endif
