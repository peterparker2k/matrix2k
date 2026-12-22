// FacesPage.h: "Faces" tab of the settings dialog with the route editor.
// Included only by ScreensaverApp.cpp.
//////////////////////////////////////////////////////////////////////
#ifndef FACESPAGE_H_INCLUDED
#define FACESPAGE_H_INCLUDED

#include <windows.h>
#include <windowsx.h>
#include <prsht.h>
#include "resource.h"
#include "Matrix/FaceCamera.h"
#include "Matrix/Registry.h"
#include "Matrix/Screen.h"		// layout of sprites.bmp

#define FACE_EDITOR_CLASS	"MatrixFaceEditor"
#define FACE_MAX_POINTS		20
#define FACE_R_NEW			36.0f
#define FACE_R_MIN			5.0f
#define FACE_R_MAX			96.0f
#define FACE_R_COARSE		12.0f	// below this the picture gets too coarse (orange)
#define FACE_GRAB			9		// pixels around a cross that grab the point
#ifndef WM_MOUSEWHEEL
#define WM_MOUSEWHEEL		0x020A
#endif

// screen shape the show will have, for the rectangles in the editor
float facesAspect();	// in ScreensaverApp.cpp

static struct FaceEditor
{
	std::vector<FacePoint> pts;
	int   sel, drag;			// selected / dragged point, -1 = none
	float grabX, grabY;
	bool  preview;
	FaceCamera cam;
	HBITMAP sheet;
	float s, ox, oy;			// picture px -> control px
} g_ed;

static void edLayout(HWND h)
{
	RECT rc; GetClientRect(h,&rc);
	// a margin around the picture, because views may reach over its edge
	g_ed.s=std::min(rc.right/(PICTURE_W+36.0f), rc.bottom/(PICTURE_H+20.0f));
	g_ed.ox=(rc.right -PICTURE_W*g_ed.s)/2;
	g_ed.oy=(rc.bottom-PICTURE_H*g_ed.s)/2;
}
static int edX(float x){ return (int)floorf(g_ed.ox+x*g_ed.s+0.5f); }
static int edY(float y){ return (int)floorf(g_ed.oy+y*g_ed.s+0.5f); }

static int edHit(int mx, int my)
{
	int best=-1, bestD=FACE_GRAB*FACE_GRAB+1;
	for (int i=0;i<(int)g_ed.pts.size();i++){
		int dx=mx-edX(g_ed.pts[i].x), dy=my-edY(g_ed.pts[i].y);
		if (dx*dx+dy*dy<bestD){ bestD=dx*dx+dy*dy; best=i; }
	}
	return best;
}

static void edStopPreview(HWND h)
{
	if (!g_ed.preview) return;
	g_ed.preview=false;
	KillTimer(h,1);
	SetDlgItemText(GetParent(h),IDC_FACE_PREVIEW,"Preview path");
	InvalidateRect(h,NULL,FALSE);
}

