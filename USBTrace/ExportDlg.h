#if !defined(AFX_EXPORTDLG_H__A53C27A4_0C58_43D0_B5B4_73570C378E9E__INCLUDED_)
#define AFX_EXPORTDLG_H__A53C27A4_0C58_43D0_B5B4_73570C378E9E__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// ExportDlg.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CExportDlg dialog

class CExportDlg : public CDialog
{
// Construction
public:
	CExportDlg(CWnd* pParent = NULL);   // standard constructor

// Dialog Data
	//{{AFX_DATA(CExportDlg)
	enum { IDD = IDD_EXPORT_DIALOG };
	CProgressCtrl	m_progressExport;
	CString	m_strFileName;
	UINT	m_nUISeqEnd;
	UINT	m_nUISeqStart;
	//}}AFX_DATA

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CExportDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Attributes
private:
	UINT	m_nSeqEnd;
	UINT	m_nSeqStart;
	UINT	m_nBaseSeq;

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CExportDlg)
	virtual BOOL OnInitDialog();
	afx_msg void OnBrowseButton();
	afx_msg void OnExportButton();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()

private:
	void GenerateSequenceProlog(CString &strInfoCode, int nStyle, int nRequest, BOOL bIn);
	void GenerateSequenceEpilog(CString &strInfoCode, int nStyle);
	void GenerateHTMLLogIndex(CFile* pFileExport, CMainFrame* pMainFrame);
	void GenerateCSVLogFile(CFile* pFileExport, CMainFrame* pMainFrame);

public:
	void OnFinishExport();
	afx_msg void OnClose();
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_EXPORTDLG_H__A53C27A4_0C58_43D0_B5B4_73570C378E9E__INCLUDED_)
