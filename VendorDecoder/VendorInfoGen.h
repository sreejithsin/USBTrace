// VendorInfoGen.h: interface for the CVendorInfoGen class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_VENDORINFOGEN_H__BB4124A3_91C3_486D_AFBC_A2CEC3137D68__INCLUDED_)
#define AFX_VENDORINFOGEN_H__BB4124A3_91C3_486D_AFBC_A2CEC3137D68__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "..\HIDDecoder\InfoGen.h"
#include "..\USBTrace\DeviceClassManager.h"

#ifdef _VENDOR_INFOGEN_DLL
	#define VENDORINFOGEN_API __declspec(dllexport)
#else
	#define VENDORINFOGEN_API __declspec(dllimport)
#endif

///////////////////////////////////////////
// General Definitions
///////////////////////////////////////////

#define VENDOR_DLL_NAME _T("vsdecoder.dll")

#define INFO_PARAM_BASE_LEN	1024

///////////////////////////////////////////
// Vendor Specific DLL function definitions
///////////////////////////////////////////

#define FNAME_GETREQNAME	"GetReqName"

#define FNAME_GETREQINFO	"GetReqInfo"

typedef BOOL (*GETREQNAME)(UCHAR byRequestType, UCHAR byRequest,
					USHORT wValue, USHORT wIndex, 
					PVOID pData, ULONG nDataLen, 
					PCHAR sReqName, USHORT reqNameLen);

typedef BOOL (*GETREQINFO)(UCHAR byRequestType, UCHAR byRequest,
					USHORT wValue, USHORT wIndex, BOOL in,
					PVOID pData, ULONG nDataLen, 
					PCHAR sInfoString, PUSHORT pInfoStringLen);

///////////////////////////////////////////
// CVendorInfoGen class definition
///////////////////////////////////////////

class CVendorInfoGen : public CClassInfoGen
{
public:
	CVendorInfoGen();

	virtual ~CVendorInfoGen();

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

	// Handle to the decoding DLL supplied by 
	// the device vendor.

	HINSTANCE m_hVendorDll;

	// Function pointers

	GETREQNAME m_fGetReqName;

	GETREQINFO m_fGetReqInfo;

// Operations
private:

	BOOL ParseParamsToTable(PCHAR pchInfoParams, USHORT infoParamLen, 
		CString& strInfoCode);
};

#ifndef _CDI_EXPORTED
#define _CDI_EXPORTED
	extern "C" {

	//------------------------------------
	// API to create VendorInfoGen instance
	//------------------------------------

	VENDORINFOGEN_API CVendorInfoGen* CreateDecoderInstance();

	}
#endif


#endif // !defined(AFX_VENDORINFOGEN_H__BB4124A3_91C3_486D_AFBC_A2CEC3137D68__INCLUDED_)
