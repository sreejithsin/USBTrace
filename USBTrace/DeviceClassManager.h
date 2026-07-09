// DeviceClassManager.h: interface for the CDeviceClassManager class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_DEVICECLASSMANAGER_H__4B22A0D3_CA4F_4433_B05F_FEB2E3A42AF0__INCLUDED_)
#define AFX_DEVICECLASSMANAGER_H__4B22A0D3_CA4F_4433_B05F_FEB2E3A42AF0__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "wdm.h"
#include "..\utdrv\ioctl.h"
#include ".\inc\usbioctl.h"
#include "DriverMon.h"

//----------------------------------------------------
// Definitions
//----------------------------------------------------

// Comment this to disable class decoding

#define DEVICE_CLASS_DECODING_ENABLED

// Maximum number of device classes which can
// be decoded in a single capture session
// ie. Max size of the device table

#define MAX_DEVICECLASSES_PER_SESSION	20

#define GET_REQUEST_TEXT		0x01
#define GET_REQUEST_INFO_CODE	0x02

// Transfer Type

#define TRANSFER_TYPE_BULKORINTERRUPT	0xFF
#define TRANSFER_TYPE_ISOCH				0xFE

// Number of device classes currently decoded
// by CDeviceClassManager
//
// !Note: Increment this value for each
//		  newly added class 

#define DEVICE_CLASS_COUNT	13

// Class codes

#define USB_CLASS_AUDIO		0x01
#define USB_CLASS_HID		0x03
#define USB_CLASS_HUB		0x09
#define USB_CLASS_MSD		0x08
#define USB_CLASS_WC		0xE0
#define USB_CLASS_IMG		0x06
#define USB_CLASS_VIDEO		0x0E
#define USB_CLASS_PRINTER	0x07
#define USB_CLASS_CDC		0x02
#define USB_CLASS_CCID		0x0B
#define USB_CLASS_PHDC		0x0F
#define USB_CLASS_TMC		0xFE

#define USB_CLASS_MISC		0xEF
#define USB_CLASS_VENDOR	0xFF

// Class strings

#define IDS_CLASS_AUDIO		_T("Audio")
#define IDS_CLASS_HID		_T("HID")
#define IDS_CLASS_HUB		_T("Hub")
#define IDS_CLASS_MSD		_T("Mass Storage")
#define IDS_CLASS_BT		_T("Bluetooth")
#define IDS_CLASS_IMG		_T("Still Imaging")
#define IDS_CLASS_VIDEO		_T("Video")
#define IDS_CLASS_VENDOR	_T("Vendor Specific")
#define IDS_CLASS_HWA		_T("WUSB HWA")
#define IDS_CLASS_PRINTER	_T("Printer")
#define IDS_CLASS_CDC		_T("CDC")
#define IDS_CLASS_CCID		_T("Smart Card")
#define IDS_CLASS_PHDC		_T("PHDC")
#define IDS_CLASS_TMC		_T("TMC")

// Class decoder Dll names

#define IDS_AUD_DECODER_DLL		"AudDecoder.dll"
#define IDS_HID_DECODER_DLL		"HIDDecoder.dll"
#define IDS_HUB_DECODER_DLL		"HubDecoder.dll"
#define IDS_MSD_DECODER_DLL		"MsdDecoder.dll"
#define IDS_WC_DECODER_DLL		"WcDecoder.dll"
#define IDS_SIC_DECODER_DLL		"SICDecoder.dll"
#define IDS_VID_DECODER_DLL		"VidDecoder.dll"
#define IDS_VS_DECODER_DLL		"VendorDecoder.dll"
#define IDS_PRINTER_DECODER_DLL	"PrinterDecoder.dll"
#define IDS_CDC_DECODER_DLL		"CDCDecoder.dll"
#define IDS_CCID_DECODER_DLL	"CCIDDecoder.dll"
#define IDS_PHDC_DECODER_DLL	"PHDCDecoder.dll"
#define IDS_TMC_DECODER_DLL		"TMCDecoder.dll"

//----------------------------------------------------
// Typedefs
//----------------------------------------------------

// Function typedef for the function
// which creates and returns an instance of
// the Decoder Object.
// All decoder dlls have this function exported

typedef PVOID (*DECODERCREATOR)(void);

//----------------------------------------------------
// Device Class Table Node
//----------------------------------------------------

// Declaration later (see below)
class CClassInfoGen;

// Device Class Table Entry Structure
//
// Warning:
// The same structure is exported in utlog file 
// header. So any change in this structure
// will change utlog file format. 

