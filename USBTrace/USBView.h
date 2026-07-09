#if !defined(AFX_USBVIEW_H__CF0159A2_3355_4292_BF39_DDC4647A885A__INCLUDED_)
#define AFX_USBVIEW_H__CF0159A2_3355_4292_BF39_DDC4647A885A__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// USBView.h : header file
//

#include "wdm.h"
#include "..\utdrv\ioctl.h"
#include "DriverMon.h"

#pragma warning(disable:4200) 
#pragma warning(disable:4213) 
#pragma warning(disable:4267) 

//----------------------------------------------------
// Definitions
//----------------------------------------------------

#define DEVICE_DESC_MAX_SIZE 512

#define NUM_HCD_TO_CHECK 10

#define USBVIEW_STRING_USBDEVVIEW "Device View"
#define USBVIEW_STRING_USBDRVVIEW "Driver View"

#define USBVIEW_STRING_MYCOMPUTER "My Computer"
#define USBVIEW_STRING_HCDRIVER "Host Contoller Drivers"
#define USBVIEW_STRING_HUBDRIVER "Hub Drivers"
#define USBVIEW_STRING_USBDEVDRIVER "USB Device Drivers"

#define DEVICE_CACHE_MAX_SIZE 15

#define DEVTREE_WAIT_INFINITE	INFINITE
#define DEVTREE_WAIT_TIMEOUT	5000

typedef struct _DEVICE_INFO
{
	ULONG_PTR deviceObject;
	PCHAR deviceName;
}DEVICE_INFO, *PDEVICE_INFO;

//----------------------------------------------------
// Prototypes
//----------------------------------------------------

// Callback function for walking TreeView items

typedef VOID (*LPFNTREECALLBACK)(HWND hTreeWnd, HTREEITEM hTreeItem, PVOID context);

extern "C" 
{
	// Function to refresh driver view tree

	UINT RefreshDriverTreeThread(LPVOID pParam);
}

//----------------------------------------------------
// CUSBView Definition
//----------------------------------------------------

class CUSBView : public CDialog
{
// Construction
public:
	CUSBView(CWnd* pParent = NULL);   // standard constructor

// Dialog Data
	//{{AFX_DATA(CUSBView)
	enum { IDD = IDD_USBVIEW_DIALOG };
	CTreeCtrl	m_treeDriverView;
	CTreeCtrl	m_treeUSBView;
	CTabCtrl	m_tabUSBView;
	//}}AFX_DATA

// Attributes
	HIMAGELIST m_hTreeImageList;
	CImageList m_tabImageList;
	int		   m_nIconComputer;
	int		   m_nIconHostController;
	int		   m_nIconUSB;
	int		   m_nIconPort;
	int		   m_nIconHub;
	int		   m_nIconDriver;
	int		   m_nIconDevObj;
	int		   m_deviceCacheSize;

	HTREEITEM  m_hTreeRoot;
	HTREEITEM  m_hDriverTreeRoot;
	HTREEITEM  m_hHubRoot;

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CUSBView)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	virtual LRESULT WindowProc(UINT message, WPARAM wParam, LPARAM lParam);
	//}}AFX_VIRTUAL

