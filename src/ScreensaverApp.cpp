// ScreensaverApp.cpp: implementation of the ScreensaverApp class.
//
//////////////////////////////////////////////////////////////////////
#include "ScreensaverApp.h"
#include "FacesPage.h"
#include "Matrix/Colours.h"
#include <commdlg.h>
#include <shellapi.h>
#include <commctrl.h>

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////
	std::vector<MonitorInfo*> ScreensaverApp::vecDisplays;
	bool ScreensaverApp::isInitialized=false;

ScreensaverApp::ScreensaverApp()
{
	if (!isInitialized)
		initialize();
}

ScreensaverApp::~ScreensaverApp()
{
	for (unsigned int x=0;x<vecDisplays.size();x++)
	{
		delete[] vecDisplays[x]->bmapinfo;
		delete[] vecDisplays[x]->mem;
		delete vecDisplays[x];
	}
	isInitialized=false;
}

// is Called before Application runs and windows are showed up should be used to
// load settings, or Files
int ScreensaverApp::init()
{
	CRegistry::InitDefaults();
	CRegistry::ReadRegistry();
	CScreen::SetColour(chosenColour(CRegistry::Colour,CRegistry::CustomColour));
	return 0;
}


// is Called before Application exists should be used to
// save settings, and cleanup/ freeing Memory/Handles
int ScreensaverApp::exit()
{
	return 0;
}

int ScreensaverApp::run()
{

	int retVal=0;

	switch (iScreensaverMode)
	{
		case	SS_MODE_PREVIEW:	// PreviewWindow .........
		{
			RECT rcPos;

			GetClientRect(parentHwnd, &rcPos);
			vecDisplays[0]->Window.setStyles(0,0);
			vecDisplays[0]->Window.setParentHandle(parentHwnd);
			vecDisplays[0]->Window.setPosition(rcPos);
			vecDisplays[0]->Window.setScreensaverMode(iScreensaverMode);

			if (vecDisplays[0]->Window.createWindow(0))
				retVal=vecDisplays[0]->Window.MessageLoop();
		}
		break;
		case	SS_MODE_PASSWORD:	// Password is changing (only for old Win95/98ME)......
		{
			HINSTANCE mpr = LoadLibrary( "MPR.dll");

			typedef DWORD (FAR PASCAL *PWCHGPROC)( LPCTSTR, HWND, DWORD, LPVOID );

			if( mpr )
			{
				PWCHGPROC pwd = (PWCHGPROC)GetProcAddress( mpr, "PwdChangePasswordA" );
				if( pwd )
					pwd( TEXT("SCRSAVE"), parentHwnd, 0, NULL );
				FreeLibrary( mpr );
			}
		}	break;
		case	SS_MODE_SAVER:		// the full screen Screensaver is running........
		{
			if (!isSingleInstance())
				return retVal;

			if (CRegistry::MatrixShow[REGISTRY_CLONE])
			{
				for (unsigned int x=0;x<vecDisplays.size();x++)
				{
					vecDisplays[x]->Window.setScreensaverMode(iScreensaverMode);
					vecDisplays[x]->Window.createWindow(x);
				}
			} else {
				RECT rcAll;
				SetRect(&rcAll,0,0,0,0);
				for (unsigned int x=0;x<vecDisplays.size();x++)
				{
					RECT tmp=vecDisplays[x]->rcMonitor;
					tmp.bottom+=tmp.top;		// convert from x/y, w,h to x1/y1, x2/y2
					tmp.right+=tmp.left;
					if (tmp.left<rcAll.left)
						rcAll.left=tmp.left;
					if (tmp.top<rcAll.top)
						rcAll.top=tmp.top;
					if (tmp.right>rcAll.right)
						rcAll.right=tmp.right;
					if (tmp.bottom>rcAll.bottom)
						rcAll.bottom=tmp.bottom;
				}
				rcAll.bottom-=rcAll.top;
				rcAll.right-=rcAll.left;
				vecDisplays[0]->Window.setPosition(rcAll);
				vecDisplays[0]->Window.setScreensaverMode(iScreensaverMode);
				vecDisplays[0]->Window.createWindow(-1);
			}
		}
		retVal=vecDisplays[0]->Window.MessageLoop();

		break;
		case	SS_MODE_CONFIG:		// the configDlg will be shown...
			retVal=showSettings();
		break;
		default:
			return MessageBox(NULL,"No Screensaver-Mode Found","Screensaver",MB_OK);
	}

	return retVal;
}