typedef struct _DEVCLASS_TABLE_NODE
{
	// Device object corresponding to
	// the device

	ULONG_PTR deviceObject;

	// Lower device object corresponding 
	// to the device

	ULONG_PTR lowerDeviceObject;

	// Device class information

	DEVCLASS_INFO devClassInfo;

	// Points to corresponding class decoder

	CClassInfoGen *pClassDecoder;

	// Configuration descriptor buffer

	PUSB_DESCRIPTOR_REQUEST configDesc;

	// Configuration descriptor length

	ULONG configDescLen;

}DEVCLASS_TABLE_NODE, *PDEVCLASS_TABLE_NODE;

//----------------------------------------------------
// CDeviceClassManager  Definition
//----------------------------------------------------

class CDeviceClassManager  
{
public:
	CDeviceClassManager();
	virtual ~CDeviceClassManager();

// Operations
public:
	BOOL GetDeviceClassInfo(PUSB_DEVICE_DESCRIPTOR deviceDesc,
						 PUSB_CONFIGURATION_DESCRIPTOR configDesc, 
						 ULONG configDescLen,
						 PDEVCLASS_INFO devClassInfo);

	BOOL AddDevice(ULONG_PTR deviceObject, ULONG_PTR lowerDevObj, 
				PUSBDEVICEINFO usbDeviceInfo);

	void ProcessRequest(PLOG_DATA logData);

	BOOL GetRequestInfo(UCHAR code, int style, PLOG_DATA logData, 
		CString& strInfoCode, CString& strDeviceClass);

	BOOL GetDeviceClassDetails(int style, PUSBDEVICEINFO pUsbDeviceInfo, 
								CString& strInfoCode, CString& strDeviceClass);

	PDEVCLASS_TABLE_NODE GetTableBuffer(PULONG pTableLen);

	BOOL LoadTable(PDEVCLASS_TABLE_NODE pDeviceClassTable, ULONG tableLen);

	void Reset(void);
	
// Attributes
private:

	// Number of devices in the table
	int m_nDeviceCount;

	// Table of devices added for class decoding
	DEVCLASS_TABLE_NODE m_devClassTable[MAX_DEVICECLASSES_PER_SESSION];

	// Class decoder Dll instances

	HINSTANCE m_hInstAudDll;
	HINSTANCE m_hInstHidDll;
	HINSTANCE m_hInstHubDll;
	HINSTANCE m_hInstMsdDll;
	HINSTANCE m_hInstWcDll;
	HINSTANCE m_hInstSicDll;
	HINSTANCE m_hInstVidDll;
	HINSTANCE m_hInstVendorDll;
	HINSTANCE m_hInstPrinterDll;
	HINSTANCE m_hInstCdcDll;
	HINSTANCE m_hInstCcidDll;
	HINSTANCE m_hInstPhdcDll;
	HINSTANCE m_hInstTMCDll;

// Operations
private:
	BOOL IsDeviceClassDecoderPresent(PDEVCLASS_INFO devClassInfo);

	void LoadClassDecoders();

	void UnloadClassDecoders();

	BOOL InitClassDecoders(PDEVCLASS_TABLE_NODE pDeviceClassNode,
					   PUSBDEVICEINFO pUsbDeviceInfo);

	CClassInfoGen* CreateClassDecoderInstance(UCHAR deviceClass);

	BOOL GetControlReqDetails(PLOG_DATA logData, UCHAR& requestType, UCHAR& request, 
						   USHORT& value, USHORT& index);

	CClassInfoGen* GetClassDecoderInstance(PDEVICE_OBJECT deviceObject,
		PDEVICE_OBJECT lowerDeviceObject, PDEVCLASS_INFO *pDevClassInfo);

	CString GetDeviceClassString(PDEVCLASS_INFO pDevClassInf);

	BOOL IsDuplicatesPresent(ULONG_PTR deviceObject, ULONG_PTR lowerDevObj);
	
	void DeinitClassDecoders();
};

//----------------------------------------------------
// CClassInfoGen Definition <Abstract Class>
//----------------------------------------------------

class CClassInfoGen
{
// Operations
public:

	virtual BOOL GetInfoCode(int style, UCHAR byRequestType, UCHAR byRequest, 
					USHORT wValue, USHORT wIndex, BOOL in, PUCHAR pData, 
					ULONG nDataLen, PCHAR pchInfoBuffer, PUSHORT pInfoBufferLen)=0;

	virtual BOOL GetRequestText(UCHAR byRequestType, UCHAR byRequest, 
		USHORT wValue, USHORT wIndex,
		PUCHAR pData, ULONG nDataLen, 
		PCHAR pchReqBuffer, PUSHORT pReqBufferLen)=0;

	virtual void Release()=0;

	virtual BOOL GetDeviceClassDetails(int nStyle, 
        PUSB_CONFIGURATION_DESCRIPTOR configDesc, ULONG configDescLen,
        PCHAR pchInfoBuffer, PUSHORT pInfoBufferLen) = 0;
};

#endif // !defined(AFX_DEVICECLASSMANAGER_H__4B22A0D3_CA4F_4433_B05F_FEB2E3A42AF0__INCLUDED_)