// Operations
public:
	DWORD AcquireDriverTreeLock(DWORD dwTimeOut);

	VOID ReleaseDriverTreeLock();

	DWORD AcquireDeviceTreeLock(DWORD dwTimeOut);

	VOID ReleaseDeviceTreeLock();

	VOID RefreshDriverTree();

	VOID FindDeviceNameWrapper(ULONG_PTR deviceObject, PCHAR *deviceName);

	VOID RefreshTree();
		
	VOID OnDeviceArrival();

	VOID OnDeviceRemoval();

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CUSBView)
	virtual BOOL OnInitDialog();
	afx_msg void OnDestroy();
	afx_msg void OnSelchangeUsbviewTab(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnSelchangedUsbviewTree(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnRightClickUsbviewTree(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnSize(UINT nType, int cx, int cy);
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()

// Attributes
private:
	HDEVNOTIFY m_hNotifyDevice;

	HDEVNOTIFY m_hNotifyHub;

	// Sycn Access to Driver Tree
	HANDLE m_hDriverTreeLock;

	// Sync Access to Device Tree
	HANDLE m_hDeviceTreeLock;

	DEVICE_INFO m_deviceCache[DEVICE_CACHE_MAX_SIZE];

// Operations
private:
	HTREEITEM AddLeaf(HWND hTreeWnd, 
					  HTREEITEM hParent, 
					  LPARAM lParam, 
					  PCHAR displayText,
					  HTREEITEM hInsertAfter);
	
	HTREEITEM AddLeafToDeviceTree(HTREEITEM hParent,
								  LPARAM lParam,
								  PCHAR displayText,
								  HTREEITEM hInsertAfter);
	
	HTREEITEM AddLeafToDriverTree(HTREEITEM hParent,
								  LPARAM lParam,
								  PCHAR displayText,
								  HTREEITEM hInsertAfter);

	BOOL CheckIfDriverAlreadyListed(HTREEITEM hParent, PCHAR serviceName);
	
	VOID PopulateTree();

	BOOL EnumerateUSBDeviceTree(HTREEITEM hParent);

	VOID EnumerateDriverTree();

	BOOL EnumerateDrivers(HTREEITEM hParent, LPGUID classGUID);

	PCHAR GetHCDriverKeyName(HANDLE hHCDevice);

	BOOL GetDeviceDetails(PCHAR driverKeyName, PDEVICE_DETAILS deviceDetails);

	PCHAR DriverKeyNameToDeviceDesc(PCHAR driverKeyName);

	PCHAR DriverKeyNameToServiceName(PCHAR driverKeyName);

	PCHAR GetRootHubName(HANDLE hHCDevice);

	BOOL EnumerateHub(HTREEITEM hParent, 
					  PCHAR hubName, 
					  PCHAR hubDesc,
					  PUSB_NODE_CONNECTION_INFORMATION_EX connectionInfo,
					  PUSB_DESCRIPTOR_REQUEST configDesc,
					  ULONG configDescLen,
					  PSTRING_DESCRIPTOR_NODE stringDesc,
					  HTREEITEM hInsertAfter);

	BOOL EnumerateHubPorts(HTREEITEM hParent, HANDLE hHubDevice, ULONG numPorts);

	BOOL EnumeratePort(HTREEITEM hParent, HTREEITEM hInsertAfter, HANDLE hHubDevice, ULONG portNumber);
	
	BOOL GetNodeConnectionInformation(HANDLE hHubDevice, 
								ULONG portNumber,
								PUSB_NODE_CONNECTION_INFORMATION_EX *usbConnectionInfo);

	VOID EnumerateDeviceObjects(HTREEITEM hParent, PCHAR serviceName);

	VOID EnumerateDeviceStack(HTREEITEM hParent, ULONG_PTR deviceObjectAddr);

	BOOL FillUsbDeviceInfo(PUSBDEVICEINFO usbDeviceInfo,
		PDEVICE_OBJECT_INFO deviceObjectInfo);

	PCHAR GetDriverKeyName(HANDLE hHubDevice, ULONG connIndex);

	PCHAR GetExtDevName(HANDLE hHubDevice, ULONG connIndex);

	BOOL GetUSBDriverInfo(USHORT idVendor, USHORT idProduct, 
					      PCHAR driverPathName, PCHAR symLinkName);

	BOOL  GetHubDriverBinaryPathName(PCHAR hubName, PCHAR driverPathName);

	BOOL  GetDriverPathNameFromServiceName(PCHAR serviceName, 
										   PCHAR driverPathName);

	PUSB_DESCRIPTOR_REQUEST GetConfigurationDescriptor(HANDLE hHubDevice,
													   ULONG connIndex,
													   PULONG configDescLen);

	VOID WalkDeviceTreeAndFindArrivedDevice(HTREEITEM hTreeItem);

	VOID WalkDeviceTreeAndDeleteRemovedDevice(HTREEITEM hTreeItem);

	BOOL AreThereStringDescriptors(PUSB_DEVICE_DESCRIPTOR DeviceDesc, PUSB_CONFIGURATION_DESCRIPTOR ConfigDesc);

	PSTRING_DESCRIPTOR_NODE GetAllStringDescriptors (HANDLE hHubDevice,
													ULONG ConnectionIndex,
													PUSB_DEVICE_DESCRIPTOR DeviceDesc,
													PUSB_CONFIGURATION_DESCRIPTOR ConfigDesc);

	PSTRING_DESCRIPTOR_NODE GetStringDescriptor (HANDLE hHubDevice, ULONG ConnectionIndex,
												UCHAR DescriptorIndex, USHORT LanguageID);

	HRESULT GetStringDescriptors (HANDLE hHubDevice, ULONG ConnectionIndex,
								UCHAR DescriptorIndex, ULONG NumLanguageIDs, 
								USHORT *LanguageIDs, PSTRING_DESCRIPTOR_NODE StringDescNodeTail);
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_USBVIEW_H__CF0159A2_3355_4292_BF39_DDC4647A885A__INCLUDED_)