// this is the static initialize phase is called via constructor
// Has to occur BEFORE init()
// manages to detect Multimonitorsystems, and ScreensaverMode..
void ScreensaverApp::initialize()
{
	iScreensaverMode=InterpreteCommandLine();

	BOOL	blnCloneMode=CRegistry::MatrixShow[REGISTRY_CLONE];

	EnumDisplayMonitors(GetDC(NULL),NULL,MonitorEnum, (LPARAM)&blnCloneMode);

	SetCursor(NULL);

}

void initDlg(HWND hDlg);
void readDlg(HWND hDlg);
static void updateTweaks(HWND hDlg);
static void addTweakHints(HWND hDlg);
static void showColour(HWND hDlg);
static void pickCustomColour(HWND hDlg);
static void drawColourStrip(const DRAWITEMSTRUCT* item);
static int s_colour, s_customColour;	// choice in the dialog, saved with OK

static bool s_settingsOk=false;		// OK was pressed

// width/height of what the show covers: all screens together in Virtual mode,
// the biggest screen in Clone mode
float facesAspect()
{
	std::vector<MonitorInfo*> displays=ScreensaverApp::getDisplays();
	RECT all={0,0,0,0};
	float bestArea=0, aspect=16/9.0f;
	for (unsigned int i=0;i<displays.size();i++){
		RECT m=displays[i]->rcMonitor;		// left, top, width, height
		if (m.right<=0 || m.bottom<=0) continue;
		if ((float)m.right*m.bottom>bestArea){
			bestArea=(float)m.right*m.bottom;
			aspect=(float)m.right/m.bottom;
		}
		RECT r={m.left,m.top,m.left+m.right,m.top+m.bottom};
		UnionRect(&all,&all,&r);
	}
	if (CRegistry::MatrixShow[REGISTRY_VIRTUAL] && all.bottom>all.top)
		aspect=(float)(all.right-all.left)/(all.bottom-all.top);
	return aspect;
}

// The settings are a property sheet with the tabs "General" and "Faces".
int ScreensaverApp::showSettings()
{
	// loaded by hand, so the project needs no extra library
	typedef INT_PTR (WINAPI *PROPSHEETFUNC)(LPCPROPSHEETHEADERA);
	HMODULE lib=LoadLibrary("comctl32.dll");
	PROPSHEETFUNC sheet= lib ? (PROPSHEETFUNC)(void*)GetProcAddress(lib,"PropertySheetA") : NULL;
	if (!sheet)
		return GetLastError();
	registerFaceEditor();
	FARPROC initControls=GetProcAddress(lib,"InitCommonControls");	// for the tooltips
	if (initControls)
		((void (WINAPI *)())(void*)initControls)();

	PROPSHEETPAGEA page[2];
	ZeroMemory(page,sizeof(page));
	for (int i=0;i<2;i++){
		page[i].hInstance=GetModuleHandle(NULL);
	}
	page[0].pszTemplate=MAKEINTRESOURCEA(IDD_DIALOG);
	page[0].pfnDlgProc=DialogProc;
	page[1].pszTemplate=MAKEINTRESOURCEA(IDD_FACES);
	page[1].pfnDlgProc=FacesPageProc;

	// pages one by one: this works with every version (size) of the structure
	typedef HPROPSHEETPAGE (WINAPI *CREATEPAGEFUNC)(LPCPROPSHEETPAGEA);
	CREATEPAGEFUNC createPage=(CREATEPAGEFUNC)(void*)GetProcAddress(lib,"CreatePropertySheetPageA");
	if (!createPage)
		return GetLastError();
	HPROPSHEETPAGE handle[2];
	for (int i=0;i<2;i++){
		page[i].dwSize=PROPSHEETPAGEA_V1_SIZE;
		handle[i]=createPage(&page[i]);
		if (!handle[i])
			return GetLastError();
	}

	PROPSHEETHEADERA head;
	ZeroMemory(&head,sizeof(head));
	head.dwSize=PROPSHEETHEADERA_V1_SIZE;
	head.dwFlags=PSH_NOAPPLYNOW|PSH_USEICONID;
	head.hwndParent=parentHwnd;
	head.hInstance=GetModuleHandle(NULL);
	head.pszIcon=MAKEINTRESOURCEA(IDI_ICON);
	head.pszCaption="The Matrix Screensaver Configuration";
	head.nPages=2;
	head.phpage=handle;

	s_settingsOk=false;
	INT_PTR result=sheet(&head);
	if (result==-1)
		return GetLastError();
	if (s_settingsOk)
		CRegistry::WriteRegistry();
	return 0;
}

