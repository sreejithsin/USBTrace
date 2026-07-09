#if !defined(AFX_DRIVERMON_H__77D1E0F3_8ECD_47D8_B32C_AFAEB29B3026__INCLUDED_)
#define AFX_DRIVERMON_H__77D1E0F3_8ECD_47D8_B32C_AFAEB29B3026__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "wdm.h"
#include "..\utdrv\ioctl.h"
#include ".\inc\usbioctl.h"

#pragma warning(disable:4200) 
#pragma warning(disable:4213) 
#pragma warning(disable:4267) 

//----------------------------------------------------
// API Code
//----------------------------------------------------
enum
{
	IofCallDriver,
	IofCompleteRequest,
	PoCallDriver,
	IoCreateDevice
};

//----------------------------------------------------
// Definitions
//----------------------------------------------------

#define UTDRV_NAME "utdrv.sys"

#define UTDRV_SYMLINK_NAME "\\\\.\\utdrv"

#define NT_SUCCESS(status) ((NTSTATUS)status >= 0)

#define STATUS_INFO_LENGTH_MISMATCH ((NTSTATUS)0xC0000004L)

#define FNAME_IOCALLDRIVER "IofCallDriver"

#define FNAME_IOCOMPLETEREQUEST "IofCompleteRequest"

#define FNAME_POCALLDRIVER "PoCallDriver"

#define FNAME_IOCREATEDEVICE "IoCreateDevice"

#define SYSTEM_ROOT	"SystemRoot\\"

#define USB30_HUBDRIVER				"UsbHub3.sys"
#define WDF_LIB_DRIVER				"Wdf01000.sys"
#define USB30_HUBSERVICENAME		"USBHUB3"
#define USB30_NEC_HUBSERVICENAME	"NUSB3HUB"
#define USB30_INTEL_HUBSERVICENAME	"IUSB3HUB"

//----------------------------------------------------
// Typedefs
//----------------------------------------------------

typedef NTSTATUS (__stdcall* PQuerySysInfo)(DWORD,LPVOID,DWORD,DWORD*);

//----------------------------------------------------
// System Module Information
//----------------------------------------------------

#ifdef _WIN64
	#define MODULE_INFO_START 16
#else
	#define MODULE_INFO_START 4
#endif

typedef struct _SYSTEM_MODULE_INFORMATION 
{
    ULONG Reserved[2];
    PVOID Base;
    ULONG Size;
    ULONG Flags;
    USHORT Index;
    USHORT Unknown;
    USHORT LoadCount;
    USHORT ModuleNameOffset;

#ifdef _WIN64
	CHAR ImageName[264];
#else
	CHAR ImageName[256];
#endif

}SYSTEM_MODULE_INFORMATION, *PSYSTEM_MODULE_INFORMATION;

//----------------------------------------------------
// USB Tree Node Structure
//----------------------------------------------------

enum DeviceType
{
	UsbHostController,
	
	UsbHubDevice,

	UsbDevice,

	UsbPort,

	UsbDriver,

	UsbDeviceObject
};

typedef struct _DEVICE_DETAILS
{
	// Device Description

	CHAR deviceDesc[MAX_PATH];

	// Hardware ID

	CHAR hardwareId[MAX_PATH];

	// Setup Class (eg: USB)

	CHAR setupClass[MAX_PATH];

	// Class GUID

	CHAR classGuid[MAX_PATH];

	// Physical Device Object name for the device

	CHAR pdoName[MAX_PATH];

	// Service name

	CHAR serviceName[MAX_PATH];

}DEVICE_DETAILS, *PDEVICE_DETAILS;

//----------------------------------------------------
// Device Class Info
//----------------------------------------------------

typedef struct _DEVCLASS_INFO
{
	// Device class code
	// (0) if invalid
	UCHAR deviceClass;

	// Sub class code
	UCHAR subClass;

	// Protocol code
	UCHAR protocol;

}DEVCLASS_INFO, *PDEVCLASS_INFO;

//----------------------------------------------------
// Structure used to build a linked list of String Descriptors
// retrieved from a device.
//----------------------------------------------------

typedef struct _STRING_DESCRIPTOR_NODE
{
    struct _STRING_DESCRIPTOR_NODE *Next;
    UCHAR                           DescriptorIndex;
    USHORT                          LanguageID;
    USB_STRING_DESCRIPTOR           StringDescriptor[0];

} STRING_DESCRIPTOR_NODE, *PSTRING_DESCRIPTOR_NODE;

//----------------------------------------------------
// USB Device Info
//----------------------------------------------------

