// MatrixWindow.cpp: implementation of the MatrixWindow class.
//
//////////////////////////////////////////////////////////////////////
#include "MatrixWindow.h"

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

MatrixWindow::MatrixWindow()
{
	ilter=0;
	Screen=NULL;
	Sprites=NULL;
}

MatrixWindow::~MatrixWindow()
{

}

void MatrixWindow::paint(HDC /*hdc*/)
{
	UpdateFunction(ilter++);
}
void MatrixWindow::paintFirstFrame(HDC /*hdc*/)
{
	RECT bildschirm;
	GetClientRect(this->hWnd,&bildschirm);
	loadGFX(this->hWnd,bildschirm.right,bildschirm.bottom);
}
void MatrixWindow::paintPreview(HDC hdc)
{
	RECT rc;
	GetClientRect(hWnd,&rc);
	Preview.paint(hdc,rc.right,rc.bottom,CRegistry::RainSettings(),CRegistry::MatrixShow[REGISTRY_RAIN_1999]!=0);
}
void MatrixWindow::paintPreviewFirstFrame(HDC hdc)
{
	paintPreview(hdc);
}


void MatrixWindow::UpdateFunction(int dTime)
{
	Screen->TheMatrixShow(dTime);
	Screen->ShowScreen(hWnd, Sprites, dTime%CURSOR_PHASES, screen_index);	// Zeigt den Textbildschirm an....
}

void MatrixWindow::loadGFX(HWND GMainHwnd, int wid, int hei)
{
	HANDLE bmap=LoadImage(GetModuleHandle(NULL),MAKEINTRESOURCE(IDB_SPRITES),IMAGE_BITMAP, 0,0,0);
	HDC dc=GetDC(GMainHwnd);
	Sprites=CreateCompatibleDC(dc);
	SelectObject(Sprites,bmap);
	ReleaseDC(GMainHwnd, dc);

	Screen=new Show(wid/CHARWIDTH,hei/CHARHEIGHT);
	Screen->transformMultiScreen();
}
