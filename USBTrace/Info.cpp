/***************************************************************************
*
* Copyright (C) 2004-2011 SysNucleus
*
* NAME:
*	
*	Info.cpp
*
* DESCRIPTION:
*
*	Implementation of CInfo.
*   Display general info and Irp/Urb/Stack data structures
*	
*
* HISTORY: 
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	Sep 30, 2004	-	1.0	-	Sreejith	-	Initial Version
*
*	Nov 9, 2005		-	1.2	-	Sreejith	-	Added DisplaySysInfo
*
*	Jan 21, 2006	-	1.3	-	Sreejith	-	Info scroll position and 
*												tab selection remains
*												unchanged while scrolling/
*												change of request selection
*
*	July 30, 2007	-	2.0	-	Sreejith	-	Included (For Vista)
*												URB_FUNCTION_CONTROL_TRANSFER_EX
*
*	Oct 15, 2007	-	2.0.1-	Sreejith	-	Added
*												URB_FUNCTION_SET_PIPE_IO_POLICY
*												URB_FUNCTION_GET_PIPE_IO_POLICY													
*
*	Nov 18, 2008	-	2.1.5-	Dhanya		-	Added support for displaying
*												class specific device data
*
*	Feb 14, 2011	-	2.6	-	Sreejith	-	Added 
*												URB_FUNCTION_GET_MS_FEATURE_DESCRIPTOR 
*
****************************************************************************/

#include "stdafx.h"
#include "USBTrace.h"
#include "Info.h"
#include "InfoGen.h"
#include "DeviceClassManager.h"

#include "MainFrm.h"
#include "USBTraceDoc.h"
#include "USBTraceView.h"

extern CDeviceClassManager g_deviceClassManager;

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CInfo dialog

CInfo::CInfo(CWnd* pParent /*=NULL*/)
	: CDialog(CInfo::IDD, pParent)
{
	//{{AFX_DATA_INIT(CInfo)
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT
}

void CInfo::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CInfo)
	DDX_Control(pDX, IDC_URB_TREE, m_treeURB);
	DDX_Control(pDX, IDC_STACK_TREE, m_treeStack);
	DDX_Control(pDX, IDC_IRP_TREE, m_treeIRP);
	DDX_Control(pDX, IDC_INFO_TAB, m_tabInfo);
	//}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(CInfo, CDialog)
	//{{AFX_MSG_MAP(CInfo)
	ON_NOTIFY(TCN_SELCHANGE, IDC_INFO_TAB, OnSelchangeInfoTab)
	ON_WM_SIZE()
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CInfo message handlers

BOOL CInfo::OnInitDialog() 
{
	HICON hIcon;
	HINSTANCE hInstance;

	CDialog::OnInitDialog();
	
	do
	{
		m_addressLimit = NULL;
		m_bDeviceViewMode = FALSE;

		// Initialize Info & Class View

		m_infoView.CreateFromControl(this, IDC_INFOVIEW);
		m_classView.CreateFromControl(this, IDC_CLASSVIEW);

		// Initialize tab
		{
			hInstance = AfxGetApp()->m_hInstance;

			// Create tab image list

			m_tabImageList.Create(16, 16, ILC_MASK, 0, 0);

			// Add icons to the image list

			// Icon:Info
			hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_INFO));
			m_tabImageList.Add(hIcon);

			// Icon:Struct
			hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_STRUCT));
			m_tabImageList.Add(hIcon);

			// Icon:Stack
			hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_STACK2));
			m_tabImageList.Add(hIcon);

			// Icon:Class
			hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_CLASS));
			m_tabImageList.Add(hIcon);

			// Set ImageList

			m_tabInfo.SetImageList(&m_tabImageList);

			// Initialize Info Tab

			m_tabInfo.InsertItem(0, _T(INFO_STRING_INFO), 0);
		}

		// Setup image list for structure trees
		{
			HINSTANCE hInstance = AfxGetApp()->m_hInstance;

			HIMAGELIST hTreeImageList = ImageList_Create(16, 16, ILC_MASK, 0, 0);

			if(hTreeImageList)
			{
				// Add image
				HICON hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_DOT ));
				ImageList_AddIcon(hTreeImageList, hIcon);

				TreeView_SetImageList(m_treeIRP, hTreeImageList, TVSIL_NORMAL);
				TreeView_SetImageList(m_treeURB, hTreeImageList, TVSIL_NORMAL);
				TreeView_SetImageList(m_treeStack, hTreeImageList, TVSIL_NORMAL);
			}
		}
	}
	while(FALSE);

	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

void CInfo::OnSize(UINT nType, int cx, int cy)
{
	CRect rectCtl, rectTab;

	CDialog::OnSize(nType, cx, cy);

	// Resize controls to fit the available dialog size

	if(m_tabInfo.GetSafeHwnd())
	{
		m_tabInfo.GetWindowRect(&rectTab);
		ScreenToClient(&rectTab);

		m_tabInfo.MoveWindow(rectTab.left, rectTab.top,
			cx - 2*rectTab.left, rectTab.Height());		

		m_tabInfo.GetWindowRect(&rectTab);
		ScreenToClient(&rectTab);
	}

	if(m_infoView.GetSafeHwnd())
	{
		m_infoView.GetWindowRect(&rectCtl);
		ScreenToClient(&rectCtl);

		m_infoView.MoveWindow(rectCtl.left, rectCtl.top, 
			cx, cy - rectTab.Height());
	}

	if(m_classView.GetSafeHwnd())
	{
		m_classView.GetWindowRect(&rectCtl);
		ScreenToClient(&rectCtl);

		m_classView.MoveWindow(rectCtl.left, rectCtl.top, 
			cx, cy - rectTab.Height());
	}

	if(m_treeURB.GetSafeHwnd())
	{
		m_treeURB.GetWindowRect(&rectCtl);
		ScreenToClient(&rectCtl);

		m_treeURB.MoveWindow(rectCtl.left, rectCtl.top, 
			cx, cy - rectTab.Height());
	}

	if(m_treeStack.GetSafeHwnd())
	{
		m_treeStack.GetWindowRect(&rectCtl);
		ScreenToClient(&rectCtl);

		m_treeStack.MoveWindow(rectCtl.left, rectCtl.top, 
			cx, cy - rectTab.Height());
	}

	if(m_treeIRP.GetSafeHwnd())
	{
		m_treeIRP.GetWindowRect(&rectCtl);
		ScreenToClient(&rectCtl);

		m_treeIRP.MoveWindow(rectCtl.left, rectCtl.top, 
			cx, cy - rectTab.Height());
	}
}

BOOL CInfo::PreTranslateMessage(MSG* pMsg) 
{
	// TODO: Add your specialized code here and/or call the base class

	// For disabling Browser_Control Context Menu

	if((WM_RBUTTONDOWN == pMsg->message) || (WM_RBUTTONUP == pMsg->message))
	{
		return TRUE;
	}
	
	return CDialog::PreTranslateMessage(pMsg);
}

/*
DESCRIPTION:

  Display system information

ARGUMENTS:

  None

RETURN:

  BOOL
*/
BOOL CInfo::DisplaySysInfo()
{
	BOOL retVal;

	// Get system information

	m_infoGen.GetSysInfoCode(m_strInfoCode);

	// Clear current info

	m_tabInfo.DeleteAllItems();
	m_tabInfo.InsertItem(0, _T(INFO_STRING_INFO), 0);
	m_infoView.Clear();
	m_classView.Clear();

	// Display info

	retVal = WriteInfo(TYPE_INFO, m_strInfoCode);

	m_tabInfo.SetCurSel(0);
	OnSelchangeInfoTab(NULL, NULL);

	m_bDeviceViewMode = FALSE;

	return retVal;
}

/*
DESCRIPTION:

  Display info, irp, urb & stack in the info dialogbar

ARGUMENTS:

  [IN] logData	- Points to LOG_DATA

RETURN:

  BOOL
*/
BOOL CInfo::DisplayInfo(PLOG_DATA logData)
{
	BOOL retVal = FALSE;
	LONG nScrollPos = 0;
	int nTreeScrollPos = 0;
	int nSelectedTab = 0;
	CHAR strBuffer[MAX_PATH] = {0};
	TCITEM tabCtrlItem = {0};

	do
	{
		if(NULL == logData)
		{
			TRACE("[DisplayInfo]logData is NULL");
			break;
		}

		// Get the currently selected tab

		if(!m_bDeviceViewMode)
		{
			nSelectedTab = m_tabInfo.GetCurSel();
		}

		m_bDeviceViewMode = FALSE;

		// Delete all tab items

		m_tabInfo.DeleteAllItems();

		// Show info tab

		GetDlgItem(IDC_INFO_TAB)->ShowWindow(TRUE);

		// Insert tabs

		m_tabInfo.InsertItem(0, _T(INFO_STRING_INFO), 0);
		m_tabInfo.InsertItem(1, _T(INFO_STRING_IRP), 1);
		m_tabInfo.InsertItem(2, _T(INFO_STRING_STACK), 2);

		if(logData->urbPresent)
		{
			m_tabInfo.InsertItem(3, _T(INFO_STRING_URB), 1);
		}

		// Show/Hide Trees

		m_infoView.ShowWindow(SW_SHOW);
		m_treeIRP.ShowWindow(SW_HIDE);
		m_treeStack.ShowWindow(SW_HIDE);
		m_treeURB.ShowWindow(SW_HIDE);
		m_classView.ShowWindow(SW_HIDE);

		// Added code on Jan 21, 2006 (V1.3.0, Build 17)
		// to avoid changing the scroll bar position & 
		// tab selection of the info view while
		// request items are changed

		//
		// Fill Info View
		//
		{
			// Get html code displaying info

			retVal = m_infoGen.GetInfoCode(logData, m_strInfoCode);

			if(retVal)
			{
				// Get the current scroll position

				m_infoView.UpdateScrollPos(&nScrollPos, TRUE);

				// Clear current info

				m_infoView.Clear();

				// Display info

				WriteInfo(TYPE_INFO, m_strInfoCode);

				// Set the previously set scroll position

				m_infoView.UpdateScrollPos(&nScrollPos, FALSE);
			}
		}

		// Populate Irp Tree
		{
			nTreeScrollPos = ::GetScrollPos(m_treeIRP, SB_VERT);

			PopulateIrpTree(logData);

			::SetScrollPos(m_treeIRP, SB_VERT, nTreeScrollPos, TRUE);
		}

		// Populate Stack Tree
		{
			nTreeScrollPos = ::GetScrollPos(m_treeStack, SB_VERT);

			PopulateStackTree(logData);

			::SetScrollPos(m_treeStack, SB_VERT, nTreeScrollPos, TRUE);
		}

		// Populate Urb Tree

		if(logData->urbPresent)
		{
			nTreeScrollPos = ::GetScrollPos(m_treeURB, SB_VERT);

			PopulateUrbTree(logData);

			::SetScrollPos(m_treeURB, SB_VERT, nTreeScrollPos, TRUE);
		}

		// Added on June 12, 2007 (v2.0)
		// Add class specific information

		#ifdef DEVICE_CLASS_DECODING_ENABLED
		{
			CString strDeviceClass = _T(INFO_STRING_CLASS);

			if(g_deviceClassManager.GetRequestInfo(GET_REQUEST_INFO_CODE,
				INFOGEN_STYLE_HTML, logData, m_strInfoCode, strDeviceClass))
			{
				// Add class info tab

				m_tabInfo.InsertItem(4, strDeviceClass, 3);

				// Added in V2.0.1, Build 33 on Oct 27, 2007
				// To allow smooth scrolling of log view when
				// class specific tab is present.

				// Get back the focus

				(CUSBTraceView *)(((CMainFrame *)::AfxGetMainWnd())->GetActiveView())->SetFocus();

				// Get the current scroll position

				m_classView.UpdateScrollPos(&nScrollPos, TRUE);

				// Clear current info

				m_classView.Clear();

				// Display info

				WriteInfo(TYPE_CLASS, m_strInfoCode);

				// Set the previously set scroll position

				m_classView.UpdateScrollPos(&nScrollPos, FALSE);
			}
		}
		#endif

		// Set active the previously selected tab

		m_tabInfo.SetCurSel(nSelectedTab);
		OnSelchangeInfoTab(NULL, NULL);

		retVal = TRUE;
	}
	while(FALSE);

	return retVal;
}

/*
DESCRIPTION:

  Write and Display Info Code in Info/Class view

ARGUMENTS:

  [IN] eType		- Display Type : Info or Class

  [IN] strInfoCode	- Info Code

RETURN:

  BOOL
*/
BOOL CInfo::WriteInfo(DISPLAY_TYPE eType, CString strInfoCode)
{
	BOOL bRetVal;

	// Pre-Process
	{
		// Reduce Font Size
		strInfoCode.Replace("<FONT SIZE=3>", "<FONT SIZE=2>");
	}

	if(TYPE_INFO == eType)
	{
		bRetVal = m_infoView.Write(strInfoCode);
	}
	else if(TYPE_CLASS == eType)
	{
		bRetVal = m_classView.Write(strInfoCode);
	}

	return bRetVal;
}

/*
DESCRIPTION:

  Display Info for given USBDEVICEINFO structure 

ARGUMENTS:

  [IN] usbDeviceInfo	- Points to USBDEVICEINFO

  [IN] displayName		- Points to display name

RETURN:

  BOOL
*/
BOOL CInfo::DisplayUSBTreeInfo(PUSBDEVICEINFO usbDeviceInfo, PCHAR displayName)
{
	BOOL retVal = FALSE;

	do
	{
		if(NULL == usbDeviceInfo)
		{
			TRACE("[DisplayUSBTreeInfo]logData is NULL");
			break;
		}

		if(NULL == displayName)
		{
			TRACE("[DisplayUSBTreeInfo]displayName is NULL");
			break;
		}

		// Delete all tab items

		m_tabInfo.DeleteAllItems();

		// Show info tab

		GetDlgItem(IDC_INFO_TAB)->ShowWindow(TRUE);

		// Insert info tab

		m_tabInfo.InsertItem(0, _T(INFO_STRING_INFO), 0);

		// Show/Hide Trees

		m_infoView.ShowWindow(SW_SHOW);
		m_treeIRP.ShowWindow(SW_HIDE);
		m_treeStack.ShowWindow(SW_HIDE);
		m_treeURB.ShowWindow(SW_HIDE);
		m_classView.ShowWindow(SW_HIDE);

		//
		// Fill Info View
		//
		{
			// Get html code displaying info

			if((usbDeviceInfo->devType == UsbDeviceObject) || \
			   (usbDeviceInfo->devType == UsbDriver))
			{
				retVal = m_infoGen.GetDriverTreeInfoCode(displayName,
					usbDeviceInfo, m_strInfoCode);
			}
			else
			{
				retVal = m_infoGen.GetUSBTreeInfoCode(displayName, 
					usbDeviceInfo, m_strInfoCode);
			}

			if(retVal)
			{
				// Clear current info

				m_infoView.Clear();

				// Display info

				WriteInfo(TYPE_INFO, m_strInfoCode);
			}
		}

		//
		// Fill Class View
		//
		{
			CString strDeviceClass = _T(INFO_STRING_CLASS);
			CDeviceClassManager deviceClassManager;
		
			if(deviceClassManager.GetDeviceClassDetails(INFOGEN_STYLE_HTML, 
				usbDeviceInfo, m_strInfoCode, strDeviceClass))
			{
				// Add class info tab
				m_tabInfo.InsertItem(1, strDeviceClass, 3);
							
				// Clear current info
				m_classView.Clear();

				// Display info
				WriteInfo(TYPE_CLASS, m_strInfoCode);

				m_bDeviceViewMode = TRUE;
			}
		}

		retVal = TRUE;

	}while(FALSE);

	return retVal;
}