INT_PTR CALLBACK ScreensaverApp::DialogProc(HWND hDlg, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	static HFONT linkFont=NULL;
	BOOL retval=0;
	switch (uMsg)
    {
	case WM_INITDIALOG:
		{
			for (int i=0;i<COLOUR_CUSTOM;i++)
				SendDlgItemMessage(hDlg,IDC_COLOUR,CB_ADDSTRING,0,(LPARAM)COLOUR_PRESETS[i].name);
			SendDlgItemMessage(hDlg,IDC_COLOUR,CB_ADDSTRING,0,(LPARAM)"Custom...");
			initDlg(hDlg);
			addTweakHints(hDlg);
			// the GitHub address looks like a link: same font, underlined
			LOGFONT lf;
			HFONT font=(HFONT)SendMessage(hDlg,WM_GETFONT,0,0);
			if (font && GetObject(font,sizeof(lf),&lf)){
				lf.lfUnderline=TRUE;
				linkFont=CreateFontIndirect(&lf);
				SendDlgItemMessage(hDlg,IDC_GITHUB,WM_SETFONT,(WPARAM)linkFont,TRUE);
			}
		}break;
	case WM_DESTROY:
		if (linkFont) DeleteObject(linkFont);
		linkFont=NULL;
		break;
	case WM_CTLCOLORSTATIC:
		if ((HWND)lParam==GetDlgItem(hDlg,IDC_GITHUB)){
			// let the page paint its background as usual, only change the text colour
			INT_PTR brush=(INT_PTR)DefWindowProc(hDlg,uMsg,wParam,lParam);
			SetTextColor((HDC)wParam,RGB(0,0,238));
			SetBkMode((HDC)wParam,TRANSPARENT);
			return brush;
		}
		break;
	case WM_DRAWITEM:
		if (wParam==IDC_COLOUR_STRIP){
			drawColourStrip((DRAWITEMSTRUCT*)lParam);
			return TRUE;
		}
		break;
	case WM_SETCURSOR:
		if ((HWND)wParam==GetDlgItem(hDlg,IDC_GITHUB) || (HWND)wParam==GetDlgItem(hDlg,IDC_COLOUR_STRIP)){
			SetCursor(LoadCursor(NULL,IDC_HAND));
			SetWindowLongPtr(hDlg,DWLP_MSGRESULT,TRUE);
			return TRUE;
		}
		break;
	case WM_COMMAND:
			HWND tmp;
			if (HIWORD(wParam)==BN_CLICKED)
				updateTweaks(hDlg);
      switch (LOWORD(wParam))
      {
				case IDC_GITHUB:
					if (HIWORD(wParam)==STN_CLICKED){
						char url[128];		// the label is the address
						GetDlgItemText(hDlg,IDC_GITHUB,url,sizeof(url));
						ShellExecute(hDlg,"open",url,NULL,NULL,SW_SHOWNORMAL);
					}
					return TRUE;
				case IDC_COLOUR:
					if (HIWORD(wParam)==CBN_SELCHANGE || HIWORD(wParam)==CBN_CLOSEUP){
						int choice=(int)SendDlgItemMessage(hDlg,IDC_COLOUR,CB_GETCURSEL,0,0);
						if (choice==s_colour)
							return TRUE;
						if (choice!=COLOUR_CUSTOM){
							s_colour=choice;
							showColour(hDlg);
						}else if (!SendDlgItemMessage(hDlg,IDC_COLOUR,CB_GETDROPPEDSTATE,0,0))
							pickCustomColour(hDlg);		// not while the list is still open
					}
					return TRUE;
				case IDC_COLOUR_STRIP:			// a click on the strip opens the colour dialog, too
					if (HIWORD(wParam)==STN_CLICKED)
						pickCustomColour(hDlg);
					return TRUE;
				case ID_DEFAULT:
					{
						// this tab only: the route has its own button on the Faces tab
						std::string points=CRegistry::FacePoints;
						int mode=CRegistry::FaceMode, tilt=CRegistry::FaceTilt;
						int seconds=CRegistry::FaceSeconds, hold=CRegistry::FaceHoldMs;
						CRegistry::InitDefaults();
						CRegistry::FacePoints=points;
						CRegistry::FaceMode=mode; CRegistry::FaceTilt=tilt;
						CRegistry::FaceSeconds=seconds; CRegistry::FaceHoldMs=hold;
					}
					initDlg(hDlg);
					return TRUE;
				case IDC_CODE:
					CRegistry::MatrixShow[REGISTRY_CODE]=!CRegistry::MatrixShow[REGISTRY_CODE];
					tmp=GetDlgItem(hDlg, IDC_MTX_GLITCH);
					EnableWindow(tmp,CRegistry::MatrixShow[REGISTRY_CODE]);
					return false;
				case IDC_MESSAGE:
					CRegistry::MatrixShow[REGISTRY_MESSAGE]=!CRegistry::MatrixShow[REGISTRY_MESSAGE];
					if (CRegistry::MatrixShow[REGISTRY_MESSAGE])
						SendDlgItemMessage(hDlg, IDC_EDIT,EM_SETREADONLY,IsDlgButtonChecked(hDlg, IDC_MSG_CUSTOM)==BST_CHECKED? FALSE:TRUE,0);
					else
						SendDlgItemMessage(hDlg, IDC_EDIT,EM_SETREADONLY,TRUE,0);
					tmp=GetDlgItem(hDlg, IDC_MSG_CUSTOM);
					EnableWindow(tmp,CRegistry::MatrixShow[REGISTRY_MESSAGE]);
					tmp=GetDlgItem(hDlg, IDC_MSG_ORIG);
					EnableWindow(tmp,CRegistry::MatrixShow[REGISTRY_MESSAGE]);
					tmp=GetDlgItem(hDlg, IDC_MSG_USER);
					EnableWindow(tmp,CRegistry::MatrixShow[REGISTRY_MESSAGE]);
					return false;
				case IDC_MSG_CUSTOM:
				case IDC_MSG_ORIG:
				case IDC_MSG_USER:
					SendDlgItemMessage(hDlg, IDC_EDIT,EM_SETREADONLY,(CRegistry::MatrixShow[REGISTRY_MESSAGE])&&(IsDlgButtonChecked(hDlg, IDC_MSG_CUSTOM)==BST_CHECKED? FALSE:TRUE),0);
					return false;
				case IDC_PHONE:
					CRegistry::MatrixShow[REGISTRY_PHONE]=!CRegistry::MatrixShow[REGISTRY_PHONE];
					SendDlgItemMessage(hDlg, IDC_TELNO,EM_SETREADONLY,CRegistry::MatrixShow[REGISTRY_PHONE]?FALSE:TRUE,0);
					tmp=GetDlgItem(hDlg, IDC_ACT_TIME);
					EnableWindow(tmp,CRegistry::MatrixShow[REGISTRY_PHONE]);
					return false;
				break;
			}
			break;
	case WM_NOTIFY:
		switch (((NMHDR*)lParam)->code)
		{
		case PSN_KILLACTIVE:		// the Faces tab needs the current Clone/Virtual choice
			readDlg(hDlg);
			break;
		case PSN_APPLY:
			readDlg(hDlg);
			s_settingsOk=true;
			break;
		}
		break;
	}
	return retval;
}


