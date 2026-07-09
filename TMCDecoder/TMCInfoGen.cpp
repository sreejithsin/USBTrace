/***************************************************************************
*
* Copyright (C) 2011-2012 SysNucleus
*
* NAME:
*	
*	TMCInfoGen.cpp
*
* DESCRIPTION:
*
*	Implementation of the CTMCInfoGen Class 
*
*	Decodes Test & Measurement class specific requests
*	
*
* HISTORY: 
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	Dec 30, 2011	-	1.0	-	Sreejith	-	Initial Version
*
****************************************************************************/

#include "stdafx.h"
#include "TMCDecoder.h"
#include "TMCInfoGen.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

/*
DESCRIPTION:

  Creates and returns CTMCInfoGen Instance

ARGUMENTS:

  None

RETURN:

  CTMCInfoGen* , Points to created TMCInfoGen instance
*/
TMCINFOGEN_API CTMCInfoGen* CreateDecoderInstance()
{
	return new CTMCInfoGen;
}

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CTMCInfoGen::CTMCInfoGen(): \
	m_bInitialized(FALSE), m_subClassCode(0), m_protocolCode(TMC_PROTOCOL_NORMAL),
	m_bNotificationEndpointAddr(0), m_bCmdEndpointAdr(0), m_bResponseEndpointAdr(0)
{

}

CTMCInfoGen::~CTMCInfoGen()
{

}

void CTMCInfoGen::Release()
{
	delete this;
}

