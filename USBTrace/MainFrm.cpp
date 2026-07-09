/***************************************************************************
*
* Copyright (C) 2004-2014 SysNucleus
*
* NAME:
*	
*	MainFrm.cpp
*
* DESCRIPTION:
*
*	Implementation of CMainFrame.
*	
*
* HISTORY: 
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	Sep 30, 2004	-	1.0	-	Sreejith	-	Initial Version
*
*	Nov 9, 2004		-	1.2	-	Sreejith	-	Added tooltips.
*												Changed default info display.
*
*	Feb 6, 2006		-	1.3	-	Sreejith	-	1. Added Background Logging
*												2. Added Continuous Logging
*
*	Jan 3, 2007		-	1.3.1-	Sreejith	-	Fixed bug with multiple log
*												buffer file creation.
*
*	April 14, 2007	-	2.0	-	Sreejith	-	1. Modified Menu & Toolbar 
*												2. Added device class decoding
*
*	May 26, 2008	-	2.1.1-	Sreejith	-	1. Added feature to set the 
*												   internal capture buffer size
*												2. Added platform specific checks
*												   (32bit/64bit)
*
*	Dec 18, 2008	-	2.2.6-	Dhanya		-	Added 'capture to file' feature
*
*	May 5, 2009		-	2.2.8-	Dhanya		-	Added option to 'Check for Updates' 
*												from the program's help menu
*
*	May 21, 2009	-	2.3.9-	Dhanya		-	Added option to 'Add/Remove comments' 
*												to each entry and to 'Flag/Unflag' 
*												entries
*
*	Aug 04, 2009	-	2.4	-	Sreejith	-	Any request can be set as zero-time 
*												request
*
*	Feb 14, 2011	-	2.6	-	Sreejith	-	Updated UI using MFC Feature Pack 2008
*
*	Dec 15, 2011	-	2.7	-	Sreejith	-	1. Instead of mapping the whole of Capture 
*												buffer file to view, a window of size
*												LOGBUFFER_VIEW_SIZE is mapped to view.
*												-> less memory consuption for large buffer
*												sizes and MapViewOfFile used to fail for large
*												views (close to 1GB)
*
*												2. Seperate list for Comments. Reduces 'Clear Log'
*												and app exit time while having large amount of
*												captured data
*
*	March 28, 2013	-	2.8	-	Sreejith	-	1. Added timestamping option in system time
*												2. Added option to Edit comments
*
*	Sep 10, 2014	-	3.0	-	Sreejith	-	USB 3.0 Pipe Info monitoring for PipeHandle to
*												EP address translation
*
****************************************************************************/

#include "stdafx.h"
#include <winioctl.h>
#include <wininet.h>
#include "USBTrace.h"

#include "MainFrm.h"
#include "DriverMon.h"
#include ".\inc\usbioctl.h"
#include "USBView.h"
#include "USBTraceDoc.h"
#include "USBTraceView.h"
#include "log.h"
#include "Splash.h"
#include "ExportDlg.h"
#include "..\utdrv\ioctl.h"
#include "DeviceClassManager.h"
#include "PerfDlg.h"
#include "CapturePref.h"
#include "AddCommentDlg.h"

//---------------------
// Definitions
//---------------------

#define IDS_READY	  "Ready to capture"
#define IDS_CAPTURING "Capturing...    "

typedef BOOL (WINAPI *LPFN_ISWOW64PROCESS)(HANDLE, PBOOL);

//---------------------
// External variables
//---------------------

extern ULONG logBufferSize;
extern int nSequenceNumber;
extern UCHAR g_tsType;

//---------------------
// Globals
//---------------------

CDeviceClassManager g_deviceClassManager;

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CMainFrame

IMPLEMENT_DYNCREATE(CMainFrame, CFrameWndEx)

BEGIN_MESSAGE_MAP(CMainFrame, CFrameWndEx)
	//{{AFX_MSG_MAP(CMainFrame)
	ON_WM_CREATE()
	ON_COMMAND(ID_SHOW_BUFFER, OnShowBuffer)
	ON_COMMAND(ID_SHOW_INFO, OnShowInfo)
	ON_COMMAND(ID_SHOW_USBVIEW, OnShowUsbview)
	ON_COMMAND(ID_PERF_STATISTICS, OnPerfMon)
	ON_UPDATE_COMMAND_UI(ID_PERF_STATISTICS, OnUpdatePerfMon)
	ON_UPDATE_COMMAND_UI(ID_SHOW_BUFFER, OnUpdateShowBuffer)
	ON_UPDATE_COMMAND_UI(ID_SHOW_INFO, OnUpdateShowInfo)
	ON_UPDATE_COMMAND_UI(ID_SHOW_USBVIEW, OnUpdateShowUsbview)
	ON_COMMAND(ID_STARTSTOP_MONITOR, OnStartStopMonitor)
	ON_UPDATE_COMMAND_UI(ID_STARTSTOP_MONITOR, OnUpdateStartStopMonitor)
	ON_COMMAND(ID_HELP_HELP, OnShowHelpFile)
	ON_COMMAND(ID_HELP_SENDLOG, OnSendErrorReport)
	ON_COMMAND(ID_APP_EXIT, OnAppExit)
	ON_WM_CLOSE()
	ON_COMMAND(ID_CAPTURE_NEXT_DEVICE, OnCaptureNextDevice)
	ON_UPDATE_COMMAND_UI(ID_CAPTURE_NEXT_DEVICE, OnUpdateCaptureNextDevice)
	ON_COMMAND(ID_CAPTURE_ENTIRE_DEVICESTACK, OnCaptureEntireDeviceStack)
	ON_UPDATE_COMMAND_UI(ID_CAPTURE_ENTIRE_DEVICESTACK, OnUpdateCaptureEntireDeviceStack)
	ON_COMMAND(ID_CAPTURE_BACKGROUND, OnCaptureBackground)
	ON_UPDATE_COMMAND_UI(ID_CAPTURE_BACKGROUND, OnUpdateCaptureBackground)
	ON_COMMAND(ID_CAPTURE_NONSTOP, OnCaptureNonStop)
	ON_UPDATE_COMMAND_UI(ID_CAPTURE_NONSTOP, OnUpdateCaptureNonStop)
	ON_COMMAND(ID_CAPTURE_START, OnCaptureStart)
	ON_COMMAND(ID_CAPTURE_STOP, OnCaptureStop)
	ON_COMMAND(ID_CLEAR_ALL_SELECTION, ClearAllSelection)
	ON_UPDATE_COMMAND_UI(ID_CAPTURE_START, OnUpdateCaptureStart)
	ON_UPDATE_COMMAND_UI(ID_CAPTURE_STOP, OnUpdateCaptureStop)
	ON_UPDATE_COMMAND_UI(ID_CLEAR_ALL_SELECTION, OnUpdateMenuState)
	ON_UPDATE_COMMAND_UI(ID_EDIT_SEARCH, OnUpdateMenuState)
	ON_UPDATE_COMMAND_UI(ID_EDIT_TRIGGER, OnUpdateMenuState)
	ON_UPDATE_COMMAND_UI(ID_EDIT_CLEAR, OnUpdateMenuState)
	ON_UPDATE_COMMAND_UI(ID_EDIT_FILTER, OnUpdateMenuState)
	ON_UPDATE_COMMAND_UI(ID_FILE_REFRESH, OnUpdateMenuState)
	ON_UPDATE_COMMAND_UI(ID_FILE_SAVE, OnUpdateMenuState)
	ON_UPDATE_COMMAND_UI(ID_FILE_SAVE_AS, OnUpdateMenuState)
	ON_UPDATE_COMMAND_UI(ID_FILE_OPEN, OnUpdateMenuState)
	ON_UPDATE_COMMAND_UI(ID_FILE_EXPORT, OnUpdateMenuState)
	ON_COMMAND(ID_EDIT_SEARCH, OnSearch)
	ON_COMMAND(ID_EDIT_TRIGGER, OnTrigger)
	ON_COMMAND(ID_EDIT_CLEAR, OnClear)
	ON_COMMAND(ID_EDIT_FILTER, OnFilter)
	ON_COMMAND(ID_FILE_REFRESH, OnRefresh)
	ON_COMMAND(ID_FILE_EXPORT, OnExport)
	ON_COMMAND(ID_AUTOSCROLL, OnAutoscroll)
	ON_UPDATE_COMMAND_UI(ID_AUTOSCROLL, OnUpdateAutoscroll)
	ON_COMMAND(ID_TOOLTIPS, OnToolTips)
	ON_UPDATE_COMMAND_UI(ID_TOOLTIPS, OnUpdateToolTips)
	ON_COMMAND(ID_CAPTURE_SET_BUFFER_SIZE, OnSetCaptureBufferSize)
	ON_UPDATE_COMMAND_UI(ID_CAPTURE_SET_BUFFER_SIZE, OnUpdateMenuState)
	ON_MESSAGE(WM_TOGGLE_CAPTURE, OnToggleCaptureMessage)
	ON_COMMAND(ID_CAPTURE_TOFILE, OnCaptureTofile)
	ON_UPDATE_COMMAND_UI(ID_CAPTURE_TOFILE, OnUpdateCaptureTofile)
	ON_COMMAND(ID_HELP_CHECKFORUPDATES, &CMainFrame::OnHelpCheckforupdates)
	ON_COMMAND(ID__ADDCOMMENT, &CMainFrame::OnAddComment)
	ON_COMMAND(ID__REMOVECOMMENT, &CMainFrame::OnRemoveComment)
	ON_COMMAND(ID_EDITCOMMENT, &CMainFrame::OnEditComment)
	ON_COMMAND(ID__BOOKMARK, &CMainFrame::OnToggleBookMark)
	ON_COMMAND(ID__REMOVE_BOOKMARK, &CMainFrame::OnToggleBookMark)
	ON_UPDATE_COMMAND_UI(ID__ADDCOMMENT, &CMainFrame::OnUpdateAddComment)
	ON_UPDATE_COMMAND_UI(ID__REMOVECOMMENT, &CMainFrame::OnUpdateRemoveComment)	
	ON_UPDATE_COMMAND_UI(ID__BOOKMARK, &CMainFrame::OnUpdateBookMark)
	ON_COMMAND(ID_SET_TIMEZERO, &CMainFrame::OnSetTimeZero)
	ON_UPDATE_COMMAND_UI(ID_SET_TIMEZERO, &CMainFrame::OnUpdateSetTimeZero)
	ON_COMMAND(ID_TS_PRECISION, &CMainFrame::OnSetTSPrecision)
	ON_UPDATE_COMMAND_UI(ID_TS_PRECISION, &CMainFrame::OnUpdateTSPrecision)
	ON_COMMAND(ID_TS_SYSTEM, &CMainFrame::OnSetTSSystem)
	ON_UPDATE_COMMAND_UI(ID_TS_SYSTEM, &CMainFrame::OnUpdateTSSystem)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

static UINT indicators[] =
{
	ID_SEPARATOR,           // status line indicator
	ID_INDICATOR_CAPTURENONSTOP,
	ID_INDICATOR_CAPTUREBG,
	ID_INDICATOR_HOTPLUG_CAPTURE,
	ID_INDICATOR_TRIGGER,
	ID_INDICATOR_FILTER,
	ID_INDICATOR_CAPTURE
};

/////////////////////////////////////////////////////////////////////////////
// Globals

LOG_PARAM gLogParam;

/*
DESCRIPTION:

  Get USBDEVICEINFO for the given tree item

ARGUMENTS:

  [IN] hTreeWnd		- Handle to Tree Window

  [IN] hParent		- Handle to Tree Item

RETURN:

  [OUT] PUSBDEVICEINFO - Pointer to the USBDEVICEINFO
*/
PUSBDEVICEINFO GetUsbDeviceInfo(HWND hTreeWnd, HTREEITEM hTreeItem)
{
	PUSBDEVICEINFO usbDeviceInfo = NULL;
	TV_ITEM treeItem;

	if(hTreeWnd && hTreeItem)
	{
		treeItem.mask = TVIF_HANDLE | TVIF_PARAM;
		treeItem.hItem = hTreeItem;
		TreeView_GetItem(hTreeWnd, &treeItem);

		usbDeviceInfo = (PUSBDEVICEINFO)treeItem.lParam;
	}

	return usbDeviceInfo;
}

/*
DESCRIPTION:

  Check if the platform (32bit/64bit) is correct 

ARGUMENTS:

  None

RETURN:

  [OUT] BOOL
*/
BOOL IsPlatformCorrect(void)
{
	BOOL bRetVal = TRUE;
	BOOL bWOW64Process;
	LPFN_ISWOW64PROCESS fnIsWow64Process;

	#ifdef WIN32
	{
		fnIsWow64Process = (LPFN_ISWOW64PROCESS)GetProcAddress(
			GetModuleHandle(TEXT("kernel32")),"IsWow64Process");

		// If IsWow64Process api not present, then the OS 
		// is not a 64bit edition of Windows

		if(NULL != fnIsWow64Process)
		{
			if(fnIsWow64Process(GetCurrentProcess(),&bWOW64Process))
			{
				if(bWOW64Process)
				{
					// USBTrace(32bit) is running on WOW64

					MessageBox(NULL,
						"Please install and use the 64bit edition of USBTrace",
						"USBTrace",
						MB_ICONINFORMATION);
					
					bRetVal = FALSE;
				}
			}
		}
		else
		{
			// Ignore
		}
	}
	#endif

	return bRetVal;
}