BOOL CALLBACK ScreensaverApp::MonitorEnum(HMONITOR hMonitor, HDC hdcMonitor, LPRECT lprcMonitor, LPARAM dwData)
{
	MonitorInfo* tmp=new MonitorInfo();
	tmp->hMonitor=hMonitor;
	tmp->dwData=dwData;
	tmp->hdcMonitor=hdcMonitor;
	tmp->rcMonitor= *lprcMonitor;
	// change Virtual Coords to x/y/Width/height..as we need them to position the windows..
	tmp->rcMonitor.bottom=tmp->rcMonitor.bottom - tmp->rcMonitor.top;
	tmp->rcMonitor.right=tmp->rcMonitor.right - tmp->rcMonitor.left;

	tmp->Window.setPosition(tmp->rcMonitor);

	// grabbing the screen of this Monitor and save it (may be for using it in the Screensaver..)
	int resX=GetDeviceCaps(hdcMonitor,HORZRES);
	int resY=GetDeviceCaps(hdcMonitor,VERTRES);
	int bplane=GetDeviceCaps(hdcMonitor,BITSPIXEL);
	HBITMAP bmp=CreateCompatibleBitmap(hdcMonitor,resX,resY);
	HDC secDC=CreateCompatibleDC(hdcMonitor);
	HBITMAP oldbmp=(HBITMAP)SelectObject(secDC,bmp);
	int i=BitBlt(secDC,0,0,resX,resY,hdcMonitor,lprcMonitor->left,lprcMonitor->top,SRCCOPY);

	// Now packing the screeninto a DIB ...
	tmp->bmapinfo=(BITMAPINFO*)new unsigned char[sizeof(BITMAPINFOHEADER)+3*256];
	memset(&(tmp->bmapinfo->bmiHeader),0,sizeof(BITMAPINFOHEADER));
	tmp->bmapinfo->bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
	tmp->bmapinfo->bmiHeader.biWidth=tmp->rcMonitor.right;
	tmp->bmapinfo->bmiHeader.biHeight=tmp->rcMonitor.bottom;
	tmp->bmapinfo->bmiHeader.biPlanes=1;
	tmp->bmapinfo->bmiHeader.biBitCount=32;
	tmp->bmapinfo->bmiHeader.biCompression=BI_BITFIELDS;

	SelectObject(secDC,oldbmp);

	tmp->mem=new unsigned char[tmp->rcMonitor.bottom*tmp->rcMonitor.right*4];
	i=GetDIBits(secDC,bmp,0,tmp->rcMonitor.bottom, tmp->mem,tmp->bmapinfo, DIB_RGB_COLORS );

	// This will be removed...
	tmp->Window.mem=tmp->mem;
	tmp->Window.binfo=tmp->bmapinfo;

	DeleteDC(secDC);
	DeleteObject(bmp);

	vecDisplays.push_back(tmp);
	return true;
}


