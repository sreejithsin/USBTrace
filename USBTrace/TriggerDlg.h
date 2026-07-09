#if !defined(AFX_TRIGGERDLG_H__0571DF43_7ED4_45FB_88A2_5C02F60ED51B__INCLUDED_)
#define AFX_TRIGGERDLG_H__0571DF43_7ED4_45FB_88A2_5C02F60ED51B__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// TriggerDlg.h : header file
//

#include "SFHelper.h"

/////////////////////////////////////////////////////////////////////////////
// CTriggerDlg dialog

class CTriggerDlg : public CDialog
{
// Construction
public:
	CTriggerDlg(CWnd* pParent = NULL);   // standard constructor
	~CTriggerDlg();						 // standard destructor

// Dialog Data
	//{{AFX_DATA(CTriggerDlg)
	enum { IDD = IDD_TRIGGER_DIALOG };
	CComboBox	m_cbStatus;
	CComboBox	m_cbDirection;
	CComboBox	m_cbData;
	CTreeCtrl	m_treeRequest;
	BOOL	m_bTriggerEnabled;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CTriggerDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Attributes
public:
	CSFHelper *m_pSFHelper;

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CTriggerDlg)
	virtual BOOL OnInitDialog();
	afx_msg void OnApplyButton();
	afx_msg void OnClickRequstTree(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnKeydownRequstTree(NMHDR* pNMHDR, LRESULT* pResult);
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_TRIGGERDLG_H__0571DF43_7ED4_45FB_88A2_5C02F60ED51B__INCLUDED_)
