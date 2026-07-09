#pragma once


// CAddCommentDlg dialog

class CAddCommentDlg : public CDialog
{
	DECLARE_DYNAMIC(CAddCommentDlg)

public:
	CAddCommentDlg(CWnd* pParent = NULL);   // standard constructor
	virtual ~CAddCommentDlg();

// Dialog Data
	enum { IDD = IDD_ADD_COMMENT };

protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	virtual BOOL OnInitDialog();
	DECLARE_MESSAGE_MAP()
public:
	// String stores comment for a particular request
	CString m_strComment;
	afx_msg void OnBnClickedOk();
};
