// StringLine.cpp: Implementierung der Klasse CStringLine.
//
//////////////////////////////////////////////////////////////////////
#include <stdlib.h>		//for Random
#include "StringLine.h"

//////////////////////////////////////////////////////////////////////
// Konstruktion/Destruktion
//////////////////////////////////////////////////////////////////////

CStringLine::CStringLine()
{
	Height=20;								//Standardwert bei falschem Aufruf
	m_fillSpeed=m_fillRows=0;
	InitString();
	PosY=0;
}
CStringLine::CStringLine(int h)
{
	Height=h;
	m_fillSpeed=m_fillRows=0;
	InitString();
	PosY=0;
}

CStringLine::~CStringLine()
{
	delete[] String;
}
//////////////////////////////////////////////////////////////////////
// Methoden.....
//////////////////////////////////////////////////////////////////////

char* CStringLine::DisplayString()
{
	if (m_fillSpeed>0 && actScroll<=0)		// first drop fills the screen quickly, last one leaves it
	{
		m_fillRows+=m_fillSpeed;
		int rows=(int)m_fillRows;
		m_fillRows-=rows;
		PosY-=rows;
		if (m_last)
			PosY=PosY>0 ? PosY : 0;			// 0: string is gone, only spaces left
		else if (PosY<=Height)				// it is at the bottom
		{
			PosY=Height;
			m_fillSpeed=0;
			actScroll=ScrollSpeed;
		}
		return String+PosY;
	}
	// scroll first, then hand out a pointer into the CURRENT string
	// (the old code returned a pointer into the string it had just freed)
	if ((actScroll--)<=0)
	{
		actScroll=ScrollSpeed;
		if (--PosY<0)
		{
			delete[] String;
			InitString();	//Wenn die Line unten ist neu konfig..
			PosY=2*Height;
		}
	}
	return String+PosY;
}

void CStringLine::InitString()
{
	// Dies ist der Dummy String, aus dem später die MATRIX CODES werden, Er sollte schon etwas laenger SEIN..
	PosY=rand()%2*Height;
	ScrollSpeed=rand()%4;
	m_last=false;
	actScroll=ScrollSpeed;
	m_iBlinkType=rand()%4;
	int	 iHoehe=GetHeight();
	String=new char[2*iHoehe+3];		//String mit doppelter Screenhoehe...
	char* strPointer=String;

	for (int i=0; i<iHoehe;i++)
		{
			*strPointer++ =' '	;								//zweite hälfte voll schrott...
		}
	for (int  i=0; i<iHoehe;i++)
		{
			*strPointer++ =rand()%24+65;		//zweite hälfte voll schrott...
		}
		*strPointer++ =(char)0;
		*strPointer++ =(char)'Y';
		*strPointer++ =(char)0;
}

int CStringLine::GetHeight()
{
return Height;
}


void CStringLine::SetHeight(int h)	//Re-define the height of th String..
{
	delete[] String;
	Height=h;
	InitString();
}

void CStringLine::Restart(int delay, float rowsPerFrame)
{
	delete[] String;
	InitString();
	PosY=2*Height;			// end of the string: nothing visible yet
	actScroll=delay;		// the first scroll step waits this long
	m_fillSpeed=rowsPerFrame;
	m_fillRows=0;
}

void CStringLine::Finish(float rowsPerFrame)
{
	float normal=1.0f/(ScrollSpeed+1);
	m_fillSpeed=rowsPerFrame>normal ? rowsPerFrame : normal;
	m_fillRows=0;
	actScroll=0;
	m_last=true;
}

int CStringLine::GetPosY()
{
	return PosY;
}

int CStringLine::GetBlinkType()
{
	return m_iBlinkType;
}
