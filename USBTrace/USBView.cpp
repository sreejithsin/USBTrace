/***************************************************************************
*
* Copyright (C) 2004-2014 SysNucleus
*
* NAME:
*	
*	USBView.cpp
*
* DESCRIPTION:
*
*	Implementation of the CUSBView Class 
*
*		- Enumerates HostControllers, hubs, ports and connected devices
*
*		- Enumerate HCD/Hub/Device driver and their device stacks
*
*		- Displays Info of devices and drivers
*	
*
* HISTORY: 
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	Oct 02, 2004	-	1.0	-	Sreejith	-	Initial Version
*
*	July 05, 2005	-	1.1	-	Sreejith	-	Modified to display failed
*												enumeration status corrrectly
*
*												Added FindDeviceName /
*												FindDeviceNameWrapper
*
*	Sep 03, 2006	-	1.3.1 -	Sreejith	-	Added GetDeviceDetails function:
*												Additional details colleceted
*												and displayed for each device
*												in the DEVICE_DETAILS struct
*
*												Feature to export device info
*												added
*
*	July 12, 2007	-	2.0	-	Sreejith	-	Added seperate access locks for
*												device & driver trees.
*
*	Dec 29, 2011	-	2.7	-	Sreejith	-	1. Replaced the use of USB_NODE_CONNECTION_INFORMATION
*												with USB_NODE_CONNECTION_INFORMATION_EX
*
*												2. Saves STRING_DESCRIPTORS of the device/ext.hub to
*												   USBDEVICEINFO structure during enumeration
*
*	March 18, 2013	-	2.8	-	Sreejith	-	Minor bug fix in OnRightClickUsbviewTree. Docking menu
*												not shown for right click. 
*
*	Nov 10, 2014	-	3.0	-	Sreejith	-	Fixed major bug (hang) in getting string descriptors
*
****************************************************************************/

#include "stdafx.h"
#include "USBTrace.h"

#include <initguid.h>
//#include <winioctl.h>
#include <setupapi.h>
#include <stdio.h>
#include <Winsvc.h>
#include <dbt.h>

#include ".\inc\usbioctl.h"
#include "USBView.h"

#include "wdm.h"
#include "ntddk.h"
#include "ntstatus.h"
#include "..\utdrv\ioctl.h"

#include ".\inc\cfgmgr32.h"
#include ".\inc\usbioctl.h"
#include ".\inc\usbiodef.h"

#include "MainFrm.h"
#include "Info.h"
#include "IrpUrbTextUtils.h"
#include "log.h"

#include "DeviceClassManager.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

//----------------------------------
// Structure Definitions
//----------------------------------

typedef struct _DEVICE_CHANGE_PARAMS
{
	CMainFrame *pMainFrame;
	WPARAM wDeviceChangeType;
}DEVICE_CHANGE_PARAMS, *PDEVICE_CHANGE_PARAMS;

//----------------------------------
// Function Prototypes
//----------------------------------

VOID
WalkTree(
		 HWND hTreeWnd,
		 HTREEITEM hTreeItem,
		 LPFNTREECALLBACK lpfnTreeCallback,
		 PVOID context
		 );

VOID ExpandItem(HWND hTreeWnd, HTREEITEM hTreeItem, PVOID context);

VOID CleanupItem(HWND hTreeWnd, HTREEITEM hTreeItem, PVOID context);

VOID FindDeviceName(HWND hTreeWnd, HTREEITEM hTreeItem, PVOID context);

/////////////////////////////////////////////////////////////////////////////
// CUSBView dialog

CUSBView::CUSBView(CWnd* pParent /*=NULL*/)
	: CDialog(CUSBView::IDD, pParent)
{
	//{{AFX_DATA_INIT(CUSBView)
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT	
}

void CUSBView::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CUSBView)
	DDX_Control(pDX, IDC_DRIVERVIEW_TREE, m_treeDriverView);
	DDX_Control(pDX, IDC_USBVIEW_TREE, m_treeUSBView);
	DDX_Control(pDX, IDC_USBVIEW_TAB, m_tabUSBView);
	//}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(CUSBView, CDialog)
	//{{AFX_MSG_MAP(CUSBView)
	ON_WM_DESTROY()
	ON_NOTIFY(TCN_SELCHANGE, IDC_USBVIEW_TAB, OnSelchangeUsbviewTab)
	ON_NOTIFY(TVN_SELCHANGED, IDC_USBVIEW_TREE, OnSelchangedUsbviewTree)
	ON_NOTIFY(TVN_SELCHANGED, IDC_DRIVERVIEW_TREE, OnSelchangedUsbviewTree)
	ON_NOTIFY(NM_RCLICK, IDC_USBVIEW_TREE, OnRightClickUsbviewTree)
	ON_NOTIFY(NM_RCLICK, IDC_DRIVERVIEW_TREE, OnRightClickUsbviewTree)
	ON_WM_CLOSE()
	ON_WM_SIZE()
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CUSBView message handlers

BOOL CUSBView::OnInitDialog() 
{
	HICON hIcon;
	HINSTANCE hInstance;

	CDialog::OnInitDialog();
	
	// TODO: Add extra initialization here

	do
	{
		hInstance = AfxGetApp()->m_hInstance;

		//----------------------------
		// Initialize USBView 
		//----------------------------

		// Init tab control
		{

			// Create tab image list

			m_tabImageList.Create(16, 16, ILC_MASK, 0, 0);

			// Add icons to the image list

			// Icon:USB
			hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_USB));
			m_tabImageList.Add(hIcon);

			// Icon:Driver
			hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_DRIVER));
			m_tabImageList.Add(hIcon);

			// Set ImageList

			m_tabUSBView.SetImageList(&m_tabImageList);

			// Add tabs

			m_tabUSBView.InsertItem(0, _T(USBVIEW_STRING_USBDEVVIEW), 0);
			m_tabUSBView.InsertItem(1, _T(USBVIEW_STRING_USBDRVVIEW), 1);
		}

		// Init tree control
		{
			// Create tree image list

			m_hTreeImageList = ImageList_Create(16, 16, ILC_MASK | ILC_COLORDDB, 0, 0);

			if(NULL == m_hTreeImageList)
			{
				UT_LOG("[CUSBView::OnInitDialog]ImageList_Create failed");
				break;
			}

			// Add icons to the image list

			// Icon:Computer
			hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_COMPUTER));
			m_nIconComputer = ImageList_AddIcon(m_hTreeImageList, hIcon);

			// Icon:Host Controller
			hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_HC));
			m_nIconHostController = ImageList_AddIcon(m_hTreeImageList, hIcon);

			// Icon:USB
			hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_USB));
			m_nIconUSB = ImageList_AddIcon(m_hTreeImageList, hIcon);

			// Icon:Port
			hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_PORT));
			m_nIconPort = ImageList_AddIcon(m_hTreeImageList, hIcon);

			// Icon:Hub
			hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_HUB));
			m_nIconHub = ImageList_AddIcon(m_hTreeImageList, hIcon);
			
			// Icon:Driver
			hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_DRIVER));
			m_nIconDriver = ImageList_AddIcon(m_hTreeImageList, hIcon);

			// Icon:DevObj
			hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDI_DEVOBJ));
			m_nIconDevObj = ImageList_AddIcon(m_hTreeImageList, hIcon);

			// Attach image list to tree

			TreeView_SetImageList(m_treeUSBView, m_hTreeImageList, TVSIL_NORMAL);
			TreeView_SetImageList(m_treeDriverView, m_hTreeImageList, TVSIL_NORMAL);
		}

		// Create Mutex for synchronized device refresh and capture operations

		m_hDriverTreeLock = CreateMutex(NULL, FALSE, NULL);
		m_hDeviceTreeLock = CreateMutex(NULL, FALSE, NULL);

		// Register for device notification (Arrival & Removal)
		{
			DEV_BROADCAST_DEVICEINTERFACE broadcastInterface;

			// Register for device notification

			broadcastInterface.dbcc_size = sizeof(DEV_BROADCAST_DEVICEINTERFACE);
			broadcastInterface.dbcc_devicetype = DBT_DEVTYP_DEVICEINTERFACE;

			memcpy(&(broadcastInterface.dbcc_classguid),
				&(GUID_CLASS_USB_DEVICE),
				sizeof(struct _GUID));

			m_hNotifyDevice = RegisterDeviceNotification(m_hWnd,
				&broadcastInterface,
				DEVICE_NOTIFY_WINDOW_HANDLE);

			// Register for hub notifications.

			memcpy(&(broadcastInterface.dbcc_classguid),
				&(GUID_CLASS_USBHUB),
				sizeof(struct _GUID));

			m_hNotifyHub = RegisterDeviceNotification(m_hWnd,
				&broadcastInterface,
				DEVICE_NOTIFY_WINDOW_HANDLE);
		}

		// Populate USB Trees

		PopulateTree();

	}while(FALSE);

	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

void CUSBView::OnSize(UINT nType, int cx, int cy)
{
	CRect rectCtl, rectTab;

	CDialog::OnSize(nType, cx, cy);

	// Resize controls to fit the available dialog size

	if(m_tabUSBView.GetSafeHwnd())
	{
		m_tabUSBView.GetWindowRect(&rectTab);
		ScreenToClient(&rectTab);

		m_tabUSBView.MoveWindow(rectTab.left, rectTab.top,
			cx - 2*rectTab.left, rectTab.Height());		

		m_tabUSBView.GetWindowRect(&rectTab);
		ScreenToClient(&rectTab);
	}

	if(m_treeUSBView.GetSafeHwnd())
	{
		m_treeUSBView.GetWindowRect(&rectCtl);
		ScreenToClient(&rectCtl);

		m_treeUSBView.MoveWindow(rectCtl.left, rectCtl.top, 
			cx, cy - rectTab.Height());
	}

	if(m_treeDriverView.GetSafeHwnd())
	{
		m_treeDriverView.GetWindowRect(&rectCtl);
		ScreenToClient(&rectCtl);

		m_treeDriverView.MoveWindow(rectCtl.left, rectCtl.top, 
			cx, cy - rectTab.Height());
	}
}

DWORD CUSBView::AcquireDriverTreeLock(DWORD dwTimeOut)
{
	return WaitForSingleObject(m_hDriverTreeLock, dwTimeOut);
}

VOID CUSBView::ReleaseDriverTreeLock()
{
	ReleaseMutex(m_hDriverTreeLock);
}

DWORD CUSBView::AcquireDeviceTreeLock(DWORD dwTimeOut)
{
	return WaitForSingleObject(m_hDeviceTreeLock, dwTimeOut);
}

VOID CUSBView::ReleaseDeviceTreeLock()
{
	ReleaseMutex(m_hDeviceTreeLock);
}

HTREEITEM CUSBView::AddLeafToDeviceTree(HTREEITEM hParent,
										LPARAM lParam,
										PCHAR displayText,
										HTREEITEM hInsertAfter = TVI_LAST)
{
	HTREEITEM hItem;
	PUSBDEVICEINFO usbDeviceInfo = (PUSBDEVICEINFO)lParam;

	hItem = AddLeaf(m_treeUSBView, hParent, lParam, displayText, hInsertAfter);

	// Hide check box if not applicable

	if((NULL == usbDeviceInfo)/* || (usbDeviceInfo->devType == UsbPort)*/)
	{
		m_treeUSBView.SetItemState(hItem, 0, TVIS_STATEIMAGEMASK);
	}

	return hItem;
}

HTREEITEM CUSBView::AddLeafToDriverTree(HTREEITEM hParent,
										LPARAM lParam,
										PCHAR displayText,
										HTREEITEM hInsertAfter = TVI_LAST)
{
	HTREEITEM hItem;
	PUSBDEVICEINFO usbDeviceInfo = (PUSBDEVICEINFO)lParam;

	hItem = AddLeaf(m_treeDriverView, hParent, lParam, displayText, hInsertAfter);

	// Hide check box if not applicable

	if(!(usbDeviceInfo && (usbDeviceInfo->devType == UsbDeviceObject)))
	{
		m_treeUSBView.SetItemState(hItem, 0, TVIS_STATEIMAGEMASK);
	}

	return hItem;
}

/*
DESCRIPTION:

  Add a new leaf to the tree control

ARGUMENTS:

  [IN] hTreeWnd		- Handle to Tree Window

  [IN] hParent		- Handle to the parent item

  [IN] lParam		- Points to the context structure
					  associated with each tree item

  [IN] displayText	- Points to text to be displayed 

  [IN] hInsertAfter	- Tree item after which to insert

RETURN:

  [OUT] hLeaf	- Handle to the newly added leaf
*/
HTREEITEM CUSBView::AddLeaf(HWND hTreeWnd, 
							HTREEITEM hParent, 
							LPARAM lParam, 
							PCHAR displayText,
							HTREEITEM hInsertAfter)
{
	HTREEITEM hLeaf;
	TV_INSERTSTRUCT treeStruct;
	PUSBDEVICEINFO usbDeviceInfo;

	do
	{
		ASSERT(displayText);

		usbDeviceInfo = (PUSBDEVICEINFO)lParam;

		// Init tree struct

		treeStruct.hParent = hParent;

		treeStruct.hInsertAfter = hInsertAfter;

		treeStruct.item.mask = TVIF_TEXT | TVIF_PARAM;

		if(strlen(displayText))
		{
			treeStruct.item.pszText = displayText;
		}
		else
		{
			treeStruct.item.pszText = "(no name)";
		}

		treeStruct.item.lParam = lParam;

		// Add item to tree control

		hLeaf = TreeView_InsertItem(hTreeWnd, &treeStruct);

		treeStruct.item.mask = TVIF_IMAGE | TVIF_SELECTEDIMAGE;
		treeStruct.item.hItem = hLeaf;

		// Set Icon

		if(NULL != usbDeviceInfo)
		{
			switch(usbDeviceInfo->devType)
			{
			case UsbHostController:

				treeStruct.item.iImage = m_nIconHostController;
				treeStruct.item.iSelectedImage = m_nIconHostController;
				break;
			
			case UsbHubDevice:
				
				treeStruct.item.iImage = m_nIconHub;
				treeStruct.item.iSelectedImage = m_nIconHub;
				break;

			case UsbDevice:
				treeStruct.item.iImage = m_nIconUSB;
				treeStruct.item.iSelectedImage = m_nIconUSB;
				break;

			case UsbPort:

				treeStruct.item.iImage = m_nIconPort;
				treeStruct.item.iSelectedImage = m_nIconPort;
				break;
			
			case UsbDriver:

				treeStruct.item.iImage = m_nIconDriver;
				treeStruct.item.iSelectedImage = m_nIconDriver;
				break;

			case UsbDeviceObject:
			
				treeStruct.item.iImage = m_nIconDevObj;
				treeStruct.item.iSelectedImage = m_nIconDevObj;
				break;
			}
		}
		else
		{
			if(0 == _stricmp(displayText, USBVIEW_STRING_MYCOMPUTER))
			{
				treeStruct.item.iImage = m_nIconComputer;
				treeStruct.item.iSelectedImage = m_nIconComputer;
			}
			else if(0 == _stricmp(displayText, USBVIEW_STRING_HCDRIVER))
			{
				treeStruct.item.iImage = m_nIconHostController;
				treeStruct.item.iSelectedImage = m_nIconHostController;
			}
			else if(0 == _stricmp(displayText, USBVIEW_STRING_HUBDRIVER))
			{
				treeStruct.item.iImage = m_nIconHub;
				treeStruct.item.iSelectedImage = m_nIconHub;
			}
			else if(0 == _stricmp(displayText, USBVIEW_STRING_USBDEVDRIVER))
			{
				treeStruct.item.iImage = m_nIconUSB;
				treeStruct.item.iSelectedImage = m_nIconUSB;
			}
			else
			{
				treeStruct.item.iImage = m_nIconPort;
				treeStruct.item.iSelectedImage = m_nIconPort;
			}
		}

		TreeView_SetItem(hTreeWnd, &treeStruct.item);

	}while(FALSE);

	return hLeaf;
}

/*
DESCRIPTION:

  Populate USB Tree View

ARGUMENTS:

  None

RETURN:

  None
*/
VOID CUSBView::PopulateTree()
{
	//----------------------
	// USB Device Tree
	//----------------------

	TreeView_SelectItem(m_treeUSBView, NULL);
	
	m_hTreeRoot = AddLeafToDeviceTree(TVI_ROOT, 0, USBVIEW_STRING_MYCOMPUTER);

	EnumerateUSBDeviceTree(m_hTreeRoot);

	// Expand Tree

	WalkTree(m_treeUSBView, m_hTreeRoot, ExpandItem, NULL); 

	//----------------------
	// USB Driver Tree
	//----------------------

	TreeView_SelectItem(m_treeDriverView, NULL);

	EnumerateDriverTree();
}

/*
DESCRIPTION:

  Enumerates Driver Tree

ARGUMENTS:

  None

RETURN:

  VOID
*/
VOID CUSBView::EnumerateDriverTree()
{
	HTREEITEM hHCRoot, hDeviceRoot;

	UT_LOG("[EnumerateDriverTree]Enter");

	m_hDriverTreeRoot = AddLeafToDriverTree(TVI_ROOT, 0, USBVIEW_STRING_MYCOMPUTER);

	UT_LOG("[EnumerateDriverTree]Start enumerate host controllers");
	{
		hHCRoot = AddLeafToDriverTree(m_hDriverTreeRoot, 0, USBVIEW_STRING_HCDRIVER);
		EnumerateDrivers(hHCRoot, (LPGUID)&GUID_DEVINTERFACE_USB_HOST_CONTROLLER);
	}
	UT_LOG("[EnumerateDriverTree]End enumerate host controllers");
	
	UT_LOG("[EnumerateDriverTree]Start enumerate hubs");
	{
		m_hHubRoot = AddLeafToDriverTree(m_hDriverTreeRoot, 0, USBVIEW_STRING_HUBDRIVER);
		EnumerateDrivers(m_hHubRoot, (LPGUID)&GUID_DEVINTERFACE_USB_HUB);
	}
	UT_LOG("[EnumerateDriverTree]End enumerate hubs");
	
	UT_LOG("[EnumerateDriverTree]Start enumerate devices");
	{
		hDeviceRoot = AddLeafToDriverTree(m_hDriverTreeRoot, 0, USBVIEW_STRING_USBDEVDRIVER);
		EnumerateDrivers(hDeviceRoot, (LPGUID)&GUID_DEVINTERFACE_USB_DEVICE);
	}
	UT_LOG("[EnumerateDriverTree]End enumerate devices");

	// Expand
    
	TreeView_Expand(m_treeDriverView, m_hDriverTreeRoot, TVE_EXPAND);
    TreeView_Expand(m_treeDriverView, hHCRoot, TVE_EXPAND);
    TreeView_Expand(m_treeDriverView, m_hHubRoot, TVE_EXPAND);
    TreeView_Expand(m_treeDriverView, hDeviceRoot, TVE_EXPAND);

	UT_LOG("[EnumerateDriverTree]Exit");
}

/*
DESCRIPTION:

  Walks the tree, and callbacks

ARGUMENTS:

  [IN] hTreeWnd			- Tree Control

  [IN] hTreeItem		- Tree Item

  [IN] lpfnTreeCallback	- Points to Callback function

  [IN] context			- Points to context

RETURN:

  None
*/
VOID
WalkTree(
		 HWND hTreeWnd,
		 HTREEITEM hTreeItem,
		 LPFNTREECALLBACK lpfnTreeCallback,
		 PVOID context
		)
{
    if (hTreeItem)
    {
        // Recursively call WalkTree on the node's first child.
        
        WalkTree(hTreeWnd,
				 TreeView_GetChild(hTreeWnd, hTreeItem),
                 lpfnTreeCallback,
                 context);

        // Call the lpfnCallBack on the node itself.
        
        (*lpfnTreeCallback)(hTreeWnd, hTreeItem, context);

        // Recursively call WalkTree on the node's first sibling.
        
		WalkTree(hTreeWnd,
				 TreeView_GetNextSibling(hTreeWnd, hTreeItem),
                 lpfnTreeCallback,
                 context);
    }
}