/*
DESCRIPTION:

 Populates Irp Tree

ARGUMENTS:

  [IN] logData	- Points to LOG_DATA

RETURN:

  BOOL
*/
BOOL CInfo::PopulateIrpTree(PLOG_DATA logData)
{
	BOOL retVal = FALSE;
	TVINSERTSTRUCT tvInsert;
	CHAR buffer[MAX_PATH];

	HTREEITEM hIrp;

	do
	{
		if(NULL == logData)
		{
			TRACE("[PopulateIrpTree]logData is NULL");
			break;
		}

		// Delete current Irp Tree

		m_treeIRP.DeleteAllItems();

		// Irp Root
		tvInsert.hParent = NULL;
		tvInsert.hInsertAfter = NULL;
		tvInsert.item.mask = TVIF_TEXT | TVIF_IMAGE;
		tvInsert.item.iImage = 0;
		tvInsert.item.pszText = _T("IRP");

		hIrp = m_treeIRP.InsertItem(&tvInsert);

		// Irp->Type
		sprintf_s(buffer, sizeof(buffer), "CSHORT Type = 0x%IX", logData->irp.Type);
		m_treeIRP.InsertItem(buffer, hIrp);

		// Irp->Size
		sprintf_s(buffer, sizeof(buffer), "USHORT Size = 0x%IX", logData->irp.Size);
		m_treeIRP.InsertItem(buffer, hIrp);

		// Irp->MdlAddress
		sprintf_s(buffer, sizeof(buffer), "PMDL MdlAddress = 0x%IX", logData->irp.MdlAddress);
		m_treeIRP.InsertItem(buffer, hIrp);

		// Irp->Flags
		sprintf_s(buffer, sizeof(buffer), "ULONG Flags = 0x%IX", logData->irp.Flags);
		m_treeIRP.InsertItem(buffer, hIrp);

		// Irp->AssociatedIrp
		{
			HTREEITEM hAssociatedIrp;

			hAssociatedIrp = m_treeIRP.InsertItem(_T("union AssociatedIrp"), hIrp);

			// AssociatedIrp->MasterIrp
			sprintf_s(buffer, sizeof(buffer), "struct _IRP *MasterIrp = 0x%IX", 
				logData->irp.AssociatedIrp.MasterIrp);
			m_treeIRP.InsertItem(buffer, hAssociatedIrp);

			// AssociatedIrp->IrpCount
			sprintf_s(buffer, sizeof(buffer), "LONG IrpCount = 0x%IX", logData->irp.AssociatedIrp.IrpCount);
			m_treeIRP.InsertItem(buffer, hAssociatedIrp);

			// AssociatedIrp->SystemBuffer
			sprintf_s(buffer, sizeof(buffer), "PVOID SystemBuffer = 0x%IX", logData->irp.AssociatedIrp.SystemBuffer);
			m_treeIRP.InsertItem(buffer, hAssociatedIrp);
		}

		// Irp->ThreadListEntry
		{
			HTREEITEM hThreadListEntry;

			hThreadListEntry = m_treeIRP.InsertItem(_T("LIST_ENTRY ThreadListEntry"), hIrp);

			// ThreadListEntry->Flink
			sprintf_s(buffer, sizeof(buffer), "struct _LIST_ENTRY *Flink = 0x%IX", 
				logData->irp.ThreadListEntry.Flink);
			m_treeIRP.InsertItem(buffer, hThreadListEntry);
			
			// ThreadListEntry->Blink
			sprintf_s(buffer, sizeof(buffer), "struct _LIST_ENTRY *Blink = 0x%IX", 
				logData->irp.ThreadListEntry.Blink);
			m_treeIRP.InsertItem(buffer, hThreadListEntry);
		}

		// Irp->IoStatus
		{
			HTREEITEM hIoStatus;

			hIoStatus = m_treeIRP.InsertItem(_T("IO_STATUS_BLOCK IoStatus"), hIrp);

			// IoStatus->Status
			sprintf_s(buffer, sizeof(buffer), "NTSTATUS Status = 0x%IX", 
				logData->irp.IoStatus.Status);
			m_treeIRP.InsertItem(buffer, hIoStatus);

			// IoStatus->Pointer
			sprintf_s(buffer, sizeof(buffer), "PVOID Pointer = 0x%IX", 
				logData->irp.IoStatus.Pointer);
			m_treeIRP.InsertItem(buffer, hIoStatus);

			// IoStatus->Pointer
			sprintf_s(buffer, sizeof(buffer), "ULONG_PTR Information = 0x%IX", 
				logData->irp.IoStatus.Information);
			m_treeIRP.InsertItem(buffer, hIoStatus);
		}

		// Irp->RequestorMode
		sprintf_s(buffer, sizeof(buffer), "KPROCESSOR_MODE RequestorMode = 0x%IX", 
			logData->irp.RequestorMode);
		m_treeIRP.InsertItem(buffer, hIrp);

		// Irp->PendingReturned
		sprintf_s(buffer, sizeof(buffer), "BOOLEAN PendingReturned = 0x%IX", 
			logData->irp.PendingReturned);
		m_treeIRP.InsertItem(buffer, hIrp);

		// Irp->StackCount
		sprintf_s(buffer, sizeof(buffer), "CHAR StackCount = 0x%IX", 
			logData->irp.StackCount);
		m_treeIRP.InsertItem(buffer, hIrp);

		// Irp->CurrentLocation
		sprintf_s(buffer, sizeof(buffer), "CHAR CurrentLocation = 0x%IX", 
			logData->irp.CurrentLocation);
		m_treeIRP.InsertItem(buffer, hIrp);
		
		// Irp->Cancel
		sprintf_s(buffer, sizeof(buffer), "BOOLEAN Cancel = 0x%IX", 
			logData->irp.Cancel);
		m_treeIRP.InsertItem(buffer, hIrp);
		
		// Irp->CancelIrql
		sprintf_s(buffer, sizeof(buffer), "KIRQL CancelIrql = 0x%IX", 
			logData->irp.CancelIrql);
		m_treeIRP.InsertItem(buffer, hIrp);
		
		// Irp->ApcEnvironment
		sprintf_s(buffer, sizeof(buffer), "CCHAR ApcEnvironment = 0x%IX", 
			logData->irp.ApcEnvironment);
		m_treeIRP.InsertItem(buffer, hIrp);

		// Irp->AllocationFlags
		sprintf_s(buffer, sizeof(buffer), "UCHAR AllocationFlags = 0x%IX", 
			logData->irp.AllocationFlags);
		m_treeIRP.InsertItem(buffer, hIrp);

		// Irp->UserIosb
		sprintf_s(buffer, sizeof(buffer), "PIO_STATUS_BLOCK UserIosb = 0x%IX", 
			logData->irp.UserIosb);
		m_treeIRP.InsertItem(buffer, hIrp);
		
		// Irp->UserEvent
		sprintf_s(buffer, sizeof(buffer), "PKEVENT UserEvent = 0x%IX", 
			logData->irp.UserEvent);
		m_treeIRP.InsertItem(buffer, hIrp);

		// Irp->Overlay
		{
			HTREEITEM hOverlay;

			hOverlay = m_treeIRP.InsertItem(_T("union Overlay"), hIrp);

			// Overlay->AsynchronousParameters
			{
				HTREEITEM hAsyncParams;

				hAsyncParams = m_treeIRP.InsertItem(
					_T("struct AsynchronousParameters"), 
					hOverlay);
				
				// AsynchronousParameters->UserApcRoutine
				sprintf_s(buffer, sizeof(buffer), "PIO_APC_ROUTINE UserApcRoutine = 0x%IX", 
					logData->irp.Overlay.AsynchronousParameters.UserApcRoutine);
				m_treeIRP.InsertItem(buffer, hAsyncParams);
				
				// AsynchronousParameters->UserApcContext
				sprintf_s(buffer, sizeof(buffer), "PVOID UserApcContext = 0x%IX", 
					logData->irp.Overlay.AsynchronousParameters.UserApcContext);
				m_treeIRP.InsertItem(buffer, hAsyncParams);
			}

			// Overlay->AllocationSize
			sprintf_s(buffer, sizeof(buffer), "LARGE_INTEGER AllocationSize = 0x%IX", 
				logData->irp.Overlay.AllocationSize);
			m_treeIRP.InsertItem(buffer, hOverlay);

		}
		
		// Irp->CancelRoutine
		sprintf_s(buffer, sizeof(buffer), "PDRIVER_CANCEL CancelRoutine = 0x%IX", 
			logData->irp.CancelRoutine);
		m_treeIRP.InsertItem(buffer, hIrp);
		
		// Irp->UserBuffer
		sprintf_s(buffer, sizeof(buffer), "PVOID UserBuffer = 0x%IX", 
			logData->irp.UserBuffer);
		m_treeIRP.InsertItem(buffer, hIrp);

		// Irp->Tail
		{
			HTREEITEM hTail;
			
			hTail = m_treeIRP.InsertItem(_T("union Tail"), hIrp);

			// Tail->Overlay
			{
				HTREEITEM hTailOverlay;
				
				hTailOverlay = m_treeIRP.InsertItem(_T("struct Overlay"), hTail);

				// Overlay->DeviceQueueEntry
				{
					HTREEITEM hDeviceQueueEntry;
					
					hDeviceQueueEntry = m_treeIRP.InsertItem(
						_T("KDEVICE_QUEUE_ENTRY DeviceQueueEntry"), 
						hTailOverlay);

					// DeviceQueueEntry->DeviceListEntry
					{
						HTREEITEM hDeviceListEntry;
						
						hDeviceListEntry = m_treeIRP.InsertItem(
							_T("KDEVICE_QUEUE_ENTRY DeviceQueueEntry"), 
							hDeviceQueueEntry);
						
						// DeviceListEntry->Flink
						sprintf_s(buffer, sizeof(buffer), "struct _LIST_ENTRY *Flink = 0x%IX", 
						logData->irp.Tail.Overlay.DeviceQueueEntry.DeviceListEntry.Flink);
						m_treeIRP.InsertItem(buffer, hDeviceListEntry);
						
						// DeviceListEntry->Blink
						sprintf_s(buffer, sizeof(buffer), "struct _LIST_ENTRY *Blink = 0x%IX", 
						logData->irp.Tail.Overlay.DeviceQueueEntry.DeviceListEntry.Blink);
						m_treeIRP.InsertItem(buffer, hDeviceListEntry);
					}

					// DeviceQueueEntry->SortKey
					sprintf_s(buffer, sizeof(buffer), "ULONG SortKey = 0x%IX", 
					logData->irp.Tail.Overlay.DeviceQueueEntry.SortKey);
					m_treeIRP.InsertItem(buffer, hDeviceQueueEntry);

					// DeviceQueueEntry->Inserted
					sprintf_s(buffer, sizeof(buffer), "BOOLEAN Inserted = 0x%IX", 
					logData->irp.Tail.Overlay.DeviceQueueEntry.Inserted);
					m_treeIRP.InsertItem(buffer, hDeviceQueueEntry);
				}

				// Overlay->DriverContext[4]
				{
					HTREEITEM hDriverContext;
					
					hDriverContext = m_treeIRP.InsertItem(
						_T("PVOID DriverContext[4]"), 
						hTailOverlay);

					// DriverContext[0]
					sprintf_s(buffer, sizeof(buffer), "[0] = 0x%IX", 
					logData->irp.Tail.Overlay.DriverContext[0]);
					m_treeIRP.InsertItem(buffer, hDriverContext);

					// DriverContext[1]
					sprintf_s(buffer, sizeof(buffer), "[1] = 0x%IX", 
					logData->irp.Tail.Overlay.DriverContext[1]);
					m_treeIRP.InsertItem(buffer, hDriverContext);

					// DriverContext[2]
					sprintf_s(buffer, sizeof(buffer), "[2] = 0x%IX", 
					logData->irp.Tail.Overlay.DriverContext[2]);
					m_treeIRP.InsertItem(buffer, hDriverContext);

					// DriverContext[3]
					sprintf_s(buffer, sizeof(buffer), "[3] = 0x%IX", 
					logData->irp.Tail.Overlay.DriverContext[3]);
					m_treeIRP.InsertItem(buffer, hDriverContext);
				}		

				// Overlay->Thread
				sprintf_s(buffer, sizeof(buffer), "PETHREAD Thread = 0x%IX", 
					logData->irp.Tail.Overlay.Thread);
				m_treeIRP.InsertItem(buffer, hTailOverlay);

				// Overlay->AuxiliaryBuffer
				sprintf_s(buffer, sizeof(buffer), "PCHAR AuxiliaryBuffer = 0x%IX", 
					logData->irp.Tail.Overlay.AuxiliaryBuffer);
				m_treeIRP.InsertItem(buffer, hTailOverlay);

				// Overlay->ListEntry
				{
					HTREEITEM hListEntry;

					hListEntry = m_treeIRP.InsertItem(
						_T("LIST_ENTRY ListEntry"),
						hTailOverlay);

					// ListEntry->Flink
					sprintf_s(buffer, sizeof(buffer), "struct _LIST_ENTRY *Flink = 0x%IX", 
					logData->irp.Tail.Overlay.ListEntry.Flink);
					m_treeIRP.InsertItem(buffer, hListEntry);
					
					// ListEntry->Blink
					sprintf_s(buffer, sizeof(buffer), "struct _LIST_ENTRY *Blink = 0x%IX", 
					logData->irp.Tail.Overlay.ListEntry.Blink);
					m_treeIRP.InsertItem(buffer, hListEntry);
				}
				
				// Overlay->CurrentStackLocation
				sprintf_s(buffer, sizeof(buffer), "struct _IO_STACK_LOCATION *CurrentStackLocation = 0x%IX", 
					logData->irp.Tail.Overlay.CurrentStackLocation);
				m_treeIRP.InsertItem(buffer, hTailOverlay);
				
				// Overlay->PacketType
				sprintf_s(buffer, sizeof(buffer), "ULONG PacketType = 0x%IX", 
					logData->irp.Tail.Overlay.PacketType);
				m_treeIRP.InsertItem(buffer, hTailOverlay);
				
				// Overlay->OriginalFileObject
				sprintf_s(buffer, sizeof(buffer), "PFILE_OBJECT OriginalFileObject = 0x%IX", 
					logData->irp.Tail.Overlay.OriginalFileObject);
				m_treeIRP.InsertItem(buffer, hTailOverlay);
			}

			// Tail->Apc
			{
				HTREEITEM hApc;

				hApc = m_treeIRP.InsertItem(_T("KAPC Apc"), hTail);

				// Apc->Type
				sprintf_s(buffer, sizeof(buffer), "CSHORT Type = 0x%IX", 
					logData->irp.Tail.Apc.Type);
				m_treeIRP.InsertItem(buffer, hApc);

				// Apc->Size
				sprintf_s(buffer, sizeof(buffer), "CSHORT Size = 0x%IX", 
					logData->irp.Tail.Apc.Size);
				m_treeIRP.InsertItem(buffer, hApc);
			
				// Apc->Spare0
				sprintf_s(buffer, sizeof(buffer), "ULONG Spare0 = 0x%IX", 
					logData->irp.Tail.Apc.Spare0);
				m_treeIRP.InsertItem(buffer, hApc);
			
				// Apc->Thread
				sprintf_s(buffer, sizeof(buffer), "struct _KTHREAD *Thread = 0x%IX", 
					logData->irp.Tail.Apc.Thread);
				m_treeIRP.InsertItem(buffer, hApc);
				
				// Apc->ApcListEntry
				{
					HTREEITEM hApcListEntry;

					hApcListEntry = m_treeIRP.InsertItem(_T("LIST_ENTRY ApcListEntry"),
						hApc);

					// ListEntry->Flink
					sprintf_s(buffer, sizeof(buffer), "struct _LIST_ENTRY *Flink = 0x%IX", 
					logData->irp.Tail.Apc.ApcListEntry.Flink);
					m_treeIRP.InsertItem(buffer, hApcListEntry);
					
					// ListEntry->Blink
					sprintf_s(buffer, sizeof(buffer), "struct _LIST_ENTRY *Blink = 0x%IX", 
					logData->irp.Tail.Apc.ApcListEntry.Blink);
					m_treeIRP.InsertItem(buffer, hApcListEntry);
				}

				// Apc->KernelRoutine
				sprintf_s(buffer, sizeof(buffer), "PKKERNEL_ROUTINE KernelRoutine = 0x%IX", 
					logData->irp.Tail.Apc.KernelRoutine);
				m_treeIRP.InsertItem(buffer, hApc);

				// Apc->RundownRoutine
				sprintf_s(buffer, sizeof(buffer), "PKRUNDOWN_ROUTINE RundownRoutine = 0x%IX", 
					logData->irp.Tail.Apc.RundownRoutine);
				m_treeIRP.InsertItem(buffer, hApc);

				// Apc->NormalRoutine
				sprintf_s(buffer, sizeof(buffer), "PKNORMAL_ROUTINE NormalRoutine = 0x%IX", 
					logData->irp.Tail.Apc.NormalRoutine);
				m_treeIRP.InsertItem(buffer, hApc);

				// Apc->NormalContext
				sprintf_s(buffer, sizeof(buffer), "PVOID NormalContext = 0x%IX", 
					logData->irp.Tail.Apc.NormalContext);
				m_treeIRP.InsertItem(buffer, hApc);

				// Apc->SystemArgument1
				sprintf_s(buffer, sizeof(buffer), "PVOID SystemArgument1 = 0x%IX", 
					logData->irp.Tail.Apc.SystemArgument1);
				m_treeIRP.InsertItem(buffer, hApc);

				// Apc->SystemArgument2
				sprintf_s(buffer, sizeof(buffer), "PVOID SystemArgument2 = 0x%IX", 
					logData->irp.Tail.Apc.SystemArgument2);
				m_treeIRP.InsertItem(buffer, hApc);

				// Apc->ApcStateIndex
				sprintf_s(buffer, sizeof(buffer), "CCHAR ApcStateIndex = 0x%IX", 
					logData->irp.Tail.Apc.ApcStateIndex);
				m_treeIRP.InsertItem(buffer, hApc);

				// Apc->ApcMode
				sprintf_s(buffer, sizeof(buffer), "KPROCESSOR_MODE ApcMode = 0x%IX", 
					logData->irp.Tail.Apc.ApcMode);
				m_treeIRP.InsertItem(buffer, hApc);

				// Apc->Inserted
				sprintf_s(buffer, sizeof(buffer), "BOOLEAN Inserted = 0x%IX", 
					logData->irp.Tail.Apc.Inserted);
				m_treeIRP.InsertItem(buffer, hApc);
			}

			// Tail->CompletionKey
			sprintf_s(buffer, sizeof(buffer), "PVOID CompletionKey = 0x%IX", 
				logData->irp.Tail.CompletionKey);
			m_treeIRP.InsertItem(buffer, hTail);
		}

		m_treeIRP.Expand(hIrp, TVE_EXPAND);
		
		retVal = TRUE;
	}
	while(FALSE);

	return retVal;
}