/*
DESCRIPTION:

  Initialize class decoder. Validate subclass/protocol

ARGUMENTS:

  [IN] configDesc		- Points to Configuration Descriptor

  [IN] configDescLen	- Configuration Descriptor Length

  [IN] subClassCode - Sub Class code

  [IN] protocolCode - Protocol code 

RETURN:

  BOOL
*/
BOOL CTMCInfoGen::Init(PUSB_CONFIGURATION_DESCRIPTOR configDesc, ULONG configDescLen, 
		UCHAR subClassCode, UCHAR protocolCode)
{
	BOOL bRetVal = TRUE;
	ULONG_PTR logDataEndAddr = NULL;
	PUSB_COMMON_DESCRIPTOR commonDesc = NULL;
	UCHAR curInterfaceClass = 0, curInterfaceSubClass = 0;

	do
	{
		// Check params

		if(!configDesc || !configDescLen)
		{
			bRetVal = FALSE;
			break;
		}

		// Get device class info from the configuration descriptor

		commonDesc = (PUSB_COMMON_DESCRIPTOR)configDesc;
	
		logDataEndAddr = (ULONG_PTR)commonDesc + configDescLen;

		// Iterate through the interface descriptors 

		while(
			(((ULONG_PTR)commonDesc + sizeof(USB_COMMON_DESCRIPTOR)) < logDataEndAddr) &&
			(((ULONG_PTR)commonDesc + commonDesc->bLength) <= logDataEndAddr)
			)
		{
			switch(commonDesc->bDescriptorType)
			{

			case USB_INTERFACE_DESCRIPTOR_TYPE:
				{
					PUSB_INTERFACE_DESCRIPTOR interfaceDesc = \
						(PUSB_INTERFACE_DESCRIPTOR)commonDesc;

					// Update current interface class

					curInterfaceClass = interfaceDesc->bInterfaceClass;
					curInterfaceSubClass = interfaceDesc->bInterfaceSubClass;
				}
				break;

			case USB_ENDPOINT_DESCRIPTOR_TYPE:
				{
					PUSB_ENDPOINT_DESCRIPTOR endpointDesc = \
						(PUSB_ENDPOINT_DESCRIPTOR)commonDesc;

					// Find the INTERRUPT-IN/BULK IN/OUT endpoints under the
					// Application Specif class (class code: 0xFE) 
					// Test and Measusment Sub Class (Sub Class code: 0x03)

					if((curInterfaceClass == APPSPECIFIC_CLASS_CODE)	 && 
						(curInterfaceSubClass == APPCLASS_SUBCLASS_TMC))
					{
						if(USB_ENDPOINT_TYPE_INTERRUPT == (endpointDesc->bmAttributes & USB_ENDPOINT_TYPE_MASK))
						{
							// Check if IN
							if(USB_ENDPOINT_DIRECTION_IN(endpointDesc->bEndpointAddress))
							{
								m_bNotificationEndpointAddr = endpointDesc->bEndpointAddress;
							}
						}
						else if(USB_ENDPOINT_TYPE_BULK == (endpointDesc->bmAttributes & USB_ENDPOINT_TYPE_MASK))
						{
							// Check if IN
							if(USB_ENDPOINT_DIRECTION_IN(endpointDesc->bEndpointAddress))
							{
								m_bResponseEndpointAdr = endpointDesc->bEndpointAddress;
							}
							else
							{
								m_bCmdEndpointAdr = endpointDesc->bEndpointAddress;
							}
						}
					}
				}
				break;
			}

			if(commonDesc->bLength)
			{
				// Next Descriptor

				commonDesc = \
					(PUSB_COMMON_DESCRIPTOR)((ULONG_PTR)commonDesc + commonDesc->bLength);
			}
			else
			{
				// Break out
				break;
			}
		}

	}while(FALSE);

	m_bInitialized = bRetVal;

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
BOOL CTMCInfoGen::GetDeviceClassDetails(int nStyle, 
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
BOOL CTMCInfoGen::GetRequestText(UCHAR byRequestType, UCHAR byRequest,
								 USHORT wValue, USHORT wIndex,
								 PUCHAR pData, ULONG nDataLen,
								 PCHAR pchReqBuffer, PUSHORT pReqBufferLen)
{
	CString strReqText;
	BOOL bRetVal = TRUE;
	UCHAR msgID;

	do
	{
		if(!m_bInitialized)
		{
			bRetVal = FALSE;
			break;
		}

		strReqText.Empty();

		if(TRANSFER_TYPE_BULKORINTERRUPT == byRequestType) 
		{
			if((m_bNotificationEndpointAddr != wValue) && (m_bCmdEndpointAdr != wValue)\
				&& (m_bResponseEndpointAdr != wValue)) 
			{
				// Request does not belong to BULK/INTERRUPT endpoints - Ignore
				bRetVal = FALSE;
				break;
			}

			if(nDataLen == 0)
			{
				bRetVal = FALSE;
				break;
			}

			msgID = pData[0];		

			// Generate TMC Command/Response Text
			bRetVal = GetTMCCommandText(msgID, wValue, strReqText, TRUE);
		}
		else
		{
			switch(byRequest)
			{
			case INITIATE_ABORT_BULK_OUT:
				strReqText = _T("InitAbortBulkOut");
				break;

			case CHECK_ABORT_BULK_OUT_STATUS:
				strReqText = _T("ChkAbortBulkOutStatus");
				break;

			case INITIATE_ABORT_BULK_IN:
				strReqText = _T("InitAbortBulkIn");
				break;

			case CHECK_ABORT_BULK_IN_STATUS:
				strReqText = _T("ChkAbortBulkInStatus");
				break;

			case INITIATE_CLEAR:
				strReqText = _T("InitClear");
				break;

			case CHECK_CLEAR_STATUS:
				strReqText = _T("ChkClearStatus");
				break;

			case GET_CAPABILITIES:
				strReqText = _T("GetCapabilities");
				break;

			case INDICATOR_PULSE:
				strReqText = _T("IndicatorPulse");
				break;

			case READ_STATUS_BYTE:
				strReqText = _T("ReadStatusByte");
				break;

			case REN_CONTROL:
				strReqText = _T("RenControl");
				break;

			case GO_TO_LOCAL:
				strReqText = _T("GoToLocal");
				break;

			case LOCAL_LOCKOUT:
				strReqText = _T("LocalLockOut");
				break;

			default:
				bRetVal = FALSE;
				break;
			}
		}
	}while(FALSE);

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

  Get TMC Status String

ARGUMENTS:

  [IN] status	- Status Code

RETURN:

  Status string
*/
VOID CTMCInfoGen::GetStatusString(UCHAR status, CString& strStatus)
{
	strStatus.Format("0x%X", status);

	switch(status)
	{
	case STATUS_SUCCESS:
		strStatus += _T(" (STATUS_SUCCESS)");
		break;

	case STATUS_PENDING_TMC:
		strStatus += _T(" (STATUS_PENDING)");
		break;

	case STATUS_FAILED:
		strStatus += _T(" (STATUS_FAILED)");
		break;

	case STATUS_TRANSFER_NOT_IN_PROGRESS:
		strStatus += _T(" (STATUS_TRANSFER_NOT_IN_PROGRESS)");
		break;

	case STATUS_SPLIT_NOT_IN_PROGRESS:
		strStatus += _T(" (STATUS_SPLIT_NOT_IN_PROGRESS)");
		break;

	case STATUS_SPLIT_IN_PROGRESS:
		strStatus += _T(" (STATUS_SPLIT_IN_PROGRESS)");
		break;

	// USBTMC USB488 subclass
	case STATUS_INTERRUPT_IN_BUSY:
		strStatus += _T(" (STATUS_INTERRUPT_IN_BUSY)");
		break;
	}
}

/*
DESCRIPTION:

  Generate Info Code for TMC data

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
BOOL CTMCInfoGen::GetInfoCode(int nStyle, UCHAR byRequestType, UCHAR byRequest, 
							  USHORT wValue, USHORT wIndex, BOOL in,
							  PUCHAR pData, ULONG nDataLen,
							  PCHAR pchInfoBuffer, PUSHORT pInfoBufferLen)
{
	BOOL bRetVal = TRUE;
	CString strInfoCode, strBuffer;
	UCHAR msgID;

	do
	{
		if(!m_bInitialized)
		{
			bRetVal = FALSE;
			break;
		}

		m_infoGen.m_nStyle = nStyle;
		strInfoCode.Empty();

		if(TRANSFER_TYPE_BULKORINTERRUPT == byRequestType) 
		{
			if((m_bNotificationEndpointAddr != wValue) && (m_bCmdEndpointAdr != wValue)\
				&& (m_bResponseEndpointAdr != wValue)) 
			{
				// Request does not belong to BULK/INTERRUPT endpoints - Ignore
				bRetVal = FALSE;
				break;
			}

			if(nDataLen == 0)
			{
				bRetVal = FALSE;
				break;
			}

			msgID = pData[0];		

			// Generate TMC Command/Response Info
			bRetVal = GetTMCCommandInfo(msgID, wValue, pData, nDataLen, strInfoCode);
		}
		else
		{
			switch(byRequest)
			{
			case INITIATE_ABORT_BULK_OUT:
				{
					m_infoGen.GenerateHeaderCode(strInfoCode, _T("INITIATE_ABORT_BULK_OUT"));
					m_infoGen.GenerateTableProlog(strInfoCode, 
						_T("Parameter"), _T("Value"));

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("bTag"), (wValue & 0x0F));

					if(in && pData && (nDataLen >= 2))
					{
						GetStatusString(pData[0], strBuffer);
						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("USBTMC_status"), strBuffer);

						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("bTag"), pData[1]);
					}

					m_infoGen.GenerateTableEpilog(strInfoCode);
				}
				break;

			case CHECK_ABORT_BULK_OUT_STATUS:
				{
					m_infoGen.GenerateHeaderCode(strInfoCode, _T("CHECK_ABORT_BULK_OUT_STATUS"));

					if(in && pData && (nDataLen >= 8))
					{
						m_infoGen.GenerateTableProlog(strInfoCode, 
							_T("Parameter"), _T("Value"));

						GetStatusString(pData[0], strBuffer);
						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("USBTMC_status"), strBuffer);

						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("NBYTES_RXD"), *((ULONG *)&pData[4]));

						m_infoGen.GenerateTableEpilog(strInfoCode);
					}
				}
				break;

			case INITIATE_ABORT_BULK_IN:
				{
					m_infoGen.GenerateHeaderCode(strInfoCode, _T("INITIATE_ABORT_BULK_IN"));
					m_infoGen.GenerateTableProlog(strInfoCode, 
						_T("Parameter"), _T("Value"));

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("bTag"), (wValue & 0x0F));

					if(in && pData && (nDataLen >= 2))
					{
						GetStatusString(pData[0], strBuffer);
						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("USBTMC_status"), strBuffer);

						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("bTag"), pData[1]);
					}

					m_infoGen.GenerateTableEpilog(strInfoCode);
				}
				break;

			case CHECK_ABORT_BULK_IN_STATUS:
				{
					m_infoGen.GenerateHeaderCode(strInfoCode, _T("CHECK_ABORT_BULK_IN_STATUS"));

					if(in && pData && (nDataLen >= 8))
					{
						m_infoGen.GenerateTableProlog(strInfoCode, 
							_T("Parameter"), _T("Value"));

						GetStatusString(pData[0], strBuffer);
						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("USBTMC_status"), strBuffer);

						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("bmAbortBulkIn"), pData[1]);

						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("NBYTES_TXD"), *((ULONG *)&pData[4]));

						m_infoGen.GenerateTableEpilog(strInfoCode);
					}
				}
				break;

			case INITIATE_CLEAR:
				{
					m_infoGen.GenerateHeaderCode(strInfoCode, _T("INITIATE_CLEAR"));

					if(in && pData && (nDataLen >= 1))
					{
						m_infoGen.GenerateTableProlog(strInfoCode, 
							_T("Parameter"), _T("Value"));

						GetStatusString(pData[0], strBuffer);
						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("USBTMC_status"), strBuffer);

						m_infoGen.GenerateTableEpilog(strInfoCode);
					}
				}
				break;

			case CHECK_CLEAR_STATUS:
				{
					m_infoGen.GenerateHeaderCode(strInfoCode, _T("CHECK_CLEAR_STATUS"));

					if(in && pData && (nDataLen >= 2))
					{
						m_infoGen.GenerateTableProlog(strInfoCode, 
							_T("Parameter"), _T("Value"));

						GetStatusString(pData[0], strBuffer);
						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("USBTMC_status"), strBuffer);

						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("bmClear"), pData[1]);

						m_infoGen.GenerateTableEpilog(strInfoCode);
					}
				}
				break;

			case GET_CAPABILITIES:
				{
					m_infoGen.GenerateHeaderCode(strInfoCode, _T("GET_CAPABILITIES"));

					if(in && pData && (nDataLen >= 6))
					{
						m_infoGen.GenerateTableProlog(strInfoCode, 
							_T("Parameter"), _T("Value"));

						GetStatusString(pData[0], strBuffer);
						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("USBTMC_status"), strBuffer);

						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("bcdUSBTMC"), *((USHORT *)&pData[2]));

						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("USBTMC_Interface_Capab"), pData[4]);

						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("USBTMC_Device_Capab"), pData[5]);

						m_infoGen.GenerateTableEpilog(strInfoCode);
					}
				}
				break;

			case INDICATOR_PULSE:
				{
					m_infoGen.GenerateHeaderCode(strInfoCode, _T("INDICATOR_PULSE"));

					if(in && pData && (nDataLen >= 1))
					{
						m_infoGen.GenerateTableProlog(strInfoCode, 
							_T("Parameter"), _T("Value"));

						GetStatusString(pData[0], strBuffer);
						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("USBTMC_status"), strBuffer);

						m_infoGen.GenerateTableEpilog(strInfoCode);
					}
				}
				break;

			case READ_STATUS_BYTE:
				{
					m_infoGen.GenerateHeaderCode(strInfoCode, _T("READ_STATUS_BYTE"));
					m_infoGen.GenerateTableProlog(strInfoCode, 
						_T("Parameter"), _T("Value"));

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("bTag"), (wValue & 0x0F));

					if(in && pData && (nDataLen >= 3))
					{
						GetStatusString(pData[0], strBuffer);
						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("USBTMC_status"), strBuffer);

						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("bTag"), pData[1]);

						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("Status"), pData[2]);
					}

					m_infoGen.GenerateTableEpilog(strInfoCode);
				}
				break;

			case REN_CONTROL:
				{
					m_infoGen.GenerateHeaderCode(strInfoCode, _T("REN_CONTROL"));
					m_infoGen.GenerateTableProlog(strInfoCode, 
						_T("Parameter"), _T("Value"));

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Assert/De-assert REN"), (wValue & 0x0F));

					if(in && pData && (nDataLen >= 1))
					{
						GetStatusString(pData[0], strBuffer);
						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("USBTMC_status"), strBuffer);
					}

					m_infoGen.GenerateTableEpilog(strInfoCode);
				}
				break;

			case GO_TO_LOCAL:
				{
					m_infoGen.GenerateHeaderCode(strInfoCode, _T("GO_TO_LOCAL"));

					if(in && pData && (nDataLen >= 1))
					{
						m_infoGen.GenerateTableProlog(strInfoCode, 
							_T("Parameter"), _T("Value"));

						GetStatusString(pData[0], strBuffer);
						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("USBTMC_status"), strBuffer);

						m_infoGen.GenerateTableEpilog(strInfoCode);
					}
				}
				break;

			case LOCAL_LOCKOUT:
				{
					m_infoGen.GenerateHeaderCode(strInfoCode, _T("LOCAL_LOCKOUT"));

					if(in && pData && (nDataLen >= 1))
					{
						m_infoGen.GenerateTableProlog(strInfoCode, 
							_T("Parameter"), _T("Value"));

						GetStatusString(pData[0], strBuffer);
						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("USBTMC_status"), strBuffer);

						m_infoGen.GenerateTableEpilog(strInfoCode);
					}
				}
				break;

			default:
				bRetVal = FALSE;
			}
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

/*
DESCRIPTION:

  Generate TMC Command/Response Text

ARGUMENTS:

  [IN] msgID		- Message ID

  [IN] endpointAddr	- Endpoint address

  [OUT] strReqText	- Request Text

  [IN] bSmall		- In small format

RETURN:

  BOOL
*/
BOOL CTMCInfoGen::GetTMCCommandText(UCHAR msgID, USHORT endpointAddr, CString& strReqText, BOOL bSmall)
{
	BOOL bRetVal = TRUE;

	if(endpointAddr == m_bCmdEndpointAdr)
	{
		// Commands

		switch(msgID)
		{
		case DEV_DEP_MSG_OUT:
			strReqText = (bSmall)? _T("DevDepMsgOut"):_T("DEV_DEP_MSG_OUT");
			break;

		case DEV_DEP_MSG_IN:
			strReqText = (bSmall)?_T("ReqDevDepMsgIn"):_T("REQUEST_DEV_DEP_MSG_IN");
			break;

		case VENDOR_SPECIFIC_OUT:
			strReqText = (bSmall)?_T("VendSpcOut"):_T("VENDOR_SPECIFIC_OUT");
			break;

		case VENDOR_SPECIFIC_IN:
			strReqText = (bSmall)?_T("ReqVendSpcIn"):_T("REQUEST_VENDOR_SPECIFIC_IN");
			break;

		case TRIGGER:
			strReqText = (bSmall)?_T("Trigger"):_T("TRIGGER");
			break;

		default:
			bRetVal = FALSE;
		}
	}
	else if(endpointAddr == m_bResponseEndpointAdr)
	{
		// Responses

		switch(msgID)
		{
		case DEV_DEP_MSG_IN:
			strReqText = (bSmall)?_T("DevDepMsgIn"):_T("DEV_DEP_MSG_IN");
			break;

		case VENDOR_SPECIFIC_IN:
			strReqText = (bSmall)?_T("VendSpcIn"):_T("VENDOR_SPECIFIC_IN");
			break;

		default:
			bRetVal = FALSE;
		}
	}
	else if(endpointAddr == m_bNotificationEndpointAddr)
	{
		// Notification
		bRetVal = FALSE;
	}
	else
	{
		bRetVal = FALSE;
	}

	return bRetVal;
}

/*
DESCRIPTION:

  Generate TMC Command/Response Info

ARGUMENTS:

  [IN] msgID		- Message ID

  [IN] endpointAddr	- Endpoint address

  [IN] pPacket		- Data packet

  [IN] nPacketLen	- Length of data packet

  [OUT] strInfoCode	- Info Code

RETURN:

  BOOL
*/
BOOL CTMCInfoGen::GetTMCCommandInfo(UCHAR msgID, USHORT endpointAddr, PUCHAR pPacket, 
								ULONG nPacketLen, CString& strInfoCode)
{
	BOOL bRetVal = TRUE;
	CString strReqText;

	do
	{
		// Generate Common Header

		if(endpointAddr == m_bCmdEndpointAdr ||
			endpointAddr == m_bResponseEndpointAdr)
		{
			// Get request text
			
			strReqText.Empty();
			bRetVal = GetTMCCommandText(msgID, endpointAddr, strReqText);

			if(!bRetVal)
			{
				break;
			}

			// Generate header
			
			bRetVal = GenerateGeneralInfoCode(pPacket, nPacketLen, strReqText, strInfoCode);

			if(!bRetVal)
			{
				break;
			}
		}

		if(endpointAddr == m_bCmdEndpointAdr)
		{
			// Commands

			switch(msgID)
			{
			case DEV_DEP_MSG_OUT:
				{
					if(nPacketLen < 9)
					{
						break;
					}

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("TransferSize"),
						*((PULONG)&pPacket[4]));

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("bmTransferAttributes"),
						pPacket[8]);
				}
				break;

			case DEV_DEP_MSG_IN:
				{
					if(nPacketLen < 10)
					{
						break;
					}

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("TransferSize"),
						*((PULONG)&pPacket[4]));

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("bmTransferAttributes"),
						pPacket[8]);

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("TermChar"),
						pPacket[9]);
				}
				break;

			case VENDOR_SPECIFIC_OUT:
				{
					if(nPacketLen < 8)
					{
						break;
					}

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("TransferSize"),
						*((PULONG)&pPacket[4]));
				}
				break;

			case VENDOR_SPECIFIC_IN:
				{
					if(nPacketLen < 8)
					{
						break;
					}

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("TransferSize"),
						*((PULONG)&pPacket[4]));
				}
				break;

			case TRIGGER:
				{
					// No additional decoding (USBTMC USB488 subclass)
				}
				break;

			default:
				bRetVal = FALSE;
			}
		}
		else if(endpointAddr == m_bResponseEndpointAdr)
		{
			// Responses

			switch(msgID)
			{
			case DEV_DEP_MSG_IN:
				{
					if(nPacketLen < 9)
					{
						break;
					}

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("TransferSize"),
						*((PULONG)&pPacket[4]));

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("bmTransferAttributes"),
						pPacket[8]);
				}
				break;

			case VENDOR_SPECIFIC_IN:
				{
					if(nPacketLen < 8)
					{
						break;
					}

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("TransferSize"),
						*((PULONG)&pPacket[4]));
				}
				break;

			default:
				bRetVal = FALSE;
			}
		}
		else if(endpointAddr == m_bNotificationEndpointAddr)
		{
			m_infoGen.GenerateHeaderCode(strInfoCode, _T("TMC Notification"));
			break;
		}
		else
		{
			bRetVal = FALSE;
		}

		if(bRetVal)
		{
			m_infoGen.GenerateTableEpilog(strInfoCode);
		}

	}while(FALSE);

	return bRetVal;
}