//returns the Screensaver Mode running, passwort, Config or Preview
// and sets evtl. the ParentHwnd appropriate
int ScreensaverApp::InterpreteCommandLine()
{
	int ScrMode;
	char *comLine = GetCommandLine();
	if (*comLine=='\"')		// 1st: jump after the commands filename
	{	comLine++;
		while(*comLine != 0 && *comLine != '\"')
			comLine++;
	}else{
		while(*comLine!=0 && *comLine!=' ')
			comLine++;
	}
	if (*comLine!=0)
		comLine++;
	while (*comLine==' ')	// 2nd ignore spaces..
		comLine++;
	if (*comLine==0)		// 3rd This was all? then config screens as default
	{	ScrMode = SS_MODE_CONFIG;
		parentHwnd = NULL;
	}else{
		if(*comLine=='-' || *comLine=='/')	// 4th No there is a parameter
			comLine++;

		if(*comLine=='p' || *comLine=='P' || *comLine=='l' || *comLine=='L')	//5th is it p or L? then it is preview
		{
			comLine++;
			while(*comLine==' ' || *comLine==':')
				comLine++;
			parentHwnd=(HWND)(INT_PTR)_atoi64(comLine);			// the parent window
      		ScrMode = SS_MODE_PREVIEW;
		}else if (*comLine=='s' || *comLine=='S')	// 6th: S show the screensaver
		{
			ScrMode = SS_MODE_SAVER;
		}else if (*comLine=='c' || *comLine=='C')	// 7th C show the Config
		{
			comLine++;
			while(*comLine==' ' || *comLine==':')
				comLine++;
			if(*comLine == 0)
				parentHwnd = GetForegroundWindow();
			else
				parentHwnd = (HWND)(INT_PTR)_atoi64(comLine);			// here is the parent Window
			ScrMode = SS_MODE_CONFIG;
		}else if(*comLine=='a' || *comLine=='A')	// 8 th this is the password Window
		{
			comLine++;
			while(*comLine==' ' || *comLine==':')
				comLine++;
			parentHwnd = (HWND)(INT_PTR)_atoi64(comLine);
			ScrMode = SS_MODE_PASSWORD;
		} else
			return -1;
	}
	return ScrMode;
}