/*
DESCRIPTION:

  Finds if the current user has administrator privileges

ARGUMENTS:

  None

RETURN:

  [OUT] BOOL
*/
BOOL IsCurrentUserLocalAdministrator(void)
{
	BOOL   fReturn         = FALSE;
	DWORD  dwStatus;
	DWORD  dwAccessMask;
	DWORD  dwAccessDesired;
	DWORD  dwACLSize;
	DWORD  dwStructureSize = sizeof(PRIVILEGE_SET);
	PACL   pACL            = NULL;
	PSID   psidAdmin       = NULL;

	HANDLE hToken              = NULL;
	HANDLE hImpersonationToken = NULL;

	PRIVILEGE_SET   ps;
	GENERIC_MAPPING GenericMapping;

	PSECURITY_DESCRIPTOR     psdAdmin           = NULL;
	SID_IDENTIFIER_AUTHORITY SystemSidAuthority = SECURITY_NT_AUTHORITY;

	/*
	Determine if the current thread is running as a user that is a member 
	of the local admins group.  To do this, create a security descriptor 
	that has a DACL which has an ACE that allows only local aministrators 
	access. Then, call AccessCheck with the current thread's token and the 
	security descriptor.  It will say whether the user could access an object if 
	it had that security descriptor.  Note: you do not need to actually 
	create the object.  Just checking access against the security descriptor 
	alone will be sufficient.
	*/

	const DWORD ACCESS_READ  = 1;
	const DWORD ACCESS_WRITE = 2;

	__try
	{

		/*
		AccessCheck() requires an impersonation token.  We first get a 
		primary token and then create a duplicate impersonation token.  The
		impersonation token is not actually assigned to the thread, but is
		used in the call to AccessCheck.  Thus, this function itself never
		impersonates, but does use the identity of the thread.  If the 
		thread was impersonating already, this function uses that impersonation 
		context.
		*/

		if(!OpenThreadToken(GetCurrentThread(), \
			TOKEN_DUPLICATE|TOKEN_QUERY, TRUE, &hToken))
		{
			if(GetLastError() != ERROR_NO_TOKEN)
			__leave;

			if(!OpenProcessToken(GetCurrentProcess(), \
				TOKEN_DUPLICATE|TOKEN_QUERY, &hToken))
			__leave;
		}

		if(!DuplicateToken (hToken, SecurityImpersonation, &hImpersonationToken))
			__leave;

		/*
		Create the binary representation of the well-known SID that
		represents the local administrators group.  Then create the 
		security descriptor and DACL with an ACE that allows only local admins 
		access. After that, perform the access check.  This will determine whether
		the current user is a local admin.
		*/

		if (!AllocateAndInitializeSid(&SystemSidAuthority, 2,
									SECURITY_BUILTIN_DOMAIN_RID,
									DOMAIN_ALIAS_RID_ADMINS,
									0, 0, 0, 0, 0, 0, &psidAdmin))
			__leave;

		psdAdmin = LocalAlloc(LPTR, SECURITY_DESCRIPTOR_MIN_LENGTH);
		if (psdAdmin == NULL)
			__leave;

		if (!InitializeSecurityDescriptor(psdAdmin, SECURITY_DESCRIPTOR_REVISION))
			__leave;

		// Compute size needed for the ACL.

		dwACLSize = sizeof(ACL) + sizeof(ACCESS_ALLOWED_ACE) + \
						GetLengthSid(psidAdmin) - sizeof(DWORD);

		pACL = (PACL)LocalAlloc(LPTR, dwACLSize);
		if (pACL == NULL)
			__leave;

		if (!InitializeAcl(pACL, dwACLSize, ACL_REVISION2))
			__leave;

		dwAccessMask= ACCESS_READ | ACCESS_WRITE;

		if (!AddAccessAllowedAce(pACL, ACL_REVISION2, dwAccessMask,psidAdmin))
			__leave;

		if (!SetSecurityDescriptorDacl(psdAdmin, TRUE, pACL, FALSE))
			__leave;

		/*
		AccessCheck validates a security descriptor somewhat; set the 
		group and owner so that enough of the security descriptor is filled out 
		to make AccessCheck happy.
		*/

		SetSecurityDescriptorGroup(psdAdmin, psidAdmin, FALSE);
		SetSecurityDescriptorOwner(psdAdmin, psidAdmin, FALSE);

		if (!IsValidSecurityDescriptor(psdAdmin))
			__leave;

		dwAccessDesired = ACCESS_READ;

		/*
		Initialize GenericMapping structure even though you
		do not use generic rights.
		*/

		GenericMapping.GenericRead    = ACCESS_READ;
		GenericMapping.GenericWrite   = ACCESS_WRITE;
		GenericMapping.GenericExecute = 0;
		GenericMapping.GenericAll     = ACCESS_READ | ACCESS_WRITE;

		if (!AccessCheck(psdAdmin, hImpersonationToken, dwAccessDesired,
						&GenericMapping, &ps, &dwStructureSize, &dwStatus,
						&fReturn))
		{
			fReturn = FALSE;
			__leave;
		}
	}
	__finally
	{
		// Clean up.

		if(pACL) LocalFree(pACL);
		if(psdAdmin) LocalFree(psdAdmin);
		if(psidAdmin) FreeSid(psidAdmin);
		if(hImpersonationToken) CloseHandle(hImpersonationToken);
		if(hToken) CloseHandle(hToken);
	}

   return fReturn;
}

/////////////////////////////////////////////////////////////////////////////
// CMainFrame construction/destruction

CMainFrame::CMainFrame()
: m_bCaptureToFile(FALSE)
, m_strFilePath(_T(""))
, m_pFileHandle(NULL)
{
	CUtDrvCtl *pUtDrvCtl  = NULL;
	USBTRACE_EVENTS usbTraceEvents;

	DWORD bytesRet = 0;

	do
	{
		// Init members

		m_bMonitorActive = FALSE;

		m_bFirstTime = TRUE;

		m_bCaptureNextPluggedDevice = FALSE;

		m_bCaptureEntireDeviceStack = FALSE;

		m_bCaptureNonStop = m_bCaptureBackground = m_bCaptureToFile = FALSE;

		m_bRefreshDriverTreePending = FALSE;

		m_bAutoScroll = FALSE;

		m_bToolTips = TRUE;

		m_bSysInfoDisplayed = FALSE;

		m_threadId = GetCurrentThreadId();

		memset(&m_helpProcInfo, 0, sizeof(PROCESS_INFORMATION));

		// Create Search/Filter/Trigger dialog

		m_dlgSearch.Create(IDD_SEARCH_DIALOG);

		m_dlgFilter.Create(IDD_FILTER_DIALOG);

		m_dlgTrigger.Create(IDD_TRIGGER_DIALOG);

		// Create log buffer file

		m_hLogBufferMapFile = m_hLogBufferFile = NULL;
		
		m_pLogBufferBase = m_pLogBufferCurrent = NULL;

		m_pLogBufferMapFileBase = m_pLogBufferReadMapFileBase = NULL;

		m_pLogBufferViewBase = m_pLogBufferReadViewBase = NULL;

		m_maxLogBufferSize = 0;

		CreateLogBufferFile();

		// Create application log file

		CreateAppLogFile();

		// Add application log header

		AddAppLogHeader();

		// Load utdrv.sys

		pUtDrvCtl = &((CUSBTraceApp *)AfxGetApp())->m_utDrvCtl;

		m_bUtDrvLoaded = pUtDrvCtl->LoadDriver();

		if(FALSE == m_bUtDrvLoaded)
		{
			MessageBox("Failed to start USBTrace service\n"
				"Capture operation will be disabled",
				"USBTrace",
				MB_ICONINFORMATION);

			break;
		}

		// Load bitmaps for capture indicators

		m_bmCapOFFIcon.LoadBitmap(IDB_CAP_OFF);
		m_bmCapONIcon.LoadBitmap(IDB_CAP_ON);

		// Create Events

		m_hTerminateThread = CreateEvent(NULL, TRUE, FALSE, NULL);

		m_hLogDataAvailable = CreateEvent(NULL, FALSE, FALSE, NULL);

		m_hNewDeviceArrival = CreateEvent(NULL, TRUE, FALSE, NULL);

		// Register Events

		// Init IOCTL input structure

		usbTraceEvents.logDataAvailableEvent = m_hLogDataAvailable;
		usbTraceEvents.newDeviceArrivalEvent = m_hNewDeviceArrival;

		// TODO:
		// Disable Start/Stop capture if this
		// IOCTL fails

		UT_LOG("[CMainFrame]SendControl(IOCTL_UTDRV_REGISTER_EVENTS)");

		pUtDrvCtl->SendControl(
			IOCTL_UTDRV_REGISTER_EVENTS,
			&usbTraceEvents,
			sizeof(USBTRACE_EVENTS),
			NULL,
			0,
			&bytesRet);

		UT_LOG("[CMainFrame]SendControl returns");
	}
	while(FALSE);
}

CMainFrame::~CMainFrame()
{
	CUtDrvCtl *pUtDrvCtl = &((CUSBTraceApp *)AfxGetApp())->m_utDrvCtl;

	// Delete log buffer file

	DeleteLogBufferFile();

	// Close application log file

	CloseAppLogFile();

	// Unload utdrv.sys

	pUtDrvCtl->UnLoadDriver();

	// Delete toolbar bitmap object

	m_bmToolbar.DeleteObject();
}

/*
DESCRIPTION:

  Adds version & license information to start 
  of app log file

ARGUMENTS:

  None

RETURN:

  void
*/
void CMainFrame::AddAppLogHeader()
{
	BOOL tempRetVal;
	CHAR appName[MAX_PATH];
	LPTSTR buffer = NULL;
	PVOID pData = NULL;
	DWORD verHandle = 0, verSize = 0, userNameCode = 0;
	UINT len = 0;

	CUSBTraceApp *utApp;
	CString strLicense, strVersion;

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

		strVersion = buffer;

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

			strLicense = ABOUT_LICENCE_PROLOG;
			strLicense +=  _T(" ") + strUserName;
		}
		else
		{
			strLicense = ABOUT_LICENCE_UNREGISTERED;
		}

		UT_LOG("USBTrace: %s", strVersion);
		UT_LOG("Licensing Info : %s\r\n", strLicense);
	}
	while(FALSE);
	
	if(pData)
	{
		free(pData);
		pData = NULL;
	}
}

/*
DESCRIPTION:

  Set application look and feel
  (MFC Feature Pack)

ARGUMENTS:

  None

RETURN:

  void
*/
void CMainFrame::SetApplicatonLook(void)
{
	CMFCVisualManager::SetDefaultManager(RUNTIME_CLASS(CMFCVisualManagerVS2005));
	CDockingManager::SetDockingMode(DT_SMART);
}

