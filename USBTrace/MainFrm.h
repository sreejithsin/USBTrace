// MainFrm.h : interface of the CMainFrame class
//
/////////////////////////////////////////////////////////////////////////////

#if !defined(AFX_MAINFRM_H__897B76DA_844A_43BB_B403_D0131388999F__INCLUDED_)
#define AFX_MAINFRM_H__897B76DA_844A_43BB_B403_D0131388999F__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include ".\inc\usbioctl.h"
#include "USBView.h"
#include "Buffer.h"
#include "Info.h"
#include "UtDrvCtl.h"
#include "DriverMon.h"

#include "SearchDialog.h"
#include "FilterDialog.h"
#include "TriggerDlg.h"

#include "UTDockablePanes.h"

#include ".\CPPToolTip\PPToolTip.h"

#include <iostream>
#include <list>
using namespace std;

//-------------------------------------------
// Definitions
//-------------------------------------------

#define IDS_STOP_MONITOR "S&top Monitor"
#define IDS_START_MONITOR "&Start Monitor"

#define IDS_BARSTATE_PROFILE_NAME _T("BarState")

#define IDS_WINDOWSIZE_PROFILE_NAME _T("WindowPos")
#define IDS_WINDOWRECT_PROFILE_NAME _T("Rect")
#define IDS_WINDOWMAX_PROFILE_NAME _T("Max")

#define IDS_CONFIG_PROFILE_NAME _T("Config")
#define IDS_AUTOSCROLL_PROFILE_NAME _T("AutoScroll")
#define IDS_TOOLTIPS_PROFILE_NAME _T("ToolTips")
#define IDS_CAPTUREHOTPLUG_PROFILE_NAME _T("CaptureHotPlug")
#define IDS_CAPTUREDEVSTACK_PROFILE_NAME _T("CaptureDevStack")
#define IDS_CAPTUREBG_PROFILE_NAME _T("CaptureBG")
#define IDS_CAPTURENONSTOP_PROFILE_NAME _T("CaptureNonStop")
#define IDS_GRACEFUL_SHUTDOWN _T("GracefulShutdown")
#define IDS_CAPTURESIZE_PROFILE_NAME _T("CaptureBufferSize")
#define IDS_TS_TYPE _T("TsType")

#define IDS_HELPCMD_FORMAT "hh %s"

#define IDS_LOGBUFFER_FILE_NAME "%s\\_utrace_logfile_tmp%d"

#define LOGBUFFER_VIEW_SIZE	(128 * 1024 * 1024)	// 128 MB
#define LOGBUFFER_LOAD_GAP	(10 * 1024 * 1024)	// 10 MB

#define IDS_FEATURE_ONLY_IN_FULLVERSION	"This feature is available only in the registered version of USBTrace"

#define TOOLBAR_DRAW_BUTTON_WIDTH 16

//-------------------------------------------
// Prototypes
//-------------------------------------------

PUSBDEVICEINFO GetUsbDeviceInfo(HWND hTreeWnd, HTREEITEM hTreeItem);

BOOL IsPlatformCorrect(void);

BOOL IsCurrentUserLocalAdministrator(void);

class CMainFrame : public CFrameWndEx
{
protected: // create from serialization only
	CMainFrame();
	DECLARE_DYNCREATE(CMainFrame)

// Attributes
public:
	CMFCStatusBar  m_wndStatusBar;
	CDriverMon	m_driverMon;

	HANDLE		m_hTerminateThread;
	HANDLE		m_hLogDataAvailable;
	HANDLE		m_hNewDeviceArrival;

	CUSBViewDockablePane m_wndUSBView;
	CInfoViewDockablePane m_wndInfo;
	CBufferViewDockablePane m_wndBuffer;

	CFilterDialog m_dlgFilter;

	BOOL m_bMonitorActive;

	BOOL m_bCaptureNextPluggedDevice;

	BOOL m_bCaptureEntireDeviceStack;