// **************************** CONFIGURATIONSDIALOG ************************************
// shows s_colour in the list and in the strip
static void showColour(HWND hDlg)
{
	CScreen::SetColour(chosenColour(s_colour,s_customColour));
	SendDlgItemMessage(hDlg,IDC_COLOUR,CB_SETCURSEL,s_colour,0);
	InvalidateRect(GetDlgItem(hDlg,IDC_COLOUR_STRIP),NULL,FALSE);
}

static void pickCustomColour(HWND hDlg)
{
	static COLORREF own[16];		// "custom colors" boxes of the Windows dialog
	static bool open=false;			// the list reports a choice twice
	if (open) return;
	open=true;
	CHOOSECOLOR cc;
	ZeroMemory(&cc,sizeof(cc));
	cc.lStructSize=sizeof(cc);
	cc.hwndOwner=hDlg;
	cc.rgbResult=chosenColour(s_colour,s_customColour);
	cc.lpCustColors=own;
	cc.Flags=CC_RGBINIT|CC_FULLOPEN;
	if (ChooseColor(&cc)){
		s_colour=COLOUR_CUSTOM;
		s_customColour=cc.rgbResult;
	}
	open=false;
	showColour(hDlg);				// after Cancel this selects the old entry again
}

// the brightness levels of the show, from dark to bright
static void drawColourStrip(const DRAWITEMSTRUCT* item)
{
	RECT rc=item->rcItem;
	int w=rc.right-rc.left;
	for (int l=0;l<LEVELS;l++){
		DWORD c=CScreen::LevelColour(l,15);
		RECT part={ rc.left+w*l/LEVELS, rc.top, rc.left+w*(l+1)/LEVELS, rc.bottom };
		HBRUSH brush=CreateSolidBrush(RGB((c>>16)&0xFF,(c>>8)&0xFF,c&0xFF));
		FillRect(item->hDC,&part,brush);
		DeleteObject(brush);
	}
}

// Mouse-over hints that explain why a tweak is greyed out. They belong to the
// page, not to the checkbox: a disabled control passes the mouse on to the page,
// an enabled one keeps it. So a hint only appears while its box is greyed out.
static void addTweakHints(HWND hDlg)
{
	static const struct { int id; const char* text; } hints[]={
		{ IDC_FLARES,     "Flares light up typed text. Switch on Title & Credits, Telephone Sequence or Hello Neo Sequence to use them." },
		{ IDC_MTX_GLITCH, "Switch on Matrix Code to use the glitches." },
		{ IDC_SFX,        "Switch on Title & Credits, Telephone Sequence or Hello Neo Sequence to use the sounds." },
	};
	HWND tip=CreateWindowEx(WS_EX_TOPMOST,TOOLTIPS_CLASSA,NULL,WS_POPUP|TTS_NOPREFIX|TTS_ALWAYSTIP,
	                        CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,CW_USEDEFAULT,
	                        hDlg,NULL,GetModuleHandle(NULL),NULL);
	if (!tip) return;
	SendMessage(tip,TTM_SETMAXTIPWIDTH,0,260);			// wrap long texts
	SendMessage(tip,TTM_SETDELAYTIME,TTDT_AUTOPOP,15000);
	for (int i=0;i<(int)(sizeof(hints)/sizeof(hints[0]));i++){
		TOOLINFOA ti;
		ZeroMemory(&ti,sizeof(ti));
		ti.cbSize=TTTOOLINFOA_V1_SIZE;
		ti.uFlags=TTF_SUBCLASS;
		ti.hwnd=hDlg;
		ti.uId=hints[i].id;
		ti.lpszText=(char*)hints[i].text;
		GetWindowRect(GetDlgItem(hDlg,hints[i].id),&ti.rect);
		MapWindowPoints(NULL,hDlg,(POINT*)&ti.rect,2);
		SendMessage(tip,TTM_ADDTOOLA,0,(LPARAM)&ti);
	}
}