/*
DESCRIPTION:

  Get device name of the given device object

ARGUMENTS:

  [IN] hTreeWnd			- Tree Control

  [IN] hTreeItem		- Tree Item

  [IN] context			- Points to DEVICE_INFO structure

RETURN:

  None
*/
VOID FindDeviceName(HWND hTreeWnd, HTREEITEM hTreeItem, PVOID context)
{
	PUSBDEVICEINFO usbDeviceInfo = NULL;
	PDEVICE_INFO devInfo = (PDEVICE_INFO)context;

	if(devInfo && (NULL == devInfo->deviceName))
	{
		// Get the context structure

		usbDeviceInfo = GetUsbDeviceInfo(hTreeWnd, hTreeItem);

		if(usbDeviceInfo && (usbDeviceInfo->deviceObjectAddress == devInfo->deviceObject))
		{
			devInfo->deviceName = usbDeviceInfo->deviceName;
		}
	}
}

/*
DESCRIPTION:

  Expands item making it visible

ARGUMENTS:

  [IN] hTreeWnd			- Tree Control

  [IN] hTreeItem		- Tree Item

  [IN] context			- Points to context

RETURN:

  None
*/
VOID ExpandItem(HWND hTreeWnd, HTREEITEM hTreeItem, PVOID context)
{
    // Make this node visible.
    
    TreeView_Expand(hTreeWnd, hTreeItem, TVE_EXPAND);
}

/*
DESCRIPTION:

  Cleans up context associated with the
  tree item

ARGUMENTS:

  [IN] hTreeWnd			- Tree Control

  [IN] hTreeItem		- Tree Item

  [IN] context			- Points to context

RETURN:

  None
*/
VOID CleanupItem(HWND hTreeWnd, HTREEITEM hTreeItem, PVOID context)
{
	PUSBDEVICEINFO usbDeviceInfo = NULL;

	// Get the context structure

	usbDeviceInfo = GetUsbDeviceInfo(hTreeWnd, hTreeItem);

	// Free context structure

	if(usbDeviceInfo)
	{
		if(usbDeviceInfo->deviceName)
		{
			free(usbDeviceInfo->deviceName);
		}

		if(usbDeviceInfo->symbolicLinkName)
		{
			free(usbDeviceInfo->symbolicLinkName);
		}

		if(usbDeviceInfo->serviceName)
		{
			free(usbDeviceInfo->serviceName);
		}

		if(usbDeviceInfo->driverBinaryPathName)
		{
			free(usbDeviceInfo->driverBinaryPathName);
		}

		if(usbDeviceInfo->hubInfo)
		{
			free(usbDeviceInfo->hubInfo);
		}

		if(usbDeviceInfo->connectionInfo)
		{
			free(usbDeviceInfo->connectionInfo);
		}

		if(usbDeviceInfo->configDesc)
		{
			free(usbDeviceInfo->configDesc);
		}

		if(usbDeviceInfo->stringDescs)
		{
			PSTRING_DESCRIPTOR_NODE nextDesc = NULL;
			PSTRING_DESCRIPTOR_NODE stringDescs = usbDeviceInfo->stringDescs;

            do 
			{
                nextDesc = stringDescs->Next;
                free(stringDescs);
                stringDescs = nextDesc;
            }while(stringDescs);
		}

		free(usbDeviceInfo);
	}
}

/*
DESCRIPTION:

  Gets NT device name from symbolic link name

ARGUMENTS:

  [IN] symbolicLinkName	- Points to symbolic link name string

  [IN] deviceName		- Points to the address of NT device name string

RETURN:

  BOOL 
*/
BOOL GetNTDeviceName(PCHAR symbolicLinkName, PCHAR *deviceName)
{
	BOOL retVal = TRUE;
	DWORD dwRetVal;

	*deviceName = (PCHAR)malloc(MAX_PATH);

	dwRetVal = QueryDosDevice(symbolicLinkName,
		*deviceName,
		MAX_PATH);

	if(0 == dwRetVal)
	{
		UT_LOG("[GetNTDeviceName]QueryDosDevice failed\n");

		// Code added on Sep 11, 2005 in v1.1

		free(*deviceName);
		*deviceName = NULL;

		retVal = FALSE;
	}

	return retVal;
}

/*
DESCRIPTION:

  Get device name of the given device object (Wrapper)

ARGUMENTS:

  [IN] devName	- Points to DEVICE_INFO structure

RETURN:

  None
*/
VOID CUSBView::FindDeviceNameWrapper(ULONG_PTR deviceObject, PCHAR *deviceName)
{
	DEVICE_INFO devInfo = {0};

	do
	{
		devInfo.deviceName = NULL;
		devInfo.deviceObject = deviceObject;

		// Lookup in device cache

		for(int i = 0; i < m_deviceCacheSize; i++)
		{
			if(m_deviceCache[i].deviceObject == deviceObject)
			{
				*deviceName = m_deviceCache[i].deviceName;
				break;
			}
		}

		if(*deviceName)
		{
			break;
		}

		AcquireDriverTreeLock(DEVTREE_WAIT_INFINITE);
		{
			WalkTree(m_treeDriverView, m_hDriverTreeRoot, 
				FindDeviceName, &devInfo);
		}
		ReleaseDriverTreeLock();

		// Add new device to cache

		if((m_deviceCacheSize + 1) < DEVICE_CACHE_MAX_SIZE)
		{
			m_deviceCache[m_deviceCacheSize].deviceObject = deviceObject;
			m_deviceCache[m_deviceCacheSize++].deviceName = devInfo.deviceName;
		}
		
		*deviceName = devInfo.deviceName;
	}
	while(FALSE);
}

/*
DESCRIPTION:

  Checks if a given driver is already enumerated and
  added to the driver tree view

ARGUMENTS:

  [IN] hParent		- Handle to the parent tree node

  [IN] serviceName	- Points to the driver service name

RETURN:

  BOOL (TRUE if given driver is already listed)
*/
BOOL CUSBView::CheckIfDriverAlreadyListed(HTREEITEM hParent, PCHAR serviceName)
{
	BOOL isDriverAlreadyListed = FALSE;
	HTREEITEM hChild;
	PUSBDEVICEINFO usbDeviceInfo = NULL;

	do
	{
		hChild = TreeView_GetChild((HWND)m_treeDriverView, hParent);

		if(NULL == hChild)
		{
			break;
		}

		// Check given driverName against all listed drivers

		while(hChild)
		{
			// Get the context structure

			usbDeviceInfo = GetUsbDeviceInfo(m_treeDriverView, hChild);

			if(0 == _stricmp(serviceName, usbDeviceInfo->serviceName))
			{
				isDriverAlreadyListed = TRUE;
				break;
			}

			// Get next sibling and check

			hChild = TreeView_GetNextSibling((HWND)m_treeDriverView, hChild);
		}
	}
	while(FALSE);

	return isDriverAlreadyListed;
}

/*
DESCRIPTION:

  EnumerateUSBDeviceTree

  Enumerates the host controllers present and 
  also their hubs and ports & also the 
  devices connected

ARGUMENTS:

  [IN] hParent	- Handle to the parent tree node

RETURN:

  BOOL
*/
BOOL CUSBView::EnumerateUSBDeviceTree(HTREEITEM hParent)
{
    BOOL retVal = TRUE;
    DWORD index = 0;
	CHAR HCName[MAX_PATH];
	PCHAR HCDisplayName = NULL;
	PCHAR HCDriverKeyName = NULL;
	PCHAR rootHubName = NULL;
	HANDLE hHCDevice = INVALID_HANDLE_VALUE;

	CHAR driverKeyNames[NUM_HCD_TO_CHECK][MAX_PATH];
	int numDriverKeys = 0, i = 0;
	BOOL alreadyListed;

	BOOL finishedDevInterfaceEnum = FALSE;
	DWORD requiredSize;
	BOOL devPresent;
	HDEVINFO hDeviceInfoSet;
    SP_DEVICE_INTERFACE_DATA deviceInterfaceData;
    PSP_DEVICE_INTERFACE_DETAIL_DATA deviceInterfaceDetailData = NULL;

	PUSBDEVICEINFO usbDeviceInfo = NULL;
	HTREEITEM newNode;

	UT_LOG("[EnumerateUSBDeviceTree]Enter");

	do
	{
		// Get the list of all HCD devices present

		hDeviceInfoSet = SetupDiGetClassDevs(
			(LPGUID)&GUID_DEVINTERFACE_USB_HOST_CONTROLLER,
			NULL,
			NULL,
			(DIGCF_PRESENT | DIGCF_DEVICEINTERFACE));

		if(INVALID_HANDLE_VALUE == hDeviceInfoSet)
		{
			UT_LOG("[EnumerateHostControllers]SetupDiGetClassDevs Failed");

			retVal = FALSE;
			break;
		}

		deviceInterfaceData.cbSize = sizeof(SP_DEVICE_INTERFACE_DATA);

		// Enumerate each HCD in the device info list

		while(TRUE)
		{
			if(FALSE == finishedDevInterfaceEnum)
			{
				// Enumerate next device in the list

				devPresent = SetupDiEnumDeviceInterfaces(hDeviceInfoSet,
					0,
					(LPGUID)&GUID_DEVINTERFACE_USB_HOST_CONTROLLER,
					index,
					&deviceInterfaceData);

				if(FALSE == devPresent)
				{
					// Next device does not exist.

					finishedDevInterfaceEnum = TRUE;					
					index = 0;
					continue;
				}

				// Get device details

				// 1. Query deviceinterfacedetaildata size

				retVal = SetupDiGetDeviceInterfaceDetail(hDeviceInfoSet,
					&deviceInterfaceData,
					NULL,
					0,
					&requiredSize,
					NULL);

				if((ERROR_INSUFFICIENT_BUFFER != GetLastError()) && (FALSE == retVal))
				{
					UT_LOG("[EnumerateHostControllers]\
						SetupDiGetDeviceInterfaceDetail(1) Failed");

					finishedDevInterfaceEnum = TRUE;					
					index = 0;
					continue;
				}

				// 2. Allocate memory

				deviceInterfaceDetailData = \
					(PSP_DEVICE_INTERFACE_DETAIL_DATA) malloc(requiredSize);

				if(NULL == deviceInterfaceDetailData)
				{
					finishedDevInterfaceEnum = TRUE;					
					index = 0;
					continue;
				}

				deviceInterfaceDetailData->cbSize =  \
					sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA);

				// 3. Get detailed info

				retVal = SetupDiGetDeviceInterfaceDetail(hDeviceInfoSet,
					&deviceInterfaceData,
					deviceInterfaceDetailData,
					requiredSize,
					NULL,
					NULL);

				if(FALSE == retVal)
				{
					UT_LOG("[EnumerateHostControllers]\
						SetupDiGetDeviceInterfaceDetail(2) Failed");

					free(deviceInterfaceDetailData);
					deviceInterfaceDetailData = NULL;

					finishedDevInterfaceEnum = TRUE;					
					index = 0;
					continue;
				}

				// 4. Get device path

				strcpy_s(HCName, sizeof(HCName), deviceInterfaceDetailData->DevicePath);

				free(deviceInterfaceDetailData);
				deviceInterfaceDetailData = NULL;
			}
			else
			{
				if(index <= NUM_HCD_TO_CHECK)
				{
					sprintf_s(HCName, sizeof(HCName), "\\\\.\\HCD%d", index);
				}
				else
				{
					retVal = FALSE;
					break;
				}
			}

			// Open handle to Host Controller

			hHCDevice = CreateFile(HCName,
				GENERIC_WRITE,
				FILE_SHARE_WRITE,
				NULL,
				OPEN_EXISTING,
				0,
				NULL);
			
			if(INVALID_HANDLE_VALUE == hHCDevice)
			{
				UT_LOG("[EnumerateUSBDeviceTree]CreateFile Failed");

				retVal = FALSE;
				break;
			}

			index++;

			//-----------------------------------------------
			// Filter duplication based on driver key name
			//-----------------------------------------------
			{
				// Get DriverKeyName

				HCDriverKeyName = GetHCDriverKeyName(hHCDevice);

				if(HCDriverKeyName)
				{
					alreadyListed = FALSE;

					// Search driver key list 
					for(i = 0; i < numDriverKeys; i++)
					{
						if(!strcmp(HCDriverKeyName, driverKeyNames[i]))
						{
							alreadyListed = TRUE;
							break;
						}
					}

					if(alreadyListed)
					{
						// Host controller already listed.
						// So, continue with the next.

						free(HCDriverKeyName);
						HCDriverKeyName = NULL;
						continue;
					}
					else
					{
						// Host controller not listed.
						// Add driver key name to list.

						strcpy_s(driverKeyNames[numDriverKeys],
							sizeof(driverKeyNames[numDriverKeys]),
							HCDriverKeyName);
							
						numDriverKeys++;
					}
				}
			}

			// Allocate memory for usbDeviceInfo

			usbDeviceInfo = (PUSBDEVICEINFO) malloc(sizeof(USBDEVICEINFO));

			if(NULL == usbDeviceInfo)
			{
				UT_LOG("[EnumerateUSBDeviceTree]\
					malloc(usbDeviceInfo) failed");

				retVal = FALSE;
				break;
			}

			// Clean

			memset(usbDeviceInfo, 0, sizeof(USBDEVICEINFO));
			
			//-------------------------------
			// Init tree node
			//-------------------------------

			usbDeviceInfo->devType = UsbHostController;

			GetNTDeviceName((HCName + 4), &usbDeviceInfo->deviceName);

			if(HCDriverKeyName != NULL)
			{
				// Get Host Controller Details

				retVal = GetDeviceDetails(HCDriverKeyName, 
					&usbDeviceInfo->deviceDetails);

				if(!retVal)
				{
					UT_LOG("[EnumerateUSBDeviceTree]\
						DriverNameToDeviceDesc Failed");
				}
				else
				{
					HCDisplayName = usbDeviceInfo->deviceDetails.deviceDesc;
				}
			}

			if(NULL == HCDisplayName)
			{
				// Exec reaches here when GetHCDriverKeyName or
				// DriverKeyNameToDeviceDesc Fails
				// Make our own host controller display name

				HCDisplayName = HCName + sizeof("\\\\.\\") - sizeof("");
				
				//------------------------------------
				// Save HCDisplayName in the tree node
				//------------------------------------

				memcpy_s(usbDeviceInfo->deviceDetails.deviceDesc,
					sizeof(usbDeviceInfo->deviceDetails.deviceDesc),
					HCDisplayName,
					sizeof(HCName) - sizeof("\\\\.\\") + sizeof(""));
			}

			UT_LOG("[EnumerateUSBDeviceTree]HC Name = %s", \
				usbDeviceInfo->deviceDetails.deviceDesc);

			//------------------------------------
			// Add node to tree
			//------------------------------------

			newNode = AddLeafToDeviceTree(hParent, 
				(LPARAM)usbDeviceInfo,
				usbDeviceInfo->deviceDetails.deviceDesc);

			// Get name of the root hub name

			rootHubName = GetRootHubName(hHCDevice);

			if(NULL == rootHubName)
			{
				UT_LOG("[EnumerateUSBDeviceTree]GetRootHubName failed");

				if(HCDriverKeyName)
				{
					free(HCDriverKeyName);
					HCDriverKeyName = NULL;
				}

				continue;
			}

			// Enumerate root hub

			retVal = EnumerateHub(newNode, rootHubName, "Root Hub", 
				NULL, NULL, 0, NULL, TVI_LAST);

			if(rootHubName)
			{
				free(rootHubName);
				rootHubName = NULL;
			}

			if(HCDriverKeyName)
			{
				free(HCDriverKeyName);
				HCDriverKeyName = NULL;
			}
		}
	}
	while(FALSE);

	if(INVALID_HANDLE_VALUE != hDeviceInfoSet)
	{
		SetupDiDestroyDeviceInfoList(hDeviceInfoSet);
	}

	if(INVALID_HANDLE_VALUE != hHCDevice)
	{
		CloseHandle(hHCDevice);
	}

	UT_LOG("[EnumerateUSBDeviceTree]Exit");

	return retVal;
}

/*
DESCRIPTION:

  Get the HostController DriverKeyName.

ARGUMENTS:

  [IN]  hHCDevice - Handle to the host controller

RETURN:

  [OUT] HCDriverKeyName - Pointer to host controller display name
						  OR NULL on failure
*/
PCHAR CUSBView::GetHCDriverKeyName(HANDLE hHCDevice)
{
	BOOL retVal;
	DWORD retBytes = 0, dkSize = 0;
	USB_HCD_DRIVERKEY_NAME driverKeyName;
	PUSB_HCD_DRIVERKEY_NAME driverKeyNamePtr = NULL;
	PCHAR HCDriverKeyName = NULL;

	UT_LOG("[GetHCDriverKeyName]Enter");

	do
	{
		// Get required size for driverKeyName

		UT_LOG("[GetHCDriverKeyName]Send IOCTL_GET_HCD_DRIVERKEY_NAME(1)");

		retVal = DeviceIoControl(hHCDevice,
			IOCTL_GET_HCD_DRIVERKEY_NAME,
			&driverKeyName,
			sizeof(driverKeyName),
			&driverKeyName,
			sizeof(driverKeyName),
			&retBytes,
			NULL);

		UT_LOG("[GetHCDriverKeyName]Return IOCTL_GET_HCD_DRIVERKEY_NAME(1)");

		if(FALSE == retVal)
		{
			UT_LOG("[GetHCDriverKeyName]DeviceIoControl \
				IOCTL_GET_HCD_DRIVERKEY_NAME(1) failed");

			break;
		}

		if(driverKeyName.ActualLength < sizeof(driverKeyName))
		{
			UT_LOG("[GetHCDriverKeyName]driverKeyName length error");

			break;
		}

		// Allocate memory
		
		dkSize = driverKeyName.ActualLength;
		driverKeyNamePtr = (PUSB_HCD_DRIVERKEY_NAME) malloc(dkSize);

		if(NULL == driverKeyNamePtr)
		{
			UT_LOG("[GetHCDriverKeyName]malloc(driverKeyNamePtr) failed");
			break;
		}

		// Get driverKeyName

		UT_LOG("[GetHCDriverKeyName]Send IOCTL_GET_HCD_DRIVERKEY_NAME(2)");

		retVal = DeviceIoControl(hHCDevice,
			IOCTL_GET_HCD_DRIVERKEY_NAME,
			driverKeyNamePtr,
			dkSize,
			driverKeyNamePtr,
			dkSize,
			&retBytes,
			NULL);

		UT_LOG("[GetHCDriverKeyName]Return IOCTL_GET_HCD_DRIVERKEY_NAME(2)");

		if(FALSE == retVal)
		{
			UT_LOG("[GetHCDriverKeyName]DeviceIoControl \
				IOCTL_GET_HCD_DRIVERKEY_NAME(2) failed");

			break;
		}

		// Convert and save to MultiByteString

		HCDriverKeyName = WideStrToMultiStr(driverKeyNamePtr->DriverKeyName);

	}while(FALSE);

	if(driverKeyNamePtr)
	{
		free(driverKeyNamePtr);
	}

	UT_LOG("[GetHCDriverKeyName]Exit HCDriverKeyName = %s", HCDriverKeyName);

	return HCDriverKeyName;
}