	BOOL m_bCaptureBackground;

	BOOL m_bCaptureNonStop;

	BOOL m_bRefreshDriverTreePending;

	BOOL m_bAutoScroll;

	BOOL m_bToolTips;

	ULONG m_threadId;

	LPVOID m_pLogBufferMapFileBase;
	
	LPVOID m_pLogBufferReadMapFileBase;
	
	LPVOID m_pLogBufferViewBase;

	LPVOID m_pLogBufferReadViewBase;

	LPVOID m_pLogBufferBase;

	LPVOID m_pLogBufferCurrent;

	LPVOID m_pLogBuffer2Base;

	LPVOID m_pLogContinuousBufferBase;

	LPVOID m_pLogBuffer1End;

	LPVOID m_pLogBuffer2End;

	UINT m_nLogFilledBufferCount;

	ULONG m_maxLogBufferSize;

	int m_nLogToLoad;

	int m_bCaptureToFile;

	CString m_strFilePath;

	CFile* m_pFileHandle;

	list<PVOID> listComment;

	unsigned char m_uchTimeStampType;

// Operations
public:
	void OnStartStopMonitor();

	void DelayedLoadLog();

	void DisplayInfo();

	void ClearLogView();

	void ApplyFilterToBuffer();

	void WalkDriverTreeAndStartMonitorForDeviceStack(HWND hTreeWnd, 
													 HTREEITEM hTreeItem, 
													 PCHAR deviceName,
													 PUSBDEVICEINFO usbDeviceInfo);

	LPVOID GetMappedAddress(ULONG_PTR offset);

	LPVOID GetReadMappedAddress(ULONG_PTR offset);

	LPVOID MapAddress(ULONG_PTR offset, LPVOID &pMapFileBase, LPVOID &pViewBase);

	PLOG_DATA GetLogDataAtIndex(int index);

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CHexEdit)
	public:
	virtual BOOL PreTranslateMessage(MSG* pMsg);
	//}}AFX_VIRTUAL

// Attributes
private:
	CSearchDialog m_dlgSearch;

	CTriggerDlg m_dlgTrigger;

	BOOL m_bFirstTime;

	BOOL m_bUtDrvLoaded;

	BOOL m_bDeviceChecked;

	PROCESS_INFORMATION m_helpProcInfo;

	HANDLE m_hLogBufferFile;
	
	HANDLE m_hLogBufferMapFile;

	LPVOID m_pLogBufferBGLogBase;

	CPPToolTip m_tooltip;

	BOOL m_bSysInfoDisplayed;

	CString m_strLogBufferFileName;

	CBitmap m_bmToolbar;

	CBitmap m_bmCapONIcon;

	CBitmap m_bmCapOFFIcon;

	DWORD m_dwSysGran;

// Operations
private:
	BOOL VerifyBarState(LPCTSTR lpszProfileName);

	BOOL CreateLogBufferFile();

	BOOL DeleteLogBufferFile();

    void StartMonitor();

	void WalkTreeAndStartMonitor(HWND hTreeWnd, HTREEITEM hTreeItem);

	void WalkTreeAndClearSelection(HWND hTreeWnd, HTREEITEM hTreeItem);

	void ActivateDeviceArrivalMonitor();

	void OnShowHelpFile();

	void OnSendErrorReport();

	void ClearAllSelection();

	void AddAppLogHeader();

	CString GetLatestVersionInfo(void);
	
	CString GetCurrentProductVersion(void);

	void ReAlignTime(int nIndex, long double fRefTime);

	void SetApplicatonLook(void);

	void StartMonitorUsb3PipeInfo(void);

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CMainFrame)
	virtual BOOL PreCreateWindow(CREATESTRUCT& cs);
	virtual BOOL DestroyWindow();
	virtual void ActivateFrame(int nCmdShow = -1);
	//}}AFX_VIRTUAL

// Implementation
public:
	virtual ~CMainFrame();