static void edPaint(HWND h, HDC target)
{
	RECT rc; GetClientRect(h,&rc);
	edLayout(h);
	HDC dc=CreateCompatibleDC(target);
	HBITMAP buf=CreateCompatibleBitmap(target,rc.right,rc.bottom);
	HGDIOBJ oldBuf=SelectObject(dc,buf);
	FillRect(dc,&rc,(HBRUSH)GetStockObject(BLACK_BRUSH));

	if (g_ed.sheet){
		HDC src=CreateCompatibleDC(target);
		HGDIOBJ oldSrc=SelectObject(src,g_ed.sheet);
		SetStretchBltMode(dc,HALFTONE);
		SetBrushOrgEx(dc,0,0,NULL);
		StretchBlt(dc,edX(0),edY(0),edX(PICTURE_W)-edX(0),edY(PICTURE_H)-edY(0),
		           src,0,PICTURE_Y,PICTURE_W,PICTURE_H,SRCCOPY);
		SelectObject(src,oldSrc);
		DeleteDC(src);
	}

	HGDIOBJ oldFont=SelectObject(dc,GetStockObject(ANSI_VAR_FONT));
	HGDIOBJ oldBrush=SelectObject(dc,GetStockObject(NULL_BRUSH));
	SetBkMode(dc,TRANSPARENT);
	float aspect=facesAspect();
	if (g_ed.preview){
		// the moving view, tilted like in the show
		float a=g_ed.cam.angle*3.14159265f/180, ca=cosf(a), sa=sinf(a);
		float hw=g_ed.cam.w/2, hh=hw/aspect;
		const float kx[4]={-1,1,1,-1}, ky[4]={-1,-1,1,1};
		POINT p[4];
		for (int i=0;i<4;i++){
			float dx=kx[i]*hw, dy=ky[i]*hh;
			p[i].x=edX(g_ed.cam.x+dx*ca-dy*sa);
			p[i].y=edY(g_ed.cam.y+dx*sa+dy*ca);
		}
		HPEN pen=CreatePen(PS_SOLID,2,RGB(0,255,0));
		HGDIOBJ old=SelectObject(dc,pen);
		Polygon(dc,p,4);
		SelectObject(dc,old);
		DeleteObject(pen);
	}else{
		float full=FaceCamera::fullWidth(PICTURE_W,PICTURE_H,aspect);
		for (int i=0;i<(int)g_ed.pts.size();i++){
			const FacePoint& p=g_ed.pts[i];
			float hw=FaceCamera::viewWidth(p.r,aspect,full)/2, hh=hw/aspect;
			COLORREF col= p.r<FACE_R_COARSE ? RGB(255,150,0) : (i==g_ed.sel ? RGB(0,255,0) : RGB(0,150,0));
			HPEN pen=CreatePen(PS_SOLID,1,col);
			HPEN red=CreatePen(PS_SOLID,2,RGB(255,0,0));
			HGDIOBJ old=SelectObject(dc,pen);
			Rectangle(dc,edX(p.x-hw),edY(p.y-hh),edX(p.x+hw)+1,edY(p.y+hh)+1);
			Ellipse(dc,edX(p.x-p.r),edY(p.y-p.r),edX(p.x+p.r)+1,edY(p.y+p.r)+1);
			SelectObject(dc,red);
			int cx=edX(p.x), cy=edY(p.y);
			MoveToEx(dc,cx-5,cy-5,NULL); LineTo(dc,cx+6,cy+6);
			MoveToEx(dc,cx+5,cy-5,NULL); LineTo(dc,cx-6,cy+6);
			SelectObject(dc,old);
			DeleteObject(pen);
			DeleteObject(red);
			char num[8]; int len=wsprintf(num,"%d",i+1);
			SetTextColor(dc,RGB(0,0,0));     TextOut(dc,cx+10,cy-6,num,len);
			SetTextColor(dc,RGB(255,255,0)); TextOut(dc,cx+9,cy-7,num,len);
		}
	}
	SelectObject(dc,oldBrush);
	SelectObject(dc,oldFont);
	BitBlt(target,0,0,rc.right,rc.bottom,dc,0,0,SRCCOPY);
	SelectObject(dc,oldBuf);
	DeleteObject(buf);
	DeleteDC(dc);
}

