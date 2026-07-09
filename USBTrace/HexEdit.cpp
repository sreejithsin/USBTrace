/***************************************************************************
*
* Copyright (C) 2004 SysNucleus
*
* NAME:
*	
*	HexEdit.cpp
*
* DESCRIPTION:
*
*	Implementation of CHexEdit.
*	
*
* HISTORY: 
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	Sep 30, 2004	-	1.0	-	Sreejith	-	Initial Version
*
****************************************************************************/

#include "stdafx.h"
#include "USBTrace.h"
#include "HexEdit.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CHexEdit

CHexEdit::CHexEdit()
{
	m_nKeyCode = 0;
}

CHexEdit::~CHexEdit()
{
}

BEGIN_MESSAGE_MAP(CHexEdit, CEdit)
	//{{AFX_MSG_MAP(CHexEdit)
	ON_WM_CONTEXTMENU()
	ON_WM_LBUTTONDOWN()
	ON_WM_LBUTTONDBLCLK()
	ON_WM_MOUSEWHEEL()
	ON_WM_SETFOCUS()
	ON_WM_MOUSEMOVE()
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CHexEdit message handlers

BOOL CHexEdit::PreTranslateMessage(MSG* pMsg) 
{
	do
	{
		if(WM_CHAR == pMsg->message)
		{
			CHAR ch = toupper(pMsg->wParam);

			pMsg->wParam = ch;

			// Validate HEX

			if(((ch >= '0') && (ch <= '9')) ||
			   ((ch >= 'A') && (ch <= 'F')))
			{
				m_nKeyCode++;

				if(2 == m_nKeyCode)
				{
					// RESET keycode and add space

					m_nKeyCode = 0;
					PostMessage(WM_CHAR, (WPARAM)' ', KEY_MAGIC);
				}

				break;
			}

			// Validate space

			if((' ' == ch) && (KEY_MAGIC == pMsg->lParam))
			{
				break;
			}

			// Validate back space

			if(VK_BACK == ch) 
			{
				if((0 == m_nKeyCode) && (KEY_MAGIC != pMsg->lParam))
				{
					// 3 times back
					PostMessage(WM_CHAR, VK_BACK, KEY_MAGIC);
					PostMessage(WM_CHAR, VK_BACK, KEY_MAGIC);
					PostMessage(WM_CHAR, VK_BACK, KEY_MAGIC);
				}
				else
				{
					// RESET keycode
					m_nKeyCode = 0;

					break;
				}
			}

			return TRUE;
		}

		if(WM_KEYDOWN == pMsg->message)
		{
			// Disable CTRL/SHIFT/LEFT/RIGHT

			if((::GetKeyState(VK_CONTROL) < 0) || (::GetKeyState(VK_SHIFT) < 0) || \
			   (::GetKeyState(VK_LEFT) < 0) || (::GetKeyState(VK_RIGHT) < 0))
			{

				return TRUE;
			}
		}
	}
	while(FALSE);
	
	return CEdit::PreTranslateMessage(pMsg);
}

void CHexEdit::OnContextMenu(CWnd* pWnd, CPoint point) 
{
	// Disable Context Menu
	return;
}

void CHexEdit::OnLButtonDown(UINT nFlags, CPoint point) 
{
	// Keep cursor at the end of the search string

	CString strText;
	int len = 0;

	GetWindowText(strText);

	len = strText.GetLength();

	CEdit::OnLButtonDown(nFlags, point);

	SetSel(len, len);
}

void CHexEdit::OnLButtonDblClk(UINT nFlags, CPoint point) 
{
	// Keep cursor at the end of the search string

	CString strText;
	int len = 0;

	GetWindowText(strText);

	len = strText.GetLength();

	CEdit::OnLButtonDblClk(nFlags, point);

	SetSel(len, len);
}

BOOL CHexEdit::OnMouseWheel(UINT nFlags, short zDelta, CPoint pt) 
{
	// Keep cursor at the end of the search string
	
	BOOL retVal;
	CString strText;
	int len = 0;

	GetWindowText(strText);

	len = strText.GetLength();

	retVal = CEdit::OnMouseWheel(nFlags, zDelta, pt);

	SetSel(len, len);

	return retVal;
}

void CHexEdit::OnMouseMove(UINT nFlags, CPoint point) 
{
	// Keep cursor at the end of the search string
	
	CString strText;
	int len = 0;

	GetWindowText(strText);

	len = strText.GetLength();

	CEdit::OnMouseMove(nFlags, point);

	SetSel(len, len);
}