/*
DESCRIPTION:

  Get the DriverKeyName.

ARGUMENTS:

  [IN] hHubDevice - Handle to the Hub Device

  [IN] connIndex  - Port number (Connection Index)

RETURN:

  [OUT] driverKeyNameStr - Pointer to DriverKeyName
*/
PCHAR CUSBView::GetDriverKeyName(HANDLE hHubDevice, ULONG connIndex)
{
	BOOL retVal;
	DWORD retBytes = 0, dkSize = 0;
	USB_NODE_CONNECTION_DRIVERKEY_NAME driverKeyName;
	PUSB_NODE_CONNECTION_DRIVERKEY_NAME driverKeyNamePtr = NULL;
	PCHAR driverKeyNameStr = NULL;

	UT_LOG("[GetDriverKeyName]Enter");

	do
	{
		// Get required size for driverKeyName

		driverKeyName.ConnectionIndex = connIndex;
		driverKeyName.ActualLength = sizeof(USB_NODE_CONNECTION_DRIVERKEY_NAME);

		UT_LOG("[GetDriverKeyName]Send IOCTL_USB_GET_NODE_CONNECTION_DRIVERKEY_NAME(1)");

		retVal = DeviceIoControl(hHubDevice,
			IOCTL_USB_GET_NODE_CONNECTION_DRIVERKEY_NAME,
			&driverKeyName,
			sizeof(driverKeyName),
			&driverKeyName,
			sizeof(driverKeyName),
			&retBytes,
			NULL);

		if(FALSE == retVal)
		{
			UT_LOG("[GetDriverKeyName]DeviceIoControl \
				IOCTL_USB_GET_NODE_CONNECTION_DRIVERKEY_NAME(1) failed : %d", GetLastError());

			// Break commented in build #75 to fix issue while enumerating
			// devices connected to USB 3.0 HCI
			// break;
		}
		else
		{
			UT_LOG("[GetDriverKeyName]Return IOCTL_USB_GET_NODE_CONNECTION_DRIVERKEY_NAME(1)");
		}

		// Code commented in build #75
		//if(driverKeyName.ActualLength < sizeof(driverKeyName))
		//{
		//	UT_LOG("[GetHCDriverKeyName]driverKeyName length error");
		//	break;
		//}

		if(driverKeyName.ActualLength <= sizeof(USB_NODE_CONNECTION_DRIVERKEY_NAME))
		{
			driverKeyName.ActualLength = 1024;
		}

		// Allocate memory
		
		dkSize = driverKeyName.ActualLength;
		driverKeyNamePtr = (PUSB_NODE_CONNECTION_DRIVERKEY_NAME) malloc(dkSize);

		if(NULL == driverKeyNamePtr)
		{
			UT_LOG("[GetDriverKeyName]malloc(driverKeyNamePtr) failed");
			break;
		}

		// Get driverKeyName

		driverKeyNamePtr->ConnectionIndex = connIndex;

		UT_LOG("[GetDriverKeyName]Send IOCTL_USB_GET_NODE_CONNECTION_DRIVERKEY_NAME(2)");

		retVal = DeviceIoControl(hHubDevice,
			IOCTL_USB_GET_NODE_CONNECTION_DRIVERKEY_NAME,
			driverKeyNamePtr,
			dkSize,
			driverKeyNamePtr,
			dkSize,
			&retBytes,
			NULL);

		UT_LOG("[GetDriverKeyName]Return IOCTL_USB_GET_NODE_CONNECTION_DRIVERKEY_NAME(2)");

		if(FALSE == retVal)
		{
			UT_LOG("[GetHCDriverKeyName]DeviceIoControl \
				IOCTL_GET_HCD_DRIVERKEY_NAME(2) failed");

			break;
		}

		// Convert and save to MultiByteString

		driverKeyNameStr = WideStrToMultiStr(driverKeyNamePtr->DriverKeyName);

	}while(FALSE);

	if(driverKeyNamePtr)
	{
		free(driverKeyNamePtr);
	}
	
	UT_LOG("[GetDriverKeyName]Exit driverKeyNameStr = %s", driverKeyNameStr);

	return driverKeyNameStr;
}

/*
DESCRIPTION:

  Get the external device name.
  
  This function is used to get the symbolic
  link name of any external hub. This fails 
  if used for any external device.

ARGUMENTS:

  [IN] hHubDevice - Handle to the hub (Parent)

  [IN] connIndex  - Port number (Connection Index)

RETURN:

  [OUT] extDevNameStr - Pointer to external device name
*/
PCHAR CUSBView::GetExtDevName(HANDLE hHubDevice, ULONG connIndex)
{
	BOOL retVal;
	DWORD retBytes = 0, ehSize = 0;
	USB_NODE_CONNECTION_NAME extHubName;
	PUSB_NODE_CONNECTION_NAME extHubNamePtr = NULL;
	PCHAR extDevNameStr = NULL;

	UT_LOG("[GetExtDevName]Enter");

	do
	{
		// Get required size for driverKeyName

		extHubName.ConnectionIndex = connIndex;

		UT_LOG("[GetExtDevName]Send IOCTL_USB_GET_NODE_CONNECTION_NAME(1)");

		retVal = DeviceIoControl(hHubDevice,
			IOCTL_USB_GET_NODE_CONNECTION_NAME,
			&extHubName,
			sizeof(extHubName),
			&extHubName,
			sizeof(extHubName),
			&retBytes,
			NULL);

		UT_LOG("[GetExtDevName]Return IOCTL_USB_GET_NODE_CONNECTION_NAME(1)");

		if(FALSE == retVal)
		{
			UT_LOG("[GetExtDevName]DeviceIoControl \
				IOCTL_USB_GET_NODE_CONNECTION_NAME(1) failed");

			break;
		}

		if(extHubName.ActualLength < sizeof(extHubName))
		{
			UT_LOG("[GetExtDevName]driverKeyName length error");

			break;
		}

		// Allocate memory
		
		ehSize = extHubName.ActualLength;
		extHubNamePtr = (PUSB_NODE_CONNECTION_NAME) malloc(ehSize);

		if(NULL == extHubNamePtr)
		{
			UT_LOG("[GetExtDevName]malloc(extHubNamePtr) failed");
			break;
		}

		// Clean

		memset(extHubNamePtr, 0, ehSize);

		// Get driverKeyName

		extHubNamePtr->ConnectionIndex = connIndex;

		UT_LOG("[GetExtDevName]Send IOCTL_USB_GET_NODE_CONNECTION_NAME(2)");

		retVal = DeviceIoControl(hHubDevice,
			IOCTL_USB_GET_NODE_CONNECTION_NAME,
			extHubNamePtr,
			ehSize,
			extHubNamePtr,
			ehSize,
			&retBytes,
			NULL);

		UT_LOG("[GetExtDevName]Return IOCTL_USB_GET_NODE_CONNECTION_NAME(2)");

		if(FALSE == retVal)
		{
			UT_LOG("[GetExtDevName]DeviceIoControl \
				IOCTL_USB_GET_NODE_CONNECTION_NAME(2) failed");

			break;
		}

		// Convert and save to MultiByteString

		extDevNameStr = WideStrToMultiStr(extHubNamePtr->NodeName);

	}while(FALSE);

	if(extHubNamePtr)
	{
		free(extHubNamePtr);
	}

	UT_LOG("[GetExtDevName]Exit extDevNameStr = %s", extDevNameStr);

	return extDevNameStr;
}

/*
DESCRIPTION:

  Get Device Detailed Info from the driver key name.
  This function gets the following device details:

	  1. Device Description
	  2. Hardware ID
	  3. Setup Class
	  4. Class Guid
	  5. PDO Name
	  6. Service Name

ARGUMENTS:

  [IN] driverKeyName - Driver key name

  [IN] deviceDetails - Points to DEVICE_DETAILS structure

RETURN:

  BOOL
*/
BOOL CUSBView::GetDeviceDetails(PCHAR driverKeyName, PDEVICE_DETAILS deviceDetails)
{
	BOOL retVal = FALSE;
	HDEVINFO hDeviceInfo;
	DWORD index = 0;
	SP_DEVINFO_DATA deviceInfoData;

	CHAR tmpDiverKeyName[MAX_PATH];

	UT_LOG("[GetDeviceDetails]Enter");

	do
	{
		// Create deviceInfo set, including all devices

		hDeviceInfo = SetupDiGetClassDevs(
			NULL,
			NULL,
			NULL,
			(DIGCF_PRESENT | DIGCF_ALLCLASSES));

		if(INVALID_HANDLE_VALUE == hDeviceInfo)
		{
			UT_LOG("[GetDeviceDetails]SetupDiGetClassDevs failed");

			break;
		}

		deviceInfoData.cbSize = sizeof(SP_DEVINFO_DATA);
		
		for(index = 0; TRUE; index++)
		{
			// Enumerate next device in the list

			retVal =  SetupDiEnumDeviceInfo(hDeviceInfo,
				index,
				&deviceInfoData);

			if(FALSE == retVal)				
			{
				UT_LOG("[GetDeviceDetails]SetupDiEnumDeviceInfo failed");
				break;
			}

			// Get driver key name

			retVal = SetupDiGetDeviceRegistryProperty(hDeviceInfo,
				&deviceInfoData,
				SPDRP_DRIVER,
				NULL,
				(PBYTE)tmpDiverKeyName,
				MAX_PATH,
				NULL);

			if(FALSE == retVal)
			{
				UT_LOG("[GetDeviceDetails]\
					SetupDiGetDeviceRegistryProperty Failed");
				continue;
			}

			// Compare driver key name

			if(0 != _stricmp(driverKeyName, tmpDiverKeyName))
			{
				// No match, continue with the next device

				continue;
			}

			// Device corresponding to the driverKeyName found!
			// Now, collect device details
			{
				// Device Description

				retVal = SetupDiGetDeviceRegistryProperty(hDeviceInfo,
					&deviceInfoData,
					SPDRP_DEVICEDESC,
					NULL,
					(PBYTE)deviceDetails->deviceDesc,
					MAX_PATH,
					NULL);

				if(FALSE == retVal)
				{
					UT_LOG("[GetDeviceDetails]\
						SetupDiGetDeviceRegistryProperty(SPDRP_DEVICEDESC) Failed");

					break;
				}

				// Hardware ID

				retVal = SetupDiGetDeviceRegistryProperty(hDeviceInfo,
					&deviceInfoData,
					SPDRP_HARDWAREID,
					NULL,
					(PBYTE)deviceDetails->hardwareId,
					MAX_PATH,
					NULL);

				if(FALSE == retVal)
				{
					UT_LOG("[GetDeviceDetails]\
						SetupDiGetDeviceRegistryProperty(SPDRP_HARDWAREID) Failed");

					// Proceed irrespective of failure
				}

				// Setup Class

				retVal = SetupDiGetDeviceRegistryProperty(hDeviceInfo,
					&deviceInfoData,
					SPDRP_CLASS,
					NULL,
					(PBYTE)deviceDetails->setupClass,
					MAX_PATH,
					NULL);

				if(FALSE == retVal)
				{
					UT_LOG("[GetDeviceDetails]\
						SetupDiGetDeviceRegistryProperty(SPDRP_CLASS) Failed");

					// Proceed irrespective of failure
				}

				// Class Guid

				retVal = SetupDiGetDeviceRegistryProperty(hDeviceInfo,
					&deviceInfoData,
					SPDRP_CLASSGUID,
					NULL,
					(PBYTE)deviceDetails->classGuid,
					MAX_PATH,
					NULL);

				if(FALSE == retVal)
				{
					UT_LOG("[GetDeviceDetails]\
						SetupDiGetDeviceRegistryProperty(SPDRP_CLASSGUID) Failed");

					// Proceed irrespective of failure
				}

				// PDO Name

				retVal = SetupDiGetDeviceRegistryProperty(hDeviceInfo,
					&deviceInfoData,
					SPDRP_PHYSICAL_DEVICE_OBJECT_NAME,
					NULL,
					(PBYTE)deviceDetails->pdoName,
					MAX_PATH,
					NULL);

				if(FALSE == retVal)
				{
					UT_LOG("[GetDeviceDetails]\
						SetupDiGetDeviceRegistryProperty\
						(SPDRP_PHYSICAL_DEVICE_OBJECT_NAME) Failed");

					// Proceed irrespective of failure
				}

				// Service Name

				retVal = SetupDiGetDeviceRegistryProperty(hDeviceInfo,
					&deviceInfoData,
					SPDRP_SERVICE,
					NULL,
					(PBYTE)deviceDetails->serviceName,
					MAX_PATH,
					NULL);

				if(FALSE == retVal)
				{
					UT_LOG("[GetDeviceDetails]\
						SetupDiGetDeviceRegistryProperty \
						(SPDRP_SERVICE) Failed");

					// Proceed irrespective of failure
				}

				retVal = TRUE;
			}
			// No need to continue
			break;
		}
	}
	while(FALSE);

	UT_LOG("[GetDeviceDetails]Exit retVal = %X", retVal);

	return retVal;
}

/*
DESCRIPTION:

  Get Device Desc string from the driver key name

ARGUMENTS:

  [IN] driverKeyName - Driver key name

RETURN:

  [OUT] deviceDesc - Device descriptor string

TODO:

  Currently implemented using routines in cfgmgr32.lib
  Rewrite using SetupDi Calls

*/
PCHAR CUSBView::DriverKeyNameToDeviceDesc(PCHAR driverKeyName)
{
	PCHAR deviceDesc = NULL;
	DEVINST devInst, devInstNext;
	CONFIGRET cr;
	BOOL walkDone = FALSE;
	ULONG len = 0;

	UT_LOG("[DriverKeyNameToDeviceDesc]Enter");

	do
	{
		// Allocate memory for deviceDesc

		deviceDesc = (PCHAR) malloc(DEVICE_DESC_MAX_SIZE);

		if(NULL == deviceDesc)
		{
			UT_LOG("[DriverKeyNameToDeviceDesc]malloc(deviceDesc) failed");

			break;
		}

		// Get root dev node

		cr = CM_Locate_DevNode(&devInst, NULL, 0);

		if(cr != CR_SUCCESS)
		{
			UT_LOG("[DriverKeyNameToDeviceDesc]CM_Locate_DevNode failed");

			break;
		}

		// Perform depth first search on DevNode for a match
		// for driverKeyName

		while(!walkDone)
		{
		
			// Get driverKeyName 

			len = DEVICE_DESC_MAX_SIZE;

			cr = CM_Get_DevNode_Registry_Property(devInst,
				CM_DRP_DRIVER,
				NULL,
				deviceDesc,
				&len,
				0);

			if((CR_SUCCESS == cr) && (0 == _stricmp(driverKeyName, deviceDesc)))
			{
				// DevNode matched driverKeyName
				// Now get the deviceDesc

				len = DEVICE_DESC_MAX_SIZE;

				cr = CM_Get_DevNode_Registry_Property(devInst,
					CM_DRP_DEVICEDESC,
					NULL,
					deviceDesc,
					&len,
					0);

				if(CR_SUCCESS != cr)
				{
					UT_LOG("[DriverKeyNameToDeviceDesc]\
						CM_Get_DevNode_Registry_Property CM_DRP_DEVICEDESC failed");
				}
				
				break;
			}

			// Current DevNode did not match driverKeyName
			// Go down a level to the first child.

			cr = CM_Get_Child(&devInstNext,
				devInst,
				0);

			if(CR_SUCCESS == cr)
			{
				devInst = devInstNext;
				continue;
			}

			// Can't go down any further, go across to the next sibling.  If
			// there are no more siblings, go back up until there is a sibling.
			// If we can't go up any further, we're back at the root and we're
			// done.
			
			while(TRUE)
			{
				// Get Sibling

				cr = CM_Get_Sibling(&devInstNext,
									devInst,
									0);

				if (CR_SUCCESS == cr)
				{
					devInst = devInstNext;
					break;
				}

				// No Siblings, So go up one level

				cr = CM_Get_Parent(&devInstNext,
								   devInst,
								   0);


				if (CR_SUCCESS == cr)
				{
					devInst = devInstNext;
				}
				else
				{
					// We have reached the root DevNode
					// & Failed to find a match for driverKeyName

					walkDone = TRUE;
					break;
				}
			}
		}

	}while(FALSE);

	if(CR_SUCCESS != cr)
	{
		if(deviceDesc)
		{
			free(deviceDesc);
			deviceDesc = NULL;
		}
	}
	
	UT_LOG("[DriverKeyNameToDeviceDesc]Exit deviceDesc = %s", deviceDesc);

	return deviceDesc;
}

/*
DESCRIPTION:

  Get driver service name from the driver key name

ARGUMENTS:

  [IN] driverKeyName - Driver key name

RETURN:

  [OUT] deviceDesc - Device descriptor string

TODO:

  Currently implemented using routines in cfgmgr32.lib
  Rewrite using SetupDi Calls

*/
PCHAR CUSBView::DriverKeyNameToServiceName(PCHAR driverKeyName)
{
	PCHAR serviceName = NULL;
	DEVINST devInst, devInstNext;
	CONFIGRET cr;
	BOOL walkDone = FALSE;
	ULONG len = 0;

	UT_LOG("[DriverKeyNameToServiceName]Enter");

	do
	{
		// Allocate memory for deviceDesc

		serviceName = (PCHAR) malloc(MAX_PATH);

		if(NULL == serviceName)
		{
			UT_LOG("[DriverKeyNameToServiceName]malloc(deviceDesc) failed");

			break;
		}

		// Get root dev node

		cr = CM_Locate_DevNode(&devInst, NULL, 0);

		if(cr != CR_SUCCESS)
		{
			UT_LOG("[DriverKeyNameToServiceName]CM_Locate_DevNode failed");

			break;
		}

		// Perform depth first search on DevNode for a match
		// for driverKeyName

		while(!walkDone)
		{
		
			// Get driverKeyName 

			len = MAX_PATH;

			cr = CM_Get_DevNode_Registry_Property(devInst,
				CM_DRP_DRIVER,
				NULL,
				serviceName,
				&len,
				0);

			if((CR_SUCCESS == cr) && (0 == _stricmp(driverKeyName, serviceName)))
			{
				// DevNode matched driverKeyName
				// Now get the serviceName

				len = DEVICE_DESC_MAX_SIZE;

				cr = CM_Get_DevNode_Registry_Property(devInst,
					CM_DRP_SERVICE,
					NULL,
					serviceName,
					&len,
					0);

				if(CR_SUCCESS != cr)
				{
					UT_LOG("[DriverKeyNameToServiceName]\
						CM_Get_DevNode_Registry_Property CM_DRP_DEVICEDESC failed");
				}
				
				break;
			}

			// Current DevNode did not match driverKeyName
			// Go down a level to the first child.

			cr = CM_Get_Child(&devInstNext,
				devInst,
				0);

			if(CR_SUCCESS == cr)
			{
				devInst = devInstNext;
				continue;
			}

			// Can't go down any further, go across to the next sibling.  If
			// there are no more siblings, go back up until there is a sibling.
			// If we can't go up any further, we're back at the root and we're
			// done.
			
			while(TRUE)
			{
				// Get Sibling

				cr = CM_Get_Sibling(&devInstNext,
									devInst,
									0);

				if (CR_SUCCESS == cr)
				{
					devInst = devInstNext;
					break;
				}

				// No Siblings, So go up one level

				cr = CM_Get_Parent(&devInstNext,
								   devInst,
								   0);


				if (CR_SUCCESS == cr)
				{
					devInst = devInstNext;
				}
				else
				{
					// We have reached the root DevNode
					// & Failed to find a match for driverKeyName

					walkDone = TRUE;
					break;
				}
			}
		}

	}while(FALSE);

	if(CR_SUCCESS != cr)
	{
		if(serviceName)
		{
			free(serviceName);
			serviceName = NULL;
		}
	}
	
	UT_LOG("[DriverKeyNameToServiceName]Exit serviceName = %s", serviceName);

	return serviceName;
}

