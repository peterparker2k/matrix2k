// StringLine.h: Schnittstelle für die Klasse CStringLine.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_STRINGLINE_H__5698D5F4_4C6F_11D3_B85C_0000E8699C86__INCLUDED_)
#define AFX_STRINGLINE_H__5698D5F4_4C6F_11D3_B85C_0000E8699C86__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

class CStringLine  
{
public:
	int GetBlinkType();
	int GetPosY();
	void SetHeight(int h);
	// empty column: the first drop enters at the top after delay frames and falls
	// with rowsPerFrame until it has reached the bottom, then the rain is normal
	void Restart(int delay, float rowsPerFrame);
	void Finish(float rowsPerFrame);	// the string runs out, no new one follows
	CStringLine(int h);
	int GetHeight();
	char* DisplayString();		// gibt den Matrix Codec-zurück, damit er mit VPrint ausgegeben werden kann..
	CStringLine();
	virtual ~CStringLine();

private:
	int m_iBlinkType;
	int actScroll;
	int ScrollSpeed;
	float m_fillSpeed;			// rows per frame of the first drop, 0 = normal rain
	bool m_last;				// no new string after this one
	float m_fillRows;			// part of a row left over from the last frame
	int Height;
	void InitString();
	int CharOffset;
	int PosY;
	char* String;
};

#endif // !defined(AFX_STRINGLINE_H__5698D5F4_4C6F_11D3_B85C_0000E8699C86__INCLUDED_)