static LRESULT CALLBACK FaceEditorProc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
	switch (msg)
	{
	case WM_ERASEBKGND:
		return 1;
	case WM_PAINT:
		{
			PAINTSTRUCT ps;
			HDC dc=BeginPaint(h,&ps);
			edPaint(h,dc);
			EndPaint(h,&ps);
		}
		return 0;
	case WM_TIMER:
		g_ed.cam.update(GetTickCount());
		InvalidateRect(h,NULL,FALSE);
		return 0;
	case WM_LBUTTONDOWN:			// grab a point or add a new one
		{
			SetFocus(h);
			edStopPreview(h);
			edLayout(h);
			int mx=GET_X_LPARAM(lp), my=GET_Y_LPARAM(lp);
			float x=(mx-g_ed.ox)/g_ed.s, y=(my-g_ed.oy)/g_ed.s;
			int i=edHit(mx,my);
			if (i<0){
				if (x<0 || y<0 || x>=PICTURE_W || y>=PICTURE_H) return 0;
				if (g_ed.pts.size()>=FACE_MAX_POINTS){ MessageBeep(MB_OK); return 0; }
				FacePoint p; p.x=x; p.y=y;
				p.r= g_ed.sel>=0 ? g_ed.pts[g_ed.sel].r : FACE_R_NEW;
				g_ed.pts.push_back(p);
				i=(int)g_ed.pts.size()-1;
			}
			g_ed.sel=g_ed.drag=i;
			g_ed.grabX=g_ed.pts[i].x-x;
			g_ed.grabY=g_ed.pts[i].y-y;
			SetCapture(h);
			InvalidateRect(h,NULL,FALSE);
		}
		return 0;
	case WM_MOUSEMOVE:
		if (g_ed.drag>=0){
			FacePoint& p=g_ed.pts[g_ed.drag];
			p.x=(GET_X_LPARAM(lp)-g_ed.ox)/g_ed.s+g_ed.grabX;
			p.y=(GET_Y_LPARAM(lp)-g_ed.oy)/g_ed.s+g_ed.grabY;
			p.x=std::max(0.0f,std::min(p.x,PICTURE_W-1.0f));
			p.y=std::max(0.0f,std::min(p.y,PICTURE_H-1.0f));
			InvalidateRect(h,NULL,FALSE);
		}
		return 0;
	case WM_LBUTTONUP:
		if (g_ed.drag>=0) ReleaseCapture();
		return 0;
	case WM_CAPTURECHANGED:
		g_ed.drag=-1;
		return 0;
	case WM_RBUTTONDOWN:			// delete
		{
			if (g_ed.drag>=0) return 0;
			edStopPreview(h);
			edLayout(h);
			int i=edHit(GET_X_LPARAM(lp),GET_Y_LPARAM(lp));
			if (i>=0){
				g_ed.pts.erase(g_ed.pts.begin()+i);
				g_ed.sel=-1;
				InvalidateRect(h,NULL,FALSE);
			}
		}
		return 0;
	case WM_MOUSEWHEEL:				// radius of the point under the mouse, else the selected one
		{
			edStopPreview(h);
			edLayout(h);
			POINT m={GET_X_LPARAM(lp),GET_Y_LPARAM(lp)};
			ScreenToClient(h,&m);
			int i= g_ed.drag>=0 ? g_ed.drag : edHit(m.x,m.y);
			if (i<0) i=g_ed.sel;
			if (i>=0){
				g_ed.sel=i;
				float r=g_ed.pts[i].r + 2.0f*(short)HIWORD(wp)/WHEEL_DELTA;
				g_ed.pts[i].r=std::max(FACE_R_MIN,std::min(r,FACE_R_MAX));
				InvalidateRect(h,NULL,FALSE);
			}
		}
		return 0;
	case WM_DESTROY:
		KillTimer(h,1);
		g_ed.preview=false;
		break;
	}
	return DefWindowProc(h,msg,wp,lp);
}

// numbers may be typed with a comma or a point
static float dlgNumber(HWND dlg, int id, float lo, float hi, float fallback)
{
	char t[32]=""; float v;
	GetDlgItemText(dlg,id,t,sizeof(t));
	for (char* p=t;*p;p++) if (*p==',') *p='.';
	if (sscanf(t,"%f",&v)!=1) v=fallback;
	return v<lo ? lo : (v>hi ? hi : v);
}

static void facesToDlg(HWND dlg)		// settings -> controls
{
	char t[32];
	g_ed.pts=FaceCamera::parse(CRegistry::FacePoints);
	g_ed.sel=g_ed.drag=-1;
	SendDlgItemMessage(dlg,IDC_FACE_MODE,CB_SETCURSEL,CRegistry::FaceMode,0);
	CheckDlgButton(dlg,IDC_FACE_TILT,CRegistry::FaceTilt ? BST_CHECKED : BST_UNCHECKED);
	sprintf(t,"%d",CRegistry::FaceSeconds);           SetDlgItemText(dlg,IDC_FACE_SECONDS,t);
	sprintf(t,"%.1f",CRegistry::FaceHoldMs/1000.0f);  SetDlgItemText(dlg,IDC_FACE_HOLD,t);
	InvalidateRect(GetDlgItem(dlg,IDC_FACE_EDITOR),NULL,FALSE);
}