/*
DESCRIPTION:

 Populates Stack Tree

ARGUMENTS:

  [IN] logData	- Points to LOG_DATA

RETURN:

  BOOL
*/
BOOL CInfo::PopulateStackTree(PLOG_DATA logData)
{
	BOOL retVal = FALSE;
	TVINSERTSTRUCT tvInsert;
	CHAR buffer[MAX_PATH];

	HTREEITEM hStack;

	do
	{
		if(NULL == logData)
		{
			TRACE("[PopulateStackTree]logData is NULL");
			break;
		}

		// Delete current Stack Tree

		m_treeStack.DeleteAllItems();

		// Stack Root
		tvInsert.hParent = NULL;
		tvInsert.hInsertAfter = NULL;
		tvInsert.item.mask = TVIF_TEXT | TVIF_IMAGE;
		tvInsert.item.iImage = 0;
		tvInsert.item.pszText = _T("IO_STACK_LOCATION");

		hStack = m_treeStack.InsertItem(&tvInsert);
		
		// Stack->MajorFunction
		sprintf_s(buffer, sizeof(buffer), "UCHAR MajorFunction = 0x%IX", logData->stack.MajorFunction);
		m_treeStack.InsertItem(buffer, hStack);
		
		// Stack->MinorFunction
		sprintf_s(buffer, sizeof(buffer), "UCHAR MinorFunction = 0x%IX", logData->stack.MinorFunction);
		m_treeStack.InsertItem(buffer, hStack);
		
		// Stack->Flags 
		sprintf_s(buffer, sizeof(buffer), "UCHAR Flags = 0x%IX", logData->stack.Flags);
		m_treeStack.InsertItem(buffer, hStack);
		
		// Stack->Control 
		sprintf_s(buffer, sizeof(buffer), "UCHAR Control = 0x%IX", logData->stack.Control);
		m_treeStack.InsertItem(buffer, hStack);

		// Stack->Parameters
		{
			HTREEITEM hParameters;

			hParameters = m_treeStack.InsertItem(_T("union Parameters"), hStack);

			// TODO:
			// Display only relevent parameter structure

			// Parameters->Create
			{
				HTREEITEM hCreate;

				hCreate = m_treeStack.InsertItem(_T("struct Create"), hParameters);
				
				// Create->SecurityContext 
				sprintf_s(buffer, sizeof(buffer), "PIO_SECURITY_CONTEXT SecurityContext = 0x%IX", 
					logData->stack.Parameters.Create.SecurityContext);
				m_treeStack.InsertItem(buffer, hCreate);

				// Create->Options 
				sprintf_s(buffer, sizeof(buffer), "ULONG Options = 0x%IX", 
					logData->stack.Parameters.Create.Options);
				m_treeStack.InsertItem(buffer, hCreate);
			
				// Create->FileAttributes 
				sprintf_s(buffer, sizeof(buffer), "USHORT FileAttributes = 0x%IX", 
					logData->stack.Parameters.Create.FileAttributes);
				m_treeStack.InsertItem(buffer, hCreate);

				// Create->ShareAccess 
				sprintf_s(buffer, sizeof(buffer), "USHORT ShareAccess = 0x%IX", 
					logData->stack.Parameters.Create.ShareAccess);
				m_treeStack.InsertItem(buffer, hCreate);

				// Create->EaLength 
				sprintf_s(buffer, sizeof(buffer), "ULONG EaLength = 0x%IX", 
					logData->stack.Parameters.Create.EaLength);
				m_treeStack.InsertItem(buffer, hCreate);
			}

			// Parameters->Read
			{
				HTREEITEM hRead;

				hRead = m_treeStack.InsertItem(_T("struct Read"), hParameters);
				
				// Read->Length 
				sprintf_s(buffer, sizeof(buffer), "ULONG Length = 0x%IX", 
					logData->stack.Parameters.Read.Length);
				m_treeStack.InsertItem(buffer, hRead);

				// Read->Key 
				sprintf_s(buffer, sizeof(buffer), "ULONG Key = 0x%IX", 
					logData->stack.Parameters.Read.Key);
				m_treeStack.InsertItem(buffer, hRead);

				// ByteOffset
				{
					HTREEITEM hByteOffset;

					hByteOffset = m_treeStack.InsertItem(
						_T("LARGE_INTEGER ByteOffset"), 
						hRead);

					// ByteOffset->LowPart 
					sprintf_s(buffer, sizeof(buffer), "ULONG LowPart = 0x%IX", 
						logData->stack.Parameters.Read.ByteOffset.LowPart);
					m_treeStack.InsertItem(buffer, hByteOffset);

					// ByteOffset->HighPart 
					sprintf_s(buffer, sizeof(buffer), "ULONG HighPart = 0x%IX", 
						logData->stack.Parameters.Read.ByteOffset.HighPart);
					m_treeStack.InsertItem(buffer, hByteOffset);
				}
			}

			// Parameters->Write
			{
				HTREEITEM hWrite;

				hWrite = m_treeStack.InsertItem(_T("struct Write"), hParameters);
				
				// Write->Length 
				sprintf_s(buffer, sizeof(buffer), "ULONG Length = 0x%IX", 
					logData->stack.Parameters.Write.Length);
				m_treeStack.InsertItem(buffer, hWrite);

				// Write->Key 
				sprintf_s(buffer, sizeof(buffer), "ULONG Key = 0x%IX", 
					logData->stack.Parameters.Write.Key);
				m_treeStack.InsertItem(buffer, hWrite);

				// ByteOffset
				{
					HTREEITEM hByteOffset;

					hByteOffset = m_treeStack.InsertItem(
						_T("LARGE_INTEGER ByteOffset"), 
						hWrite);

					// ByteOffset->LowPart 
					sprintf_s(buffer, sizeof(buffer), "ULONG LowPart = 0x%IX", 
						logData->stack.Parameters.Write.ByteOffset.LowPart);
					m_treeStack.InsertItem(buffer, hByteOffset);

					// ByteOffset->HighPart 
					sprintf_s(buffer, sizeof(buffer), "ULONG HighPart = 0x%IX", 
						logData->stack.Parameters.Write.ByteOffset.HighPart);
					m_treeStack.InsertItem(buffer, hByteOffset);
				}
			}

			// Parameters->QueryFile
			{
				HTREEITEM hQueryFile;

				hQueryFile = m_treeStack.InsertItem(_T("struct QueryFile"), hParameters);

				// QueryFile->Length 
				sprintf_s(buffer, sizeof(buffer), "ULONG Length = 0x%IX", 
					logData->stack.Parameters.QueryFile.Length);
				m_treeStack.InsertItem(buffer, hQueryFile);

				// QueryFile->FileInformationClass 
				sprintf_s(buffer, sizeof(buffer), 
					"FILE_INFORMATION_CLASS FileInformationClass = 0x%IX", 
					logData->stack.Parameters.QueryFile.FileInformationClass);
				m_treeStack.InsertItem(buffer, hQueryFile);
			}

			// Parameters->SetFile
			{
				HTREEITEM hSetFile;
				
				hSetFile = m_treeStack.InsertItem(_T("struct SetFile"), hParameters);

				// SetFile->Length 
				sprintf_s(buffer, sizeof(buffer), "ULONG Length = 0x%IX", 
					logData->stack.Parameters.SetFile.Length);
				m_treeStack.InsertItem(buffer, hSetFile);

				// SetFile->FileInformationClass 
				sprintf_s(buffer, sizeof(buffer), 
					"FILE_INFORMATION_CLASS FileInformationClass = 0x%IX", 
					logData->stack.Parameters.SetFile.FileInformationClass);
				m_treeStack.InsertItem(buffer, hSetFile);

				// SetFile->FileObject 
				sprintf_s(buffer, sizeof(buffer), 
					"PFILE_OBJECT FileObject = 0x%IX", 
					logData->stack.Parameters.SetFile.FileObject);
				m_treeStack.InsertItem(buffer, hSetFile);

				// SetFile->ReplaceIfExists
				sprintf_s(buffer, sizeof(buffer), 
					"BOOLEAN ReplaceIfExists = 0x%IX", 
					logData->stack.Parameters.SetFile.ReplaceIfExists);
				m_treeStack.InsertItem(buffer, hSetFile);

				// SetFile->AdvanceOnly
				sprintf_s(buffer, sizeof(buffer), 
					"BOOLEAN AdvanceOnly = 0x%IX", 
					logData->stack.Parameters.SetFile.AdvanceOnly);
				m_treeStack.InsertItem(buffer, hSetFile);

				// SetFile->ClusterCount
				sprintf_s(buffer, sizeof(buffer), 
					"ULONG ClusterCount = 0x%IX", 
					logData->stack.Parameters.SetFile.ClusterCount);
				m_treeStack.InsertItem(buffer, hSetFile);

				// SetFile->DeleteHandle
				sprintf_s(buffer, sizeof(buffer), 
					"HANDLE DeleteHandle = 0x%IX", 
					logData->stack.Parameters.SetFile.DeleteHandle);
				m_treeStack.InsertItem(buffer, hSetFile);
			}

			// Parameters->QueryVolume
			{
				HTREEITEM hQueryVolume;
				
				hQueryVolume = m_treeStack.InsertItem(
					_T("struct QueryVolume"), hParameters);

				// QueryVolume->Length 
				sprintf_s(buffer, sizeof(buffer), "ULONG Length = 0x%IX", 
					logData->stack.Parameters.QueryVolume.Length);
				m_treeStack.InsertItem(buffer, hQueryVolume);

				// QueryVolume->FsInformationClass 
				sprintf_s(buffer, sizeof(buffer), "FS_INFORMATION_CLASS  FsInformationClass = 0x%IX", 
					logData->stack.Parameters.QueryVolume.FsInformationClass);
				m_treeStack.InsertItem(buffer, hQueryVolume);
			}

			// Parameters->DeviceIoControl
			{
				HTREEITEM hDeviceIoControl;
				
				hDeviceIoControl = m_treeStack.InsertItem(
					_T("struct DeviceIoControl"), hParameters);

				// DeviceIoControl->OutputBufferLength 
				sprintf_s(buffer, sizeof(buffer), "ULONG OutputBufferLength = 0x%IX", 
					logData->stack.Parameters.DeviceIoControl.OutputBufferLength);
				m_treeStack.InsertItem(buffer, hDeviceIoControl);

				// DeviceIoControl->InputBufferLength 
				sprintf_s(buffer, sizeof(buffer), "ULONG InputBufferLength = 0x%IX", 
					logData->stack.Parameters.DeviceIoControl.InputBufferLength);
				m_treeStack.InsertItem(buffer, hDeviceIoControl);

				// DeviceIoControl->IoControlCode 
				sprintf_s(buffer, sizeof(buffer), "ULONG IoControlCode = 0x%IX", 
					logData->stack.Parameters.DeviceIoControl.IoControlCode);
				m_treeStack.InsertItem(buffer, hDeviceIoControl);

				// DeviceIoControl->Type3InputBuffer
				sprintf_s(buffer, sizeof(buffer), "PVOID Type3InputBuffer = 0x%IX", 
					logData->stack.Parameters.DeviceIoControl.Type3InputBuffer);
				m_treeStack.InsertItem(buffer, hDeviceIoControl);
			}

			// Parameters->MountVolume
			{
				HTREEITEM hMountVolume;
				
				hMountVolume = m_treeStack.InsertItem(
					_T("struct MountVolume"), hParameters);

				// MountVolume->DoNotUse1 
				sprintf_s(buffer, sizeof(buffer), "PVOID DoNotUse1 = 0x%IX", 
					logData->stack.Parameters.MountVolume.DoNotUse1);
				m_treeStack.InsertItem(buffer, hMountVolume);

				// MountVolume->DeviceObject 
				sprintf_s(buffer, sizeof(buffer), "PDEVICE_OBJECT DeviceObject = 0x%IX", 
					logData->stack.Parameters.MountVolume.DeviceObject);
				m_treeStack.InsertItem(buffer, hMountVolume);
			}

			// Parameters->VerifyVolume
			{
				HTREEITEM hVerifyVolume;
				
				hVerifyVolume = m_treeStack.InsertItem(
					_T("struct VerifyVolume"), hParameters);

				// VerifyVolume->DoNotUse1 
				sprintf_s(buffer, sizeof(buffer), "PVOID DoNotUse1 = 0x%IX", 
					logData->stack.Parameters.VerifyVolume.DoNotUse1);
				m_treeStack.InsertItem(buffer, hVerifyVolume);

				// VerifyVolume->DeviceObject 
				sprintf_s(buffer, sizeof(buffer), "PDEVICE_OBJECT DeviceObject = 0x%IX", 
					logData->stack.Parameters.VerifyVolume.DeviceObject);
				m_treeStack.InsertItem(buffer, hVerifyVolume);
			}

			// Parameters->Scsi
			{
				HTREEITEM hScsi;
				
				hScsi = m_treeStack.InsertItem(
					_T("struct Scsi"), hParameters);

				// Scsi->Srb 
				sprintf_s(buffer, sizeof(buffer), "struct _SCSI_REQUEST_BLOCK *Srb = 0x%IX", 
					logData->stack.Parameters.Scsi.Srb);
				m_treeStack.InsertItem(buffer, hScsi);
			}

			// Parameters->QueryDeviceRelations
			{
				HTREEITEM hQueryDeviceRelations;
				
				hQueryDeviceRelations = m_treeStack.InsertItem(
					_T("struct QueryDeviceRelations"), hParameters);

				// QueryDeviceRelations->Type 
				sprintf_s(buffer, sizeof(buffer), "DEVICE_RELATION_TYPE Type = 0x%IX", 
					logData->stack.Parameters.QueryDeviceRelations.Type);
				m_treeStack.InsertItem(buffer, hQueryDeviceRelations);
			}

			// Parameters->QueryInterface
			{
				HTREEITEM hQueryInterface;

				hQueryInterface = m_treeStack.InsertItem(
					_T("struct QueryInterface"), hParameters);

				// QueryInterface->InterfaceType 
				sprintf_s(buffer, sizeof(buffer), "CONST GUID *InterfaceType = 0x%IX", 
					logData->stack.Parameters.QueryInterface.InterfaceType);
				m_treeStack.InsertItem(buffer, hQueryInterface);

				// QueryInterface->Size 
				sprintf_s(buffer, sizeof(buffer), "USHORT Size = 0x%IX", 
					logData->stack.Parameters.QueryInterface.Size);
				m_treeStack.InsertItem(buffer, hQueryInterface);

				// QueryInterface->Version 
				sprintf_s(buffer, sizeof(buffer), "USHORT Version = 0x%IX", 
					logData->stack.Parameters.QueryInterface.Version);
				m_treeStack.InsertItem(buffer, hQueryInterface);

				// QueryInterface->Interface 
				sprintf_s(buffer, sizeof(buffer), "PINTERFACE Interface = 0x%IX", 
					logData->stack.Parameters.QueryInterface.Interface);
				m_treeStack.InsertItem(buffer, hQueryInterface);

				// QueryInterface->InterfaceSpecificData 
				sprintf_s(buffer, sizeof(buffer), "PVOID InterfaceSpecificData = 0x%IX", 
					logData->stack.Parameters.QueryInterface.InterfaceSpecificData);
				m_treeStack.InsertItem(buffer, hQueryInterface);
			}

			// Parameters->DeviceCapabilities
			{
				HTREEITEM hDeviceCapabilities;

				hDeviceCapabilities = m_treeStack.InsertItem(
					_T("struct DeviceCapabilities"), hParameters);

				// DeviceCapabilities->Capabilities 
				sprintf_s(buffer, sizeof(buffer), "PDEVICE_CAPABILITIES Capabilities = 0x%IX", 
					logData->stack.Parameters.DeviceCapabilities.Capabilities);
				m_treeStack.InsertItem(buffer, hDeviceCapabilities);
			}

			// Parameters->FilterResourceRequirements
			{
				HTREEITEM hFilterResourceRequirements;

				hFilterResourceRequirements = m_treeStack.InsertItem(
					_T("struct FilterResourceRequirements"), hParameters);

				// FilterResourceRequirements->IoResourceRequirementList 
				sprintf_s(buffer, sizeof(buffer), 
				"PIO_RESOURCE_REQUIREMENTS_LIST IoResourceRequirementList = 0x%IX", 
				logData->stack.Parameters.FilterResourceRequirements.IoResourceRequirementList);
				m_treeStack.InsertItem(buffer, hFilterResourceRequirements);
			}
			
			// Parameters->ReadWriteConfig
			{
				HTREEITEM hReadWriteConfig;

				hReadWriteConfig = m_treeStack.InsertItem(
					_T("struct ReadWriteConfig"), hParameters);

				// ReadWriteConfig->WhichSpace 
				sprintf_s(buffer, sizeof(buffer), "ULONG WhichSpace = 0x%IX", 
					logData->stack.Parameters.ReadWriteConfig.WhichSpace);
				m_treeStack.InsertItem(buffer, hReadWriteConfig);

				// ReadWriteConfig->Buffer 
				sprintf_s(buffer, sizeof(buffer), "PVOID Buffer = 0x%IX", 
					logData->stack.Parameters.ReadWriteConfig.Buffer);
				m_treeStack.InsertItem(buffer, hReadWriteConfig);

				// ReadWriteConfig->Offset 
				sprintf_s(buffer, sizeof(buffer), "ULONG Offset = 0x%IX", 
					logData->stack.Parameters.ReadWriteConfig.Offset);
				m_treeStack.InsertItem(buffer, hReadWriteConfig);

				// ReadWriteConfig->Length 
				sprintf_s(buffer, sizeof(buffer), "ULONG Length = 0x%IX", 
					logData->stack.Parameters.ReadWriteConfig.Length);
				m_treeStack.InsertItem(buffer, hReadWriteConfig);
			}
			
			// Parameters->SetLock
			{
				HTREEITEM hSetLock;

				hSetLock = m_treeStack.InsertItem(
					_T("struct SetLock"), hParameters);

				// SetLock->Lock 
				sprintf_s(buffer, sizeof(buffer), "BOOLEAN Lock = 0x%IX", 
					logData->stack.Parameters.SetLock.Lock);
				m_treeStack.InsertItem(buffer, hSetLock);
			}
			
			// Parameters->QueryId
			{
				HTREEITEM hQueryId;

				hQueryId = m_treeStack.InsertItem(
					_T("struct QueryId"), hParameters);

				// QueryId->IdType 
				sprintf_s(buffer, sizeof(buffer), "BUS_QUERY_ID_TYPE IdType = 0x%IX", 
					logData->stack.Parameters.QueryId.IdType);
				m_treeStack.InsertItem(buffer, hQueryId);
			}
			
			// Parameters->QueryDeviceText
			{
				HTREEITEM hQueryDeviceText;

				hQueryDeviceText = m_treeStack.InsertItem(
					_T("struct QueryDeviceText"), hParameters);

				// QueryDeviceText->DeviceTextType 
				sprintf_s(buffer, sizeof(buffer), "DEVICE_TEXT_TYPE DeviceTextType = 0x%IX", 
					logData->stack.Parameters.QueryDeviceText.DeviceTextType);
				m_treeStack.InsertItem(buffer, hQueryDeviceText);

				// QueryDeviceText->LocaleId 
				sprintf_s(buffer, sizeof(buffer), "LCID LocaleId = 0x%IX", 
					logData->stack.Parameters.QueryDeviceText.LocaleId);
				m_treeStack.InsertItem(buffer, hQueryDeviceText);
			}
			
			// Parameters->UsageNotification
			{
				HTREEITEM hUsageNotification;

				hUsageNotification = m_treeStack.InsertItem(
					_T("struct UsageNotification"), hParameters);

				// UsageNotification->InPath 
				sprintf_s(buffer, sizeof(buffer), "BOOLEAN InPath = 0x%IX", 
					logData->stack.Parameters.UsageNotification.InPath);
				m_treeStack.InsertItem(buffer, hUsageNotification);

				// UsageNotification->Reserved[3]
				{
					HTREEITEM hReserved;

					hReserved = m_treeStack.InsertItem(
						_T("BOOLEAN Reserved[3]"), hUsageNotification);

					// Reserved[0]
					sprintf_s(buffer, sizeof(buffer), "[0] = 0x%IX", 
						logData->stack.Parameters.UsageNotification.Reserved[0]);
					m_treeStack.InsertItem(buffer, hReserved);

					// Reserved[1]
					sprintf_s(buffer, sizeof(buffer), "[1] = 0x%IX", 
						logData->stack.Parameters.UsageNotification.Reserved[1]);
					m_treeStack.InsertItem(buffer, hReserved);

					// Reserved[2]
					sprintf_s(buffer, sizeof(buffer), "[2] = 0x%IX", 
						logData->stack.Parameters.UsageNotification.Reserved[2]);
					m_treeStack.InsertItem(buffer, hReserved);
				}

				// UsageNotification->Type 
				sprintf_s(buffer, sizeof(buffer), "DEVICE_USAGE_NOTIFICATION_TYPE Type = 0x%IX", 
					logData->stack.Parameters.UsageNotification.Type);
				m_treeStack.InsertItem(buffer, hUsageNotification);
			}

			// Parameters->WaitWake
			{
				HTREEITEM hWaitWake;

				hWaitWake = m_treeStack.InsertItem(
					_T("struct WaitWake"), hParameters);

				// WaitWake->PowerState 
				sprintf_s(buffer, sizeof(buffer), "SYSTEM_POWER_STATE PowerState = 0x%IX", 
					logData->stack.Parameters.WaitWake.PowerState);
				m_treeStack.InsertItem(buffer, hWaitWake);
			}

			// Parameters->PowerSequence
			{
				HTREEITEM hPowerSequence;

				hPowerSequence = m_treeStack.InsertItem(
					_T("struct PowerSequence"), hParameters);

				// PowerSequence->PowerSequence
				sprintf_s(buffer, sizeof(buffer), "PPOWER_SEQUENCE PowerSequence = 0x%IX", 
					logData->stack.Parameters.PowerSequence.PowerSequence);
				m_treeStack.InsertItem(buffer, hPowerSequence);
			}
			
			// Parameters->Power
			{
				HTREEITEM hPower;

				hPower = m_treeStack.InsertItem(
					_T("struct Power"), hParameters);

				// Power->SystemContext
				sprintf_s(buffer, sizeof(buffer), "ULONG SystemContext = 0x%IX", 
					logData->stack.Parameters.Power.SystemContext);
				m_treeStack.InsertItem(buffer, hPower);

				// Power->Type
				sprintf_s(buffer, sizeof(buffer), "POWER_STATE_TYPE Type = 0x%IX", 
					logData->stack.Parameters.Power.Type);
				m_treeStack.InsertItem(buffer, hPower);

				// Power->State
				sprintf_s(buffer, sizeof(buffer), "POWER_STATE State = 0x%IX", 
					logData->stack.Parameters.Power.State);
				m_treeStack.InsertItem(buffer, hPower);

				// Power->ShutdownType
				sprintf_s(buffer, sizeof(buffer), "POWER_ACTION ShutdownType = 0x%IX", 
					logData->stack.Parameters.Power.ShutdownType);
				m_treeStack.InsertItem(buffer, hPower);
			}

			// Parameters->StartDevice
			{
				HTREEITEM hStartDevice;

				hStartDevice = m_treeStack.InsertItem(
					_T("struct StartDevice"), hParameters);

				// StartDevice->AllocatedResources
				sprintf_s(buffer, sizeof(buffer), "PCM_RESOURCE_LIST AllocatedResources = 0x%IX", 
					logData->stack.Parameters.StartDevice.AllocatedResources);
				m_treeStack.InsertItem(buffer, hStartDevice);

				// StartDevice->AllocatedResourcesTranslated
				sprintf_s(buffer, sizeof(buffer), "PCM_RESOURCE_LIST AllocatedResourcesTranslated = 0x%IX", 
					logData->stack.Parameters.StartDevice.AllocatedResourcesTranslated);
				m_treeStack.InsertItem(buffer, hStartDevice);
			}
			
			// Parameters->WMI
			{
				HTREEITEM hWMI;

				hWMI = m_treeStack.InsertItem(
					_T("struct WMI"), hParameters);

				// WMI->ProviderId
				sprintf_s(buffer, sizeof(buffer), "ULONG_PTR ProviderId = 0x%IX", 
					logData->stack.Parameters.WMI.ProviderId);
				m_treeStack.InsertItem(buffer, hWMI);

				// WMI->DataPath
				sprintf_s(buffer, sizeof(buffer), "PVOID DataPath = 0x%IX", 
					logData->stack.Parameters.WMI.DataPath);
				m_treeStack.InsertItem(buffer, hWMI);

				// WMI->BufferSize
				sprintf_s(buffer, sizeof(buffer), "ULONG BufferSize = 0x%IX", 
					logData->stack.Parameters.WMI.BufferSize);
				m_treeStack.InsertItem(buffer, hWMI);

				// WMI->Buffer
				sprintf_s(buffer, sizeof(buffer), "PVOID Buffer = 0x%IX", 
					logData->stack.Parameters.WMI.Buffer);
				m_treeStack.InsertItem(buffer, hWMI);
			}

			// Parameters->Others
			{
				HTREEITEM hOthers;

				hOthers = m_treeStack.InsertItem(
					_T("struct Others"), hParameters);

				// Others->Argument1
				sprintf_s(buffer, sizeof(buffer), "PVOID Argument1 = 0x%IX", 
					logData->stack.Parameters.Others.Argument1);
				m_treeStack.InsertItem(buffer, hOthers);

				// Others->Argument2
				sprintf_s(buffer, sizeof(buffer), "PVOID Argument2 = 0x%IX", 
					logData->stack.Parameters.Others.Argument2);
				m_treeStack.InsertItem(buffer, hOthers);

				// Others->Argument3
				sprintf_s(buffer, sizeof(buffer), "PVOID Argument3 = 0x%IX", 
					logData->stack.Parameters.Others.Argument3);
				m_treeStack.InsertItem(buffer, hOthers);

				// Others->Argument4
				sprintf_s(buffer, sizeof(buffer), "PVOID Argument4 = 0x%IX", 
					logData->stack.Parameters.Others.Argument4);
				m_treeStack.InsertItem(buffer, hOthers);
			}
		}
		
		// Stack->DeviceObject 
		sprintf_s(buffer, sizeof(buffer), "PDEVICE_OBJECT DeviceObject = 0x%IX", 
			logData->stack.DeviceObject);
		m_treeStack.InsertItem(buffer, hStack);
		
		// Stack->FileObject
		sprintf_s(buffer, sizeof(buffer), "PFILE_OBJECT FileObject = 0x%IX", 
			logData->stack.FileObject);
		m_treeStack.InsertItem(buffer, hStack);
		
		// Stack->CompletionRoutine
		sprintf_s(buffer, sizeof(buffer), "PIO_COMPLETION_ROUTINE CompletionRoutine = 0x%IX", 
			logData->stack.CompletionRoutine);
		m_treeStack.InsertItem(buffer, hStack);

		// Stack->Context
		sprintf_s(buffer, sizeof(buffer), "PVOID Context = 0x%IX", 
			logData->stack.Context);
		m_treeStack.InsertItem(buffer, hStack);
		
		m_treeStack.Expand(hStack, TVE_EXPAND);
		
		retVal = TRUE;
	}
	while(FALSE);

	return retVal;
}

