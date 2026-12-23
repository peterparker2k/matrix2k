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
	Preview.paint(hdc,rc.right,rc.bottom);
}
void MatrixWindow::paintPreviewFirstFrame(HDC hdc)
{
	paintPreview(hdc);
}


void MatrixWindow::UpdateFunction(int dTime)
{
	Cursor.NextFrame();
	Screen->TheMatrixShow(dTime);
	Screen->ShowScreen(&Text, &Cursor, screen_index);	// Zeigt den Textbildschirm an....
}

void MatrixWindow::loadGFX(HWND GMainHwnd, int wid, int hei)
{
	HANDLE bmap=LoadImage(GetModuleHandle(NULL),MAKEINTRESOURCE(IDB_SPRITES),IMAGE_BITMAP, 0,0,0);
	HDC dc=GetDC(GMainHwnd);
	HDC src=CreateCompatibleDC(dc);
	SelectObject(src,bmap);
	ReleaseDC(GMainHwnd, dc);

	Screen=new Show(wid/CHARWIDTH,hei/CHARHEIGHT);
	Screen->transformMultiScreen();
	Team.destination=GMainHwnd;
	Team.sourceDC=src;
	Team.AddAnimationRect(0,PICTURE_Y,PICTURE_W,PICTURE_Y+PICTURE_H);	// Faces picture in sprites.bmp

	Text.destination=GMainHwnd;
	Text.sourceDC=src;

	Cursor.destination=GMainHwnd;
	Cursor.sourceDC=src;
	// 8 animation phases; CScreen::ShowScreen maps the frame to glyph and level
	for (int f=0; f<8; f++)
		Cursor.AddAnimationRect(0,0,CHARWIDTH,CHARHEIGHT);

}
