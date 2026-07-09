/***************************************************************************
*
* Copyright (C) 2004-2007 SysNucleus
*
* NAME:
*	
*	SICInfoGen.cpp
*
* DESCRIPTION:
*
*	Implementation of the CSICInfoGen Class 
*
*	Decodes Still Image Capture device specific requests
*	
*
* HISTORY: 
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	Nov 9, 2007	-	1.0	-		Sreejith	-	Initial Version
*
****************************************************************************/

#include "stdafx.h"
#include "SICDecoder.h"
#include "SICInfoGen.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

/*
DESCRIPTION:

  Creates and returns CSICInfoGen Instance

ARGUMENTS:

  None

RETURN:

  CSICInfoGen* , Points to created SICInfoGen instance
*/
SICINFOGEN_API CSICInfoGen* CreateDecoderInstance()
{
	return new CSICInfoGen;
}

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CSICInfoGen::CSICInfoGen(): \
	m_bInitialized(FALSE)
{

}

CSICInfoGen::~CSICInfoGen()
{

}

void CSICInfoGen::Release()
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
BOOL CSICInfoGen::Init(UCHAR subClassCode, UCHAR protocolCode)
{
	BOOL bRetVal = FALSE;

	if((subClassCode == 0x01) &&	// Still Image Capture Device
		(protocolCode == 0x01))		// PIMA 1570 Compliant
	{
		bRetVal = m_bInitialized = TRUE;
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
BOOL CSICInfoGen::GetDeviceClassDetails(int nStyle, 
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
BOOL CSICInfoGen::GetRequestText(UCHAR byRequestType, UCHAR byRequest,
								 USHORT wValue, USHORT wIndex,
								 PUCHAR pData, ULONG nDataLen,
								 PCHAR pchReqBuffer, PUSHORT pReqBufferLen)
{
	CString strReqText;
	BOOL bRetVal = TRUE;
	USHORT pimaContainerType, pimaCode; 

	do
	{
		if(!m_bInitialized)
		{
			bRetVal = FALSE;
			break;
		}

		strReqText.Empty();

		if((0 == byRequest) && pData && (nDataLen >= PIMA_CONTAINER_MIN_LEN))
		{
			pimaContainerType = *((PUSHORT)(&pData[4]));
			pimaCode = *((PUSHORT)(&pData[6]));

			// Get PIMA operation Text

			switch(pimaContainerType)
			{
			case PIMA_CTYPE_CMD_BLOCK:
				bRetVal = GetPIMAOperationCode(pimaCode, strReqText);
				break;

			case PIMA_CTYPE_DATA_BLOCK:
				strReqText = _T("Data");
				break;

			case PIMA_CTYPE_RESP_BLOCK:
				{
					bRetVal = GetPIMARespCode(pimaCode, strReqText);

					if(bRetVal)
					{
						strReqText = _T("Status: ") + strReqText;
					}
				}
				break;

			case PIMA_CTYPE_EVENT_BLOCK:
				bRetVal = GetPIMAEventCode(pimaCode, strReqText);
				break;

			default:
				bRetVal = FALSE;
				break;
			}
		}
		else
		{
			switch(byRequest)
			{
			case CANCEL_REQUEST:
				strReqText = _T("CancelRequest");
				break;

			case GET_EXTENDED_EVENT_DATA:
				strReqText = _T("GetExtendedEventData");
				break;

			case DEVICE_RESET_REQUEST:
				strReqText = _T("DeviceResetRequest");
				break;

			case GET_DEVICE_STATUS:
				strReqText = _T("GetDeviceStatus");
				break;

			default:
				bRetVal = FALSE;
				break;
			}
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

	}
	while(FALSE);

	return bRetVal;
}

/*
DESCRIPTION:

  Generate Info Code for SIC data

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
BOOL CSICInfoGen::GetInfoCode(int nStyle, UCHAR byRequestType, UCHAR byRequest, 
							  USHORT wValue, USHORT wIndex, BOOL in,
							  PUCHAR pData, ULONG nDataLen,
							  PCHAR pchInfoBuffer, PUSHORT pInfoBufferLen)
{
	BOOL bRetVal = TRUE;
	CString strInfoCode, strBuffer;

	do
	{
		if(!m_bInitialized)
		{
			bRetVal = FALSE;
			break;
		}

		m_infoGen.m_nStyle = nStyle;

		strInfoCode.Empty();

		if(0 == byRequest)
		{
			// Generate Bulk Only Protocol Info

			bRetVal = GeneratePIMAPacketInfo(pData, nDataLen, strInfoCode);

			break;
		}

		switch(byRequest)
		{
		case CANCEL_REQUEST:
			{
				strBuffer = _T("CANCEL_REQUEST");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);

				if(pData && (nDataLen >= 6))
				{
					m_infoGen.GenerateTableProlog(strInfoCode, 
						_T("Parameter"), _T("Value"));

					// Cancellation Code
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Cancellation Code"), 
						*((PUSHORT)&pData[0]));

					// TransactionID
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("TransactionID"), 
						*((PULONG)&pData[2]));

					m_infoGen.GenerateTableEpilog(strInfoCode);
				}
			}
			break;

		case GET_EXTENDED_EVENT_DATA:
			{
				CString strTemp;
				ULONG numParams, paramOffset, paramSize;

				strBuffer = _T("GET_EXTENDED_EVENT_DATA");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);

				if(in && pData && (nDataLen >= 8))
				{
					m_infoGen.GenerateTableProlog(strInfoCode, 
						_T("Parameter"), _T("Value"));

					// Event Code
					{
						GetPIMAEventCode(*((PUSHORT)&pData[0]), strBuffer);

						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("Event Code"), strBuffer);
					}

					// TransactionID
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("TransactionID"), 
						*((PULONG)&pData[2]));

					// Number of Parameters
					{
						numParams = *((PUSHORT)&pData[6]);

						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("Number of Parameters"), 
							numParams);

						paramOffset = 8;
					}

					for(unsigned int i=0; i < numParams; i++)
					{
						// Check data boundary : for param size

						if((paramOffset + 2) > nDataLen)
						{
							break;
						}

						paramSize = *((PUSHORT)&pData[paramOffset]);
						paramOffset += 2;

						// Check data boundary : for param value

						if((paramOffset + paramSize) > nDataLen)
						{
							break;
						}

						// Generate param value
						{
							strBuffer.Empty();

							for(unsigned int j=0; j < paramSize; j++)
							{
								strTemp.Format("0x%X ", pData[paramOffset + j]);
								strBuffer += strTemp;
							}
						}

						// Parameter Size
						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("Parameter Size"),
							paramSize);

						// Parameter Value
						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("Parameter Value"),
							strBuffer);

						paramOffset += paramSize;
					}

					m_infoGen.GenerateTableEpilog(strInfoCode);
				}
			}
			break;

		case DEVICE_RESET_REQUEST:
			{
				strBuffer = _T("DEVICE_RESET_REQUEST");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
			}
			break;

		case GET_DEVICE_STATUS:
			{
				strBuffer = _T("GET_DEVICE_STATUS");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);

				if(in && pData && (nDataLen >= 4))
				{
					m_infoGen.GenerateTableProlog(strInfoCode, 
						_T("Parameter"), _T("Value"));

					// wLength
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("wLength"), 
						*((PUSHORT)&pData[0]));

					// Code
					{
						GetPIMARespCode(*((PUSHORT)&pData[2]), strBuffer);

						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("Code"), 
							strBuffer);
					}

					m_infoGen.GenerateTableEpilog(strInfoCode);
				}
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

  Generate Info Code for PIMA 1570 Packets

ARGUMENTS:

  [IN] pPacket		- Packet buffer

  [IN] nPacketLen	- Packet length

  [OUT] strInfoCode	- Info code buffer

RETURN:

  BOOL
*/
BOOL CSICInfoGen::GeneratePIMAPacketInfo(PUCHAR pPacket, ULONG nPacketLen, 
								CString& strInfoCode)
{
	BOOL bRetVal = TRUE;
	CString strBuffer, strCode;
	USHORT pimaContainerType, pimaCode; 

	do
	{
		// Check if decoder is initialized

		if(!m_bInitialized || (nPacketLen < PIMA_CONTAINER_MIN_LEN))
		{
			bRetVal = FALSE;
			break;
		}

		strBuffer = _T("PIMA 15740 Payload");
		m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);

		m_infoGen.GenerateTableProlog(strInfoCode, 
			_T("Parameter"), _T("Value"));

		// Container Length
		m_infoGen.GenerateTableEntry(strInfoCode, 
			_T("Container Length"), 
			*((PULONG)(&pPacket[0])));

		pimaContainerType = *((PUSHORT)(&pPacket[4]));
		pimaCode = *((PUSHORT)(&pPacket[6]));

		switch(pimaContainerType)
		{
		case PIMA_CTYPE_UNDEFINED:
			{
				strBuffer = _T("undefined (0x0)");
				strCode.Format("0x%X", pimaCode);
			}
			break;

		case PIMA_CTYPE_CMD_BLOCK:
			{
				strBuffer = _T("Command Block (0x1)");

				GetPIMAOperationCode(pimaCode, strCode);
			}
			break;

		case PIMA_CTYPE_DATA_BLOCK:
			{
				strBuffer = _T("Data Block (0x2)");
				strCode = _T("Refer code of previous operation");
			}
			break;

		case PIMA_CTYPE_RESP_BLOCK:
			{
				strBuffer = _T("Response Block (0x3)");

				GetPIMARespCode(pimaCode, strCode);
			}
			break;

		case PIMA_CTYPE_EVENT_BLOCK:
			{
				strBuffer = _T("Event Block (0x4)");

				GetPIMAEventCode(pimaCode, strCode);
			}
			break;

		default:
			bRetVal = FALSE;
			break;
		}

		if(FALSE == bRetVal)
		{
			break;
		}

		// Container Type
		m_infoGen.GenerateTableEntry(strInfoCode, 
			_T("Container Type"), 
			strBuffer);

		// Code
		m_infoGen.GenerateTableEntry(strInfoCode, 
			_T("Code"), 
			strCode);

		// TransactionID
		m_infoGen.GenerateTableEntry(strInfoCode, 
			_T("TransactionID"), 
			*((PULONG)(&pPacket[8])));

		if((nPacketLen > PIMA_CONTAINER_MIN_LEN) && 
			(pimaContainerType != PIMA_CTYPE_DATA_BLOCK) && 
			(pimaContainerType != PIMA_CTYPE_UNDEFINED))
		{
			m_infoGen.GenerateTableSeperator(strInfoCode, _T("Parameter List"));

			// Decode payload

			switch(pimaContainerType)
			{
			case PIMA_CTYPE_CMD_BLOCK:
				Generate_PIMACmdParams(pimaCode, pPacket, nPacketLen, strInfoCode);
				break;

			case PIMA_CTYPE_RESP_BLOCK:
				Generate_GenericParamList(pPacket, nPacketLen, strInfoCode);
				break;

			case PIMA_CTYPE_EVENT_BLOCK:
				Generate_PIMAEventParams(pimaCode, pPacket, nPacketLen, strInfoCode);
				break;
			}

			m_infoGen.GenerateTableSeperatorEpilog(strInfoCode);
		}
	}
	while(FALSE);

	return bRetVal;
}

/*
DESCRIPTION:

  Generate Info Code for PIMA 1570 Operation Parameters

ARGUMENTS:

  [IN] code			- Operation code

  [IN] pPacket		- Packet buffer

  [IN] nPacketLen	- Packet length

  [OUT] strInfoCode	- Info code buffer

RETURN:

  BOOL
*/
BOOL CSICInfoGen::Generate_PIMACmdParams(USHORT code, PUCHAR pPacket, 
										 ULONG nPacketLen, CString& strInfoCode)
{
	BOOL bRetVal = TRUE;

	switch(code)
	{
	case 0x1002:
		{
			if(nPacketLen >= (PIMA_CONTAINER_MIN_LEN + PIMA_PARAM_LEN))
			{
				m_infoGen.GenerateTableEntry(strInfoCode, _T("SessionID"),
					*((PULONG)&pPacket[PIMA_CONTAINER_MIN_LEN]));
			}
		}
		break;

	case 0x1005:
		{
			if(nPacketLen >= (PIMA_CONTAINER_MIN_LEN + PIMA_PARAM_LEN))
			{
				m_infoGen.GenerateTableEntry(strInfoCode, _T("StorageID"),
					*((PULONG)&pPacket[PIMA_CONTAINER_MIN_LEN]));
			}
		}
		break;

	case 0x1006:
	case 0x1007:
		{
			if(nPacketLen >= (PIMA_CONTAINER_MIN_LEN + 3*PIMA_PARAM_LEN))
			{
				m_infoGen.GenerateTableEntry(strInfoCode, _T("StorageID"),
					*((PULONG)&pPacket[PIMA_CONTAINER_MIN_LEN]));
				
				m_infoGen.GenerateTableEntry(strInfoCode, _T("ObjectFormatCode"),
					*((PULONG)&pPacket[PIMA_CONTAINER_MIN_LEN + PIMA_PARAM_LEN]));

				m_infoGen.GenerateTableEntry(strInfoCode, _T("ObjectHandle"),
					*((PULONG)&pPacket[PIMA_CONTAINER_MIN_LEN + 2*PIMA_PARAM_LEN]));
			}
		}
		break;

	case 0x1008:
	case 0x1009:
	case 0x100A:
		{
			if(nPacketLen >= (PIMA_CONTAINER_MIN_LEN + PIMA_PARAM_LEN))
			{
				m_infoGen.GenerateTableEntry(strInfoCode, _T("ObjectHandle"),
					*((PULONG)&pPacket[PIMA_CONTAINER_MIN_LEN]));
			}
		}
		break;

	case 0x100B:
		{
			if(nPacketLen >= (PIMA_CONTAINER_MIN_LEN + 2*PIMA_PARAM_LEN))
			{
				m_infoGen.GenerateTableEntry(strInfoCode, _T("ObjectHandle"),
					*((PULONG)&pPacket[PIMA_CONTAINER_MIN_LEN]));
				
				m_infoGen.GenerateTableEntry(strInfoCode, _T("ObjectFormatCode"),
					*((PULONG)&pPacket[PIMA_CONTAINER_MIN_LEN + PIMA_PARAM_LEN]));
			}
		}
		break;

	case 0x100C:
		{
			if(nPacketLen >= (PIMA_CONTAINER_MIN_LEN + 2*PIMA_PARAM_LEN))
			{
				m_infoGen.GenerateTableEntry(strInfoCode, _T("Dest StorageID]"),
					*((PULONG)&pPacket[PIMA_CONTAINER_MIN_LEN]));
				
				m_infoGen.GenerateTableEntry(strInfoCode, _T("Parent ObjectHandle"),
					*((PULONG)&pPacket[PIMA_CONTAINER_MIN_LEN + PIMA_PARAM_LEN]));
			}
		}
		break;

	case 0x100E:
		{
			if(nPacketLen >= (PIMA_CONTAINER_MIN_LEN + 2*PIMA_PARAM_LEN))
			{
				m_infoGen.GenerateTableEntry(strInfoCode, _T("StorageID"),
					*((PULONG)&pPacket[PIMA_CONTAINER_MIN_LEN]));
				
				m_infoGen.GenerateTableEntry(strInfoCode, _T("ObjectFormatCode"),
					*((PULONG)&pPacket[PIMA_CONTAINER_MIN_LEN + PIMA_PARAM_LEN]));
			}
		}
		break;

	case 0x100F:
		{
			if(nPacketLen >= (PIMA_CONTAINER_MIN_LEN + 2*PIMA_PARAM_LEN))
			{
				m_infoGen.GenerateTableEntry(strInfoCode, _T("StorageID"),
					*((PULONG)&pPacket[PIMA_CONTAINER_MIN_LEN]));
				
				m_infoGen.GenerateTableEntry(strInfoCode, _T("FilesystemFormat"),
					*((PULONG)&pPacket[PIMA_CONTAINER_MIN_LEN + PIMA_PARAM_LEN]));
			}
		}
		break;

	case 0x1011:
		{
			if(nPacketLen >= (PIMA_CONTAINER_MIN_LEN + PIMA_PARAM_LEN))
			{
				m_infoGen.GenerateTableEntry(strInfoCode, _T("SelfTestType"),
					*((PULONG)&pPacket[PIMA_CONTAINER_MIN_LEN]));
			}
		}
		break;

	case 0x1012:
		{
			if(nPacketLen >= (PIMA_CONTAINER_MIN_LEN + 2*PIMA_PARAM_LEN))
			{
				m_infoGen.GenerateTableEntry(strInfoCode, _T("ObjectHandle"),
					*((PULONG)&pPacket[PIMA_CONTAINER_MIN_LEN]));
				
				m_infoGen.GenerateTableEntry(strInfoCode, _T("ProtectionStatus"),
					*((PULONG)&pPacket[PIMA_CONTAINER_MIN_LEN + PIMA_PARAM_LEN]));
			}
		}
		break;

	case 0x1014:
	case 0x1015:
	case 0x1016:
	case 0x1017:
		{
			if(nPacketLen >= (PIMA_CONTAINER_MIN_LEN + PIMA_PARAM_LEN))
			{
				m_infoGen.GenerateTableEntry(strInfoCode, _T("DevicePropCode"),
					*((PULONG)&pPacket[PIMA_CONTAINER_MIN_LEN]));
			}
		}
		break;

	case 0x1018:
		{
			if(nPacketLen >= (PIMA_CONTAINER_MIN_LEN + PIMA_PARAM_LEN))
			{
				m_infoGen.GenerateTableEntry(strInfoCode, _T("TransactionID"),
					*((PULONG)&pPacket[PIMA_CONTAINER_MIN_LEN]));
			}
		}
		break;

	case 0x1019:
	case 0x101A:
		{
			if(nPacketLen >= (PIMA_CONTAINER_MIN_LEN + 3*PIMA_PARAM_LEN))
			{
				m_infoGen.GenerateTableEntry(strInfoCode, _T("ObjectHandle"),
					*((PULONG)&pPacket[PIMA_CONTAINER_MIN_LEN]));
				
				m_infoGen.GenerateTableEntry(strInfoCode, _T("StorageID"),
					*((PULONG)&pPacket[PIMA_CONTAINER_MIN_LEN + PIMA_PARAM_LEN]));

				m_infoGen.GenerateTableEntry(strInfoCode, _T("Parent ObjectHandle"),
					*((PULONG)&pPacket[PIMA_CONTAINER_MIN_LEN + 2*PIMA_PARAM_LEN]));
			}
		}
		break;

	case 0x101B:
		{
			if(nPacketLen >= (PIMA_CONTAINER_MIN_LEN + 3*PIMA_PARAM_LEN))
			{
				m_infoGen.GenerateTableEntry(strInfoCode, _T("ObjectHandle"),
					*((PULONG)&pPacket[PIMA_CONTAINER_MIN_LEN]));
				
				m_infoGen.GenerateTableEntry(strInfoCode, _T("Offset in bytes"),
					*((PULONG)&pPacket[PIMA_CONTAINER_MIN_LEN + PIMA_PARAM_LEN]));

				m_infoGen.GenerateTableEntry(strInfoCode, _T("Maximum number of bytes to obtain"),
					*((PULONG)&pPacket[PIMA_CONTAINER_MIN_LEN + 2*PIMA_PARAM_LEN]));
			}
		}
		break;

	case 0x101C:
		{
			if(nPacketLen >= (PIMA_CONTAINER_MIN_LEN + 2*PIMA_PARAM_LEN))
			{
				m_infoGen.GenerateTableEntry(strInfoCode, _T("StorageID"),
					*((PULONG)&pPacket[PIMA_CONTAINER_MIN_LEN]));
				
				m_infoGen.GenerateTableEntry(strInfoCode, _T("ObjectFormatCode"),
					*((PULONG)&pPacket[PIMA_CONTAINER_MIN_LEN + PIMA_PARAM_LEN]));
			}
		}
		break;

	default:
		{			
			bRetVal = Generate_GenericParamList(pPacket, nPacketLen, strInfoCode);
		}
		break;
	}

	return bRetVal;
}

/*
DESCRIPTION:

  Generate Info Code for PIMA 1570 Event Parameters

ARGUMENTS:

  [IN] code			- Event code

  [IN] pPacket		- Packet buffer

  [IN] nPacketLen	- Packet length

  [OUT] strInfoCode	- Info code buffer

RETURN:

  BOOL
*/
BOOL CSICInfoGen::Generate_PIMAEventParams(USHORT code, PUCHAR pPacket, 
										   ULONG nPacketLen, CString& strInfoCode)
{
	BOOL bRetVal = TRUE;

	switch(code)
	{
	case 0x4002:
	case 0x4003:
		{
			if(nPacketLen >= (PIMA_CONTAINER_MIN_LEN + PIMA_PARAM_LEN))
			{
				m_infoGen.GenerateTableEntry(strInfoCode, _T("ObjectHandle"),
					*((PULONG)&pPacket[PIMA_CONTAINER_MIN_LEN]));
			}
		}
		break;

	case 0x4004:
	case 0x4005:
		{
			if(nPacketLen >= (PIMA_CONTAINER_MIN_LEN + PIMA_PARAM_LEN))
			{
				m_infoGen.GenerateTableEntry(strInfoCode, _T("StorageID"),
					*((PULONG)&pPacket[PIMA_CONTAINER_MIN_LEN]));
			}
		}
		break;

	case 0x4006:
		{
			if(nPacketLen >= (PIMA_CONTAINER_MIN_LEN + PIMA_PARAM_LEN))
			{
				m_infoGen.GenerateTableEntry(strInfoCode, _T("DevicePropCode"),
					*((PULONG)&pPacket[PIMA_CONTAINER_MIN_LEN]));
			}
		}
		break;

	case 0x4007:
	case 0x4009:
		{
			if(nPacketLen >= (PIMA_CONTAINER_MIN_LEN + PIMA_PARAM_LEN))
			{
				m_infoGen.GenerateTableEntry(strInfoCode, _T("ObjectHandle"),
					*((PULONG)&pPacket[PIMA_CONTAINER_MIN_LEN]));
			}
		}
		break;

	case 0x400A:
	case 0x400C:
		{
			if(nPacketLen >= (PIMA_CONTAINER_MIN_LEN + PIMA_PARAM_LEN))
			{
				m_infoGen.GenerateTableEntry(strInfoCode, _T("StorageID"),
					*((PULONG)&pPacket[PIMA_CONTAINER_MIN_LEN]));
			}
		}
		break;

	case 0x400D:
		{
			if(nPacketLen >= (PIMA_CONTAINER_MIN_LEN + PIMA_PARAM_LEN))
			{
				m_infoGen.GenerateTableEntry(strInfoCode, _T("TransactionID"),
					*((PULONG)&pPacket[PIMA_CONTAINER_MIN_LEN]));
			}
		}
		break;

	default:
		{
			bRetVal = Generate_GenericParamList(pPacket, nPacketLen, strInfoCode);
		}
		break;
	}

	return bRetVal;
}

/*
DESCRIPTION:

  Generate Info Code for PIMA 1570 Parameters (Generic/No Decoding)

ARGUMENTS:

  [IN] pPacket		- Packet buffer

  [IN] nPacketLen	- Packet length

  [OUT] strInfoCode	- Info code buffer

RETURN:

  BOOL
*/
BOOL CSICInfoGen::Generate_GenericParamList(PUCHAR pPacket, ULONG nPacketLen,
											CString& strInfoCode)
{
	BOOL bRetVal = TRUE;
	ULONG nContainerLen;
	int nNumParams;
	CString strBuffer;

	do
	{
		nContainerLen = *((PULONG)(&pPacket[0]));
		nNumParams = (nContainerLen - PIMA_CONTAINER_MIN_LEN) / 4;

		if(nContainerLen > nPacketLen)
		{
			bRetVal = FALSE;
			break;
		}

		for(int i=0; i < nNumParams; i++)
		{
			strBuffer.Format("Parameter #%d", i);

			m_infoGen.GenerateTableEntry(strInfoCode, 
				strBuffer, 
				*((PULONG)(&pPacket[PIMA_CONTAINER_MIN_LEN + i*PIMA_PARAM_LEN])));
		}
	}
	while(FALSE);

	return bRetVal;
}

/*
DESCRIPTION:

  Generate PIMA 1570 Operation Code Text

ARGUMENTS:

  [IN] code		- Operation Code

  [OUT] strCode	- Code in text

RETURN:

  BOOL
*/
BOOL CSICInfoGen::GetPIMAOperationCode(USHORT code, CString& strCode)
{
	BOOL bRetVal = TRUE;

	strCode.Empty();

	switch(code)
	{
	case 0x1000:
		strCode = _T("Undefined");
		break;

	case 0x1001:
		strCode = _T("GetDeviceInfo");
		break;

	case 0x1002:
		strCode = _T("OpenSession");
		break;

	case 0x1003:
		strCode = _T("CloseSession");
		break;

	case 0x1004:
		strCode = _T("GetStorageIDs");
		break;

	case 0x1005:
		strCode = _T("GetStorageInfo");
		break;

	case 0x1006:
		strCode = _T("GetNumObjects");
		break;

	case 0x1007:
		strCode = _T("GetObjectHandles");
		break;

	case 0x1008:
		strCode = _T("GetObjectInfo");
		break;

	case 0x1009:
		strCode = _T("GetObject");
		break;

	case 0x100A:
		strCode = _T("GetThumb");
		break;

	case 0x100B:
		strCode = _T("DeleteObject");
		break;

	case 0x100C:
		strCode = _T("SendObjectInfo");
		break;

	case 0x100D:
		strCode = _T("SendObject");
		break;

	case 0x100E:
		strCode = _T("InitiateCapture");
		break;

	case 0x100F:
		strCode = _T("FormatStore");
		break;

	case 0x1010:
		strCode = _T("ResetDevice");
		break;

	case 0x1011:
		strCode = _T("SelfTest");
		break;

	case 0x1012:
		strCode = _T("SetObjectProtection");
		break;

	case 0x1013:
		strCode = _T("PowerDown");
		break;

	case 0x1014:
		strCode = _T("GetDevicePropDesc");
		break;

	case 0x1015:
		strCode = _T("GetDevicePropValue");
		break;

	case 0x1016:
		strCode = _T("SetDevicePropValue");
		break;

	case 0x1017:
		strCode = _T("ResetDevicePropValue");
		break;

	case 0x1018:
		strCode = _T("TerminateOpenCapture");
		break;

	case 0x1019:
		strCode = _T("MoveObject");
		break;

	case 0x101A:
		strCode = _T("CopyObject");
		break;

	case 0x101B:
		strCode = _T("GetPartialObject");
		break;

	case 0x101C:
		strCode = _T("InitiateOpenCapture");
		break;

	default:
		strCode.Format("0x%X", code);
		bRetVal = FALSE;
		break;
	}

	return bRetVal;
}

/*
DESCRIPTION:

  Generate PIMA 1570 Response Code Text

ARGUMENTS:

  [IN] code		- Response Code

  [OUT] strCode	- Code in text

RETURN:

  BOOL
*/
BOOL CSICInfoGen::GetPIMARespCode(USHORT code, CString& strCode)
{
	BOOL bRetVal = TRUE;

	strCode.Empty();

	switch(code)
	{
	case 0x2000:
		strCode = _T("Undefined");
		break;

	case 0x2001:
		strCode = _T("OK");
		break;

	case 0x2002:
		strCode = _T("General Error");
		break;

	case 0x2003:
		strCode = _T("Session Not Open");
		break;

	case 0x2004:
		strCode = _T("Invalid TransactionID");
		break;

	case 0x2005:
		strCode = _T("Operation Not Supported");
		break;

	case 0x2006:
		strCode = _T("Parameter Not Supported");
		break;

	case 0x2007:
		strCode = _T("Incomplete Transfer");
		break;

	case 0x2008:
		strCode = _T("Invalid StorageID");
		break;

	case 0x2009:
		strCode = _T("Invalid ObjectHandle");
		break;

	case 0x200A:
		strCode = _T("DeviceProp Not Supported");
		break;

	case 0x200B:
		strCode = _T("Invalid ObjectFormatCode");
		break;

	case 0x200C:
		strCode = _T("Store Full");
		break;

	case 0x200D:
		strCode = _T("Object WriteProtected");
		break;

	case 0x200E:
		strCode = _T("Store Read-Only");
		break;

	case 0x200F:
		strCode = _T("Access Denied");
		break;

	case 0x2010:
		strCode = _T("No Thumbnail Present");
		break;

	case 0x2011:
		strCode = _T("SelfTest Failed");
		break;

	case 0x2012:
		strCode = _T("Partial Deletion");
		break;

	case 0x2013:
		strCode = _T("Store Not Available");
		break;

	case 0x2014:
		strCode = _T("Specification By Format Unsupported");
		break;

	case 0x2015:
		strCode = _T("No Valid ObjectInfo");
		break;

	case 0x2016:
		strCode = _T("Invalid Code Format");
		break;

	case 0x2017:
		strCode = _T("Unknown Vendor Code");
		break;

	case 0x2018:
		strCode = _T("Capture Already Terminated");
		break;

	case 0x2019:
		strCode = _T("Device Busy");
		break;

	case 0x201A:
		strCode = _T("Invalid ParentObject");
		break;

	case 0x201B:
		strCode = _T("Invalid DeviceProp Format");
		break;

	case 0x201C:
		strCode = _T("Invalid DeviceProp Value");
		break;

	case 0x201D:
		strCode = _T("Invalid Parameter");
		break;

	case 0x201E:
		strCode = _T("Session Already Open");
		break;

	case 0x201F:
		strCode = _T("Transaction Cancelled");
		break;

	case 0x2020:
		strCode = _T("Specification of Destination Unsupported");
		break;

	default:
		strCode.Format("0x%X", code);
		bRetVal = FALSE;
		break;
	}

	return bRetVal;
}

/*
DESCRIPTION:

  Generate PIMA 1570 Event Code Text

ARGUMENTS:

  [IN] code		- Event Code

  [OUT] strCode	- Code in text

RETURN:

  BOOL
*/
BOOL CSICInfoGen::GetPIMAEventCode(USHORT code, CString& strCode)
{
	BOOL bRetVal = TRUE;

	strCode.Empty();

	switch(code)
	{
	case 0x4000:
		strCode = _T("Undefined");
		break;

	case 0x4001:
		strCode = _T("CancelTransaction");
		break;

	case 0x4002:
		strCode = _T("ObjectAdded");
		break;

	case 0x4003:
		strCode = _T("ObjectRemoved");
		break;

	case 0x4004:
		strCode = _T("StoreAdded");
		break;

	case 0x4005:
		strCode = _T("StoreRemoved");
		break;

	case 0x4006:
		strCode = _T("DevicePropChanged");
		break;

	case 0x4007:
		strCode = _T("ObjectInfoChanged");
		break;

	case 0x4008:
		strCode = _T("DeviceInfoChanged");
		break;

	case 0x4009:
		strCode = _T("RequestObjectTransfer");
		break;

	case 0x400A:
		strCode = _T("StoreFull");
		break;

	case 0x400B:
		strCode = _T("DeviceReset");
		break;

	case 0x400C:
		strCode = _T("StorageInfoChanged");
		break;

	case 0x400D:
		strCode = _T("CaptureComplete");
		break;

	case 0x400E:
		strCode = _T("UnreportedStatus");
		break;

	default:
		strCode.Format("0x%X", code);
		bRetVal = FALSE;
		break;
	}

	return bRetVal;
}