/*
DESCRIPTION:

 Populates Urb Tree

ARGUMENTS:

  [IN] logData	- Points to LOG_DATA

RETURN:

  BOOL
*/
BOOL CInfo::PopulateUrbTree(PLOG_DATA logData)
{
	BOOL retVal = FALSE;
	TVINSERTSTRUCT tvInsert;
	CHAR buffer[MAX_PATH];
	PURB urb = NULL;

	HTREEITEM hUrb;

	do
	{
		if(NULL == logData)
		{
			TRACE("[PopulateUrbTree]logData is NULL");
			break;
		}

		// Calculate the (last valid addess within the logData) + 1

		m_addressLimit = PVOID((ULONG_PTR)logData + logData->logDataSize);

		// Get pointer to URB

		urb = (PURB)(&logData->urbHeader);

		// Delete current Irp Tree

		m_treeURB.DeleteAllItems();

		// Urb Root
		tvInsert.hParent = NULL;
		tvInsert.hInsertAfter = NULL;
		tvInsert.item.mask = TVIF_TEXT | TVIF_IMAGE;
		tvInsert.item.iImage = 0;
		tvInsert.item.pszText = _T("URB");

		hUrb = m_treeURB.InsertItem(&tvInsert);
		
		switch(logData->urbHeader.Function)
		{
		case URB_FUNCTION_SELECT_INTERFACE:
			{
				HTREEITEM hSelectInterface;

				hSelectInterface = m_treeURB.InsertItem(
					_T("struct _URB_SELECT_INTERFACE UrbSelectInterface"), 
					hUrb);

				// UrbSelectInterface->Hdr
				PopulateUrbHeader(hSelectInterface, &urb->UrbHeader);

				// UrbSelectInterface->ConfigurationHandle
				sprintf_s(buffer, sizeof(buffer), "USBD_CONFIGURATION_HANDLE ConfigurationHandle = 0x%IX", 
					urb->UrbSelectInterface.ConfigurationHandle);
				m_treeURB.InsertItem(buffer, hSelectInterface);

				// UrbSelectInterface->Interface
				PopulateUrbInterfaceInformation(hSelectInterface, 
					&urb->UrbSelectInterface.Interface);
		
				m_treeURB.Expand(hSelectInterface, TVE_EXPAND);
			}
			break;
		
		case URB_FUNCTION_SELECT_CONFIGURATION:
			{
				HTREEITEM hSelectConfiguration;

				hSelectConfiguration = m_treeURB.InsertItem(
					_T("struct _URB_SELECT_CONFIGURATION UrbSelectConfiguration"), 
					hUrb);
				
				// UrbSelectConfiguration->Hdr
				PopulateUrbHeader(hSelectConfiguration, &urb->UrbHeader);
	
				// UrbSelectConfiguration->ConfigurationDescriptor
				sprintf_s(buffer, sizeof(buffer), 
					"PUSB_CONFIGURATION_DESCRIPTOR ConfigurationDescriptor = 0x%IX", 
					urb->UrbSelectInterface.ConfigurationHandle);
				m_treeURB.InsertItem(buffer, hSelectConfiguration);

				// UrbSelectConfiguration->ConfigurationHandle
				sprintf_s(buffer, sizeof(buffer), 
					"USBD_CONFIGURATION_HANDLE ConfigurationHandle = 0x%IX", 
					urb->UrbSelectInterface.ConfigurationHandle);
				m_treeURB.InsertItem(buffer, hSelectConfiguration);
				
				// UrbSelectConfiguration->Interface
				PopulateUrbInterfaceInformation(hSelectConfiguration, 
					&urb->UrbSelectConfiguration.Interface);
		
				m_treeURB.Expand(hSelectConfiguration, TVE_EXPAND);
			}
			break;
		
		case URB_FUNCTION_RESET_PIPE :
		case URB_FUNCTION_ABORT_PIPE:

#ifdef _XP_DDK
	case URB_FUNCTION_SYNC_RESET_PIPE:
	case URB_FUNCTION_SYNC_CLEAR_STALL:
#endif
			{
				HTREEITEM hPipeRequest;

				hPipeRequest = m_treeURB.InsertItem(
					_T("struct _URB_PIPE_REQUEST UrbPipeRequest"), 
					hUrb);
				
				// UrbPipeRequest->Hdr
				PopulateUrbHeader(hPipeRequest, &urb->UrbHeader);
				
				// UrbPipeRequest->PipeHandle
				sprintf_s(buffer, sizeof(buffer), 
					"USBD_PIPE_HANDLE PipeHandle = 0x%IX", 
					urb->UrbPipeRequest.PipeHandle);
				m_treeURB.InsertItem(buffer, hPipeRequest);

				// UrbPipeRequest->Reserved
				sprintf_s(buffer, sizeof(buffer), 
					"ULONG Reserved = 0x%IX", 
					urb->UrbPipeRequest.Reserved);
				m_treeURB.InsertItem(buffer, hPipeRequest);
		
				m_treeURB.Expand(hPipeRequest, TVE_EXPAND);
			}
			break;
		
		case URB_FUNCTION_TAKE_FRAME_LENGTH_CONTROL:
		case URB_FUNCTION_RELEASE_FRAME_LENGTH_CONTROL:
			{
				HTREEITEM hFrameLenControl;

				hFrameLenControl = m_treeURB.InsertItem(
					_T("struct _URB_FRAME_LENGTH_CONTROL UrbFrameLengthControl"), 
					hUrb);
				
				// UrbFrameLengthControl->Hdr
				PopulateUrbHeader(hFrameLenControl, &urb->UrbHeader);
		
				m_treeURB.Expand(hFrameLenControl, TVE_EXPAND);
			}
			break;

		case URB_FUNCTION_GET_FRAME_LENGTH:
			{
				HTREEITEM hGetFrameLength;

				hGetFrameLength = m_treeURB.InsertItem(
					_T("struct _URB_GET_FRAME_LENGTH UrbGetFrameLength"), 
					hUrb);
				
				// UrbGetFrameLength->Hdr
				PopulateUrbHeader(hGetFrameLength, &urb->UrbHeader);
				
				// UrbGetFrameLength->FrameLength
				sprintf_s(buffer, sizeof(buffer), "ULONG FrameLength = 0x%IX", 
					urb->UrbGetFrameLength.FrameLength);
				m_treeURB.InsertItem(buffer, hGetFrameLength);
				
				// UrbGetFrameLength->FrameNumber
				sprintf_s(buffer, sizeof(buffer), "ULONG FrameNumber = 0x%IX", 
					urb->UrbGetFrameLength.FrameNumber);
				m_treeURB.InsertItem(buffer, hGetFrameLength);
		
				m_treeURB.Expand(hGetFrameLength, TVE_EXPAND);
			}
			break;

		case URB_FUNCTION_SET_FRAME_LENGTH:
			{
				HTREEITEM hSetFrameLength;

				hSetFrameLength = m_treeURB.InsertItem(
					_T("struct _URB_SET_FRAME_LENGTH UrbSetFrameLength"), 
					hUrb);
				
				// UrbSetFrameLength->Hdr
				PopulateUrbHeader(hSetFrameLength, &urb->UrbHeader);
				
				// UrbSetFrameLength->FrameLengthDelta
				sprintf_s(buffer, sizeof(buffer), "ULONG FrameLengthDelta = 0x%IX", 
					urb->UrbSetFrameLength.FrameLengthDelta);
				m_treeURB.InsertItem(buffer, hSetFrameLength);
		
				m_treeURB.Expand(hSetFrameLength, TVE_EXPAND);
			}
			break;

		case URB_FUNCTION_GET_CURRENT_FRAME_NUMBER:
			{
				HTREEITEM hGetCurrentFrameNumber;

				hGetCurrentFrameNumber = m_treeURB.InsertItem(
					_T("struct _URB_GET_CURRENT_FRAME_NUMBER UrbGetCurrentFrameNumber"), 
					hUrb);
				
				// UrbGetCurrentFrameNumber->Hdr
				PopulateUrbHeader(hGetCurrentFrameNumber, &urb->UrbHeader);
				
				// UrbGetCurrentFrameNumber->FrameNumber
				sprintf_s(buffer, sizeof(buffer), "ULONG FrameNumber = 0x%IX", 
					urb->UrbGetCurrentFrameNumber.FrameNumber);
				m_treeURB.InsertItem(buffer, hGetCurrentFrameNumber);
		
				m_treeURB.Expand(hGetCurrentFrameNumber, TVE_EXPAND);
			}
			break;

		case URB_FUNCTION_CONTROL_TRANSFER:
			{
				HTREEITEM hControlTransfer;

				hControlTransfer = m_treeURB.InsertItem(
					_T("struct _URB_CONTROL_TRANSFER UrbControlTransfer"), 
					hUrb);
				
				// UrbControlTransfer->Hdr
				PopulateUrbHeader(hControlTransfer, &urb->UrbHeader);
				
				// UrbControlTransfer->PipeHandle
				sprintf_s(buffer, sizeof(buffer), "USBD_PIPE_HANDLE PipeHandle = 0x%IX", 
					urb->UrbControlTransfer.PipeHandle);
				m_treeURB.InsertItem(buffer, hControlTransfer);

				// UrbControlTransfer->TransferFlags
				sprintf_s(buffer, sizeof(buffer), "ULONG TransferFlags = 0x%IX", 
					urb->UrbControlTransfer.TransferFlags);
				m_treeURB.InsertItem(buffer, hControlTransfer);

				// UrbControlTransfer->TransferBufferLength
				sprintf_s(buffer, sizeof(buffer), "ULONG TransferBufferLength = 0x%IX", 
					urb->UrbControlTransfer.TransferBufferLength);
				m_treeURB.InsertItem(buffer, hControlTransfer);

				// UrbControlTransfer->TransferBuffer
				sprintf_s(buffer, sizeof(buffer), "PVOID TransferBuffer = 0x%IX", 
					urb->UrbControlTransfer.TransferBuffer);
				m_treeURB.InsertItem(buffer, hControlTransfer);

				// UrbControlTransfer->TransferBufferMDL
				sprintf_s(buffer, sizeof(buffer), "PMDL TransferBufferMDL = 0x%IX", 
					urb->UrbControlTransfer.TransferBufferMDL);
				m_treeURB.InsertItem(buffer, hControlTransfer);

				// UrbControlTransfer->UrbLink
				sprintf_s(buffer, sizeof(buffer), "struct _URB *UrbLink = 0x%IX", 
					urb->UrbControlTransfer.UrbLink);
				m_treeURB.InsertItem(buffer, hControlTransfer);

				// UrbControlTransfer->hca
				PopulateUrbHCDArea(hControlTransfer, &urb->UrbControlTransfer.hca);

				// UrbControlTransfer->SetupPacket
				{
					HTREEITEM hSetupPackets;
	
					hSetupPackets = m_treeURB.InsertItem(
						_T("UCHAR SetupPacket[8]"), 
						hControlTransfer);
					
					// SetupPacket[i]
					for(int i = 0; i < 8; i++)
					{
						sprintf_s(buffer, sizeof(buffer), "[%d] = 0x%IX", 
							i, urb->UrbControlTransfer.SetupPacket[i]);
						m_treeURB.InsertItem(buffer, hSetupPackets);
					}
				}
		
				m_treeURB.Expand(hControlTransfer, TVE_EXPAND);
			}
			break;

		// Added in V2.0, July 30, 2007
		// For Vista compatability
		
		case URB_FUNCTION_CONTROL_TRANSFER_EX:
			{
				struct _URB_CONTROL_TRANSFER_EX *UrbControlTransferEx = \
					(struct _URB_CONTROL_TRANSFER_EX *)urb;

				HTREEITEM  hControlTransferEx = m_treeURB.InsertItem(
					_T("struct _URB_CONTROL_TRANSFER_EX UrbControlTransferEx"), 
					hUrb);
				
				// UrbControlTransferEx->Hdr
				PopulateUrbHeader(hControlTransferEx, &urb->UrbHeader);
				
				// UrbControlTransferEx->PipeHandle
				sprintf_s(buffer, sizeof(buffer), "USBD_PIPE_HANDLE PipeHandle = 0x%IX", 
					UrbControlTransferEx->PipeHandle);
				m_treeURB.InsertItem(buffer, hControlTransferEx);

				// UrbControlTransferEx->TransferFlags
				sprintf_s(buffer, sizeof(buffer), "ULONG TransferFlags = 0x%IX", 
					UrbControlTransferEx->TransferFlags);
				m_treeURB.InsertItem(buffer, hControlTransferEx);

				// UrbControlTransferEx->TransferBufferLength
				sprintf_s(buffer, sizeof(buffer), "ULONG TransferBufferLength = 0x%IX", 
					UrbControlTransferEx->TransferBufferLength);
				m_treeURB.InsertItem(buffer, hControlTransferEx);

				// UrbControlTransferEx->TransferBuffer
				sprintf_s(buffer, sizeof(buffer), "PVOID TransferBuffer = 0x%IX", 
					UrbControlTransferEx->TransferBuffer);
				m_treeURB.InsertItem(buffer, hControlTransferEx);

				// UrbControlTransferEx->TransferBufferMDL
				sprintf_s(buffer, sizeof(buffer), "PMDL TransferBufferMDL = 0x%IX", 
					UrbControlTransferEx->TransferBufferMDL);
				m_treeURB.InsertItem(buffer, hControlTransferEx);

				// UrbControlTransferEx->Timeout
				sprintf_s(buffer, sizeof(buffer), "ULONG Timeout = 0x%IX", 
					UrbControlTransferEx->Timeout);
				m_treeURB.InsertItem(buffer, hControlTransferEx);

				// UrbControlTransferEx->hca
				PopulateUrbHCDArea(hControlTransferEx, &UrbControlTransferEx->hca);

				// UrbControlTransferEx->SetupPacket
				{
					HTREEITEM hSetupPackets;
	
					hSetupPackets = m_treeURB.InsertItem(
						_T("UCHAR SetupPacket[8]"), 
						hControlTransferEx);
					
					// SetupPacket[i]
					for(int i = 0; i < 8; i++)
					{
						sprintf_s(buffer, sizeof(buffer), "[%d] = 0x%IX", 
							i, UrbControlTransferEx->SetupPacket[i]);
						m_treeURB.InsertItem(buffer, hSetupPackets);
					}
				}
		
				m_treeURB.Expand(hControlTransferEx, TVE_EXPAND);
			}
			break;

		// Added in V2.0.1 on Oct 17, 2007

		case URB_FUNCTION_GET_PIPE_IO_POLICY:
		case URB_FUNCTION_SET_PIPE_IO_POLICY:
			{
				struct _URB_PIPE_IO_POLICY *UrbPipeIoPolicy = \
					(struct _URB_PIPE_IO_POLICY *)urb;

				HTREEITEM  hPipeIoPolicy = m_treeURB.InsertItem(
					_T("struct _URB_PIPE_IO_POLICY UrbPipeIoPolicy"), 
					hUrb);
				
				// UrbPipeIoPolicy->Hdr
				PopulateUrbHeader(hPipeIoPolicy, &urb->UrbHeader);
				
				// UrbPipeIoPolicy->PipeHandle
				sprintf_s(buffer, sizeof(buffer), "USBD_PIPE_HANDLE PipeHandle = 0x%IX", 
					UrbPipeIoPolicy->PipeHandle);
				m_treeURB.InsertItem(buffer, hPipeIoPolicy);

				// UrbPipeIoPolicy->UsbIoParamters
				{
					HTREEITEM hIoParameters;

					hIoParameters = m_treeURB.InsertItem(
						_T("USB_IO_PARAMETERS UsbIoParamter"), 
						hPipeIoPolicy);

					// UrbPipeIoPolicy->UsbIoParamters.UsbIoPriority
					sprintf_s(buffer, sizeof(buffer), "USB_IO_PRIORITY UsbIoPriority = 0x%IX", 
						UrbPipeIoPolicy->UsbIoParamters.UsbIoPriority);
					m_treeURB.InsertItem(buffer, hIoParameters);

					// UrbPipeIoPolicy->UsbIoParamters.UsbMaxPendingIrps
					sprintf_s(buffer, sizeof(buffer), "ULONG UsbMaxPendingIrps = 0x%IX", 
						UrbPipeIoPolicy->UsbIoParamters.UsbMaxPendingIrps);
					m_treeURB.InsertItem(buffer, hIoParameters);

					// UrbPipeIoPolicy->UsbIoParamters.UsbMaxControllerTransfer
					sprintf_s(buffer, sizeof(buffer), "ULONG UsbMaxControllerTransfer = 0x%IX", 
						UrbPipeIoPolicy->UsbIoParamters.UsbMaxControllerTransfer);
					m_treeURB.InsertItem(buffer, hIoParameters);
				}

				m_treeURB.Expand(hPipeIoPolicy, TVE_EXPAND);
			}
			break;

		case URB_FUNCTION_BULK_OR_INTERRUPT_TRANSFER:
			{
				HTREEITEM hBulkOrInterruptTransfer;

				hBulkOrInterruptTransfer = m_treeURB.InsertItem(
					_T("struct _URB_BULK_OR_INTERRUPT_TRANSFER UrbBulkOrInterruptTransfer"), 
					hUrb);
				
				// UrbBulkOrInterruptTransfer->Hdr
				PopulateUrbHeader(hBulkOrInterruptTransfer, &urb->UrbHeader);
				
				// UrbBulkOrInterruptTransfer->PipeHandle
				sprintf_s(buffer, sizeof(buffer), "USBD_PIPE_HANDLE PipeHandle = 0x%IX", 
					urb->UrbBulkOrInterruptTransfer.PipeHandle);
				m_treeURB.InsertItem(buffer, hBulkOrInterruptTransfer);

				// UrbBulkOrInterruptTransfer->TransferFlags
				sprintf_s(buffer, sizeof(buffer), "ULONG TransferFlags = 0x%IX", 
					urb->UrbBulkOrInterruptTransfer.TransferFlags);
				m_treeURB.InsertItem(buffer, hBulkOrInterruptTransfer);

				// UrbBulkOrInterruptTransfer->TransferBufferLength
				sprintf_s(buffer, sizeof(buffer), "ULONG TransferBufferLength = 0x%IX", 
					urb->UrbBulkOrInterruptTransfer.TransferBufferLength);
				m_treeURB.InsertItem(buffer, hBulkOrInterruptTransfer);

				// UrbBulkOrInterruptTransfer->TransferBuffer
				sprintf_s(buffer, sizeof(buffer), "PVOID TransferBuffer = 0x%IX", 
					urb->UrbBulkOrInterruptTransfer.TransferBuffer);
				m_treeURB.InsertItem(buffer, hBulkOrInterruptTransfer);

				// UrbBulkOrInterruptTransfer->TransferBufferMDL
				sprintf_s(buffer, sizeof(buffer), "PMDL TransferBufferMDL = 0x%IX", 
					urb->UrbBulkOrInterruptTransfer.TransferBufferMDL);
				m_treeURB.InsertItem(buffer, hBulkOrInterruptTransfer);

				// UrbBulkOrInterruptTransfer->UrbLink
				sprintf_s(buffer, sizeof(buffer), "struct _URB *UrbLink = 0x%IX", 
					urb->UrbBulkOrInterruptTransfer.UrbLink);
				m_treeURB.InsertItem(buffer, hBulkOrInterruptTransfer);

				// UrbBulkOrInterruptTransfer->hca
				PopulateUrbHCDArea(hBulkOrInterruptTransfer, 
					&urb->UrbBulkOrInterruptTransfer.hca);
		
				m_treeURB.Expand(hBulkOrInterruptTransfer, TVE_EXPAND);
			}
			break;

		case URB_FUNCTION_ISOCH_TRANSFER:
			{
				HTREEITEM hIsochronousTransfer;

				hIsochronousTransfer = m_treeURB.InsertItem(
					_T("struct _URB_ISOCH_TRANSFER UrbIsochronousTransfer"), 
					hUrb);
				
				// UrbIsochronousTransfer->Hdr
				PopulateUrbHeader(hIsochronousTransfer, &urb->UrbHeader);
				
				// UrbIsochronousTransfer->PipeHandle
				sprintf_s(buffer, sizeof(buffer), "USBD_PIPE_HANDLE PipeHandle = 0x%IX", 
					urb->UrbIsochronousTransfer.PipeHandle);
				m_treeURB.InsertItem(buffer, hIsochronousTransfer);

				// UrbIsochronousTransfer->TransferFlags
				sprintf_s(buffer, sizeof(buffer), "ULONG TransferFlags = 0x%IX", 
					urb->UrbIsochronousTransfer.TransferFlags);
				m_treeURB.InsertItem(buffer, hIsochronousTransfer);

				// UrbIsochronousTransfer->TransferBufferLength
				sprintf_s(buffer, sizeof(buffer), "ULONG TransferBufferLength = 0x%IX", 
					urb->UrbIsochronousTransfer.TransferBufferLength);
				m_treeURB.InsertItem(buffer, hIsochronousTransfer);

				// UrbIsochronousTransfer->TransferBuffer
				sprintf_s(buffer, sizeof(buffer), "PVOID TransferBuffer = 0x%IX", 
					urb->UrbIsochronousTransfer.TransferBuffer);
				m_treeURB.InsertItem(buffer, hIsochronousTransfer);

				// UrbIsochronousTransfer->TransferBufferMDL
				sprintf_s(buffer, sizeof(buffer), "PMDL TransferBufferMDL = 0x%IX", 
					urb->UrbIsochronousTransfer.TransferBufferMDL);
				m_treeURB.InsertItem(buffer, hIsochronousTransfer);

				// UrbIsochronousTransfer->UrbLink
				sprintf_s(buffer, sizeof(buffer), "struct _URB *UrbLink = 0x%IX", 
					urb->UrbIsochronousTransfer.UrbLink);
				m_treeURB.InsertItem(buffer, hIsochronousTransfer);

				// UrbIsochronousTransfer->hca
				PopulateUrbHCDArea(hIsochronousTransfer, 
					&urb->UrbIsochronousTransfer.hca);

				// UrbIsochronousTransfer->StartFrame
				sprintf_s(buffer, sizeof(buffer), "ULONG StartFrame = 0x%IX", 
					urb->UrbIsochronousTransfer.StartFrame);
				m_treeURB.InsertItem(buffer, hIsochronousTransfer);

				// UrbIsochronousTransfer->NumberOfPackets
				sprintf_s(buffer, sizeof(buffer), "ULONG NumberOfPackets = 0x%IX", 
					urb->UrbIsochronousTransfer.NumberOfPackets);
				m_treeURB.InsertItem(buffer, hIsochronousTransfer);

				// UrbIsochronousTransfer->ErrorCount
				sprintf_s(buffer, sizeof(buffer), "ULONG ErrorCount = 0x%IX", 
					urb->UrbIsochronousTransfer.ErrorCount);
				m_treeURB.InsertItem(buffer, hIsochronousTransfer);

				//UrbIsochronousTransfer->IsoPacket[]
				{
					int numPackets = urb->UrbIsochronousTransfer.NumberOfPackets;
					HTREEITEM hIsoPackets;

					hIsoPackets = m_treeURB.InsertItem(
					_T("USBD_ISO_PACKET_DESCRIPTOR IsoPacket[]"), 
					hIsochronousTransfer);

					for(int i = 0; i < numPackets; i++)
					{
						HTREEITEM hIsoPacket;

						// Check validity of IsoPacket

						if(m_addressLimit && 
							(&urb->UrbIsochronousTransfer.IsoPacket[i+1] >
							m_addressLimit)
						  )
						{
							break;
						}

						// IsoPacket[i]
						sprintf_s(buffer, sizeof(buffer), "[%d]", i);
						hIsoPacket = m_treeURB.InsertItem(buffer, hIsoPackets);

						PopulateUrbIsoPacket(hIsoPacket, 
							&urb->UrbIsochronousTransfer.IsoPacket[i]);
					}
				}

		
				m_treeURB.Expand(hIsochronousTransfer, TVE_EXPAND);
			}
			break;

		case URB_FUNCTION_GET_DESCRIPTOR_FROM_DEVICE:
		case URB_FUNCTION_GET_DESCRIPTOR_FROM_ENDPOINT:
		case URB_FUNCTION_GET_DESCRIPTOR_FROM_INTERFACE:
		case URB_FUNCTION_SET_DESCRIPTOR_TO_DEVICE:
		case URB_FUNCTION_SET_DESCRIPTOR_TO_ENDPOINT:
		case URB_FUNCTION_SET_DESCRIPTOR_TO_INTERFACE:
			{
				HTREEITEM hControlDescRequest;

				hControlDescRequest = m_treeURB.InsertItem(
					_T("struct _URB_CONTROL_DESCRIPTOR_REQUEST UrbControlDescriptorRequest"), 
					hUrb);
				
				// UrbControlDescriptorRequest->Hdr
				PopulateUrbHeader(hControlDescRequest, &urb->UrbHeader);
				
				// UrbControlDescriptorRequest->Reserved
				sprintf_s(buffer, sizeof(buffer), "PVOID Reserved = 0x%IX", 
					urb->UrbControlDescriptorRequest.Reserved);
				m_treeURB.InsertItem(buffer, hControlDescRequest);
				
				// UrbControlDescriptorRequest->Reserved0
				sprintf_s(buffer, sizeof(buffer), "ULONG Reserved0 = 0x%IX", 
					urb->UrbControlDescriptorRequest.Reserved0);
				m_treeURB.InsertItem(buffer, hControlDescRequest);
				
				// UrbControlDescriptorRequest->TransferBufferLength
				sprintf_s(buffer, sizeof(buffer), "ULONG TransferBufferLength = 0x%IX", 
					urb->UrbControlDescriptorRequest.TransferBufferLength);
				m_treeURB.InsertItem(buffer, hControlDescRequest);
				
				// UrbControlDescriptorRequest->TransferBuffer
				sprintf_s(buffer, sizeof(buffer), "PVOID TransferBuffer = 0x%IX", 
					urb->UrbControlDescriptorRequest.TransferBuffer);
				m_treeURB.InsertItem(buffer, hControlDescRequest);
				
				// UrbControlDescriptorRequest->UrbLink
				sprintf_s(buffer, sizeof(buffer), "struct _URB *UrbLink = 0x%IX", 
					urb->UrbControlDescriptorRequest.UrbLink);
				m_treeURB.InsertItem(buffer, hControlDescRequest);
				
				// UrbControlDescriptorRequest->hca
				PopulateUrbHCDArea(hControlDescRequest, 
					&urb->UrbControlDescriptorRequest.hca);
				
				// UrbControlDescriptorRequest->Reserved1
				sprintf_s(buffer, sizeof(buffer), "USHORT Reserved1 = 0x%IX", 
					urb->UrbControlDescriptorRequest.Reserved1);
				m_treeURB.InsertItem(buffer, hControlDescRequest);
				
				// UrbControlDescriptorRequest->Index
				sprintf_s(buffer, sizeof(buffer), "UCHAR Index = 0x%IX", 
					urb->UrbControlDescriptorRequest.Index);
				m_treeURB.InsertItem(buffer, hControlDescRequest);
				
				// UrbControlDescriptorRequest->DescriptorType
				sprintf_s(buffer, sizeof(buffer), "UCHAR DescriptorType = 0x%IX", 
					urb->UrbControlDescriptorRequest.DescriptorType);
				m_treeURB.InsertItem(buffer, hControlDescRequest);
				
				// UrbControlDescriptorRequest->LanguageId
				sprintf_s(buffer, sizeof(buffer), "USHORT LanguageId = 0x%IX", 
					urb->UrbControlDescriptorRequest.LanguageId);
				m_treeURB.InsertItem(buffer, hControlDescRequest);
				
				// UrbControlDescriptorRequest->Reserved2
				sprintf_s(buffer, sizeof(buffer), "USHORT Reserved2 = 0x%IX", 
					urb->UrbControlDescriptorRequest.Reserved2);
				m_treeURB.InsertItem(buffer, hControlDescRequest);
		
				m_treeURB.Expand(hControlDescRequest, TVE_EXPAND);
			}
			break;

		case URB_FUNCTION_GET_STATUS_FROM_DEVICE:
		case URB_FUNCTION_GET_STATUS_FROM_INTERFACE:
		case URB_FUNCTION_GET_STATUS_FROM_ENDPOINT:
		case URB_FUNCTION_GET_STATUS_FROM_OTHER:
			{
				HTREEITEM hControlGetStatusRequest;

				hControlGetStatusRequest = m_treeURB.InsertItem(
					_T("struct _URB_CONTROL_GET_STATUS_REQUEST UrbControlGetStatusRequest"), 
					hUrb);
				
				// UrbControlGetStatusRequest->Hdr
				PopulateUrbHeader(hControlGetStatusRequest, &urb->UrbHeader);
				
				// UrbControlGetStatusRequest->Reserved
				sprintf_s(buffer, sizeof(buffer), "PVOID Reserved = 0x%IX", 
					urb->UrbControlGetStatusRequest.Reserved);
				m_treeURB.InsertItem(buffer, hControlGetStatusRequest);
				
				// UrbControlGetStatusRequest->Reserved0
				sprintf_s(buffer, sizeof(buffer), "ULONG Reserved0 = 0x%IX", 
					urb->UrbControlGetStatusRequest.Reserved0);
				m_treeURB.InsertItem(buffer, hControlGetStatusRequest);
				
				// UrbControlGetStatusRequest->TransferBufferLength
				sprintf_s(buffer, sizeof(buffer), "ULONG TransferBufferLength = 0x%IX", 
					urb->UrbControlGetStatusRequest.TransferBufferLength);
				m_treeURB.InsertItem(buffer, hControlGetStatusRequest);
				
				// UrbControlGetStatusRequest->TransferBuffer
				sprintf_s(buffer, sizeof(buffer), "PVOID TransferBuffer = 0x%IX", 
					urb->UrbControlGetStatusRequest.TransferBuffer);
				m_treeURB.InsertItem(buffer, hControlGetStatusRequest);
				
				// UrbControlGetStatusRequest->TransferBufferMDL
				sprintf_s(buffer, sizeof(buffer), "PMDL TransferBufferMDL = 0x%IX", 
					urb->UrbControlGetStatusRequest.TransferBufferMDL);
				m_treeURB.InsertItem(buffer, hControlGetStatusRequest);
				
				// UrbControlGetStatusRequest->UrbLink
				sprintf_s(buffer, sizeof(buffer), "struct _URB *UrbLink = 0x%IX", 
					urb->UrbControlGetStatusRequest.UrbLink);
				m_treeURB.InsertItem(buffer, hControlGetStatusRequest);
				
				// UrbControlGetStatusRequest->hca
				PopulateUrbHCDArea(hControlGetStatusRequest, 
					&urb->UrbControlGetStatusRequest.hca);

				// UrbControlGetStatusRequest->Reserved1[4]
				{
					HTREEITEM hReserved1;

					hReserved1 = m_treeURB.InsertItem(
					_T("UCHAR Reserved1[4]"), 
					hControlGetStatusRequest);

					for(int i = 0; i < 4; i++)
					{
						// UrbControlGetStatusRequest->Reserved1[i]
						sprintf_s(buffer, sizeof(buffer), "[%d] = 0x%IX", 
							i, urb->UrbControlGetStatusRequest.Reserved1[i]);
						m_treeURB.InsertItem(buffer, hReserved1);
					}
				}
				
				// UrbControlGetStatusRequest->Index
				sprintf_s(buffer, sizeof(buffer), "USHORT Index = 0x%IX", 
					urb->UrbControlGetStatusRequest.Index);
				m_treeURB.InsertItem(buffer, hControlGetStatusRequest);
				
				// UrbControlGetStatusRequest->Reserved2
				sprintf_s(buffer, sizeof(buffer), "USHORT Reserved2 = 0x%IX", 
					urb->UrbControlGetStatusRequest.Reserved2);
				m_treeURB.InsertItem(buffer, hControlGetStatusRequest);
		
				m_treeURB.Expand(hControlGetStatusRequest, TVE_EXPAND);
			}
			break;


		case URB_FUNCTION_SET_FEATURE_TO_DEVICE:
		case URB_FUNCTION_SET_FEATURE_TO_INTERFACE:
		case URB_FUNCTION_SET_FEATURE_TO_ENDPOINT:
		case URB_FUNCTION_SET_FEATURE_TO_OTHER:
		case URB_FUNCTION_CLEAR_FEATURE_TO_DEVICE:
		case URB_FUNCTION_CLEAR_FEATURE_TO_INTERFACE:
		case URB_FUNCTION_CLEAR_FEATURE_TO_ENDPOINT:
		case URB_FUNCTION_CLEAR_FEATURE_TO_OTHER:
			{
				HTREEITEM hControlFeatureRequest;

				hControlFeatureRequest = m_treeURB.InsertItem(
					_T("struct _URB_CONTROL_FEATURE_REQUEST UrbControlFeatureRequest"), 
					hUrb);
				
				// UrbControlFeatureRequest->Hdr
				PopulateUrbHeader(hControlFeatureRequest, &urb->UrbHeader);
				
				// UrbControlFeatureRequest->Reserved
				sprintf_s(buffer, sizeof(buffer), "PVOID Reserved = 0x%IX", 
					urb->UrbControlFeatureRequest.Reserved);
				m_treeURB.InsertItem(buffer, hControlFeatureRequest);
				
				// UrbControlFeatureRequest->Reserved2
				sprintf_s(buffer, sizeof(buffer), "ULONG Reserved2 = 0x%IX", 
					urb->UrbControlFeatureRequest.Reserved2);
				m_treeURB.InsertItem(buffer, hControlFeatureRequest);
				
				// UrbControlFeatureRequest->Reserved3
				sprintf_s(buffer, sizeof(buffer), "ULONG Reserved3 = 0x%IX", 
					urb->UrbControlFeatureRequest.Reserved3);
				m_treeURB.InsertItem(buffer, hControlFeatureRequest);
				
				// UrbControlFeatureRequest->Reserved4
				sprintf_s(buffer, sizeof(buffer), "PVOID Reserved4 = 0x%IX", 
					urb->UrbControlFeatureRequest.Reserved4);
				m_treeURB.InsertItem(buffer, hControlFeatureRequest);
				
				// UrbControlFeatureRequest->Reserved5
				sprintf_s(buffer, sizeof(buffer), "PMDL Reserved5 = 0x%IX", 
					urb->UrbControlFeatureRequest.Reserved5);
				m_treeURB.InsertItem(buffer, hControlFeatureRequest);
				
				// UrbControlFeatureRequest->UrbLink
				sprintf_s(buffer, sizeof(buffer), "struct _URB *UrbLink = 0x%IX", 
					urb->UrbControlFeatureRequest.UrbLink);
				m_treeURB.InsertItem(buffer, hControlFeatureRequest);
				
				// UrbControlFeatureRequest->hca
				PopulateUrbHCDArea(hControlFeatureRequest, 
					&urb->UrbControlFeatureRequest.hca);
				
				// UrbControlFeatureRequest->Reserved0
				sprintf_s(buffer, sizeof(buffer), "USHORT Reserved0 = 0x%IX", 
					urb->UrbControlFeatureRequest.Reserved0);
				m_treeURB.InsertItem(buffer, hControlFeatureRequest);
				
				// UrbControlFeatureRequest->FeatureSelector
				sprintf_s(buffer, sizeof(buffer), "USHORT FeatureSelector = 0x%IX", 
					urb->UrbControlFeatureRequest.FeatureSelector);
				m_treeURB.InsertItem(buffer, hControlFeatureRequest);
				
				// UrbControlFeatureRequest->Index
				sprintf_s(buffer, sizeof(buffer), "USHORT Index = 0x%IX", 
					urb->UrbControlFeatureRequest.Index);
				m_treeURB.InsertItem(buffer, hControlFeatureRequest);
				
				// UrbControlFeatureRequest->Reserved1
				sprintf_s(buffer, sizeof(buffer), "USHORT Reserved1 = 0x%IX", 
					urb->UrbControlFeatureRequest.Reserved1);
				m_treeURB.InsertItem(buffer, hControlFeatureRequest);
		
				m_treeURB.Expand(hControlFeatureRequest, TVE_EXPAND);
			}
			break;
		
		case URB_FUNCTION_VENDOR_DEVICE:
		case URB_FUNCTION_VENDOR_INTERFACE:
		case URB_FUNCTION_VENDOR_ENDPOINT:
		case URB_FUNCTION_VENDOR_OTHER:
		case URB_FUNCTION_CLASS_DEVICE:
		case URB_FUNCTION_CLASS_INTERFACE:
		case URB_FUNCTION_CLASS_ENDPOINT:
		case URB_FUNCTION_CLASS_OTHER:
			{
				HTREEITEM hControlVendorClassRequest;

				hControlVendorClassRequest = m_treeURB.InsertItem(
					_T("struct _URB_CONTROL_GET_STATUS_REQUEST UrbControlVendorClassRequest"), 
					hUrb);
				
				// UrbControlVendorClassRequest->Hdr
				PopulateUrbHeader(hControlVendorClassRequest, &urb->UrbHeader);
				
				// UrbControlVendorClassRequest->Reserved
				sprintf_s(buffer, sizeof(buffer), "PVOID Reserved = 0x%IX", 
					urb->UrbControlVendorClassRequest.Reserved);
				m_treeURB.InsertItem(buffer, hControlVendorClassRequest);
				
				// UrbControlVendorClassRequest->TransferFlags
				sprintf_s(buffer, sizeof(buffer), "ULONG TransferFlags = 0x%IX", 
					urb->UrbControlVendorClassRequest.TransferFlags);
				m_treeURB.InsertItem(buffer, hControlVendorClassRequest);
				
				// UrbControlVendorClassRequest->TransferBufferLength
				sprintf_s(buffer, sizeof(buffer), "ULONG TransferBufferLength = 0x%IX", 
					urb->UrbControlVendorClassRequest.TransferBufferLength);
				m_treeURB.InsertItem(buffer, hControlVendorClassRequest);
				
				// UrbControlVendorClassRequest->TransferBuffer
				sprintf_s(buffer, sizeof(buffer), "PVOID TransferBuffer = 0x%IX", 
					urb->UrbControlVendorClassRequest.TransferBuffer);
				m_treeURB.InsertItem(buffer, hControlVendorClassRequest);
				
				// UrbControlVendorClassRequest->TransferBufferMDL
				sprintf_s(buffer, sizeof(buffer), "PMDL TransferBufferMDL = 0x%IX", 
					urb->UrbControlVendorClassRequest.TransferBufferMDL);
				m_treeURB.InsertItem(buffer, hControlVendorClassRequest);
				
				// UrbControlVendorClassRequest->UrbLink
				sprintf_s(buffer, sizeof(buffer), "struct _URB *UrbLink = 0x%IX", 
					urb->UrbControlVendorClassRequest.UrbLink);
				m_treeURB.InsertItem(buffer, hControlVendorClassRequest);
				
				// UrbControlVendorClassRequest->hca
				PopulateUrbHCDArea(hControlVendorClassRequest, 
					&urb->UrbControlVendorClassRequest.hca);
				
				// UrbControlVendorClassRequest->RequestTypeReservedBits
				sprintf_s(buffer, sizeof(buffer), "UCHAR RequestTypeReservedBits = 0x%IX", 
					urb->UrbControlVendorClassRequest.RequestTypeReservedBits);
				m_treeURB.InsertItem(buffer, hControlVendorClassRequest);
				
				// UrbControlVendorClassRequest->Request
				sprintf_s(buffer, sizeof(buffer), "UCHAR Request = 0x%IX", 
					urb->UrbControlVendorClassRequest.Request);
				m_treeURB.InsertItem(buffer, hControlVendorClassRequest);
				
				// UrbControlVendorClassRequest->Value
				sprintf_s(buffer, sizeof(buffer), "USHORT Value = 0x%IX", 
					urb->UrbControlVendorClassRequest.Value);
				m_treeURB.InsertItem(buffer, hControlVendorClassRequest);
				
				// UrbControlVendorClassRequest->Index
				sprintf_s(buffer, sizeof(buffer), "USHORT Index = 0x%IX", 
					urb->UrbControlVendorClassRequest.Index);
				m_treeURB.InsertItem(buffer, hControlVendorClassRequest);
				
				// UrbControlVendorClassRequest->Reserved1
				sprintf_s(buffer, sizeof(buffer), "USHORT Reserved1 = 0x%IX", 
					urb->UrbControlVendorClassRequest.Reserved1);
				m_treeURB.InsertItem(buffer, hControlVendorClassRequest);
		
				m_treeURB.Expand(hControlVendorClassRequest, TVE_EXPAND);
			}
			break;

		case URB_FUNCTION_GET_INTERFACE:
			{
				HTREEITEM hControlGetInterfaceRequest;

				hControlGetInterfaceRequest = m_treeURB.InsertItem(
					_T("struct _URB_CONTROL_GET_INTERFACE_REQUEST UrbControlGetInterfaceRequest"), 
					hUrb);
				
				// UrbControlGetInterfaceRequest->Hdr
				PopulateUrbHeader(hControlGetInterfaceRequest, &urb->UrbHeader);
				
				// UrbControlGetInterfaceRequest->Reserved
				sprintf_s(buffer, sizeof(buffer), "PVOID Reserved = 0x%IX", 
					urb->UrbControlGetInterfaceRequest.Reserved);
				m_treeURB.InsertItem(buffer, hControlGetInterfaceRequest);
				
				// UrbControlGetInterfaceRequest->Reserved0
				sprintf_s(buffer, sizeof(buffer), "ULONG Reserved0 = 0x%IX", 
					urb->UrbControlGetInterfaceRequest.Reserved0);
				m_treeURB.InsertItem(buffer, hControlGetInterfaceRequest);
				
				// UrbControlGetInterfaceRequest->TransferBufferLength
				sprintf_s(buffer, sizeof(buffer), "ULONG TransferBufferLength = 0x%IX", 
					urb->UrbControlGetInterfaceRequest.TransferBufferLength);
				m_treeURB.InsertItem(buffer, hControlGetInterfaceRequest);
				
				// UrbControlGetInterfaceRequest->TransferBuffer
				sprintf_s(buffer, sizeof(buffer), "PVOID TransferBuffer = 0x%IX", 
					urb->UrbControlGetInterfaceRequest.TransferBuffer);
				m_treeURB.InsertItem(buffer, hControlGetInterfaceRequest);
				
				// UrbControlGetInterfaceRequest->TransferBufferMDL
				sprintf_s(buffer, sizeof(buffer), "PMDL TransferBufferMDL = 0x%IX", 
					urb->UrbControlGetInterfaceRequest.TransferBufferMDL);
				m_treeURB.InsertItem(buffer, hControlGetInterfaceRequest);
				
				// UrbControlGetInterfaceRequest->UrbLink
				sprintf_s(buffer, sizeof(buffer), "struct _URB *UrbLink = 0x%IX", 
					urb->UrbControlGetInterfaceRequest.UrbLink);
				m_treeURB.InsertItem(buffer, hControlGetInterfaceRequest);
				
				// UrbControlGetInterfaceRequest->hca
				PopulateUrbHCDArea(hControlGetInterfaceRequest, 
					&urb->UrbControlGetInterfaceRequest.hca);

				// UrbControlGetInterfaceRequest->Reserved1[4]
				{
					HTREEITEM hReserved1;

					hReserved1 = m_treeURB.InsertItem(
					_T("UCHAR Reserved1[4]"), 
					hControlGetInterfaceRequest);

					for(int i = 0; i < 4; i++)
					{
						// UrbControlGetInterfaceRequest->Reserved1[i]
						sprintf_s(buffer, sizeof(buffer), "[%d] = 0x%IX", 
							i, urb->UrbControlGetInterfaceRequest.Reserved1[i]);
						m_treeURB.InsertItem(buffer, hReserved1);
					}
				}

				// UrbControlGetInterfaceRequest->Interface
				sprintf_s(buffer, sizeof(buffer), "USHORT Interface = 0x%IX", 
					urb->UrbControlGetInterfaceRequest.Interface);
				m_treeURB.InsertItem(buffer, hControlGetInterfaceRequest);
				
				// UrbControlGetInterfaceRequest->Reserved2
				sprintf_s(buffer, sizeof(buffer), "USHORT Reserved2 = 0x%IX", 
					urb->UrbControlGetInterfaceRequest.Reserved2);
				m_treeURB.InsertItem(buffer, hControlGetInterfaceRequest);
		
				m_treeURB.Expand(hControlGetInterfaceRequest, TVE_EXPAND);
			}
			break;

		case URB_FUNCTION_GET_CONFIGURATION:
			{
				HTREEITEM hControlGetConfigurationRequest;

				hControlGetConfigurationRequest = m_treeURB.InsertItem(
					_T("struct _URB_CONTROL_GET_CONFIGURATION_REQUEST UrbControlGetConfigurationRequest"), 
					hUrb);
				
				// UrbControlGetConfigurationRequest->Hdr
				PopulateUrbHeader(hControlGetConfigurationRequest, &urb->UrbHeader);
				
				// UrbControlGetConfigurationRequest->Reserved
				sprintf_s(buffer, sizeof(buffer), "PVOID Reserved = 0x%IX", 
					urb->UrbControlGetConfigurationRequest.Reserved);
				m_treeURB.InsertItem(buffer, hControlGetConfigurationRequest);
				
				// UrbControlGetConfigurationRequest->Reserved0
				sprintf_s(buffer, sizeof(buffer), "ULONG Reserved0 = 0x%IX", 
					urb->UrbControlGetConfigurationRequest.Reserved0);
				m_treeURB.InsertItem(buffer, hControlGetConfigurationRequest);
				
				// UrbControlGetConfigurationRequest->TransferBufferLength
				sprintf_s(buffer, sizeof(buffer), "ULONG TransferBufferLength = 0x%IX", 
					urb->UrbControlGetConfigurationRequest.TransferBufferLength);
				m_treeURB.InsertItem(buffer, hControlGetConfigurationRequest);
				
				// UrbControlGetConfigurationRequest->TransferBuffer
				sprintf_s(buffer, sizeof(buffer), "PVOID TransferBuffer = 0x%IX", 
					urb->UrbControlGetConfigurationRequest.TransferBuffer);
				m_treeURB.InsertItem(buffer, hControlGetConfigurationRequest);
				
				// UrbControlGetConfigurationRequest->TransferBufferMDL
				sprintf_s(buffer, sizeof(buffer), "PMDL TransferBufferMDL = 0x%IX", 
					urb->UrbControlGetConfigurationRequest.TransferBufferMDL);
				m_treeURB.InsertItem(buffer, hControlGetConfigurationRequest);
				
				// UrbControlGetConfigurationRequest->UrbLink
				sprintf_s(buffer, sizeof(buffer), "struct _URB *UrbLink = 0x%IX", 
					urb->UrbControlGetConfigurationRequest.UrbLink);
				m_treeURB.InsertItem(buffer, hControlGetConfigurationRequest);
				
				// UrbControlGetConfigurationRequest->hca
				PopulateUrbHCDArea(hControlGetConfigurationRequest, 
					&urb->UrbControlGetConfigurationRequest.hca);

				// UrbControlGetConfigurationRequest->Reserved1[8]
				{
					HTREEITEM hReserved1;

					hReserved1 = m_treeURB.InsertItem(
					_T("UCHAR Reserved1[8]"), 
					hControlGetConfigurationRequest);

					for(int i = 0; i < 8; i++)
					{
						// UrbControlGetConfigurationRequest->Reserved1[i]
						sprintf_s(buffer, sizeof(buffer), "[%d] = 0x%IX", 
							i, urb->UrbControlGetConfigurationRequest.Reserved1[i]);
						m_treeURB.InsertItem(buffer, hReserved1);
					}
				}
		
				m_treeURB.Expand(hControlGetConfigurationRequest, TVE_EXPAND);
			}
			break;

		// Added in V2.6, Feb 2011

		case URB_FUNCTION_GET_MS_FEATURE_DESCRIPTOR:
			{
				HTREEITEM hControlGetMSFeatureDescriptor;

				hControlGetMSFeatureDescriptor = m_treeURB.InsertItem(
					_T("struct _URB_OS_FEATURE_DESCRIPTOR_REQUEST UrbControlGetConfigurationRequest"), 
					hUrb);
				
				// UrbOSFeatureDescriptorRequest->Hdr
				PopulateUrbHeader(hControlGetMSFeatureDescriptor, &urb->UrbHeader);
								
				// UrbOSFeatureDescriptorRequest->TransferBufferLength
				sprintf_s(buffer, sizeof(buffer), "ULONG TransferBufferLength = 0x%IX", 
					urb->UrbOSFeatureDescriptorRequest.TransferBufferLength);
				m_treeURB.InsertItem(buffer, hControlGetMSFeatureDescriptor);
				
				// UrbOSFeatureDescriptorRequest->TransferBuffer
				sprintf_s(buffer, sizeof(buffer), "PVOID TransferBuffer = 0x%IX", 
					urb->UrbOSFeatureDescriptorRequest.TransferBuffer);
				m_treeURB.InsertItem(buffer, hControlGetMSFeatureDescriptor);
				
				// UrbOSFeatureDescriptorRequest->TransferBufferMDL
				sprintf_s(buffer, sizeof(buffer), "PMDL TransferBufferMDL = 0x%IX", 
					urb->UrbOSFeatureDescriptorRequest.TransferBufferMDL);
				m_treeURB.InsertItem(buffer, hControlGetMSFeatureDescriptor);
				
				// UrbOSFeatureDescriptorRequest->UrbLink
				sprintf_s(buffer, sizeof(buffer), "struct _URB *UrbLink = 0x%IX", 
					urb->UrbOSFeatureDescriptorRequest.UrbLink);
				m_treeURB.InsertItem(buffer, hControlGetMSFeatureDescriptor);				
		
				// UrbOSFeatureDescriptorRequest->Recipient
				sprintf_s(buffer, sizeof(buffer), "UCHAR Recipient = 0x%IX", 
					urb->UrbOSFeatureDescriptorRequest.Recipient);
				m_treeURB.InsertItem(buffer, hControlGetMSFeatureDescriptor);				
		
				// UrbOSFeatureDescriptorRequest->InterfaceNumber
				sprintf_s(buffer, sizeof(buffer), "UCHAR InterfaceNumber = 0x%IX", 
					urb->UrbOSFeatureDescriptorRequest.InterfaceNumber);
				m_treeURB.InsertItem(buffer, hControlGetMSFeatureDescriptor);				
		
				// UrbOSFeatureDescriptorRequest->MS_PageIndex
				sprintf_s(buffer, sizeof(buffer), "UCHAR MS_PageIndex = 0x%IX", 
					urb->UrbOSFeatureDescriptorRequest.MS_PageIndex);
				m_treeURB.InsertItem(buffer, hControlGetMSFeatureDescriptor);				
		
				// UrbOSFeatureDescriptorRequest->MS_FeatureDescriptorIndex
				sprintf_s(buffer, sizeof(buffer), "USHORT MS_FeatureDescriptorIndex = 0x%IX", 
					urb->UrbOSFeatureDescriptorRequest.MS_FeatureDescriptorIndex);
				m_treeURB.InsertItem(buffer, hControlGetMSFeatureDescriptor);				
		
				m_treeURB.Expand(hControlGetMSFeatureDescriptor, TVE_EXPAND);
			}
			break;

		default:
			{
				// Urb->UrbHeader
				PopulateUrbHeader(hUrb, &urb->UrbHeader);
			}
			break;
		}

		m_treeURB.Expand(hUrb, TVE_EXPAND);
		
		retVal = TRUE;
	}
	while(FALSE);

	m_addressLimit = NULL;

	return retVal;
}

