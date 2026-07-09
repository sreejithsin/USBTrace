// WCInfoGen.h: interface for the CWCInfoGen class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_WCINFOGEN_H__8CF9D4D4_0298_4443_B2AD_6C1F090C5F2B__INCLUDED_)
#define AFX_WCINFOGEN_H__8CF9D4D4_0298_4443_B2AD_6C1F090C5F2B__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "..\HIDDecoder\InfoGen.h"
#include "..\USBTrace\DeviceClassManager.h"
#include "BTDecoder.h"
#include "HWADecoder.h"

#ifdef _WC_INFOGEN_DLL
	#define WCINFOGEN_API __declspec(dllexport)
#else
	#define WCINFOGEN_API __declspec(dllimport)
#endif

///////////////////////////////
// ProtocolType definition
//////////////////////////////

typedef enum _ProtocolType
{
	Protocol_Unknown,
	Protocol_Bluetooth,
	Protocol_WUSB_HWA

}ProtocolType;

///////////////////////////////
// CWCInfoGen class definition
//////////////////////////////

class CWCInfoGen : public CClassInfoGen  
{
// Operations
public:
	CWCInfoGen();

	virtual ~CWCInfoGen();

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

	// Protocol Type
	ProtocolType m_protType;

	// InfoGen Interface
	CInfoGen m_infoGen;

	// Whether class decoder is initialized
	BOOL m_bInitialized;

	// SubClass 
	UCHAR m_subClassCode;	

	// Protocol : Bluetooth/Host Wire adapter/..
	UCHAR m_protocolCode;

	// Bluetooth Decoder
	CBTDecoder m_btDecoder;

	// WUSB HWA Decoder
	CHWADecoder m_hwaDecoder;
	
// Operations
private:

};

#ifndef _CDI_EXPORTED
#define _CDI_EXPORTED
	extern "C" {

	//------------------------------------
	// API to create CWCInfoGen instance
	//------------------------------------

	WCINFOGEN_API CWCInfoGen* CreateDecoderInstance();

	}
#endif

#endif // !defined(AFX_WCINFOGEN_H__8CF9D4D4_0298_4443_B2AD_6C1F090C5F2B__INCLUDED_)
