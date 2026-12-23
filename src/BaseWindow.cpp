// BaseWindow.cpp: Implementierung der Klasse BaseWindow.
//
// Makes a simple Window
//////////////////////////////////////////////////////////////////////
#include "BaseWindow.h"

//////////////////////////////////////////////////////////////////////
// Konstruktion/Destruktion
//////////////////////////////////////////////////////////////////////

bool BaseWindow::isRegistered=false;

BaseWindow::BaseWindow()
{
	hWnd=parentHWND=NULL;		// Handle Window
	screen_index=0;
	rctPosition.left=64;rctPosition.top=64;
	rctPosition.right=320;rctPosition.bottom=240;
	dwExStyle = WS_EX_TOOLWINDOW | WS_EX_TOPMOST;
	dwStyle	  = WS_POPUP;
	registerWindow();
}

BaseWindow::~BaseWindow()
{
	if (hWnd)
		DestroyWindow(hWnd);
}

HWND BaseWindow::getWindowHandle()
{
	return hWnd;
}

void BaseWindow::setParentHandle(HWND h)
{
	parentHWND=h;
	dwStyle		=WS_CHILD ;
	GetClientRect(parentHWND,&rctPosition);
}

RECT BaseWindow::getPosition()
{
	GetWindowRect(hWnd,&rctPosition);
	return rctPosition;
}

void BaseWindow::setPosition(RECT pos)
{
	rctPosition=pos;
	if (hWnd)
		SetWindowPos(hWnd,HWND_TOP,rctPosition.left,rctPosition.top, rctPosition.right,rctPosition.bottom,SWP_NOZORDER|SWP_SHOWWINDOW);
}

DWORD BaseWindow::getStyle(bool getExStyle)
{
	return (getExStyle? dwExStyle:dwStyle) ;
}

void BaseWindow::setStyles(DWORD exStyle, DWORD style)
{
	if((int)exStyle!=-1)
		dwExStyle=exStyle;
	if((int)style!=-1)
		dwStyle=style;
}

bool BaseWindow::registerWindow()
{
	if (!isRegistered){
		HINSTANCE		hInstance;
		WNDCLASSEX		wc;
		hInstance		= GetModuleHandle(NULL);		// Grab An Instance For Our Window
		wc.cbSize		= sizeof(WNDCLASSEX);
		wc.style		= CS_HREDRAW | CS_VREDRAW | CS_OWNDC;	// Redraw On Size, And Own DC For Window
		wc.lpfnWndProc		= staticWndProc;			// WndProc Handles Messages
		wc.cbClsExtra		= 0;					// No Extra Window Data
		wc.cbWndExtra		= 0;					// No Extra Window Data
		wc.hInstance		= hInstance;				// Set The Instance
		wc.hIcon			= LoadIcon( hInstance, MAKEINTRESOURCE(IDI_ICON));
		wc.hIconSm			= LoadIcon( hInstance, MAKEINTRESOURCE(IDI_ICON));
		wc.hCursor			= NULL;//LoadCursor(hInstance, MAKEINTRESOURCE(IDC_CURSOR1) );
		wc.hbrBackground	= CreateSolidBrush(COLOR_BACKGROUND);					// No Background Required For GL
		wc.lpszMenuName		= NULL;//MAKEINTRESOURCE(IDR_MENU1);
		wc.lpszClassName	= "BaseWindow";				// Set The Class Name

		if (!RegisterClassEx(&wc))
		{
			MessageBox(NULL, "Failed to Register the WindowClass","WINDOWS ERROR", MB_OK|MB_ICONEXCLAMATION);
			isRegistered=false;
		}else {
			isRegistered=true;
		}
	}
	return isRegistered;
}

// TODO: TitleString into Basewindow::strTitle

bool BaseWindow::createWindow(int screen_index)
{
	this->screen_index = screen_index;
	// "this" goes along as lpParam, staticWndProc picks it up in WM_NCCREATE
	if (!(hWnd=CreateWindowEx(	dwExStyle,
								"BaseWindow",
								"Matrix-Screensaver",
								dwStyle,
								rctPosition.left,rctPosition.top,rctPosition.right,rctPosition.bottom,
								parentHWND,
								NULL,
								GetModuleHandle(NULL),
								this)))
	{
		MessageBox(NULL,"Window Creation Error.","ERROR",MB_OK|MB_ICONEXCLAMATION);
		return false;
	}

	ShowWindow(hWnd, SW_SHOW);
	SetForegroundWindow(hWnd);
	return true;
}

int BaseWindow::MessageLoop()
{
	MSG	msg;
	while (GetMessage(&msg,NULL,0,0))
	{
		TranslateMessage(&msg);
	    DispatchMessage(&msg);
	}
	return (msg.wParam);
}

LRESULT BaseWindow::windowProc(HWND hwnd,  UINT uMsg,   WPARAM wParam,  LPARAM lParam )
{
  switch (uMsg)
  {
  case WM_CLOSE:
		DestroyWindow(hwnd);
		break;
  case WM_DESTROY:
		PostQuitMessage(0);
  }
LRESULT retVal=DefWindowProc(hwnd, uMsg, wParam, lParam);
return retVal;
}

LRESULT CALLBACK BaseWindow::staticWndProc(HWND hwnd,  UINT uMsg,   WPARAM wParam,  LPARAM lParam )
{
	if (uMsg==WM_NCCREATE)		// remember which object this window belongs to
		SetWindowLongPtr(hwnd, GWLP_USERDATA, (LONG_PTR)((CREATESTRUCT*)lParam)->lpCreateParams);
	BaseWindow *w = (BaseWindow *) GetWindowLongPtr(hwnd, GWLP_USERDATA);
	if (!w)						// messages before WM_NCCREATE
		return DefWindowProc(hwnd, uMsg, wParam, lParam);
	// Redirect messages to the window procedure of the associated window
	return w->windowProc(hwnd, uMsg, wParam, lParam);
}