/*
DESCRIPTION:

 Populates UrbHeader

ARGUMENTS:

  [IN] hParent	- Handle to the parent tree item

  [IN] Hdr		- Points to UrbHeader

RETURN:

  BOOL(TRUE)
*/
BOOL CInfo::PopulateUrbHeader(HTREEITEM hParent, struct _URB_HEADER *Hdr)
{
	HTREEITEM hUrbHdr;
	CHAR buffer[MAX_PATH];

	hUrbHdr = m_treeURB.InsertItem(_T("struct _URB_HEADER Hdr"), hParent);

	// Hdr->Length
	sprintf_s(buffer, sizeof(buffer), "USHORT Length = 0x%IX", Hdr->Length);
	m_treeURB.InsertItem(buffer, hUrbHdr);

	// Hdr->Function
	sprintf_s(buffer, sizeof(buffer), "USHORT Function = 0x%IX", Hdr->Function);
	m_treeURB.InsertItem(buffer, hUrbHdr);
	
	// Hdr->Status
	sprintf_s(buffer, sizeof(buffer), "USBD_STATUS Status = 0x%IX", Hdr->Status);
	m_treeURB.InsertItem(buffer, hUrbHdr);
	
	// Hdr->UsbdDeviceHandle
	sprintf_s(buffer, sizeof(buffer), "PVOID UsbdDeviceHandle = 0x%IX", Hdr->UsbdDeviceHandle);
	m_treeURB.InsertItem(buffer, hUrbHdr);
	
	// Hdr->UsbdFlags
	sprintf_s(buffer, sizeof(buffer), "ULONG UsbdFlags = 0x%IX", Hdr->UsbdFlags);
	m_treeURB.InsertItem(buffer, hUrbHdr);

	return TRUE;
}

