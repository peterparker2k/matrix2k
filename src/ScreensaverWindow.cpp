// ScreensaverWindow.cpp: implementation of the ScreensaverWindow class.
//
//////////////////////////////////////////////////////////////////////

#include "ScreensaverWindow.h"
#include "ScreensaverApp.h"
#include <math.h>
//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

ScreensaverWindow::ScreensaverWindow()
{
	iTimerRate=25;
	idTimer=0;
	isFirstFrame=true;
	iScreensaverMode=0;
	binfo=NULL;
	mem=NULL;
	mousePos.x=-1;
	mousePos.y=-1;
}

ScreensaverWindow::~ScreensaverWindow()
{

}

void ScreensaverWindow::paint(HDC /*hdc*/)
{
}
void ScreensaverWindow::paintFirstFrame(HDC hdc)
{
		SetDIBitsToDevice(hdc,
				0,
				0,
				rctPosition.right,
				rctPosition.bottom,
				0,0,
				0,
				rctPosition.bottom,
				mem,binfo,DIB_RGB_COLORS);
}
void ScreensaverWindow::paintPreview(HDC /*hdc*/)
{
}
void ScreensaverWindow::paintPreviewFirstFrame(HDC hdc)
{
	paintFirstFrame(hdc);
}

LRESULT ScreensaverWindow::windowProc(HWND hwnd,  UINT uMsg,   WPARAM wParam,  LPARAM lParam )
{
  switch (uMsg)
  {
	  case WM_CREATE:
	  {
	      idTimer=SetTimer(hwnd,0,iTimerRate,NULL);
	  } break;
	  case WM_TIMER:
	  {
			HDC dc= GetDC(hwnd);
			if (isFirstFrame){
				switch (iScreensaverMode)
				{
					case SS_MODE_PREVIEW:
						paintPreviewFirstFrame(dc);
					break;
					case SS_MODE_SAVER:
						paintFirstFrame(dc);
						break;
				}
				isFirstFrame=false;
			}else{
				switch (iScreensaverMode)
				{
					case SS_MODE_PREVIEW:
						paintPreview(dc);
					break;
					case SS_MODE_SAVER:
						paint(dc);
					break;
				}
			}
			ReleaseDC(hwnd, dc);
	  } break;

	  case WM_MOUSEMOVE:
		{
			if (iScreensaverMode!=SS_MODE_SAVER)
				break;
			if (mousePos.x==-1 && mousePos.y==-1)
			{
				mousePos.x = LOWORD(lParam);  // horizontal position of cursor
				mousePos.y = HIWORD(lParam);  // vertical position of cursor
				break;
			}else{
				int PosX = LOWORD(lParam);
				int PosY = HIWORD(lParam);
				if (abs(mousePos.x-PosX)<1 && abs(mousePos.y-PosY)<1)
					break;
			}
		}
		// the mouse was moved:
		// fall through
 	  case WM_MBUTTONDOWN:
	  case WM_RBUTTONDOWN:
	  case WM_LBUTTONDOWN:
	  case WM_KEYDOWN:
	  case WM_SYSKEYDOWN:
	  case WM_CHAR:
	  case WM_CLOSE:
			if (iScreensaverMode==SS_MODE_PREVIEW)
				break;
			DestroyWindow(hwnd);
			return 0;
	  case WM_DESTROY:
			PostQuitMessage(0);
			if (idTimer!=0)
				KillTimer(hwnd,idTimer);
			idTimer=0;

	}
	LRESULT retVal=DefWindowProc(hwnd, uMsg, wParam, lParam);
	return retVal;
}

void ScreensaverWindow::setScreensaverMode(int i)
{
	iScreensaverMode=i;
}
///////////////////////////////////////////////////////////////////////////////////////////////
