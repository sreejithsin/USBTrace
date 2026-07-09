#if !defined(AFX_SERIALNUMDLG_H__674646AC_4566_44EC_99E3_D2BFB1344879__INCLUDED_)
#define AFX_SERIALNUMDLG_H__674646AC_4566_44EC_99E3_D2BFB1344879__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// SerialNumDlg.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CSerialNumDlg dialog

class CSerialNumDlg : public CDialog
{
// Construction
public:
	CSerialNumDlg(CWnd* pParent = NULL);   // standard constructor

// Dialog Data
	//{{AFX_DATA(CSerialNumDlg)
	enum { IDD = IDD_SERIALNUMBER_DIALOG };
	CString m_strLicenseFile;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CSerialNumDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CSerialNumDlg)
	afx_msg void OnRegisterButton();
	afx_msg void OnBrowseButton();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_SERIALNUMDLG_H__674646AC_4566_44EC_99E3_D2BFB1344879__INCLUDED_)