int CMainFrame::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
	CString strProfile;

	// Show splash screen

	CSplashWnd::ShowSplashScreen(this);

	if (CFrameWndEx::OnCreate(lpCreateStruct) == -1)
		return -1;

	// OnCreate Function was completely modified on Feb 2011, 
	// using MFC Feature Pack 2008 in V2.6 Build 73

	// Set application look and feel : MFC Feature Pack 2008

	SetApplicatonLook();

	// Create menubar

	if(!m_wndMenuBar.Create(this))
	{
		TRACE0("Failed to create menubar\n");
		return -1;		// fail to create
	}
	
	// Create toolbar

	if (!m_wndToolBar.CreateEx(this, TBSTYLE_FLAT, WS_CHILD | WS_VISIBLE | CBRS_TOP
		| CBRS_GRIPPER | CBRS_TOOLTIPS | CBRS_FLYBY | CBRS_SIZE_DYNAMIC) ||
		!m_wndToolBar.LoadToolBar(IDR_MAINFRAME, 0, 0, FALSE, IDB_TOOLBAR_GREYED, 0, IDB_TOOLBAR_HOT))
	{
		TRACE0("Failed to create toolbar\n");
		return -1;      // fail to create
	}

	EnableDocking(CBRS_ALIGN_TOP);

	// Create statusbar

	if (!m_wndStatusBar.Create(this) ||
		!m_wndStatusBar.SetIndicators(indicators,
		  sizeof(indicators)/sizeof(UINT)))
	{
		TRACE0("Failed to create status bar\n");
		return -1;      // fail to create
	}

	m_wndStatusBar.SetPaneStyle(6, SBPS_STRETCH | SBPS_NOBORDERS);

	// Create all docking panes (USB, Info, Buffer Views)

	// USB View
	
	if(!m_wndUSBView.Create(_T("USB View"), this, CRect(0, 0, 300, 200), TRUE,
		AFX_IDW_CONTROLBAR_FIRST + 32, 
		WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN | CBRS_LEFT | CBRS_FLOAT_MULTI))
	{
		return FALSE;
	}

	HICON hUSBViewIcon = (HICON) ::LoadImage(::AfxGetResourceHandle(), MAKEINTRESOURCE(IDI_USB), IMAGE_ICON, ::GetSystemMetrics(SM_CXSMICON), ::GetSystemMetrics(SM_CYSMICON), 0);
	m_wndUSBView.SetIcon(hUSBViewIcon, FALSE);

	// Additional Information View

	if(!m_wndInfo.Create(_T("Additional Information"), this, CRect(0, 0, 500, 300), TRUE,
		AFX_IDW_CONTROLBAR_FIRST + 33, 
		WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN | 
		CBRS_BOTTOM | CBRS_FLOAT_MULTI))
	{
		return FALSE;
	}

	HICON hInfoViewIcon = (HICON) ::LoadImage(::AfxGetResourceHandle(), MAKEINTRESOURCE(IDI_INFOVIEW), IMAGE_ICON, ::GetSystemMetrics(SM_CXSMICON), ::GetSystemMetrics(SM_CYSMICON), 0);
	m_wndInfo.SetIcon(hInfoViewIcon, FALSE);

	// Buffer View

	if(!m_wndBuffer.Create(_T("Buffer"), this, CRect(0, 0, 350, 300), TRUE,
		AFX_IDW_CONTROLBAR_FIRST + 34, 
		WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN | 
		CBRS_BOTTOM | CBRS_FLOAT_MULTI))
	{
		return FALSE;
	}

	HICON hBufferViewIcon = (HICON) ::LoadImage(::AfxGetResourceHandle(), MAKEINTRESOURCE(IDI_BUFFER), IMAGE_ICON, ::GetSystemMetrics(SM_CXSMICON), ::GetSystemMetrics(SM_CYSMICON), 0);
	m_wndBuffer.SetIcon(hBufferViewIcon, FALSE);

	m_wndMenuBar.EnableDocking(CBRS_ALIGN_ANY);
	m_wndToolBar.EnableDocking(CBRS_ALIGN_ANY);
	m_wndInfo.EnableDocking(CBRS_ALIGN_ANY);
	m_wndBuffer.EnableDocking(CBRS_ALIGN_ANY);
	m_wndUSBView.EnableDocking(CBRS_ALIGN_ANY);

	DockPane(&m_wndMenuBar);
	DockPane(&m_wndToolBar);
	DockPane(&m_wndInfo);
	m_wndBuffer.DockToWindow(&m_wndInfo, CBRS_ALIGN_RIGHT);
	DockPane(&m_wndUSBView);

	EnableDocking(CBRS_ALIGN_ANY);
	EnableAutoHidePanes(CBRS_ALIGN_ANY);

	return 0;
}

BOOL CMainFrame::PreTranslateMessage(MSG* pMsg) 
{
    m_tooltip.RelayEvent(pMsg);

	return CFrameWndEx::PreTranslateMessage(pMsg);
}

BOOL CMainFrame::VerifyBarState(LPCTSTR lpszProfileName)
{
    CDockState state;
    state.LoadState(lpszProfileName);

    for (int i = 0; i < state.m_arrBarInfo.GetSize(); i++)
    {
        CControlBarInfo* pInfo = (CControlBarInfo*)state.m_arrBarInfo[i];

        ASSERT(pInfo != NULL);

        ULONG_PTR nDockedCount = pInfo->m_arrBarID.GetSize();
        if (nDockedCount > 0)
        {
            // dockbar
            for (ULONG_PTR j = 0; j < nDockedCount; j++)
            {
                ULONG_PTR nID = (ULONG_PTR) pInfo->m_arrBarID[j];
                if (nID == 0) continue; // row separator
                if (nID > 0xFFFF)
                    nID &= 0xFFFF; // placeholder - get the ID
                if (GetControlBar((UINT)nID) == NULL)
                    return FALSE;
            }
        }
        
        if (!pInfo->m_bFloating) // floating dockbars can be created later
            if (GetControlBar(pInfo->m_nBarID) == NULL)
                return FALSE; // invalid bar ID
    }

    return TRUE;
}

BOOL CMainFrame::DestroyWindow() 
{
	BOOL retVal;
	BOOL bMaximized = FALSE;
    CString strProfile, strText;
	CWinApp *app;

	do
	{
		app = AfxGetApp();

		if(NULL == app)
		{
			break;
		}

		// Save Bar State

		strProfile = IDS_BARSTATE_PROFILE_NAME;
		SaveBarState(strProfile);

		// Main frame size/placement

		WINDOWPLACEMENT wndpl;
		wndpl.length = sizeof(WINDOWPLACEMENT);

		// Get current window position and
		// maximized status

		retVal = GetWindowPlacement(&wndpl);

		if((SW_SHOWMAXIMIZED == wndpl.showCmd) || 
			((SW_SHOWMINIMIZED == wndpl.showCmd) && wndpl.flags))
		{
			bMaximized = TRUE;
		}

		strText.Format("%04d %04d %04d %04d",
			wndpl.rcNormalPosition.left,
			wndpl.rcNormalPosition.top,
			wndpl.rcNormalPosition.right,
			wndpl.rcNormalPosition.bottom);

		app->WriteProfileString(IDS_WINDOWSIZE_PROFILE_NAME, 
			IDS_WINDOWRECT_PROFILE_NAME, 
			strText);

		app->WriteProfileInt(IDS_WINDOWSIZE_PROFILE_NAME,
			IDS_WINDOWMAX_PROFILE_NAME,
			bMaximized);

		app->WriteProfileInt(IDS_CONFIG_PROFILE_NAME,
			IDS_AUTOSCROLL_PROFILE_NAME,
			m_bAutoScroll);

		app->WriteProfileInt(IDS_CONFIG_PROFILE_NAME,
			IDS_TOOLTIPS_PROFILE_NAME,
			m_bToolTips);

		app->WriteProfileInt(IDS_CONFIG_PROFILE_NAME,
			IDS_CAPTUREHOTPLUG_PROFILE_NAME,
			m_bCaptureNextPluggedDevice);

		app->WriteProfileInt(IDS_CONFIG_PROFILE_NAME,
			IDS_CAPTUREDEVSTACK_PROFILE_NAME,
			m_bCaptureEntireDeviceStack);

		app->WriteProfileInt(IDS_CONFIG_PROFILE_NAME,
			IDS_CAPTUREBG_PROFILE_NAME,
			m_bCaptureBackground);

		app->WriteProfileInt(IDS_CONFIG_PROFILE_NAME,
			IDS_CAPTURENONSTOP_PROFILE_NAME,
			m_bCaptureNonStop);

		app->WriteProfileInt(IDS_CONFIG_PROFILE_NAME,
			IDS_TS_TYPE,
			m_uchTimeStampType);

		// Set Graceful Shutdown flag
		app->WriteProfileInt(IDS_CONFIG_PROFILE_NAME,
			IDS_GRACEFUL_SHUTDOWN,
			1);

		// Close help file, if opened

		if(m_helpProcInfo.hProcess)
		{
			retVal = TerminateProcess(m_helpProcInfo.hProcess, 0);

			CloseHandle(m_helpProcInfo.hProcess);
			CloseHandle(m_helpProcInfo.hThread);
		}
	}
	while(FALSE);

	return CFrameWndEx::DestroyWindow();
}

void CMainFrame::ActivateFrame(int nCmdShow) 
{
	CString strText;
	CRect rect;
	UINT flags;
	BOOL bMaximized;
	WINDOWPLACEMENT wndpl;
	CWinApp *app;

	do
	{
		app = AfxGetApp();

		if(NULL == app)
		{
			break;
		}

		// Restore saved window position and maximized status
		// And AutoScroll/CaptureHotPlug options

		if(m_bFirstTime)
		{
			strText = app->GetProfileString(IDS_WINDOWSIZE_PROFILE_NAME,
				IDS_WINDOWRECT_PROFILE_NAME);

			if(strText.IsEmpty())
			{
				MessageBox("USBTrace needs to reset all devices connected to USB 3.0 (Super Speed) bus during each run."
					"This message will not be displayed again.",
					"USBTrace",
					MB_ICONWARNING);
			}

			//
			// If there is a USB 3.0 HC present 
			// 1. Start monitor for Pipe Information during device enumeration
			// 2. Reset all existing devices plugged in to 3.0 hubs (re-enumerate)
			//
			StartMonitorUsb3PipeInfo();

			m_bFirstTime = FALSE;


			if(strText.IsEmpty())
			{
				break;
			}
			
			rect.left = atoi((const char *)strText);
			rect.top = atoi((const char *)strText + 5);
			rect.right = atoi((const char *)strText + 10);
			rect.bottom = atoi((const char *)strText + 15);

			bMaximized = app->GetProfileInt(IDS_WINDOWSIZE_PROFILE_NAME,
				IDS_WINDOWMAX_PROFILE_NAME, 0);

			if(bMaximized)
			{
				nCmdShow = SW_SHOWMAXIMIZED;
				flags = WPF_RESTORETOMAXIMIZED;
			}
			else
			{
				nCmdShow = SW_NORMAL;
				flags = WPF_SETMINPOSITION;
			}

			wndpl.length = sizeof(WINDOWPLACEMENT);
			wndpl.showCmd = nCmdShow;
			wndpl.flags = flags;
			wndpl.ptMinPosition = CPoint(0, 0);
			
			wndpl.ptMaxPosition = \
				CPoint(-::GetSystemMetrics(SM_CXBORDER),
					   -::GetSystemMetrics(SM_CYBORDER));
			
			wndpl.rcNormalPosition = rect;

			SetWindowPlacement(&wndpl);

			// Restored AutoScroll option status
			m_bAutoScroll = app->GetProfileInt(IDS_CONFIG_PROFILE_NAME,
				IDS_AUTOSCROLL_PROFILE_NAME,
				0);

			// Restored ToolTips option status
			m_bToolTips = app->GetProfileInt(IDS_CONFIG_PROFILE_NAME,
				IDS_TOOLTIPS_PROFILE_NAME,
				1);

			// Restore HotPlug-Capture option status
			m_bCaptureNextPluggedDevice = app->GetProfileInt(IDS_CONFIG_PROFILE_NAME,
				IDS_CAPTUREHOTPLUG_PROFILE_NAME,
				0);

			// Restore Entire Device Stack-Capture option status
			m_bCaptureEntireDeviceStack = app->GetProfileInt(IDS_CONFIG_PROFILE_NAME,
				IDS_CAPTUREDEVSTACK_PROFILE_NAME,
				0);

			// Restore Capture Background option status
			m_bCaptureBackground = app->GetProfileInt(IDS_CONFIG_PROFILE_NAME,
				IDS_CAPTUREBG_PROFILE_NAME,
				0);

			// Restore Capture NonStop option status
			m_bCaptureNonStop = app->GetProfileInt(IDS_CONFIG_PROFILE_NAME,
				IDS_CAPTURENONSTOP_PROFILE_NAME,
				0);

			// Restore timestamp type
			m_uchTimeStampType = (unsigned char)app->GetProfileInt(IDS_CONFIG_PROFILE_NAME,
				IDS_TS_TYPE, TS_TYPE_PRECISION);

			// Reset Graceful Shutdown flag
			app->WriteProfileInt(IDS_CONFIG_PROFILE_NAME,
				IDS_GRACEFUL_SHUTDOWN,
				0);
		}
	}
	while(FALSE);

	// Set the Filter Status Indicator
	if(m_dlgFilter.m_pSFHelper->m_bApplyFilter)
	{
		m_wndStatusBar.SetPaneText(5, "Filter : [ON]");
	}

	// Set the Hotplug Capture Status Indicator
	if(m_bCaptureNextPluggedDevice)
	{
		m_wndStatusBar.SetPaneText(3, "Hotplug Capture : [ON]");
	}
	else
	{
		m_wndStatusBar.SetPaneText(3, "Hotplug Capture : [OFF]");
	}

	// Set the Capture Background Status Indicator
	if(m_bCaptureBackground)
	{
		m_wndStatusBar.SetPaneText(2, "Background Capture : [ON]");
	}
	else
	{
		m_wndStatusBar.SetPaneText(2, "Background Capture : [OFF]");
	}

	// Set the Continuous Capture Status Indicator
	if(m_bCaptureNonStop)
	{
		m_wndStatusBar.SetPaneText(1, "Continuous Capture : [ON]");
	}
	else
	{
		m_wndStatusBar.SetPaneText(1, "Continuous Capture : [OFF]");
	}

	// Set text OFF
	m_wndStatusBar.SetPaneText(6, IDS_READY);			

	// Set icon OFF
	m_wndStatusBar.SetPaneIcon(6, m_bmCapOFFIcon);	

	CFrameWndEx::ActivateFrame(nCmdShow);
	m_wndStatusBar.Invalidate();
}

BOOL CMainFrame::PreCreateWindow(CREATESTRUCT& cs)
{
	if( !CFrameWndEx::PreCreateWindow(cs) )
		return FALSE;
	// TODO: Modify the Window class or styles here by modifying
	//  the CREATESTRUCT cs

	return TRUE;
}

/////////////////////////////////////////////////////////////////////////////
// CMainFrame diagnostics

