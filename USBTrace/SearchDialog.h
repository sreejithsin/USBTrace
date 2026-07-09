#if !defined(AFX_SEARCHDIALOG_H__D8FB3B22_53B7_4BF3_B123_54DE1C553055__INCLUDED_)
#define AFX_SEARCHDIALOG_H__D8FB3B22_53B7_4BF3_B123_54DE1C553055__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// SearchDialog.h : header file
//

#include "SFHelper.h"
#include "HexEdit.h"
#include "Buffer.h"

enum SEARCH_TYPES
{
	SearchTypeAscii,
	SearchTypeUnicode,
	SearchTypeHex
};

/////////////////////////////////////////////////////////////////////////////
// CSearchDialog dialog

class CSearchDialog : public CDialog
{
// Construction
public:
	CSearchDialog(CWnd* pParent = NULL);   // standard constructor
	~CSearchDialog();					   // standard destructor

// Dialog Data
	//{{AFX_DATA(CSearchDialog)
	enum { IDD = IDD_SEARCH_DIALOG };
	CComboBox	m_cbStatus;
	CComboBox	m_cbDirection;
	CComboBox	m_cbData;
	CHexEdit m_editSearchBuffer;
	CTreeCtrl	m_treeRequest;
	BOOL	m_bWrapCheck;
	CString	m_strBufferSearch;
	CString m_strBufferStringSearch;
	int m_nSearchType;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CSearchDialog)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Attributes
public:
	int m_lastLogMatchIndex;

	ULONG m_lastLogBufferMatchIndex;

// Attributes
private:
	CSFHelper *m_pSFHelper;

	BOOL m_bRefreshSearchList;

	BYTE m_aSearchKey[MAX_PATH];

	ULONG m_searchKeyLen;

// Implementation
private:
	void Search(BOOL bWrapSearch, int searchDir);

	BOOL SearchBuffer(PLOG_DATA logData, 
		ULONG lastMatchIndex, 
		int searchDir,
		PULONG matchIndex);

	void UpdateSearchInfo();

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CSearchDialog)
	virtual BOOL OnInitDialog();
	virtual void OnOK();
	afx_msg void OnSetfocusRequestTree(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnNextButton();
	afx_msg void OnPrevButton();
	afx_msg void OnClickRequstTree(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnKeydownRequstTree(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnSetfocusDirCombo();
	afx_msg void OnSetfocusDataCombo();
	afx_msg void OnSetfocusStatusCombo();
	afx_msg void OnSearchTypeString();
	afx_msg void OnSearchTypeHex();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_SEARCHDIALOG_H__D8FB3B22_53B7_4BF3_B123_54DE1C553055__INCLUDED_)
