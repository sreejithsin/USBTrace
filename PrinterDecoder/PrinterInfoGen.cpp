/***************************************************************************
*
* Copyright (C) 2004-2008 SysNucleus
*
* NAME:
*	
*	PrinterInfoGen.cpp
*
* DESCRIPTION:
*
*	Implementation of the CPrinterInfoGen Class 
*
*	Decodes Printer class specific requests
*	
*
* HISTORY: 
****************************************************************************
*	Date					Version		Author			Changes
****************************************************************************
*
*	December 01, 2008	-	1.0	-		Dhanya		-	Initial Version
*
****************************************************************************/

#include "stdafx.h"
#include "PrinterDecoder.h"
#include "PrinterInfoGen.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

/*
DESCRIPTION:

  Creates and returns CPrinterInfoGen Instance

ARGUMENTS:

  None

RETURN:

  CPrinterInfoGen* , Points to created PrinterInfoGen instance
*/
PRINTERINFOGEN_API CPrinterInfoGen* CreateDecoderInstance()
{
	return new CPrinterInfoGen;
}

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CPrinterInfoGen::CPrinterInfoGen()
{

}

CPrinterInfoGen::~CPrinterInfoGen()
{

}

void CPrinterInfoGen::Release()
{
	delete this;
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
BOOL CPrinterInfoGen::GetRequestText(UCHAR byRequestType, UCHAR byRequest,
								 USHORT wValue, USHORT wIndex,
								 PUCHAR pData, ULONG nDataLen,
								 PCHAR pchReqBuffer, PUSHORT pReqBufferLen)
{
	BOOL bRetVal = TRUE;
	CString strReqText;

	switch(byRequest)
	{
	case GET_DEVICE_ID:
		{
			strReqText = _T("GetDeviceID");
		}
		break;
	case GET_PORT_STATUS:
		{
			strReqText = _T("GetPortStatus");			
		}
		break;
	case SOFT_RESET:
		{
			strReqText = _T("SoftReset");			
		}
		break;
	default:
		{
			bRetVal = FALSE;
		}
		break;
	}

	if(bRetVal)
	{
		// Update Request buffer if sufficient space is available

		if(pchReqBuffer && (*pReqBufferLen > strReqText.GetLength()))
		{
			memcpy(pchReqBuffer, strReqText.GetBuffer(0), strReqText.GetLength()+1);
		}

		// Update Request buffer space requirement (+1 for NULL char)

		*pReqBufferLen = strReqText.GetLength() + 1;
	}
	
	return bRetVal;
}

/*
DESCRIPTION:

  Generate Info Code for Printer data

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
BOOL CPrinterInfoGen::GetInfoCode(int nStyle, UCHAR byRequestType, UCHAR byRequest, 
							  USHORT wValue, USHORT wIndex, BOOL in,
							  PUCHAR pData, ULONG nDataLen,
							  PCHAR pchInfoBuffer, PUSHORT pInfoBufferLen)
{
	BOOL bRetVal = TRUE;	
	USHORT wStatus=0;
	CString strInfoCode, strBuffer;

	do
	{
		m_infoGen.m_nStyle = nStyle;

		strInfoCode.Empty();
		
		switch(byRequest)
		{
		case GET_DEVICE_ID:
			{
				PCHAR pDeviceID = NULL;
				CString strDeviceID, strParam, strValue;
				
				strBuffer = _T("GET DEVICE ID");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);

				if(!in || !pData || (nDataLen <= 0))
				{
					bRetVal = FALSE;
					break;
				}

				USHORT usLength = *((PUSHORT)pData);
				usLength = (usLength>>8) | (usLength<<8);
				usLength = usLength - 2; // it includes total length of the packet

				if(usLength > nDataLen-2)
				{
					usLength = (USHORT)(nDataLen - 2);
				}

				pDeviceID = (PCHAR)malloc(usLength+1);
				if(!pDeviceID)
				{
					bRetVal = FALSE;
					break;
				}

				memset(pDeviceID, 0, usLength+1);
				memcpy(pDeviceID, pData+2, usLength);				
				strDeviceID = pDeviceID;

				m_infoGen.GenerateTableProlog(strInfoCode, 
						_T("Parameter"), _T("Value"));

				m_infoGen.GenerateTableEntry(strInfoCode, 
						_T("Length"), usLength );
				
				m_infoGen.GenerateTableSeperator(strInfoCode, _T("DeviceID"));

				int i = 0;
				for(; i < usLength; )
				{
					int iPosition = strDeviceID.Find(':', i);					
					if(iPosition == -1)
					{
						break;
					}

					strParam = strDeviceID.Mid(i,iPosition-i);					
					i = iPosition + 1; //+1 for skipping delimiter

					iPosition = strDeviceID.Find(';',i);
					if(iPosition == -1)
					{
						break;
					}

					strValue = strDeviceID.Mid(i,iPosition-i);
					i = iPosition + 1; //+1 for skipping delimiter

					m_infoGen.GenerateTableEntry(strInfoCode, strParam,
						strValue);
				}

				m_infoGen.GenerateTableEpilog(strInfoCode);

				if(pDeviceID)
				{
					free(pDeviceID);
				}
			}
			break;

		case GET_PORT_STATUS:
			{
				strBuffer = _T("GET PORT STATUS");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);

				if(in && pData && (1 == nDataLen))
				{
					m_infoGen.GenerateTableProlog(strInfoCode, 
						_T("Parameter"), _T("Value"));
					
					wStatus = *((PUSHORT)pData);

					// Not Error
					strBuffer = (wStatus & 0x8) ? _T("Yes") : _T("No");
					m_infoGen.GenerateTableEntry(strInfoCode, _T("Not Error"),
						strBuffer);


					strBuffer = (wStatus & 0x10) ? _T("Yes") : _T("No");
					m_infoGen.GenerateTableEntry(strInfoCode, _T("Select"),
						strBuffer);

					strBuffer = (wStatus & 0x20) ? _T("Yes") : _T("No");
					m_infoGen.GenerateTableEntry(strInfoCode, _T("Paper Empty"),
						strBuffer);

					m_infoGen.GenerateTableEpilog(strInfoCode);
				}
				else
				{
					bRetVal = FALSE;
				}
			}
			break;

		case SOFT_RESET:
			{
				strBuffer = _T("SOFT RESET");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
			}
			break;

		default:
			bRetVal = FALSE;
			break;

		}

	}while(FALSE);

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

/*
DESCRIPTION:

  Generate Info Code for Printer Device Class data

ARGUMENTS:

  [IN] nStyle		- HTML/TEXT

  [IN]configDesc			- Pointer to USB_CONFIGURATION_DESCRIPTOR structure

  [IN]configDescLen			- Length of Configuration descriptor

  [OUT] pchInfoBuffer		- Info buffer

  [IN][OUT] pInfoBufferLen	- Info buffer length	

RETURN:

  BOOL
*/
BOOL CPrinterInfoGen::GetDeviceClassDetails(int nStyle, 
        PUSB_CONFIGURATION_DESCRIPTOR configDesc, ULONG configDescLen,
        PCHAR pchInfoBuffer, PUSHORT pInfoBufferLen) 
{
	return FALSE;
}