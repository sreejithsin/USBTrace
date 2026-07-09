#if !defined(AFX_CAPTUREPREF_H__674646AC_4566_44EC_99E3_D2BFB1344879__INCLUDED_)
#define AFX_CAPTUREPREF_H__674646AC_4566_44EC_99E3_D2BFB1344879__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// CCapturePref.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CCapturePrefDlg dialog

class CCapturePrefDlg : public CDialog
{
// Construction
public:
	CCapturePrefDlg(CWnd* pParent = NULL);   // standard constructor

// Dialog Data
	//{{AFX_DATA(CCapturePrefDlg)
	enum { IDD = IDD_CAPSETTINGS_DIALOG };
	int m_nCaptureBufferSize;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CCapturePrefDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CCapturePrefDlg)
	virtual BOOL OnInitDialog();
	virtual void OnOK();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_CAPTUREPREF_H__674646AC_4566_44EC_99E3_D2BFB1344879__INCLUDED_)