/*
DESCRIPTION:

  Generate common header for Bulk-IN/OUT packets

ARGUMENTS:

  [IN] pPacket		- Data packet

  [IN] nPacketLen	- Length of data packet

  [IN] strHeader	- Header (Cmd/Rsp Name)

  [OUT] strInfoCode	- Info Code

RETURN:

  BOOL
*/
BOOL CTMCInfoGen::GenerateGeneralInfoCode(PUCHAR pPacket, ULONG nPacketLen, CString strHeader,  
								CString& strInfoCode)
{
	BOOL bRetVal = TRUE;

	do
	{
		if(nPacketLen < 3)
		{
			bRetVal = FALSE;
			break;
		}

		m_infoGen.GenerateHeaderCode(strInfoCode, strHeader);

		m_infoGen.GenerateTableProlog(strInfoCode, 
			_T("Parameter"), _T("Value"));

		// MsgID
		m_infoGen.GenerateTableEntry(strInfoCode, 
			_T("MsgID"), pPacket[0]);

		// bTag
		m_infoGen.GenerateTableEntry(strInfoCode, 
			_T("bTag"), pPacket[1]);

		// bTagInverse
		m_infoGen.GenerateTableEntry(strInfoCode, 
			_T("bTagInverse"), pPacket[2]);

	}while(FALSE);

	return bRetVal;
}