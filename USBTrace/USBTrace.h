// USBTrace.h : main header file for the USBTRACE application
//

#if !defined(AFX_USBTRACE_H__860CD712_2FD6_40DB_88AA_7F7FE3580E98__INCLUDED_)
#define AFX_USBTRACE_H__860CD712_2FD6_40DB_88AA_7F7FE3580E98__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#ifndef __AFXWIN_H__
	#error include 'stdafx.h' before including this file for PCH
#endif

#include "resource.h"       // main symbols
#include "UtDrvCtl.h"
#include "Registration.h"
#include "ErrorReport.h"

#define ABOUT_LICENCE_UNREGISTERED _T("Unregistered")

#define ABOUT_LICENCE_PROLOG _T("This product is licensed to :")

/////////////////////////////////////////////////////////////////////////////
// CUSBTraceApp:
// See USBTrace.cpp for the implementation of this class
//

class CUSBTraceApp : public CWinAppEx
{
public:
	virtual BOOL PreTranslateMessage(MSG* pMsg);
	CUSBTraceApp();

// Attributes
	CUtDrvCtl m_utDrvCtl;
	CRegistration m_regProcess;
	CErrorReport m_errReport;

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CUSBTraceApp)
	public:
	virtual BOOL InitInstance();
	virtual BOOL ExitInstance();
	//}}AFX_VIRTUAL

// Implementation
	//{{AFX_MSG(CUSBTraceApp)
	afx_msg void OnAppAbout();
		// NOTE - the ClassWizard will add and remove member functions here.
		//    DO NOT EDIT what you see in these blocks of generated code !
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};


/////////////////////////////////////////////////////////////////////////////

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_USBTRACE_H__860CD712_2FD6_40DB_88AA_7F7FE3580E98__INCLUDED_)
