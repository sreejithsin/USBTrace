// TMCInfoGen.h: interface for the CTMCInfoGen class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_TMCINFOGEN_H__7E5EF9AE_96D2_49A3_BE38_DD8168FA769B__INCLUDED_)
#define AFX_TMCINFOGEN_H__7E5EF9AE_96D2_49A3_BE38_DD8168FA769B__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "windows.h"
#include "..\HIDDecoder\InfoGen.h"
#include "..\USBTrace\DeviceClassManager.h"

#ifdef _TMC_INFOGEN_DLL
	#define TMCINFOGEN_API __declspec(dllexport)
#else
	#define TMCINFOGEN_API __declspec(dllimport)
#endif

//////////////////////////////////////
// 'Application Class' Subclass code
/////////////////////////////////////

#define APPSPECIFIC_CLASS_CODE		0xFE
#define APPCLASS_SUBCLASS_TMC		0x03

/////////////////////////////////
// USB TMC Protocol Codes
/////////////////////////////////

#define TMC_PROTOCOL_NORMAL			0x00	
#define TMC_PROTOCOL_USB488			0x01	// USBTMC USB488 Interface

/////////////////////////////////
// TMC Request Codes (Control)
/////////////////////////////////

#define INITIATE_ABORT_BULK_OUT		1
#define CHECK_ABORT_BULK_OUT_STATUS	2
#define INITIATE_ABORT_BULK_IN		3
#define CHECK_ABORT_BULK_IN_STATUS	4
#define INITIATE_CLEAR				5
#define CHECK_CLEAR_STATUS			6
#define GET_CAPABILITIES			7
#define INDICATOR_PULSE				64
// USBTMC USB488 Interface
#define READ_STATUS_BYTE			128
#define REN_CONTROL					160
#define GO_TO_LOCAL					161
#define LOCAL_LOCKOUT				162

/////////////////////////////////
// TMC Command Codes (Bulk)
/////////////////////////////////

#define DEV_DEP_MSG_OUT				1
#define DEV_DEP_MSG_IN				2
#define VENDOR_SPECIFIC_OUT			126
#define VENDOR_SPECIFIC_IN			127
#define TRIGGER						128

/////////////////////////////////
// TMC Status Codes
/////////////////////////////////

#define STATUS_SUCCESS						0x01
#define STATUS_PENDING_TMC					0x02
#define STATUS_FAILED						0x80
#define STATUS_TRANSFER_NOT_IN_PROGRESS		0x81
#define STATUS_SPLIT_NOT_IN_PROGRESS		0x82
#define STATUS_SPLIT_IN_PROGRESS			0x83
// USBTMC USB488 Interface
#define STATUS_INTERRUPT_IN_BUSY			0x20

class CTMCInfoGen : public CClassInfoGen  
{
// Operations
public:
	CTMCInfoGen();

	virtual ~CTMCInfoGen();

	virtual BOOL Init(PUSB_CONFIGURATION_DESCRIPTOR configDesc, ULONG configDescLen, 
		UCHAR subClassCode, UCHAR protocolCode);

	virtual BOOL GetInfoCode(int nStyle, UCHAR byRequestType, UCHAR byRequest, 
					USHORT wValue, USHORT wIndex, BOOL in, PUCHAR pData, 
					ULONG nDataLen, PCHAR pchInfoBuffer, PUSHORT pInfoBufferLen);

	virtual BOOL GetRequestText(UCHAR byRequestType, UCHAR byRequest,
		USHORT wValue, USHORT wIndex,
		PUCHAR pData, ULONG nDataLen,
		PCHAR pchReqBuffer, PUSHORT pReqBufferLen);

	virtual BOOL GetDeviceClassDetails(int nStyle, 
		PUSB_CONFIGURATION_DESCRIPTOR configDesc, ULONG configDescLen,
		PCHAR pchInfoBuffer, PUSHORT pInfoBufferLen);

	virtual void Release();

// Attributes
private:
	CInfoGen m_infoGen;

	// Whether class decoder is initialized
	BOOL m_bInitialized;

	// Class specific endpoint requirements
	UCHAR m_bNotificationEndpointAddr;
	UCHAR m_bCmdEndpointAdr;
	UCHAR m_bResponseEndpointAdr;

	// SubClass
	UCHAR m_subClassCode;

	// Protocol : Normal/USB488_Interface
	UCHAR m_protocolCode;	

// Operations
private:
	VOID GetStatusString(UCHAR status, CString& strStatus);
	BOOL GetTMCCommandText(UCHAR msgID, USHORT endpointAddr, CString& strReqText, BOOL bSmall = FALSE);
	BOOL GetTMCCommandInfo(UCHAR msgID, USHORT endpointAddr, PUCHAR pPacket, 
						ULONG nPacketLen, CString& strInfoCode);
	BOOL GenerateGeneralInfoCode(PUCHAR pPacket, ULONG nPacketLen, CString strHeader,  
								CString& strInfoCode);
};

#ifndef _CDI_EXPORTED
#define _CDI_EXPORTED
	extern "C" {

	//------------------------------------
	// API to create TMCInfoGen instance
	//------------------------------------

	TMCINFOGEN_API CTMCInfoGen* CreateDecoderInstance();

	}
#endif

#endif // !defined(AFX_TMCINFOGEN_H__7E5EF9AE_96D2_49A3_BE38_DD8168FA769B__INCLUDED_)
