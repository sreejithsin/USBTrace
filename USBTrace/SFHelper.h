// SFHelper.h: interface for the CSFHelper class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_SFHELPER_H__0085E346_A6F8_4492_ACAC_69A2C86396BA__INCLUDED_)
#define AFX_SFHELPER_H__0085E346_A6F8_4492_ACAC_69A2C86396BA__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "wdm.h"
#include "..\utdrv\ioctl.h"

///////////////////////////////////
// Constant Definitions
///////////////////////////////////

#define URB_LIST_LEN 50
#define USB_UM_LIST_LEN 50
#define USB_INT_LIST_LEN 20
#define ENDPOINT_LIST_LEN 30

#define IDS_POWER_PROFILE_NAME _T("Power")
#define IDS_PNP_PROFILE_NAME _T("PNP")
#define IDS_URBLIST_PROFILE_NAME _T("URB")
#define IDS_UMLIST_PROFILE_NAME _T("UM")
#define IDS_INTLIST_PROFILE_NAME _T("INT")
#define IDS_ALLURB_PROFILE_NAME _T("AllUrb")
#define IDS_ALLUM_PROFILE_NAME _T("AllUM")
#define IDS_ALLINT_PROFILE_NAME _T("AllINT")
#define IDS_STATUS_PROFILE_NAME _T("Status")
#define IDS_DATA_PROFILE_NAME _T("Data")
#define IDS_DIR_PROFILE_NAME _T("Direction")

#define DIR_IN	0
#define DIR_OUT	1
#define DIR_ALL	2

#define STATUS_PASS		0
#define STATUS_ERROR	1
#define STATUS_ALL		2

#define DATA_PRESENT	0
#define DATA_ABSENT		1
#define DATA_ALL		2

///////////////////////////////////
// Class Definition
///////////////////////////////////

class CSFHelper  
{
public:
	CSFHelper(CTreeCtrl *pTreeRequest, CComboBox *pComboStatus,
		CComboBox *pComboDir, CComboBox *pComboData);
	virtual ~CSFHelper();

// Attributes
public:
	BOOL m_bApplyFilter;
	BOOL m_bApplyTrigger;

// Attributes
private:
	CTreeCtrl *m_pTreeRequest;
	CComboBox *m_pComboStatus;
	CComboBox *m_pComboDir;
	CComboBox *m_pComboData;

	HTREEITEM m_hUrb;
	HTREEITEM m_hUsbInternal;
	HTREEITEM m_hUsbUserMode;
	HTREEITEM m_hPnp;
	HTREEITEM m_hPower;

	ULONG m_anUrbFunctionList[URB_LIST_LEN];
	ULONG m_anUsbUserModeList[USB_UM_LIST_LEN];
	ULONG m_anUsbInternalList[USB_INT_LIST_LEN];

	BOOL m_bAllUrb;
	BOOL m_bAllUM;
	BOOL m_bAllInt;
	BOOL m_bPnp;
	BOOL m_bPower;

	int m_nData;
	int m_nStatus;
	int m_nDirection;

	BOOL	m_bEndpointCheckEnabled;
	int		m_nNumberOfEndpoints;
	UCHAR	m_endpointList[ENDPOINT_LIST_LEN];

// Operations
private:
	HTREEITEM AddLeaf(HWND hTreeWnd, HTREEITEM hParent, LPARAM lParam, PCHAR displayText);

	VOID PopulateUrbs(HTREEITEM hUrb);

	VOID PopulateUsbInternal(HTREEITEM hUsbInternal);

	VOID PopulateUsbUserMode(HTREEITEM hUsbUserMode);

	VOID RefreshList(PULONG anSearchList, HTREEITEM hParent, BOOL bUpdate);

	BOOL CheckAgainstList(PULONG anList, int listLen, ULONG x);

	VOID CheckAllChildren(HTREEITEM hTreeItem, BOOL bCheck);

	VOID RecurseCheck(CTreeCtrl *pTree, HTREEITEM hItem, BOOL bCheck);

	BOOL CheckForEndpointMatch(PLOG_DATA logData);

// Operations
public:
	VOID PopulateRequestTree();

	VOID RefreshAllLists(BOOL bUpdate = TRUE);

	VOID RefreshSFSettings(int nData, int nDirection, int nStatus, BOOL bUpdate = TRUE);

	BOOL CheckForMatch(PLOG_DATA logData);

	BOOL CheckForGeneralConditions(PLOG_DATA logData);

	VOID TreeAutomaticModification();

	VOID SaveConfigToRegistry(CString strRegKey);

	VOID LoadConfigFromRegistry(CString strRegKey);

	VOID SetCheckStatus(CTreeCtrl * pTree, BOOL bKeyboardTrigger);

	BOOL SetEndpointData(PCHAR strEndpointData);

	VOID ClearEndpointData();
};

#endif // !defined(AFX_SFHELPER_H__0085E346_A6F8_4492_ACAC_69A2C86396BA__INCLUDED_)