// Flares and sounds are only available when a show that uses them is switched on
static void updateTweaks(HWND hDlg)
{
	bool typed=IsDlgButtonChecked(hDlg, IDC_TITLE)==BST_CHECKED
	        || IsDlgButtonChecked(hDlg, IDC_PHONE)==BST_CHECKED
	        || IsDlgButtonChecked(hDlg, IDC_MESSAGE)==BST_CHECKED;
	EnableWindow(GetDlgItem(hDlg, IDC_FLARES), typed);
	EnableWindow(GetDlgItem(hDlg, IDC_SFX),    typed);
}

void initDlg(HWND hDlg)
{
	SetDlgItemText(hDlg, IDC_EDIT,		CRegistry::Message);
	SetDlgItemText(hDlg, IDC_TELNO,		CRegistry::TelNo);
	CheckDlgButton(hDlg, IDC_TITLE,		CRegistry::MatrixShow[REGISTRY_TITLE]);
	CheckDlgButton(hDlg, IDC_PHONE,		CRegistry::MatrixShow[REGISTRY_PHONE]);
	CheckDlgButton(hDlg, IDC_MESSAGE,	CRegistry::MatrixShow[REGISTRY_MESSAGE]);
	CheckDlgButton(hDlg, IDC_CODE ,		CRegistry::MatrixShow[REGISTRY_CODE]);
	CheckDlgButton(hDlg, IDC_FACES ,	CRegistry::MatrixShow[REGISTRY_FACE]);
	CheckDlgButton(hDlg, IDC_FLARES ,	CRegistry::MatrixShow[REGISTRY_FLARES]);
	CheckDlgButton(hDlg, IDC_SFX ,		CRegistry::MatrixShow[REGISTRY_SFX]);

	SendDlgItemMessage(hDlg, IDC_TELNO,EM_SETREADONLY,!CRegistry::MatrixShow[REGISTRY_PHONE],0);

	// V2.2 advanced Controls
	CheckDlgButton(hDlg, IDC_CLONE ,	CRegistry::MatrixShow[REGISTRY_CLONE]);
	CheckDlgButton(hDlg, IDC_VIRTUAL ,	CRegistry::MatrixShow[REGISTRY_VIRTUAL]);
	CheckDlgButton(hDlg, IDC_MSG_CUSTOM,CRegistry::MatrixShow[REGISTRY_MSG_CUSTOM]);
	CheckDlgButton(hDlg, IDC_MSG_USER ,	CRegistry::MatrixShow[REGISTRY_MSG_USER]);
	CheckDlgButton(hDlg, IDC_MSG_ORIG ,	CRegistry::MatrixShow[REGISTRY_MSG_ORIG]);
	CheckDlgButton(hDlg, IDC_ACT_TIME ,	CRegistry::MatrixShow[REGISTRY_ACT_TIME]);
	CheckDlgButton(hDlg, IDC_MTX_GLITCH,CRegistry::MatrixShow[REGISTRY_MTX_GLITCH]);

	SendDlgItemMessage(hDlg, IDC_MSG_CUSTOM,EM_SETREADONLY,!CRegistry::MatrixShow[REGISTRY_MESSAGE],0);
	SendDlgItemMessage(hDlg, IDC_MSG_USER,EM_SETREADONLY,!CRegistry::MatrixShow[REGISTRY_MESSAGE],0);
	SendDlgItemMessage(hDlg, IDC_MSG_ORIG,EM_SETREADONLY,!CRegistry::MatrixShow[REGISTRY_MESSAGE],0);

	SendDlgItemMessage(hDlg, IDC_ACT_TIME,EM_SETREADONLY,!CRegistry::MatrixShow[REGISTRY_PHONE],0);

	if (CRegistry::MatrixShow[REGISTRY_MESSAGE])
		SendDlgItemMessage(hDlg, IDC_EDIT,EM_SETREADONLY,IsDlgButtonChecked(hDlg, IDC_MSG_CUSTOM)==BST_CHECKED? FALSE:TRUE,0);
	else
		SendDlgItemMessage(hDlg, IDC_EDIT,EM_SETREADONLY,TRUE,0);

	HWND tmp=GetDlgItem(hDlg, IDC_MSG_CUSTOM);
	EnableWindow(tmp,CRegistry::MatrixShow[REGISTRY_MESSAGE]);
	tmp=GetDlgItem(hDlg, IDC_MSG_ORIG);
	EnableWindow(tmp,CRegistry::MatrixShow[REGISTRY_MESSAGE]);
	tmp=GetDlgItem(hDlg, IDC_MSG_USER);
	EnableWindow(tmp,CRegistry::MatrixShow[REGISTRY_MESSAGE]);
	tmp=GetDlgItem(hDlg, IDC_ACT_TIME);
	EnableWindow(tmp,CRegistry::MatrixShow[REGISTRY_PHONE]);
	tmp=GetDlgItem(hDlg, IDC_MTX_GLITCH);
	EnableWindow(tmp,CRegistry::MatrixShow[REGISTRY_CODE]);
	updateTweaks(hDlg);
	s_colour=CRegistry::Colour;
	s_customColour=CRegistry::CustomColour;
	showColour(hDlg);
}