#ifdef _DEBUG
void CMainFrame::AssertValid() const
{
	CFrameWndEx::AssertValid();
}

void CMainFrame::Dump(CDumpContext& dc) const
{
	CFrameWndEx::Dump(dc);
}

#endif //_DEBUG

/////////////////////////////////////////////////////////////////////////////
// CMainFrame message handlers

void CMainFrame::OnShowBuffer() 
{
	m_wndBuffer.ShowPane(!m_wndBuffer.IsVisible(), FALSE, TRUE);
}

void CMainFrame::OnShowInfo() 
{
	m_wndInfo.ShowPane(!m_wndInfo.IsVisible(), FALSE, TRUE);
}

void CMainFrame::OnShowUsbview() 
{
	m_wndUSBView.ShowPane(!m_wndUSBView.IsVisible(), FALSE, TRUE);
}

// Added in V2.1.0 (Build 39) Feb 26, 2008
// to display performance statistics window

void CMainFrame::OnPerfMon()
{
	CPerfDlg perfDlg;

	perfDlg.DoModal();
}

void CMainFrame::OnUpdatePerfMon(CCmdUI* pCmdUI)
{
	OnUpdateMenuState(pCmdUI);
}


void CMainFrame::OnUpdateShowBuffer(CCmdUI* pCmdUI) 
{
	pCmdUI->SetCheck(m_wndBuffer.IsVisible());

	// Added in V1.2 on Nov 21, 2005
	//
	// Ugly hack to display system information
	// on all versions of explorer (Including the
	// one's whose document creation is delayed

	if(!m_bSysInfoDisplayed)
	{
		// Display system information as default

		m_bSysInfoDisplayed = m_wndInfo.m_wndDlg.DisplaySysInfo();
	}
}

void CMainFrame::OnUpdateShowInfo(CCmdUI* pCmdUI) 
{
	pCmdUI->SetCheck(m_wndInfo.IsVisible());
}

void CMainFrame::OnUpdateShowUsbview(CCmdUI* pCmdUI) 
{
	pCmdUI->SetCheck(m_wndUSBView.IsVisible());
}

void CMainFrame::OnCaptureNextDevice() 
{
	m_bCaptureNextPluggedDevice = !m_bCaptureNextPluggedDevice;

	if(m_bCaptureNextPluggedDevice)
	{
		m_wndStatusBar.SetPaneText(3, "Hotplug Capture : [ON]");
	}
	else
	{
		m_wndStatusBar.SetPaneText(3, "Hotplug Capture : [OFF]");
	}
}

void CMainFrame::OnUpdateCaptureNextDevice(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(m_bCaptureNextPluggedDevice);

	OnUpdateMenuState(pCmdUI);
}

void CMainFrame::OnCaptureEntireDeviceStack() 
{
	m_bCaptureEntireDeviceStack = !m_bCaptureEntireDeviceStack;
}

void CMainFrame::OnUpdateCaptureEntireDeviceStack(CCmdUI* pCmdUI)
{
	pCmdUI->SetCheck(m_bCaptureEntireDeviceStack);

	OnUpdateMenuState(pCmdUI);
}

void CMainFrame::OnCaptureBackground()
{
	m_bCaptureBackground = !m_bCaptureBackground;

	if(m_bCaptureBackground)
	{
		m_wndStatusBar.SetPaneText(2, "Background Capture : [ON]");

		MessageBox("Logged requests are displayed only when capture operation is stopped ! \n" \
			"This will improve capturing performance.", 
			"USBTrace (Background Capturing Enabled)",
			MB_ICONINFORMATION);
	}
	else
	{
		m_wndStatusBar.SetPaneText(2, "Background Capture : [OFF]");
	}
}

void CMainFrame::OnUpdateCaptureBackground(CCmdUI *pCmdUI)
{
	pCmdUI->SetCheck(m_bCaptureBackground);

	OnUpdateMenuState(pCmdUI);

	pCmdUI->Enable(!m_bCaptureToFile);

	OnUpdateMenuState(pCmdUI);
}

void CMainFrame::OnCaptureNonStop()
{
	m_bCaptureNonStop = !m_bCaptureNonStop;

	if(m_bCaptureNonStop)
	{
		m_wndStatusBar.SetPaneText(1, "Continuous Capture : [ON]");
	}
	else
	{
		m_wndStatusBar.SetPaneText(1, "Continuous Capture : [OFF]");
	}
}

void CMainFrame::OnUpdateCaptureNonStop(CCmdUI *pCmdUI)
{
	pCmdUI->SetCheck(m_bCaptureNonStop);

	OnUpdateMenuState(pCmdUI);

	pCmdUI->Enable(!m_bCaptureToFile);

	OnUpdateMenuState(pCmdUI);
}

void CMainFrame::OnCaptureStart() 
{
	OnStartStopMonitor();
}

void CMainFrame::OnAutoscroll() 
{
	m_bAutoScroll = !m_bAutoScroll;
}

void CMainFrame::OnUpdateAutoscroll(CCmdUI* pCmdUI) 
{
	pCmdUI->SetCheck(m_bAutoScroll);

	OnUpdateMenuState(pCmdUI);
}

void CMainFrame::OnToolTips() 
{
	m_bToolTips = !m_bToolTips;
}

void CMainFrame::OnUpdateToolTips(CCmdUI* pCmdUI) 
{
	pCmdUI->SetCheck(m_bToolTips);

	OnUpdateMenuState(pCmdUI);
}

void CMainFrame::OnUpdateCaptureStart(CCmdUI* pCmdUI) 
{
	if(m_bMonitorActive)
	{
		pCmdUI->Enable(FALSE);
	}
	else
	{
		pCmdUI->Enable(TRUE);
	}
}

void CMainFrame::OnUpdateAddComment(CCmdUI *pCmdUI)
{
	int index = 0;
	PLOG_DATA logData;

	CListCtrl *pListLogData = &(((CUSBTraceView *)GetActiveView())->GetListCtrl());	
	POSITION selPosition = pListLogData->GetFirstSelectedItemPosition();	

	if(selPosition && !m_bMonitorActive)
	{
		// Get selected item

		index = pListLogData->GetNextSelectedItem(selPosition);
		logData = GetLogDataAtIndex(index);

		if(!logData)
		{
			pCmdUI->Enable(FALSE);
		}		
		else if(logData->pComment)
		{
			pCmdUI->Enable(FALSE);			
		}
		else
		{
			pCmdUI->Enable(TRUE);				
		}
	}
	else
	{
		pCmdUI->Enable(FALSE);	
	}
}

void CMainFrame::OnUpdateRemoveComment(CCmdUI *pCmdUI)
{
	int index = 0;
	PLOG_DATA logData;

	CListCtrl *pListLogData = &(((CUSBTraceView *)GetActiveView())->GetListCtrl());	
	POSITION selPosition = pListLogData->GetFirstSelectedItemPosition();	

	if(selPosition && !m_bMonitorActive)
	{
		// Get selected item

		index = pListLogData->GetNextSelectedItem(selPosition);
		logData = GetLogDataAtIndex(index);

		if(!logData)
		{
			pCmdUI->Enable(FALSE);
		}		
		else if(logData->pComment)
		{
			pCmdUI->Enable(TRUE);			
		}
		else
		{
			pCmdUI->Enable(FALSE);				
		}
	}
	else
	{
		pCmdUI->Enable(FALSE);	
	}
}

void CMainFrame::OnUpdateBookMark(CCmdUI *pCmdUI)
{
	int index = 0;
	PLOG_DATA logData;

	CListCtrl *pListLogData = &(((CUSBTraceView *)GetActiveView())->GetListCtrl());	
	POSITION selPosition = pListLogData->GetFirstSelectedItemPosition();	

	if(selPosition && !m_bMonitorActive)
	{
		// Get selected item

		index = pListLogData->GetNextSelectedItem(selPosition);
		logData = GetLogDataAtIndex(index);

		if(logData)
		{
			pCmdUI->Enable(TRUE);
		}		
		else
		{
			pCmdUI->Enable(FALSE);				
		}
	}
	else
	{
		pCmdUI->Enable(FALSE);	
	}
}

void CMainFrame::OnUpdateSetTimeZero(CCmdUI *pCmdUI)
{
	int index = 0;

	CListCtrl *pListLogData = &(((CUSBTraceView *)GetActiveView())->GetListCtrl());	
	POSITION selPosition = pListLogData->GetFirstSelectedItemPosition();	

	if(selPosition && !m_bMonitorActive)
	{
		pCmdUI->Enable(TRUE);
	}
	else
	{
		pCmdUI->Enable(FALSE);	
	}
}

// Added on Dec 18th, 2008 (V2.2.6, Build 55)

void CMainFrame::OnCaptureTofile()
{
	m_bCaptureToFile = !m_bCaptureToFile;
	
	if(m_bCaptureToFile)
	{		
		CFileDialog fileOpenDlg(FALSE, ".utl", NULL, 
			OFN_OVERWRITEPROMPT, "UTL Log (*.utl)|*.utl");
		
		if(IDOK == fileOpenDlg.DoModal())
		{
			m_strFilePath = fileOpenDlg.GetPathName();		

			MessageBox("Captured data will be directly saved to file! \n\n" \
					   "GUI will not be updated", 
			"USBTrace (File Capturing Enabled)",
			MB_ICONINFORMATION);	
		}		
		else
		{
			m_bCaptureToFile = !m_bCaptureToFile;	
		}
	}
}

void CMainFrame::OnUpdateCaptureTofile(CCmdUI *pCmdUI)
{
	pCmdUI->SetCheck(m_bCaptureToFile);		

	OnUpdateMenuState(pCmdUI);	
}

// Added on May 26th, 2008 (V2.1.1, Build 46)

void CMainFrame::OnSetCaptureBufferSize()
{
	CCapturePrefDlg dlgCapturePref;

	if(IDOK == dlgCapturePref.DoModal())
	{
		//  Delete the current capture buffer contents

		ClearLogView();

		// Re-Create the log file

		DeleteLogBufferFile();
		CreateLogBufferFile();
	}
}

void CMainFrame::OnCaptureStop() 
{
	OnStartStopMonitor();
}

void CMainFrame::OnUpdateCaptureStop(CCmdUI* pCmdUI) 
{
	if(m_bMonitorActive)
	{
		pCmdUI->Enable(TRUE);
	}
	else
	{
		pCmdUI->Enable(FALSE);
	}
}

void CMainFrame::OnUpdateMenuState(CCmdUI* pCmdUI) 
{
	if(m_bMonitorActive)
	{
		pCmdUI->Enable(FALSE);
	}
	else
	{
		pCmdUI->Enable(TRUE);
	}
}

void CMainFrame::OnSendErrorReport()
{
	CErrorReport dlgSendErrorReport;
	dlgSendErrorReport.m_strTitle = _T("Send Error Report to SysNucleus");

	dlgSendErrorReport.DoModal();
}

void CMainFrame::OnShowHelpFile()
{
	BOOL retVal;
	DWORD exitCode;
	size_t index;
	CHAR helpCommand[MAX_PATH], helpFileName[MAX_PATH];
	STARTUPINFO startupInfo;

	do
	{
		// Check if the help is already displayed

		if(m_helpProcInfo.hProcess)
		{
			retVal = GetExitCodeProcess(m_helpProcInfo.hProcess, &exitCode);

			if(retVal && (STILL_ACTIVE == exitCode))
			{
				// Help already displayed
				break;
			}
			else
			{
				CloseHandle(m_helpProcInfo.hProcess);
				CloseHandle(m_helpProcInfo.hThread);

				memset(&m_helpProcInfo, 0, sizeof(PROCESS_INFORMATION));
			}
		}

		// Clean startup information

		memset(&startupInfo, 0, sizeof(STARTUPINFO));
		startupInfo.cb = sizeof(STARTUPINFO);

		// Format the help command

		if(0 == GetModuleFileName(AfxGetInstanceHandle(), helpFileName, MAX_PATH))
		{
			break;
		}

		index = strlen(helpFileName);

		helpFileName[index-3] = 'c';
		helpFileName[index-2] = 'h';
		helpFileName[index-1] = 'm';

		sprintf_s(helpCommand, sizeof(helpCommand), IDS_HELPCMD_FORMAT, helpFileName);

		// Show the html help file

		retVal = CreateProcess(NULL,
			helpCommand,
			NULL,
			NULL,
			FALSE,
			0,
			NULL,
			NULL,
 			&startupInfo,
			&m_helpProcInfo);

		if(FALSE == retVal)
		{
			memset(&m_helpProcInfo, 0, sizeof(PROCESS_INFORMATION));

			MessageBox("Failed to launch the help file", "USBTrace", MB_ICONEXCLAMATION);
		}
	}
	while(FALSE);
}

LRESULT CMainFrame::OnToggleCaptureMessage(WPARAM wParam, LPARAM lParam)
{
	OnStartStopMonitor();
	return 0;
}

