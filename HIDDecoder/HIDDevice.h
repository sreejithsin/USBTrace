// HIDDevice.h

#pragma once
#define __CHidDevice_H

#include "stdafx.h" // Required to use the CString vars
#include <wtypes.h>// MFC type defines
#include <initguid.h>

extern "C" {
#include "hidsdi.h"
#include <setupapi.h>
}

// Hid item data is stored in this structure

typedef struct _HID_ITEM_DATA
{
	BOOL IsButton;		// Is item a button

	USAGE UsagePage;	// Usage Page

	USAGE Usage;		// Usage

	ULONG RawValue;		// Value

}HID_ITEM_DATA, *PHID_ITEM_DATA;

typedef struct _HID_DEVICE_CAPABALITIES
{	
	// Capability arrays
	HIDP_CAPS			hidCaps;

	// Input
    PHIDP_BUTTON_CAPS	pInputButtonCaps;
    PHIDP_VALUE_CAPS	pInputValueCaps;

	// Output
    PHIDP_BUTTON_CAPS	pOutputButtonCaps;
    PHIDP_VALUE_CAPS	pOutputValueCaps;

	// Feature
    PHIDP_BUTTON_CAPS	pFeatureButtonCaps;
    PHIDP_VALUE_CAPS	pFeatureValueCaps;

}HID_DEVICE_CAPABALITIES,*PHID_DEVICE_CAPABALITIES;

// Logging Routines

VOID GetAppLogFileName(PCHAR strAppLogFileName);
VOID CreateAppLogFile();
VOID UT_LOG(PCHAR pchMessage, ...);
VOID CloseAppLogFile();

// Class CHidDevice

class CHidDevice 
{

// Operation
public: 
	CHidDevice();

	~CHidDevice();

	CHidDevice(unsigned int VendorID, unsigned int ProductID, 
		CString SerialNumber = "0");

	// Device open/close
	
	int FindDevice(unsigned int VendorID, unsigned int ProductID, 
		CString SerialNumber = "0"); 

	void CloseDevice();

	// Report decoding

	USHORT GetReportLenFromCapab(HIDP_REPORT_TYPE ReportType);

	BOOL UnPackReportToHidData(HIDP_REPORT_TYPE ReportType, 
							   PCHAR Report, ULONG ReportLength);

	BOOL GetItemData(HIDP_REPORT_TYPE ReportType, PHID_ITEM_DATA ItemData,
					 ULONG ItemIndex);

	BOOL GetHIDCapabilities(PHIDP_CAPS *pHidCaps);

	BOOL GetHIDItemCapabilities(int itemType, PHIDP_BUTTON_CAPS *pHidButtonCaps,
								PHIDP_VALUE_CAPS *pHidValueCaps);


// Operation
private:
	BOOL GetDeviceCapabilities(void);		

	BOOL GetButtonAndValueCaps(HIDP_REPORT_TYPE  ReportType,
							   PHIDP_BUTTON_CAPS *pButtonCaps,
							   USHORT NumButtons,
							   PHIDP_VALUE_CAPS  *pValueCaps,
							   USHORT NumValues);

	BOOL GetItemDetails(USHORT DataIndex, PHID_ITEM_DATA ItemData);

// Attributes
private:

	// VID
	unsigned int m_idVendor;					

	// PID
	unsigned int m_idProduct;					

	// Serial number
	CString	m_strSerialNumber;					

	// Is device detected
	bool m_bDeviceDetected;					

	// Current device handle
	HANDLE m_hDeviceHandle;	
	
	// Points to device's preparsed data
	PHIDP_PREPARSED_DATA m_pPreparsedData;

	// Capability arrays
	HIDP_CAPS			m_sCaps;

	// Input
    PHIDP_BUTTON_CAPS	m_pInputButtonCaps;
    PHIDP_VALUE_CAPS	m_pInputValueCaps;

	// Output
    PHIDP_BUTTON_CAPS	m_pOutputButtonCaps;
    PHIDP_VALUE_CAPS	m_pOutputValueCaps;

	// Feature
    PHIDP_BUTTON_CAPS	m_pFeatureButtonCaps;
    PHIDP_VALUE_CAPS	m_pFeatureValueCaps;

	// Unpacked Data list
	PHIDP_DATA			m_pHidData;
	ULONG				m_nHidDataLen;
	HIDP_REPORT_TYPE	m_hidReportType;
};