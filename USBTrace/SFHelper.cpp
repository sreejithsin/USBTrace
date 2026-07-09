/***************************************************************************
*
* Copyright (C) 2004 - 2011 SysNucleus
*
* NAME:
*	
*	SFHelper.cpp
*
* DESCRIPTION:
*
*	Implementation of the CSFHelper Class 
*
*	Helper class for Search and Filter features
*	
*
* HISTORY: 
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	Oct 02, 2004	-	1.0	-	Sreejith	-	Initial Version
*
*	Dec 28, 2007	-	2.0.2-	Sreejith	-	Added filter/search for
*												status, direction & data 
*
*	Aug 27, 2008	-	2.1.4-	Sreejith	-	Added endpoint based matching
*
*	Feb 14, 2011	-	2.6	-	Sreejith	-	Added
*												URB_FUNCTION_GET_MS_FEATURE_DESCRIPTOR
*
****************************************************************************/

#include "stdafx.h"
#include "USBTrace.h"
#include "SFHelper.h"
#include "ntddk.h"
#include "wdm.h"
#include <winioctl.h>
#include ".\inc\usbioctl.h"

#include <windows.h>

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CSFHelper::CSFHelper(CTreeCtrl *pTreeRequest, CComboBox *pComboStatus,
		CComboBox *pComboDir, CComboBox *pComboData)
{
	m_pTreeRequest = pTreeRequest;
	m_pComboStatus = pComboStatus;
	m_pComboDir = pComboDir;
	m_pComboData = pComboData;

	m_bApplyFilter = m_bApplyTrigger = FALSE;

	m_nStatus = STATUS_ALL;
	m_nData = DATA_ALL;
	m_nDirection = DIR_ALL;

	ClearEndpointData();
}

