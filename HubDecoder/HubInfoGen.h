// HubInfoGen.h: interface for the CHubInfoGen class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_HUBINFOGEN_H__DA84FA29_7BD2_4A1C_B700_8FA982F10A20__INCLUDED_)
#define AFX_HUBINFOGEN_H__DA84FA29_7BD2_4A1C_B700_8FA982F10A20__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "..\HIDDecoder\InfoGen.h"
#include "..\USBTrace\DeviceClassManager.h"

#ifdef _HUB_INFOGEN_DLL
	#define HUBINFOGEN_API __declspec(dllexport)
#else
	#define HUBINFOGEN_API __declspec(dllimport)
#endif

/////////////////////////////////
// Hub Class Request Codes
/////////////////////////////////

#define GET_STATUS		0
#define CLEAR_FEATURE	1
#define GET_STATE		2
#define SET_FEATURE		3
// (Reserved for future use 4-5)
#define GET_DESCRIPTOR	6
#define SET_DESCRIPTOR	7
#define CLEAR_TT_BUFFER 8
#define RESET_TT		9
#define GET_TT_STATE	10
#define STOP_TT			11
// USB 3.0 specification update
#define SET_HUB_DEPTH		12
#define GET_PORT_ERR_COUNT	13

/////////////////////////////////
// Hub Feature Sectors
/////////////////////////////////

#define C_HUB_LOCAL_POWER	0
#define C_HUB_OVER_CURRENT	1

/////////////////////////////////
// Port Feature Sectors
/////////////////////////////////

#define PORT_CONNECTION		0
#define PORT_ENABLE			1
#define PORT_SUSPEND		2
#define PORT_OVER_CURRENT	3
#define PORT_RESET			4
#define PORT_LINK_STATE		5
#define PORT_POWER			8
#define PORT_LOW_SPEED		9
#define C_PORT_CONNECTION	16
#define C_PORT_ENABLE		17
#define C_PORT_SUSPEND		18
#define C_PORT_OVER_CURRENT 19
#define C_PORT_RESET		20
#define PORT_TEST			21
#define PORT_INDICATOR		22
// USB 3.0 specification update
#define PORT_U1_TIMEOUT		23
#define PORT_U2_TIMEOUT		24
#define C_PORT_LINK_STATE	25
#define C_PORT_CONFIG_ERROR	26
#define PORT_REMOTE_WAKE_MASK 27
#define BH_PORT_RESET		28
#define C_BH_PORT_RESET		29
#define FORCE_LINKPM_ACCEPT	30

class CHubInfoGen : public CClassInfoGen
{
// Operations
public:
	CHubInfoGen();

	virtual ~CHubInfoGen();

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

// Operations
private:

	void GenerateHubDescriptor(CString& strInfoCode, PVOID pData);

	void GetHubFeature(USHORT wValue, CString& strFeature);

	void GetPortFeature(USHORT wValue, CString& strFeature);
};

#ifndef _CDI_EXPORTED
#define _CDI_EXPORTED
	extern "C" {

	//------------------------------------
	// API to create HubInfoGen instance
	//------------------------------------

	HUBINFOGEN_API CHubInfoGen* CreateDecoderInstance();

	}
#endif

#endif // !defined(AFX_HUBINFOGEN_H__DA84FA29_7BD2_4A1C_B700_8FA982F10A20__INCLUDED_)
