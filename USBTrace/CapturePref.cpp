/***************************************************************************
*
* Copyright (C) 2004-2008 SysNucleus
*
* NAME:
*	
*	CapturePref.cpp
*
* DESCRIPTION:
*
*	Implementation of the CCapturePrefDlg Class 
*
*	Set capture buffer size in this dialog
*	
*
* HISTORY: 
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	May 26, 2008	-2.1.1	-	Sreejith	-	Initial Version
*
****************************************************************************/

#include "stdafx.h"
#include "USBTrace.h"
#include "MainFrm.h"
#include "CapturePref.h"
#include "log.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CCapturePrefDlg dialog


CCapturePrefDlg::CCapturePrefDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CCapturePrefDlg::IDD, pParent)
{
	//{{AFX_DATA_INIT(CCapturePrefDlg)
	m_nCaptureBufferSize = 0;
	//}}AFX_DATA_INIT
}


void CCapturePrefDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CCapturePrefDlg)
	DDX_Text(pDX, IDC_CAPBUFF_SIZE_EDIT, m_nCaptureBufferSize);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CCapturePrefDlg, CDialog)
	//{{AFX_MSG_MAP(CCapturePrefDlg)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CCapturePrefDlg message handlers

BOOL CCapturePrefDlg::OnInitDialog() 
{
	CDialog::OnInitDialog();

	// Get the current capture buffer size

	m_nCaptureBufferSize = AfxGetApp()->GetProfileInt(IDS_CONFIG_PROFILE_NAME,
		IDS_CAPTURESIZE_PROFILE_NAME,
		MAX_LOGBUFFER_FILE_SIZE_MB);

	UpdateData(FALSE);

	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

void CCapturePrefDlg::OnOK()
{
	UpdateData(TRUE);

	if((m_nCaptureBufferSize > 0) && 
		(m_nCaptureBufferSize <= MAX_CAPTURE_BUFF_SIZE_MB))
	{
		AfxGetApp()->WriteProfileInt(IDS_CONFIG_PROFILE_NAME,
			IDS_CAPTURESIZE_PROFILE_NAME,
			m_nCaptureBufferSize);

		CDialog::OnOK();
	}
	else
	{
		CDialog::OnCancel();
	}
}
