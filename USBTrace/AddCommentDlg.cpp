/***************************************************************************
*
* Copyright (C) 2004-2013 SysNucleus
*
* NAME:
*	
*	AddCommentDlg.cpp
*
* DESCRIPTION:
*
*	Implementation of the CAddCommentDlg Class 
*
*	Add/Remove comments to logged requests
*	
*
* HISTORY: 
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	May 20, 2009	-	2.2.8-	Dhanya		-	Initial Version
*
****************************************************************************/

#include "stdafx.h"
#include "USBTrace.h"
#include "AddCommentDlg.h"

// CAddCommentDlg dialog

IMPLEMENT_DYNAMIC(CAddCommentDlg, CDialog)

CAddCommentDlg::CAddCommentDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CAddCommentDlg::IDD, pParent)
	, m_strComment(_T(""))
{
}

CAddCommentDlg::~CAddCommentDlg()
{
}

void CAddCommentDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
}


BEGIN_MESSAGE_MAP(CAddCommentDlg, CDialog)
	ON_BN_CLICKED(IDOK, &CAddCommentDlg::OnBnClickedOk)
END_MESSAGE_MAP()


// CAddCommentDlg message handlers

BOOL CAddCommentDlg::OnInitDialog() 
{
	CDialog::OnInitDialog();

	SetDlgItemText(IDC_COMMENT_EDIT, m_strComment);

	UpdateData(FALSE);

	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}


void CAddCommentDlg::OnBnClickedOk()
{
	GetDlgItemText(IDC_COMMENT_EDIT, m_strComment); 		
	OnOK();
}