/*
DESCRIPTION:

  Get the name of the root hub for the given
  host controller

ARGUMENTS:

  [IN] hHCDevice - Handle to host controller

RETURN:

  [OUT] rootHubStr - Points to root hub name

*/
PCHAR CUSBView::GetRootHubName(HANDLE hHCDevice)
{
	BOOL retVal;
	DWORD retBytes = 0;
	DWORD rhSize = 0;

	PCHAR rootHubStr = NULL;
	USB_ROOT_HUB_NAME rootHubName;
	PUSB_ROOT_HUB_NAME rootHubNamePtr = NULL;

	UT_LOG("[GetRootHubName]Enter");

	do
	{
		// Get length of the root hub name

		UT_LOG("[GetRootHubName]Send IOCTL_USB_GET_ROOT_HUB_NAME(1)");

		retVal = DeviceIoControl(hHCDevice,
			IOCTL_USB_GET_ROOT_HUB_NAME,
			0,
			0,
			&rootHubName,
			sizeof(rootHubName),
			&retBytes,
			NULL);

		UT_LOG("[GetRootHubName]Return IOCTL_USB_GET_ROOT_HUB_NAME(1)");

		if(FALSE == retVal)
		{
			UT_LOG("[GetRootHubName]DeviceIoControl \
				IOCTL_USB_GET_ROOT_HUB_NAME failed");

			break;
		}

		// Get size required for root hub name

		rhSize = rootHubName.ActualLength;

		// Allocate memory

		rootHubNamePtr = (PUSB_ROOT_HUB_NAME) malloc(rhSize);

		if(NULL == rootHubNamePtr)
		{
			UT_LOG("[GetRootHubName]malloc(rootHubNamePtr) failed");

			break;
		}

		// Get the root hub name

		UT_LOG("[GetRootHubName]Send IOCTL_USB_GET_ROOT_HUB_NAME(2)");

		retVal = DeviceIoControl(hHCDevice,
			IOCTL_USB_GET_ROOT_HUB_NAME,
			NULL,
			0,
			rootHubNamePtr,
			rhSize,
			&retBytes,
			NULL);

		UT_LOG("[GetRootHubName]Return IOCTL_USB_GET_ROOT_HUB_NAME(2)");

		if(FALSE == retVal)
		{
			UT_LOG("[GetRootHubName]DeviceIoControl \
				IOCTL_USB_GET_ROOT_HUB_NAME failed");

			break;
		}

		// Convert and save to MultiByteString

		rootHubStr = WideStrToMultiStr(rootHubNamePtr->RootHubName);

	}while(FALSE);

	if(rootHubNamePtr)
	{
		free(rootHubNamePtr);
	}

	UT_LOG("[GetRootHubName]Exit rootHubStr = %s", rootHubStr);

	return rootHubStr;	
}

/*
DESCRIPTION:

  Enumerate Hub and Ports in Hub

ARGUMENTS:

  [IN] hParent		  - Handle to the parent tree item

  [IN] hubName		  - Points to hub name

  [IN] hubDesc		  - Points to hub description string

  [IN] connectionInfo - NULL if Root Hub, else connection info
						of an external Hub

  [IN] configDesc	  - NULL if Root Hub, else configuration 
						descriptor of an external Hub

  [IN] configDescLen  - Length of the configuration descriptor

  [IN] stringDesc	  - String Descriptor

  [IN] hInsertAfter	  - Hub is inserted after this item.

RETURN:

  [OUT] BOOL

*/
BOOL CUSBView::EnumerateHub(HTREEITEM hParent, 
							PCHAR hubName, 
							PCHAR hubDesc,
							PUSB_NODE_CONNECTION_INFORMATION_EX connectionInfo,
							PUSB_DESCRIPTOR_REQUEST configDesc,
							ULONG configDescLen,
							PSTRING_DESCRIPTOR_NODE stringDesc,
							HTREEITEM hInsertAfter)
{
	BOOL retVal = TRUE;
	BOOL tempRetVal = FALSE;
	HANDLE hHubDevice;
	DWORD retBytes = 0;
	PUSB_NODE_INFORMATION hubInfo = NULL;
	CHAR deviceName[MAX_PATH];
	
	PUSBDEVICEINFO usbDeviceInfo = NULL;
	HTREEITEM newNode;

	CDeviceClassManager devClassManager;

	UT_LOG("[EnumerateHub]Enter");

	do
	{
		strcpy_s(deviceName, sizeof(deviceName), "\\\\.\\");
		strcat_s(deviceName, sizeof(deviceName), hubName);

		// Open hub device

		hHubDevice = CreateFile(deviceName,
			GENERIC_WRITE,
			FILE_SHARE_WRITE,
			NULL,
			OPEN_EXISTING,
			0,
			NULL);

		if(INVALID_HANDLE_VALUE == hHubDevice)
		{
			UT_LOG("[EnumerateHub]CreateFile failed");

			retVal = FALSE;
			break;
		}

		// Allocate hubInfo
		
		hubInfo = (PUSB_NODE_INFORMATION)malloc(sizeof(USB_NODE_INFORMATION));

		if(NULL == hubInfo)
		{
			UT_LOG("[EnumerateHub]malloc(hubInfo) failed");

			retVal = FALSE;
			break;
		}

		// Clean hubInfo

		memset(hubInfo, 0, sizeof(USB_NODE_INFORMATION));

		// Query the hub for USB_NODE_INFORMATION

		UT_LOG("[EnumerateHub]Send IOCTL_USB_GET_NODE_INFORMATION");

		retVal = DeviceIoControl(hHubDevice,
			IOCTL_USB_GET_NODE_INFORMATION,
			hubInfo,
			sizeof(USB_NODE_INFORMATION),
			hubInfo,
			sizeof(USB_NODE_INFORMATION),
			&retBytes,
			NULL);

		UT_LOG("[EnumerateHub]Return IOCTL_USB_GET_NODE_INFORMATION");

		if(FALSE == retVal)
		{
			UT_LOG("[EnumerateHub]DeviceIoControl \
				IOCTL_USB_GET_NODE_INFORMATION failed");

			retVal = FALSE;
			break;
		}

		// Allocate memory for usbDeviceInfo

		usbDeviceInfo = (PUSBDEVICEINFO) malloc(sizeof(USBDEVICEINFO));

		if(NULL == usbDeviceInfo)
		{
			UT_LOG("[EnumerateHub]\
				malloc(usbDeviceInfo) failed");

			retVal = FALSE;
			break;
		}

		// Clean

		memset(usbDeviceInfo, 0, sizeof(USBDEVICEINFO));
		
		//-------------------------------
		// Init tree node
		//-------------------------------

		usbDeviceInfo->devType = UsbHubDevice;

		usbDeviceInfo->hubInfo = hubInfo;

		usbDeviceInfo->configDesc = configDesc;

		usbDeviceInfo->connectionInfo = connectionInfo;

		// Added in V2.7, Dec 2011
		usbDeviceInfo->stringDescs = stringDesc;

		// Added on May 20, 2007 in V2.0
		// Get device class information

		#ifdef DEVICE_CLASS_DECODING_ENABLED
		{
			if(connectionInfo)
			{
				devClassManager.GetDeviceClassInfo(
					&connectionInfo->DeviceDescriptor,
					NULL, 
					0,
					&usbDeviceInfo->devClassInfo);
			}
		}
		#endif

		//---------------------------------------
		// Save symbolic link name in tree node 
		//---------------------------------------

		usbDeviceInfo->symbolicLinkName = (PCHAR)malloc(
			strlen(deviceName) + 1);

		memcpy(usbDeviceInfo->symbolicLinkName,
			deviceName,
			strlen(deviceName));

		usbDeviceInfo->symbolicLinkName[strlen(deviceName)] = '\0';

		//-----------------------------
		// Save NT Device Name
		//-----------------------------

		GetNTDeviceName((deviceName+4), &usbDeviceInfo->deviceName);

		//-----------------------------
		// Save hub desc in tree node 
		//-----------------------------

		memcpy(usbDeviceInfo->deviceDetails.deviceDesc,
			hubDesc,
			strlen(hubDesc));

		usbDeviceInfo->deviceDetails.deviceDesc[strlen(hubDesc)] = '\0';

		//------------------------------------
		// Add node to tree
		//------------------------------------

		newNode = AddLeafToDeviceTree(hParent, 
			(LPARAM)usbDeviceInfo,
			usbDeviceInfo->deviceDetails.deviceDesc,
			hInsertAfter);
		
		// Enumerate ports of this hub

		tempRetVal = EnumerateHubPorts(newNode,
			hHubDevice, 
			hubInfo->u.HubInformation.HubDescriptor.bNumberOfPorts);

	}while(FALSE);

	// Cleanup

	if(INVALID_HANDLE_VALUE != hHubDevice)
	{
		CloseHandle(hHubDevice);
	}

	if(FALSE == retVal)
	{
		if(usbDeviceInfo)
		{
			// Added in V2.7, Dec 2011

			if(usbDeviceInfo->stringDescs)
			{
				PSTRING_DESCRIPTOR_NODE nextDesc = NULL;
				PSTRING_DESCRIPTOR_NODE stringDescs = usbDeviceInfo->stringDescs;

				do 
				{
					nextDesc = stringDescs->Next;
					free(stringDescs);
					stringDescs = nextDesc;
				}while(stringDescs);
			}

			free(usbDeviceInfo);
			usbDeviceInfo = NULL;
		}

		if(hubInfo)
		{
			free(hubInfo);
			hubInfo = NULL;
		}

		if(connectionInfo)
		{
			free(connectionInfo);
			connectionInfo = NULL;
		}

		if(configDesc)
		{
			free(configDesc);
			configDesc = NULL;
		}
	}

	UT_LOG("[EnumerateHub]Exit retVal = %d", retVal);

	return retVal;
}

/*
DESCRIPTION:

  Enumerate Ports in the given Hub

ARGUMENTS:

  [IN] hParent	  - Handle to the tree item 
 
  [IN] hHubDevice - Handle to the Hub

  [IN] numPorts	  - Number of ports

RETURN:

  [OUT] BOOL

*/
BOOL CUSBView::EnumerateHubPorts(HTREEITEM hParent, HANDLE hHubDevice, ULONG numPorts)
{
	ULONG index;
	BOOL retVal = TRUE;
	BOOL tempRetVal;

	// Note:
	// Port indices are 1 based

	for(index = 1; index <= numPorts; index++)
	{
		tempRetVal = EnumeratePort(hParent, TVI_LAST, hHubDevice, index);
	}

	return retVal;
}

/*
DESCRIPTION:

  Enumerate given port of a hub

ARGUMENTS:

  [IN] hParent		- Handle to the tree item 

  [IN] hInsertAfter - Handle to the child item after which to insert
 
  [IN] hHubDevice	- Handle to the Hub

  [IN] portNumber	- Connection index

RETURN:

  [OUT] BOOL 

*/
BOOL CUSBView::EnumeratePort(HTREEITEM hParent, 
							 HTREEITEM hInsertAfter,
							 HANDLE hHubDevice, 
							 ULONG portNumber)
{
	BOOL retVal = FALSE;
	BOOL deviceEnumFailed = FALSE;

	PUSB_DESCRIPTOR_REQUEST configDesc = NULL;
	PSTRING_DESCRIPTOR_NODE stringDesc = NULL;
	ULONG configDescLen = 0;

	PUSB_NODE_CONNECTION_INFORMATION_EX usbConnectionInfo = NULL;

	PCHAR driverKeyName = NULL;
	PCHAR extHubName = NULL;
	CHAR deviceDesc[MAX_PATH];
	CHAR driverPathName[MAX_PATH];
	CHAR symLinkName[MAX_PATH];

	PUSBDEVICEINFO usbDeviceInfo = NULL;
	HTREEITEM newNode;
	CHAR portDesc[MAX_PATH];
	PCHAR usbDeviceDesc = NULL;

	CDeviceClassManager devClassManager;

	UT_LOG("[EnumeratePort]Enter");

	do
	{
		// Get ConnectionInfo

		retVal = GetNodeConnectionInformation(hHubDevice, 
			portNumber, 
			&usbConnectionInfo);

		if(FALSE == retVal)
		{
			UT_LOG("[EnumeratePort]GetNodeConnectionInformation failed");

			break;
		}

		// Allocate memory for usbDeviceInfo

		usbDeviceInfo = (PUSBDEVICEINFO) malloc(sizeof(USBDEVICEINFO));

		if(NULL == usbDeviceInfo)
		{
			UT_LOG("[EnumeratePort]\
				malloc(usbDeviceInfo) failed");

			free(usbConnectionInfo);
			retVal = FALSE;
			break;
		}

		// Clean

		memset(usbDeviceInfo, 0, sizeof(USBDEVICEINFO));

		do
		{
			//
			// If device is connected to this port
			//
			if(DeviceConnected == usbConnectionInfo->ConnectionStatus)
			{
				// Get driver key name

				driverKeyName = GetDriverKeyName(hHubDevice, portNumber);

				if(driverKeyName)
				{
					// Get Device Details

					retVal = GetDeviceDetails(driverKeyName, 
						&usbDeviceInfo->deviceDetails);

					if(!retVal)
					{
						deviceEnumFailed = TRUE;
						break;
					}

					// Copy device description

					strcpy_s(deviceDesc, sizeof(deviceDesc),
						usbDeviceInfo->deviceDetails.deviceDesc);
				}
				else
				{
					deviceEnumFailed = TRUE;
					break;
				}

				// Get Configuration Descriptor

				configDesc = GetConfigurationDescriptor(hHubDevice, 
					portNumber, &configDescLen);

				// Code added in V2.7, Dec 2011
				// Get String Descriptors

				if(configDesc && usbConnectionInfo &&
					AreThereStringDescriptors(&usbConnectionInfo->DeviceDescriptor,
					(PUSB_CONFIGURATION_DESCRIPTOR)(configDesc + 1)))
				{
					stringDesc = GetAllStringDescriptors(hHubDevice,
						portNumber, &usbConnectionInfo->DeviceDescriptor,
						(PUSB_CONFIGURATION_DESCRIPTOR)(configDesc + 1));
				}
				
				// Check if the device is a hub

				if(usbConnectionInfo->DeviceIsHub)
				{
					// Device is a hub. Get its name

					extHubName = GetExtDevName(hHubDevice, portNumber);

					if(extHubName)
					{
						// usbDeviceInfo is not needed as it will 
						// created in EnuerateHub function

						if(usbDeviceInfo)
						{
							free(usbDeviceInfo);
							usbDeviceInfo = NULL;
						}

						// Enumerate hub

						if(deviceDesc)
						{
							retVal = EnumerateHub(hParent,
								extHubName, 
								deviceDesc, 
								usbConnectionInfo, 
								configDesc,
								configDescLen,
								stringDesc,
								hInsertAfter);
						}
						else
						{
							retVal = EnumerateHub(hParent, 
								extHubName, 
								extHubName, 
								usbConnectionInfo, 
								configDesc,
								configDescLen,
								stringDesc,
								hInsertAfter);
						}

						if(!retVal)
						{
							configDesc = NULL;
							usbConnectionInfo = NULL;
						}

						free(extHubName);
						extHubName = NULL;
					}
					//
					// Added on June 27, 2007, V2.0 to fix memory leak
					// Hub enumeration Failed. 
					//
					else 
					{	
						deviceEnumFailed = TRUE;

						// Added in V2.7, Dec 2011
						
						if(configDesc)
						{
							free(configDesc);
							configDesc = NULL;
						}
						
						if(stringDesc)
						{
							free(stringDesc);
							stringDesc = NULL;
						}
					}		
				}
				else
				{
					usbDeviceInfo->devType = UsbDevice;

					usbDeviceInfo->connectionInfo = usbConnectionInfo;

					usbDeviceInfo->configDesc = configDesc;

					usbDeviceInfo->configDescLen = configDescLen;

					// Added in V2.7, Dec, 2011
					usbDeviceInfo->stringDescs = stringDesc;
					
					// Added on May 20, 2007 in V2.0
					// Get device class information

					#ifdef DEVICE_CLASS_DECODING_ENABLED
					{
						if(configDesc)
						{
							devClassManager.GetDeviceClassInfo(
								&usbConnectionInfo->DeviceDescriptor,
								(PUSB_CONFIGURATION_DESCRIPTOR)(configDesc + 1),
								configDescLen,
								&usbDeviceInfo->devClassInfo);
						}
					}
					#endif

					//----------------------------------------
					// Save "[port #portNumber] deviceDesc"
					// in tree node
					//----------------------------------------

					sprintf_s(usbDeviceInfo->deviceDetails.deviceDesc,
						sizeof(usbDeviceInfo->deviceDetails.deviceDesc),
						"port %d : %s\0", 
						portNumber, 
						deviceDesc);

					retVal = GetUSBDriverInfo(
							usbConnectionInfo->DeviceDescriptor.idVendor,
							usbConnectionInfo->DeviceDescriptor.idProduct,
							driverPathName,
							symLinkName);

					if(TRUE == retVal)
					{
						// NT device name
						
						GetNTDeviceName((symLinkName + 4), &usbDeviceInfo->deviceName);
					}
					else
					{
						UT_LOG("[EnumeratePort]GetUSBDriverBinaryPathName failed");
					}

					UT_LOG("[EnumeratePort]Adding Device = %s", 
						usbDeviceInfo->deviceDetails.deviceDesc);

					newNode = AddLeafToDeviceTree(hParent, 
						(LPARAM)usbDeviceInfo, 
						usbDeviceInfo->deviceDetails.deviceDesc,
						hInsertAfter);
				}
			}
		}
		while(FALSE);

		// If no device is connected to this port, 
		// Or if the enumeration of the connected device failed

		if(!usbConnectionInfo || (DeviceConnected != usbConnectionInfo->ConnectionStatus) || deviceEnumFailed)
		{
			//-----------------------------
			// Save "[port #index]
			// in the tree node
			//-----------------------------

			sprintf_s(portDesc, sizeof(portDesc), "port %d", portNumber);

			// Added on July 5, 2005 in v1.1 to display failed
			// enumeration status correctly

			// Display failure status if applicable

			if(usbConnectionInfo)
			{
				switch(usbConnectionInfo->ConnectionStatus)
				{
				case DeviceFailedEnumeration:
					sprintf_s(portDesc, sizeof(portDesc), "%s : Device Failed Enumeration", portDesc);
					break;
				case DeviceGeneralFailure:
					sprintf_s(portDesc, sizeof(portDesc), "%s : Device General Failure", portDesc);
					break;
				case DeviceCausedOvercurrent:
					sprintf_s(portDesc, sizeof(portDesc), "%s : Device Caused Overcurrent", portDesc);
					break;
				case DeviceNotEnoughPower:
					sprintf_s(portDesc, sizeof(portDesc), "%s : Device Not Enough Power", portDesc);
					break;
				case DeviceNotEnoughBandwidth:
					sprintf_s(portDesc, sizeof(portDesc), "%s : Device Not Enough Bandwidth", portDesc);
					break;
				case DeviceHubNestedTooDeeply:
					sprintf_s(portDesc, sizeof(portDesc), "%s : Device Hub Nested Too Deeply", portDesc);
					break;
				case DeviceInLegacyHub:
					sprintf_s(portDesc, sizeof(portDesc), "%s : Device In Legacy Hub", portDesc);
					break;
				}
			}

			if(!usbDeviceInfo)
			{
				usbDeviceInfo = (PUSBDEVICEINFO) malloc(sizeof(USBDEVICEINFO));
			}

			if(usbDeviceInfo)
			{
				memset(usbDeviceInfo, 0, sizeof(USBDEVICEINFO));

				usbDeviceInfo->devType = UsbPort;

				UT_LOG("[EnumeratePort]Device Enum Failed : %s", portDesc);

				newNode = AddLeafToDeviceTree(hParent, 
					(LPARAM)usbDeviceInfo, 
					portDesc,
					hInsertAfter);
			}

			if(usbConnectionInfo)
			{
				free(usbConnectionInfo);
				usbConnectionInfo = NULL;
			}
		}

		// Clean up

		if(driverKeyName)
		{
			free(driverKeyName);
			driverKeyName = NULL;
		}

		if(extHubName)
		{
			free(extHubName);
			extHubName = NULL;
		}
	}
	while(FALSE);

	UT_LOG("[EnumeratePort]Exit retVal = %d", retVal);

	return retVal;
}

