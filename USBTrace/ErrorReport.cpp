/***************************************************************************
*
* Copyright (C) 2004-2006 SysNucleus
*
* NAME:
*	
*	ErrorReport.cpp
*
* DESCRIPTION:
*
*	Implementation of the CErrorReport Class 
*
*	Automatic Error Reporting after application/driver crash.
*	
*
* HISTORY: 
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	Sep 29, 2005	-	1.1	-	Sreejith	-	Initial Version
*
*	Jan 8, 2006		-	1.2	-	Sreejith	-	Added MiniDump file in the 
*												error report.
*
*	July 12, 2007	-	2.0	-	Sreejith	-	Added feature to provide
*												user details/error desc
*
****************************************************************************/

#include "stdafx.h"
#include "USBTrace.h"
#include "ErrorReport.h"

#include "log.h"
#include ".\SMTP\smtp.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CErrorReport dialog


CErrorReport::CErrorReport(CWnd* pParent /*=NULL*/)
	: CDialog(CErrorReport::IDD, pParent)
{
	//{{AFX_DATA_INIT(CErrorReport)
	m_strStatus = _T("");
	m_strTitle = _T("USBTrace has recovered from a serious error !");
	//}}AFX_DATA_INIT
}


void CErrorReport::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CErrorReport)
	DDX_Text(pDX, IDC_MESSAGE_STATIC, m_strStatus);
	DDX_Text(pDX, IDC_TITLE_STATIC, m_strTitle);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CErrorReport, CDialog)
	//{{AFX_MSG_MAP(CErrorReport)
	ON_BN_CLICKED(IDC_DONTSEND_BUTTON, OnDontsendButton)
	ON_BN_CLICKED(IDC_SENDLOG_BUTTON, OnSendlogButton)
	ON_BN_CLICKED(IDC_ADDDETAIL_BUTTON, OnAddDetailButton)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CErrorReport message handlers

BOOL CErrorReport::OnInitDialog() 
{
	CDialog::OnInitDialog();
	
	m_strStatus = _T("-> Ready to send error log to SysNucleus <-");
	
	UpdateData(FALSE);

	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

void CErrorReport::OnDontsendButton() 
{
	OnOK();
}

void CErrorReport::OnSendlogButton()
{
	m_strStatus = _T("Error reporting is not available in this build.");
	UpdateData(FALSE);
}

/*
DESCRIPTION:

  Gets the minidump file name

ARGUMENTS:

  [IN][OUT] strMiniDumpFileName	-	Points to MiniDump File Name

RETURN:

  BOOL 
*/
BOOL CErrorReport::GetMiniDumpFileName(PCHAR strMiniDumpFileName)
{
	BOOL retVal = FALSE, bWorking;
	CHAR strParsedFiles[MAX_PATH] = "\0";
	CString strLatestMiniDump = "";
	CTime timeLatestMiniDump = 0, timeTemp;
	CFileFind fileFinder;

	do
	{
		if(0 == GetWindowsDirectory(strParsedFiles, MAX_PATH))
		{
			break;
		}

		strcat_s(strParsedFiles, sizeof(strParsedFiles), "\\Minidump\\*.dmp");

		bWorking = fileFinder.FindFile(strParsedFiles);

		if(FALSE == bWorking)
		{
			break;
		}

		// Get the latest MiniDump

		while(bWorking)
		{
			bWorking = fileFinder.FindNextFile();

			if(fileFinder.IsDots() || fileFinder.IsDirectory())
			{
				continue;
			}

			fileFinder.GetLastWriteTime(timeTemp);

			if(timeTemp > timeLatestMiniDump)
			{
				strLatestMiniDump = fileFinder.GetFilePath();

				timeLatestMiniDump = timeTemp;
			}
		}

		if(strLatestMiniDump != "")
		{
			strcpy_s(strMiniDumpFileName, MAX_PATH, strLatestMiniDump);
			retVal = TRUE;
		}
	}
	while(FALSE);

	fileFinder.Close();

	return retVal;
}

/*
DESCRIPTION:

  Checks whether we crashed last time.

ARGUMENTS:

  NONE

RETURN:

  BOOL (TRUE if crashed)
*/
BOOL CErrorReport::IfCrashOnLastRun()
{
	BOOL retVal = TRUE;
	CWinApp *app;

	do
	{
		app = AfxGetApp();
		if(NULL == app)
		{
			break;
		}

		// Get last time exit status

		if(app->GetProfileInt(IDS_CONFIG_PROFILE_NAME, IDS_GRACEFUL_SHUTDOWN, 1))
		{
			retVal = FALSE;
		}
	}
	while(FALSE);

	return retVal;
}

/*
DESCRIPTION:

  Sets the Graceful shutdown flag.

ARGUMENTS:

  NONE

RETURN:

  VOID
*/
VOID CErrorReport::SetGracefulShutdownFlag()
{
	CWinApp *app = AfxGetApp();

	if(app)
	{
		// Reset Graceful Shutdown flag

		app->WriteProfileInt(IDS_CONFIG_PROFILE_NAME,
			IDS_GRACEFUL_SHUTDOWN,
			1);
	}
}

/*
DESCRIPTION:

  Display Report Form dialog

ARGUMENTS:

  NONE

RETURN:

  VOID
*/
void CErrorReport::OnAddDetailButton() 
{
	m_dlgReportForm.DoModal();
}
