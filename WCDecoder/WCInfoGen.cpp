/***************************************************************************
*
* Copyright (C) 2004-2008 SysNucleus
*
* NAME:
*	
*	WCInfoGen.cpp
*
* DESCRIPTION:
*
*	Implementation of the CWCInfoGen Class 
*
*	Decodes Wireless Controller class specific requests
*	
*
* HISTORY: 
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	Aug 25, 2007	-	1.0	-	Sreejith	-	Initial Version
*												Supports only bluetooth protocol
*
*	April 11, 2008	-	2.0	-	Sreejith	-	Added Wireless USB Host Wire 
*												Adapter (HWA) decoding
*
****************************************************************************/

#include "stdafx.h"
#include "WCDecoder.h"
#include "WCInfoGen.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

/*
DESCRIPTION:

  Creates and returns CWCInfoGen Instance

ARGUMENTS:

  None

RETURN:

  CWCInfoGen* , Points to created WCInfoGen instance
*/
WCINFOGEN_API CWCInfoGen* CreateDecoderInstance()
{
	return new CWCInfoGen;
}

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CWCInfoGen::CWCInfoGen(): \
	m_protType(Protocol_Unknown), m_bInitialized(FALSE)
{

}

CWCInfoGen::~CWCInfoGen()
{

}

void CWCInfoGen::Release()
{
	delete this;
}

/*
DESCRIPTION:

  Initialize class decoder. Validate subclass/protocol

ARGUMENTS:

  [IN] subClassCode - Sub Class code

  [IN] protocolCode - Protocol code 

RETURN:

  BOOL
*/
BOOL CWCInfoGen::Init(UCHAR subClassCode, UCHAR protocolCode)
{
	BOOL bRetVal = FALSE;

	if(0x01 == subClassCode)		// Check for Bluetooth
	{
		if(0x01 == protocolCode)
		{
			m_protType = Protocol_Bluetooth;
			bRetVal = m_bInitialized = TRUE;
		}
	}
	else if(0x02 == subClassCode)	// Check for WUSB HWA
	{
		if(0x01 == protocolCode)
		{
			m_protType = Protocol_WUSB_HWA;
			bRetVal = m_bInitialized = TRUE;
		}
	}

	return bRetVal;
}


/*
DESCRIPTION:

  Generate Info Code for Class Specific Data

ARGUMENTS:

  [IN] nStyle			- HTML/TEXT

  [IN] configDesc		- Points to configuration descriptor

  [IN] configDescLen	- Configuration descriptor length

  [OUT] pchInfoBuffer	- Points to Info buffer

  [OUT] pInfoBufferLen	- Points to Info buffer length

RETURN:

  void
*/
BOOL CWCInfoGen::GetDeviceClassDetails(int nStyle, 
									   PUSB_CONFIGURATION_DESCRIPTOR configDesc, 
									   ULONG configDescLen, 
									   PCHAR pchInfoBuffer, 
									   PUSHORT pInfoBufferLen)
{
	return FALSE;
}

/*
DESCRIPTION:

  Get request text from request code

ARGUMENTS:

  [IN] byRequestType		- bmRequestType of request

  [IN] byRequest			- bRequest of request

  [IN] wValue				- wValue of request

  [IN] wIndex				- wIndex of request

  [IN] pData				- Points to request data

  [IN] nDataLen				- Request data length

  [OUT] pchReqBuffer		- Request buffer

  [IN][OUT] pReqBufferLen	- Request buffer length	

RETURN:

  BOOL
*/
BOOL CWCInfoGen::GetRequestText(UCHAR byRequestType, UCHAR byRequest,
								USHORT wValue, USHORT wIndex,
								PUCHAR pData, ULONG nDataLen,
								PCHAR pchReqBuffer, PUSHORT pReqBufferLen)
{
	CString strReqText;
	BOOL bRetVal = TRUE;

	do
	{
		if(!m_bInitialized || !nDataLen)
		{
			bRetVal = FALSE;
			break;
		}

		strReqText.Empty();

		switch(m_protType)
		{
		case Protocol_Bluetooth:
			{
				bRetVal = m_btDecoder.GetBluetoothRequestText(byRequest, pData, 
					nDataLen, strReqText);
			}
			break;

		case Protocol_WUSB_HWA:
			{
				bRetVal = m_hwaDecoder.GetHWARequestText(byRequestType, byRequest, 
					wValue, wIndex, pData, nDataLen, strReqText);
			}
			break;

		default:
			bRetVal = FALSE;
			break;
		}

		if(!bRetVal)
		{
			break;
		}

		// Update Request buffer if sufficient space is available

		if(pchReqBuffer && (*pReqBufferLen > strReqText.GetLength()))
		{
			memcpy(pchReqBuffer, strReqText.GetBuffer(0), strReqText.GetLength()+1);
		}

		// Update Request buffer space requirement (+1 for NULL char)

		*pReqBufferLen = strReqText.GetLength() + 1;

	}while(FALSE);

	return bRetVal;
}

/*
DESCRIPTION:

  Generate Info Code for Bluetooth data

ARGUMENTS:

  [IN] nStyle		- HTML/TEXT

  [IN] byRequestType- bmRequestType of request

  [IN] byRequest	- bRequest of request

  [IN] wValue		- wValue of request

  [IN] wIndex		- wIndex of request

  [IN] in			- Incoming or not

  [IN] pData		- Points to request data

  [IN] nDataLen		- Request data length

  [OUT] pchInfoBuffer	- Points to Info buffer

  [OUT] pInfoBufferLen	- Points to Info buffer length

RETURN:

  void
*/
BOOL CWCInfoGen::GetInfoCode(int nStyle, UCHAR byRequestType, UCHAR byRequest, 
							 USHORT wValue, USHORT wIndex, BOOL in,
							 PUCHAR pData, ULONG nDataLen,
							 PCHAR pchInfoBuffer, PUSHORT pInfoBufferLen)
{
	BOOL bRetVal = TRUE;
	CString strInfoCode;

	do
	{
		if(!m_bInitialized)
		{
			bRetVal = FALSE;
			break;
		}

		m_infoGen.m_nStyle = nStyle;

		strInfoCode.Empty();

		switch(m_protType)
		{
		case Protocol_Bluetooth:
			{
				m_btDecoder.SetStyle(nStyle);

				bRetVal = m_btDecoder.GetBluetoothRequestInfo(byRequest, pData, 
					nDataLen, strInfoCode);
			}
			break;

		case Protocol_WUSB_HWA:
			{
				m_hwaDecoder.SetStyle(nStyle);

				bRetVal = m_hwaDecoder.GetHWARequestInfo(byRequestType, byRequest, 
					wValue, wIndex, pData, nDataLen, strInfoCode);
			}
			break;

		default:
			bRetVal = FALSE;
			break;
		}
	}
	while(FALSE);

	if(bRetVal)
	{
		// Update InfoCode buffer if sufficient space is available

		if(pchInfoBuffer && (*pInfoBufferLen > strInfoCode.GetLength()))
		{
			memcpy(pchInfoBuffer, strInfoCode.GetBuffer(0), strInfoCode.GetLength()+1);
		}

		// Update InfoCode space requirement (+1 for NULL char)

		*pInfoBufferLen = strInfoCode.GetLength() + 1;
	}

	return bRetVal;
}

