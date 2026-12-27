// RainPage.h: "Rain" tab of the settings dialog: how the code rain behaves,
// with a small live preview. Included only by ScreensaverApp.cpp.
//////////////////////////////////////////////////////////////////////
#ifndef RAINPAGE_H_INCLUDED
#define RAINPAGE_H_INCLUDED

#include <windows.h>
#include <prsht.h>
#include <commctrl.h>
#include <stdio.h>
#include "resource.h"
#include "Matrix/PreviewRain.h"
#include "Matrix/Registry.h"

#define RAIN_TIMER		2
#define RAIN_FRAME_MS	25		// same frame rate as the show

// the six sliders: control, registry value, range, unit behind the number
static const struct { int id; int* value; int lo, hi; const char* unit; } RAIN_SLIDERS[]={
	{ IDC_RAIN_GLOW,	&CRegistry::RainGlow,		0, 100, "%" },
	{ IDC_RAIN_FADE,	&CRegistry::RainFade,		0, 100, "%" },
	{ IDC_RAIN_DIM,		&CRegistry::RainDim,		0, 100, "%" },
	{ IDC_RAIN_FLIP,	&CRegistry::RainFlip,		0, 100, "%" },
	{ IDC_RAIN_TWIN,	&CRegistry::RainTwin,		0, 100, "%" },
	{ IDC_RAIN_DENSITY,	&CRegistry::RainDensity,	1, FILM_DENSITY_MAX, "" },
};
#define RAIN_SLIDER_COUNT	((int)(sizeof(RAIN_SLIDERS)/sizeof(RAIN_SLIDERS[0])))
#define RAIN_VALUE_ID(slider)	((slider)+10)		// the number beside a slider

static PreviewRain g_rainPreview;	// the real rain engine on a small grid

static int rainSlider(HWND dlg, int i)
{
	return (int)SendDlgItemMessage(dlg,RAIN_SLIDERS[i].id,TBM_GETPOS,0,0);
}

static bool rainClassic(HWND dlg)
{
	return IsDlgButtonChecked(dlg,IDC_RAIN_1999)==BST_CHECKED;
}

// numbers beside the sliders; the sliders belong to the film rain only
static void rainShowValues(HWND dlg)
{
	bool film=!rainClassic(dlg);
	for (int i=0;i<RAIN_SLIDER_COUNT;i++){
		char t[16];
		sprintf(t,"%d%s",rainSlider(dlg,i),RAIN_SLIDERS[i].unit);
		SetDlgItemText(dlg,RAIN_VALUE_ID(RAIN_SLIDERS[i].id),t);
		EnableWindow(GetDlgItem(dlg,RAIN_SLIDERS[i].id),film);
		EnableWindow(GetDlgItem(dlg,RAIN_VALUE_ID(RAIN_SLIDERS[i].id)),film);
	}
}

static void rainToDlg(HWND dlg)			// settings -> controls
{
	for (int i=0;i<RAIN_SLIDER_COUNT;i++)
		SendDlgItemMessage(dlg,RAIN_SLIDERS[i].id,TBM_SETPOS,TRUE,*RAIN_SLIDERS[i].value);
	CheckDlgButton(dlg,IDC_RAIN_1999,CRegistry::MatrixShow[REGISTRY_RAIN_1999] ? BST_CHECKED : BST_UNCHECKED);
	rainShowValues(dlg);
}

static void rainFromDlg(HWND dlg)		// controls -> settings
{
	for (int i=0;i<RAIN_SLIDER_COUNT;i++)
		*RAIN_SLIDERS[i].value=rainSlider(dlg,i);
	CRegistry::MatrixShow[REGISTRY_RAIN_1999]=rainClassic(dlg);
}