/*
DESCRIPTION:

 Populates Urb Interface Information

ARGUMENTS:

  [IN] hParent		- Handle to parent tree item

  [IN] pInterface	- Points to USBD_INTERFACE_INFORMATION 

RETURN:

  BOOL
*/
BOOL CInfo::PopulateUrbInterfaceInformation(HTREEITEM hParent, 
											PUSBD_INTERFACE_INFORMATION pInterface)
{
	HTREEITEM hUrbInterfaceInformation;
	CHAR buffer[MAX_PATH];

	hUrbInterfaceInformation = m_treeURB.InsertItem(
		_T("struct _USBD_INTERFACE_INFORMATION Interface"), 
		hParent);

	// Interface->InterfaceNumber
	sprintf_s(buffer, sizeof(buffer), "UCHAR InterfaceNumber = 0x%IX", pInterface->InterfaceNumber);
	m_treeURB.InsertItem(buffer, hUrbInterfaceInformation);
	
	// Interface->AlternateSetting
	sprintf_s(buffer, sizeof(buffer), "UCHAR AlternateSetting = 0x%IX", pInterface->AlternateSetting);
	m_treeURB.InsertItem(buffer, hUrbInterfaceInformation);

	// Interface->Class
	sprintf_s(buffer, sizeof(buffer), "UCHAR Class = 0x%IX", pInterface->Class);
	m_treeURB.InsertItem(buffer, hUrbInterfaceInformation);

	// Interface->SubClass
	sprintf_s(buffer, sizeof(buffer), "UCHAR SubClass = 0x%IX", pInterface->SubClass);
	m_treeURB.InsertItem(buffer, hUrbInterfaceInformation);

	// Interface->Protocol
	sprintf_s(buffer, sizeof(buffer), "UCHAR Protocol = 0x%IX", pInterface->Protocol);
	m_treeURB.InsertItem(buffer, hUrbInterfaceInformation);

	// Interface->Reserved
	sprintf_s(buffer, sizeof(buffer), "UCHAR Reserved = 0x%IX", pInterface->Reserved);
	m_treeURB.InsertItem(buffer, hUrbInterfaceInformation);

	// Interface->InterfaceHandle
	sprintf_s(buffer, sizeof(buffer), "USBD_INTERFACE_HANDLE InterfaceHandle = 0x%IX", 
		pInterface->InterfaceHandle);
	m_treeURB.InsertItem(buffer, hUrbInterfaceInformation);

	// Interface->NumberOfPipes
	sprintf_s(buffer, sizeof(buffer), "ULONG NumberOfPipes = 0x%IX", pInterface->NumberOfPipes);
	m_treeURB.InsertItem(buffer, hUrbInterfaceInformation);

	// Interface->Pipes
	{
		HTREEITEM hPipe;

		hPipe = m_treeURB.InsertItem(_T("USBD_PIPE_INFORMATION Pipes[]"), 
			hUrbInterfaceInformation);

		// Interface->Pipes[]
		for(ULONG i=0; i < pInterface->NumberOfPipes; i++)
		{
			HTREEITEM hPipeIndex;

			// Check validity of Pipe

			if(m_addressLimit && 
				(&pInterface->Pipes[i+1] > m_addressLimit)
			  )
			{
				break;
			}

			sprintf_s(buffer, sizeof(buffer), "[%d]", i);
			hPipeIndex = m_treeURB.InsertItem(buffer, hPipe);

			PopulateUrbPipeInformation(hPipeIndex, &pInterface->Pipes[i]);
		}
	}

	return TRUE;
}

