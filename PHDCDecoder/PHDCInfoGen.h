// PHDCInfoGen.h: interface for the CPHDCInfoGen class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_PHDCINFOGEN_H__7E5EF9AE_96D2_49A3_BE38_DD8168FA769B__INCLUDED_)
#define AFX_PHDCINFOGEN_H__7E5EF9AE_96D2_49A3_BE38_DD8168FA769B__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "..\HIDDecoder\InfoGen.h"
#include "..\USBTrace\DeviceClassManager.h"

#ifdef _PHDC_INFOGEN_DLL
	#define PHDCINFOGEN_API __declspec(dllexport)
#else
	#define PHDCINFOGEN_API __declspec(dllimport)
#endif

///////////////////
// Descriptor Types
///////////////////

#define PHDC_CLASSFUNCTION_DESCRIPTOR		0x20
#define	PHDC_QOS_DESCRIPTOR					0x21
#define PHDC_METADATA_DESCRIPTOR			0x22
#define PHDC_11073PHD_FUNCTION_DESCRIPTOR	0x30

///////////////////
// Request Types
///////////////////

#define	PHDC_GET_STATUS			0x00
#define	PHDC_CLEAR_FEATURE		0x01
#define PHDC_SET_FEATURE		0x03

//////////////////////////////////////////////////
// Personal Healthcare Data and Messaging Formats
//////////////////////////////////////////////////

#define PHDC_VENDOR			0x01
#define PHDC_11073_20601	0x02

class CPHDCInfoGen : public CClassInfoGen  
{
// Operations
public:
	CPHDCInfoGen();

	virtual ~CPHDCInfoGen();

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

private:
	BOOL GeneratePHDCDescriptorInfo(PUSB_CONFIGURATION_DESCRIPTOR configDesc, 
		ULONG configDescLen, CString &strInfoCode);

// Attributes
private:
	CInfoGen m_infoGen;
};

#ifndef _CDI_EXPORTED
#define _CDI_EXPORTED
	extern "C" {

	//------------------------------------
	// API to create PHDCInfoGen instance
	//------------------------------------

	PHDCINFOGEN_API CPHDCInfoGen* CreateDecoderInstance();

	}
#endif

#endif // !defined(AFX_PHDCINFOGEN_H__7E5EF9AE_96D2_49A3_BE38_DD8168FA769B__INCLUDED_)
