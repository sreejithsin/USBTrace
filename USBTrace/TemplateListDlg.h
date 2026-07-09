#pragma once
#include "afxwin.h"
#include "afxcmn.h"


// CTemplateListDlg dialog

class CTemplateListDlg : public CDialog
{
	DECLARE_DYNAMIC(CTemplateListDlg)

public:
	CTemplateListDlg(CWnd* pParent = NULL);   // standard constructor
	virtual ~CTemplateListDlg();

// Dialog Data
	enum { IDD = IDD_TEMPLATE_DIALOG };

protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

	DECLARE_MESSAGE_MAP()
public:
	CComboBox ctlTemplateCombo;
	BOOL OnInitDialog(); 
	TEMPLATE_STRUCTURE m_pTempStruct[10]; 
	UINT m_nNumTemplates;
	PBYTE m_bufferPtr;
	ULONG m_bufferLen;
public:
	afx_msg void OnCbnSelchangeTemplatelist();
public:
	BOOL ApplyTemplate(UINT nTemplateIndex);
public:
	CListCtrl ctlDisplayList;
};