/*
DESCRIPTION:

 Populates Urb Pipe Information

ARGUMENTS:

  [IN] hParent		- Handle to parent tree item

  [IN] pipeInfo		- Points to USBD_PIPE_INFORMATION

RETURN:

  BOOL
*/
BOOL CInfo::PopulateUrbPipeInformation(HTREEITEM hParent, 
									   PUSBD_PIPE_INFORMATION pipeInfo)
{
	CHAR buffer[MAX_PATH];

	// pipeInfo->MaximumPacketSize
	sprintf_s(buffer, sizeof(buffer), "USHORT MaximumPacketSize = 0x%IX", pipeInfo->MaximumPacketSize);
	m_treeURB.InsertItem(buffer, hParent);

	// pipeInfo->EndpointAddress
	sprintf_s(buffer, sizeof(buffer), "UCHAR EndpointAddress = 0x%IX", pipeInfo->EndpointAddress);
	m_treeURB.InsertItem(buffer, hParent);

	// pipeInfo->Interval
	sprintf_s(buffer, sizeof(buffer), "UCHAR Interval = 0x%IX", pipeInfo->Interval);
	m_treeURB.InsertItem(buffer, hParent);

	// pipeInfo->PipeType
	sprintf_s(buffer, sizeof(buffer), "USBD_PIPE_TYPE PipeType = 0x%IX", pipeInfo->PipeType);
	m_treeURB.InsertItem(buffer, hParent);

	// pipeInfo->PipeHandle
	sprintf_s(buffer, sizeof(buffer), "USBD_PIPE_HANDLE PipeHandle = 0x%IX", pipeInfo->PipeHandle);
	m_treeURB.InsertItem(buffer, hParent);

	// pipeInfo->MaximumTransferSize
	sprintf_s(buffer, sizeof(buffer), "ULONG MaximumTransferSize = 0x%IX", pipeInfo->MaximumTransferSize);
	m_treeURB.InsertItem(buffer, hParent);

	// pipeInfo->PipeFlags
	sprintf_s(buffer, sizeof(buffer), "ULONG PipeFlags = 0x%IX", pipeInfo->PipeFlags);
	m_treeURB.InsertItem(buffer, hParent);

	return TRUE;
}

