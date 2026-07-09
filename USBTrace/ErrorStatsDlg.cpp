/***************************************************************************
*
* Copyright (C) 2004-2011 SysNucleus
*
* NAME:
*	
*	ErrorStatsDlg.cpp
*
* DESCRIPTION:
*
* Implements Error Statistics Dialog
*	
*
* HISTORY: 
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	Feb 14, 2011	-	2.6	-	Sreejith	-	Initial Version
*
****************************************************************************/

#include "stdafx.h"
#include "USBTrace.h"
#include "ErrorStatsDlg.h"
#include "afxdialogex.h"
#include "IrpUrbTextUtils.h"

// CErrorStatsDlg dialog

IMPLEMENT_DYNAMIC(CErrorStatsDlg, CDialog)

CErrorStatsDlg::CErrorStatsDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CErrorStatsDlg::IDD, pParent)
{
	m_pErrorStats = NULL;
	m_nErrorCount = 0;
}

CErrorStatsDlg::~CErrorStatsDlg()
{
}

void CErrorStatsDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_ERRROR_LIST, m_errorList);
}


BEGIN_MESSAGE_MAP(CErrorStatsDlg, CDialog)
END_MESSAGE_MAP()


// CErrorStatsDlg message handlers

BOOL CErrorStatsDlg::OnInitDialog() 
{
	CDialog::OnInitDialog();

	// Initialize list control

	// Show grid lines in the error list
	// Highlight entire row on selection

	m_errorList.SetExtendedStyle(m_errorList.GetExtendedStyle() | \
		LVS_EX_GRIDLINES | LVS_EX_FULLROWSELECT);

	m_errorList.InsertColumn(ERROR_LIST_COL_SEQ, IDS_ERROR_LIST_COL_SEQ, LVCFMT_LEFT);
	m_errorList.InsertColumn(ERROR_LIST_COL_ERRORTYPE, IDS_ERROR_LIST_COL_ERRORTYPE, LVCFMT_LEFT);
	m_errorList.InsertColumn(ERROR_LIST_COL_DESC, IDS_ERROR_LIST_COL_DESC, LVCFMT_LEFT);
	m_errorList.InsertColumn(ERROR_LIST_COL_COUNT, IDS_ERROR_LIST_COL_COUNT, LVCFMT_LEFT);

	m_errorList.SetColumnWidth(ERROR_LIST_COL_SEQ, 40);
	m_errorList.SetColumnWidth(ERROR_LIST_COL_ERRORTYPE, 180);
	m_errorList.SetColumnWidth(ERROR_LIST_COL_DESC, 320);
	m_errorList.SetColumnWidth(ERROR_LIST_COL_COUNT, 80);

	PopulateErrorList();

	return TRUE;
}

void CErrorStatsDlg::PopulateErrorList()
{
	CString strBuffer;

	do
	{
		if((0 == m_nErrorCount) || (NULL == m_pErrorStats))
		{
			break;
		}

		for(int i=0; i < m_nErrorCount; i++)
		{
			// Seq
			strBuffer.Format("%d", i+1);
			m_errorList.InsertItem(i, strBuffer);

			// Error Type
			strBuffer = GetUSBDStatusText(m_pErrorStats[i].ulErrorStatus);
			m_errorList.SetItemText(i, ERROR_LIST_COL_ERRORTYPE, strBuffer);

			// Description
			strBuffer = GetUSBDStatusDesc(m_pErrorStats[i].ulErrorStatus);
			m_errorList.SetItemText(i, ERROR_LIST_COL_DESC, strBuffer);

			// Error Count
			strBuffer.Format("%d", m_pErrorStats[i].nCount);
			m_errorList.SetItemText(i, ERROR_LIST_COL_COUNT, strBuffer);
		}

	}while(FALSE);
}