/*
DESCRIPTION:

  Get Device Connection Information

ARGUMENTS:

  [IN]		hHubDevice			- Handle to parent Hub
  
  [IN]		portNumber			- Port index where device is connected

  [IN/OUT]	usbConnectionInfo	- Points to USB_NODE_CONNECTION_INFORMATION
  
RETURN:

  [OUT] BOOL

*/
BOOL CUSBView::GetNodeConnectionInformation(
								HANDLE hHubDevice, 
								ULONG portNumber,
								PUSB_NODE_CONNECTION_INFORMATION_EX *usbConnectionInfo)
{
	BOOL retVal = FALSE;
	DWORD retBytes = 0;
	ULONG usbConnectionInfoSize = 0;

	UT_LOG("[GetNodeConnectionInformation]Enter");

	do
	{
		// Allocate memory for connection info
		// Calculate memory required for connectionInfo
		//
		// Note:
		// 30 is the maximum number of endpoints

		usbConnectionInfoSize = sizeof(USB_NODE_CONNECTION_INFORMATION_EX) + \
			sizeof(USB_PIPE_INFO) * 30;

		*usbConnectionInfo = (PUSB_NODE_CONNECTION_INFORMATION_EX) \
			malloc(usbConnectionInfoSize);

		if(NULL == (*usbConnectionInfo))
		{
			UT_LOG("[GetNodeConnectionInformation]malloc(usbConnectionInfoEx) failed");

			retVal = FALSE;
			break;
		}

		// Query the hub for USB_NODE_CONNECTION_INFORMATION_EX
		// on port #index

		(*usbConnectionInfo)->ConnectionIndex = portNumber;

		UT_LOG("[GetNodeConnectionInformation]\
			Send IOCTL_USB_GET_NODE_CONNECTION_INFORMATION_EX");

		retVal = DeviceIoControl(hHubDevice,
			IOCTL_USB_GET_NODE_CONNECTION_INFORMATION_EX,
			*usbConnectionInfo,
			usbConnectionInfoSize,
			*usbConnectionInfo,
			usbConnectionInfoSize,
			&retBytes,
			NULL);

		UT_LOG("[GetNodeConnectionInformation]\
			Return IOCTL_USB_GET_NODE_CONNECTION_INFORMATION_EX");

		if(FALSE == retVal)
		{
			UT_LOG("[GetNodeConnectionInformation]DeviceIoControl\
				IOCTL_GET_USB_NODE_CONNECTION_INFORMATION_EX failed");

			// Try using IOCTL_GET_USB_NODE_CONNECTION_INFORMATION instead

			PUSB_NODE_CONNECTION_INFORMATION connectionInfo;
			ULONG nBytes = sizeof(USB_NODE_CONNECTION_INFORMATION) +
				sizeof(USB_PIPE_INFO) * 30;

			connectionInfo = (PUSB_NODE_CONNECTION_INFORMATION)malloc(nBytes);

			if(NULL == connectionInfo)
			{
				UT_LOG("[GetNodeConnectionInformation]malloc(usbConnectionInfo) failed");
				retVal = FALSE;
				free(*usbConnectionInfo);
				*usbConnectionInfo = NULL;
				break;
			}

			connectionInfo->ConnectionIndex = portNumber;

			retVal = DeviceIoControl(hHubDevice,
				IOCTL_USB_GET_NODE_CONNECTION_INFORMATION,
				connectionInfo,
				nBytes,
				connectionInfo,
				nBytes,
				&nBytes,
				NULL);

			if (!retVal)
			{
				UT_LOG("[GetNodeConnectionInformation]DeviceIoControl\
					IOCTL_GET_USB_NODE_CONNECTION_INFORMATION failed");

				free(connectionInfo);
				free(*usbConnectionInfo);
				*usbConnectionInfo = NULL;
				break;
			}

			// Copy USB_NODE_CONNECTION_INFORMATION into
			// USB_NODE_CONNECTION_INFORMATION_EX structure.

			(*usbConnectionInfo)->ConnectionIndex =
				connectionInfo->ConnectionIndex;

			(*usbConnectionInfo)->DeviceDescriptor =
				connectionInfo->DeviceDescriptor;

			(*usbConnectionInfo)->CurrentConfigurationValue =
				connectionInfo->CurrentConfigurationValue;

			(*usbConnectionInfo)->Speed =
				connectionInfo->LowSpeed ? UsbLowSpeed : UsbFullSpeed;

			(*usbConnectionInfo)->DeviceIsHub =
				connectionInfo->DeviceIsHub;

			(*usbConnectionInfo)->DeviceAddress =
				connectionInfo->DeviceAddress;

			(*usbConnectionInfo)->NumberOfOpenPipes =
				connectionInfo->NumberOfOpenPipes;

			(*usbConnectionInfo)->ConnectionStatus =
				connectionInfo->ConnectionStatus;

			memcpy(&(*usbConnectionInfo)->PipeList[0],
					&connectionInfo->PipeList[0],
					sizeof(USB_PIPE_INFO) * 30);

			free(connectionInfo);
		}
	}
	while(FALSE);

	UT_LOG("[GetNodeConnectionInformation]Exit");

	return retVal;
}

/*
DESCRIPTION:

  Get Configuration Descritor of the given device

ARGUMENTS:

  [IN]		hHubDevice	- Handle to parent Hub
  
  [IN]		connIndex	- Port index where device is connected

  [IN/OUT]	confDescLen	- Pointer to the variable receiving length of 
						  the returned configuration descriptor
  
RETURN:

  [OUT] Pointer to configuration descriptor (PUSB_DESCRIPTOR_REQUEST)

*/
PUSB_DESCRIPTOR_REQUEST CUSBView::GetConfigurationDescriptor(HANDLE hHubDevice,
															 ULONG connIndex,
															 PULONG configDescLen)
{
	ULONG nBytes;
	DWORD bytesRet;
	USHORT descriptorIndex = 0;
	BOOL retVal;

    UCHAR configDescReqBuf[sizeof(USB_DESCRIPTOR_REQUEST) +
                           sizeof(USB_CONFIGURATION_DESCRIPTOR)];

    PUSB_DESCRIPTOR_REQUEST configDescReq = NULL;
    PUSB_CONFIGURATION_DESCRIPTOR configDesc = NULL;

	UT_LOG("[GetConfigurationDescriptor]Enter");

	do
	{
		if(INVALID_HANDLE_VALUE == hHubDevice)
		{
			UT_LOG("[GetConfigurationDescriptor]Invalid handle (hHubDevice)");
			break;
		}

		// Request the Configuration Descriptor the first time using our
		// local buffer, which is just big enough for the Cofiguration
		// Descriptor itself.

		nBytes = sizeof(configDescReqBuf);

		configDescReq = (PUSB_DESCRIPTOR_REQUEST)configDescReqBuf;
		configDesc = (PUSB_CONFIGURATION_DESCRIPTOR)(configDescReq+1);

		// Clean

		memset(configDescReq, 0, nBytes);

		// Indicate the port from which the descriptor will be requested

		configDescReq->ConnectionIndex = connIndex;

		//-----------------------------------------------------------------------
		// USBHUB uses URB_FUNCTION_GET_DESCRIPTOR_FROM_DEVICE to process this
		// IOCTL_USB_GET_DESCRIPTOR_FROM_NODE_CONNECTION request.
		//
		// USBD will automatically initialize these fields:
		//     bmRequest = 0x80
		//     bRequest  = 0x06
		//
		// We must inititialize these fields:
		//     wValue    = Descriptor Type (high) and Descriptor Index (low byte)
		//     wIndex    = Zero (or Language ID for String Descriptors)
		//     wLength   = Length of descriptor buffer
		//
		//-----------------------------------------------------------------------

		configDescReq->SetupPacket.wValue = \
			(USB_CONFIGURATION_DESCRIPTOR_TYPE << 8) | descriptorIndex;

		configDescReq->SetupPacket.wLength = \
			(USHORT)(nBytes - sizeof(USB_DESCRIPTOR_REQUEST));

		// Issue the Get_Descriptor request.

		UT_LOG("[GetConfigurationDescriptor]\
			Send IOCTL_USB_GET_DESCRIPTOR_FROM_NODE_CONNECTION(1)");

		retVal = DeviceIoControl(hHubDevice,
							     IOCTL_USB_GET_DESCRIPTOR_FROM_NODE_CONNECTION,
								 configDescReq,
								 nBytes,
								 configDescReq,
								 nBytes,
								 &bytesRet,
								 NULL);

		UT_LOG("[GetConfigurationDescriptor]\
			Return IOCTL_USB_GET_DESCRIPTOR_FROM_NODE_CONNECTION(1)");

		if((FALSE == retVal) || (nBytes != bytesRet) || \
		   (configDesc->wTotalLength < sizeof(USB_CONFIGURATION_DESCRIPTOR)))
		{
			UT_LOG("[GetConfigurationDescriptor] \
				DeviceIoControl(IOCTL_USB_GET_DESCRIPTOR_FROM_NODE_CONNECTION) #1 failed");

			configDescReq = NULL;
			break;
		}

		// Request the entire Configuration Descriptor using a dynamically
		// allocated buffer which is sized big enough to hold the entire descriptor

		nBytes = sizeof(USB_DESCRIPTOR_REQUEST) + configDesc->wTotalLength;

		configDescReq = (PUSB_DESCRIPTOR_REQUEST)malloc(nBytes);

		if (configDescReq == NULL)
		{
			UT_LOG("[GetConfigurationDescriptor]malloc(configDescReq) failed");
			configDescReq = NULL;
			break;
		}

		// Added in V2.0.1 Build 34, Nov 9, 2007
		// configDescReq reset to zero, to fix bug which
		// fails getting configuration descriptor for some devices.

		memset(configDescReq, 0, nBytes);

		configDesc = (PUSB_CONFIGURATION_DESCRIPTOR)(configDescReq+1);

		// Indicate the port from which the descriptor will be requested
	
		configDescReq->ConnectionIndex = connIndex;

		//-----------------------------------------------------------------------
		// USBHUB uses URB_FUNCTION_GET_DESCRIPTOR_FROM_DEVICE to process this
		// IOCTL_USB_GET_DESCRIPTOR_FROM_NODE_CONNECTION request.
		//
		// USBD will automatically initialize these fields:
		//     bmRequest = 0x80
		//     bRequest  = 0x06
		//
		// We must inititialize these fields:
		//     wValue    = Descriptor Type (high) and Descriptor Index (low byte)
		//     wIndex    = Zero (or Language ID for String Descriptors)
		//     wLength   = Length of descriptor buffer
		//
		//-----------------------------------------------------------------------

		configDescReq->SetupPacket.wValue = \
			(USB_CONFIGURATION_DESCRIPTOR_TYPE << 8) | descriptorIndex;

		configDescReq->SetupPacket.wLength = \
			(USHORT)(nBytes - sizeof(USB_DESCRIPTOR_REQUEST));

		// Issue the get descriptor request.

		UT_LOG("[GetConfigurationDescriptor]\
			Send IOCTL_USB_GET_DESCRIPTOR_FROM_NODE_CONNECTION(2)");

		retVal = DeviceIoControl(hHubDevice,
								 IOCTL_USB_GET_DESCRIPTOR_FROM_NODE_CONNECTION,
								 configDescReq,
								 nBytes,
								 configDescReq,
								 nBytes,
								 &bytesRet,
								 NULL);

		UT_LOG("[GetConfigurationDescriptor]\
			Return IOCTL_USB_GET_DESCRIPTOR_FROM_NODE_CONNECTION(2)");

		if((FALSE == retVal) || (nBytes != bytesRet) || \
		   (configDesc->wTotalLength != (nBytes - sizeof(USB_DESCRIPTOR_REQUEST))))
		{
			UT_LOG("[GetConfigurationDescriptor] \
				DeviceIoControl(IOCTL_USB_GET_DESCRIPTOR_FROM_NODE_CONNECTION) #1 failed");

			free(configDescReq);
			configDescReq = NULL;

			break;
		}
		else
		{
			// Modified (sizeof(USB_DESCRIPTOR_REQUEST) substracted from nBytes)
			// in V2.2.7 Build 57 on Feb 23, 2009. (Reason)nBytes includes the size of 
			// USB_DESCRIPTOR_REQUEST in addition to Config Desc Len

			*configDescLen = nBytes - sizeof(USB_DESCRIPTOR_REQUEST);
		}
	}
	while(FALSE);

	UT_LOG("[GetConfigurationDescriptor]Exit configDescReq = %X", configDescReq);

	return configDescReq;
}

/*
DESCRIPTION:

  Get driver path name of the driver loaded for the device
  given the device (vid, pid)

ARGUMENTS:

  [IN]  idVendor    - Vendor ID
  
  [IN]  idProduct   - Product ID
  
  [OUT] driverPathName - Pointer to the string which receives
						 device driver binary path name
						 [Note:]
						 Assumed to be pointing to a string
						 array of size MAX_PATH

  [OUT] symLinkName	   - Pointer to the string which receives
						 device symboliclink name
						 [Note:]
						 Assumed to be pointing to a string
						 array of size MAX_PATH
RETURN:

  [OUT] BOOL

*/
BOOL CUSBView::GetUSBDriverInfo(USHORT idVendor, USHORT idProduct, 
							    PCHAR driverPathName, PCHAR symLinkName)
{
	BOOL retVal = FALSE;
	HDEVINFO hDeviceInfo;
	DWORD index = 0;
	SP_DEVINFO_DATA deviceInfoData;
	CHAR hardwareId[MAX_PATH];
	CHAR serviceName[MAX_PATH];
	int idVendorTemp = 0, idProductTemp = 0;

    SP_DEVICE_INTERFACE_DATA deviceInterfaceData;
    PSP_DEVICE_INTERFACE_DETAIL_DATA deviceInterfaceDetailData = NULL;
	DWORD requiredSize = 0;

	UT_LOG("[GetUSBDriverInfo]Enter");

	do
	{
		// Create deviceInfo set

		hDeviceInfo = SetupDiGetClassDevs(
			(LPGUID)(&GUID_DEVINTERFACE_USB_DEVICE),
			NULL,
			NULL,
			(DIGCF_PRESENT | DIGCF_DEVICEINTERFACE));

		if(INVALID_HANDLE_VALUE == hDeviceInfo)
		{
			UT_LOG("[GetUSBDriverInfo]SetupDiGetClassDevs failed");

			break;
		}

		deviceInfoData.cbSize = sizeof(SP_DEVINFO_DATA);
		
		while(TRUE)
		{
			retVal =  SetupDiEnumDeviceInfo(hDeviceInfo,
				index,
				&deviceInfoData);

			if(FALSE == retVal)				
			{
				// Modified on July 05, 2005 in v1.1, to break off whenever
				// SetupDiEnumDeviceInfo fails. Earlier the loop continued
				// if last error was ERROR_NO_MORE_ITEMS

				UT_LOG("[GetUSBDriverInfo]SetupDiEnumDeviceInfo failed");
				break;
			}

			// Get HardwareID

			retVal = SetupDiGetDeviceRegistryProperty(hDeviceInfo,
				&deviceInfoData,
				SPDRP_HARDWAREID,
				NULL,
				(PBYTE)hardwareId,
				MAX_PATH,
				NULL);

			// Even if SetupDiGetDeviceRegistryProperty fails, 
			// continue trying with the next enumenaration,
			// rather than breaking off the while(TRUE).

			if(TRUE == retVal)
			{
				// Parse vendor id

				sscanf_s((PCHAR)(hardwareId + sizeof("USB\\Vid_") - 1),
					"%x",
					&idVendorTemp,
					sizeof(idVendorTemp));

				// Parse product id

				sscanf_s((PCHAR)(hardwareId + sizeof("USB\\Vid_XXXX&Pid_") - 1),
					"%x",
					&idProductTemp,
					sizeof(idProductTemp));

				// If Vid,Pid matches query the device driver
				// service name

				if((idVendorTemp == idVendor) && (idProductTemp == idProduct))
				{
					
					//---------------------------------
					// Get driver binary pathname
					//---------------------------------
					
					// Get service name

					retVal = SetupDiGetDeviceRegistryProperty(hDeviceInfo,
						&deviceInfoData,
						SPDRP_SERVICE,
						NULL,
						(PBYTE)serviceName,
						MAX_PATH,
						NULL);

					if(FALSE == retVal)
					{
						UT_LOG("[GetUSBDriverInfo]\
							SetupDiGetDeviceRegistryProperty(SPDRP_SERVICE) failed");
						
						break;
					}

					// Get DriverPath name

					retVal = GetDriverPathNameFromServiceName(
						serviceName, 
						driverPathName);

					if(FALSE == retVal)
					{
						UT_LOG("[GetUSBDriverInfo]\
							GetDriverPathNameFromServiceName failed");
					}
					
					//---------------------------------
					// Get device symbolic link name
					//---------------------------------
					
					// Enumerate device interface

					deviceInfoData.cbSize = sizeof(SP_DEVINFO_DATA);
					deviceInterfaceData.cbSize = sizeof(SP_DEVICE_INTERFACE_DATA);
					
					retVal = SetupDiEnumDeviceInterfaces(hDeviceInfo,
						0,
						(LPGUID)&GUID_DEVINTERFACE_USB_DEVICE,
						index,
						&deviceInterfaceData);

					if(FALSE == retVal)
					{
						// Device does not exist
						int err = GetLastError();
						break;
					}

					// Get device details

					// Query deviceinterfacedetaildata size
					// This will fail with code ERROR_INSUFFICIENT_BUFFER 

					SetupDiGetDeviceInterfaceDetail(hDeviceInfo,
						&deviceInterfaceData,
						NULL,
						0,
						&requiredSize,
						NULL);

					// Allocate memory

					deviceInterfaceDetailData = \
						(PSP_DEVICE_INTERFACE_DETAIL_DATA) malloc(requiredSize);

					if(NULL == deviceInterfaceDetailData)
					{
						break;
					}

					deviceInterfaceDetailData->cbSize = \
						sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA);

					// Get detailed info

					retVal = SetupDiGetDeviceInterfaceDetail(hDeviceInfo,
						&deviceInterfaceData,
						deviceInterfaceDetailData,
						requiredSize,
						&requiredSize,
						NULL);

					if(FALSE == retVal)
					{
						UT_LOG("[GetUSBDriverInfo]\
							SetupDiGetDeviceInterfaceDetail Failed");

						break;
					}

					strcpy_s(symLinkName, MAX_PATH, deviceInterfaceDetailData->DevicePath);

					// Break out and return

					break;
				}
			}

			// Increment member index

			index++;
		}

	}while(FALSE);

	if(deviceInterfaceDetailData)
	{
		free(deviceInterfaceDetailData);
		deviceInterfaceDetailData = NULL;
	}

	UT_LOG("[GetUSBDriverInfo]Exit retVal = %d", retVal);

	return retVal;
}

/*
DESCRIPTION:

  Get driver binary path name from service name

ARGUMENTS:

  [IN]  serviceName	   - Pointer to driver service name
  
  [OUT] driverPathName - Pointer to the string which receives
						 device driver binary path name
						 [Note:]
						 Assumed to be pointing to a string
						 array of size MAX_PATH
RETURN:

  [OUT] BOOL

*/
BOOL CUSBView::GetDriverPathNameFromServiceName(PCHAR serviceName, 
											    PCHAR driverPathName)
{
	BOOL retVal = TRUE;
	SC_HANDLE hSCManager = NULL;
	SC_HANDLE hService;

	LPQUERY_SERVICE_CONFIG serviceConfig = NULL;
	DWORD serviceConfigSize = 0;

	UT_LOG("[GetDriverPathNameFromServiceName]Enter");

	do
	{
		// Open handle to SC Manager

		hSCManager = OpenSCManager(NULL, NULL, SC_MANAGER_ALL_ACCESS);

		if(NULL == hSCManager)
		{
			UT_LOG("[GetDriverPathNameFromServiceName] \
				OpenSCManager failed");

			retVal = FALSE;
			break;
		}

		// Open handle to service

		hService = OpenService(hSCManager, serviceName, SERVICE_ALL_ACCESS);

		if(NULL == hService)
		{
			UT_LOG("[GetDriverPathNameFromServiceName] \
				OpenService failed");

			retVal = FALSE;
			break;
		}

		// Query service to get service binary path name

		// Get required size for serviceConfig structure
		
		QueryServiceConfig(hService, NULL, 0, &serviceConfigSize);

		// Allocate memory for serviceConfig

		serviceConfig = (LPQUERY_SERVICE_CONFIG) malloc(serviceConfigSize);

		if(NULL == serviceConfig)
		{
			UT_LOG("[GetDriverPathNameFromServiceName] \
				malloc(serviceConfig) failed");

			retVal = FALSE;
			break;
		}

		// Do the real query

		retVal = QueryServiceConfig(hService,
			serviceConfig,
			serviceConfigSize,
			&serviceConfigSize);

		if(FALSE == retVal)
		{
			UT_LOG("[GetDriverPathNameFromServiceName] \
				QueryServiceConfig failed");

			retVal = FALSE;
			break;
		}

		// Copy driver binary path name to output buffer

		strcpy_s(driverPathName, MAX_PATH, serviceConfig->lpBinaryPathName);

		UT_LOG("[GetDriverPathNameFromServiceName]driverPathName = %s", driverPathName);

	}while(FALSE);

	if(NULL != hSCManager)
	{
		CloseServiceHandle(hSCManager);
	}

	if(NULL != serviceConfig)
	{
		free(serviceConfig);
	}

	UT_LOG("[GetDriverPathNameFromServiceName]Exit retVal = %d", retVal);

	return retVal;
}


