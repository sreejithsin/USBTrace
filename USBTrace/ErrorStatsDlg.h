#pragma once
#include "afxcmn.h"
#include "MainFrm.h"
#include "PerfDlg.h"

//------------------------------
// Constant Definitions
//------------------------------

#define ERROR_LIST_COL_SEQ			0
#define ERROR_LIST_COL_ERRORTYPE	1
#define ERROR_LIST_COL_DESC			2
#define ERROR_LIST_COL_COUNT		3

#define IDS_ERROR_LIST_COL_SEQ			_T("No.")
#define IDS_ERROR_LIST_COL_ERRORTYPE	_T("Error Type")
#define IDS_ERROR_LIST_COL_DESC			_T("Description")
#define IDS_ERROR_LIST_COL_COUNT		_T("Count")

//------------------------------
// Class Definition
//------------------------------

class CErrorStatsDlg : public CDialog
{
	DECLARE_DYNAMIC(CErrorStatsDlg)

public:
	CErrorStatsDlg(CWnd* pParent = NULL);   // standard constructor
	virtual ~CErrorStatsDlg();

// Dialog Data
	enum { IDD = IDD_ERRORSTATS_DIALOG };

protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

	// Generated message map functions
	//{{AFX_MSG(CPerfDlg)
	virtual BOOL OnInitDialog();
	//}}AFX_MSG

	DECLARE_MESSAGE_MAP()

private:
	CListCtrl m_errorList;

public:
	PERROR_STAT m_pErrorStats;
	int m_nErrorCount;

private:
	void PopulateErrorList();
};
