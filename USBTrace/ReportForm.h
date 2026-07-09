#if !defined(AFX_REPORTFORM_H__7EE2AF5C_2354_423B_900A_C2C34571DE96__INCLUDED_)
#define AFX_REPORTFORM_H__7EE2AF5C_2354_423B_900A_C2C34571DE96__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// ReportForm.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CReportForm dialog

class CReportForm : public CDialog
{
// Construction
public:
	CReportForm(CWnd* pParent = NULL);   // standard constructor

// Dialog Data
	//{{AFX_DATA(CReportForm)
	enum { IDD = IDD_USERDETAILS_DIALOG };
	CString	m_strEmailAddr;
	CString	m_strErrorDesc;
	CString	m_strUserName;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CReportForm)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CReportForm)
	afx_msg void OnAddButton();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_REPORTFORM_H__7EE2AF5C_2354_423B_900A_C2C34571DE96__INCLUDED_)