/*
DESCRIPTION:

  Get binary path name of the driver loaded for the 
  usb hub of given name

ARGUMENTS:

  [IN]  hubName		   - Points to hub name
  
  [OUT] driverPathName - Pointer to the string which receives
						 device driver binary path name
						 [Note:]
						 Assumed to be pointing to a string
						 array of size MAX_PATH
RETURN:

  [OUT] BOOL

*/
BOOL CUSBView::GetHubDriverBinaryPathName(PCHAR hubName, PCHAR driverPathName)
{
	BOOL retVal = FALSE;
	HDEVINFO hDeviceInfo;
	DWORD index = 0;
	SP_DEVINFO_DATA deviceInfoData;
	CHAR serviceName[MAX_PATH];

    SP_DEVICE_INTERFACE_DATA deviceInterfaceData;
    PSP_DEVICE_INTERFACE_DETAIL_DATA deviceInterfaceDetailData = NULL;
	DWORD requiredSize = 0;

	do
	{
		// Create deviceInfo set

		hDeviceInfo = SetupDiGetClassDevs(
			(LPGUID)(&GUID_DEVINTERFACE_USB_HUB),
			NULL,
			NULL,
			(DIGCF_PRESENT | DIGCF_DEVICEINTERFACE));

		if(INVALID_HANDLE_VALUE == hDeviceInfo)
		{
			UT_LOG("[GetHubDriverBinaryPathName]SetupDiGetClassDevs failed");

			break;
		}

		deviceInfoData.cbSize = sizeof(SP_DEVINFO_DATA);
		deviceInterfaceData.cbSize = sizeof(SP_DEVICE_INTERFACE_DATA);
		
		while(TRUE)
		{
			// Enumerate next device in the list

			retVal = SetupDiEnumDeviceInterfaces(hDeviceInfo,
				0,
				(LPGUID)&GUID_DEVINTERFACE_USB_HUB,
				index,
				&deviceInterfaceData);

			if(FALSE == retVal)
			{
				// Next device does not exist.
				int err = GetLastError();
				break;
			}

			// Get device details

			// Query deviceinterfacedetaildata size
			// This will fail with code ERROR_INSUFFICIENT_BUFFER 

			SetupDiGetDeviceInterfaceDetail(hDeviceInfo,
				&deviceInterfaceData,
				NULL,
				0,
				&requiredSize,
				NULL);

			// Allocate memory

			deviceInterfaceDetailData = \
				(PSP_DEVICE_INTERFACE_DETAIL_DATA) malloc(requiredSize);

			if(NULL == deviceInterfaceDetailData)
			{
				break;
			}

			deviceInterfaceDetailData->cbSize = \
				sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA);

			// Get detailed info

			retVal = SetupDiGetDeviceInterfaceDetail(hDeviceInfo,
				&deviceInterfaceData,
				deviceInterfaceDetailData,
				requiredSize,
				&requiredSize,
				NULL);

			if(FALSE == retVal)
			{
				UT_LOG("[GetHubDriverBinaryPathName]\
					SetupDiGetDeviceInterfaceDetail Failed");

				break;
			}

			if(!_stricmp(hubName, deviceInterfaceDetailData->DevicePath + 4))
			{
				retVal =  SetupDiEnumDeviceInfo(hDeviceInfo,
					index,
					&deviceInfoData);

				if(FALSE == retVal)				
				{
					UT_LOG("[GetHubDriverBinaryPathName]SetupDiEnumDeviceInfo failed");

					break;
				}

				// Get service name

				retVal = SetupDiGetDeviceRegistryProperty(hDeviceInfo,
					&deviceInfoData,
					SPDRP_SERVICE,
					NULL,
					(PBYTE)serviceName,
					MAX_PATH,
					NULL);

				if(FALSE == retVal)
				{
					UT_LOG("[GetHubDriverBinaryPathName]\
						SetupDiGetDeviceRegistryProperty Failed");

				}
				else
				{
					retVal = GetDriverPathNameFromServiceName(
						serviceName,
						driverPathName);
				}

				break;
			}

			if(deviceInterfaceDetailData)
			{
				free(deviceInterfaceDetailData);
				deviceInterfaceDetailData = NULL;
			}

			// Increment member index

			index++;
		}

	}while(FALSE);

	if(deviceInterfaceDetailData)
	{
		free(deviceInterfaceDetailData);
	}

	return retVal;
}

/*
DESCRIPTION:

  Enumerate devices of given class and
  find their symLinkName, driverPathName

ARGUMENTS:

  [IN] hParent	   - Handle to the tree parent item

  [IN] classGUID   - Points to Device Class GUID
  
RETURN:

  [OUT] BOOL

*/
BOOL CUSBView::EnumerateDrivers(HTREEITEM hParent, LPGUID classGUID)
{
	BOOL retVal = FALSE, driverPathFound;
	HDEVINFO hDeviceInfo;
	DWORD index = 0;
	SP_DEVINFO_DATA deviceInfoData;

	CHAR serviceName[MAX_PATH];
	CHAR driverPathName[MAX_PATH];

	PUSBDEVICEINFO usbDeviceInfo = NULL;
	HTREEITEM newNode;

	UT_LOG("[EnumerateDrivers]Enter");

	do
	{
		// Create deviceInfo set

		hDeviceInfo = SetupDiGetClassDevs(
			classGUID,
			NULL,
			NULL,
			(DIGCF_PRESENT | DIGCF_DEVICEINTERFACE));

		if(INVALID_HANDLE_VALUE == hDeviceInfo)
		{
			UT_LOG("[EnumerateDrivers]SetupDiGetClassDevs failed");

			break;
		}

		deviceInfoData.cbSize = sizeof(SP_DEVINFO_DATA);
		
		for(index = 0; TRUE; index++)
		{
			// Enumerate next device in the list

			retVal =  SetupDiEnumDeviceInfo(hDeviceInfo,
				index,
				&deviceInfoData);

			if(FALSE == retVal)				
			{
				UT_LOG("[EnumerateDrivers]SetupDiEnumDeviceInfo failed");
				break;
			}

			// Get service name

			retVal = SetupDiGetDeviceRegistryProperty(hDeviceInfo,
				&deviceInfoData,
				SPDRP_SERVICE,
				NULL,
				(PBYTE)serviceName,
				MAX_PATH,
				NULL);

			if(FALSE == retVal)
			{
				UT_LOG("[EnumerateDrivers]\
					SetupDiGetDeviceRegistryProperty Failed");
				continue;
			}
			else
			{
				driverPathFound = GetDriverPathNameFromServiceName(
					serviceName,
					driverPathName);
			}

			// Check if the enumerated driver is already listed
			// In that case continue with the next. Dont add
			// it again

			if(TRUE == CheckIfDriverAlreadyListed(hParent, serviceName))
			{
				continue;
			}

			//-----------------------------------------
			// Save driverPathName, 
			// deviceInterfaceDetailData->devicePath(symLink)
			// in tree node
			//-----------------------------------------
			
			// Allocate memory for usbDeviceInfo

			usbDeviceInfo = (PUSBDEVICEINFO) malloc(sizeof(USBDEVICEINFO));

			if(NULL == usbDeviceInfo)
			{
				UT_LOG("[EnumerateDrivers]\
					malloc(usbDeviceInfo) failed");
				break;
			}

			// Clean

			memset(usbDeviceInfo, 0, sizeof(USBDEVICEINFO));
			
			//-------------------------------
			// Init tree node
			//-------------------------------

			// DeviceType

			usbDeviceInfo->devType = UsbDriver;

			// Service Name

			usbDeviceInfo->serviceName = (PCHAR)malloc(sizeof(serviceName));

			if(NULL == usbDeviceInfo->serviceName)
			{
				UT_LOG("[EnumerateDrivers]\
					malloc(usbDeviceInfo->serviceName) failed");
				
				free(usbDeviceInfo);
				usbDeviceInfo = NULL;

				break;
			}

			memcpy(usbDeviceInfo->serviceName, 
				serviceName, 
				sizeof(serviceName));

			if(driverPathFound)
			{
				// Driver Binary Path Name

				usbDeviceInfo->driverBinaryPathName = \
					(PCHAR)malloc(sizeof(driverPathName));

				if(NULL == usbDeviceInfo->driverBinaryPathName)
				{
					UT_LOG("[EnumerateDrivers]\
						malloc(usbDeviceInfo->driverBinaryPathName) failed");
					
					free(usbDeviceInfo->serviceName);
					free(usbDeviceInfo);
					usbDeviceInfo = NULL;

					break;
				}

				memcpy(usbDeviceInfo->driverBinaryPathName, 
					driverPathName, 
					sizeof(driverPathName));
			}

			// Add to tree node

			newNode = AddLeafToDriverTree(hParent, 
				(LPARAM)usbDeviceInfo, 
				usbDeviceInfo->serviceName);

			// Enumerate DeviceObjects of this driver

			EnumerateDeviceObjects(newNode, usbDeviceInfo->serviceName);

			// Expand

		    TreeView_Expand(m_treeDriverView, newNode, TVE_EXPAND);
		}
	}
	while(FALSE);

	UT_LOG("[EnumerateDrivers]Exit retVal = %d", retVal);

	return retVal;
}

/*
DESCRIPTION:

  Enumerate device objects of given driver.

ARGUMENTS:

  [IN] hParent	     - Handle to the tree parent item

  [IN] serviceName   - Points to Service Name
  
RETURN:

  [OUT] VOID

*/
VOID CUSBView::EnumerateDeviceObjects(HTREEITEM hParent, PCHAR serviceName)
{
	BOOL retVal = FALSE;
	HTREEITEM newNode;
	CUtDrvCtl *pDrvCtl = NULL;
	DWORD bytesRet = 0;

	PUSBDEVICEINFO usbDeviceInfo = NULL;
	GET_CHILD_DEVICE_OBJECTS_IN inGetChildDeviceObjects;
	DEVICE_OBJECTS_INFO_OUT outDeviceObjectsInfo;
	PDEVICE_OBJECTS_INFO_OUT outDeviceObjectsInfoPtr = NULL;
	ULONG deviceObjectsInfoSize = 0;

	UT_LOG("[EnumerateDeviceObjects]Enter");
	
	do
	{
		// Get DriverControl

		pDrvCtl = &((CUSBTraceApp *)AfxGetApp())->m_utDrvCtl;

		if(NULL == serviceName)
		{
			break;
		}

		// Init input structure

		sprintf_s(inGetChildDeviceObjects.driverName,
			sizeof(inGetChildDeviceObjects.driverName),
			"\\Driver\\%s", 
			serviceName);

		inGetChildDeviceObjects.numberOfDeviceObjects = 0;

		// Clean output structure

		memset(&outDeviceObjectsInfo, 0x0, sizeof(DEVICE_OBJECTS_INFO_OUT));

		// Get number of device objects

		UT_LOG("[EnumerateDeviceObjects]\
			Send IOCTL_UTDRV_GET_CHILD_DEVICE_OBJECTS(1)");

		retVal = pDrvCtl->SendControl(IOCTL_UTDRV_GET_CHILD_DEVICE_OBJECTS, 
			&inGetChildDeviceObjects, 
			sizeof(GET_CHILD_DEVICE_OBJECTS_IN),
			&outDeviceObjectsInfo,
			sizeof(DEVICE_OBJECTS_INFO_OUT),
			&bytesRet);

		UT_LOG("[EnumerateDeviceObjects]\
			Return IOCTL_UTDRV_GET_CHILD_DEVICE_OBJECTS(1)");

		if(FALSE == retVal)
		{
			UT_LOG("[EnumerateDeviceObjects]\
				SendControl(IOCTL_UTDRV_GET_DEVICE_OBJECT_INFO) (1) failed");
			break;
		}

		if(0 == outDeviceObjectsInfo.numberOfDeviceObjects)
		{
			break;
		}

		// Allocate memory for DEVICE_OBJECTS_INFO

		deviceObjectsInfoSize = \
			sizeof(DEVICE_OBJECTS_INFO_OUT) + 
			(outDeviceObjectsInfo.numberOfDeviceObjects * sizeof(DEVICE_OBJECT_INFO));

		outDeviceObjectsInfoPtr = (PDEVICE_OBJECTS_INFO_OUT)\
			malloc(deviceObjectsInfoSize);

		if(NULL == outDeviceObjectsInfoPtr)
		{
			UT_LOG("[EnumerateDeviceObjects]\
				malloc(outDeviceObjectsInfoPtr) failed");

			break;
		}

		// Init input structure

		inGetChildDeviceObjects.numberOfDeviceObjects = outDeviceObjectsInfo.numberOfDeviceObjects;

		// Clean output structure

		memset(outDeviceObjectsInfoPtr, 0x0, deviceObjectsInfoSize);
		
		// Get device objects

		UT_LOG("[EnumerateDeviceObjects]\
			Send IOCTL_UTDRV_GET_CHILD_DEVICE_OBJECTS(2)");

		retVal = pDrvCtl->SendControl(IOCTL_UTDRV_GET_CHILD_DEVICE_OBJECTS, 
			&inGetChildDeviceObjects, 
			sizeof(GET_CHILD_DEVICE_OBJECTS_IN),
			outDeviceObjectsInfoPtr,
			deviceObjectsInfoSize,
			&bytesRet);

		UT_LOG("[EnumerateDeviceObjects]\
			Return IOCTL_UTDRV_GET_CHILD_DEVICE_OBJECTS(2)");

		if(FALSE == retVal)
		{
			UT_LOG("[EnumerateDeviceObjects]\
				SendControl(IOCTL_UTDRV_GET_DEVICE_OBJECT_INFO) (2) failed");
			break;
		}

		// Enumerate

		for(ULONG i = 0; i < outDeviceObjectsInfoPtr->numberOfDeviceObjects; i++)
		{
			// Allocate memory for usbDeviceInfo

			usbDeviceInfo = (PUSBDEVICEINFO) malloc(sizeof(USBDEVICEINFO));

			if(NULL == usbDeviceInfo)
			{
				UT_LOG("[EnumerateDeviceObjects] malloc(usbDeviceInfo) failed");
				break;
			}

			// Fill USBDEVICEINFO structure

			retVal = FillUsbDeviceInfo(usbDeviceInfo, 
				&outDeviceObjectsInfoPtr->devObjectInfo[i]);

			if(FALSE == retVal)
			{
				UT_LOG("[EnumerateDeviceObjects]FillUsbDeviceInfo failed");
				break;
			}

			// Add to driver Tree

			newNode = AddLeafToDriverTree(hParent, 
				(LPARAM)usbDeviceInfo, 
				outDeviceObjectsInfoPtr->devObjectInfo[i].deviceName);

			// Enumerate the device stack attached to this
			// device object

			EnumerateDeviceStack(newNode, 
				(ULONG_PTR)outDeviceObjectsInfoPtr->devObjectInfo[i].deviceObjectAddress);
		}
	}
	while(FALSE);

	if(outDeviceObjectsInfoPtr)
	{
		free(outDeviceObjectsInfoPtr);
		outDeviceObjectsInfoPtr = NULL;
	}

	UT_LOG("[EnumerateDeviceObjects]Exit");
}

/*
DESCRIPTION:

  Enumerate device stack below given device object.

ARGUMENTS:

  [IN] hParent			  - Handle to the tree parent item

  [IN] deviceObjectAddr   - Device Object Address (KernelMode Address)
  
RETURN:

  [OUT] VOID

*/
VOID CUSBView::EnumerateDeviceStack(HTREEITEM hParent, ULONG_PTR deviceObjectAddr)
{
	BOOL retVal = FALSE;
	HTREEITEM newNode;
	CUtDrvCtl *pDrvCtl = NULL;
	DWORD bytesRet = 0;

	PUSBDEVICEINFO usbDeviceInfo = NULL;
	GET_DEVICE_STACK_IN inGetDeviceStack;
	DEVICE_OBJECTS_INFO_OUT outDeviceObjectsInfo;
	PDEVICE_OBJECTS_INFO_OUT outDeviceObjectsInfoPtr = NULL;
	ULONG deviceObjectsInfoSize = 0;

	UT_LOG("[EnumerateDeviceStack]Enter");
	
	do
	{
		//-----------------------------------------------
		// TODO:
		//
		// !! WARNING !!
		//
		// Here a deviceObject address is passed from
		// user mode to kernel mode
		// Make sure that the device object is valid
		// Else the driver crashes bringing down the 
		// whole system
		//
		// Corresponding check must be included in the
		// dispatchControl of the utdrv driver
		//
		//-----------------------------------------------

		// Get DriverControl

		pDrvCtl = &((CUSBTraceApp *)AfxGetApp())->m_utDrvCtl;

		if(0 == deviceObjectAddr)
		{
			break;
		}

		// Init input structure

		inGetDeviceStack.deviceObjectAddress = (PVOID)deviceObjectAddr;
		inGetDeviceStack.numberOfDeviceObjects = 0;

		// Clean output structure

		memset(&outDeviceObjectsInfo, 0x0, sizeof(DEVICE_OBJECTS_INFO_OUT));

		// Get number of device objects

		UT_LOG("[EnumerateDeviceStack]\
			Send IOCTL_UTDRV_GET_DEVICE_STACK(1)");

		retVal = pDrvCtl->SendControl(IOCTL_UTDRV_GET_DEVICE_STACK, 
			&inGetDeviceStack, 
			sizeof(GET_DEVICE_STACK_IN),
			&outDeviceObjectsInfo,
			sizeof(DEVICE_OBJECTS_INFO_OUT),
			&bytesRet);

		UT_LOG("[EnumerateDeviceStack]\
			Return IOCTL_UTDRV_GET_DEVICE_STACK(1)");

		if(FALSE == retVal)
		{
			UT_LOG("[EnumerateDeviceObjects]\
				SendControl(IOCTL_UTDRV_GET_DEVICE_STACK) (1) failed");
			break;
		}

		if(0 == outDeviceObjectsInfo.numberOfDeviceObjects)
		{
			break;
		}

		// Allocate memory for DEVICE_OBJECTS_INFO

		deviceObjectsInfoSize = \
			sizeof(DEVICE_OBJECTS_INFO_OUT) + 
			(outDeviceObjectsInfo.numberOfDeviceObjects * sizeof(DEVICE_OBJECT_INFO));

		outDeviceObjectsInfoPtr = (PDEVICE_OBJECTS_INFO_OUT)\
			malloc(deviceObjectsInfoSize);

		if(NULL == outDeviceObjectsInfoPtr)
		{
			UT_LOG("[EnumerateDeviceObjects]\
				malloc(outDeviceObjectsInfoPtr) failed");

			break;
		}

		// Init input structure

		inGetDeviceStack.numberOfDeviceObjects = outDeviceObjectsInfo.numberOfDeviceObjects;

		// Clean output structure

		memset(outDeviceObjectsInfoPtr, 0x0, deviceObjectsInfoSize);
		
		// Get device objects

		UT_LOG("[EnumerateDeviceStack]\
			Send IOCTL_UTDRV_GET_DEVICE_STACK(2)");

		retVal = pDrvCtl->SendControl(IOCTL_UTDRV_GET_DEVICE_STACK, 
			&inGetDeviceStack, 
			sizeof(GET_DEVICE_STACK_IN),
			outDeviceObjectsInfoPtr,
			deviceObjectsInfoSize,
			&bytesRet);

		UT_LOG("[EnumerateDeviceStack]\
			Return IOCTL_UTDRV_GET_DEVICE_STACK(2)");

		if(FALSE == retVal)
		{
			UT_LOG("[EnumerateDeviceObjects]\
				SendControl(IOCTL_UTDRV_GET_DEVICE_OBJECT_INFO) (2) failed");
			break;
		}

		// Enumerate

		for(ULONG i = 0; i < outDeviceObjectsInfoPtr->numberOfDeviceObjects; i++)
		{
			// Allocate memory for usbDeviceInfo

			usbDeviceInfo = (PUSBDEVICEINFO) malloc(sizeof(USBDEVICEINFO));

			if(NULL == usbDeviceInfo)
			{
				UT_LOG("[EnumerateDeviceStack]malloc(usbDeviceInfo) failed");
				break;
			}

			// Fill USBDEVICEINFO structure

			retVal = FillUsbDeviceInfo(usbDeviceInfo, 
				&outDeviceObjectsInfoPtr->devObjectInfo[i]);

			if(FALSE == retVal)
			{
				UT_LOG("[EnumerateDeviceStack]FillUsbDeviceInfo failed");
				break;
			}

			// Add to driver Tree

			newNode = AddLeafToDriverTree(hParent, 
				(LPARAM)usbDeviceInfo, 
				outDeviceObjectsInfoPtr->devObjectInfo[i].deviceName);

			hParent = newNode;
		}
	}
	while(FALSE);

	if(outDeviceObjectsInfoPtr)
	{
		free(outDeviceObjectsInfoPtr);
		outDeviceObjectsInfoPtr = NULL;
	}

	UT_LOG("[EnumerateDeviceStack]Exit");
}

