// CCIDInfoGen.h: interface for the CCCIDInfoGen class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_CCIDINFOGEN_H__2CEAF2B0_1D06_4835_BF2B_470ED950647A__INCLUDED_)
#define AFX_CCIDINFOGEN_H__2CEAF2B0_1D06_4835_BF2B_470ED950647A__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "..\HIDDecoder\InfoGen.h"
#include "..\USBTrace\DeviceClassManager.h"

#ifdef _CCID_INFOGEN_DLL
	#define CCIDINFOGEN_API __declspec(dllexport)
#else
	#define CCIDINFOGEN_API __declspec(dllimport)
#endif

// CCID class specific request codes

#define	CCID_ABORT						0x01
#define CCID_GET_CLOCK_FREQUENCIES		0x02
#define CCID_GET_DATA_RATES				0x03

// CCID Class specific Descriptor types

#define CS_CCID							0x21

// Bulk Out Messages

#define	CCID_PC_TO_RDR_ICCPOWERON					0x62
#define	CCID_PC_TO_RDR_ICCPOWEROFF					0x63
#define	CCID_PC_TO_RDR_GETSLOTSTATUS				0x65
#define	CCID_PC_TO_RDR_XFRBLOCK						0x6F
#define	CCID_PC_TO_RDR_GETPARAMETERS				0x6C
#define	CCID_PC_TO_RDR_RESETPARAMETERS				0x6D
#define	CCID_PC_TO_RDR_SETPARAMETERS				0x61
#define	CCID_PC_TO_RDR_ESCAPE						0x6B
#define	CCID_PC_TO_RDR_ICCCLOCK						0x6E
#define	CCID_PC_TO_RDR_T0APDU						0x6A
#define	CCID_PC_TO_RDR_SECURE						0x69
#define	CCID_PC_TO_RDR_MECHANICAL					0x71
#define	CCID_PC_TO_RDR_ABORT						0x72
#define	CCID_PC_TO_RDR_SETDATARATEANDCLOCKFREQUENCY	0x73

// Bulk In Messages

#define	CCID_RDR_TO_PC_DATABLOCK					0x80
#define	CCID_RDR_TO_PC_SLOTSTATUS					0x81
#define	CCID_RDR_TO_PC_PARAMETERS					0x82
#define	CCID_RDR_TO_PC_ESCAPE						0x83
#define	CCID_RDR_TO_PC_DATARATEANDCLOCKFREQUENCY	0x84

// Interrupt In Messages

#define RDR_TO_PC_NOTIFYSLOTCHANGE					0x50
#define RDR_TO_PC_HARDWAREERROR						0x51

// Header Length

#define CCID_MSG_HEADER_LEN							10


class CCCIDInfoGen :
	public CClassInfoGen
{
public:
	CCCIDInfoGen(void);

	virtual ~CCCIDInfoGen(void);

	virtual BOOL Init(PUSB_CONFIGURATION_DESCRIPTOR configDesc, ULONG configDescLen, 
		UCHAR subClassCode, UCHAR protocolCode);

	virtual BOOL GetDeviceClassDetails(int nStyle, 
										PUSB_CONFIGURATION_DESCRIPTOR configDesc, 
										ULONG configDescLen, PCHAR pchInfoBuffer, 
										PUSHORT pInfoBufferLen);

	virtual BOOL GetInfoCode(int nStyle, UCHAR byRequestType, UCHAR byRequest, 
							USHORT wValue, USHORT wIndex, BOOL in, PUCHAR pData, 
							ULONG nDataLen, PCHAR pchInfoBuffer, PUSHORT pInfoBufferLen);

	virtual BOOL GetRequestText(UCHAR byRequestType, UCHAR byRequest, USHORT wValue, 
								USHORT wIndex, PUCHAR pData, ULONG nDataLen, 
								PCHAR pchReqBuffer, PUSHORT pReqBufferLen);

	virtual void Release();

//Attributes

private:
	CInfoGen m_infoGen;
	UCHAR m_bNotificationEndpointAddr;
	UCHAR m_bCmdEndpointAdr;
	UCHAR m_bResponseEndpointAdr;
	BOOL m_bInitialized;

//Operations

	BOOL GenerateBulkNInterruptPacketInfo(PUCHAR pPacket, ULONG nPacketLen, 
								CString& strInfoCode);

	BOOL GenerateInterruptOnlyPacketInfo(PUCHAR pPacket, ULONG nPacketLen, 
								CString& strInfoCode);

	BOOL GenerateGeneralInfoCode(PUCHAR pPacket, ULONG nPacketLen, ULONG& lMsgLen, CString strMsg,  
								CString& strInfoCode);

	VOID DecodePINDataStructure(PUCHAR pPacket, ULONG nPacketLen, 
								ULONG& index, BOOL bPINOperation, CString& strInfoCode);

	VOID DecodeSlotStatusReg(BYTE bStatus, CString& strInfoCode);

	VOID GetSlotErrorText(BYTE bError, CString& strErrorText);

	BOOL GetCCIDCommandText(UCHAR byRequest, CString& strReqText);

	BOOL GenerateCCIDDescriptorInfo(PUSB_CONFIGURATION_DESCRIPTOR configDesc,
											ULONG configDescLen, 
											CString &strInfoCode);
};

#ifndef _CDI_EXPORTED
#define _CDI_EXPORTED
	extern "C" {

	//------------------------------------
	// API to create CCIDInfoGen instance
	//------------------------------------

	CCIDINFOGEN_API CCCIDInfoGen* CreateDecoderInstance();

	}
#endif

#endif
