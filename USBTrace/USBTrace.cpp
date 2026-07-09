// USBTrace.cpp : Defines the class behaviors for the application.
//

#include "stdafx.h"
#include "USBTrace.h"

#include "MainFrm.h"
#include "USBTraceDoc.h"
#include "USBTraceView.h"
#include "Splash.h"

#include ".\HLinkCtrl\hlinkctl.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

BOOL bTrialVersion = FALSE;
ULONG logBufferSize = 0;

/////////////////////////////////////////////////////////////////////////////
// CUSBTraceApp

BEGIN_MESSAGE_MAP(CUSBTraceApp, CWinAppEx)
	//{{AFX_MSG_MAP(CUSBTraceApp)
	ON_COMMAND(ID_APP_ABOUT, OnAppAbout)
		// NOTE - the ClassWizard will add and remove mapping macros here.
		//    DO NOT EDIT what you see in these blocks of generated code!
	//}}AFX_MSG_MAP
	// Standard file based document commands
	ON_COMMAND(ID_FILE_NEW, CWinAppEx::OnFileNew)
	ON_COMMAND(ID_FILE_OPEN, CWinAppEx::OnFileOpen)
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CUSBTraceApp construction

CUSBTraceApp::CUSBTraceApp()
{
	// TODO: add construction code here,
	// Place all significant initialization in InitInstance
}

/////////////////////////////////////////////////////////////////////////////
// The one and only CUSBTraceApp object

CUSBTraceApp theApp;

/////////////////////////////////////////////////////////////////////////////
// CUSBTraceApp initialization

BOOL CUSBTraceApp::InitInstance()
{
	// CG: The following block was added by the Splash Screen component.
\
	{
\
		CCommandLineInfo cmdInfo;
\
		ParseCommandLine(cmdInfo);
\

\
		CSplashWnd::EnableSplashScreen(cmdInfo.m_bShowSplash);
\
	}
	AfxEnableControlContainer();

	AfxOleInit();

	// Standard initialization
	// If you are not using these features and wish to reduce the size
	//  of your final executable, you should remove from the following
	//  the specific initialization routines you do not need.

#ifdef _AFXDLL
	Enable3dControls();			// Call this when using MFC in a shared DLL
#else
	#ifdef IDE_VS6
	// Call no longer needed while using MS VS 2005
	Enable3dControlsStatic();	// Call this when linking to MFC statically
	#endif
#endif

	// Change the registry key under which our settings are stored.
	// TODO: You should modify this string to be something appropriate
	// such as the name of your company or organization.
	
	SetRegistryKey(_T("SysNucleus"));

	LoadStdProfileSettings();  // Load standard INI file options (including MRU)

	//
	// USBTrace is compatible only with Windows 2000 and above
	//
	{
		DWORD osVersion = GetVersion();
		
		DWORD majorVersion = (DWORD)(LOBYTE(LOWORD(osVersion)));

		if(majorVersion < 5)
		{
			// Windows 95/98/Me/NT4.0

			MessageBox(NULL, "USBTrace is not compatible with this version of Windows",
				"USBTrace", 0);

			return FALSE;
		}
	}

	//
	// Check if the target platform is same as that of the
	// compiled platform
	//
	{
		if(!IsPlatformCorrect())
		{
			// Error message box is displayed 
			// within the function
			return FALSE;
		}
	}

	//
	// Check if user has administrative privileges
	//
	{
		if(!IsCurrentUserLocalAdministrator())
		{
			MessageBox(NULL, "USBTrace requires administrative privileges"\
				"\n\nPlease run as administrator", "USBTrace", MB_ICONINFORMATION);

			return FALSE;
		}
	}

	//-------------------------------------------------------
	// Automatic Error Reporting
	//-------------------------------------------------------
	{
		// Show ErrorReporting Dlg only if another instance
		// of USBTrace is not running.

		if(NULL == FindWindowEx(NULL, NULL, _T("CPPToolTipForUT"), NULL))
		{
			// Check if we crashed last time

			if(TRUE == m_errReport.IfCrashOnLastRun())
			{
				m_errReport.DoModal();
			}

			m_errReport.SetGracefulShutdownFlag();
		}
	}

	bTrialVersion = FALSE;

	//-------------------------------------------------------
	// Init MFC Feature Pack
	//-------------------------------------------------------
	{
		InitContextMenuManager();
		InitShellManager();
		InitKeyboardManager();
		InitTooltipManager();
		CMFCToolTipInfo ttParams;
		ttParams.m_bVislManagerTheme = TRUE;
		theApp.GetTooltipManager()->SetTooltipParams(AFX_TOOLTIP_TYPE_ALL, 
			RUNTIME_CLASS(CMFCToolTipCtrl), &ttParams);
	}

	// Register the application's document templates.  Document templates
	//  serve as the connection between documents, frame windows and views.

	CSingleDocTemplate* pDocTemplate;
	pDocTemplate = new CSingleDocTemplate(
		IDR_MAINFRAME,
		RUNTIME_CLASS(CUSBTraceDoc),
		RUNTIME_CLASS(CMainFrame),       // main SDI frame window
		RUNTIME_CLASS(CUSBTraceView));
	AddDocTemplate(pDocTemplate);

	// Enable DDE Execute open
	EnableShellOpen();
	RegisterShellFileTypes(TRUE);

	// Parse command line for standard shell commands, DDE, file open
	CCommandLineInfo cmdInfo;
	ParseCommandLine(cmdInfo);

	// Dispatch commands specified on the command line
	if (!ProcessShellCommand(cmdInfo))
		return FALSE;

	// The one and only window has been initialized, so show and update it.
	m_pMainWnd->ShowWindow(SW_SHOW);
	m_pMainWnd->UpdateWindow();

	// Enable drag/drop open
	m_pMainWnd->DragAcceptFiles();

	return TRUE;
}