/*
DESCRIPTION:

  Fill USBDEVICEINFO structure

ARGUMENTS:

  [OUT] usbDeviceInfo	    - Points to USBDEVICEINFO structure

  [IN]  deviceObjectInfo    - Points to DEVICE_OBJECT_INFO structure
  
RETURN:

  BOOL

*/
BOOL CUSBView::FillUsbDeviceInfo(PUSBDEVICEINFO usbDeviceInfo, 
								 PDEVICE_OBJECT_INFO deviceObjectInfo)
{
	BOOL retVal = FALSE;

	UT_LOG("[FillUsbDeviceInfo]Enter");

	do
	{
		if((NULL == usbDeviceInfo) || (NULL == deviceObjectInfo))
		{
			break;
		}

		// Clean

		memset(usbDeviceInfo, 0, sizeof(USBDEVICEINFO));
		
		// Fill usb device info

		usbDeviceInfo->devType = UsbDeviceObject;
		
		usbDeviceInfo->deviceObjectAddress = \
			(ULONG_PTR)deviceObjectInfo->deviceObjectAddress;

		usbDeviceInfo->driverObjectAddress = \
			(ULONG_PTR)deviceObjectInfo->driverObjectAddress;
		
		if(strlen(deviceObjectInfo->deviceName))
		{
			usbDeviceInfo->deviceName = \
				(PCHAR)malloc(strlen(deviceObjectInfo->deviceName) + 1);

			if(NULL == usbDeviceInfo->deviceName)
			{
				UT_LOG("[EnumerateDeviceObjects] \
					malloc(usbDeviceInfo->deviceName) failed");
				break;
			}

			memcpy(usbDeviceInfo->deviceName,
				deviceObjectInfo->deviceName,
				strlen(deviceObjectInfo->deviceName));

			usbDeviceInfo->deviceName[strlen(deviceObjectInfo->deviceName)] = '\0';
		}

		if(strlen(deviceObjectInfo->serviceName))
		{
			usbDeviceInfo->driverBinaryPathName = (PCHAR)malloc(MAX_PATH);

			if(NULL == usbDeviceInfo->driverBinaryPathName)
			{
				UT_LOG("[EnumerateDeviceObjects]\
					malloc(usbDeviceInfo->driverBinaryPathName) failed");
				break;
			}

			retVal = GetDriverPathNameFromServiceName(deviceObjectInfo->serviceName,
				usbDeviceInfo->driverBinaryPathName);

			if(FALSE == retVal)
			{
				UT_LOG("[EnumerateDeviceObjects]GetDriverPathNameFromServiceName failed");
				break;
			}
		}

		retVal = TRUE;
	}
	while(FALSE);

	UT_LOG("[FillUsbDeviceInfo]Exit retVal = %d", retVal);

	return retVal;
}

void CUSBView::OnDestroy() 
{
	CDialog::OnDestroy();

	// Added wait timeout for acquiring device/driver tree locks
	// on July 2, 2008 (V2.1.2, Build 47) to prevent deadlock while
	// program exit & subsequent 'failed to start usbtrace service'
	// error on startup

	if(WAIT_TIMEOUT != AcquireDeviceTreeLock(DEVTREE_WAIT_TIMEOUT))
	{
		if(WAIT_TIMEOUT != AcquireDriverTreeLock(DEVTREE_WAIT_TIMEOUT))
		{
			// Clean 

			WalkTree(m_treeUSBView, m_hTreeRoot, CleanupItem, NULL);
			WalkTree(m_treeDriverView, m_hDriverTreeRoot, CleanupItem, NULL);
			ReleaseDriverTreeLock();
		}

		ReleaseDeviceTreeLock();
	}	
	
	// Unregister device notifications

    UnregisterDeviceNotification(m_hNotifyDevice);
    UnregisterDeviceNotification(m_hNotifyHub);
}

void CUSBView::RefreshTree()
{
	// Clean 

	WalkTree(m_treeUSBView, m_hTreeRoot, CleanupItem, NULL);
	WalkTree(m_treeDriverView, m_hDriverTreeRoot, CleanupItem, NULL);

	// Delete

	TreeView_DeleteItem(m_treeUSBView, m_hTreeRoot);
	TreeView_DeleteItem(m_treeDriverView, m_hDriverTreeRoot);

	// Re-Enumerate

	PopulateTree();
}

void CUSBView::OnSelchangeUsbviewTab(NMHDR* pNMHDR, LRESULT* pResult) 
{
	// TODO: Add your control notification handler code here
	
	switch(m_tabUSBView.GetCurSel())
	{
	case 0:
		m_treeUSBView.ShowWindow(SW_SHOW);
		m_treeDriverView.ShowWindow(SW_HIDE);
		break;

	case 1:
		m_treeUSBView.ShowWindow(SW_HIDE);
		m_treeDriverView.ShowWindow(SW_SHOW);
		break;
	}

	*pResult = 0;
}

void CUSBView::OnSelchangedUsbviewTree(NMHDR* pNMHDR, LRESULT* pResult) 
{
	NM_TREEVIEW* pNMTreeView = (NM_TREEVIEW*)pNMHDR;

	{
		CMainFrame *pMainFrame = NULL;
		CInfo *pInfo = NULL;
		TV_ITEM treeItem;
		HTREEITEM hTreeItem;
		PUSBDEVICEINFO usbDeviceInfo = NULL;
		CHAR displayName[MAX_PATH];

		hTreeItem = ((NM_TREEVIEW *)pNMHDR)->itemNew.hItem;

		if(hTreeItem)
		{
			treeItem.mask = TVIF_PARAM | TVIF_TEXT;
			treeItem.hItem = hTreeItem;
			treeItem.pszText = displayName;
			treeItem.cchTextMax = MAX_PATH;
			
			if(TreeView_GetItem(pNMHDR->hwndFrom, &treeItem))
			{
				// Get USBDeviceInfo

				usbDeviceInfo = (PUSBDEVICEINFO)treeItem.lParam;

				// Get CInfo instance

				pMainFrame = (CMainFrame *)::AfxGetMainWnd();

				pInfo = (CInfo *)&pMainFrame->m_wndInfo.m_wndDlg;

				if(NULL != usbDeviceInfo)
				{
					// Display Info

					pInfo->DisplayUSBTreeInfo(usbDeviceInfo, displayName);
				}
				else if(0 == strcmp(displayName, USBVIEW_STRING_MYCOMPUTER))
				{
					// Display system information

					pInfo->DisplaySysInfo();
				}
			}
		}
	}
	
	*pResult = 0;
}

void CUSBView::OnRightClickUsbviewTree(NMHDR* pNMHDR, LRESULT* pResult) 
{
	NM_TREEVIEW* pNMTreeView = (NM_TREEVIEW*)pNMHDR;
	*pResult = 1;

	{
		HTREEITEM hTreeItem;
		CPoint Pt;
		UINT nFlags;
		CMenu menu, *subMenu;
		PUSBDEVICEINFO usbDeviceInfo;

		CTreeCtrl *pTreeCtrl = (m_tabUSBView.GetCurSel())?\
			&m_treeDriverView : &m_treeUSBView;

		// Get cursor position

		::GetCursorPos(&Pt);

		CPoint PtClient = Pt;
		
		pTreeCtrl->ScreenToClient(&PtClient);

		// Get current selected tree item

		hTreeItem = pTreeCtrl->HitTest(PtClient, &nFlags); 

		if(hTreeItem != NULL)
		{
			// Display info corresponding to item

			pTreeCtrl->SelectItem(hTreeItem);

			// Added on Nov 25, 2006 in V1.3.1 (Build 21)

			// Display menu to export device info
			// Only if USBDEVICEINFO (Item Data) is present
			// and is not a port

			usbDeviceInfo = (PUSBDEVICEINFO)pTreeCtrl->GetItemData(hTreeItem);

			if(hTreeItem && usbDeviceInfo && (usbDeviceInfo->devType != UsbPort))
			{
				menu.LoadMenu(IDR_VIEW_MENU);

				subMenu = menu.GetSubMenu(1);

				ClientToScreen(&PtClient);

				subMenu->TrackPopupMenu(TPM_LEFTALIGN|TPM_RIGHTBUTTON,
					PtClient.x, PtClient.y, AfxGetApp()->m_pMainWnd, NULL); 
			}
		}
	}
}

// Added on June 2, 2008 (V2.1.1, Build 46) to handle 
// device change in a thread. Processing device change
// notification in a seperate thread solves the GUI hangs

UINT HandleDeviceChange(PVOID pContext)
{
	PDEVICE_CHANGE_PARAMS pDevChangeParams;
	CUSBView *pUSBView;
	CMainFrame* pMainFrame;

	pDevChangeParams = (PDEVICE_CHANGE_PARAMS)pContext;

	if(pDevChangeParams)
	{
		pMainFrame = pDevChangeParams->pMainFrame;
		pUSBView = &(pMainFrame->m_wndUSBView.m_wndDlg);

		pUSBView->AcquireDeviceTreeLock(DEVTREE_WAIT_INFINITE);
		{
			// Re-enumerate the device tree

			if(DBT_DEVICEARRIVAL == pDevChangeParams->wDeviceChangeType)
			{
				pUSBView->OnDeviceArrival();
			}
			else if(DBT_DEVICEREMOVECOMPLETE == pDevChangeParams->wDeviceChangeType)
			{
				pUSBView->OnDeviceRemoval();
			}

			// Re-enumerate the driver tree

			if(pMainFrame->m_bMonitorActive)
			{
				// If capturing is active, driver tree
				// refreshing is pended till stop monitor

				pMainFrame->m_bRefreshDriverTreePending = TRUE;
			}
			else
			{
				// Code commented on April 20, 2005 to avoid the
				// application crash when multiple device arrivals
				// happen simultaneously
				//
				// Refresh driver tree in a thread so that the GUI
				// is not hanged.
				//
				//AfxBeginThread((AFX_THREADPROC)RefreshDriverTreeThread, (LPVOID)this);

				pUSBView->RefreshDriverTree();
			}
		}
		pUSBView->ReleaseDeviceTreeLock();

		free(pDevChangeParams);
	}

	return 0;
}

LRESULT CUSBView::WindowProc(UINT message, WPARAM wParam, LPARAM lParam) 
{
	LRESULT retVal = 0;
	BOOL bDeviceChange = FALSE;
	CMainFrame *pMainFrame = (CMainFrame *)::AfxGetMainWnd();

	// Process WM_DEVICECHANGE message

	if(WM_DEVICECHANGE == message)
	{
		switch(wParam)
		{
		case DBT_DEVICEARRIVAL:
		case DBT_DEVICEREMOVECOMPLETE:
			{
				bDeviceChange = TRUE;
			}
			break;
		}
	}

	if(bDeviceChange)
	{
		// Modified on June 2, 2008 (V2.1.1 Build 46)
		// Handle device change notification in a thread.

		PDEVICE_CHANGE_PARAMS pDevChangeParams;
		pDevChangeParams = 
			(PDEVICE_CHANGE_PARAMS)malloc(sizeof(DEVICE_CHANGE_PARAMS));

		if(pDevChangeParams)
		{
			pDevChangeParams->pMainFrame = pMainFrame;
			pDevChangeParams->wDeviceChangeType = wParam;

			AfxBeginThread((AFX_THREADPROC)HandleDeviceChange, 
				(LPVOID)pDevChangeParams);
		}
	}
	else
	{
		retVal = CDialog::WindowProc(message, wParam, lParam);
	}
	
	return retVal;
}

/*
DESCRIPTION:

  Call RefreshDriverTree 
  This function is run as a thread.

ARGUMENTS:

  [IN] pParam	-	Points to CUSBView instance
  
RETURN:

  UINT (0)
*/
UINT RefreshDriverTreeThread(LPVOID pParam)
{
	CUSBView *pUSBView = (CUSBView *)pParam;

	pUSBView->RefreshDriverTree();

	return 0;
}

/*
DESCRIPTION:

  Clean and refresh driver tree

ARGUMENTS:

  NONE
  
RETURN:

  VOID
*/
VOID CUSBView::RefreshDriverTree()
{
	UT_LOG("[RefreshDriverTree]Enter");

	AcquireDriverTreeLock(DEVTREE_WAIT_INFINITE);
	{
		// Cleanup
		WalkTree(m_treeDriverView, m_hDriverTreeRoot, CleanupItem, NULL);
		
		// Delete
		TreeView_DeleteItem(m_treeDriverView, m_hDriverTreeRoot);

		// Enumerate
		EnumerateDriverTree();
	}
	ReleaseDriverTreeLock();

	UT_LOG("[RefreshDriverTree]Exit");
}

/*
DESCRIPTION:

  Handles Device Arrival
  Reenumerates the device/driver Tree

ARGUMENTS:

  NONE
  
RETURN:

  VOID
*/
VOID CUSBView::OnDeviceArrival()
{
	UT_LOG("[OnDeviceArrival]Enter");

	WalkDeviceTreeAndFindArrivedDevice(m_hTreeRoot);

	UT_LOG("[OnDeviceArrival]Exit");
}

/*
DESCRIPTION:

  This function walks through the USB Device tree
  to find the arrived device. Hub Devices are processed
  since arrival happens at hub ports

ARGUMENTS:

  [IN] hTreeItem	-	Handle to the parent tree item
  
RETURN:

  VOID
*/
VOID CUSBView::WalkDeviceTreeAndFindArrivedDevice(HTREEITEM hTreeItem)
{
	BOOL retVal;
	ULONG numberOfPorts = 0;
	HTREEITEM hChildTreeItem;
	HTREEITEM hInsertAfter = TVI_FIRST;
	HANDLE hHubDevice;

	PUSBDEVICEINFO usbDeviceInfo = NULL;
	PUSBDEVICEINFO childUsbDeviceInfo = NULL;
	PUSB_NODE_CONNECTION_INFORMATION_EX usbConnectionInfo = NULL;

	CMainFrame *pMainFrame = NULL;
	CUSBView *pUSBView = NULL;

	do
	{
		if (NULL == hTreeItem)
		{
			break;
		}

		pMainFrame = (CMainFrame *)(::AfxGetMainWnd());

		pUSBView = &(pMainFrame->m_wndUSBView.m_wndDlg);

		// Recursively call WalkTree on the node's first child.
    
		WalkDeviceTreeAndFindArrivedDevice(
			TreeView_GetChild(m_treeUSBView, hTreeItem));

		// START PROCESS
		do
		{
			usbDeviceInfo = GetUsbDeviceInfo(m_treeUSBView, hTreeItem);

			if(NULL == usbDeviceInfo) 
			{
				break;
			}

			// Process only if device is a USB Hub
			if(UsbHubDevice != usbDeviceInfo->devType)
			{
				break;
			}

			if(NULL == usbDeviceInfo->hubInfo)
			{
				break;
			}

			// Get number of ports

			numberOfPorts = \
				usbDeviceInfo->hubInfo->u.HubInformation.HubDescriptor.bNumberOfPorts;

			// Get child tree item

			hChildTreeItem = TreeView_GetChild(m_treeUSBView, hTreeItem);

			if(NULL == hChildTreeItem)
			{
				break;
			}

			if(NULL == usbDeviceInfo->symbolicLinkName)
			{
				break;
			}

			// Open hub device

			hHubDevice = CreateFile(usbDeviceInfo->symbolicLinkName,
				GENERIC_WRITE,
				FILE_SHARE_WRITE,
				NULL,
				OPEN_EXISTING,
				0,
				NULL);

			if(INVALID_HANDLE_VALUE == hHubDevice)
			{
				break;
			}				

			// Iterate through the ports
			for(ULONG i = 1; i <= numberOfPorts; i++)
			{
				if(i != 1)
				{
					hInsertAfter = hChildTreeItem;

					hChildTreeItem = TreeView_GetNextSibling(m_treeUSBView,
						hChildTreeItem);

					if(NULL == hChildTreeItem)
					{
						break;
					}
				}

				// Get child item
				
				childUsbDeviceInfo = GetUsbDeviceInfo(m_treeUSBView, hChildTreeItem);

				if(NULL == childUsbDeviceInfo)
				{
					continue;
				}

				// If a device is already connected 
				if(UsbPort != childUsbDeviceInfo->devType)
				{
					continue;
				}

				// No device was present at this port.
				// Check the connection status now

				retVal = GetNodeConnectionInformation(hHubDevice,
					i,
					&usbConnectionInfo);

				if(FALSE == retVal)
				{
					continue;
				}

				// Check if a new device is present
				if(DeviceConnected == usbConnectionInfo->ConnectionStatus)
				{
					// Cleanup child tree
			
					WalkTree(m_treeUSBView, 
						TreeView_GetChild(m_treeUSBView, hChildTreeItem),
						CleanupItem,
						NULL);

					// Delete 

					CleanupItem(m_treeUSBView, hChildTreeItem, NULL);
					TreeView_DeleteItem(m_treeUSBView, hChildTreeItem);
	
					// Enumerate newly arrived device

					EnumeratePort(hTreeItem, hInsertAfter, hHubDevice, i);

					// Expand 

					WalkTree(m_treeUSBView, hTreeItem, ExpandItem, NULL); 

					// TODO:
					// Return from function. No need to iterate
					// (Use SetJmp, LongJmp to unwind the call stack
					// efficiently)
				}

				free(usbConnectionInfo);
				usbConnectionInfo = NULL;
			}

			CloseHandle(hHubDevice);
		}
		while(FALSE);
		// END PROCESS

		// Recursively call WalkTree on the node's first sibling.
    
		WalkDeviceTreeAndFindArrivedDevice(
			TreeView_GetNextSibling(m_treeUSBView, hTreeItem));
	}
	while(FALSE);
}