void CMainFrame::OnStartStopMonitor() 
{
	CUSBView *pUSBView = &m_wndUSBView.m_wndDlg;

	UT_LOG("[OnStartStopMonitor]Enter");

	do
	{
		// Reset device cache size

		pUSBView->m_deviceCacheSize = 0;

		// Check if utdrv is loaded

		if(FALSE == m_bUtDrvLoaded)
		{
			MessageBox("Failed to start USBTrace service\n"
				"Capture operation is disabled",
				"USBTrace",
				MB_ICONINFORMATION);

			break;
		}

		// Check log buffer 

		if(0 == m_maxLogBufferSize)
		{
			MessageBox("Unable to create log buffer file.\n"
				"Capture operation is disabled.\n\n"
				"Please check whether enough disk space is available.",
				"USBTrace",
				MB_ICONINFORMATION);

			break;
		}

		m_bMonitorActive = !m_bMonitorActive;

		if(m_bMonitorActive)
		{
			// Wait timeout added on June 2, 2008 (V2.1.1 Build 46)
			// to avoid application hang problem

			if(WAIT_TIMEOUT == pUSBView->AcquireDeviceTreeLock(DEVTREE_WAIT_TIMEOUT))
			{
				m_bMonitorActive = FALSE;
				break;
			}
			
			// Modified on May 09, 2008 (V2.1.0 Build 44)
			// to avoid the application hang problem while
			// monitoring is started soon after 'stop monitor',
			// when a device_change event has happened in the previous
			// capture session
			// Eg:- Start hot plug capture > plug in device > stop & start capture

			if(WAIT_TIMEOUT == pUSBView->AcquireDriverTreeLock(DEVTREE_WAIT_TIMEOUT))
			{
				// AcquireDriverTreeLock timed out
				// Fail start monitor call and break out
				// Better to fail start monitor than to hang application

				pUSBView->ReleaseDeviceTreeLock();
				m_bMonitorActive = FALSE;
				break;
			}

			// Start monitoring activity

			StartMonitor();

			// If no Device/Device Object selected for monitoring

			if(FALSE == m_bDeviceChecked)
			{
				m_bMonitorActive = FALSE;

				MessageBox("No Device/Device Object selected for capture", 
					"USBTrace",
					MB_ICONINFORMATION);
			}
			else
			{
				// Set text ON
				m_wndStatusBar.SetPaneText(6, IDS_CAPTURING);			

				// Set icon ON
				m_wndStatusBar.SetPaneIcon(6, m_bmCapONIcon);
			}

			pUSBView->ReleaseDriverTreeLock();
			pUSBView->ReleaseDeviceTreeLock();
		}
		else
		{
			// Set TerminateThread event

			SetEvent(m_hTerminateThread);

			// Stop all monitoring activity

			m_driverMon.StopMonitor();

			// Stop all hub monitoring for device arrival

			if(m_bCaptureNextPluggedDevice)
			{
				m_driverMon.DeactivateDeviceArrivalMonitor();
			}

			// Close file if 'capture to file' is enabled
			
			if(m_bCaptureToFile && m_pFileHandle)
			{
				m_pFileHandle->Close();
				delete m_pFileHandle;
				m_pFileHandle = NULL;
				MessageBox("Captured data saved to : \'" + 
					m_strFilePath + "\'", 
				"USBTrace",
				MB_ICONINFORMATION);
			}

			// Load logged data to UI if background logging
			// has been enabled

			if(m_bCaptureBackground)
			{
				DelayedLoadLog();
			}

			// Refresh Driver Tree if DEVICE_CHANGE msg was
			// received during capture operation

			if(m_bRefreshDriverTreePending)
			{
				m_bRefreshDriverTreePending = FALSE;

				// Refresh driver tree in a thread so that the GUI
				// is not hanged.

				AfxBeginThread((AFX_THREADPROC)RefreshDriverTreeThread, pUSBView);
			}

			// Set text OFF
			m_wndStatusBar.SetPaneText(6, IDS_READY);			

			// Set icon OFF
			m_wndStatusBar.SetPaneIcon(6, m_bmCapOFFIcon);

			// Added on July 4, 2005 to avoid blank info
			// and buffer view, when an item is selected 
			// during capture.

			// Display info of selected log item (if any)

			DisplayInfo();
		}
	}
	while(FALSE);

	UT_LOG("[OnStartStopMonitor]Exit");
}

void CMainFrame::OnUpdateStartStopMonitor(CCmdUI* pCmdUI) 
{
	if(m_bMonitorActive)
	{
		pCmdUI->SetText(IDS_STOP_MONITOR);
	}
	else
	{
		pCmdUI->SetText(IDS_START_MONITOR);
	}
}

/*
DESCRIPTION:

  Load logged data which has been captured in background

ARGUMENTS:

  None

RETURN:

  void
*/
void CMainFrame::DelayedLoadLog()
{
	CUSBTraceView *pUSBTraceView = NULL;
	PLOG_DATA logData = NULL;
	PCHAR pTemp = (PCHAR)m_pLogBufferBGLogBase;
	ULONG logDataSize = 0;

	BeginWaitCursor();

	do
	{
		pUSBTraceView = (CUSBTraceView *)(GetActiveView());
		if(NULL == pUSBTraceView)
		{
			break;
		}

		CListCtrl& listLog = pUSBTraceView->GetListCtrl();

		// If Continuous Capturing is enabled set pTemp
		// to the base of the continuous buffer

		if(m_bCaptureNonStop)
		{
			pTemp = (PCHAR)m_pLogContinuousBufferBase;
		}

		// Initialize progress bar

		m_wndStatusBar.EnablePaneProgressBar(0, m_nLogToLoad);
		
		// Parse and populate list view control

		for(int i = 0; i < m_nLogToLoad; i++)
		{
			logData = (PLOG_DATA)GetMappedAddress((ULONG_PTR)pTemp);

			// Check boundary conditions

			if(m_bCaptureNonStop)
			{
				// If at end of a buffer bank, set
				// to the base of the other buffer bank

				if(((PCHAR)pTemp >= m_pLogBuffer1End) && \
					((PCHAR)pTemp < m_pLogBuffer2Base))
				{
					pTemp = (PCHAR)m_pLogBuffer2Base;
				}
				else if((PCHAR)pTemp >= m_pLogBuffer2End)
				{
					pTemp = (PCHAR)m_pLogBufferBase;
				}
				
				logData = (PLOG_DATA)GetMappedAddress((ULONG_PTR)pTemp);
			}
			else if((pTemp + logData->logDataSize) > m_pLogBufferCurrent)
			{
				break;
			}

			// Add to list view

			if(FALSE == AddLogDataToList(&listLog, logData, (ULONG_PTR)pTemp, NULL, m_bAutoScroll))
			{
				break;
			}

			// Update progress

			m_wndStatusBar.SetPaneProgress(0, i);

			// Forward

			pTemp = (PCHAR)pTemp + logData->logDataSize;
		}
	}
	while(FALSE);

	m_wndStatusBar.EnablePaneProgressBar(0, -1);
	EndWaitCursor();
}

/*
DESCRIPTION:

  Displays info for the selected log view item, if any.

ARGUMENTS:

  None

RETURN:

  void
*/
void CMainFrame::DisplayInfo()
{
	CInfo *pInfo = NULL;
	CBuffer *pBuffer = NULL;
	PLOG_DATA logData = NULL;
	POSITION pos;
	int index = 0;

	CListCtrl& listLogData = ((CUSBTraceView *)GetActiveView())->GetListCtrl();

	pos = listLogData.GetFirstSelectedItemPosition();

	if(pos)
	{
		// Get index of selected item

		index = listLogData.GetNextSelectedItem(pos);

		logData = GetLogDataAtIndex(index);

		if(logData)
		{
			// Display Info
			pInfo = (CInfo *)&m_wndInfo.m_wndDlg;
			pInfo->DisplayInfo(logData);

			// Display Buffer
			pBuffer = (CBuffer *)&m_wndBuffer.m_wndDlg;
			pBuffer->DisplayBuffer(logData);
		}

		// Retain focus in the list log view

		listLogData.SetFocus();
	}
}

/*
DESCRIPTION:
	
	Creates the memory mapped file which will be 
	used as the log buffer.

ARGUMENTS:

  None

RETURN:

  BOOL
*/
BOOL CMainFrame::CreateLogBufferFile()
{
	BOOL retVal = FALSE;
	TCHAR chCurDir[MAX_PATH];
	int i = 0;
	int nCaptureBufferSizeinMB;
	SYSTEM_INFO sysInfo = {0};

	// Get the current directory

	GetCurrentDirectory(MAX_PATH, chCurDir);

	do
	{
		// Code modified on Jan 3, 2007 in V1.3.1 Build 22
		// to fix bug while multiple instances of USBTrace are
		// opened.
		//
		// Fix : Use seperate log buffer file for each instance.

		// Build log buffer file name

		m_strLogBufferFileName.Format(IDS_LOGBUFFER_FILE_NAME, chCurDir, i);

		// Create log buffer file

		m_hLogBufferFile = CreateFile(m_strLogBufferFileName, 
			GENERIC_READ | GENERIC_WRITE,
			0,
			NULL,
			CREATE_ALWAYS,
			FILE_ATTRIBUTE_HIDDEN,
			NULL);

		if(INVALID_HANDLE_VALUE == m_hLogBufferFile)
		{
			// If the file is already opened by another
			// instance of USBTrace, continue with another 
			// name
			//
			// More than 10 multiple instances not allowed
			
			if((ERROR_SHARING_VIOLATION == GetLastError()) && (i < 10))
			{
				i++;
				continue;
			}

			UT_LOG("[CreateLogBufferFile] CreateFile(_utrace_logfile_tmp) failed");
			m_maxLogBufferSize = 0;
			break;
		}

		// Modified on May 26, 2008 (V2.1.1, Build 46)
		// to enable capture buffer size to be configured by the user

		nCaptureBufferSizeinMB = \
			AfxGetApp()->GetProfileInt(IDS_CONFIG_PROFILE_NAME,
			IDS_CAPTURESIZE_PROFILE_NAME, MAX_LOGBUFFER_FILE_SIZE_MB);

		m_maxLogBufferSize = nCaptureBufferSizeinMB * 1024 * 1024;

		do
		{
			// Create file mapping object

			m_hLogBufferMapFile = CreateFileMapping(m_hLogBufferFile,
				NULL,
				PAGE_READWRITE,
				0,
				m_maxLogBufferSize,
				NULL);

			if(NULL == m_hLogBufferMapFile)
			{
				UT_LOG("[CreateLogBufferFile] Decrementing log buffer file size");

				// Requested size is not available, decrease 
				// log buffer file size and try again 

				m_maxLogBufferSize -= LOGBUFFER_FILE_SIZE_ADJUST;
			}
			else
			{
				break;
			}
		}
		while(m_maxLogBufferSize > LOGBUFFER_FILE_SIZE_ADJUST);

		if(NULL == m_hLogBufferMapFile)
		{
			UT_LOG("[CreateLogBufferFile] CreateFileMapping(_utrace_logfile_tmp) failed");

			m_maxLogBufferSize = 0;
			break;
		}

		// Create view of the mapped file

		m_pLogBufferMapFileBase = MapViewOfFile(m_hLogBufferMapFile,
			FILE_MAP_ALL_ACCESS,
			0,
			0,
			min(LOGBUFFER_VIEW_SIZE, m_maxLogBufferSize));

		if(NULL == m_pLogBufferMapFileBase)
		{
			UT_LOG("[CreateLogBufferFile] MapViewOfFile(_utrace_logfile_tmp) failed");
			
			m_maxLogBufferSize = 0;
			break;
		}

		m_pLogBufferCurrent = m_pLogBufferBase = m_pLogBufferViewBase = 0;

		// Get System Granularity

		GetSystemInfo(&sysInfo);
		m_dwSysGran = sysInfo.dwAllocationGranularity;

		retVal = TRUE;
		break;
	}
	while(TRUE);

	return retVal;
}

/*
DESCRIPTION:

	Get address of the given offset in the mapped buffer. Map view
	if already not mapped.

ARGUMENTS:

  [IN] offset			-	File Offet to be translated to memory map view address

  [IN/OUT] pMapFileBase	-	Base pointer of the currently mapped view

  [IN/OUT] pViewBase	-	Base offset of the currently mapped view

RETURN:

  Memory mapped view address
*/
LPVOID CMainFrame::MapAddress(ULONG_PTR offset, LPVOID &pMapFileBase, LPVOID &pViewBase)
{
	LPVOID pMappedAddress = NULL;
	ULONG_PTR ulFileOffset = 0;

	if(pMapFileBase && 
		(offset >= (ULONG_PTR)pViewBase) && 
		((ULONG_PTR)offset < 
		((ULONG_PTR)pViewBase + LOGBUFFER_VIEW_SIZE - LOGBUFFER_LOAD_GAP)))
	{
		// Address already mapped in view. 
	}
	else
	{
		// Address does not fall in the currently mapped view. 
		// Unmap current view.

		if(pMapFileBase)
		{
			UnmapViewOfFile(pMapFileBase);
			pMapFileBase = NULL;
		}

		// Create new mapping

		// New offset where the view starts
		if(offset > LOGBUFFER_VIEW_SIZE/2)
		{
			ulFileOffset = (ULONG_PTR)offset - (ULONG_PTR)(LOGBUFFER_VIEW_SIZE/2);
		}
		else
		{
			ulFileOffset = 0;
		}

		// Adjust offset to align to system granularity
		ulFileOffset  = ((ULONG)(ulFileOffset/m_dwSysGran)) * m_dwSysGran;

		pMapFileBase =  MapViewOfFile(m_hLogBufferMapFile,
			FILE_MAP_ALL_ACCESS,
			0,
			(ULONG)ulFileOffset,
			min(LOGBUFFER_VIEW_SIZE, (m_maxLogBufferSize - (ULONG)ulFileOffset)));

		pViewBase = (LPVOID)ulFileOffset;
	}

	if(pMapFileBase)
	{
		// Calculate mapped view address

		pMappedAddress = (LPVOID)((ULONG_PTR)pMapFileBase + 
			(offset - (ULONG_PTR)pViewBase));
	}

	return pMappedAddress;
}