static void rainPaintPreview(HWND dlg)
{
	FilmRainSettings s={ rainSlider(dlg,0), rainSlider(dlg,1), rainSlider(dlg,2),
	                     rainSlider(dlg,3), rainSlider(dlg,4), rainSlider(dlg,5) };
	HWND preview=GetDlgItem(dlg,IDC_RAIN_PREVIEW);
	RECT rc;
	GetClientRect(preview,&rc);
	HDC hdc=GetDC(preview);
	g_rainPreview.paint(hdc,rc.right,rc.bottom,s,rainClassic(dlg));
	ReleaseDC(preview,hdc);
}

// mouse-over hint on a control that is switched on
static void rainAddHint(HWND dlg, int id, const char* text)
{
	HWND tip=CreateWindowEx(WS_EX_TOPMOST,TOOLTIPS_CLASSA,NULL,WS_POPUP|TTS_NOPREFIX|TTS_ALWAYSTIP,
	                        CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,
	                        dlg,NULL,GetModuleHandle(NULL),NULL);
	if (!tip) return;
	SendMessage(tip,TTM_SETMAXTIPWIDTH,0,260);			// wrap long texts
	SendMessage(tip,TTM_SETDELAYTIME,TTDT_AUTOPOP,15000);
	TOOLINFOA ti;
	ZeroMemory(&ti,sizeof(ti));
	ti.cbSize=TTTOOLINFOA_V1_SIZE;
	ti.uFlags=TTF_SUBCLASS|TTF_IDISHWND;
	ti.hwnd=dlg;
	ti.uId=(UINT_PTR)GetDlgItem(dlg,id);
	ti.lpszText=(char*)text;
	SendMessage(tip,TTM_ADDTOOLA,0,(LPARAM)&ti);
}

static INT_PTR CALLBACK RainPageProc(HWND dlg, UINT msg, WPARAM wp, LPARAM lp)
{
	switch (msg)
	{
	case WM_INITDIALOG:
		{
			for (int i=0;i<RAIN_SLIDER_COUNT;i++){
				SendDlgItemMessage(dlg,RAIN_SLIDERS[i].id,TBM_SETRANGE,FALSE,MAKELONG(RAIN_SLIDERS[i].lo,RAIN_SLIDERS[i].hi));
				SendDlgItemMessage(dlg,RAIN_SLIDERS[i].id,TBM_SETPAGESIZE,0,RAIN_SLIDERS[i].hi>20 ? 5 : 1);
			}
			rainToDlg(dlg);
			rainAddHint(dlg,IDC_RAIN_1999,
				"The original rain of this screensaver. Written in 1999 after seeing the film once in the cinema, "
				"so the characters fall with their string. In the film they stand still.");
		}
		return TRUE;
	case WM_HSCROLL:				// a slider was moved
		rainShowValues(dlg);
		return TRUE;
	case WM_TIMER:
		if (wp==RAIN_TIMER){
			rainPaintPreview(dlg);
			return TRUE;
		}
		break;
	case WM_DRAWITEM:				// the timer paints the preview
		if (wp==IDC_RAIN_PREVIEW)
			return TRUE;
		break;
	case WM_COMMAND:
		switch (LOWORD(wp))
		{
		case IDC_RAIN_1999:
			rainShowValues(dlg);
			return TRUE;
		case IDC_RAIN_DEFAULT:
			CRegistry::InitRainDefaults();
			rainToDlg(dlg);
			return TRUE;
		}
		break;
	case WM_NOTIFY:
		switch (((NMHDR*)lp)->code)
		{
		case PSN_SETACTIVE:
			SetTimer(dlg,RAIN_TIMER,RAIN_FRAME_MS,NULL);
			break;
		case PSN_KILLACTIVE:
			KillTimer(dlg,RAIN_TIMER);
			rainFromDlg(dlg);		// "Restore defaults" on another tab must not lose them
			break;
		case PSN_APPLY:
			rainFromDlg(dlg);
			break;
		}
		break;
	case WM_DESTROY:
		KillTimer(dlg,RAIN_TIMER);
		break;
	}
	return FALSE;
}

#endif