BOOL CUSBTraceApp::ExitInstance()
{
	return TRUE;
}

/////////////////////////////////////////////////////////////////////////////
// CAboutDlg dialog used for App About

class CAboutDlg : public CDialog
{
public:
	CAboutDlg();

// Dialog Data
	//{{AFX_DATA(CAboutDlg)
	enum { IDD = IDD_ABOUTBOX };
	CHLinkCtrl m_webSite;
	CHLinkCtrl m_mailSupport;
	CString	m_strVersion;
	CString	m_strCopyRight;
	CString	m_strLicense;
	//}}AFX_DATA

	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CAboutDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:
	//{{AFX_MSG(CAboutDlg)
	virtual BOOL OnInitDialog();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()

// Operations
private:
	VOID DisplayInfo();
};

CAboutDlg::CAboutDlg() : CDialog(CAboutDlg::IDD)
{
	//{{AFX_DATA_INIT(CAboutDlg)
	m_strVersion = _T("");
	m_strCopyRight = _T("");
	m_strLicense = _T("");
	//}}AFX_DATA_INIT
}

void CAboutDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CAboutDlg)
	DDX_Control(pDX, IDC_WEBSITE_STATIC, m_webSite);
	DDX_Control(pDX, IDC_SUPPORT_STATIC, m_mailSupport);
	DDX_Text(pDX, IDC_VERSION_STATIC, m_strVersion);
	DDX_Text(pDX, IDC_COPYRIGHT_STATIC, m_strCopyRight);
	DDX_Text(pDX, IDC_LICENSE_STATIC, m_strLicense);
	//}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(CAboutDlg, CDialog)
	//{{AFX_MSG_MAP(CAboutDlg)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

// App command to run the dialog
void CUSBTraceApp::OnAppAbout()
{
	CAboutDlg aboutDlg;
	aboutDlg.DoModal();
}

/////////////////////////////////////////////////////////////////////////////
// CUSBTraceApp message handlers


BOOL CUSBTraceApp::PreTranslateMessage(MSG* pMsg)
{
	// CG: The following lines were added by the Splash Screen component.
	if (CSplashWnd::PreTranslateAppMessage(pMsg))
		return TRUE;

	return CWinAppEx::PreTranslateMessage(pMsg);
}

VOID CAboutDlg::DisplayInfo()
{
	BOOL tempRetVal;
	CHAR appName[MAX_PATH];
	LPTSTR buffer = NULL;
	PVOID pData = NULL;
	DWORD verHandle = 0, verSize = 0, userNameCode = 0;
	UINT len = 0;

	CUSBTraceApp *utApp;

	do
	{
		// Get application file name

		if(0 == GetModuleFileName(AfxGetInstanceHandle(), appName, MAX_PATH))
		{
			break;
		}

		// Get version info size

		verSize = GetFileVersionInfoSize(appName, &verHandle);

		if(0 == verSize)
		{
			break;
		}

		// Allocate memory for version info

		pData = malloc(verSize);

		if(NULL == pData)
		{
			break;
		}

		// Get version info

		tempRetVal = GetFileVersionInfo(appName, verHandle, verSize, pData);

		if(FALSE == tempRetVal)
		{
			break;
		}

		// Query version 

		tempRetVal = VerQueryValue(pData, 
			"\\StringFileInfo\\040904B0\\ProductVersion", 
			(PVOID *)&buffer, 
			&len);

		if(FALSE == tempRetVal)
		{
			break;
		}

		m_strVersion = buffer;

		// Query CopyRight

		tempRetVal = VerQueryValue(pData, 
			"\\StringFileInfo\\040904B0\\LegalCopyright", 
			(PVOID *)&buffer, 
			&len);

		if(FALSE == tempRetVal)
		{
			break;
		}

		m_strCopyRight = buffer;

		// Registration Information

		utApp = (CUSBTraceApp *)AfxGetApp();

		if(NULL == utApp)
		{
			break;
		}

		if(utApp->m_regProcess.CheckIfRegistered())
		{
			CString strUserName = utApp->GetProfileString(IDS_REGINFO_PROFILE_NAME, 
			IDS_UNAME_PROFILE_NAME);

			m_strLicense = ABOUT_LICENCE_PROLOG;
			m_strLicense +=  _T("\n") + strUserName;
		}
		else
		{
			m_strLicense = ABOUT_LICENCE_UNREGISTERED;
		}
	}
	while(FALSE);
	
	if(pData)
	{
		free(pData);
		pData = NULL;
	}
}

BOOL CAboutDlg::OnInitDialog() 
{
	CDialog::OnInitDialog();
	
	// Display Version String & Registration Information

	DisplayInfo();

	// Set hyperlinks

	m_mailSupport.SetHyperLink(_T(""));

	m_webSite.SetHyperLink(_T(""));

	UpdateData(FALSE);

	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}