/*
DESCRIPTION:
	
	Get address in the mapped memory view of the given
	file offset (FOR WRITING).

ARGUMENTS:

  [IN] offset	-	File Offet to be translated to memory map view address

RETURN:

  Memory mapped view address
*/
LPVOID CMainFrame::GetMappedAddress(ULONG_PTR offset)
{
	return MapAddress(offset, m_pLogBufferMapFileBase, m_pLogBufferViewBase);
}

/*
DESCRIPTION:
	
	Get address in the mapped memory view of the given
	file offset (FOR READING).

ARGUMENTS:

  [IN] offset	-	File Offet to be translated to memory map view address

RETURN:

  Memory mapped view address
*/
LPVOID CMainFrame::GetReadMappedAddress(ULONG_PTR offset)
{
	return MapAddress(offset, m_pLogBufferReadMapFileBase, m_pLogBufferReadViewBase);
}

/*
DESCRIPTION:
	
	Get LOG_DATA at the given List Control Index.

ARGUMENTS:

  [IN] index	-	List control index

RETURN:

  PLOG_DATA
*/
PLOG_DATA CMainFrame::GetLogDataAtIndex(int index)
{
	PLOG_DATA pLogData = NULL;
	CUSBTraceView *pUSBTraceView = (CUSBTraceView *)GetActiveView();
	CListCtrl& listLog = pUSBTraceView->GetListCtrl();
	ULONG_PTR logDataOffset;

	logDataOffset = listLog.GetItemData(index);

	if(logDataOffset >= 0)
	{
		pLogData = (PLOG_DATA)GetReadMappedAddress(logDataOffset);
	}

	return pLogData;
}

/*
DESCRIPTION:
	
	Deletes the memory mapped file which is
	used as the log buffer.

ARGUMENTS:

  None

RETURN:

  BOOL
*/
BOOL CMainFrame::DeleteLogBufferFile()
{
	BOOL retVal = FALSE;

	do
	{
		if(m_pLogBufferMapFileBase)
		{
			UnmapViewOfFile(m_pLogBufferMapFileBase);
		}

		if(m_hLogBufferMapFile)
		{
			CloseHandle(m_hLogBufferMapFile);
		}

		if(m_hLogBufferFile && (INVALID_HANDLE_VALUE != m_hLogBufferFile))
		{
			CloseHandle(m_hLogBufferFile);

			DeleteFile(m_strLogBufferFileName);
		}
	}
	while(FALSE);

	return retVal;
}

/*
DESCRIPTION:
	
	Start Monitoring Drivers

ARGUMENTS:

  None

RETURN:

  None
*/
void CMainFrame::StartMonitor()
{
	CUSBView *pUSBView = &m_wndUSBView.m_wndDlg;
	CListCtrl *pListLogData;

	if(m_bCaptureNextPluggedDevice)
	{
		ActivateDeviceArrivalMonitor();

		// Irrespective of whether additional
		// devices/drivers are selected for monitoring
		// in the usbview, m_bDeviceChecked is set.

		m_bDeviceChecked = TRUE;
	}
	else
	{
		// Reset m_bDeviceChecked flag.
		// This will be set from WalkTreeAndStartMonitor
		// if any devices/drivers are selected for monitoring

		m_bDeviceChecked = FALSE;
	}

	// Code moved up on July 31, 2007 in V2.0
	// for fixing bug with class decoding while 
	// continous capture is enabled.
	//
	// Explanation: The internal table for device class
	// decoding is reset from the OnClear function. Devices
	// are added to the class decoder during StartMonitor.
	// Therefore, OnClear must not be called by the app
	// once StartMonitor has been called.

	if(m_bCaptureNonStop)
	{
		// Clear log
		// Continuous logging requires that the current log is cleared
		// before starting the capture operation

		OnClear();	
	}
	
	// Parse the USB device/driver tree for
	// selected devices/drivers and start
	// monitoring them
	
	switch(pUSBView->m_tabUSBView.GetCurSel())
	{
	case 0:

		WalkTreeAndStartMonitor(pUSBView->m_treeUSBView, 
			pUSBView->m_hTreeRoot);

		break;

	case 1:

		WalkTreeAndStartMonitor(pUSBView->m_treeDriverView,
			pUSBView->m_hDriverTreeRoot);

		break;
	}

	// Start logging thread, only if devices/drivers has been
	// selected for monitoring

	if(m_bDeviceChecked)
	{
		//
		// Continuous logging
		//
		// In continuous logging the available buffer space is
		// split to 2 equal buffers which are filled one after
		// the other while capture operation is done. There by 
		// simulating an infinite buffer but by discarding too
		// old logged requests
		//
		if(m_bCaptureNonStop)
		{
			// Start address of buffer #2

			m_pLogBuffer2Base = 
				(PVOID)((PBYTE)m_pLogBufferBase + ((ULONG)m_maxLogBufferSize)/2);

			// Set continuous buffer base address to
			// start address of buffer #1

			m_pLogContinuousBufferBase = m_pLogBufferBase;

			// Item count in the buffer which is full
			// (since the buffer is empty initially, this is zero)

			m_nLogFilledBufferCount = 0;

			// End of logged data in both buffers
			// Currently set to last addressable locations of the respective
			// buffers.

			m_pLogBuffer1End = m_pLogBuffer2Base;
			m_pLogBuffer2End = (PVOID)((PBYTE)m_pLogBufferBase + ((ULONG)m_maxLogBufferSize));
		}

		// Background logging

		if(m_bCaptureBackground)
		{
			// Set the base of the background log to
			// current log buffer pointer

			m_pLogBufferBGLogBase = m_pLogBufferCurrent;

			m_nLogToLoad = 0;
		}

		// Create logging thread to fetch logged data
		// from utdrv.sys and diplay them in view

		pListLogData = &(((CUSBTraceView *)GetActiveView())->GetListCtrl());
		
		gLogParam.pMainFrame = (CMainFrame *)::AfxGetMainWnd();
		gLogParam.pLogList = pListLogData;
		gLogParam.pUtDrvCtl = &((CUSBTraceApp *)AfxGetApp())->m_utDrvCtl;
		gLogParam.pDriverMon = &m_driverMon;
		gLogParam.pSFHelper = m_dlgFilter.m_pSFHelper;
		gLogParam.pSFTrigger = m_dlgTrigger.m_pSFHelper;

		gLogParam.bAutoScroll = m_bAutoScroll;
		
		ResetEvent(m_hTerminateThread);
		ResetEvent(m_hLogDataAvailable);

		gLogParam.hEvents[TERMINATE_EVENT] = m_hTerminateThread;
		gLogParam.hEvents[DATAREADY_EVENT] = m_hLogDataAvailable;
		gLogParam.hEvents[DEVARRIVAL_EVENT] = m_hNewDeviceArrival;

		// Add Start_of_Log entry
		//
		// Modified on 8th Dec, 2008 v2.1.5 (Build 54) 
		// Start of Log entry is not displayed for
		// background capturing
		
		if(!m_bCaptureBackground)
		{
			LOG_DATA logData = {0};

			g_tsType = m_uchTimeStampType;

			// Create SOL data
			logData.threadId = START_OF_LOG;
			logData.logDataSize = sizeof(LOG_DATA);

			// Add to list
			AddLogDataToList(pListLogData, &logData, 0, NULL, m_bAutoScroll);
		}

		if(m_bCaptureToFile)
		{			
			PDEVCLASS_TABLE_NODE pTable = NULL;
			ULONG tableLen = 0;
			BOOL retVal = FALSE;
			DWORD bytesWritten = 0;
			HANDLE hFile = NULL;

			// Create file

			hFile = CreateFile(m_strFilePath,
									GENERIC_WRITE, 
									0,
									NULL, 
									CREATE_ALWAYS,
									FILE_FLAG_WRITE_THROUGH,
									NULL);

			if(INVALID_HANDLE_VALUE != m_pFileHandle)
			{
				m_pFileHandle = new CFile(hFile);
			}	
			else
			{
				MessageBox("Failed to create capture file !", "USBTrace", MB_ICONINFORMATION);
				m_pFileHandle = NULL;
				return;
			}

			// Device Class table details

			// Modified code in V2.2.7 Build 57, Feb 23, 2009
			// Include configuration descriptor in device class 
			// table node header of the log file

			// Signature
			m_pFileHandle->Write(UTLOG_SIGNATURE, UTLOG_SIGNATURE_LEN);

			// Header
			{		
				// Get device class table

				pTable = g_deviceClassManager.GetTableBuffer(&tableLen);

				// Add table length

				m_pFileHandle->Write(&tableLen, sizeof(ULONG));
				
				// Add header

				for(ULONG i=0; i < tableLen; i++)
				{
					// DevClass Table Node
					m_pFileHandle->Write(&pTable[i], sizeof(DEVCLASS_TABLE_NODE));

					// Config Desc
					m_pFileHandle->Write(pTable[i].configDesc + 1, pTable[i].configDescLen);
				}			
			}
		}

		// Start logging thread

		AfxBeginThread((AFX_THREADPROC)LoggingThread, &gLogParam);
	}
}

/*
DESCRIPTION:

  Walks the tree, and starts monitoring
  selected devices/drivers

ARGUMENTS:

  [IN] hTreeWnd			- Tree Control

  [IN] hTreeItem		- Tree Item

RETURN:

  None
*/
void CMainFrame::WalkTreeAndStartMonitor(HWND hTreeWnd, HTREEITEM hTreeItem)
{
	PUSBDEVICEINFO usbDeviceInfo = NULL;
	PUSBDEVICEINFO lowerUsbDeviceInfo = NULL;
	HTREEITEM hParentTreeItem = NULL;
	CUSBView *pUSBView;
	
    if (hTreeItem)
    {
        // Recursively call WalkTree on the node's first child.
        
        WalkTreeAndStartMonitor(
			hTreeWnd,
			TreeView_GetChild(hTreeWnd, hTreeItem));

		if(((CTreeCtrl *)(FromHandle(hTreeWnd)))->GetCheck(hTreeItem))
		{
			usbDeviceInfo = GetUsbDeviceInfo(hTreeWnd, hTreeItem);

			pUSBView = &m_wndUSBView.m_wndDlg;

			if(usbDeviceInfo)
			{				
				if(1 == pUSBView->m_tabUSBView.GetCurSel())
				{
					// DRIVER_VIEW

					if(usbDeviceInfo->driverBinaryPathName && \
						usbDeviceInfo->deviceObjectAddress)
					{
						// Get lower usb device info (If exists)

						hParentTreeItem = TreeView_GetParent(hTreeWnd, hTreeItem);

						if(hParentTreeItem)
						{
							lowerUsbDeviceInfo = GetUsbDeviceInfo(hTreeWnd, 
								hParentTreeItem);
						}

						// START_MONITOR

						m_driverMon.StartMonitor(usbDeviceInfo->driverBinaryPathName,
							usbDeviceInfo->deviceObjectAddress,
							usbDeviceInfo->driverObjectAddress,
							usbDeviceInfo,
							lowerUsbDeviceInfo,
							NULL,
							m_uchTimeStampType,
							FALSE);
			
						m_bDeviceChecked = TRUE;
					}
				}
				else
				{
					// DEVICE_VIEW

					if(usbDeviceInfo->deviceName)
					{
						// START_MONITOR

						WalkDriverTreeAndStartMonitorForDeviceStack(
							pUSBView->m_treeDriverView,
							pUSBView->m_hDriverTreeRoot,
							usbDeviceInfo->deviceName,
							usbDeviceInfo);

						m_bDeviceChecked = TRUE;
					}
				}
			}
		}

        // Recursively call WalkTree on the node's first sibling.
        
		WalkTreeAndStartMonitor(
			hTreeWnd,
			TreeView_GetNextSibling(hTreeWnd, hTreeItem));
    }
}

/*
DESCRIPTION:

  Clears all selection in USB device and driver trees.

ARGUMENTS:

  [IN] hTreeWnd			- Tree Control

  [IN] hTreeItem		- Tree Item

RETURN:

  None
*/
void CMainFrame::ClearAllSelection()
{
	CUSBView *pUSBView = &m_wndUSBView.m_wndDlg;

	// USB Device Tree

	WalkTreeAndClearSelection(pUSBView->m_treeUSBView, 
		pUSBView->m_hTreeRoot);

	// USB Driver Tree

	WalkTreeAndClearSelection(pUSBView->m_treeDriverView,
		pUSBView->m_hDriverTreeRoot);
}

