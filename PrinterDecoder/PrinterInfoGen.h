// PrinterInfoGen.h: interface for the CPrinterInfoGen class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_PRINTERINFOGEN_H__DA84FA29_7BD2_4A1C_B700_8FA982F10A20__INCLUDED_)
#define AFX_PRINTERINFOGEN_H__DA84FA29_7BD2_4A1C_B700_8FA982F10A20__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "..\HIDDecoder\InfoGen.h"
#include "..\USBTrace\DeviceClassManager.h"

#ifdef _PRINTER_INFOGEN_DLL
	#define PRINTERINFOGEN_API __declspec(dllexport)
#else
	#define PRINTERINFOGEN_API __declspec(dllimport)
#endif

/////////////////////////////////
// Printer Class Request Codes
/////////////////////////////////

#define GET_DEVICE_ID				0
#define GET_PORT_STATUS				1
#define SOFT_RESET					2

class CPrinterInfoGen : public CClassInfoGen
{
// Operations
public:
	CPrinterInfoGen();

	virtual ~CPrinterInfoGen();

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

// Operations
private:

};

#ifndef _CDI_EXPORTED
#define _CDI_EXPORTED
	extern "C" {

	//------------------------------------
	// API to create PrinterInfoGen instance
	//------------------------------------

	PRINTERINFOGEN_API CPrinterInfoGen* CreateDecoderInstance();

	}
#endif

#endif // !defined(AFX_PRINTERINFOGEN_H__DA84FA29_7BD2_4A1C_B700_8FA982F10A20__INCLUDED_)
