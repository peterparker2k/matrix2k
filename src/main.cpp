
#include <windows.h>
#include <math.h>
#include "ScreensaverApp.h"
#include "resource.h"

int WINAPI WinMain(	HINSTANCE	/*hInstance*/,
					HINSTANCE	/*hPrevInstance*/,
					LPSTR		/*lpCmdLine*/,
					int			/*nCmdShow*/)
{
	srand(GetTickCount());		// different rain at every start

	ScreensaverApp myApp;
	myApp.init();

	myApp.run();

	myApp.exit();

	return 0;
}



			 