#ifdef _DEBUG
	virtual void AssertValid() const;
	virtual void Dump(CDumpContext& dc) const;
#endif

protected:  // control bar embedded members
	CMFCToolBar	m_wndToolBar;
	CMFCMenuBar m_wndMenuBar;

// Generated message map functions
protected:
	//{{AFX_MSG(CMainFrame)
	afx_msg int OnCreate(LPCREATESTRUCT lpCreateStruct);
	afx_msg void OnShowBuffer();
	afx_msg void OnShowInfo();
	afx_msg void OnShowUsbview();
	afx_msg void OnPerfMon();
	afx_msg void OnUpdatePerfMon(CCmdUI* pCmdUI);
	afx_msg void OnUpdateShowBuffer(CCmdUI* pCmdUI);
	afx_msg void OnUpdateShowInfo(CCmdUI* pCmdUI);
	afx_msg void OnUpdateShowUsbview(CCmdUI* pCmdUI);
	afx_msg void OnUpdateStartStopMonitor(CCmdUI* pCmdUI);
	afx_msg void OnAppExit();
	afx_msg void OnClose();
	afx_msg void OnSearch();
	afx_msg void OnTrigger();
	afx_msg void OnFilter();
	afx_msg void OnRefresh();
	afx_msg void OnExport();
	afx_msg void OnCaptureNextDevice();
	afx_msg void OnUpdateCaptureNextDevice(CCmdUI* pCmdUI);
	afx_msg void OnCaptureEntireDeviceStack();
	afx_msg void OnUpdateCaptureEntireDeviceStack(CCmdUI* pCmdUI);
	afx_msg void OnCaptureBackground();
	afx_msg void OnUpdateCaptureBackground(CCmdUI* pCmdUI);
	afx_msg void OnCaptureNonStop();
	afx_msg void OnUpdateCaptureNonStop(CCmdUI* pCmdUI);
	afx_msg void OnCaptureStart();
	afx_msg void OnCaptureStop();
	afx_msg void OnUpdateCaptureStart(CCmdUI* pCmdUI);
	afx_msg void OnUpdateCaptureStop(CCmdUI* pCmdUI);
	afx_msg void OnUpdateMenuState(CCmdUI* pCmdUI);
	afx_msg void OnAutoscroll();
	afx_msg void OnUpdateAutoscroll(CCmdUI* pCmdUI);
	afx_msg void OnToolTips();
	afx_msg void OnUpdateToolTips(CCmdUI* pCmdUI);
	afx_msg void OnSetCaptureBufferSize();
	afx_msg LRESULT OnToggleCaptureMessage(WPARAM wParam, LPARAM lParam);
	afx_msg void OnCaptureTofile();
	afx_msg void OnUpdateCaptureTofile(CCmdUI *pCmdUI);
	//}}AFX_MSG
public:
	//{{AFX_MSG(CMainFrame)
	afx_msg void OnClear();
	afx_msg void OnHelpCheckforupdates();
	afx_msg void OnAddComment();
	afx_msg void OnRemoveComment();
	afx_msg void OnEditComment();
	afx_msg void OnToggleBookMark();
	afx_msg void OnUpdateAddComment(CCmdUI *pCmdUI);
	afx_msg void OnUpdateRemoveComment(CCmdUI *pCmdUI);
	afx_msg void OnUpdateBookMark(CCmdUI *pCmdUI);
	afx_msg void OnSetTimeZero();
	afx_msg void OnUpdateSetTimeZero(CCmdUI *pCmdUI);
	afx_msg void OnSetTSPrecision();
	afx_msg void OnUpdateTSPrecision(CCmdUI *pCmdUI);
	afx_msg void OnSetTSSystem();
	afx_msg void OnUpdateTSSystem(CCmdUI *pCmdUI);
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

/////////////////////////////////////////////////////////////////////////////

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_MAINFRM_H__897B76DA_844A_43BB_B403_D0131388999F__INCLUDED_)