void readDlg(HWND hDlg)
{
	CRegistry::Colour=s_colour;
	CRegistry::CustomColour=s_customColour;
	char* cMessage=new char[1024];
	delete CRegistry::TelNo;
	CRegistry::TelNo = new char[12];
	GetDlgItemText(hDlg, IDC_EDIT, cMessage, 1023);
	CRegistry::Message=cMessage;
	GetDlgItemText(hDlg, IDC_TELNO, CRegistry::TelNo, 11);
	//MessageBox(NULL, CRegistry.TelNo,"TextReaded:", MB_OK);
	CRegistry::MatrixShow[REGISTRY_SFX]		=IsDlgButtonChecked(hDlg, IDC_SFX  )==BST_CHECKED? true:false;
	CRegistry::MatrixShow[REGISTRY_TITLE]	=IsDlgButtonChecked(hDlg, IDC_TITLE)==BST_CHECKED? true:false;
	CRegistry::MatrixShow[REGISTRY_PHONE]	=IsDlgButtonChecked(hDlg, IDC_PHONE)==BST_CHECKED? true:false;
	CRegistry::MatrixShow[REGISTRY_MESSAGE]	=IsDlgButtonChecked(hDlg, IDC_MESSAGE)==BST_CHECKED? true:false;
	CRegistry::MatrixShow[REGISTRY_CODE]	=IsDlgButtonChecked(hDlg, IDC_CODE )==BST_CHECKED? true:false;
	CRegistry::MatrixShow[REGISTRY_FACE]	=IsDlgButtonChecked(hDlg, IDC_FACES)==BST_CHECKED? true:false;
	CRegistry::MatrixShow[REGISTRY_FLARES]	=IsDlgButtonChecked(hDlg, IDC_FLARES)==BST_CHECKED? true:false;

	CRegistry::MatrixShow[REGISTRY_CLONE]			=IsDlgButtonChecked(hDlg, IDC_CLONE)			==BST_CHECKED? true:false;
	CRegistry::MatrixShow[REGISTRY_VIRTUAL]		=IsDlgButtonChecked(hDlg, IDC_VIRTUAL)		==BST_CHECKED? true:false;
	CRegistry::MatrixShow[REGISTRY_MSG_CUSTOM]=IsDlgButtonChecked(hDlg, IDC_MSG_CUSTOM)	==BST_CHECKED? true:false;
	CRegistry::MatrixShow[REGISTRY_MSG_USER]	=IsDlgButtonChecked(hDlg, IDC_MSG_USER)		==BST_CHECKED? true:false;
	CRegistry::MatrixShow[REGISTRY_MSG_ORIG]	=IsDlgButtonChecked(hDlg, IDC_MSG_ORIG)		==BST_CHECKED? true:false;
	CRegistry::MatrixShow[REGISTRY_ACT_TIME]	=IsDlgButtonChecked(hDlg, IDC_ACT_TIME)		==BST_CHECKED? true:false;
	CRegistry::MatrixShow[REGISTRY_MTX_GLITCH]=IsDlgButtonChecked(hDlg, IDC_MTX_GLITCH)	==BST_CHECKED? true:false;
}


bool ScreensaverApp::isSingleInstance()
{
	HWND hn=NULL;
	hn=FindWindow(NULL,"Matrix-Screensaver");	// TODO: get get strTitle from the Windowclass...
	return (hn==NULL);
}
