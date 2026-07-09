#if !defined(AFX_BUFFER_H__549C8EDC_D64D_49B9_85C8_FA5EF0B4CF4E__INCLUDED_)
#define AFX_BUFFER_H__549C8EDC_D64D_49B9_85C8_FA5EF0B4CF4E__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// Buffer.h : header file
//

#include "wdm.h"
#include "..\utdrv\ioctl.h"
#include ".\HexEdit\hexeditbase.h"

#define HEXEDIT_BYTES_PER_ROW 64
#define HEXEDIT_ADDRESS_SIZE  8
/////////////////////////////////////////////////////////////////////////////
// CBuffer dialog

class CBuffer : public CDialog
{
// Construction
public:
	CBuffer(CWnd* pParent = NULL);   // standard constructor

// Dialog Data
	//{{AFX_DATA(CBuffer)
	enum { IDD = IDD_BUFFER_DIALOG };
	CHexEditBase m_hexBuffer;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CBuffer)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	afx_msg void OnSize(UINT nType, int cx, int cy);
	//}}AFX_VIRTUAL

// Operations
public:
	BOOL DisplayBuffer(PLOG_DATA logData);

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CBuffer)
	virtual BOOL OnInitDialog();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_BUFFER_H__549C8EDC_D64D_49B9_85C8_FA5EF0B4CF4E__INCLUDED_)