/*
DESCRIPTION:

  Walks the tree and clears any selected item.

ARGUMENTS:

  [IN] hTreeWnd			- Tree Control

  [IN] hTreeItem		- Tree Item

RETURN:

  None
*/
void CMainFrame::WalkTreeAndClearSelection(HWND hTreeWnd, HTREEITEM hTreeItem)
{
    if (hTreeItem)
    {
        // Recursively call WalkTree on the node's first child.
        
        WalkTreeAndClearSelection(
			hTreeWnd,
			TreeView_GetChild(hTreeWnd, hTreeItem));

		((CTreeCtrl *)(FromHandle(hTreeWnd)))->SetCheck(hTreeItem, FALSE);

        // Recursively call WalkTree on the node's first sibling.
        
		WalkTreeAndClearSelection(
			hTreeWnd,
			TreeView_GetNextSibling(hTreeWnd, hTreeItem));
    }
}

/*
DESCRIPTION:

  Walks the driver tree, and finds device corresponding
  to the given device name and starts monitoring its
  device stack

ARGUMENTS:

  [IN] hTreeWnd				- Tree Control

  [IN] hTreeItem			- Tree Item

  [IN] deviceName			- Points to device name string

  [IN] usbDeviceInfoForCD	- Points to USBDEVICEINFO for class decoding

RETURN:

  None
*/
void CMainFrame::WalkDriverTreeAndStartMonitorForDeviceStack(HWND hTreeWnd, 
														 HTREEITEM hTreeItem, 
														 PCHAR deviceName,
														 PUSBDEVICEINFO usbDeviceInfoForCD)
{
	HTREEITEM hParentTreeItem = NULL, hChildTreeItem = NULL;
	PUSBDEVICEINFO usbDeviceInfo = NULL, lowerUsbDeviceInfo = NULL;

	do
	{
		if (NULL == hTreeItem)
		{
			break;
		}

		// Recursively call WalkTree on the node's first child.
    
		WalkDriverTreeAndStartMonitorForDeviceStack(
			hTreeWnd,
			TreeView_GetChild(hTreeWnd, hTreeItem),
			deviceName,
			usbDeviceInfoForCD);

		// START PROCESS
		{
			usbDeviceInfo = GetUsbDeviceInfo(hTreeWnd, hTreeItem);

			if(usbDeviceInfo)
			{
				// Check for deviceName match

				if((NULL != usbDeviceInfo->deviceName) && \
				   (0 == _stricmp(deviceName, usbDeviceInfo->deviceName)))
				{
					hChildTreeItem = hTreeItem;

					// Monitor the device stack
				
					do
					{
						// Get USBDEVICEINFO of the device

						usbDeviceInfo = GetUsbDeviceInfo(hTreeWnd, hChildTreeItem);

						// Get USBDEVICEINFO of the lower device 

						lowerUsbDeviceInfo = GetUsbDeviceInfo(hTreeWnd, hParentTreeItem);

						if(usbDeviceInfo->driverBinaryPathName && \
							usbDeviceInfo->deviceObjectAddress)
						{
							// START_MONITOR

							m_driverMon.StartMonitor(usbDeviceInfo->driverBinaryPathName,
								usbDeviceInfo->deviceObjectAddress,
								usbDeviceInfo->driverObjectAddress,
								usbDeviceInfo,
								lowerUsbDeviceInfo,
								usbDeviceInfoForCD,
								m_uchTimeStampType,
								FALSE);
						}

						// Next in device stack

						hParentTreeItem = hChildTreeItem;

						hChildTreeItem = TreeView_GetChild(hTreeWnd, hChildTreeItem);
					}
					while(hChildTreeItem && m_bCaptureEntireDeviceStack);

					// No more traversing. Break out
					break;
				}
			}
		}
		// END PROCESS

		// Recursively call WalkTree on the node's first sibling.
    
		WalkDriverTreeAndStartMonitorForDeviceStack(
			hTreeWnd,
			TreeView_GetNextSibling(hTreeWnd, hTreeItem),
			deviceName,
			usbDeviceInfoForCD);
	}
	while(FALSE);
}

afx_msg void CMainFrame::OnAppExit() 
{
	OnClose();
}

void CMainFrame::OnClose() 
{
	// STOP_MONITOR if active

	if(m_bMonitorActive)
	{
		OnStartStopMonitor();
	}

	// Stop Pipe Info Monitoring if active

	m_driverMon.StopMonitor(TRUE);

	// Clear/Free all LOG_DATA

	ClearLogView();
	
	CFrameWndEx::OnClose();
}

void CMainFrame::OnClear() 
{
	ClearLogView();	

	GetActiveView()->GetDocument()->GetDocTemplate()->OpenDocumentFile(NULL);

	logBufferSize = 0;

	m_pLogBufferCurrent = m_pLogBufferBase;

	nSequenceNumber = 0;

	#ifdef DEVICE_CLASS_DECODING_ENABLED
	{
		g_deviceClassManager.Reset();
	}
	#endif
}

/*
DESCRIPTION:

  Clears log view. Deletes all LOG_DATA

ARGUMENTS:

  None

RETURN:

  void
*/
void CMainFrame::ClearLogView()
{
	int itemCount = 0;
	CListCtrl *pListLogData = NULL;

	BeginWaitCursor();
	{
		// Get list control

		pListLogData = &(((CUSBTraceView *)GetActiveView())->GetListCtrl());	
		itemCount = pListLogData->GetItemCount();

		// Free pComment objects

		list<PVOID>::iterator iter;
		for(iter=listComment.begin(); iter != listComment.end(); iter++)
		{
			free(*iter);
		}
		listComment.clear();

		// Delete all list view items

		pListLogData->DeleteAllItems();
	}
	EndWaitCursor();

	// Display system information as default

	m_wndInfo.m_wndDlg.DisplaySysInfo();

	// Clear Buffer

	m_wndBuffer.m_wndDlg.m_hexBuffer.SetData(NULL, 0);
}

/*
DESCRIPTION:

  Applies the filter to the current LOG_DATA buffer

ARGUMENTS:

  None

RETURN:

  void
*/
void CMainFrame::ApplyFilterToBuffer()
{
	CSFHelper *pSFHelper = NULL;
	CListCtrl *pListLogData = NULL;
	PLOG_DATA logData = NULL;

	do
	{
		pSFHelper = m_dlgFilter.m_pSFHelper;

		pListLogData = &(((CUSBTraceView *)GetActiveView())->GetListCtrl());
		pListLogData->LockWindowUpdate();

		// Iterate and Apply Filter

		for(int i = (pListLogData->GetItemCount() - 1); i >= 0; i--)
		{
			logData = GetLogDataAtIndex(i);

			if(NULL == logData)
			{
				continue;
			}

			if(FALSE == pSFHelper->CheckForMatch(logData))
			{
				// Delete Item

				pListLogData->DeleteItem(i);
			}
		}

		pListLogData->UnlockWindowUpdate();
	}
	while(FALSE);
}

void CMainFrame::OnSearch() 
{
	m_dlgSearch.m_lastLogMatchIndex = 0;
	m_dlgSearch.m_lastLogBufferMatchIndex = 0;

	m_dlgSearch.ShowWindow(TRUE);
}

void CMainFrame::OnTrigger() 
{
	m_dlgTrigger.ShowWindow(TRUE);
}

void CMainFrame::OnFilter() 
{
	m_dlgFilter.ShowWindow(TRUE);
}

void CMainFrame::OnRefresh()
{
	CUSBView *pUSBView = &m_wndUSBView.m_wndDlg;

	BeginWaitCursor();
	{
		pUSBView->RefreshTree();
	}
	EndWaitCursor();
}

void CMainFrame::OnExport()
{
	CExportDlg exportDlg;

	exportDlg.DoModal();
}

/*
DESCRIPTION:

  Activates monitor for device arrival.
  All hub drivers are monitored for IoCreateDevice kernel mode API.

ARGUMENTS:

  None

RETURN:

  void
*/
void CMainFrame::ActivateDeviceArrivalMonitor()
{
	HTREEITEM hHubDriver, hChildDeviceObject;
	CUSBView *pUSBView = NULL;
	PUSBDEVICEINFO usbDeviceInfo = NULL, childUsbDeviceInfo;

	UT_LOG("[ActivateDeviceArrivalMonitor]Enter");

	pUSBView = &m_wndUSBView.m_wndDlg;

	// Get first Hub driver

	hHubDriver = TreeView_GetChild(pUSBView->m_treeDriverView, pUSBView->m_hHubRoot);

	// Iterate through the loaded Hub drivers

	while(hHubDriver)
	{
		// Get Driver information

		usbDeviceInfo = GetUsbDeviceInfo(pUSBView->m_treeDriverView, hHubDriver);

		// Get one of the child device objects of this driver
		
		hChildDeviceObject = TreeView_GetChild(pUSBView->m_treeDriverView, hHubDriver);

		if(NULL == hChildDeviceObject)
		{
			break;
		}

		// Get device info

		childUsbDeviceInfo = GetUsbDeviceInfo(pUSBView->m_treeDriverView,
			hChildDeviceObject);

		// ACTIVATE_MONITOR

		m_driverMon.ActivateDeviceArrivalMonitor(usbDeviceInfo->driverBinaryPathName,
			(PDEVICE_OBJECT)childUsbDeviceInfo->deviceObjectAddress,
			(PDEVICE_OBJECT)childUsbDeviceInfo->driverObjectAddress,
			m_uchTimeStampType);

		// Next Driver

		hHubDriver = TreeView_GetNextSibling(pUSBView->m_treeDriverView, hHubDriver);
	}

	UT_LOG("[ActivateDeviceArrivalMonitor]Exit");
}

/*
DESCRIPTION:

  Handles request of the user for Checking the updates.
 
ARGUMENTS:

  None

RETURN:

  void
*/
void CMainFrame::OnHelpCheckforupdates()
{
	BOOL bRetVal = TRUE;
	CString strLatestVersion, strCurrentVersion;
	int nVersionDiff;
	
	do
	{
		SetCursor(LoadCursor(NULL, IDC_WAIT));

		// Get version of the installer @ website

		strLatestVersion = GetLatestVersionInfo();
		if(strLatestVersion.IsEmpty())
		{
			bRetVal = FALSE;
			break;
		}

		// Get current binary version

		strCurrentVersion = GetCurrentProductVersion();
		if(strCurrentVersion.IsEmpty())
		{
			bRetVal = FALSE;
			break;
		}

		strCurrentVersion.Replace(',', '.');
		strCurrentVersion.Remove(' ');
		
		SetCursor(LoadCursor(NULL, IDC_ARROW));

		nVersionDiff = strLatestVersion.Compare(strCurrentVersion);

		if(nVersionDiff == 0)
		{
			MessageBox("No updates are available", "USBTrace", MB_OK);
		}
		else if(nVersionDiff > 0)
		{
			MessageBox("A new update is available. Please visit the project page to download.",
				"USBTrace", MB_OK);		
		}
	
	}while(FALSE);

	if(!bRetVal)
	{
		MessageBox("Failed to find new updates", "USBTrace", MB_ICONINFORMATION);
	}

	return;
}

/*
DESCRIPTION:

  Retrieves the latest version details available of the software.
 
ARGUMENTS:

  None

RETURN:

  CString - Latest version string
*/
CString CMainFrame::GetLatestVersionInfo(void)
{
	HINTERNET  hConnect = NULL, hOpen = NULL;
	CString xmlPadFile, strVersion;
	CHAR* szUrl = "";

	strVersion.Empty();

	hOpen = InternetOpen(_T("USBTrace"), 
		INTERNET_OPEN_TYPE_DIRECT, NULL, NULL, 0);

	if(hOpen)
	{
		BOOL retStatus = TRUE;
		char readBuffer[1000];
		DWORD numBytesRead;

		if(!(hConnect = InternetOpenUrl(hOpen, (LPCSTR)szUrl, NULL, 0, 0, 0)))
        {		
			return strVersion;
        }
		
		xmlPadFile.Empty();

		while(retStatus)
		{
			retStatus = InternetReadFile(hConnect, (LPVOID)readBuffer, 1000, &numBytesRead);

			if(retStatus && (numBytesRead > 0))
			{
				int startIndex, endIndex;

				xmlPadFile += readBuffer;	

				if((startIndex = xmlPadFile.Find(_T("<Program_Version>"))) != -1)
				{
					startIndex = startIndex + (int)strlen("<Program_Version>");
					endIndex = xmlPadFile.Find(_T("</Program_Version>"));
					
					if(-1 == endIndex)
					{
						retStatus = InternetReadFile(hConnect, (LPVOID)readBuffer, 1000, &numBytesRead);
						
						if(retStatus && (numBytesRead > 0))
						{
							xmlPadFile += readBuffer;	
							endIndex = xmlPadFile.Find(_T("</Program_Version>"));

							if(-1 == endIndex)
							{
								break;
							}
						}
						else
						{
							break;
						}
					}

					strVersion = xmlPadFile.Mid(startIndex,(endIndex - startIndex));
					break;
				}				
			}
		}

		InternetCloseHandle(hOpen);
	}

	return strVersion;
}