typedef struct _USBDEVICEINFO
{
	// Device Type 
	// (HCD/Hub/Device/Port/Driver/DevObj)

	DeviceType devType;

	// NT DeviceName

	PCHAR deviceName;

	// Symbolic Link Name
	// Valid only in Device Tree View

	PCHAR symbolicLinkName;

	// Service Key Name
	// Valid only in Driver Tree View

	PCHAR serviceName;

	// Driver file path
	// Valid only in Driver Tree View

	PCHAR driverBinaryPathName;

	// DEVICE_OBJECT Address
	// Valid only in Driver Tree View
	
	ULONG_PTR deviceObjectAddress;

	// DRIVER_OBJECT Address

	ULONG_PTR driverObjectAddress;

	// Hub Information
	// Valid only in Driver Tree View
	// NULL if not a Hub
	// Valid only in Device Tree View

	PUSB_NODE_INFORMATION hubInfo;

	// Connection Information
	// NULL if Root Hub
	// Valid only in Device Tree View

	PUSB_NODE_CONNECTION_INFORMATION_EX connectionInfo;

	// String Descriptors

	PSTRING_DESCRIPTOR_NODE stringDescs;

	// USB Descriptor
	// NULL if Root Hub
	// Valid only in Device Tree View

	PUSB_DESCRIPTOR_REQUEST configDesc;

	// Length of configuration descriptor

	ULONG configDescLen;

	// Added in v1.3.1
	// Extra Device Details

	DEVICE_DETAILS deviceDetails;

	// Added in v2.0 for class decoding
	// Device class code (0 if invalid)

	// Modified in v2.0, Build 31, on Aug 29, 2007
	// Replaced deviceClass by devClassInfo
	// which contains device class, subclass & protocol

	DEVCLASS_INFO devClassInfo;

}USBDEVICEINFO, *PUSBDEVICEINFO;

//----------------------------------------------------
// Monitored Driver
//----------------------------------------------------

typedef struct _MONITORED_DRIVER
{
	// IAT Patch Information used to patch and
	// unpatch driver

	IATPATCH_INFO IATPatchInfo;

	// USBDEVICEINFO of the device to be monitored

	PUSBDEVICEINFO usbDeviceInfo;

	// USBDEVICEINFO of the lower device
	// This can be NULL

	PUSBDEVICEINFO lowerUsbDeviceInfo;

	// This flag indicates whether this entry
	// is hidden when filtering LOG_DATA

	BOOL bHide;

	// This flag indicates whether this entry 
	// belongs to a newly arrived device

	BOOL bNewlyArrivedDevice;

}MONITORED_DRIVER, *PMONITORED_DRIVER;

//----------------------------------------------------
// CDriverMon Definition
//----------------------------------------------------

class CDriverMon  
{

// Attributes
public:
	MONITORED_DRIVER m_sMonitoredDrivers[UTDRV_MAX_MONITOR_DEVICES];
	LONG m_nNumMonitoredDrivers;

	// Hub Drivers monitored for IoCreateDevice

	MONITORED_DRIVER m_sMonitoredHubDrivers[UTDRV_MAX_MONITOR_DEVICES];
	LONG m_nNumMonitoredHubDrivers;

// Operations
public:
	CDriverMon();

	virtual ~CDriverMon();

	BOOL StartMonitor(PCHAR driverName,
		ULONG_PTR deviceObjectAddr,
		ULONG_PTR driverObjectAddr,
		PUSBDEVICEINFO usbDeviceInfo,
		PUSBDEVICEINFO lowerUsbDeviceInfo,
		PUSBDEVICEINFO usbDeviceInfoForCD,
		UCHAR tsType,
		BOOL  bHide,
		BOOL pipeInfoMonitor=FALSE);

	BOOL StopMonitor(BOOL pipeInfoMonitor=FALSE);

	BOOL ActivateDeviceArrivalMonitor(PCHAR driverName,
		PDEVICE_OBJECT deviceObject, 
		PDRIVER_OBJECT driverObject, 
		UCHAR tsType);

	BOOL DeactivateDeviceArrivalMonitor();

	BOOL ResetDevice(PUSBDEVICEINFO usbDevInfo);

// Operations
private:
	BOOL GetDriverBaseAddress(char *driverName, PDWORD *base);

	BOOL GetPatchAddress(PCHAR driverName, \
						 PIATPATCH_INFO IATPatchInfo,
						 UCHAR apiCode);
};

#endif // !defined(AFX_DRIVERMON_H__77D1E0F3_8ECD_47D8_B32C_AFAEB29B3026__INCLUDED_)
