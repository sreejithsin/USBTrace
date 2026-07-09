/***************************************************************************
*
* Copyright (C) 2004-2007 SysNucleus
*
* NAME:
*	
*	ReportForm.cpp
*
* DESCRIPTION:
*
*	Implementation of the CReportForm Class 
*	Gets user details/description of the error
*	
*
* HISTORY: 
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	July 14, 2007	-	2.0	-	Sreejith	-	Initial Version
*
****************************************************************************/

#include "stdafx.h"
#include "USBTrace.h"
#include "ReportForm.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CReportForm dialog


CReportForm::CReportForm(CWnd* pParent /*=NULL*/)
	: CDialog(CReportForm::IDD, pParent)
{
	//{{AFX_DATA_INIT(CReportForm)
	m_strEmailAddr = _T("");
	m_strErrorDesc = _T("");
	m_strUserName = _T("");
	//}}AFX_DATA_INIT
}


void CReportForm::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CReportForm)
	DDX_Text(pDX, IDC_EMAIL_EDIT, m_strEmailAddr);
	DDX_Text(pDX, IDC_ERRORDESC_EDIT, m_strErrorDesc);
	DDX_Text(pDX, IDC_NAME_EDIT, m_strUserName);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CReportForm, CDialog)
	//{{AFX_MSG_MAP(CReportForm)
	ON_BN_CLICKED(IDC_ADD_BUTTON, OnAddButton)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CReportForm message handlers

void CReportForm::OnAddButton() 
{
	do
	{
		UpdateData(TRUE);

		// If both error description & email id are NULL
		// display error message

		if("" == m_strErrorDesc && "" == m_strEmailAddr)
		{
			MessageBox("Email ID or Problem description must be provided", 
				"USBTrace",
				MB_ICONEXCLAMATION);
			break;
		}

		OnOK();
	}
	while(FALSE);
}
