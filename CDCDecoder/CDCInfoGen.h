// CDCInfoGen.h: interface for the CCDCInfoGen class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_CDCINFOGEN_H__DA84FA29_7BD2_4A1C_B700_8FA982F10A20__INCLUDED_)
#define AFX_CDCINFOGEN_H__DA84FA29_7BD2_4A1C_B700_8FA982F10A20__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "..\HIDDecoder\InfoGen.h"
#include "..\USBTrace\DeviceClassManager.h"

#ifdef _CDC_INFOGEN_DLL
	#define CDCINFOGEN_API __declspec(dllexport)
#else
	#define CDCINFOGEN_API __declspec(dllimport)
#endif

//////////////////////////////////////////
// Constant definitions
//////////////////////////////////////////

//
// Interface class codes
//
#define COMMUNICATION_INTERFACE_CLASS 0x02
#define DATA_INTERFACE_CLASS 0x0A

//
//Descriptor Type
//
#define CS_INTERFACE 0x24
#define CS_ENDPOINT 0x25

//
//Class Specific Request Codes
//
#define SEND_ENCAPSULATED_COMMAND 0x00
#define GET_ENCAPSULATED_RESPONSE 0x01
#define SET_COMM_FEATURE 0x02
#define GET_COMM_FEATURE 0x03
#define CLEAR_COMM_FEATURE 0x04
//RESERVED (future use) 05h-0Fh
#define SET_AUX_LINE_STATE 0x10
#define SET_HOOK_STATE 0x11
#define PULSE_SETUP 0x12
#define SEND_PULSE 0x13
#define SET_PULSE_TIME 0x14
#define RING_AUX_JACK 0x15
//RESERVED (future use) 16h-1Fh
#define SET_LINE_CODING 0x20
#define GET_LINE_CODING 0x21
#define SET_CONTROL_LINE_STATE 0x22
#define SEND_BREAK 0x23
//RESERVED (future use) 24h-2Fh
#define SET_RINGER_PARMS 0x30
#define GET_RINGER_PARMS 0x31
#define SET_OPERATION_PARMS 0x32
#define GET_OPERATION_PARMS 0x33
#define SET_LINE_PARMS 0x34
#define GET_LINE_PARMS 0x35
#define DIAL_DIGITS 0x36
#define SET_UNIT_PARAMETER 0x37
#define GET_UNIT_PARAMETER 0x38
#define CLEAR_UNIT_PARAMETER 0x39
#define GET_PROFILE 0x3A
//RESERVED (future use) 3Bh-3Fh
#define SET_ETHERNET_MULTICAST_FILTERS 0x40
#define SET_ETHERNET_POWER_MANAGEMENT_PATTERNFILTER 0x41
#define GET_ETHERNET_POWER_MANAGEMENT_PATTERNFILTER 0x42
#define SET_ETHERNET_PACKET_FILTER 0x43
#define GET_ETHERNET_STATISTIC 0x44
//RESERVED (future use) 45h-4Fh
#define SET_ATM_DATA_FORMAT 0x50
#define GET_ATM_DEVICE_STATISTICS 0x51
#define SET_ATM_DEFAULT_VC 0x52
#define GET_ATM_VC_STATISTICS 0x53
//RESERVED (future use) 54h-FFh

//
//Class-Specific Notification Codes
//
#define NETWORK_CONNECTION 0x00
#define RESPONSE_AVAILABLE 0x01
//RESERVED (future use) 02h-07h
#define AUX_JACK_HOOK_STATE 0x08
#define RING_DETECT 0x09
//RESERVED (future use) 0Ah-1Fh
#define SERIAL_STATE 0x20
//RESERVED (future use) 21h-27h
#define CALL_STATE_CHANGE 0x28
#define LINE_STATE_CHANGE 0x29
#define CONNECTION_SPEED_CHANGE 0x2A
//RESERVED (future use) 2Bh-FFh

//
// Functional descriptor subtype
//
#define CDC_HEADER 0x00
#define CALL_MANAGEMENT 0x01
#define ABSTRACT_CONTROL_MANAGEMENT 0x02
#define DIRECT_LINE_MANAGEMENT 0x03
#define TELEPHONE_RINGER 0x04
#define TELEPHONE_CALL_LINE_STATE_REPORTING 0x05
#define UNION 0x06
#define COUNTRY_SELECTION 0x07
#define TELEPHONE_OPERATIONAL_MODES 0x08
#define USB_TERMINAL 0x09
#define NETWORK_CHANNEL_TERMINAL 0x0A
#define PROTOCOL_UNIT 0x0B
#define CDC_EXTENSION_UNIT 0x0C
#define MULTI_CHANNEL_MANAGEMENT 0x0D
#define CAPI_CONTROL_MANAGEMENT 0x0E
#define ETHERNET_NETWORKING 0x0F
#define ATM_NETWORKING 0x10
#define WIRELESS_HANDSET_CONTROL_MODEL 0x11
#define MOBILE_DIRECT_LINE_MODEL 0x12
#define MDLM_DETAIL 0x13
#define DEVICE_MANAGEMENT_MODEL 0x14
#define OBEX 0x15
#define COMMAND_SET 0x16
#define COMMAND_SET_DETAIL 0x17
#define TELEPHONE_MODEL 0x18

class CCDCInfoGen : public CClassInfoGen
{
// Operations
public:
	CCDCInfoGen();

	virtual ~CCDCInfoGen();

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
        PCHAR pchInfoBuffer, PUSHORT pInfoBufferLen) ;

	virtual void Release();

// Attributes
private:
	CInfoGen m_infoGen;
	UCHAR m_bNotificationEndpointAddr;
	BOOL m_bInitialized;

// Operations
private:
	BOOL GenerateFunctionDescriptorCode(PUCHAR pData, ULONG nDataLen, 
										CString &strInfoCode);
	BOOL GenerateRequestCode(UCHAR byRequest, 
							  USHORT wValue, USHORT wIndex,
							  PUCHAR pData, ULONG nDataLen,
							  CString& strInfoCode);
	BOOL GetRequestNames(UCHAR byRequest, CString& strReqName);
	BOOL GenerateNotificationCode(UCHAR bNotification, 
							  USHORT wValue, USHORT wIndex, PUCHAR pData, ULONG nDataLen,
							  CString& strInfoCode);
	BOOL GetNotificationNames(UCHAR bNotification, CString& strNotificationName);
	BOOL GetDecodedRequest(UCHAR byRequest, USHORT wValue, USHORT wIndex, 
						  		  PUCHAR pData, ULONG nDataLen, CString& strReqName,
								  CString& strWValue, CString& strWLength, 
								  CString& strData, CString& strDataSep);
	BOOL GetDecodedNotification(UCHAR bNotification, USHORT wValue, USHORT wIndex, 
						  		  PUCHAR pData, ULONG nDataLen, CString& strNotificationName,
								  CString& strWValue, CString& strWLength, 
								  CString& strData, CString& strDataSep);
	BOOL ParseString(CString& strInfoCode, CString strValue, USHORT value, BOOL isValue);
};

#ifndef _CDI_EXPORTED
#define _CDI_EXPORTED
	extern "C" {

	//------------------------------------
	// API to create CDCInfoGen instance
	//------------------------------------

	CDCINFOGEN_API CCDCInfoGen* CreateDecoderInstance();

	}
#endif

#endif // !defined(AFX_CDCINFOGEN_H__DA84FA29_7BD2_4A1C_B700_8FA982F10A20__INCLUDED_)