static int   dlgMode(HWND dlg){ int m=(int)SendDlgItemMessage(dlg,IDC_FACE_MODE,CB_GETCURSEL,0,0); return m<0?0:m; }
static bool  dlgTilt(HWND dlg){ return IsDlgButtonChecked(dlg,IDC_FACE_TILT)==BST_CHECKED; }
static float dlgHold(HWND dlg){ return dlgNumber(dlg,IDC_FACE_HOLD,0,20,CRegistry::FaceHoldMs/1000.0f)*1000; }

static void facesFromDlg(HWND dlg)		// controls -> settings
{
	CRegistry::FacePoints=FaceCamera::format(g_ed.pts);
	CRegistry::FaceMode=dlgMode(dlg);
	CRegistry::FaceTilt=dlgTilt(dlg);
	CRegistry::FaceHoldMs=(int)(dlgHold(dlg)+0.5f);
	CRegistry::FaceSeconds=(int)dlgNumber(dlg,IDC_FACE_SECONDS,FACE_SECONDS_MIN,FACE_SECONDS_MAX,(float)CRegistry::FaceSeconds);
}

static INT_PTR CALLBACK FacesPageProc(HWND dlg, UINT msg, WPARAM wp, LPARAM lp)
{
	HWND ed=GetDlgItem(dlg,IDC_FACE_EDITOR);
	switch (msg)
	{
	case WM_INITDIALOG:
		SendDlgItemMessage(dlg,IDC_FACE_MODE,CB_ADDSTRING,0,(LPARAM)"Mixed");
		SendDlgItemMessage(dlg,IDC_FACE_MODE,CB_ADDSTRING,0,(LPARAM)"Pan only");
		SendDlgItemMessage(dlg,IDC_FACE_MODE,CB_ADDSTRING,0,(LPARAM)"Zoom only");
		facesToDlg(dlg);
		return TRUE;
	case WM_COMMAND:
		switch (LOWORD(wp))
		{
		case IDC_FACE_DEFAULT:
			edStopPreview(ed);
			CRegistry::InitFaceDefaults();
			facesToDlg(dlg);
			return TRUE;
		case IDC_FACE_PREVIEW:
			if (g_ed.preview)
				edStopPreview(ed);
			else{
				g_ed.cam.setup(g_ed.pts,PICTURE_W,PICTURE_H,facesAspect(),dlgMode(dlg),dlgTilt(dlg),dlgHold(dlg));
				g_ed.preview=true;
				SetDlgItemText(dlg,IDC_FACE_PREVIEW,"Stop preview");
				SetTimer(ed,1,50,NULL);		// same frame rate as the show
				SendMessage(ed,WM_TIMER,1,0);
			}
			return TRUE;
		case IDC_FACE_MODE:
			if (HIWORD(wp)==CBN_SELCHANGE) edStopPreview(ed);
			return TRUE;
		case IDC_FACE_TILT:
			edStopPreview(ed);
			return TRUE;
		}
		break;
	case WM_NOTIFY:
		switch (((NMHDR*)lp)->code)
		{
		case PSN_SETACTIVE:			// Clone/Virtual may have changed on the other tab
			InvalidateRect(ed,NULL,FALSE);
			break;
		case PSN_KILLACTIVE:
			edStopPreview(ed);
			break;
		case PSN_APPLY:
			facesFromDlg(dlg);
			break;
		}
		break;
	}
	return FALSE;
}

static void registerFaceEditor()
{
	WNDCLASS wc; ZeroMemory(&wc,sizeof(wc));
	wc.lpfnWndProc=FaceEditorProc;
	wc.hInstance=GetModuleHandle(NULL);
	wc.hCursor=LoadCursor(NULL,IDC_CROSS);
	wc.lpszClassName=FACE_EDITOR_CLASS;
	RegisterClass(&wc);
	g_ed.sel=g_ed.drag=-1;
	g_ed.preview=false;
	if (!g_ed.sheet)
		g_ed.sheet=(HBITMAP)LoadImage(GetModuleHandle(NULL),MAKEINTRESOURCE(IDB_SPRITES),IMAGE_BITMAP,0,0,LR_CREATEDIBSECTION);
}

#endif