CSFHelper::~CSFHelper()
{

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

RETURN:

  [OUT] hLeaf	- Handle to the newly added leaf
*/
HTREEITEM CSFHelper::AddLeaf(HWND hTreeWnd, 
						 	 HTREEITEM hParent, 
	 						 LPARAM lParam, 
							 PCHAR displayText)
{
	HTREEITEM hLeaf;
	TV_INSERTSTRUCT treeStruct;

	do
	{
		if(NULL == displayText)
		{
			break;
		}

		// Init tree struct

		treeStruct.hParent = hParent;

		treeStruct.hInsertAfter = TVI_LAST;

		treeStruct.item.mask = TVIF_TEXT | TVIF_PARAM;

		treeStruct.item.pszText = displayText;

		treeStruct.item.lParam = lParam;
		
		// Add item to tree control

		hLeaf = TreeView_InsertItem(hTreeWnd, &treeStruct);

	}while(FALSE);

	return hLeaf;
}

/*
DESCRIPTION:

  Populates the Request Tree 

ARGUMENTS:

  NONE

RETURN:

  VOID
*/
VOID CSFHelper::PopulateRequestTree()
{
	// URB

	m_hUrb = AddLeaf(*m_pTreeRequest, TVI_ROOT, 0, "USB Request Blocks (URB)");
	PopulateUrbs(m_hUrb);

	// Expand
	TreeView_Expand(*m_pTreeRequest, m_hUrb, TVE_EXPAND);

	// Internal IOCLTs

	m_hUsbInternal = AddLeaf(*m_pTreeRequest, TVI_ROOT, 0, "USB Internal IOCTLs");
	PopulateUsbInternal(m_hUsbInternal);

	// Usermode IOCTLs
	
	m_hUsbUserMode = AddLeaf(*m_pTreeRequest, TVI_ROOT, 0, "USB User Mode IOCTLs");
	PopulateUsbUserMode(m_hUsbUserMode);

	// PNP

	m_hPnp = AddLeaf(*m_pTreeRequest, TVI_ROOT, 0, "PNP IRPs");
	
	// Power
	
	m_hPower = AddLeaf(*m_pTreeRequest, TVI_ROOT, 0, "Power IRPs");
}

/*
DESCRIPTION:

  Populates Internal Usb IOCTLs

ARGUMENTS:

  [IN] hUsbInternal	- Parent tree item

RETURN:

  VOID
*/
VOID CSFHelper::PopulateUsbInternal(HTREEITEM hUsbInternal)
{
	AddLeaf(*m_pTreeRequest, hUsbInternal, 
		IOCTL_INTERNAL_USB_RESET_PORT,"IOCTL_INTERNAL_USB_RESET_PORT");

	AddLeaf(*m_pTreeRequest, hUsbInternal, 
		IOCTL_INTERNAL_USB_GET_ROOTHUB_PDO,"IOCTL_INTERNAL_USB_GET_ROOTHUB_PDO");

	AddLeaf(*m_pTreeRequest, hUsbInternal, 
		IOCTL_INTERNAL_USB_GET_PORT_STATUS,"IOCTL_INTERNAL_USB_GET_PORT_STATUS");

	AddLeaf(*m_pTreeRequest, hUsbInternal, 
		IOCTL_INTERNAL_USB_ENABLE_PORT,"IOCTL_INTERNAL_USB_ENABLE_PORT");

	AddLeaf(*m_pTreeRequest, hUsbInternal, 
		IOCTL_INTERNAL_USB_SUBMIT_IDLE_NOTIFICATION,"IOCTL_INTERNAL_USB_SUBMIT_IDLE_NOTIFICATION");

	AddLeaf(*m_pTreeRequest, hUsbInternal, 
		IOCTL_INTERNAL_USB_GET_HUB_COUNT,"IOCTL_INTERNAL_USB_GET_HUB_COUNT");

	AddLeaf(*m_pTreeRequest, hUsbInternal, 
		IOCTL_INTERNAL_USB_CYCLE_PORT,"IOCTL_INTERNAL_USB_CYCLE_PORT");

	AddLeaf(*m_pTreeRequest, hUsbInternal, 
		IOCTL_INTERNAL_USB_GET_HUB_NAME,"IOCTL_INTERNAL_USB_GET_HUB_NAME");

	AddLeaf(*m_pTreeRequest, hUsbInternal, 
		IOCTL_INTERNAL_USB_GET_BUS_INFO,"IOCTL_INTERNAL_USB_GET_BUS_INFO");

	AddLeaf(*m_pTreeRequest, hUsbInternal, 
		IOCTL_INTERNAL_USB_GET_CONTROLLER_NAME,"IOCTL_INTERNAL_USB_GET_CONTROLLER_NAME");

	AddLeaf(*m_pTreeRequest, hUsbInternal, 
		IOCTL_INTERNAL_USB_GET_BUSGUID_INFO,"IOCTL_INTERNAL_USB_GET_BUSGUID_INFO");

	AddLeaf(*m_pTreeRequest, hUsbInternal, 
		IOCTL_INTERNAL_USB_GET_PARENT_HUB_INFO,"IOCTL_INTERNAL_USB_GET_PARENT_HUB_INFO");

	AddLeaf(*m_pTreeRequest, hUsbInternal, 
		IOCTL_INTERNAL_USB_GET_DEVICE_HANDLE,"IOCTL_INTERNAL_USB_GET_DEVICE_HANDLE");
}

/*
DESCRIPTION:

  Populates user mode Usb IOCTLs

ARGUMENTS:

  [IN] hUsbUserMode	- Parent tree item

RETURN:

  VOID
*/
VOID CSFHelper::PopulateUsbUserMode(HTREEITEM hUsbUserMode)
{
	AddLeaf(*m_pTreeRequest, hUsbUserMode, 
		IOCTL_USB_HCD_GET_STATS_1,"IOCTL_USB_HCD_GET_STATS_1");

	AddLeaf(*m_pTreeRequest, hUsbUserMode, 
		IOCTL_USB_HCD_GET_STATS_2,"IOCTL_USB_HCD_GET_STATS_2");

	AddLeaf(*m_pTreeRequest, hUsbUserMode, 
		IOCTL_USB_HCD_DISABLE_PORT,"IOCTL_USB_HCD_DISABLE_PORT");

	AddLeaf(*m_pTreeRequest, hUsbUserMode, 
		IOCTL_USB_HCD_ENABLE_PORT,"IOCTL_USB_HCD_ENABLE_PORT");

	AddLeaf(*m_pTreeRequest, hUsbUserMode, 
		IOCTL_USB_DIAGNOSTIC_MODE_ON,"IOCTL_USB_DIAGNOSTIC_MODE_ON");

	AddLeaf(*m_pTreeRequest, hUsbUserMode, 
		IOCTL_USB_DIAGNOSTIC_MODE_OFF,"IOCTL_USB_DIAGNOSTIC_MODE_OFF");

	AddLeaf(*m_pTreeRequest, hUsbUserMode, 
		IOCTL_USB_GET_ROOT_HUB_NAME,"IOCTL_USB_GET_ROOT_HUB_NAME");

	AddLeaf(*m_pTreeRequest, hUsbUserMode, 
		IOCTL_GET_HCD_DRIVERKEY_NAME,"IOCTL_GET_HCD_DRIVERKEY_NAME");

	AddLeaf(*m_pTreeRequest, hUsbUserMode, 
		IOCTL_USB_GET_NODE_INFORMATION,"IOCTL_USB_GET_NODE_INFORMATION");

	AddLeaf(*m_pTreeRequest, hUsbUserMode, 
		IOCTL_USB_GET_NODE_CONNECTION_INFORMATION,"IOCTL_USB_GET_NODE_CONNECTION_INFORMATION");

	AddLeaf(*m_pTreeRequest, hUsbUserMode, 
		IOCTL_USB_GET_NODE_CONNECTION_ATTRIBUTES,"IOCTL_USB_GET_NODE_CONNECTION_ATTRIBUTES");

	AddLeaf(*m_pTreeRequest, hUsbUserMode, 
		IOCTL_USB_GET_DESCRIPTOR_FROM_NODE_CONNECTION,"IOCTL_USB_GET_DESCRIPTOR_FROM_NODE_CONNECTION");

	AddLeaf(*m_pTreeRequest, hUsbUserMode, 
		IOCTL_USB_GET_NODE_CONNECTION_NAME,"IOCTL_USB_GET_NODE_CONNECTION_NAME");

	AddLeaf(*m_pTreeRequest, hUsbUserMode, 
		IOCTL_USB_DIAG_IGNORE_HUBS_ON,"IOCTL_USB_DIAG_IGNORE_HUBS_ON");

	AddLeaf(*m_pTreeRequest, hUsbUserMode, 
		IOCTL_USB_DIAG_IGNORE_HUBS_OFF,"IOCTL_USB_DIAG_IGNORE_HUBS_OFF");

	AddLeaf(*m_pTreeRequest, hUsbUserMode, 
		IOCTL_USB_GET_NODE_CONNECTION_DRIVERKEY_NAME,"IOCTL_USB_GET_NODE_CONNECTION_DRIVERKEY_NAME");

	AddLeaf(*m_pTreeRequest, hUsbUserMode, 
		IOCTL_USB_GET_HUB_CAPABILITIES,"IOCTL_USB_GET_HUB_CAPABILITIES");

	AddLeaf(*m_pTreeRequest, hUsbUserMode, 
		IOCTL_USB_GET_HUB_CAPABILITIES_EX,"IOCTL_USB_GET_HUB_CAPABILITIES_EX");

	AddLeaf(*m_pTreeRequest, hUsbUserMode, 
		IOCTL_USB_GET_NODE_CONNECTION_INFORMATION_EX,"IOCTL_USB_GET_NODE_CONNECTION_INFORMATION_EX");

	AddLeaf(*m_pTreeRequest, hUsbUserMode, 
		IOCTL_USB_HUB_CYCLE_PORT,"IOCTL_USB_HUB_CYCLE_PORT");

	AddLeaf(*m_pTreeRequest, hUsbUserMode, 
		IOCTL_USB_USER_REQUEST,"IOCTL_USB_USER_REQUEST");	
}

/*
DESCRIPTION:

  Populates URB requests

ARGUMENTS:

  [IN] hUrb	- Parent tree item

RETURN:

  VOID
*/
VOID CSFHelper::PopulateUrbs(HTREEITEM hUrb)
{
	AddLeaf(*m_pTreeRequest, hUrb, 
		URB_FUNCTION_SELECT_CONFIGURATION,"SELECT_CONFIGURATION");

	AddLeaf(*m_pTreeRequest, hUrb, 
		URB_FUNCTION_SELECT_INTERFACE,"SELECT_INTERFACE");

	AddLeaf(*m_pTreeRequest, hUrb, 
		URB_FUNCTION_ABORT_PIPE,"ABORT_PIPE");

	AddLeaf(*m_pTreeRequest, hUrb, 
		URB_FUNCTION_TAKE_FRAME_LENGTH_CONTROL,"TAKE_FRAME_LENGTH_CONTROL");

	AddLeaf(*m_pTreeRequest, hUrb, 
		URB_FUNCTION_RELEASE_FRAME_LENGTH_CONTROL,"RELEASE_FRAME_LENGTH_CONTROL");

	AddLeaf(*m_pTreeRequest, hUrb, 
		URB_FUNCTION_GET_FRAME_LENGTH,"GET_FRAME_LENGTH");

	AddLeaf(*m_pTreeRequest, hUrb, 
		URB_FUNCTION_SET_FRAME_LENGTH,"SET_FRAME_LENGTH");

	AddLeaf(*m_pTreeRequest, hUrb, 
		URB_FUNCTION_GET_CURRENT_FRAME_NUMBER,"GET_CURRENT_FRAME_NUMBER");

	AddLeaf(*m_pTreeRequest, hUrb, 
		URB_FUNCTION_CONTROL_TRANSFER,"CONTROL_TRANSFER");

	AddLeaf(*m_pTreeRequest, hUrb, 
		URB_FUNCTION_CONTROL_TRANSFER_EX,"CONTROL_TRANSFER_EX");

	AddLeaf(*m_pTreeRequest, hUrb, 
		URB_FUNCTION_GET_PIPE_IO_POLICY,"GET_PIPE_IO_POLICY");

	AddLeaf(*m_pTreeRequest, hUrb, 
		URB_FUNCTION_SET_PIPE_IO_POLICY,"SET_PIPE_IO_POLICY");

	AddLeaf(*m_pTreeRequest, hUrb, 
		URB_FUNCTION_BULK_OR_INTERRUPT_TRANSFER,"BULK_OR_INTERRUPT_TRANSFER");

	AddLeaf(*m_pTreeRequest, hUrb, 
		URB_FUNCTION_ISOCH_TRANSFER,"ISOCH_TRANSFER");

	AddLeaf(*m_pTreeRequest, hUrb, 
		URB_FUNCTION_GET_DESCRIPTOR_FROM_DEVICE,"GET_DESCRIPTOR_FROM_DEVICE");

	AddLeaf(*m_pTreeRequest, hUrb, 
		URB_FUNCTION_SET_DESCRIPTOR_TO_DEVICE,"SET_DESCRIPTOR_TO_DEVICE");

	AddLeaf(*m_pTreeRequest, hUrb, 
		URB_FUNCTION_SET_FEATURE_TO_DEVICE,"SET_FEATURE_TO_DEVICE");

	AddLeaf(*m_pTreeRequest, hUrb, 
		URB_FUNCTION_SET_FEATURE_TO_INTERFACE,"SET_FEATURE_TO_INTERFACE");

	AddLeaf(*m_pTreeRequest, hUrb, 
		URB_FUNCTION_SET_FEATURE_TO_ENDPOINT,"SET_FEATURE_TO_ENDPOINT");

	AddLeaf(*m_pTreeRequest, hUrb, 
		URB_FUNCTION_CLEAR_FEATURE_TO_DEVICE,"CLEAR_FEATURE_TO_DEVICE");

	AddLeaf(*m_pTreeRequest, hUrb, 
		URB_FUNCTION_CLEAR_FEATURE_TO_INTERFACE,"CLEAR_FEATURE_TO_INTERFACE");

	AddLeaf(*m_pTreeRequest, hUrb, 
		URB_FUNCTION_CLEAR_FEATURE_TO_ENDPOINT,"CLEAR_FEATURE_TO_ENDPOINT");

	AddLeaf(*m_pTreeRequest, hUrb, 
		URB_FUNCTION_GET_STATUS_FROM_DEVICE,"GET_STATUS_FROM_DEVICE");

	AddLeaf(*m_pTreeRequest, hUrb, 
		URB_FUNCTION_GET_STATUS_FROM_INTERFACE,"GET_STATUS_FROM_INTERFACE");

	AddLeaf(*m_pTreeRequest, hUrb, 
		URB_FUNCTION_GET_STATUS_FROM_ENDPOINT,"GET_STATUS_FROM_ENDPOINT");

	AddLeaf(*m_pTreeRequest, hUrb, 
		URB_FUNCTION_VENDOR_DEVICE,"VENDOR_DEVICE");

	AddLeaf(*m_pTreeRequest, hUrb, 
		URB_FUNCTION_VENDOR_INTERFACE,"VENDOR_INTERFACE");

	AddLeaf(*m_pTreeRequest, hUrb, 
		URB_FUNCTION_VENDOR_ENDPOINT,"VENDOR_ENDPOINT");

	AddLeaf(*m_pTreeRequest, hUrb, 
		URB_FUNCTION_CLASS_DEVICE,"CLASS_DEVICE");

	AddLeaf(*m_pTreeRequest, hUrb, 
		URB_FUNCTION_CLASS_INTERFACE,"CLASS_INTERFACE");

	AddLeaf(*m_pTreeRequest, hUrb, 
		URB_FUNCTION_CLASS_ENDPOINT,"CLASS_ENDPOINT");

	AddLeaf(*m_pTreeRequest, hUrb, 
		URB_FUNCTION_SYNC_RESET_PIPE_AND_CLEAR_STALL,"SYNC_RESET_PIPE_AND_CLEAR_STALL");

	AddLeaf(*m_pTreeRequest, hUrb, 
		URB_FUNCTION_CLASS_OTHER,"CLASS_OTHER");

	AddLeaf(*m_pTreeRequest, hUrb, 
		URB_FUNCTION_VENDOR_OTHER,"VENDOR_OTHER");

	AddLeaf(*m_pTreeRequest, hUrb, 
		URB_FUNCTION_GET_STATUS_FROM_OTHER,"GET_STATUS_FROM_OTHER");

	AddLeaf(*m_pTreeRequest, hUrb, 
		URB_FUNCTION_CLEAR_FEATURE_TO_OTHER,"CLEAR_FEATURE_TO_OTHER");

	AddLeaf(*m_pTreeRequest, hUrb, 
		URB_FUNCTION_SET_FEATURE_TO_OTHER,"SET_FEATURE_TO_OTHER");

	AddLeaf(*m_pTreeRequest, hUrb, 
		URB_FUNCTION_GET_DESCRIPTOR_FROM_ENDPOINT,"GET_DESCRIPTOR_FROM_ENDPOINT");

	AddLeaf(*m_pTreeRequest, hUrb, 
		URB_FUNCTION_SET_DESCRIPTOR_TO_ENDPOINT,"SET_DESCRIPTOR_TO_ENDPOINT");

	AddLeaf(*m_pTreeRequest, hUrb, 
		URB_FUNCTION_GET_CONFIGURATION,"GET_CONFIGURATION");

	AddLeaf(*m_pTreeRequest, hUrb, 
		URB_FUNCTION_GET_INTERFACE,"GET_INTERFACE");

	AddLeaf(*m_pTreeRequest, hUrb, 
		URB_FUNCTION_GET_DESCRIPTOR_FROM_INTERFACE,"GET_DESCRIPTOR_FROM_INTERFACE");

	AddLeaf(*m_pTreeRequest, hUrb, 
		URB_FUNCTION_SET_DESCRIPTOR_TO_INTERFACE,"SET_DESCRIPTOR_TO_INTERFACE");

	// Added in V2.6, Feb 2011

	AddLeaf(*m_pTreeRequest, hUrb,
		URB_FUNCTION_GET_MS_FEATURE_DESCRIPTOR, "GET_MS_FEATURE_DESCRIPTOR");

	AddLeaf(*m_pTreeRequest, hUrb, 
		URB_FUNCTION_SYNC_RESET_PIPE,"SYNC_RESET_PIPE");

	AddLeaf(*m_pTreeRequest, hUrb, 
		URB_FUNCTION_SYNC_CLEAR_STALL,"SYNC_CLEAR_STALL");
}

/*
DESCRIPTION:

  Refreshes all settings for Trigger/Filter/Search functionality

ARGUMENTS:

  [IN] nData		- Data Presence/Absent/Both

  [IN] nDirection	- IN/OUT/Both

  [IN] nStatua		- Success/Error/Both

  [IN] bUpdate		- TRUE if data is to be updated to list from dialog,
					  FALSE otherwise.
RETURN:

  VOID
*/
VOID CSFHelper::RefreshSFSettings(int nData, int nDirection, int nStatus,
								  BOOL bUpdate)
{
	m_nData = nData;
	m_nDirection = m_nDirection;
	m_nStatus = nStatus;

	RefreshAllLists(bUpdate);
}

/*
DESCRIPTION:

  Refreshes all lists

ARGUMENTS:

  [IN] bUpdate - TRUE if data is to be updated to list from dialog,
				 FALSE otherwise.

RETURN:

  VOID
*/
VOID CSFHelper::RefreshAllLists(BOOL bUpdate)
{
	// Reset all lists
	if(bUpdate)
	{
		memset(m_anUrbFunctionList, 0xFF, sizeof(m_anUrbFunctionList));
		memset(m_anUsbUserModeList, 0xFF, sizeof(m_anUsbUserModeList));
		memset(m_anUsbInternalList, 0xFF, sizeof(m_anUsbInternalList));
	}

	// URB List
	RefreshList(m_anUrbFunctionList, m_hUrb, bUpdate);

	// User mode USB IOCTLs List
	RefreshList(m_anUsbUserModeList, m_hUsbUserMode, bUpdate);

	// Internal USB IOCTLs List
	RefreshList(m_anUsbInternalList, m_hUsbInternal, bUpdate);

	if(bUpdate)
	{
		// General Settings Combo
		{
			m_nStatus = m_pComboStatus->GetCurSel();
			m_nDirection = m_pComboDir->GetCurSel();
			m_nData = m_pComboData->GetCurSel();
		}

		// All Urbs
		m_bAllUrb = m_pTreeRequest->GetCheck(m_hUrb);

		// All UserMode USB IOCTLs
		m_bAllUM = m_pTreeRequest->GetCheck(m_hUsbUserMode);

		// All Internal USB IOCTLs
		m_bAllInt = m_pTreeRequest->GetCheck(m_hUsbInternal);

		// PnP
		m_bPnp = m_pTreeRequest->GetCheck(m_hPnp);

		// Power
		m_bPower = m_pTreeRequest->GetCheck(m_hPower);
	}
	else
	{
		// General Settings Combo
		{
			m_pComboStatus->SetCurSel(m_nStatus);
			m_pComboDir->SetCurSel(m_nDirection);
			m_pComboData->SetCurSel(m_nData);
		}

		// All Urbs
		m_pTreeRequest->SetCheck(m_hUrb, m_bAllUrb);

		// All UserMode USB IOCTLs
		m_pTreeRequest->SetCheck(m_hUsbUserMode, m_bAllUM);

		// All Internal USB IOCTLs
		m_pTreeRequest->SetCheck(m_hUsbInternal, m_bAllInt);

		// PnP
		m_pTreeRequest->SetCheck(m_hPnp, m_bPnp);

		// Power
		m_pTreeRequest->SetCheck(m_hPower, m_bPower);
	}
}

/*
DESCRIPTION:

  Refreshes the given list

ARGUMENTS:

  [IN] anSearchList	- Search list array

  [IN] hParent		- Parent tree item

  [IN] bUpdate		- TRUE if data is to be updated to list from dialog,
					  FALSE otherwise.

RETURN:

  VOID
*/
VOID CSFHelper::RefreshList(PULONG anSearchList, HTREEITEM hParent, BOOL bUpdate)
{
	HTREEITEM hChildTreeItem;
	TV_ITEM treeItem;
	BOOL bSelectAll = FALSE;
	int i = 0;

	if(bUpdate)
	{
		// Check if the parent node is checked

		bSelectAll = m_pTreeRequest->GetCheck(hParent);
	}

	// Get first child

	hChildTreeItem = TreeView_GetChild(*m_pTreeRequest, hParent);

	while(hChildTreeItem)
	{
		// Get tree item

		treeItem.mask = TVIF_HANDLE | TVIF_PARAM;
		treeItem.hItem = hChildTreeItem;
		TreeView_GetItem(*m_pTreeRequest, &treeItem);

		// From data to window
		if(bUpdate && (m_pTreeRequest->GetCheck(hChildTreeItem) || bSelectAll))
		{
			anSearchList[i++] = (ULONG)treeItem.lParam;
		}
		// From window to data
		else
		{
			if(anSearchList[i] == (ULONG)treeItem.lParam)
			{
				m_pTreeRequest->SetCheck(hChildTreeItem);
				i++;
			}
		}

		// Continue with the next child

		hChildTreeItem = TreeView_GetNextSibling(*m_pTreeRequest, hChildTreeItem);
	}
}

/*
DESCRIPTION:

  Check whether the given log_data passes the 
  selection list filter (Status, Data, Direction)

ARGUMENTS:

  [IN] logData - Points to LOG_DATA

RETURN:

  BOOL
*/
BOOL CSFHelper::CheckForGeneralConditions(PLOG_DATA logData)
{
	BOOL retVal = TRUE;
	ULONG status = logData->irp.IoStatus.Status;

	// STATUS_PENDING (0x103) is not an error status

	if(status == 0x103)
	{
		status = 0;
	}

	do
	{
		if(m_nStatus != STATUS_ALL)
		{
			if((m_nStatus == STATUS_PASS) && \
				(status != 0))
			{
				retVal = FALSE;
				break;
			}

			if((m_nStatus == STATUS_ERROR) && \
				(status == 0))
			{
				retVal = FALSE;
				break;
			}
		}

		if(m_nData != DATA_ALL)
		{
			if((m_nData == DATA_PRESENT) && \
				!(logData->displayBuffer && logData->bufferLen))
			{
				retVal = FALSE;
				break;
			}

			if((m_nData == DATA_ABSENT) && \
				(logData->displayBuffer && logData->bufferLen))
			{
				retVal = FALSE;
				break;
			}
		}

		if(m_nDirection != DIR_ALL)
		{
			if((m_nDirection == DIR_IN) && !logData->in)
			{
				retVal = FALSE;
				break;
			}

			if((m_nDirection == DIR_OUT) && logData->in)
			{
				retVal = FALSE;
				break;
			}
		}

	}while(FALSE);

	return retVal;
}

/*
DESCRIPTION:

  Check whether the given log_data passes the 
  selection list filter

ARGUMENTS:

  [IN] logData - Points to LOG_DATA

RETURN:

  BOOL
*/
BOOL CSFHelper::CheckForMatch(PLOG_DATA logData)
{
	BOOL retVal = FALSE;
	int i = 0;

	do
	{
		if(NULL == logData)
		{
			break;
		}

		// Check data/status/direction

		retVal = CheckForGeneralConditions(logData);

		if(FALSE == retVal)
		{
			break;
		}

		// PNP requests
		if(m_bPnp)
		{
			if(IRP_MJ_PNP == logData->stack.MajorFunction)
			{
				retVal = TRUE;
				break;
			}
		}

		// Power requests
		if(m_bPower)
		{
			if(IRP_MJ_POWER == logData->stack.MajorFunction)
			{
				retVal = TRUE;
				break;
			}
		}

		// URB
		{
			if(logData->urbPresent)
			{
				retVal = CheckAgainstList(m_anUrbFunctionList, 
					URB_LIST_LEN,
					logData->urbHeader.Function);

				// Endpoint based checking

				if(retVal && m_bEndpointCheckEnabled)
				{
					retVal = CheckForEndpointMatch(logData);
				}

				if(retVal)
				{
					break;
				}
			}
		}

		// Internal USB IOCTL
		{
			if(logData->stack.MajorFunction = IRP_MJ_INTERNAL_DEVICE_CONTROL)
			{
				retVal = CheckAgainstList(m_anUsbInternalList, 
					USB_INT_LIST_LEN,
					logData->stack.Parameters.DeviceIoControl.IoControlCode);

				if(retVal)
				{
					break;
				}
			}
		}

		// User mode USB IOCTL
		{
			if(logData->stack.MajorFunction = IRP_MJ_DEVICE_CONTROL)
			{
				retVal = CheckAgainstList(m_anUsbUserModeList,
					USB_UM_LIST_LEN,
					logData->stack.Parameters.DeviceIoControl.IoControlCode);

				if(retVal)
				{
					break;
				}
			}
		}

	}
	while(FALSE);

	return retVal;
}

/*
DESCRIPTION:

  Check whether the given entry is present in the list

ARGUMENTS:

  [IN] anList	- List array

  [IN] listLen	- List array length

  [IN] x		- Entry to check

RETURN:

  BOOL
*/
BOOL CSFHelper::CheckAgainstList(PULONG anList, int listLen, ULONG x)
{
	BOOL retVal = FALSE;
	int i = 0;

	// Check against selected urb list

	while(anList[i] != 0xFFFF)
	{
		if(anList[i] == x)
		{
			retVal = TRUE;
			break;
		}

		i++;

		// Prevent out of range list access
		if(i >= listLen)
		{
			break;
		}
	}

	return retVal;
}

/*
DESCRIPTION:

  Check/Unchecks all child item of a given item

ARGUMENTS:

  [IN] hTreeItem	- Tree item whose children are to be processed

  [IN] bCheck		- Boolean indicating whether to check/uncheck

RETURN:

  VOID
*/
VOID CSFHelper::CheckAllChildren(HTREEITEM hTreeItem, BOOL bCheck)
{
	HTREEITEM hChildTreeItem;

	do
	{
		if(NULL == hTreeItem)
		{
			break;
		}

		// Get child

		hChildTreeItem = TreeView_GetChild(*m_pTreeRequest, hTreeItem);

		// Check all children

		while(hChildTreeItem)
		{
			m_pTreeRequest->SetCheck(hChildTreeItem, bCheck);

			// Next

			hChildTreeItem = TreeView_GetNextSibling(*m_pTreeRequest, hChildTreeItem);
		}

		m_pTreeRequest->UpdateData(FALSE);

	}
	while(FALSE);
}

/*
DESCRIPTION:

  Handles group checking

ARGUMENTS:

  NONE

RETURN:

  VOID
*/
VOID CSFHelper::TreeAutomaticModification()
{
	if(m_pTreeRequest->GetCheck(m_hUrb))
	{
		CheckAllChildren(m_hUrb, TRUE);
	}

	if(m_pTreeRequest->GetCheck(m_hUsbInternal))
	{
		CheckAllChildren(m_hUrb, TRUE);
	}

	if(m_pTreeRequest->GetCheck(m_hUsbUserMode))
	{
		CheckAllChildren(m_hUrb, TRUE);
	}
}

/*
DESCRIPTION:

  Save configuration to registry

ARGUMENTS:

  [IN] strRegKey - Registry key where the config is stored

RETURN:

  VOID
*/
VOID CSFHelper::SaveConfigToRegistry(CString strRegKey)
{
	CWinApp* app = AfxGetApp();

	// General Settings
	{
		app->WriteProfileInt(strRegKey, IDS_STATUS_PROFILE_NAME, m_nStatus);
		app->WriteProfileInt(strRegKey, IDS_DATA_PROFILE_NAME, m_nData);
		app->WriteProfileInt(strRegKey, IDS_DIR_PROFILE_NAME, m_nDirection);
	}

	// All Urbs
	app->WriteProfileInt(strRegKey, IDS_ALLURB_PROFILE_NAME, m_bAllUrb);

	// All UserMode USB IOCTLs
	app->WriteProfileInt(strRegKey, IDS_ALLUM_PROFILE_NAME, m_bAllUM);

	// All Internal USB IOCTLs
	app->WriteProfileInt(strRegKey, IDS_ALLINT_PROFILE_NAME, m_bAllInt);

	// Pnp
	app->WriteProfileInt(strRegKey, IDS_PNP_PROFILE_NAME, m_bPnp);
	
	// Power
	app->WriteProfileInt(strRegKey, IDS_POWER_PROFILE_NAME, m_bPower);

	// Urb
	app->WriteProfileBinary(strRegKey, 
		IDS_URBLIST_PROFILE_NAME,
		(LPBYTE)m_anUrbFunctionList,
		sizeof(m_anUrbFunctionList));

	// User mode USB IOCTL
	app->WriteProfileBinary(strRegKey, 
		IDS_UMLIST_PROFILE_NAME,
		(LPBYTE)m_anUsbUserModeList,
		sizeof(m_anUsbUserModeList));
	
	// Internal USB IOCTL
	app->WriteProfileBinary(strRegKey, 
		IDS_INTLIST_PROFILE_NAME,
		(LPBYTE)m_anUsbInternalList,
		sizeof(m_anUsbInternalList));
}

/*
DESCRIPTION:

  Load configuration from registry

ARGUMENTS:

  [IN] strRegKey - Registry key where the config is stored

RETURN:

  VOID
*/
VOID CSFHelper::LoadConfigFromRegistry(CString strRegKey)
{
	CWinApp* app = AfxGetApp();
	LPBYTE pData = NULL;
	UINT size = 0;

	// General Settings
	{
		m_nStatus = app->GetProfileInt(strRegKey, IDS_STATUS_PROFILE_NAME, DATA_ALL);
		m_nData = app->GetProfileInt(strRegKey, IDS_DATA_PROFILE_NAME, DATA_ALL);
		m_nDirection = app->GetProfileInt(strRegKey, IDS_DIR_PROFILE_NAME, DIR_ALL);
	}

	// All Urbs
	m_bAllUrb = app->GetProfileInt(strRegKey, IDS_ALLURB_PROFILE_NAME, 0);

	// All UserMode USB IOCTLs
	m_bAllUM = app->GetProfileInt(strRegKey, IDS_ALLUM_PROFILE_NAME, 0);

	// All Internal USB IOCTLs
	m_bAllInt = app->GetProfileInt(strRegKey, IDS_ALLINT_PROFILE_NAME, 0);

	// Pnp
	m_bPnp = app->GetProfileInt(strRegKey, IDS_PNP_PROFILE_NAME, 0);

	// Power
	m_bPower = app->GetProfileInt(strRegKey, IDS_POWER_PROFILE_NAME, 0);

	// Urb
	app->GetProfileBinary(strRegKey, 
		IDS_URBLIST_PROFILE_NAME,
		&pData,
		&size);

	if(size != sizeof(m_anUrbFunctionList))
	{
		memset(m_anUrbFunctionList, 0xFF, sizeof(m_anUrbFunctionList));
	}
	else
	{
		memcpy(m_anUrbFunctionList, pData, size);
	}

	if(pData)
	{
		free(pData);
		pData = NULL;
	}
	
	// User mode USB IOCTL
	app->GetProfileBinary(strRegKey, 
		IDS_UMLIST_PROFILE_NAME,
		&pData,
		&size);

	if(size != sizeof(m_anUsbUserModeList))
	{
		memset(m_anUsbUserModeList, 0xFF, sizeof(m_anUsbUserModeList));
	}
	else
	{
		memcpy(m_anUsbUserModeList, pData, size);
	}

	if(pData)
	{
		free(pData);
		pData = NULL;
	}
	
	// Internal USB IOCTL
	app->GetProfileBinary(strRegKey, 
		IDS_INTLIST_PROFILE_NAME,
		&pData,
		&size);

	if(size != sizeof(m_anUsbInternalList))
	{
		memset(m_anUsbInternalList, 0xFF, sizeof(m_anUsbInternalList));
	}
	else
	{
		memcpy(m_anUsbInternalList, pData, size);
	}

	if(pData)
	{
		free(pData);
		pData = NULL;
	}
}

/*
DESCRIPTION:

  Check/Uncheck all children of the given parent item.

ARGUMENTS:

  [IN] pTree	- Points to tree control

  [IN] hItem	- Parent tree item

  [IN] bCheck	- Checked state

RETURN:

  VOID
*/
void CSFHelper::RecurseCheck(CTreeCtrl *pTree, HTREEITEM hItem, BOOL bCheck)
{
    HTREEITEM hChild = pTree->GetChildItem(hItem);

    while(hChild)
    {
        pTree->SetCheck(hChild, bCheck);
        
		//RecurseCheck(pTree, hChild, bCheck);
        
		hChild = pTree->GetNextSiblingItem(hChild);
    } 
} 

/*
DESCRIPTION:

  Set the checked status of tree items based on a
  recent check state change.

  This function is called whenever the user left clicks
  or press space bar on a tree item (request tree).

ARGUMENTS:

  [IN] pTree			- Points to tree control

  [IN] bKeyboardTrigger	- Indicated whether the state change is
						  due to keyboard activity or not(mouse click).

RETURN:

  VOID
*/
void CSFHelper::SetCheckStatus(CTreeCtrl * pTree, BOOL bKeyboardTrigger)
{
	HTREEITEM hItem, hParent;	
    POINT pt;
	UINT uFlags = 0; 

	if(bKeyboardTrigger)
	{
		// If the state change is keyboard triggered,
		// get the active item directly.

		hItem = pTree->GetSelectedItem();
	}
	else
	{
		// If the state change is mouse triggered,
		// get the item from the current position of
		// the cursor.

		GetCursorPos(&pt);
     
		pTree->ScreenToClient(&pt);
    
		hItem = pTree->HitTest(pt, &uFlags); 
	}
	 
    if((hItem != NULL) && (bKeyboardTrigger || (uFlags & TVHT_ONITEMSTATEICON)))
    {
		// Get check state of the item

        BOOL bCheck = !pTree->GetCheck(hItem);

		// Reflect check state change in parent
		
		hParent = pTree->GetParentItem(hItem);

		// The parent item is never checked based on
		// child's state. Only reflect 'not checked' state.

		if(hParent && !bCheck)
		{
			pTree->SetCheck(hParent, bCheck);
		}

		// Reflect check state in children
        
        RecurseCheck(pTree, hItem, bCheck );
    } 
}

/*
DESCRIPTION:

  Check in endpoint addresses to internal table

ARGUMENTS:

 [IN] strEndpointData	-	Endpoint data string (CSV)

RETURN:

  BOOL
*/
BOOL CSFHelper::SetEndpointData(PCHAR strEndpointData)
{
	BOOL bRetVal = TRUE;
	PCHAR strContext = NULL;
	PCHAR strToken = NULL;
	CHAR strDelimit[] = ";, ";

	m_bEndpointCheckEnabled = FALSE;
	m_nNumberOfEndpoints = 0;

	strToken = strtok_s(strEndpointData, strDelimit, &strContext);
	
	while(strToken)
	{
		// Endpoint Address
		sscanf_s(strToken, "%x", \
			&m_endpointList[m_nNumberOfEndpoints]);

		m_nNumberOfEndpoints++;

		if(m_nNumberOfEndpoints >= ENDPOINT_LIST_LEN)
		{
			break;
		}

		strToken = strtok_s(NULL, strDelimit, &strContext);
	}

	if(bRetVal)
	{
		if(m_nNumberOfEndpoints)
		{
			m_bEndpointCheckEnabled = TRUE;
		}
	}
	else
	{
		m_nNumberOfEndpoints = 0;
	}

	return bRetVal;
}

/*
DESCRIPTION:

  Clear endpoint data

ARGUMENTS:

  NONE

RETURN:

  VOID
*/
VOID CSFHelper::ClearEndpointData()
{
	m_bEndpointCheckEnabled = FALSE;
	m_nNumberOfEndpoints = 0;
}

/*
DESCRIPTION:

  Check match with endpoint data

ARGUMENTS:

 [IN] logData	-	Points to LOG_DATA

RETURN:

  BOOL
*/
BOOL CSFHelper::CheckForEndpointMatch(PLOG_DATA logData)
{
	BOOL bRetVal = FALSE;

	for(int i=0; i < m_nNumberOfEndpoints; i++)
	{
		if(m_endpointList[i] == logData->endPointAddresss)
		{
			bRetVal = TRUE;
			break;
		}
	}

	return bRetVal;
}