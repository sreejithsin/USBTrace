// HIDInfoGen.h: interface for the CHIDInfoGen class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_HIDINFOGEN_H__271C178A_D9ED_4E6A_BA76_D77B110C28E4__INCLUDED_)
#define AFX_HIDINFOGEN_H__271C178A_D9ED_4E6A_BA76_D77B110C28E4__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "HIDDevice.h"
#include "InfoGen.h"
#include "..\USBTrace\DeviceClassManager.h"

#ifdef _HID_INFOGEN_DLL
	#define HIDINFOGEN_API __declspec(dllexport)
#else
	#define HIDINFOGEN_API __declspec(dllimport)
#endif

// HID class specific request codes

#define GET_REPORT		0x01
#define GET_IDLE		0x02
#define GET_PROTOCOL	0x03
#define SET_REPORT		0x09
#define SET_IDLE		0x0A
#define SET_PROTOCOL	0x0B

// HID class specific descriptor types

#define CS_HID			0x21
#define CS_REPORT		0x22
#define CS_PHYSICAL		0x23

class CHIDInfoGen : public CClassInfoGen
{
// Operations
public:
	CHIDInfoGen();

	virtual ~CHIDInfoGen();

	virtual BOOL OpenDevice(unsigned int VendorID, unsigned int ProductID, PCHAR pchSerialNumber);

	virtual BOOL GetInfoCode(int nStyle, UCHAR byRequestType, UCHAR byRequest, 
					USHORT wValue, USHORT wIndex, BOOL in, PUCHAR pData, 
					ULONG nDataLen, PCHAR pchInfoBuffer, PUSHORT pInfoBufferLen);

	virtual void GetDescriptorType(UCHAR descType,
		PUCHAR pchDescBuffer, PUSHORT pDescBufferLen);

	virtual BOOL GetRequestText(UCHAR byRequestType, UCHAR byRequest,
		USHORT wValue, USHORT wIndex,
		PUCHAR pData, ULONG nDataLen,
		PCHAR pchReqBuffer, PUSHORT pReqBufferLen);
	
	virtual BOOL GetDeviceClassDetails(int nStyle, 
        PUSB_CONFIGURATION_DESCRIPTOR configDesc, ULONG configDescLen,
        PCHAR pchInfoBuffer, PUSHORT pInfoBufferLen);

	virtual void CloseDevice();

	virtual void Release();

// Attributes
private:
	CHidDevice m_hidDevice;

	BOOL m_bDeviceOpened;

	CInfoGen m_infoGen;

// Operations
private:
	BOOL GetUsageStrings(PHID_ITEM_DATA pItemData, CString& strUsagePage, CString& strUsage);	

	BOOL GetReportInfoCode(HIDP_REPORT_TYPE ReportType, UCHAR ReportID,
						PUCHAR Report, ULONG ReportLength, CString& strInfoCode);

	CString DisplayButtonCaps(PHIDP_BUTTON_CAPS pHidButtonCaps,
							USHORT usNumButtonCaps);

	CString DisplayValueCaps(PHIDP_VALUE_CAPS pHidValueCaps, USHORT usNumValueCaps);

	BOOL GenerateHIDDescriptorInfo(PUSB_CONFIGURATION_DESCRIPTOR configDesc, 
							ULONG configDescLen, CString& strInfoCode);
};

#ifndef _CDI_EXPORTED
#define _CDI_EXPORTED
	extern "C" {

	//------------------------------------
	// API to create HIDInfoGen instance
	//------------------------------------

	HIDINFOGEN_API CHIDInfoGen* CreateDecoderInstance();

	}
#endif

#endif // !defined(AFX_HIDINFOGEN_H__271C178A_D9ED_4E6A_BA76_D77B110C28E4__INCLUDED_)