/*
DESCRIPTION:

 Populates _URB_HCD_AREA structure

ARGUMENTS:

  [IN] hParent		- Handle to parent tree item

  [IN] hca			- Points to _URB_HCD_AREA

RETURN:

  BOOL
*/
BOOL CInfo::PopulateUrbHCDArea(HTREEITEM hParent, struct _URB_HCD_AREA *hca)
{
	HTREEITEM hUrbHCDArea;
	CHAR buffer[MAX_PATH];

	hUrbHCDArea = m_treeURB.InsertItem(_T("struct _URB_HCD_AREA hca"), hParent);

	// hca->HcdEndpoint
	sprintf_s(buffer, sizeof(buffer), "PVOID HcdEndpoint = 0x%IX", hca->HcdEndpoint);
	m_treeURB.InsertItem(buffer, hUrbHCDArea);

	// hca->HcdIrp
	sprintf_s(buffer, sizeof(buffer), "PIRP HcdIrp = 0x%IX", hca->HcdIrp);
	m_treeURB.InsertItem(buffer, hUrbHCDArea);

	// hca->HcdListEntry
	{
		HTREEITEM hHCDListEntry;

		hHCDListEntry = m_treeURB.InsertItem(_T("LIST_ENTRY HcdListEntry"), 
			hUrbHCDArea);
		PopulateListEntry(hHCDListEntry, &hca->HcdListEntry);
	}

	// hca->HcdListEntry2
	{
		HTREEITEM hHCDListEntry2;

		hHCDListEntry2 = m_treeURB.InsertItem(_T("LIST_ENTRY HcdListEntry2"), 
			hUrbHCDArea);
		PopulateListEntry(hHCDListEntry2, &hca->HcdListEntry2);
	}

	// hca->HcdCurrentIoFlushPointer
	sprintf_s(buffer, sizeof(buffer), "PVOID HcdCurrentIoFlushPointer = 0x%IX", 
		hca->HcdCurrentIoFlushPointer);
	m_treeURB.InsertItem(buffer, hUrbHCDArea);

	// hca->HcdExtension
	sprintf_s(buffer, sizeof(buffer), "PVOID HcdExtension = 0x%IX", 
		hca->HcdExtension);
	m_treeURB.InsertItem(buffer, hUrbHCDArea);

	return TRUE;
}

/*
DESCRIPTION:

 Populates ListEntry

ARGUMENTS:

  [IN] hParent		- Handle to parent tree item

  [IN] listEntry	- Points to LIST_ENTRY

RETURN:

  BOOL
*/
BOOL CInfo::PopulateListEntry(HTREEITEM hParent, PLIST_ENTRY listEntry)
{
	char buffer[MAX_PATH];

	// listEntry->Flink
	sprintf_s(buffer, sizeof(buffer), "struct _LIST_ENTRY *Flink = 0x%IX", 
	listEntry->Flink);
	m_treeIRP.InsertItem(buffer, hParent);
	
	// listEntry->Blink
	sprintf_s(buffer, sizeof(buffer), "struct _LIST_ENTRY *Blink = 0x%IX", 
	listEntry->Blink);
	m_treeIRP.InsertItem(buffer, hParent);
	
	return TRUE;
}

/*
DESCRIPTION:

 Populates Iso Packet

ARGUMENTS:

  [IN] hParent		- Handle to parent tree item

  [IN] isoPacket	- Points to USBD_ISO_PACKET_DESCRIPTOR

RETURN:

  BOOL
*/
BOOL CInfo::PopulateUrbIsoPacket(HTREEITEM hParent, 
								 PUSBD_ISO_PACKET_DESCRIPTOR isoPacket)
{
	CHAR buffer[MAX_PATH];

	// isoPacket->Offset
	sprintf_s(buffer, sizeof(buffer), "ULONG Offset = 0x%IX", isoPacket->Offset);
	m_treeURB.InsertItem(buffer, hParent);

	// isoPacket->Length
	sprintf_s(buffer, sizeof(buffer), "ULONG Length = 0x%IX", isoPacket->Length);
	m_treeURB.InsertItem(buffer, hParent);

	// isoPacket->Status
	sprintf_s(buffer, sizeof(buffer), "USBD_STATUS Status = 0x%IX", isoPacket->Status);
	m_treeURB.InsertItem(buffer, hParent);

	return TRUE;
}

void CInfo::OnSelchangeInfoTab(NMHDR* pNMHDR, LRESULT* pResult) 
{
	// TODO: Add your control notification handler code here

	switch(m_tabInfo.GetCurSel())
	{
	case 0:
		m_infoView.ShowWindow(SW_SHOW);
		m_treeIRP.ShowWindow(SW_HIDE);
		m_treeStack.ShowWindow(SW_HIDE);
		m_treeURB.ShowWindow(SW_HIDE);
		m_classView.ShowWindow(SW_HIDE);
		break;

	case 1:		
		{
			// Check added on Nov 7, 2008 in V2.1.5 Build 52
			// to selectively display IRP/DevClass views

			if(!m_bDeviceViewMode)			
			{
				// Captured Request View Mode
				m_infoView.ShowWindow(SW_HIDE);		
				m_treeIRP.ShowWindow(SW_SHOW);
				m_treeStack.ShowWindow(SW_HIDE);
				m_treeURB.ShowWindow(SW_HIDE);
				m_classView.ShowWindow(SW_HIDE);		
			}
			else
			{
				// Device Info View Mode
				m_infoView.ShowWindow(SW_HIDE);		
				m_treeIRP.ShowWindow(SW_HIDE);
				m_treeStack.ShowWindow(SW_HIDE);
				m_treeURB.ShowWindow(SW_HIDE);
				m_classView.ShowWindow(SW_SHOW);		
			}
		}
		break;

	case 2:
		m_infoView.ShowWindow(SW_HIDE);
		m_treeIRP.ShowWindow(SW_HIDE);
		m_treeStack.ShowWindow(SW_SHOW);
		m_treeURB.ShowWindow(SW_HIDE);
		m_classView.ShowWindow(SW_HIDE);
		break;

	case 3:
		m_infoView.ShowWindow(SW_HIDE);
		m_treeIRP.ShowWindow(SW_HIDE);
		m_treeStack.ShowWindow(SW_HIDE);
		m_treeURB.ShowWindow(SW_SHOW);
		m_classView.ShowWindow(SW_HIDE);
		break;		

	case 4:
		m_infoView.ShowWindow(SW_HIDE);
		m_treeIRP.ShowWindow(SW_HIDE);
		m_treeStack.ShowWindow(SW_HIDE);
		m_treeURB.ShowWindow(SW_HIDE);
		m_classView.ShowWindow(SW_SHOW);
		break;		
	}

	if(pResult)
	{
		*pResult = 0;
	}
}