/*
DESCRIPTION:

  Retrieves the current version of the product 
 
ARGUMENTS:

  None

RETURN:

  CString - Current version string
*/
CString CMainFrame::GetCurrentProductVersion(void)
{
	CString strCurVersion;
	BOOL tempRetVal;
	CHAR appName[MAX_PATH];
	LPTSTR buffer = NULL;
	PVOID pData = NULL;
	DWORD verHandle = 0, verSize = 0;
	UINT len = 0;

	do
	{
		strCurVersion.Empty();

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

		strCurVersion = buffer;
	}
	while(FALSE);

	if(pData)
	{
		free(pData);
	}
	
	return strCurVersion;
}

void CMainFrame::OnAddComment()
{
	int index = 0;
	PLOG_DATA logData;

	CListCtrl *pListLogData = &(((CUSBTraceView *)GetActiveView())->GetListCtrl());
	POSITION selPosition = pListLogData->GetFirstSelectedItemPosition();	

	if(selPosition)
	{
		// Get selected item

		index = pListLogData->GetNextSelectedItem(selPosition);
		logData = GetLogDataAtIndex(index);

		if(logData)
		{
			CString strComment;
			CAddCommentDlg addCommentDlg;

			// Display AddComment dialog

			addCommentDlg.DoModal();			
			strComment = addCommentDlg.m_strComment;

			if(!strComment.IsEmpty())
			{
				// Add comment to logData
					
				logData->pComment = \
					(PUCHAR)malloc(strComment.GetLength() + 1);

				if(logData->pComment)
				{
					strcpy_s((char *)logData->pComment, 
						strComment.GetLength() + 1, strComment);	

					listComment.push_back((PVOID)logData->pComment);
				}

				pListLogData->SetItem(index, 0, LVIF_IMAGE, NULL, 1, 
					0, LVIS_OVERLAYMASK, NULL);
			}
		}
	}	
}

void CMainFrame::OnEditComment()
{
	int index = 0;
	PLOG_DATA logData;

	CListCtrl *pListLogData = &(((CUSBTraceView *)GetActiveView())->GetListCtrl());
	POSITION selPosition = pListLogData->GetFirstSelectedItemPosition();	

	if(selPosition)
	{
		// Get selected item

		index = pListLogData->GetNextSelectedItem(selPosition);
		logData = GetLogDataAtIndex(index);

		if(logData)
		{
			CString strComment;
			CAddCommentDlg addCommentDlg;

			// Display AddComment dialog

			addCommentDlg.m_strComment = logData->pComment;
			addCommentDlg.DoModal();			
			strComment = addCommentDlg.m_strComment;

			if(!strComment.IsEmpty())
			{
				// Add modified comment to logData

				free(logData->pComment);		
				listComment.remove(logData->pComment);
				logData->pComment = \
					(PUCHAR)malloc(strComment.GetLength() + 1);

				if(logData->pComment)
				{
					strcpy_s((char *)logData->pComment, 
						strComment.GetLength() + 1, strComment);	

					listComment.push_back((PVOID)logData->pComment);
				}

				pListLogData->SetItem(index, 0, LVIF_IMAGE, NULL, 1, 
					0, LVIS_OVERLAYMASK, NULL);
			}
		}
	}	
}

void CMainFrame::OnRemoveComment()
{
	int index = 0;
	PLOG_DATA logData;

	CListCtrl *pListLogData = &(((CUSBTraceView *)GetActiveView())->GetListCtrl());	
	POSITION selPosition = pListLogData->GetFirstSelectedItemPosition();	

	if(selPosition)
	{
		// Get selected item

		index = pListLogData->GetNextSelectedItem(selPosition);
		logData = GetLogDataAtIndex(index);
		
		if(logData && logData->pComment)
		{
			// Remove Comment

			free(logData->pComment);
			listComment.remove(logData->pComment);
			logData->pComment = NULL;

			pListLogData->SetItem(index, 0, LVIF_IMAGE, NULL, 
				0, 0, LVIS_OVERLAYMASK, NULL);			
		}
	}	
}

void CMainFrame::OnToggleBookMark()
{
	int index = 0;
	PLOG_DATA logData;

	CListCtrl *pListLogData = &(((CUSBTraceView *)GetActiveView())->GetListCtrl());	
	POSITION selPosition = pListLogData->GetFirstSelectedItemPosition();	

	if(selPosition)
	{
		// Get selected item

		index = pListLogData->GetNextSelectedItem(selPosition);
		logData = GetLogDataAtIndex(index);
		
		if(logData)
		{
			logData->isFlagged = !logData->isFlagged;
		}
	}
}

/*
DESCRIPTION:

  Re-Align time stamp, adjust with the given reference
 
ARGUMENTS:

  [IN] nIndex	-	Index of the request
  [IN] fRefTime	-	Reference Time

RETURN:

  None
*/
void CMainFrame::ReAlignTime(int nIndex, long double fRefTime)
{
	CListCtrl *pListLogData = &(((CUSBTraceView *)GetActiveView())->GetListCtrl());	
	long double fLogTime;
	char strTime[MAX_PATH];
	PLOG_DATA logData = GetLogDataAtIndex(nIndex);

	if(logData)
	{
		// Get original time stamp

		sprintf_s(strTime, "%d.%06ld", logData->timeStamp.second,
			logData->timeStamp.mSecond);

		sscanf_s(strTime, "%lf", &fLogTime);

		// Re-Align with reference time

		fLogTime -= fRefTime;

		sprintf_s(strTime, "%lf", fLogTime);

		// Set new time stamp

		pListLogData->SetItemText(nIndex, LOG_LIST_COLUMN_TS, strTime);
	}
}

void CMainFrame::OnSetTSPrecision()
{
	m_uchTimeStampType = TS_TYPE_PRECISION;
}

void CMainFrame::OnUpdateTSPrecision(CCmdUI *pCmdUI)
{
	pCmdUI->SetCheck((m_uchTimeStampType == TS_TYPE_PRECISION));

	OnUpdateMenuState(pCmdUI);
}

void CMainFrame::OnSetTSSystem()
{
	m_uchTimeStampType = TS_TYPE_SYSTEM;
}

void CMainFrame::OnUpdateTSSystem(CCmdUI *pCmdUI)
{
	pCmdUI->SetCheck((m_uchTimeStampType == TS_TYPE_SYSTEM));

	OnUpdateMenuState(pCmdUI);
}

void CMainFrame::OnSetTimeZero()
{
	int index = 0;
	int nItemCount;
	CListCtrl *pListLogData = &(((CUSBTraceView *)GetActiveView())->GetListCtrl());	
	POSITION selPosition = pListLogData->GetFirstSelectedItemPosition();	
	long double fRefTime;
	char strTime[MAX_PATH];
	PLOG_DATA logData = NULL;

	do
	{
		if(!selPosition)
		{
			break;
		}

		index = pListLogData->GetNextSelectedItem(selPosition);
		logData = GetLogDataAtIndex(index);

		if(!logData)
		{
			// Start of Log
			fRefTime = 0;
		}
		else
		{
			// Set time of the selected request as reference time

			sprintf_s(strTime, "%d.%06ld", logData->timeStamp.second,
				logData->timeStamp.mSecond);

			sscanf_s(strTime, "%lf", &fRefTime);
		}

		nItemCount = pListLogData->GetItemCount();

		// Initialize progress bar

		m_wndStatusBar.EnablePaneProgressBar(0, nItemCount);

		// Adjust time of requests prior to selected request, till SOL

		for(int i=index; i >=0; i--)
		{
			logData = GetLogDataAtIndex(i);

			if(!logData)
			{
				if("START" == pListLogData->GetItemText(i, LOG_LIST_COLUMN_TYPE))
				{
					sprintf_s(strTime, "%lf", 0-fRefTime);
					pListLogData->SetItemText(i, LOG_LIST_COLUMN_TS, strTime);
				}
				break;
			}

			ReAlignTime(i, fRefTime);

			m_wndStatusBar.SetPaneProgress(0, index-i);
		}

		// Adjust time of requests after the selected request, till next SOL

		for(int i=index+1; i < nItemCount; i++)
		{
			logData = GetLogDataAtIndex(i);

			if(!logData)
			{
				break;
			}

			ReAlignTime(i, fRefTime);

			m_wndStatusBar.SetPaneProgress(0, i);
		}

		m_wndStatusBar.SetPaneProgress(0, nItemCount);

	}while(FALSE);

	m_wndStatusBar.EnablePaneProgressBar(0, -1);
}

/*
DESCRIPTION:

	Starts monitoring USB 3.0 Hubs for Pipe Information for PipeHandle to EP Address 
	translation. This will fix the EP Addr issue with USB 3.0 HCs. 

	Steps Involved :-

	1. Start Monitor USB3Hub driver
	2. Reset all devices (Hub PDOs) enumerated by the Hub
	3. Continue watch for new arrivals

ARGUMENTS:

  None

RETURN:

  void
*/
void CMainFrame::StartMonitorUsb3PipeInfo()
{
	HTREEITEM hHubDriver, hChildDeviceObject, hLowerDeviceObject;
	CUSBView *pUSBView = NULL;
	PUSBDEVICEINFO usbDeviceInfo = NULL, childUsbDeviceInfo, lowerDeviceInfo;
	BOOL bRetVal = FALSE;

	UT_LOG("[StartMonitorUsb3PipeInfo]Enter");

	do 
	{
		pUSBView = &m_wndUSBView.m_wndDlg;

		// Get first Hub driver
		hHubDriver = TreeView_GetChild(pUSBView->m_treeDriverView, pUSBView->m_hHubRoot);

		// Iterate through the loaded hub drivers to find 3.0 hub driver
		// and start monitor for pipe information

		while(hHubDriver)
		{
			// Get Driver information
			usbDeviceInfo = GetUsbDeviceInfo(pUSBView->m_treeDriverView, hHubDriver);

			// Check if USB 3.0 Hub

			if((0 == _stricmp(usbDeviceInfo->serviceName, USB30_HUBSERVICENAME)) || 
				(0 == _stricmp(usbDeviceInfo->serviceName, USB30_NEC_HUBSERVICENAME)) || 
				(0 == _stricmp(usbDeviceInfo->serviceName, USB30_INTEL_HUBSERVICENAME)))
			{
				// Get one of the child device objects of this driver		
				hChildDeviceObject = TreeView_GetChild(pUSBView->m_treeDriverView, hHubDriver);

				if(NULL == hChildDeviceObject)
				{
					break;
				}

				// Get device info
				childUsbDeviceInfo = GetUsbDeviceInfo(pUSBView->m_treeDriverView,
					hChildDeviceObject);

				// Start Monitor for Pipe Information

				bRetVal = m_driverMon.StartMonitor(usbDeviceInfo->driverBinaryPathName,
					childUsbDeviceInfo->deviceObjectAddress,
					childUsbDeviceInfo->driverObjectAddress,
					childUsbDeviceInfo,
					NULL,
					NULL,
					m_uchTimeStampType,
					TRUE,	// Hide
					TRUE);	// PipeInfoMonitor

				break;
			}

			// Next Driver
			hHubDriver = TreeView_GetNextSibling(pUSBView->m_treeDriverView, hHubDriver);
		}

		if(!bRetVal)
		{
			// No need to proceed if 3.0 hub driver 
			// is not being monitored
			break;
		}

		// Reset (re-enumerate) all PDOs enumerated by the 3.0 hub driver

		while(hChildDeviceObject)
		{
			// Get device info
			childUsbDeviceInfo = GetUsbDeviceInfo(pUSBView->m_treeDriverView,
				hChildDeviceObject);

			// Get lower device object
			hLowerDeviceObject = TreeView_GetChild(pUSBView->m_treeDriverView, hChildDeviceObject);

			// Get lower device info
			if(hLowerDeviceObject)
			{
				lowerDeviceInfo = GetUsbDeviceInfo(pUSBView->m_treeDriverView, hLowerDeviceObject);
			}

			// Reset only if the child has a name and has a device stack (loaded driver)
			// attached to it (child != null)

			if(childUsbDeviceInfo->deviceName && // Device Should have a name
				hLowerDeviceObject && lowerDeviceInfo && // Should have a device stack loaded
				(0 != _stricmp(childUsbDeviceInfo->driverBinaryPathName, // Device not a Hub
				lowerDeviceInfo->driverBinaryPathName)))
			{
				UT_LOG("[StartMonitorUsb3PipeInfo]Info : Resetting %s", 
					childUsbDeviceInfo->deviceName);

				// RESET
				m_driverMon.ResetDevice(childUsbDeviceInfo);
			}

			// Next PDO
			hChildDeviceObject = TreeView_GetNextSibling(pUSBView->m_treeDriverView, 
				hChildDeviceObject);
		}

	}while(FALSE);
	
	UT_LOG("[StartMonitorUsb3PipeInfo]Exit");
}