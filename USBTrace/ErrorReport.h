#if !defined(AFX_ERRORREPORT_H__F0531D4A_04E8_45A5_9C70_71C287A8F323__INCLUDED_)
#define AFX_ERRORREPORT_H__F0531D4A_04E8_45A5_9C70_71C287A8F323__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// ErrorReport.h : header file
//

#include "ReportForm.h"

/////////////////////////////////////////////////////////////////////////////
// CErrorReport dialog

class CErrorReport : public CDialog
{
// Construction
public:
	BOOL IfCrashOnLastRun();
	VOID SetGracefulShutdownFlag();
	CErrorReport(CWnd* pParent = NULL);   // standard constructor

// Dialog Data
	//{{AFX_DATA(CErrorReport)
	enum { IDD = IDD_SENDLOG_DIALOG };
	CString	m_strStatus;
	CString	m_strTitle;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CErrorReport)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Attributes
private:
	CReportForm m_dlgReportForm;

// Implementation
private:
	BOOL GetMiniDumpFileName(PCHAR strMiniDumpFileName);

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CErrorReport)
	afx_msg void OnDontsendButton();
	afx_msg void OnSendlogButton();
	virtual BOOL OnInitDialog();
	afx_msg void OnAddDetailButton();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_ERRORREPORT_H__F0531D4A_04E8_45A5_9C70_71C287A8F323__INCLUDED_)