/*
DESCRIPTION:

  Handles Device Removal
  Reenumerates the device/driver Tree

ARGUMENTS:

  NONE
  
RETURN:

  VOID
*/
VOID CUSBView::OnDeviceRemoval()
{
	UT_LOG("[OnDeviceRemoval]Enter");

	WalkDeviceTreeAndDeleteRemovedDevice(m_hTreeRoot);

	UT_LOG("[OnDeviceRemoval]Exit");
}

/*
DESCRIPTION:

  This function walks through the USB Device tree
  to find the removed device. Hub Devices are processed
  since removal happens at hub ports

ARGUMENTS:

  [IN] hTreeItem	-	Handle to the parent tree item
  
RETURN:

  VOID
*/
VOID CUSBView::WalkDeviceTreeAndDeleteRemovedDevice(HTREEITEM hTreeItem)
{
	BOOL retVal;
	ULONG numberOfPorts = 0;
	HTREEITEM hChildTreeItem;
	HTREEITEM hInsertAfter = TVI_FIRST;
	HANDLE hHubDevice;

	PUSBDEVICEINFO usbDeviceInfo = NULL;
	PUSBDEVICEINFO childUsbDeviceInfo = NULL;
	PUSB_NODE_CONNECTION_INFORMATION_EX usbConnectionInfo = NULL;

	do
	{
		if (NULL == hTreeItem)
		{
			break;
		}

		// Recursively call WalkTree on the node's first child.
    
		WalkDeviceTreeAndDeleteRemovedDevice(
			TreeView_GetNextSibling(m_treeUSBView, hTreeItem));

		// START PROCESS
		do
		{
			usbDeviceInfo = GetUsbDeviceInfo(m_treeUSBView, hTreeItem);

			if(NULL == usbDeviceInfo) 
			{
				break;
			}

			// Process only if device is a USB Hub
			if(UsbHubDevice != usbDeviceInfo->devType)
			{
				break;
			}

			if(NULL == usbDeviceInfo->hubInfo)
			{
				break;
			}

			// Get number of ports
			numberOfPorts = \
				usbDeviceInfo->hubInfo->u.HubInformation.HubDescriptor.bNumberOfPorts;

			// Get child tree item

			hChildTreeItem = TreeView_GetChild(m_treeUSBView, hTreeItem);

			if(NULL == hChildTreeItem)
			{
				break;
			}

			if(NULL == usbDeviceInfo->symbolicLinkName)
			{
				break;
			}

			// Open hub device

			hHubDevice = CreateFile(usbDeviceInfo->symbolicLinkName,
				GENERIC_WRITE,
				FILE_SHARE_WRITE,
				NULL,
				OPEN_EXISTING,
				0,
				NULL);

			if(INVALID_HANDLE_VALUE == hHubDevice)
			{
				break;
			}				

			// Iterate through the ports
			for(ULONG i = 1; i <= numberOfPorts; i++)
			{
				if(i != 1)
				{
					hInsertAfter = hChildTreeItem;

					hChildTreeItem = TreeView_GetNextSibling(m_treeUSBView,
						hChildTreeItem);

					if(NULL == hChildTreeItem)
					{
						break;
					}
				}

				// Get child item
				
				childUsbDeviceInfo = GetUsbDeviceInfo(m_treeUSBView, hChildTreeItem);

				if(NULL == childUsbDeviceInfo)
				{
					continue;
				}

				// If no device 
				if(UsbPort == childUsbDeviceInfo->devType)
				{
					continue;
				}

				// A device was present at this port.
				// Check the connection status now

				retVal = GetNodeConnectionInformation(hHubDevice,
					i,
					&usbConnectionInfo);

				if(FALSE == retVal)
				{
					continue;
				}

				// Check if the device is removed
				if(DeviceConnected != usbConnectionInfo->ConnectionStatus)
				{
					// Cleanup child tree
			
					WalkTree(m_treeUSBView, 
						TreeView_GetChild(m_treeUSBView, hChildTreeItem),
						CleanupItem,
						NULL);

					// Delete 

					CleanupItem(m_treeUSBView, hChildTreeItem, NULL);
					TreeView_DeleteItem(m_treeUSBView, hChildTreeItem);
	
					// Enumerate the port

					EnumeratePort(hTreeItem, hInsertAfter, hHubDevice, i);

					// TODO:
					// Return from function. No need to iterate
					// (Use SetJmp, LongJmp to unwind the call stack
					// efficiently)
				}

				free(usbConnectionInfo);
				usbConnectionInfo = NULL;
			}

			CloseHandle(hHubDevice);
		}
		while(FALSE);
		// END PROCESS

		// Recursively call WalkTree on the node's first sibling.
		WalkDeviceTreeAndDeleteRemovedDevice(
			TreeView_GetChild(m_treeUSBView, hTreeItem));
	}
	while(FALSE);
}

/*
DESCRIPTION:

  Checks whether string descriptors are present in 
  device or configuration descriptors

ARGUMENTS:

  [IN] DeviceDesc	-	Device Descriptor

  [IN] ConfigDesc	-	Configuration Descriptor
  
RETURN:

  BOOL
*/
BOOL CUSBView::AreThereStringDescriptors(PUSB_DEVICE_DESCRIPTOR DeviceDesc, 
								PUSB_CONFIGURATION_DESCRIPTOR ConfigDesc)
{
    PUCHAR descEnd = NULL;
    PUSB_COMMON_DESCRIPTOR commonDesc = NULL;

	UT_LOG("[AreThereStringDescriptors]Enter");

    //
    // Check Device Descriptor strings
    //
    if (DeviceDesc->iManufacturer || DeviceDesc->iProduct ||
        DeviceDesc->iSerialNumber)
    {
		UT_LOG("[AreThereStringDescriptors]Exit");
        return TRUE;
    }

    //
    // Check the Configuration and Interface Descriptor strings
    //
    descEnd = (PUCHAR)ConfigDesc + ConfigDesc->wTotalLength;

    commonDesc = (PUSB_COMMON_DESCRIPTOR)ConfigDesc;

    while ((PUCHAR)commonDesc + sizeof(USB_COMMON_DESCRIPTOR) < descEnd &&
           (PUCHAR)commonDesc + commonDesc->bLength <= descEnd)
    {
        switch (commonDesc->bDescriptorType)
        {
            case USB_CONFIGURATION_DESCRIPTOR_TYPE:
                if (commonDesc->bLength != sizeof(USB_CONFIGURATION_DESCRIPTOR))
                {
                    break;
                }
                if (((PUSB_CONFIGURATION_DESCRIPTOR)commonDesc)->iConfiguration)
                {
					UT_LOG("[AreThereStringDescriptors]Exit");
                    return TRUE;
                }
                commonDesc = (PUSB_COMMON_DESCRIPTOR)((ULONG_PTR)commonDesc + commonDesc->bLength);
                continue;

            case USB_INTERFACE_DESCRIPTOR_TYPE:
                if (commonDesc->bLength != sizeof(USB_INTERFACE_DESCRIPTOR))
                {
                    break;
                }
                if (((PUSB_INTERFACE_DESCRIPTOR)commonDesc)->iInterface)
                {
					UT_LOG("[AreThereStringDescriptors]Exit");
                    return TRUE;
                }
                commonDesc = (PUSB_COMMON_DESCRIPTOR)((ULONG_PTR)commonDesc + commonDesc->bLength);
                continue;

            default:
                commonDesc = (PUSB_COMMON_DESCRIPTOR)((ULONG_PTR)commonDesc + commonDesc->bLength);
                continue;
        }
        break;
    }

	UT_LOG("[AreThereStringDescriptors]Exit");
    return FALSE;
}

/*
DESCRIPTION:

  Retreives all string descriptors

ARGUMENTS:

  [IN] hHubDevice		-	Hub Handle

  [IN] ConnectionIndex	-	Device port index

  [IN] DeviceDesc		-	Device Descriptor

  [IN] ConfigDesc		-	Configuration Descriptor
  
RETURN:

  String Descriptor List Pointer
*/
PSTRING_DESCRIPTOR_NODE CUSBView::GetAllStringDescriptors (HANDLE hHubDevice,
													ULONG ConnectionIndex,
													PUSB_DEVICE_DESCRIPTOR DeviceDesc,
													PUSB_CONFIGURATION_DESCRIPTOR ConfigDesc)
{
    PSTRING_DESCRIPTOR_NODE supportedLanguagesString;
    PUSB_COMMON_DESCRIPTOR commonDesc;
    ULONG numLanguageIDs;
    USHORT *languageIDs;
    PUCHAR descEnd;

    UCHAR bInterfaceClass = 0;
    BOOL getMoreStrings = FALSE;
    HRESULT hr = S_OK;
    UCHAR uIndex = 1;

	UT_LOG("[GetAllStringDescriptors]Enter");

    //
    // Get the array of supported Language IDs, which is returned
    // in String Descriptor 0
    //
    supportedLanguagesString = GetStringDescriptor(hHubDevice, ConnectionIndex, 0, 0);
    if (supportedLanguagesString == NULL)
    {
		UT_LOG("[GetAllStringDescriptors]Exit");
        return NULL;
    }

    numLanguageIDs = (supportedLanguagesString->StringDescriptor->bLength - 2) / 2;
    languageIDs = (USHORT *)&supportedLanguagesString->StringDescriptor->bString[0];

    //
    // Get the Device Descriptor strings
    //

    if (DeviceDesc->iManufacturer)
    {
		GetStringDescriptors(hHubDevice,
                            ConnectionIndex,
                            DeviceDesc->iManufacturer,
                            numLanguageIDs,
                            languageIDs,
                            supportedLanguagesString);
	}

    if (DeviceDesc->iProduct)
    {
		GetStringDescriptors(hHubDevice,
                            ConnectionIndex,
                            DeviceDesc->iProduct,
                            numLanguageIDs,
                            languageIDs,
                            supportedLanguagesString);
    }

    if (DeviceDesc->iSerialNumber)
    {
		GetStringDescriptors(hHubDevice,
                            ConnectionIndex,
                            DeviceDesc->iSerialNumber,
                            numLanguageIDs,
                            languageIDs,
                            supportedLanguagesString);
    }

    //
    // Get the Configuration and Interface Descriptor strings
    //

    descEnd = (PUCHAR)ConfigDesc + ConfigDesc->wTotalLength;
    commonDesc = (PUSB_COMMON_DESCRIPTOR)ConfigDesc;

    while ((PUCHAR)commonDesc + sizeof(USB_COMMON_DESCRIPTOR) < descEnd &&
           (PUCHAR)commonDesc + commonDesc->bLength <= descEnd)
    {
		if(commonDesc->bLength == 0)
		{
			break;
		}

        switch (commonDesc->bDescriptorType)
        {
            case USB_CONFIGURATION_DESCRIPTOR_TYPE:
                if (commonDesc->bLength != sizeof(USB_CONFIGURATION_DESCRIPTOR))
                {
                    break;
                }
                if (((PUSB_CONFIGURATION_DESCRIPTOR)commonDesc)->iConfiguration)
                {
					GetStringDescriptors(
                                        hHubDevice,
                                        ConnectionIndex,
                                        ((PUSB_CONFIGURATION_DESCRIPTOR)commonDesc)->iConfiguration,
                                        numLanguageIDs,
                                        languageIDs,
                                        supportedLanguagesString);
                }
                commonDesc = (PUSB_COMMON_DESCRIPTOR)((ULONG_PTR)commonDesc + commonDesc->bLength);
                continue;

			case USB_INTERFACE_ASSOCIATION_DESCRIPTOR_TYPE:
                if (commonDesc->bLength != sizeof(USB_INTERFACE_ASSOCIATION_DESCRIPTOR))
                {
                    break;
                }
                if (((PUSB_INTERFACE_ASSOCIATION_DESCRIPTOR)commonDesc)->iFunction)
                {
					GetStringDescriptors(
                                        hHubDevice,
                                        ConnectionIndex,
                                        ((PUSB_INTERFACE_ASSOCIATION_DESCRIPTOR)commonDesc)->iFunction,
                                        numLanguageIDs,
                                        languageIDs,
                                        supportedLanguagesString);
                }
                commonDesc = (PUSB_COMMON_DESCRIPTOR)((ULONG_PTR)commonDesc + commonDesc->bLength);
                continue;

            case USB_INTERFACE_DESCRIPTOR_TYPE:
                if (commonDesc->bLength != sizeof(USB_INTERFACE_DESCRIPTOR) &&
                    commonDesc->bLength != sizeof(USB_INTERFACE_DESCRIPTOR2))
                {
                    break;
                }
                if (((PUSB_INTERFACE_DESCRIPTOR)commonDesc)->iInterface)
                {
					GetStringDescriptors(
										hHubDevice,
										ConnectionIndex,
										((PUSB_INTERFACE_DESCRIPTOR)commonDesc)->iInterface,
										numLanguageIDs,
										languageIDs,
										supportedLanguagesString);
                }
                //
                // We need to display more string descriptors for the following
                // interface classes
                //
                bInterfaceClass = ((PUSB_INTERFACE_DESCRIPTOR)commonDesc)->bInterfaceClass;
                if (bInterfaceClass == USB_CLASS_VIDEO)
                {
                    getMoreStrings = TRUE;
                }

                commonDesc = (PUSB_COMMON_DESCRIPTOR)((ULONG_PTR)commonDesc + commonDesc->bLength);
                continue;

            default:
                commonDesc = (PUSB_COMMON_DESCRIPTOR)((ULONG_PTR)commonDesc + commonDesc->bLength);
                continue;
        }
        break;
    }

    if (getMoreStrings)
    {
        //
        // We might need to display strings later that are referenced only in
        // class-specific descriptors. Get String Descriptors 1 through 32 (an
        // arbitrary upper limit for Strings needed due to "bad devices"
        // returning an infinite repeat of Strings 0 through 4) until one is not
        // found.
        //
        // There are also "bad devices" that have issues even querying 1-32, but
        // historically USBView made this query, so the query should be safe for
        // video devices.
        //
        for (uIndex = 1; SUCCEEDED(hr) && (uIndex < 32); uIndex++) 
        {
            hr = GetStringDescriptors(hHubDevice,
                                      ConnectionIndex,
                                      uIndex,
                                      numLanguageIDs,
                                      languageIDs,
                                      supportedLanguagesString);
        }
    }

	UT_LOG("[GetAllStringDescriptors]Exit");
    return supportedLanguagesString;
}

/*
DESCRIPTION:

  Get String Descriptor at give index of the specified device (port)

ARGUMENTS:

  [IN] hHubDevice		-	Hub Handle

  [IN] ConnectionIndex	-	Device port index

  [IN] DescriptorIndex	-	Index of String Descriptor

  [IN] LanguageID		-	Language in which string should be requested
  
RETURN:

  String Descriptor List Pointer
*/
PSTRING_DESCRIPTOR_NODE CUSBView::GetStringDescriptor (HANDLE hHubDevice, ULONG ConnectionIndex,
													UCHAR DescriptorIndex, USHORT LanguageID)
{
    BOOL success;
    ULONG nBytes, nBytesReturned;
    UCHAR stringDescReqBuf[sizeof(USB_DESCRIPTOR_REQUEST) +
                             MAXIMUM_USB_STRING_LENGTH];

    PUSB_DESCRIPTOR_REQUEST stringDescReq;
    PUSB_STRING_DESCRIPTOR  stringDesc;
    PSTRING_DESCRIPTOR_NODE stringDescNode;

    nBytes = sizeof(stringDescReqBuf);

    stringDescReq = (PUSB_DESCRIPTOR_REQUEST)stringDescReqBuf;
    stringDesc = (PUSB_STRING_DESCRIPTOR)(stringDescReq+1);

    // Zero fill the entire request structure
    //
    memset(stringDescReq, 0, nBytes);

    // Indicate the port from which the descriptor will be requested
    //
    stringDescReq->ConnectionIndex = ConnectionIndex;

    //
    // USBHUB uses URB_FUNCTION_GET_DESCRIPTOR_FROM_DEVICE to process this
    // IOCTL_USB_GET_DESCRIPTOR_FROM_NODE_CONNECTION request.
    //
    // USBD will automatically initialize these fields:
    //     bmRequest = 0x80
    //     bRequest  = 0x06
    //
    // We must inititialize these fields:
    //     wValue    = Descriptor Type (high) and Descriptor Index (low byte)
    //     wIndex    = Zero (or Language ID for String Descriptors)
    //     wLength   = Length of descriptor buffer
    //
    stringDescReq->SetupPacket.wValue = (USB_STRING_DESCRIPTOR_TYPE << 8)
                                        | DescriptorIndex;

    stringDescReq->SetupPacket.wIndex = LanguageID;

    stringDescReq->SetupPacket.wLength = (USHORT)(nBytes - sizeof(USB_DESCRIPTOR_REQUEST));

    // Now issue the get descriptor request.
    //
    success = DeviceIoControl(hHubDevice,
                              IOCTL_USB_GET_DESCRIPTOR_FROM_NODE_CONNECTION,
                              stringDescReq,
                              nBytes,
                              stringDescReq,
                              nBytes,
                              &nBytesReturned,
                              NULL);

    //
    // Do some sanity checks on the return from the get descriptor request.
    //

    if (!success)
    {
        return NULL;
    }

    if (nBytesReturned < 2)
    {
        return NULL;
    }

    if (stringDesc->bDescriptorType != USB_STRING_DESCRIPTOR_TYPE)
    {
        return NULL;
    }

    if (stringDesc->bLength != nBytesReturned - sizeof(USB_DESCRIPTOR_REQUEST))
    {
        return NULL;
    }

    if (stringDesc->bLength % 2 != 0)
    {
        return NULL;
    }

    //
    // Looks good, allocate some (zero filled) space for the string descriptor
    // node and copy the string descriptor to it.
    //

    stringDescNode = (PSTRING_DESCRIPTOR_NODE)malloc(sizeof(STRING_DESCRIPTOR_NODE) +
                                                    stringDesc->bLength);

    if (stringDescNode == NULL)
    {
        return NULL;
    }

	memset(stringDescNode, 0, sizeof(STRING_DESCRIPTOR_NODE) + stringDesc->bLength);

    stringDescNode->DescriptorIndex = DescriptorIndex;
    stringDescNode->LanguageID = LanguageID;

    memcpy(stringDescNode->StringDescriptor,
           stringDesc,
           stringDesc->bLength);

    return stringDescNode;
}

/*
DESCRIPTION:

  Get all string descriptors from the device

ARGUMENTS:

  [IN] hHubDevice		-	Hub Handle

  [IN] ConnectionIndex	-	Device port index

  [IN] DescriptorIndex	-	Index of String Descriptor

  [IN] NumLanguageIDs	-	Number of languages in which string should be requested

  [IN] LanguageIDs		-	Languages in which string should be requested

  [IN] StringDescNodeHead -	First node in linked list of device's string descriptor
  
RETURN:

  HRESULT
*/
HRESULT CUSBView::GetStringDescriptors (HANDLE hHubDevice, ULONG ConnectionIndex,
														UCHAR DescriptorIndex, ULONG NumLanguageIDs, 
														USHORT *LanguageIDs, PSTRING_DESCRIPTOR_NODE StringDescNodeHead)
{
    PSTRING_DESCRIPTOR_NODE tail = NULL;
    PSTRING_DESCRIPTOR_NODE trailing = NULL;
    ULONG i = 0;

    //
    // Go to the end of the linked list, searching for the requested index to
    // see if we've already retrieved it
    //
    for (tail = StringDescNodeHead; tail != NULL; tail = tail->Next)
    {
        if (tail->DescriptorIndex == DescriptorIndex)
        {
            return S_OK;
        }

        trailing = tail;
    }

    tail = trailing;

    //
    // Get the next String Descriptor. If this is NULL, then we're done (return)
    // Otherwise, loop through all Language IDs
    //
    for (i = 0; (tail != NULL) && (i < NumLanguageIDs); i++)
    {
        tail->Next = GetStringDescriptor(hHubDevice,
                                         ConnectionIndex,
                                         DescriptorIndex,
                                         LanguageIDs[i]);

        tail = tail->Next;
    }

    if (tail == NULL)
    {
        return E_FAIL;
    } else {
        return S_OK;
    }
}

