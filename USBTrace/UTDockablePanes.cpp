/***************************************************************************
*
* Copyright (C) 2004-2011 SysNucleus
*
* NAME:
*	
*	USBViewDockablePane.cpp
*
* DESCRIPTION:
*
* Implements CDocablePane wrapper for USB, Info, Buffer dockable views
*	
*
* HISTORY: 
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	Feb 14, 2011	-	2.6	-	Sreejith	-	Initial Version
*
****************************************************************************/

#include "stdafx.h"
#include "USBTrace.h"
#include "UTDockablePanes.h"

// CUSBViewDockablePane

IMPLEMENT_DYNAMIC(CUSBViewDockablePane, CDockablePane)

CUSBViewDockablePane::CUSBViewDockablePane()
{

}

CUSBViewDockablePane::~CUSBViewDockablePane()
{
}

BEGIN_MESSAGE_MAP(CUSBViewDockablePane, CDockablePane)
	ON_WM_CREATE()
	ON_WM_SIZE()
END_MESSAGE_MAP()

// CUSBViewDockablePane message handlers

int CUSBViewDockablePane::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
	if (CDockablePane::OnCreate(lpCreateStruct) == -1)
		return -1;

	m_wndDlg.Create(IDD_USBVIEW_DIALOG, this);
	m_wndDlg.ShowWindow(SW_SHOW);

	return 0;
}

void CUSBViewDockablePane::OnSize(UINT nType, int cx, int cy)
{
	CDockablePane::OnSize(nType, cx, cy);

	if(m_wndDlg.GetSafeHwnd() != NULL)
	{
		CRect rectDlg;
		m_wndDlg.GetWindowRect(&rectDlg);
		ScreenToClient(&rectDlg);

		m_wndDlg.MoveWindow(rectDlg.left, rectDlg.top, cx, cy - rectDlg.top - rectDlg.left);
	}
}

// CInfoViewDockablePane

IMPLEMENT_DYNAMIC(CInfoViewDockablePane, CDockablePane)

CInfoViewDockablePane::CInfoViewDockablePane()
{

}

CInfoViewDockablePane::~CInfoViewDockablePane()
{
}

BEGIN_MESSAGE_MAP(CInfoViewDockablePane, CDockablePane)
	ON_WM_CREATE()
	ON_WM_SIZE()
END_MESSAGE_MAP()

// CInfoViewDockablePane message handlers

int CInfoViewDockablePane::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
	if (CDockablePane::OnCreate(lpCreateStruct) == -1)
		return -1;

	m_wndDlg.Create(IDD_INFO_DIALOG, this);
	m_wndDlg.ShowWindow(SW_SHOW);

	return 0;
}

void CInfoViewDockablePane::OnSize(UINT nType, int cx, int cy)
{
	CDockablePane::OnSize(nType, cx, cy);

	if(m_wndDlg.GetSafeHwnd() != NULL)
	{
		CRect rectDlg;
		m_wndDlg.GetWindowRect(&rectDlg);
		ScreenToClient(&rectDlg);

		m_wndDlg.MoveWindow(rectDlg.left, rectDlg.top, cx, cy - rectDlg.top - rectDlg.left);
	}
}

// CBufferViewDockablePane

IMPLEMENT_DYNAMIC(CBufferViewDockablePane, CDockablePane)

CBufferViewDockablePane::CBufferViewDockablePane()
{

}

CBufferViewDockablePane::~CBufferViewDockablePane()
{
}

BEGIN_MESSAGE_MAP(CBufferViewDockablePane, CDockablePane)
	ON_WM_CREATE()
	ON_WM_SIZE()
END_MESSAGE_MAP()

// CBufferViewDockablePane message handlers

int CBufferViewDockablePane::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
	if (CDockablePane::OnCreate(lpCreateStruct) == -1)
		return -1;

	m_wndDlg.Create(IDD_BUFFER_DIALOG, this);
	m_wndDlg.ShowWindow(SW_SHOW);

	return 0;
}

void CBufferViewDockablePane::OnSize(UINT nType, int cx, int cy)
{
	CDockablePane::OnSize(nType, cx, cy);

	if(m_wndDlg.GetSafeHwnd() != NULL)
	{
		CRect rectDlg;
		m_wndDlg.GetWindowRect(&rectDlg);
		ScreenToClient(&rectDlg);

		m_wndDlg.MoveWindow(rectDlg.left, rectDlg.top, cx, cy - rectDlg.top - rectDlg.left);
	}
}
