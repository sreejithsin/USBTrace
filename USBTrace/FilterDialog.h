#if !defined(AFX_FILTERDIALOG_H__8559ED40_F98E_406F_95DF_DE506D244084__INCLUDED_)
#define AFX_FILTERDIALOG_H__8559ED40_F98E_406F_95DF_DE506D244084__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// FilterDialog.h : header file
//

#include "SFHelper.h"

#define IDS_FILTER_PROFILE_NAME _T("Filters")
#define IDS_APPLYFILTER_PROFILE_NAME _T("ApplyFilter")

/////////////////////////////////////////////////////////////////////////////
// CFilterDialog dialog

class CFilterDialog : public CDialog
{
// Construction
public:
	CFilterDialog(CWnd* pParent = NULL);   // standard constructor
	~CFilterDialog();					   // standard destructor

// Dialog Data
	//{{AFX_DATA(CFilterDialog)
	enum { IDD = IDD_FILTER_DIALOG };
	CComboBox	m_cbData;
	CComboBox	m_cbDirection;
	CComboBox	m_cbStatus;
	CTreeCtrl	m_treeRequest;
	BOOL		m_bFilter;
	CString		m_strEndpointList;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CFilterDialog)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Attributes
public:
	CSFHelper *m_pSFHelper;

// Operations
private:
	void ApplyFilter();

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CFilterDialog)
	afx_msg void OnApplyButton();
	virtual BOOL OnInitDialog();
	afx_msg void OnFilterCheck();
	afx_msg void OnApplyBufferButton();
	afx_msg void OnClickRequstTree(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnKeydownRequstTree(NMHDR* pNMHDR, LRESULT* pResult);
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_FILTERDIALOG_H__8559ED40_F98E_406F_95DF_DE506D244084__INCLUDED_)
