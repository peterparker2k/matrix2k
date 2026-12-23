// Colours.h: the colours to choose from in the settings.
//////////////////////////////////////////////////////////////////////
#ifndef COLOURS_H_INCLUDED
#define COLOURS_H_INCLUDED

#include <windows.h>

// The original green has its own gradient, measured from the old sprite sheet.
// All others are the colour of the brightest characters; the darker levels are
// calculated from it. Blue and purple are lighter than the pure colours, which
// would be hard to see on black.
#define COLOUR_GREEN	RGB(0,254,0)

static const struct { const char* name; COLORREF colour; } COLOUR_PRESETS[]={
	{ "Green",	COLOUR_GREEN },
	{ "Blue",	RGB(40,130,255) },
	{ "Red",	RGB(255,30,20) },
	{ "Amber",	RGB(255,160,0) },
	{ "Purple",	RGB(180,70,255) },
	{ "White",	RGB(245,255,250) },
};
#define COLOUR_CUSTOM	((int)(sizeof(COLOUR_PRESETS)/sizeof(COLOUR_PRESETS[0])))	// last entry of the list

inline COLORREF chosenColour(int index, COLORREF custom)
{
	return index>=0 && index<COLOUR_CUSTOM ? COLOUR_PRESETS[index].colour : custom;
}

#endif
