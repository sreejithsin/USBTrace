/***************************************************************************
*
* Copyright (C) 2004-2009 SysNucleus
*
* NAME:
*	
*	CCIDInfoGen.cpp
*
* DESCRIPTION:
*
*	Implementation of the CCCIDInfoGen Class 
*
*	Decodes Smart Card / CCID device class specific requests
*	
*
* HISTORY: 
****************************************************************************
*	Date				Version		Author			Changes
****************************************************************************
*
*	May 27, 2009	-	2.2.8	-	Dhanya	-	Initial Version
*
****************************************************************************/

#include "StdAfx.h"
#include "CCIDInfoGen.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

/*
DESCRIPTION:

  Creates and returns CCCIDInfoGen Instance

ARGUMENTS:

  None

RETURN:

  CCCIDInfoGen* , Points to created CCIDInfoGen instance
*/
CCIDINFOGEN_API CCCIDInfoGen* CreateDecoderInstance()
{
	return new CCCIDInfoGen;
}

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CCCIDInfoGen::CCCIDInfoGen(void)
{
}

CCCIDInfoGen::~CCCIDInfoGen(void)
{
}

void CCCIDInfoGen::Release()
{
	delete this;
}

/*
DESCRIPTION:

  Initialize class decoder. 

ARGUMENTS:

  [IN] configDesc		- Points to configuration descriptor

  [IN] configDescLen	- Configuration descriptor length

  [IN] subClassCode		- Sub Class code

  [IN] protocolCode		- Protocol code 

RETURN:

  BOOL
*/
BOOL CCCIDInfoGen::Init(PUSB_CONFIGURATION_DESCRIPTOR configDesc, ULONG configDescLen, 
					   UCHAR subClassCode, UCHAR protocolCode)
{
	BOOL bRetVal = TRUE;
	ULONG_PTR logDataEndAddr = NULL;
	PUSB_COMMON_DESCRIPTOR commonDesc = NULL;
	UCHAR curInterfaceClass = 0;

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
				}
				break;

			case USB_ENDPOINT_DESCRIPTOR_TYPE:
				{
					PUSB_ENDPOINT_DESCRIPTOR endpointDesc = \
						(PUSB_ENDPOINT_DESCRIPTOR)commonDesc;

					// Find the INTERRUPT-IN/BULK IN/OUT endpoints under the
					// CCID class (class code: 0x0B) interface

					if(curInterfaceClass == 0x0B)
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

  Generate Info Code for CCID Class Specific Data
  (CCID Class Specific Descriptors)

ARGUMENTS:

  [IN] nStyle			- HTML/TEXT

  [IN] configDesc		- Points to configuration descriptor

  [IN] configDescLen	- Configuration descriptor length

  [OUT] pchInfoBuffer	- Points to Info buffer

  [OUT] pInfoBufferLen	- Points to Info buffer length

RETURN:

  void
*/
BOOL CCCIDInfoGen::GetDeviceClassDetails(int nStyle, 
										 PUSB_CONFIGURATION_DESCRIPTOR configDesc, 
										 ULONG configDescLen, PCHAR pchInfoBuffer, 
										 PUSHORT pInfoBufferLen)
{
	BOOL bRetVal = TRUE;
	CString strInfoCode;

	do
	{
		if(!configDesc || !configDescLen || !pInfoBufferLen)
		{
			bRetVal = FALSE;
			break;
		}

		m_infoGen.m_nStyle = nStyle;
		strInfoCode.Empty();	

		m_infoGen.GenerateHeaderCode(strInfoCode, 
			_T("Smart Card Class Specific Info"));

		// Generate CCID descriptor info

		bRetVal = GenerateCCIDDescriptorInfo(configDesc, 
			configDescLen, strInfoCode);

	}while(FALSE);

	if(bRetVal)
	{
		// Update InfoCode buffer if sufficient space is available				

		if(pchInfoBuffer)
		{
			memcpy(pchInfoBuffer, strInfoCode.GetBuffer(), strInfoCode.GetLength()+1);
		}

		// Update InfoCode space requirement (+1 for NULL char)

		*pInfoBufferLen = strInfoCode.GetLength() + 1;
	}

	return bRetVal;
}

/*
DESCRIPTION:

  Generate Info Code for Smart Card data

ARGUMENTS:

  [IN] nStyle			- HTML/TEXT

  [IN] byRequestType	- bmRequestType of request

  [IN] byRequest		- bRequest of request

  [IN] wValue			- wValue of request

  [IN] wIndex			- wIndex of request

  [IN] in				- Incoming or not

  [IN] pData			- Points to request data

  [IN] nDataLen			- Request data length

  [OUT] pchInfoBuffer	- Points to Info buffer

  [OUT] pInfoBufferLen	- Points to Info buffer length

RETURN:

  void
*/
BOOL CCCIDInfoGen::GetInfoCode(int nStyle, UCHAR byRequestType, UCHAR byRequest, 
							   USHORT wValue, USHORT wIndex, BOOL in, PUCHAR pData, 
							   ULONG nDataLen, PCHAR pchInfoBuffer, 
							   PUSHORT pInfoBufferLen)
{
	BOOL bRetVal = TRUE;
	CString strInfoCode, strBuffer, strTemp;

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
			if((m_bNotificationEndpointAddr != wValue) && 
				(m_bCmdEndpointAdr != wValue) && 
				(m_bResponseEndpointAdr != wValue)) 
			{
				// Request does not belong to BULK/INTERRUPT endpoints - Ignore
				bRetVal = FALSE;
				break;
			}

			bRetVal = GenerateBulkNInterruptPacketInfo(pData, nDataLen, strInfoCode);
			break;
		}

		switch(byRequest)
		{

		case CCID_ABORT:
			{
				m_infoGen.GenerateHeaderCode(strInfoCode, _T("ABORT"));		

				m_infoGen.GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));

				// bSlot
				m_infoGen.GenerateTableEntry(strInfoCode, _T("bSlot"),
					LOBYTE(wValue));

				// bSeq
				m_infoGen.GenerateTableEntry(strInfoCode, _T("bSeq"),
					HIBYTE(wValue));

				m_infoGen.GenerateTableEntry(strInfoCode, _T("Interface"),
					wIndex);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case CCID_GET_CLOCK_FREQUENCIES:
			{
				m_infoGen.GenerateHeaderCode(strInfoCode, _T("GET_CLOCK_FREQUENCIES"));		

				m_infoGen.GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));
				
				m_infoGen.GenerateTableEntry(strInfoCode, _T("Interface"),
					wIndex);

				m_infoGen.GenerateTableEntry(strInfoCode, _T("wLength"),
					nDataLen);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case CCID_GET_DATA_RATES:
			{
				m_infoGen.GenerateHeaderCode(strInfoCode, _T("GET_DATA_RATES"));

				m_infoGen.GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));
				
				m_infoGen.GenerateTableEntry(strInfoCode, _T("Interface"),
					wIndex);

				m_infoGen.GenerateTableEntry(strInfoCode, _T("wLength"),
					nDataLen);

				m_infoGen.GenerateTableEpilog(strInfoCode);				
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
BOOL CCCIDInfoGen::GetRequestText(UCHAR byRequestType, UCHAR byRequest, USHORT wValue, 
								  USHORT wIndex, PUCHAR pData, ULONG nDataLen, 
								  PCHAR pchReqBuffer, PUSHORT pReqBufferLen)
{
	CString strReqText;
	BOOL bRetVal = TRUE;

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

			byRequest	= pData[0];		

			// Generate CCID Command/Response Text
			bRetVal = GetCCIDCommandText(byRequest, strReqText);
		}
		else
		{
			switch(byRequest)
			{
			case CCID_ABORT:
				strReqText = _T("Abort");
				break;
				
			case CCID_GET_CLOCK_FREQUENCIES:
				strReqText = _T("GetClockFrequencies");
				break;
				
			case CCID_GET_DATA_RATES:
				strReqText = _T("GetDataRates");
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

  Generate Info Code for Bulk and Interrupt Packets

ARGUMENTS:

  [IN] pPacket		- Packet buffer

  [IN] nPacketLen	- Packet length

  [OUT] strInfoCode	- Info code buffer

RETURN:

  BOOL
*/
BOOL CCCIDInfoGen::GenerateBulkNInterruptPacketInfo(PUCHAR pPacket, ULONG nPacketLen, 
								CString& strInfoCode)
{
	BOOL bRetVal = TRUE;
	CString strBuffer, strTemp;
	ULONG lMsgLen = 0, index = 0;
	BYTE bStatus, bError;

	do
	{
		switch(pPacket[index++])
		{

		// Commands

		case CCID_PC_TO_RDR_ICCPOWERON:
			{
				BYTE bPowerSelect;

				strBuffer = _T("PC_to_RDR_IccPowerOn");
				
				bRetVal = GenerateGeneralInfoCode(pPacket, nPacketLen, lMsgLen,
					strBuffer, strInfoCode);

				if(!bRetVal)
				{
					break;
				}

				index += 6;

				// bPowerSelect
				
				bPowerSelect =  pPacket[index++];

				switch(bPowerSelect)
				{
				case 0x00:
					strBuffer.Format(_T("Automatic Voltage Selection"));
					break;

				case 0x01:
					strBuffer.Format(_T("5.0 volts"));
					break;

				case 0x02:
					strBuffer.Format(_T("3.0 volts"));
					break;

				case 0x03:
					strBuffer.Format(_T("1.8 volts"));
					break;

				default:
					strBuffer.Format("Unknown value(%d)", bPowerSelect);
					break;

				}

				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bPowerSelect"), strBuffer);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;
			
		case CCID_PC_TO_RDR_ICCPOWEROFF:
			{
				strBuffer = _T("PC_to_RDR_IccPowerOff");

				bRetVal = GenerateGeneralInfoCode(pPacket, nPacketLen, lMsgLen,
					strBuffer, strInfoCode);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case CCID_PC_TO_RDR_GETSLOTSTATUS:
			{
				strBuffer = _T("PC_to_RDR_GetSlotStatus");

				bRetVal = GenerateGeneralInfoCode(pPacket, nPacketLen, lMsgLen,
					strBuffer, strInfoCode);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case CCID_PC_TO_RDR_XFRBLOCK:
			{				
				strBuffer = _T("PC_to_RDR_XfrBlock");

				bRetVal = GenerateGeneralInfoCode(pPacket, nPacketLen, lMsgLen,
					strBuffer, strInfoCode);

				if(!bRetVal)
				{
					break;
				}

				index+=6;

				// bBWI
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bBWI"), pPacket[index++]);

				// wLevelParameter
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("wLevelParameter"), 
					(USHORT)*(PUSHORT(&pPacket[index])));
				index+=2;

				// Message Data

				if((nPacketLen - CCID_MSG_HEADER_LEN) < lMsgLen)
				{
					lMsgLen = nPacketLen - CCID_MSG_HEADER_LEN;
				}
				
				strBuffer.Empty();

				for(ULONG i = 0; i < lMsgLen; i++)
				{
					strTemp.Format("0x%X ", pPacket[index+i]);
					strBuffer = strBuffer + strTemp;
				}
				
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("abData"),
					strBuffer);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case CCID_PC_TO_RDR_GETPARAMETERS:
			{
				strBuffer = _T("PC_to_RDR_GetParameters");

				bRetVal = GenerateGeneralInfoCode(pPacket, nPacketLen, lMsgLen, 
					strBuffer, strInfoCode);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case CCID_PC_TO_RDR_RESETPARAMETERS:
			{
				strBuffer = _T("PC_to_RDR_ResetParameters");

				bRetVal = GenerateGeneralInfoCode(pPacket, nPacketLen, lMsgLen, 
					strBuffer, strInfoCode);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case CCID_PC_TO_RDR_SETPARAMETERS:
			{
				BYTE bProtocolNum = 0, bClockStop = 0;
				
				strBuffer = _T("PC_to_RDR_SetParameters");

				bRetVal = GenerateGeneralInfoCode(pPacket, nPacketLen, lMsgLen, 
					strBuffer, strInfoCode);

				if(!bRetVal)
				{
					break;
				}

				index+=6;

				// bProtocolNum

				bProtocolNum = pPacket[index++];
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bProtocolNum"), bProtocolNum);

				// 9th and 10th bytes are reserved for future use
				index+=2;

				if(bProtocolNum == 0)
				{
					if((nPacketLen - CCID_MSG_HEADER_LEN) < 0x05)
					{	
						break;
					}
				
					// bmFindexDindex
					m_infoGen.GenerateTableEntry(strInfoCode, 
						_T("bmFindexDindex"), pPacket[index++]);

					// bmTCCKST0
					m_infoGen.GenerateTableEntry(strInfoCode, 
						_T("bmTCCKST0"), pPacket[index++]);

					// bGuardTimeT0
					m_infoGen.GenerateTableEntry(strInfoCode, 
						_T("bGuardTimeT0"), pPacket[index++]);

					// bWaitingIntegerT0
					m_infoGen.GenerateTableEntry(strInfoCode, 
						_T("bWaitingIntegerT0"), pPacket[index++]);

					// bClockStop
					bClockStop = pPacket[index++];
					
					switch(bClockStop)
					{
					case 0x00:
						strBuffer.Format(_T("0x00 (Stopping the Clock is not allowed)"));
						break;

					case 0x01:
						strBuffer.Format(_T("0x01 (Stop with Clock signal Low)"));
						break;

					case 0x02:
						strBuffer.Format(_T("0x02 (Stop with Clock signal High)"));
						break;

					case 0x03:
						strBuffer.Format(_T("0x03 (Stop with Clock either High or Low)"));
						break;
						
					default:
						strBuffer.Format("0x%X (Unknown Value)", bClockStop);
						break;
					}

					m_infoGen.GenerateTableEntry(strInfoCode, 
						_T("bClockStop"), strBuffer);
				}
				else if(bProtocolNum == 1)
				{
					if((nPacketLen - CCID_MSG_HEADER_LEN) < 0x07)
					{
						break;
					}

					// bmFindexDindex
					m_infoGen.GenerateTableEntry(strInfoCode, 
						_T("bmFindexDindex"), pPacket[index++]);

					// bmTCCKST1
					m_infoGen.GenerateTableEntry(strInfoCode, 
						_T("bmTCCKST1"), pPacket[index++]);

					// bGuardTimeT1
					m_infoGen.GenerateTableEntry(strInfoCode, 
						_T("bGuardTimeT1"), pPacket[index++]);

					// bmWaitingIntegersT1
					m_infoGen.GenerateTableEntry(strInfoCode, 
						_T("bmWaitingIntegersT1"), pPacket[index++]);

					// bClockStop
					bClockStop = pPacket[index++];
					
					switch(bClockStop)
					{
					case 0x00:
						strBuffer.Format(_T("0x00 (Stopping the Clock is not allowed)"));
						break;

					case 0x01:
						strBuffer.Format(_T("0x01 (Stop with Clock signal Low)"));
						break;

					case 0x02:
						strBuffer.Format(_T("0x02 (Stop with Clock signal High)"));
						break;

					case 0x03:
						strBuffer.Format(_T("0x03 (Stop with Clock either High or Low)"));
						break;
						
					default:
						strBuffer.Format("0x%X (Unknown Value)", bClockStop);
						break;
					}
					
					m_infoGen.GenerateTableEntry(strInfoCode, 
						_T("bClockStop"), strBuffer);

					// bIFSC
					m_infoGen.GenerateTableEntry(strInfoCode, 
						_T("bIFSC"), pPacket[index++]);	

					// bNadValue
					m_infoGen.GenerateTableEntry(strInfoCode, 
						_T("bNadValue"), pPacket[index++]);	
				}
				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case CCID_PC_TO_RDR_ESCAPE:
			{
				strBuffer = _T("PC_to_RDR_Escape");	

				bRetVal = GenerateGeneralInfoCode(pPacket, nPacketLen, lMsgLen, 
					strBuffer, strInfoCode);

				if(!bRetVal)
				{
					break;
				}

				index += 6;

				// 3 bytes Reserved for future us
				index += 3;

				// Message Data

				if((nPacketLen - CCID_MSG_HEADER_LEN) < lMsgLen)
				{
					lMsgLen = nPacketLen - CCID_MSG_HEADER_LEN;
				}
				
				strBuffer.Empty();

				for(ULONG i = 0; i < lMsgLen; i++)
				{
					strTemp.Format("0x%X ", pPacket[index+i]);
					strBuffer = strBuffer + strTemp;
				}
				
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("abData"),
					strBuffer);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case CCID_PC_TO_RDR_ICCCLOCK:
			{
				strBuffer = _T("PC_to_RDR_IccClock");
							
				bRetVal = GenerateGeneralInfoCode(pPacket, nPacketLen, lMsgLen, 
					strBuffer, strInfoCode);

				if(!bRetVal)
				{
					break;
				}

				index+=6;

				// bClockCommand
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bClockCommand"), pPacket[index++]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case CCID_PC_TO_RDR_T0APDU:
			{
				strBuffer = _T("PC_to_RDR_T0APDU");	

				bRetVal = GenerateGeneralInfoCode(pPacket, nPacketLen, lMsgLen,
					strBuffer, strInfoCode);

				if(!bRetVal)
				{
					break;
				}

				index+=6;

				// bmChanges
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bmChanges"), pPacket[index++]);

				// bClassGetResponse
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bClassGetResponse"), pPacket[index++]);

				// bClassEnvelope
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bClassEnvelope"), pPacket[index++]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case CCID_PC_TO_RDR_SECURE:
			{
				USHORT wLevelParameter = 0;
				BYTE bPINOperation = 0;
				CString strTemp;
				
				strBuffer = _T("PC_to_RDR_Secure");		

				bRetVal = GenerateGeneralInfoCode(pPacket, nPacketLen, lMsgLen, 
					strBuffer, strInfoCode);

				if(!bRetVal)
				{
					break;
				}

				index += 6;

				// bBWI
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bBWI"), pPacket[index++]);

				// wLevelParameter

				wLevelParameter = (USHORT)*(PUSHORT(&pPacket[index]));
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("wLevelParameter"), 
					wLevelParameter);
				index+=2;

				// Message Data

				if((nPacketLen - CCID_MSG_HEADER_LEN) < lMsgLen)
				{
					lMsgLen = nPacketLen - CCID_MSG_HEADER_LEN;
				}
				
				strBuffer.Empty();

				if(wLevelParameter == 0 || wLevelParameter == 1)
				{
					// bPINOperation

					bPINOperation = pPacket[index++];

					switch(bPINOperation)
					{
					case 0x00:
						strBuffer.Format(_T("0x00 (PIN Verification)"));
						break;

					case 0x01:
						strBuffer.Format(_T("0x01 (PIN Modification)"));
						break;

					case 0x02:
						strBuffer.Format(_T("0x02 (Transfer PIN from secure CCID buffer)"));
						break;

					case 0x03:
						strBuffer.Format(_T("0x03 (Wait ICC response)"));
						break;

					case 0x04:
						strBuffer.Format(_T("0x04 (Cancel PIN function)"));
						break;

					case 0x05:
						strBuffer.Format(_T("0x05 (Re-send last I-Block)"));
						break;

					case 0x06:
						strBuffer.Format(_T("0x06 (Send next part of APDU)"));
						break;

					default:
						strBuffer.Format("0x%X (Invalid Value)", bPINOperation);
						break;
					}

					m_infoGen.GenerateTableEntry(strInfoCode, 
						_T("bPINOperation"), strBuffer);
		
					if(bPINOperation == 0 || bPINOperation == 1)
					{
						DecodePINDataStructure(pPacket, nPacketLen, index, 
							bPINOperation, strInfoCode);						
					}
					else
					{
						strBuffer.Empty();

						for(ULONG i = 0; i < lMsgLen-1; i++)
						{
							strTemp.Format("0x%X ", pPacket[index+i]);
							strBuffer = strBuffer + strTemp;
						}

						m_infoGen.GenerateTableEntry(strInfoCode,
						_T("abData"),
						strBuffer);
					}
				}
				else
				{
					strBuffer.Empty();

					for(ULONG i = 0; i < lMsgLen; i++)
					{
						strTemp.Format("0x%X ", pPacket[index+i]);
						strBuffer = strBuffer + strTemp;
					}

					m_infoGen.GenerateTableEntry(strInfoCode,
					_T("abData"),
					strBuffer);
				}

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case CCID_PC_TO_RDR_MECHANICAL:
			{
				BYTE bFunction = 0;

				strBuffer = _T("PC_to_RDR_Mechanical");

				bRetVal = GenerateGeneralInfoCode(pPacket, nPacketLen, lMsgLen, 
					strBuffer, strInfoCode);

				if(!bRetVal)
				{
					break;
				}

				index += 6;

				// bFunction
				bFunction = pPacket[index++];

				switch(bFunction)
				{
				case 0x01:
					strBuffer.Format(_T("0x01 (Accept Card)"));
					break;

				case 0x02:
					strBuffer.Format(_T("0x02 (Eject Card)"));
					break;

				case 0x03:
					strBuffer.Format(_T("0x03 (Capture Card)"));
					break;

				case 0x04:
					strBuffer.Format(_T("0x04 (Lock Card)"));
					break;

				case 0x05:
					strBuffer.Format(_T("0x05 (Unlock Card)"));
					break;

				default:
					strBuffer.Format("0x%X (Invalid Value)", bFunction);
					break;
				}

				m_infoGen.GenerateTableEntry(strInfoCode, 
						_T("bFunction"), strBuffer);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case CCID_PC_TO_RDR_ABORT:
			{
				strBuffer = _T("PC_to_RDR_Abort");

				bRetVal = GenerateGeneralInfoCode(pPacket, nPacketLen, lMsgLen, 
					strBuffer, strInfoCode);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case CCID_PC_TO_RDR_SETDATARATEANDCLOCKFREQUENCY:
			{
				strBuffer = _T("PC_to_RDR_SetDataRateAndClockFrequency");

				bRetVal = GenerateGeneralInfoCode(pPacket, nPacketLen, lMsgLen, 
					strBuffer, strInfoCode);

				if(!bRetVal)
				{
					break;
				}

				index += 6;

				// 3 bytes are reserved for future use
				index += 3;

				if((nPacketLen - CCID_MSG_HEADER_LEN) < 8)
				{
					break;
				}

				// dwClockFrequency
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("dwClockFrequency"), 
					(ULONG)*(PULONG(&pPacket[index])));
				index+=4;

				// dwDataRate
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("dwDataRate"), 
					(ULONG)*(PULONG(&pPacket[index])));
				index+=4;

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		// Responses			

		case CCID_RDR_TO_PC_DATABLOCK:
			{
				BYTE bStatus, bError;

				// Response for PC_to_RDR_IccPowerOn, PC_to_RDR_XfrBlock,
				// PC_to_RDR_Secure

				strBuffer = _T("RDR_to_PC_DataBlock");			

				bRetVal = GenerateGeneralInfoCode(pPacket, nPacketLen, lMsgLen, 
					strBuffer, strInfoCode);

				if(!bRetVal)
				{
					break;
				}

				index += 6;

				// bStatus				

				bStatus = pPacket[index++];
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bStatus"), bStatus);

				DecodeSlotStatusReg(bStatus, strInfoCode);
					
				// bError

				bError = pPacket[index++];
				strBuffer.Format("No Error");
				
				if(((bStatus & 0xC0) >> 6) == 1)
				{
					GetSlotErrorText(bError, strBuffer);
				}

				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bError"), strBuffer);

				// bChainParameter
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bChainParameter"), pPacket[index++]);

				if(lMsgLen > (nPacketLen - CCID_MSG_HEADER_LEN))
				{
					lMsgLen = nPacketLen - CCID_MSG_HEADER_LEN;
				}

				// abData
				if(lMsgLen >0)
				{
					strBuffer.Empty();
					for(ULONG i = 0; i < lMsgLen; i++)
					{
						strTemp.Format("0x%X ", pPacket[index+i]);
						strBuffer = strBuffer + strTemp;
					}

					m_infoGen.GenerateTableEntry(strInfoCode,
					_T("abData"),
					strBuffer);
				}			

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case CCID_RDR_TO_PC_SLOTSTATUS:
			{
				// Response for PC_to_RDR_IccPowerOff, PC_to_RDR_GetSlotStatus, 
				// PC_to_RDR_IccClock, PC_to_RDR_T0APDU, PC_to_RDR_Mechanical, 
				// PC_to_RDR_Abort and Class specific ABORT request

				strBuffer = _T("RDR_to_PC_SlotStatus");			

				bRetVal = GenerateGeneralInfoCode(pPacket, nPacketLen, lMsgLen, 
					strBuffer, strInfoCode);

				if(!bRetVal)
				{
					break;
				}

				index += 6;

				// bStatus	

				bStatus = pPacket[index++];
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bStatus"), bStatus);

				DecodeSlotStatusReg(bStatus, strInfoCode);
					
				// bError

				bError = pPacket[index++];
				strBuffer.Format("No Error");
				
				if(((bStatus & 0xC0) >> 6) == 1)
				{
					GetSlotErrorText(bError, strBuffer);
				}
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bError"), strBuffer);

				// bClockStatus

				switch(pPacket[index++])
				{
				case 0x00:
					strBuffer.Format("0x00 (Clock running)");
					break;

				case 0x01:
					strBuffer.Format("0x01 (Clock stopped in state L)");
					break;

				case 0x02:
					strBuffer.Format("0x02 (Clock stopped in state H)");
					break;

				case 0x03:
					strBuffer.Format("0x03 (Clock stopped in an unknown state)");
					break;

				default:
					strBuffer.Format("0x%X (Reserved)", pPacket[index-1]);
					break;
				}

				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bClockStatus"), strBuffer);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case CCID_RDR_TO_PC_PARAMETERS:
			{				
				BYTE bProtocolNum, bClockStop;

				// Response for PC_to_RDR_GetParameters, PC_to_RDR_ResetParameters,
				// PC_to_RDR_SetParameters

				strBuffer = _T("RDR_to_PC_Parameters");	

				bRetVal = GenerateGeneralInfoCode(pPacket, nPacketLen, lMsgLen,
					strBuffer, strInfoCode);
				
				index += 6;

				if(!bRetVal)
				{
					break;
				}

				// bStatus	

				bStatus = pPacket[index++];
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bStatus"), bStatus);

				DecodeSlotStatusReg(bStatus, strInfoCode);
					
				// bError

				bError = pPacket[index++];
				strBuffer.Format("No Error");
				
				if(((bStatus & 0xC0) >> 6) == 1)
				{
					GetSlotErrorText(bError, strBuffer);
				}
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bError"), strBuffer);

				// bProtocolNum

				bProtocolNum = pPacket[index++];
				switch(bProtocolNum)
				{
				case 0x00:
					strBuffer.Format("0x00 (Structure for protocol T=0)");
					break;

				case 0x01:
					strBuffer.Format("0x01 (Structure for protocol T=1)");
					break;

				case 0x80:
					strBuffer.Format("0x80 (Structure for 2-wire protocol)");
					break;

				case 0x81:
					strBuffer.Format("0x81 (Structure for 3-wire protocol)");
					break;

				case 0x82:
					strBuffer.Format("0x82 (Structure for I2C protocol)");
					break;
			
				default:
					strBuffer.Format("0x%X (Unknown protocol)", bProtocolNum);
					break;
				}		

				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bProtocolNum"), strBuffer);
			
				if(bProtocolNum == 0)
				{
					if((nPacketLen - index) < 0x05)
					{
						break;
					}

					// bmFindexDindex								
					m_infoGen.GenerateTableEntry(strInfoCode, 
						_T("bmFindexDindex"), pPacket[index++]);

					// bmTCCKST0							
					m_infoGen.GenerateTableEntry(strInfoCode, 
						_T("bmTCCKST0"), pPacket[index++]);

					// bGuardTimeT0							
					m_infoGen.GenerateTableEntry(strInfoCode, 
						_T("bGuardTimeT0"), pPacket[index++]);

					// bWaitingIntegerT0							
					m_infoGen.GenerateTableEntry(strInfoCode, 
						_T("bWaitingIntegerT0"), pPacket[index++]);

					// bClockStop

					bClockStop = pPacket[index++];
					switch(bClockStop)
					{
					case 0x00:
						strBuffer.Format("0x00 (Stopping the Clock is not allowed)");
						break;

					case 0x01:
						strBuffer.Format("0x01 (Stop with Clock signal Low)");
						break;

					case 0x02:
						strBuffer.Format("0x02 (Stop with Clock signal High)");
						break;

					case 0x03:
						strBuffer.Format("0x03 (Stop with Clock either High or Low)");
						break;

					default:
						strBuffer.Format("0x%X (Unknown value)", bClockStop);
						break;
					}

					m_infoGen.GenerateTableEntry(strInfoCode, 
						_T("bClockStop"), strBuffer);
				}
				else if(bProtocolNum == 1)
				{
					if((nPacketLen - index) < 0x07)
					{
						break;
					}

					// bmFindexDindex								
					m_infoGen.GenerateTableEntry(strInfoCode, 
						_T("bmFindexDindex"), pPacket[index++]);

					// bmTCCKST1							
					m_infoGen.GenerateTableEntry(strInfoCode, 
						_T("bmTCCKST1"), pPacket[index++]);

					// bGuardTimeT1							
					m_infoGen.GenerateTableEntry(strInfoCode, 
						_T("bGuardTimeT1"), pPacket[index++]);

					// bmWaitingIntegersT1							
					m_infoGen.GenerateTableEntry(strInfoCode, 
						_T("bmWaitingIntegersT1"), pPacket[index++]);

					// bClockStop

					bClockStop = pPacket[index++];

					switch(bClockStop)
					{
					case 0x00:
						strBuffer.Format("0x00 (Stopping the Clock is not allowed)");
						break;

					case 0x01:
						strBuffer.Format("0x01 (Stop with Clock signal Low)");
						break;

					case 0x02:
						strBuffer.Format("0x02 (Stop with Clock signal High)");
						break;

					case 0x03:
						strBuffer.Format("0x03 (Stop with Clock either High or Low)");
						break;

					default:
						strBuffer.Format("0x%X (Unknown value)", bClockStop);
						break;
					}

					m_infoGen.GenerateTableEntry(strInfoCode, 
						_T("bClockStop"), strBuffer);

					// bIFSC												
					m_infoGen.GenerateTableEntry(strInfoCode, 
						_T("bIFSC"), pPacket[index++]);

					// bNadValue												
					m_infoGen.GenerateTableEntry(strInfoCode, 
						_T("bNadValue"), pPacket[index++]);
				}

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case CCID_RDR_TO_PC_ESCAPE:
			{
				// Response for PC_to_RDR_Escape

				strBuffer = _T("RDR_to_PC_Escape");	

				bRetVal = GenerateGeneralInfoCode(pPacket, nPacketLen, lMsgLen, strBuffer,  
								strInfoCode);

				if(!bRetVal)
				{
					break;
				}

				index+=6;

				// bStatus				

				bStatus = pPacket[index++];
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bStatus"), bStatus);

				DecodeSlotStatusReg(bStatus, strInfoCode);
					
				// bError

				bError = pPacket[index++];
				strBuffer.Format("No Error");
				
				if(((bStatus & 0xC0) >> 6) == 1)
				{
					GetSlotErrorText(bError, strBuffer);
				}
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bError"), strBuffer);

				// One byte reserved for future use
				index++;

				if(lMsgLen > (nPacketLen - CCID_MSG_HEADER_LEN))
				{
					lMsgLen = nPacketLen - CCID_MSG_HEADER_LEN;
				}

				strBuffer.Empty();
	
				// abData

				for(ULONG i = 0; i < lMsgLen; i++)
				{
					strTemp.Format("0x%X ", pPacket[index+i]);
					strBuffer = strBuffer + strTemp;
				}

				m_infoGen.GenerateTableEntry(strInfoCode,
				_T("abData"),
				strBuffer);				

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case CCID_RDR_TO_PC_DATARATEANDCLOCKFREQUENCY:
			{
				ULONG lTemp;

				// Response for PC_to_RDR_SetDataRateAndClockFrequency

				strBuffer = _T("RDR_to_PC_DataRateAndClockFrequency");			

				bRetVal = GenerateGeneralInfoCode(pPacket, nPacketLen, lMsgLen, 
					strBuffer, strInfoCode);

				if(!bRetVal)
				{
					break;
				}

				index += 6;

				// bStatus				

				bStatus = pPacket[index++];
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bStatus"), bStatus);

				DecodeSlotStatusReg(bStatus, strInfoCode);
					
				// bError

				bError = pPacket[index++];
				strBuffer.Format("No Error");
				
				if(((bStatus & 0xC0) >> 6) == 1)
				{
					GetSlotErrorText(bError, strBuffer);
				}
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bError"), strBuffer);

				// One byte reserved for Future Use
				index++;

				// dwClockFrequency

				lTemp = (ULONG)*(PULONG(&pPacket[index]));
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("dwClockFrequency"), lTemp);
				index+=4;

				// dwDataRate

				lTemp = (ULONG)*(PULONG(&pPacket[index]));
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("dwDataRate"), lTemp);
				index+=4;

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case RDR_TO_PC_NOTIFYSLOTCHANGE:
			{
				if(nPacketLen < 2)
				{
					bRetVal = FALSE;
					break;
				}
				
				strBuffer.Format("RDR_TO_PC_NotifySlotChange");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);

				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// bmSlotICCState
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bmSlotICCState"), pPacket[index++]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case RDR_TO_PC_HARDWAREERROR:
			{
				if(nPacketLen < 4)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer.Format("RDR_TO_PC_HardwareError");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);

				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// bSlot
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bSlot"), pPacket[index++]);

				// bSeq
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bSeq"), pPacket[index++]);

				// bHardwareErrorCode
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bHardwareErrorCode"), pPacket[index++]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		default:
			bRetVal = FALSE;
			break;
		}

	}while(FALSE);

	return bRetVal;
}

/*
DESCRIPTION:

  Generate general fields Info Code for Bulk/Interrupt Packets

ARGUMENTS:

  [IN] pPacket		- Packet buffer

  [IN] nPacketLen	- Packet length

  [IN][OUT] lMsgLen	- Length of data packet

  [IN] strMsg		- Message Type

  [OUT] strInfoCode	- Info code buffer

RETURN:

  BOOL
*/
BOOL CCCIDInfoGen::GenerateGeneralInfoCode(PUCHAR pPacket, ULONG nPacketLen, ULONG& lMsgLen, CString strMsg,  
								CString& strInfoCode)
{
	int index = 1;
	BOOL bRetVal = TRUE;

	do
	{
		if(nPacketLen < CCID_MSG_HEADER_LEN)
		{
			bRetVal = FALSE;
			break;
		}

		m_infoGen.GenerateHeaderCode(strInfoCode, strMsg);

		m_infoGen.GenerateTableProlog(strInfoCode, 
			_T("Parameter"), _T("Value"));

		// dwLength
		lMsgLen = (ULONG)*(PULONG(&pPacket[index]));
		m_infoGen.GenerateTableEntry(strInfoCode, 
			_T("dwLength"), 
			lMsgLen);
		index+=4;

		// bSlot
		m_infoGen.GenerateTableEntry(strInfoCode, 
			_T("bSlot"), pPacket[index++]);

		// bSeq
		m_infoGen.GenerateTableEntry(strInfoCode, 
			_T("bSeq"), pPacket[index++]);
		
	}
	while(FALSE);

	return bRetVal;
}

/*
DESCRIPTION:

  Decodes PIN Modification/Verification Data structure

ARGUMENTS:

  [IN] pPacket				-	Packet buffer

  [IN] nPacketLen			-	Packet length

  [IN][OUT]index			-	Current index of the packet

  [IN] bPINOperation		-	Indicates whether the Data structure
								is verification or Modification

  [OUT] strInfoCode			-	Info code buffer

RETURN:

  VOID
*/
VOID CCCIDInfoGen::DecodePINDataStructure(PUCHAR pPacket, ULONG nPacketLen, 
										  ULONG& index, BOOL bPINOperation, 
										  CString& strInfoCode)
{
	CString strBuffer, strTemp;
	BYTE bTemp, bNumberMessage;
	USHORT usTemp;

	if(bPINOperation == 0)
	{
		m_infoGen.GenerateTableSeperator(strInfoCode, 
			_T("PIN Verification Data Structure"));
	}
	else
	{		
		m_infoGen.GenerateTableSeperator(strInfoCode, 
			_T("PIN Modification Data Structure"));
	}

	// bTimeOut
	m_infoGen.GenerateTableEntry(strInfoCode, 
		_T("bTimeOut"), pPacket[index++]);

	// bmFormatString
	bTemp = pPacket[index++];
	m_infoGen.GenerateTableEntry(strInfoCode, 
		_T("bmFormatString"), bTemp);

	switch((bTemp & 0x3))
	{
	case 0x00:
		strBuffer.Format("binary");
		break;

	case 0x01:
		strBuffer.Format("BCD");
		break;

	case 0x02:
		strBuffer.Format("ASCII");
		break;

	default:
		strBuffer.Format("Unknown value");
		break;
	}
	m_infoGen.GenerateTableEntry(strInfoCode, 
		_T("(PIN format type)"), strBuffer);

	switch(((bTemp & 0x4) >> 2))
	{
	case 0x00:
		strBuffer.Format("Left justify data");
		break;

	case 0x01:
		strBuffer.Format("Right justify data");
		break;
	
	default:
		strBuffer.Format("Unknown value (%X)", bTemp & 0x04);
		break;
	}
	m_infoGen.GenerateTableEntry(strInfoCode, 
		_T("(PIN justification)"), strBuffer);

	m_infoGen.GenerateTableEntry(strInfoCode, 
		_T("(PIN Position)"), ((bTemp & 0x78) >> 3));

	strBuffer = ((bTemp & 0x80) >> 7) ? _T("The system units are bytes") : _T("The system units are bits");
	m_infoGen.GenerateTableEntry(strInfoCode, _T("(Units' type)"), strBuffer);

	// bmPINBlockString
	m_infoGen.GenerateTableEntry(strInfoCode, 
		_T("bmPINBlockString"), pPacket[index++]);

	// bmPINLengthFormat
	bTemp = pPacket[index++];
	m_infoGen.GenerateTableEntry(strInfoCode, 
		_T("bmPINLengthFormat"), bTemp);

	m_infoGen.GenerateTableEntry(strInfoCode, 
		_T("(PIN length position)"), bTemp & 0x0F);

	strBuffer = ((bTemp & 0x10) >> 4) ? _T("The system units are bytes") : _T("The system units are bits");
	m_infoGen.GenerateTableEntry(strInfoCode, 
		_T("(Units’ type)"), strBuffer);

	if(bPINOperation)
	{
		// bInsertionOffsetOld
		m_infoGen.GenerateTableEntry(strInfoCode, 
			_T("bInsertionOffsetOld"), pPacket[index++]);

		// bInsertionOffsetNew
		m_infoGen.GenerateTableEntry(strInfoCode, 
			_T("bInsertionOffsetNew"), pPacket[index++]);
	}

	// wPINMaxExtraDigit

	usTemp = (USHORT)*(PUSHORT(&pPacket[index]));
	m_infoGen.GenerateTableEntry(strInfoCode, 
		_T("wPINMaxExtraDigit"), 
		usTemp);
	index+=2;

	if(bPINOperation)
	{
		// bConfirmPIN
		m_infoGen.GenerateTableEntry(strInfoCode, 
			_T("bConfirmPIN"), pPacket[index++]);
		
		// TODO:
		// bConfirmPIN can be decoded further

		// bEntryValidationCondition
		m_infoGen.GenerateTableEntry(strInfoCode, 
			_T("bEntryValidationCondition"), 
			pPacket[index++]);
	
		// bNumberMessage

		bNumberMessage = pPacket[index++];
		switch(bNumberMessage)
		{
		case 0x00:
			strBuffer.Format(_T("0x00 (No Message)"));
			break;

		case 0x01:
			strBuffer.Format(_T("0x01 (Message which index is indicated in bMsgIndex1)"));
			break;

		case 0x02:
			strBuffer.Format(_T("0x02 (Messages which index are indicated in bMsgIndex1, and bMsgIndex2)"));
			break;

		case 0x03:
			strBuffer.Format(_T("0x03 (Messages which index are indicated in bMsgIndex1,\
				bMsgIndex2, and bMsgIndex3)"));
			break;

		case 0xFF:
			strBuffer.Format(_T("0xFF (Default CCID message(s))"));
			break;

		default:
			strBuffer.Format(_T("0x%X (Unknown value)"), bNumberMessage);
			break;
		}
	}
	else
	{
		// bEntryValidationCondition
		m_infoGen.GenerateTableEntry(strInfoCode, 
			_T("bEntryValidationCondition"), pPacket[index++]);

		// bNumberMessage

		switch(pPacket[index++])
		{
		case 0x00:
			strBuffer.Format(_T("0x00 (No string)"));
			break;

		case 0x01:
			strBuffer.Format(_T("0x01 (Message which index is indicated in bMsgIndex)"));
			break;

		case 0xFF:
			strBuffer.Format(_T("0xFF (Default CCID message)"));
			break;

		default:
			strBuffer.Format(_T("0x%X (Unknown value)"), pPacket[index-1]);
			break;
		}
		m_infoGen.GenerateTableEntry(strInfoCode, 
			_T("bNumberMessage"), 
			strBuffer);
	}
	
	// wLangId

	usTemp = (USHORT)*(PUSHORT(&pPacket[index]));
	index+=2;

	switch(usTemp)
	{
	case 0x0409:
		strBuffer.Format("0x%4X (English - United States)", usTemp);
		break;

	case 0x0407:
		strBuffer.Format("0x%4X (German - Standard)", usTemp);
		break;

	default:
		strBuffer.Format("0x%4X", usTemp);
		break;

	}
	m_infoGen.GenerateTableEntry(strInfoCode,
		_T("wLANGID"),
		strBuffer);

	if(!bPINOperation)
	{
		// bMsgIndex
		m_infoGen.GenerateTableEntry(strInfoCode, 
			_T("bMsgIndex"), pPacket[index++]);
	}
	else
	{
		// bMsgIndex1
		m_infoGen.GenerateTableEntry(strInfoCode, 
			_T("bMsgIndex1"), pPacket[index++]);

		if(bNumberMessage != NULL)
		{
			// bMsgIndex2
			m_infoGen.GenerateTableEntry(strInfoCode, 
				_T("bMsgIndex2"), pPacket[index++]);
		}

		if(bNumberMessage == 3)
		{
			// bMsgIndex3
			m_infoGen.GenerateTableEntry(strInfoCode, 
				_T("bMsgIndex3"), pPacket[index++]);
		}
	}

	// bTeoPrologue
	m_infoGen.GenerateTableEntry(strInfoCode, 
				_T("bTeoPrologue"), 
				(pPacket[index]|| (pPacket[index + 1] << 8) || (pPacket[index+2] << 16)));
	index+=3;

	// abPINApdu
	while(index < nPacketLen)
	{
		strTemp.Format("0x%X ", pPacket[index++]);
		strBuffer = strBuffer + strTemp;
	}

	m_infoGen.GenerateTableEntry(strInfoCode,
	_T("abPINApdu"),
	strBuffer);	
}

/*
DESCRIPTION:

  Decodes Slot status register 

ARGUMENTS:

  [IN] bStatus				-	status code

  [OUT] strInfoCode			-	Info code buffer

RETURN:

  VOID
*/
VOID CCCIDInfoGen::DecodeSlotStatusReg(BYTE bStatus, CString& strInfoCode)
{
	CString strBuffer;

	// (bmICCStatus)

	switch(bStatus & 0x03)
	{
	case 0:
		strBuffer.Format("An ICC is present and active (power is on and stable RST is inactive)");
		break;

	case 1:
		strBuffer.Format("An ICC is present and inactive (not activated or shut down by hardware error)");
		break;

	case 2:
		strBuffer.Format("No ICC is present");
		break;
	
	default:
		strBuffer.Format("0x%X (Unknown value)", (bStatus & 0x03));
		break;
	}
		
	m_infoGen.GenerateTableEntry(strInfoCode, 
		_T("(bmICCStatus)"), strBuffer);

	// (bmCommandStatus)
	switch((bStatus & 0xC0) >> 6)
	{
	case 0:
		strBuffer.Format("Processed without error");
		break;

	case 1:
		strBuffer.Format("Failed (error code provided by the error register)");
		break;

	case 2:
		strBuffer.Format("Time Extension is requested");
		break;
	
	default:
		strBuffer.Format("0x%X (Unknown value)", (bStatus & 0xC0) >> 6);
		break;
	}

	m_infoGen.GenerateTableEntry(strInfoCode, 
		_T("(bmCommandStatus)"), strBuffer);
}

/*
DESCRIPTION:

  Decodes Slot Error register 

ARGUMENTS:

  [IN] bError				-	Error code

  [OUT] strErrorText		-	Error Text

RETURN:

  VOID
*/
VOID CCCIDInfoGen::GetSlotErrorText(BYTE bError, CString& strErrorText)
{
	switch(bError)
	{
	case 0:
		strErrorText.Format("Command not supported");
		break;

	case 0xFF:
		strErrorText.Format("CMD_ABORTED(Host aborted the current activity)");
		break;
	
	case 0xFE:
		strErrorText.Format("ICC_MUTE(CCID timed out while talking to the ICC)");
		break;
	
	case 0xFD:
		strErrorText.Format("XFR_PARITY_ERROR(Parity error while talking to the ICC)");
		break;
	
	case 0xFC:
		strErrorText.Format("XFR_OVERRUN(Overrun error while talking to the ICC)");
		break;
	
	case 0xFB:
		strErrorText.Format("HW_ERROR(An all inclusive hardware error occurred)");
		break;
	
	case 0xF8:
		strErrorText.Format("BAD_ATR_TS");
		break;
	
	case 0xF7:
		strErrorText.Format("BAD_ATR_TCK");
		break;
	
	case 0xF6:
		strErrorText.Format("ICC_PROTOCOL_NOT_SUPPORTED");
		break;
	
	case 0xF5:
		strErrorText.Format("ICC_CLASS_NOT_SUPPORTED");
		break;
	
	case 0xF4:
		strErrorText.Format("PROCEDURE_BYTE_CONFLICT");
		break;
	
	case 0xF3:
		strErrorText.Format("DEACTIVATED_PROTOCOL");
		break;
	
	case 0xF2:
		strErrorText.Format("BUSY_WITH_AUTO_SEQUENCE(Automatic Sequence Ongoing)");
		break;
	
	case 0xF0:
		strErrorText.Format("PIN_TIMEOUT");
		break;
	
	case 0xEF:
		strErrorText.Format("PIN_CANCELLED");
		break;
	
	case 0xE0:
		strErrorText.Format("CMD_SLOT_BUSY(A second command was sent to a slot which was already processing	a command");
		break;

	default:
		strErrorText.Format("Unknown value");
		break;
	}

	if(bError <= 0xC0 && bError >= 0x81)
	{
		strErrorText.Format("User defined errorCode 0x%X", bError);
	}
	else if(bError <= 0x7F && bError >= 0x01)
	{
		strErrorText.Format("Index of not supported / incorrect message parameter 0x%X", bError);
	}
}

/*
DESCRIPTION:

  Generate CCID Command/Response Text

ARGUMENTS:

  [IN] byRequest	- Request type

  [OUT] strReqText	- Request Text

RETURN:

  BOOL
*/
BOOL CCCIDInfoGen::GetCCIDCommandText(UCHAR byRequest, CString& strReqText)
{
	BOOL bRetVal = TRUE;

	do
	{
		// Decode CCID Message/Response Type

		switch(byRequest)
		{
		// Bulk OUT Commands

		case CCID_PC_TO_RDR_ICCPOWERON:
			strReqText = _T("PC_to_RDR_IccPowerOn");
			break;

		case CCID_PC_TO_RDR_ICCPOWEROFF:
			strReqText = _T("PC_to_RDR_IccPowerOff");
			break;

		case CCID_PC_TO_RDR_GETSLOTSTATUS:
			strReqText = _T("PC_to_RDR_GetSlotStatus");
			break;

		case CCID_PC_TO_RDR_XFRBLOCK:
			strReqText = _T("PC_to_RDR_XfrBlock");
			break;

		case CCID_PC_TO_RDR_GETPARAMETERS:
			strReqText = _T("PC_to_RDR_GetParameters");
			break;

		case CCID_PC_TO_RDR_RESETPARAMETERS:
			strReqText = _T("PC_to_RDR_ResetParameters");
			break;

		case CCID_PC_TO_RDR_SETPARAMETERS:
			strReqText = _T("PC_to_RDR_SetParameters");
			break;

		case CCID_PC_TO_RDR_ESCAPE:
			strReqText = _T("PC_to_RDR_Escape");
			break;
			
		case CCID_PC_TO_RDR_ICCCLOCK:
			strReqText = _T("PC_to_RDR_IccClock");
			break;

		case CCID_PC_TO_RDR_T0APDU:
			strReqText = _T("PC_to_RDR_T0APDU");
			break;

		case CCID_PC_TO_RDR_SECURE:
			strReqText = _T("PC_to_RDR_Secure");
			break;

		case CCID_PC_TO_RDR_MECHANICAL:
			strReqText = _T("PC_to_RDR_Mechanical");
			break;

		case CCID_PC_TO_RDR_ABORT:
			strReqText = _T("PC_to_RDR_Abort");
			break;

		case CCID_PC_TO_RDR_SETDATARATEANDCLOCKFREQUENCY:
			strReqText = _T("PC_to_RDR_SetDataRateAndClockFrequency");
			break;

		// Bulk IN responses

		case CCID_RDR_TO_PC_DATABLOCK:
			strReqText = _T("RDR_to_PC_DataBlock");
			break;

		case CCID_RDR_TO_PC_SLOTSTATUS:
			strReqText = _T("RDR_to_PC_SlotStatus");
			break;

		case CCID_RDR_TO_PC_PARAMETERS:
			strReqText = _T("RDR_to_PC_Parameters");
			break;

		case CCID_RDR_TO_PC_ESCAPE:
			strReqText = _T("RDR_to_PC_Escape");
			break;

		case CCID_RDR_TO_PC_DATARATEANDCLOCKFREQUENCY:
			strReqText = _T("RDR_to_PC_DataRateAndClockFrequency");
			break;

		// Interrupt In messages

		case RDR_TO_PC_NOTIFYSLOTCHANGE:
			strReqText = _T("RDR_TO_PC_NotifySlotChange");
			break;

		case RDR_TO_PC_HARDWAREERROR:
			strReqText = _T("RDR_TO_PC_HardwareError");
			break;

		default:
			bRetVal = FALSE;
			break;
		}

	}while(FALSE);

	return bRetVal;
}

/*
DESCRIPTION:

  Generate SmartCard Device class Descriptor Info

ARGUMENTS:

  [IN] nStyle			- HTML/TEXT

  [IN] configDesc		- Pointer to PUSB_CONFIGURATION_DESCRIPTOR structure

  [IN] configDescLen	- Length of Configuration descriptor

RETURN:

  BOOL
*/
BOOL CCCIDInfoGen::GenerateCCIDDescriptorInfo(PUSB_CONFIGURATION_DESCRIPTOR configDesc,
											  ULONG configDescLen, 
											  CString &strInfoCode)
{
	ULONG_PTR logDataEndAddr = NULL;
	PUSB_COMMON_DESCRIPTOR commonDesc = NULL;	
	USHORT usIndex = 0;
	ULONG nDataLen = 0, nTemp;
	BOOL bRetVal = FALSE, bParseError = FALSE;
	
	do
	{
		if(!configDesc || !configDescLen)
		{
			break;
		}

		m_infoGen.GenerateTableProlog(strInfoCode, 
							_T("Parameter"), _T("Value"));
		m_infoGen.GenerateTableSeperator(strInfoCode, 
							_T("Smart Card Device Class Descriptor"));

		// Get device class info from the configuration descriptor

		commonDesc = (PUSB_COMMON_DESCRIPTOR)configDesc;
		logDataEndAddr = (ULONG_PTR)commonDesc + configDescLen;
		nDataLen = configDescLen;

		// Iterate through the interface descriptors 

		while(
			(((ULONG_PTR)commonDesc + sizeof(USB_COMMON_DESCRIPTOR)) < logDataEndAddr) &&
			(((ULONG_PTR)commonDesc + commonDesc->bLength) <= logDataEndAddr)
			)		
		{
			switch(commonDesc->bDescriptorType)
			{
			case CS_CCID:
				{					
					CString strBuffer, strTemp;
					PUCHAR pData = (PUCHAR)commonDesc;
					
					if(nDataLen < 0x36)
					{
						bParseError = TRUE;
						break;
					}
						
					// bLength
					m_infoGen.GenerateTableEntry(strInfoCode, 
						_T("bLength"),
						pData[usIndex++]); 

					// bDescriptorType

					switch(pData[usIndex++])
					{						
					case CS_CCID:
						strBuffer = "0x21 (SmartCard Device Class Descriptor)";
						break;

					default:
						strBuffer.Format("0x%X (Reserved/Undefined)", 
							pData[usIndex-1]);
						break;						
					}

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("bDescriptorType"), strBuffer);

					// bcdCCID
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("bcdCCID"), *((PUSHORT)(&pData[usIndex]))); 
					usIndex+=2;

					// bMaxSlotIndex
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("bMaxSlotIndex"), pData[usIndex++]); 	

					// bVoltageSupport
					m_infoGen.GenerateTableEntry(strInfoCode, 
						_T("bVoltageSupport"), pData[usIndex++]); 	

					// dwProtocols
					nTemp = (ULONG)*(PULONG(&pData[usIndex]));
					m_infoGen.GenerateTableEntry(strInfoCode, 
						_T("dwProtocols"), nTemp); 
					usIndex+=4;

					// dwDefaultClock
					nTemp = (ULONG)*(PULONG(&pData[usIndex]));
					m_infoGen.GenerateTableEntry(strInfoCode, 
						_T("dwDefaultClock"), nTemp); 
					usIndex+=4;
					
					// dwMaximumClock
					nTemp = (ULONG)*(PULONG(&pData[usIndex]));
					m_infoGen.GenerateTableEntry(strInfoCode, 
						_T("dwMaximumClock"), nTemp); 
					usIndex+=4;

					// bNumClockSupported
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("bNumClockSupported"), pData[usIndex++]); 	

					// dwDataRate
					nTemp = (ULONG)*(PULONG(&pData[usIndex]));
					m_infoGen.GenerateTableEntry(strInfoCode, 
						_T("dwDataRate"), nTemp); 
					usIndex+=4;

					// dwMaxDataRate
					nTemp = (ULONG)*(PULONG(&pData[usIndex]));
					m_infoGen.GenerateTableEntry(strInfoCode, 
						_T("dwMaxDataRate"), nTemp); 
					usIndex+=4;

					// bNumDataRatesSupported
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("bNumDataRatesSupported"), pData[usIndex++]); 	

					// dwMaxIFSD
					nTemp = (ULONG)*(PULONG(&pData[usIndex]));
					m_infoGen.GenerateTableEntry(strInfoCode, 
						_T("dwMaxIFSD"), nTemp); 
					usIndex+=4;

					// dwSynchProtocols
					nTemp = (ULONG)*(PULONG(&pData[usIndex]));
					m_infoGen.GenerateTableEntry(strInfoCode, 
						_T("dwSynchProtocols"), nTemp); 
					usIndex+=4;

					// dwMechanical
					m_infoGen.GenerateTableEntry(strInfoCode, 
						_T("dwMechanical"), (ULONG)*(PULONG(&pData[usIndex]))); 
					usIndex+=4;

					// dwFeatures
					m_infoGen.GenerateTableEntry(strInfoCode, 
						_T("dwFeatures"), (ULONG)*(PULONG(&pData[usIndex]))); 
					usIndex+=4;

					// dwMaxCCIDMessageLength
					nTemp = (ULONG)*(PULONG(&pData[usIndex]));
					m_infoGen.GenerateTableEntry(strInfoCode, 
						_T("dwMaxCCIDMessageLength"),nTemp); 
					usIndex+=4;

					// bClassGetResponse
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("bClassGetResponse"),pData[usIndex++]); 	

					// bClassEnvelope
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("bClassEnvelope"),pData[usIndex++]); 	

					// wLcdLayout
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("wLcdLayout"), *((PUSHORT)(&pData[usIndex]))); 
					usIndex+=2;

					// bPINSupport
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("bPINSupport"),pData[usIndex++]); 	

					// bMaxCCIDBusySlots
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("bMaxCCIDBusySlots"),pData[usIndex++]); 
					
					bRetVal = TRUE;
				}
				break;

			default:
				break;			
			}

			if(bRetVal == TRUE || bParseError == TRUE)
			{
				break;
			}

			if(commonDesc->bLength )
			{
				// Next Descriptor
				nDataLen = nDataLen - commonDesc->bLength;
				commonDesc = \
					(PUSB_COMMON_DESCRIPTOR)((ULONG_PTR)commonDesc + commonDesc->bLength);				
			} 
			else
			{
				// Break out
				break;
			}
		}

		m_infoGen.GenerateTableEpilog(strInfoCode);				

	}while(FALSE);
	
	return bRetVal;
}