// SICInfoGen.h: interface for the CSICInfoGen class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_SICINFOGEN_H__7E5EF9AE_96D2_49A3_BE38_DD8168FA769B__INCLUDED_)
#define AFX_SICINFOGEN_H__7E5EF9AE_96D2_49A3_BE38_DD8168FA769B__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "..\HIDDecoder\InfoGen.h"
#include "..\USBTrace\DeviceClassManager.h"

#ifdef _SIC_INFOGEN_DLL
	#define SICINFOGEN_API __declspec(dllexport)
#else
	#define SICINFOGEN_API __declspec(dllimport)
#endif

/////////////////////////////////
// General Definitions
/////////////////////////////////

#define PIMA_CONTAINER_MIN_LEN	12
#define PIMA_PARAM_LEN			4

#define PIMA_CTYPE_UNDEFINED	0
#define PIMA_CTYPE_CMD_BLOCK	1
#define PIMA_CTYPE_DATA_BLOCK	2
#define PIMA_CTYPE_RESP_BLOCK	3
#define PIMA_CTYPE_EVENT_BLOCK	4

/////////////////////////////////
// Class request Codes
/////////////////////////////////

#define CANCEL_REQUEST				0x64
#define GET_EXTENDED_EVENT_DATA		0x65
#define DEVICE_RESET_REQUEST		0x66
#define GET_DEVICE_STATUS			0x67

class CSICInfoGen : public CClassInfoGen  
{
// Operations
public:
	CSICInfoGen();

	virtual ~CSICInfoGen();

	virtual BOOL Init(UCHAR subClassCode, UCHAR protocolCode);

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

// Operations
private:
	BOOL GeneratePIMAPacketInfo(PUCHAR pPacket, ULONG nPacketLen, 
		CString& strInfoCode);

	BOOL GetPIMAOperationCode(USHORT code, CString& strCode);

	BOOL GetPIMARespCode(USHORT code, CString& strCode);
	
	BOOL GetPIMAEventCode(USHORT code, CString& strCode);

	BOOL Generate_PIMACmdParams(USHORT code, PUCHAR pPacket, 
							 ULONG nPacketLen, CString& strInfoCode);
	
	BOOL Generate_PIMAEventParams(USHORT code, PUCHAR pPacket, 
							 ULONG nPacketLen, CString& strInfoCode);
	
	BOOL Generate_GenericParamList(PUCHAR pPacket, ULONG nPacketLen,
							CString& strInfoCode);
};

#ifndef _CDI_EXPORTED
#define _CDI_EXPORTED
	extern "C" {

	//------------------------------------
	// API to create SICInfoGen instance
	//------------------------------------

	SICINFOGEN_API CSICInfoGen* CreateDecoderInstance();

	}
#endif

#endif // !defined(AFX_SICINFOGEN_H__7E5EF9AE_96D2_49A3_BE38_DD8168FA769B__INCLUDED_)
