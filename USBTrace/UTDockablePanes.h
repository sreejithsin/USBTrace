#pragma once

#include "USBView.h"
#include "Info.h"
#include "Buffer.h"

// CUSBViewDockablePane

class CUSBViewDockablePane : public CDockablePane
{
	DECLARE_DYNAMIC(CUSBViewDockablePane)

public:
	CUSBViewDockablePane();
	virtual ~CUSBViewDockablePane();

public:
	CUSBView m_wndDlg;

protected:
	DECLARE_MESSAGE_MAP()
public:
	afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
	afx_msg void OnSize(UINT nType, int cx, int cy);
};

// CInfoViewDockablePane

class CInfoViewDockablePane : public CDockablePane
{
	DECLARE_DYNAMIC(CInfoViewDockablePane)

public:
	CInfoViewDockablePane();
	virtual ~CInfoViewDockablePane();

public:
	CInfo m_wndDlg;

protected:
	DECLARE_MESSAGE_MAP()
public:
	afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
	afx_msg void OnSize(UINT nType, int cx, int cy);
};

// CBufferViewDockablePane

class CBufferViewDockablePane : public CDockablePane
{
	DECLARE_DYNAMIC(CBufferViewDockablePane)

public:
	CBufferViewDockablePane();
	virtual ~CBufferViewDockablePane();

public:
	CBuffer m_wndDlg;

protected:
	DECLARE_MESSAGE_MAP()
public:
	afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
	afx_msg void OnSize(UINT nType, int cx, int cy);
};



