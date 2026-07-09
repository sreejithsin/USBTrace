/***************************************************************************
*
* Copyright (C) 2004-2008 SysNucleus
*
* NAME:
*	
*	AudInfoGen.cpp
*
* DESCRIPTION:
*
*	Implementation of the CAudInfoGen Class 
*
*	Decodes USB Audio class specific requests / descriptors
*	
*
* HISTORY: 
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	July 16, 2008	- 1.0	-	Sreejith	-	Initial Version
*
*	Nov 18, 2008	- 1.0.0.2 - Sreejith	-	Added GetClassDetails API
*
****************************************************************************/

#include "stdafx.h"
#include "AudDecoder.h"
#include "AudInfoGen.h"
#include "..\USBTrace\wdm.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

/*
DESCRIPTION:

  Creates and returns CAudInfoGen Instance

ARGUMENTS:

  None

RETURN:

  CAudInfoGen* , Points to created AudInfoGen instance
*/
AUDINFOGEN_API CAudInfoGen* CreateDecoderInstance()
{
	return new CAudInfoGen;
}

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CAudInfoGen::CAudInfoGen(): \
	m_bInitialized(FALSE), m_nNumIdTableEntries(0)
{

}

CAudInfoGen::~CAudInfoGen()
{

}

void CAudInfoGen::Release()
{
	delete this;
}

/*
DESCRIPTION:

  Initialize class decoder. Validate subclass/protocol

ARGUMENTS:

  [IN] configDesc		- Points to configuration descriptor

  [IN] configDescLen	- Configuration descriptor length

  [IN] subClassCode		- Sub Class code

  [IN] protocolCode		- Protocol code 

RETURN:

  BOOL
*/
BOOL CAudInfoGen::Init(PUSB_CONFIGURATION_DESCRIPTOR configDesc, ULONG configDescLen, 
					   UCHAR subClassCode, UCHAR protocolCode)
{
	BOOL bRetVal = TRUE;
	ULONG_PTR logDataEndAddr = NULL;
	PUSB_COMMON_DESCRIPTOR commonDesc = NULL;
	UCHAR curInterfaceNumber = 0;
	UCHAR curInterfaceSubClass = 0;

	do
	{
		m_nNumIdTableEntries = 0;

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

					// Update current interface number

					curInterfaceNumber = interfaceDesc->bInterfaceNumber;

					// Update current interface subclass

					curInterfaceSubClass = interfaceDesc->bInterfaceSubClass;
				}
				break;

			case CS_INTERFACE:
				{
					if(AUDIOCONTROL == curInterfaceSubClass)
					{
						PAUDIOCONTROL_IF_COMMON_DESC acIfCommonDesc = \
							(PAUDIOCONTROL_IF_COMMON_DESC)commonDesc;

						// Save interface number, desc sub type, entity id
						// interface sub class type to table for later lookup

						m_idTable[m_nNumIdTableEntries].bInterfaceNumber = 
							curInterfaceNumber;
						
						m_idTable[m_nNumIdTableEntries].bInterfaceSubClass = 
							curInterfaceSubClass;
						
						m_idTable[m_nNumIdTableEntries].entityID =
							acIfCommonDesc->bEntityId;
					
						m_idTable[m_nNumIdTableEntries].entityType = 
							acIfCommonDesc->bDescriptorSubType;

						// Case : Processing Unit
						// Action : Save process type

						if(PROCESSING_UNIT == acIfCommonDesc->bDescriptorSubType)
						{
							PAUDIOCONTROL_PROCUNIT_COMMON_DESC acProcCommonDesc = \
								(PAUDIOCONTROL_PROCUNIT_COMMON_DESC)commonDesc;

							m_idTable[m_nNumIdTableEntries].processType =
								acProcCommonDesc->wProcessType;
						}

						m_nNumIdTableEntries++;

					}
					else if(AUDIOSTREAMING == curInterfaceSubClass)
					{
						// Ignore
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

  Generate Info Code for Video Class Specific Data
  (Video Class Specific Descriptors)

ARGUMENTS:

  [IN] nStyle			- HTML/TEXT

  [IN] configDesc		- Points to configuration descriptor

  [IN] configDescLen	- Configuration descriptor length

  [OUT] pchInfoBuffer	- Points to Info buffer

  [OUT] pInfoBufferLen	- Points to Info buffer length

RETURN:

  void
*/
BOOL CAudInfoGen::GetDeviceClassDetails(int nStyle, 
										PUSB_CONFIGURATION_DESCRIPTOR configDesc, 
										ULONG configDescLen, 
										PCHAR pchInfoBuffer, 
										PUSHORT pInfoBufferLen)
{
	BOOL bRetVal = TRUE;
	BOOL bIgnoreDesc = FALSE;
	CString strInfoCode, strBuffer;
	ULONG_PTR logDataEndAddr = NULL;
	PUSB_COMMON_DESCRIPTOR commonDesc = NULL;
	UCHAR bInterfaceSubClass = 0;

	do
	{
		if(!m_bInitialized || !configDesc || !configDescLen)
		{
			bRetVal = FALSE;
			break;
		}

		m_infoGen.m_nStyle = nStyle;
		strInfoCode.Empty();

		m_infoGen.GenerateHeaderCode(strInfoCode, _T("Audio Class Specific Descriptors"));
		m_infoGen.GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));

		// Get device class info from the configuration descriptor

		commonDesc = (PUSB_COMMON_DESCRIPTOR)configDesc;
		logDataEndAddr = (ULONG_PTR)commonDesc + configDescLen;

		// Iterate through the interface descriptors 

		while(
			(((ULONG_PTR)commonDesc + sizeof(USB_COMMON_DESCRIPTOR)) < logDataEndAddr) &&
			(((ULONG_PTR)commonDesc + commonDesc->bLength) <= logDataEndAddr)
			)
		{
			bIgnoreDesc = FALSE;

			switch(commonDesc->bDescriptorType)
			{
			case USB_INTERFACE_DESCRIPTOR_TYPE:
				{
					PUSB_INTERFACE_DESCRIPTOR interfaceDesc = \
						(PUSB_INTERFACE_DESCRIPTOR)commonDesc;

					bInterfaceSubClass = interfaceDesc->bInterfaceSubClass;

					strBuffer.Format("Interface #%d", 
						interfaceDesc->bInterfaceNumber);

					switch(interfaceDesc->bInterfaceSubClass)
					{
					case AUDIOCONTROL:
						strBuffer += _T(", Audio Control");
						break;
					
					case AUDIOSTREAMING:
						strBuffer += _T(", Audio Streaming");
						break;

					default:
						bIgnoreDesc = TRUE;
						bInterfaceSubClass = 0;
						break;
					}

					if(bIgnoreDesc)
					{
						break;
					}

					m_infoGen.GenerateTableSeperator(strInfoCode, strBuffer);
				}
				break;

			case CS_INTERFACE:
				{
					if(AUDIOCONTROL == bInterfaceSubClass)
					{
						bRetVal = GetAudioControlIfCode((PUCHAR)commonDesc, 
							(ULONG)((ULONG_PTR)commonDesc - logDataEndAddr), 
							strInfoCode);
					}
					else if(AUDIOSTREAMING == bInterfaceSubClass)
					{
						bRetVal = GetAudioStreamingIfCode((PUCHAR)commonDesc, 
							(ULONG)((ULONG_PTR)commonDesc - logDataEndAddr), 
							strInfoCode);
					}
				}
				break;

			case USB_ENDPOINT_DESCRIPTOR_TYPE:
				{
					PUSB_ENDPOINT_DESCRIPTOR endpointDesc = \
						(PUSB_ENDPOINT_DESCRIPTOR)commonDesc;

					if(AUDIOSTREAMING == bInterfaceSubClass)
					{
						if(USB_ENDPOINT_TYPE_ISOCHRONOUS == 
							(endpointDesc->bmAttributes & USB_ENDPOINT_TYPE_MASK))
						{
							strBuffer.Format("Endpoint #%d, Isochronous", 
								endpointDesc->bEndpointAddress);
						}
					}

					m_infoGen.GenerateTableSeperator(strInfoCode, strBuffer);
				}
				break;

			case CS_ENDPOINT:
				{
					bRetVal = GetAudioEndpointCode((PUCHAR)commonDesc,
							(ULONG)((ULONG_PTR)commonDesc - logDataEndAddr), 
						strInfoCode); 
				}
				break;
			}

			if(commonDesc->bLength && bRetVal)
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
		m_infoGen.GenerateTableEpilog(strInfoCode);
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
BOOL CAudInfoGen::GetRequestText(UCHAR byRequestType, UCHAR byRequest,
								 USHORT wValue, USHORT wIndex,
								 PUCHAR pData, ULONG nDataLen,
								 PCHAR pchReqBuffer, PUSHORT pReqBufferLen)
{
	CString strReqText, strControlSelName;
	RequestType rType;
	BOOL bRetVal = TRUE;

	do
	{
		if(!m_bInitialized)
		{
			bRetVal = FALSE;
			break;
		}

		strReqText.Empty();
		strControlSelName.Empty();

		// Get request name and type

		bRetVal = GetRequestNameAndType(byRequestType, byRequest, 
			rType, strReqText);

		if(!bRetVal)
		{
			break;
		}

		if((byRequest == SET_MEM) || (byRequest == GET_MEM) || \
			(byRequest == GET_STAT))
		{
			// Ignore. No control selector for these requests.
		}
		else
		{
			// Try get Control Selector name

			if(GetControlSelInfo(AUD_CS_GET_TEXT, rType, wValue, 
				wIndex, pData, nDataLen, strControlSelName))
			{
				strReqText += _T("/") + strControlSelName;
			}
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

  Generate Info Code for Video data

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
BOOL CAudInfoGen::GetInfoCode(int nStyle, UCHAR byRequestType, UCHAR byRequest, 
							  USHORT wValue, USHORT wIndex, BOOL in,
							  PUCHAR pData, ULONG nDataLen,
							  PCHAR pchInfoBuffer, PUSHORT pInfoBufferLen)
{
	BOOL bRetVal = TRUE;
	CString strInfoCode, strBuffer;
	CString strReqName, strControlSelName;
	CString strParamBlockInfo;
	RequestType rType;

	do
	{
		if(!m_bInitialized)
		{
			bRetVal = FALSE;
			break;
		}

		m_infoGen.m_nStyle = nStyle;

		strInfoCode.Empty();
		strReqName.Empty();
		strControlSelName.Empty();
		strParamBlockInfo.Empty();

		if(0 == byRequest)
		{
			// TODO:
			// Generate isochronous audio payload info

			bRetVal = FALSE;
			break;
		}

		// Ignore SetMem, GetMem, GetStat requests

		if((byRequest == SET_MEM) || (byRequest == GET_MEM) || \
			(byRequest == GET_STAT))
		{
			bRetVal = FALSE;
			break;
		}

		// Header
		{
			// Get request name and type

			bRetVal = GetRequestNameAndType(byRequestType, byRequest, 
				rType, strReqName);

			if(!bRetVal)
			{
				break;
			}

			// Get Control Selector name

			bRetVal = GetControlSelInfo(AUD_CS_GET_TEXT, rType,
				wValue, wIndex, pData, nDataLen, strControlSelName);

			if(!bRetVal)
			{
				break;
			}

			m_infoGen.GenerateHeaderCode(strInfoCode, 
				strReqName + _T(" (") + strControlSelName + _T(")"));
		}
		
		m_infoGen.GenerateTableProlog(strInfoCode, 
			_T("Parameter"), _T("Value"));

		// Request
		m_infoGen.GenerateTableEntry(strInfoCode,
			_T("Request"),
			strReqName);

		// Control Selector
		m_infoGen.GenerateTableEntry(strInfoCode,
			_T("Control Selector"),
			strControlSelName);

		if(RTYPE_ENDPOINT == rType)
		{
			// Endpoint
			m_infoGen.GenerateTableEntry(strInfoCode,
				_T("Endpoint"),
				LOBYTE(wIndex));

			strBuffer = _T("Isochronous Endpoint");
		}
		else
		{
			USHORT entityType;

			// Entity ID
			m_infoGen.GenerateTableEntry(strInfoCode,
				_T("Entity ID"),
				HIBYTE(wIndex));

			// Interface
			m_infoGen.GenerateTableEntry(strInfoCode,
				_T("Interface"),
				LOBYTE(wIndex));

			entityType = GetEntityType(LOBYTE(wIndex), HIBYTE(wIndex)); 

			GetEntityName(entityType, strBuffer);
		}

		// Request's target name

		m_infoGen.GenerateTableEntry(strInfoCode,
			_T("Target"),
			strBuffer);

		// Param Block Length
		m_infoGen.GenerateTableEntry(strInfoCode,
			_T("Param Block Length"),
			nDataLen);

		m_infoGen.GenerateTableEpilog(strInfoCode);

		// Paramter Block
		{
			m_infoGen.GenerateSpaceCode(strParamBlockInfo);
			m_infoGen.GenerateTableProlog(strParamBlockInfo, 
				_T("Parameter"), _T("Value"));
			m_infoGen.GenerateTableSeperator(strParamBlockInfo,
				_T("Parameter Block"));

			// Generate Parameter Block Info

			bRetVal = GetControlSelInfo(AUD_CS_GET_PACKET_INFO, rType, wValue, 
				wIndex, pData, nDataLen, strParamBlockInfo);

			m_infoGen.GenerateTableSeperatorEpilog(strParamBlockInfo);
			m_infoGen.GenerateTableEpilog(strParamBlockInfo);
		}

		if(bRetVal)
		{
			strInfoCode += strParamBlockInfo;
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

  Get target entity name

ARGUMENTS:

  [IN] entityID			- Entity ID

  [OUT] strEntityName	- Entity name

RETURN:

  BOOL
*/
VOID CAudInfoGen::GetEntityName(USHORT entityType, CString &strEntityName)
{
	switch(entityType)
	{
	case INPUT_TERMINAL:
		strEntityName = _T("INPUT_TERMINAL");
		break;

	case OUTPUT_TERMINAL:
		strEntityName = _T("OUTPUT_TERMINAL");
		break;

	case MIXER_UNIT:
		strEntityName = _T("MIXER_UNIT");
		break;

	case SELECTOR_UNIT:
		strEntityName = _T("SELECTOR_UNIT");
		break;

	case FEATURE_UNIT:
		strEntityName = _T("FEATURE_UNIT");
		break;

	case PROCESSING_UNIT:
		strEntityName = _T("PROCESSING_UNIT");
		break;

	case EXTENSION_UNIT:
		strEntityName = _T("EXTENSION_UNIT");
		break;

	default:
		strEntityName = _T("Unknown");
		break;
	}
}

/*
DESCRIPTION:

  Get request name & type from 
  bmRequestType & request code (Eg: "SET_CUR", "GET_INFO" etc)

ARGUMENTS:

  [IN] byRequest	- bRequest of request

  [OUT] strReqName	- Request name

RETURN:

  BOOL
*/
BOOL CAudInfoGen::GetRequestNameAndType(UCHAR byRequestType, UCHAR byRequest, 
								 RequestType &rType, CString& strReqName)
{
	BOOL bRetVal = TRUE;

	// Get Request Type
	//
	// bmRequestType 
	// (D4..0=0b00010) => Audio Streaming Endpoint Request
	// (D4..0=0b00001) => Audio Control Interface Request
	//

	rType = ((byRequestType & 0x1FF) == 0x02) \
		? RTYPE_ENDPOINT : RTYPE_INTERFACE;

	// Get Request Name

	strReqName.Empty();

	switch(byRequest)
	{
	case REQUEST_CODE_UNDEFINED:
		{
			bRetVal=FALSE;
		}
		break;

	case SET_CUR:
		{
			strReqName = _T("SET_CUR");
		}
		break;

	case GET_CUR:
		{
			strReqName = _T("GET_CUR");
		}
		break;

	case SET_MIN:
		{
			strReqName = _T("SET_MIN");
		}
		break;

	case GET_MIN:
		{
			strReqName = _T("GET_MIN");
		}
		break;

	case SET_MAX:
		{
			strReqName = _T("SET_MAX");
		}
		break;

	case GET_MAX:
		{
			strReqName = _T("GET_MAX");
		}
		break;

	case SET_RES:
		{
			strReqName = _T("SET_RES");
		}
		break;

	case GET_RES:
		{
			strReqName = _T("GET_RES");
		}
		break;

	case SET_MEM:
		{
			strReqName = _T("SET_MEM");
		}
		break;

	case GET_MEM:
		{
			strReqName = _T("GET_MEM");
		}
		break;

	case GET_STAT:
		{
			strReqName = _T("GET_STAT");
		}
		break;

	default:
		{
			bRetVal = FALSE;
		}
		break;
	}

	return bRetVal;
}

/*
DESCRIPTION:

  Get Interface Sub Class from Interface Number

ARGUMENTS:

  [IN] interfaceNumber	- Interface Number

RETURN:

  UCHAR (Interface SubClass)
*/
UCHAR CAudInfoGen::GetIfSubClassName(UCHAR interfaceNumber)
{
	UCHAR ifSubClass = 0;

	for(int i=0; i < m_nNumIdTableEntries; i++)
	{
		if(m_idTable[i].bInterfaceNumber == interfaceNumber)
		{
			ifSubClass = m_idTable[i].bInterfaceSubClass;
			break;
		}
	}
	
	return ifSubClass;
}

/*
DESCRIPTION:

  Get Entity Type from InterfaceNumber/EntityID

ARGUMENTS:

  [IN] interfaceNumber	- Interface Number

  [IN] entityID			- Entity ID

RETURN:

  USHORT (Entity Type)
*/
USHORT CAudInfoGen::GetEntityType(UCHAR interfaceNumber, UCHAR entityID, PUSHORT pProcessType)
{
	USHORT entityType = 0;

	for(int i=0; i < m_nNumIdTableEntries; i++)
	{
		if((m_idTable[i].bInterfaceNumber == interfaceNumber) && \
			(m_idTable[i].entityID == entityID))
		{
			entityType = m_idTable[i].entityType;

			if((PROCESSING_UNIT == entityType) && !pProcessType)
			{
				*pProcessType = m_idTable[i].processType;
			}

			break;
		}
	}
	
	return entityType;
}

/*
DESCRIPTION:

  Generate Control Selector (CS) text name / packet info

ARGUMENTS:

  [IN] opType		- AUD_CS_GET_TEXT or AUD_CS_GET_PACKET_INFO

  [IN] rType		- RTYPE_INTERFACE or RTYPE_ENDPOINT

  [IN] wValue		- wValue of request

  [IN] wIndex		- wIndex of request

  [IN] pData		- Points to request data

  [IN] nDataLen		- Request data length

  [OUT] strReqInfo	- Control selector name

RETURN:

  BOOL
*/
BOOL CAudInfoGen::GetControlSelInfo(GetAudCSOpType opType, RequestType rType,
									USHORT wValue, USHORT wIndex, 
									PUCHAR pData, ULONG nDataLen,
									CString& strReqInfo)
{
	BOOL bRetVal = TRUE;
	UCHAR interfaceSubClass;
	USHORT entityType, processType;
	UCHAR controlSelector, interfaceNumber, entityID;

	// High byte of wValue contains Control Selector

	controlSelector = HIBYTE(wValue);

	// Find whether interface is interface (AC,AS) or endpoint (AS)

	if(RTYPE_INTERFACE == rType)
	{
		interfaceSubClass = GetIfSubClassName(LOBYTE(wIndex));

		// High byte of wIndex will be an entity ID (non-zero)
		// in case of Unit/Terminal control requests.
		
		entityID = HIBYTE(wIndex);

		interfaceNumber = LOBYTE(wIndex);

		if(AUDIOCONTROL == interfaceSubClass)
		{
			// Get descriptor subtype

			entityType = GetEntityType(interfaceNumber, entityID, &processType);

			// Get Unit & Terminal CS

			switch(entityType)
			{
			case INPUT_TERMINAL:
			case OUTPUT_TERMINAL:
				{
					bRetVal = GetTerminalCSInfo(opType, controlSelector,
						pData, nDataLen, strReqInfo);
				}
				break;

			case MIXER_UNIT:
				{
					bRetVal = GetMixerCSInfo(opType, wValue, controlSelector,
						pData, nDataLen, strReqInfo);
				}
				break;

			case SELECTOR_UNIT:
				{
					bRetVal = GetSelectorCSInfo(opType, controlSelector,
						pData, nDataLen, strReqInfo);
				}
				break;

			case FEATURE_UNIT:
				{
					bRetVal = GetFeatureUnitCSInfo(opType, wValue, controlSelector,
						pData, nDataLen, strReqInfo);
				}
				break;

			case PROCESSING_UNIT:
				{
					bRetVal = GetProcUnitCSInfo(opType, processType, 
						controlSelector, pData, nDataLen, strReqInfo);
				}
				break;

			case EXTENSION_UNIT:
				{
					bRetVal = GetExtUnitCSInfo(opType, controlSelector,
						pData, nDataLen, strReqInfo);
				}
				break;

			default:
				bRetVal = FALSE;
				break;
			}
		}
		else if(AUDIOSTREAMING == interfaceSubClass)
		{
			// TODO:
			bRetVal = FALSE;
		}
		else
		{
			bRetVal = FALSE;
		}
	}
	else // RTYPE_ENDPOINT
	{
		bRetVal = GetStreamingEndpointCSInfo(opType, controlSelector,
			pData, nDataLen, strReqInfo);
	}

	return bRetVal;
}

/*
DESCRIPTION:

  Generate Terminal Control Selector (CS) info

ARGUMENTS:

  [IN] opType			- AUD_CS_GET_TEXT or AUD_CS_GET_PACKET_INFO

  [IN] controlSelector	- Control Selector

  [IN] pData			- Points to request data

  [IN] nDataLen			- Request data length

  [OUT] strReqInfo		- Control selector name

RETURN:

  BOOL
*/
BOOL CAudInfoGen::GetStreamingEndpointCSInfo(GetAudCSOpType opType, 
											 UCHAR controlSelector,
											 PUCHAR pData, ULONG nDataLen,
											 CString& strReqInfo)
{
	BOOL bRetVal = TRUE;
	BOOL bOnlyText = FALSE;
	CString strBuffer;

	if(opType == AUD_CS_GET_TEXT)
	{
		bOnlyText = TRUE;
	}

	switch(controlSelector)
	{
	case SAMPLING_FREQ_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("SAMPLING_FREQ_CONTROL");
				break;
			}

			if(nDataLen < 3)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("tSampleFreq"),
				pData[0] | (pData[1] << 8) | (pData[2] << 16)); 
		}
		break;

	case PITCH_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("PITCH_CONTROL");
				break;
			}

			if(nDataLen < 1)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bPitchEnable"),
				pData[0]); 
		}
		break;

	default:
		bRetVal = FALSE;
		break;
	}

	return bRetVal;
}

/*
DESCRIPTION:

  Generate Terminal Control Selector (CS) info

ARGUMENTS:

  [IN] opType			- AUD_CS_GET_TEXT or AUD_CS_GET_PACKET_INFO

  [IN] controlSelector	- Control Selector

  [IN] pData			- Points to request data

  [IN] nDataLen			- Request data length

  [OUT] strReqInfo		- Control selector name

RETURN:

  BOOL
*/
BOOL CAudInfoGen::GetTerminalCSInfo(GetAudCSOpType opType, UCHAR controlSelector,
									PUCHAR pData, ULONG nDataLen,
									CString& strReqInfo)
{
	BOOL bRetVal = TRUE;
	BOOL bOnlyText = FALSE;
	CString strBuffer;

	if(opType == AUD_CS_GET_TEXT)
	{
		bOnlyText = TRUE;
	}

	switch(controlSelector)
	{
	case COPY_PROTECT_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("COPY_PROTECT_CONTROL");
				break;
			}

			if(nDataLen < 1)
			{
				bRetVal = FALSE;
				break;
			}

			switch(pData[0])
			{
			case 0:
				strBuffer = _T("CPL0");
				break;

			case 1:
				strBuffer = _T("CPL1");
				break;

			case 2:
				strBuffer = _T("CPL2");
				break;

			default:
				strBuffer.Format("0x%X", pData[0]);
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bCopyProtect"),
				strBuffer); 
		}
		break;

	default:
		bRetVal = FALSE;
		break;
	}

	return bRetVal;
}

/*
DESCRIPTION:

  Generate Mixer Control Selector (CS) info

ARGUMENTS:

  [IN] opType			- AUD_CS_GET_TEXT or AUD_CS_GET_PACKET_INFO

  [IN] wValue			- Contains the USB Setup packets wValue param

  [IN] controlSelector	- Control Selector

  [IN] pData			- Points to request data

  [IN] nDataLen			- Request data length

  [OUT] strReqInfo		- Control selector name

RETURN:

  BOOL
*/
BOOL CAudInfoGen::GetMixerCSInfo(GetAudCSOpType opType, USHORT wValue,
								 UCHAR controlSelector,
								 PUCHAR pData, ULONG nDataLen,
								 CString& strReqInfo)
{
	BOOL bRetVal = TRUE;
	BOOL bOnlyText = FALSE;
	CString strBuffer;

	if(opType == AUD_CS_GET_TEXT)
	{
		strReqInfo = _T("Mixer Control");
	}
	else
	{
		m_infoGen.GenerateTableEntry(strReqInfo,
			_T("Input Channel Number"),
			HIBYTE(wValue)); 

		m_infoGen.GenerateTableEntry(strReqInfo,
			_T("Output Channel Number"),
			HIBYTE(wValue)); 

		for(unsigned int i=0; i < nDataLen/2; i++)
		{
			strBuffer.Format("wMixer(%d)", (i+1));

			m_infoGen.GenerateTableEntry(strReqInfo,
				strBuffer,
				*((PUSHORT)(&pData[i*2])));
		}
	}

	return bRetVal;
}

/*
DESCRIPTION:

  Generate Selector Control Selector (CS) info

ARGUMENTS:

  [IN] opType			- AUD_CS_GET_TEXT or AUD_CS_GET_PACKET_INFO

  [IN] controlSelector	- Control Selector

  [IN] pData			- Points to request data

  [IN] nDataLen			- Request data length

  [OUT] strReqInfo		- Control selector name

RETURN:

  BOOL
*/
BOOL CAudInfoGen::GetSelectorCSInfo(GetAudCSOpType opType, UCHAR controlSelector,
									PUCHAR pData, ULONG nDataLen,
									CString& strReqInfo)
{
	BOOL bRetVal = TRUE;
	BOOL bOnlyText = FALSE;
	CString strBuffer;

	if(opType == AUD_CS_GET_TEXT)
	{
		strReqInfo = _T("Selector Control");
	}
	else if(nDataLen >= 1)
	{
		m_infoGen.GenerateTableEntry(strReqInfo,
			_T("bSelector"),
			pData[0]);
	}
	else
	{
		bRetVal = FALSE;
	}

	return bRetVal;
}

/*
DESCRIPTION:

  Generate Feature Unit Control Selector (CS) info

ARGUMENTS:

  [IN] opType			- AUD_CS_GET_TEXT or AUD_CS_GET_PACKET_INFO

  [IN] wValue			- Contains the USB Setup packets wValue param

  [IN] controlSelector	- Control Selector

  [IN] pData			- Points to request data

  [IN] nDataLen			- Request data length

  [OUT] strReqInfo		- Control selector name

RETURN:

  BOOL
*/
BOOL CAudInfoGen::GetFeatureUnitCSInfo(GetAudCSOpType opType, USHORT wValue,
								 UCHAR controlSelector,
								 PUCHAR pData, ULONG nDataLen,
								 CString& strReqInfo)
{
	BOOL bRetVal = TRUE;
	BOOL bOnlyText = FALSE;
	CString strBuffer;
	UCHAR chNumber = 0;

	if(opType == AUD_CS_GET_TEXT)
	{
		bOnlyText = TRUE;
	}

	// Get channel number

	chNumber = LOBYTE(wValue);

	if(!bOnlyText)
	{
		m_infoGen.GenerateTableEntry(strReqInfo,
			_T("Channel Number"),
			chNumber);
	}

	switch(controlSelector)
	{
	case MUTE_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("MUTE_CONTROL");
				break;
			}

			if(nDataLen < 1)
			{
				bRetVal = FALSE;
				break;
			}

			if(0xFF != chNumber)
			{
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("bMute"),
					pData[0]); 
			}
			else
			{
				for(unsigned int i=0; i < nDataLen; i++)
				{
					strBuffer.Format("bMute(%d)", (i+1));

					m_infoGen.GenerateTableEntry(strReqInfo,
						strBuffer,
						pData[i]); 
				}
			}
		}
		break;

	case VOLUME_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("VOLUME_CONTROL");
				break;
			}

			if(nDataLen < 2)
			{
				bRetVal = FALSE;
				break;
			}

			if(0xFF != chNumber)
			{
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("wVolume"),
					*((PUSHORT)(&pData[0]))); 
			}
			else
			{
				for(unsigned int i=0; i < nDataLen/2; i++)
				{
					strBuffer.Format("wVolume(%d)", (i+1));

					m_infoGen.GenerateTableEntry(strReqInfo,
						strBuffer,
						*((PUSHORT)(&pData[i*2]))); 
				}
			}
		}
		break;

	case BASS_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("BASS_CONTROL");
				break;
			}

			if(nDataLen < 1)
			{
				bRetVal = FALSE;
				break;
			}

			if(0xFF != chNumber)
			{
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("bBass"),
					pData[0]); 
			}
			else
			{
				for(unsigned int i=0; i < nDataLen; i++)
				{
					strBuffer.Format("bBass(%d)", (i+1));

					m_infoGen.GenerateTableEntry(strReqInfo,
						strBuffer,
						pData[i]); 
				}
			}
		}
		break;

	case MID_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("MID_CONTROL");
				break;
			}

			if(nDataLen < 1)
			{
				bRetVal = FALSE;
				break;
			}

			if(0xFF != chNumber)
			{
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("bMid"),
					pData[0]); 
			}
			else
			{
				for(unsigned int i=0; i < nDataLen; i++)
				{
					strBuffer.Format("bMid(%d)", (i+1));

					m_infoGen.GenerateTableEntry(strReqInfo,
						strBuffer,
						pData[i]); 
				}
			}
		}
		break;

	case TREBLE_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("TREBLE_CONTROL");
				break;
			}

			if(nDataLen < 1)
			{
				bRetVal = FALSE;
				break;
			}

			if(0xFF != chNumber)
			{
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("bTreble"),
					pData[0]); 
			}
			else
			{
				for(unsigned int i=0; i < nDataLen; i++)
				{
					strBuffer.Format("bTreble(%d)", (i+1));

					m_infoGen.GenerateTableEntry(strReqInfo,
						strBuffer,
						pData[i]); 
				}
			}
		}
		break;

	case GRAPHIC_EQUALIZER_CONTROL:
		{
			ULONG bmBandsPresent = 0;
			UCHAR bandNumber = 14;

			if(bOnlyText)
			{
				strReqInfo = _T("GRAPHIC_EQUALIZER_CONTROL");
				break;
			}

			if(nDataLen < 4)
			{
				bRetVal = FALSE;
				break;
			}

			// Get number bands present bitmap

			bmBandsPresent = *((PULONG)(&pData[0]));

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bmBandsPresent"),
				bmBandsPresent); 

			// Generate info regarding present bands

			for(unsigned int i=4; i < nDataLen; i++)
			{
				// If bandspresent bitmap is zero
				if(!bmBandsPresent)
				{
					break;
				}

				// Get the next set band number
				while(!(bmBandsPresent & 0x01))
				{
					bmBandsPresent >>= 1;
					bandNumber++;
				}

				strBuffer.Format("bBand(%d)", bandNumber);

				m_infoGen.GenerateTableEntry(strReqInfo,
					strBuffer,
					pData[i]); 

				// Next band
				bmBandsPresent >>= 1;
				bandNumber++;
			}
		}
		break;

	case AUTOMATIC_GAIN_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("AUTOMATIC_GAIN_CONTROL");
				break;
			}

			if(nDataLen < 1)
			{
				bRetVal = FALSE;
				break;
			}

			if(0xFF != chNumber)
			{
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("bAGC"),
					pData[0]); 
			}
			else
			{
				for(unsigned int i=0; i < nDataLen; i++)
				{
					strBuffer.Format("bAGC(%d)", (i+1));

					m_infoGen.GenerateTableEntry(strReqInfo,
						strBuffer,
						pData[i]); 
				}
			}
		}
		break;

	case DELAY_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("DELAY_CONTROL");
				break;
			}

			if(nDataLen < 2)
			{
				bRetVal = FALSE;
				break;
			}

			if(0xFF != chNumber)
			{
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("wDelay"),
					*((PUSHORT)(&pData[0]))); 
			}
			else
			{
				for(unsigned int i=0; i < nDataLen/2; i++)
				{
					strBuffer.Format("wDelay(%d)", (i+1));

					m_infoGen.GenerateTableEntry(strReqInfo,
						strBuffer,
						*((PUSHORT)(&pData[i*2]))); 
				}
			}
		}
		break;

	case BASS_BOOST_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("BASS_BOOST_CONTROL");
				break;
			}

			if(nDataLen < 1)
			{
				bRetVal = FALSE;
				break;
			}

			if(0xFF != chNumber)
			{
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("bBassBoost"),
					pData[0]); 
			}
			else
			{
				for(unsigned int i=0; i < nDataLen; i++)
				{
					strBuffer.Format("bBassBoost(%d)", (i+1));

					m_infoGen.GenerateTableEntry(strReqInfo,
						strBuffer,
						pData[i]); 
				}
			}
		}
		break;

	case LOUDNESS_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("LOUDNESS_CONTROL");
				break;
			}

			if(nDataLen < 1)
			{
				bRetVal = FALSE;
				break;
			}

			if(0xFF != chNumber)
			{
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("bLoudness"),
					pData[0]); 
			}
			else
			{
				for(unsigned int i=0; i < nDataLen; i++)
				{
					strBuffer.Format("bLoudness(%d)", (i+1));

					m_infoGen.GenerateTableEntry(strReqInfo,
						strBuffer,
						pData[i]); 
				}
			}
		}
		break;

	default:
		bRetVal = FALSE;
		break;
	}

	return bRetVal;
}

/*
DESCRIPTION:

  Generate Processing Unit Control Selector (CS) info

ARGUMENTS:

  [IN] opType			- AUD_CS_GET_TEXT or AUD_CS_GET_PACKET_INFO

  [IN] processType		- Processing unit type

  [IN] controlSelector	- Control Selector

  [IN] pData			- Points to request data

  [IN] nDataLen			- Request data length

  [OUT] strReqInfo		- Control selector name

RETURN:

  BOOL
*/
BOOL CAudInfoGen::GetProcUnitCSInfo(GetAudCSOpType opType, USHORT processType,
									UCHAR controlSelector,
									PUCHAR pData, ULONG nDataLen,
									CString& strReqInfo)
{
	BOOL bRetVal = TRUE;
	BOOL bOnlyText = FALSE;
	CString strBuffer;

	if(opType == AUD_CS_GET_TEXT)
	{
		bOnlyText = TRUE;
	}

	switch(processType)
	{
	case UP_DOWNMIX_PROCESS:
		{
			switch(controlSelector)
			{
			case UD_ENABLE_CONTROL:
				{
					if(bOnlyText)
					{
						strReqInfo = _T("UpDown_ENABLE_CONTROL");
						break;
					}

					if(nDataLen < 1)
					{
						bRetVal = FALSE;
						break;
					}

					m_infoGen.GenerateTableEntry(strReqInfo,
						_T("bEnable"),
						pData[0]); 
				}
				break;

			case UD_MODE_SELECT_CONTROL:
				{
					if(bOnlyText)
					{
						strReqInfo = _T("UpDown_MODE_SELECT_CONTROL");
						break;
					}

					if(nDataLen < 1)
					{
						bRetVal = FALSE;
						break;
					}

					m_infoGen.GenerateTableEntry(strReqInfo,
						_T("bMode"),
						pData[0]); 
				}
				break;

			default:
				bRetVal = FALSE;
				break;
			}
		}
		break;

	case DOLBY_PROLOGIC_PROCESS:
		{
			switch(controlSelector)
			{
			case TD_ENABLE_CONTROL:
				{
					if(bOnlyText)
					{
						strReqInfo = _T("3D_ENABLE_CONTROL");
						break;
					}

					if(nDataLen < 1)
					{
						bRetVal = FALSE;
						break;
					}

					m_infoGen.GenerateTableEntry(strReqInfo,
						_T("bEnable"),
						pData[0]); 
				}
				break;

			case SPACIOUSNESS_CONTROL:
				{
					if(bOnlyText)
					{
						strReqInfo = _T("SPACIOUSNESS_CONTROL");
						break;
					}

					if(nDataLen < 1)
					{
						bRetVal = FALSE;
						break;
					}

					m_infoGen.GenerateTableEntry(strReqInfo,
						_T("bSpaciousness"),
						pData[0]); 
				}
				break;

			default:
				bRetVal = FALSE;
				break;
			}
		}
		break;

	case REVERBERATION_PROCESS:
		{
			switch(controlSelector)
			{
			case RV_ENABLE_CONTROL:
				{
					if(bOnlyText)
					{
						strReqInfo = _T("RV_ENABLE_CONTROL");
						break;
					}

					if(nDataLen < 1)
					{
						bRetVal = FALSE;
						break;
					}

					m_infoGen.GenerateTableEntry(strReqInfo,
						_T("bEnable"),
						pData[0]); 
				}
				break;

			case REVERB_LEVEL_CONTROL:
				{
					if(bOnlyText)
					{
						strReqInfo = _T("REVERB_LEVEL_CONTROL");
						break;
					}

					if(nDataLen < 1)
					{
						bRetVal = FALSE;
						break;
					}

					m_infoGen.GenerateTableEntry(strReqInfo,
						_T("bReverbLevel"),
						pData[0]); 
				}
				break;

			case REVERB_TIME_CONTROL:
				{
					if(bOnlyText)
					{
						strReqInfo = _T("REVERB_TIME_CONTROL");
						break;
					}

					if(nDataLen < 2)
					{
						bRetVal = FALSE;
						break;
					}

					m_infoGen.GenerateTableEntry(strReqInfo,
						_T("wReverbTime"),
						*((PUSHORT)(&pData[0]))); 
				}
				break;

			case REVERB_FEEDBACK_CONTROL:
				{
					if(bOnlyText)
					{
						strReqInfo = _T("REVERB_FEEDBACK_CONTROL");
						break;
					}

					if(nDataLen < 1)
					{
						bRetVal = FALSE;
						break;
					}

					m_infoGen.GenerateTableEntry(strReqInfo,
						_T("bReverbFeedback"),
						pData[0]); 
				}
				break;

			default:
				bRetVal = FALSE;
				break;
			}
		}
		break;

	case CHORUS_PROCESS:
		{
			switch(controlSelector)
			{
			case CH_ENABLE_CONTROL:
				{
					if(bOnlyText)
					{
						strReqInfo = _T("CH_ENABLE_CONTROL");
						break;
					}

					if(nDataLen < 1)
					{
						bRetVal = FALSE;
						break;
					}

					m_infoGen.GenerateTableEntry(strReqInfo,
						_T("bEnable"),
						pData[0]); 
				}
				break;

			case CHORUS_LEVEL_CONTROL:
				{
					if(bOnlyText)
					{
						strReqInfo = _T("CHORUS_LEVEL_CONTROL");
						break;
					}

					if(nDataLen < 1)
					{
						bRetVal = FALSE;
						break;
					}

					m_infoGen.GenerateTableEntry(strReqInfo,
						_T("bChorusLevel"),
						pData[0]); 
				}

			case CHORUS_RATE_CONTROL:
				{
					if(bOnlyText)
					{
						strReqInfo = _T("CHORUS_RATE_CONTROL");
						break;
					}

					if(nDataLen < 2)
					{
						bRetVal = FALSE;
						break;
					}

					m_infoGen.GenerateTableEntry(strReqInfo,
						_T("wChorusRate"),
						*((PUSHORT)(&pData[0]))); 
				}
				break;

			case CHORUS_DEPTH_CONTROL:
				{
					if(bOnlyText)
					{
						strReqInfo = _T("CHORUS_DEPTH_CONTROL");
						break;
					}

					if(nDataLen < 2)
					{
						bRetVal = FALSE;
						break;
					}

					m_infoGen.GenerateTableEntry(strReqInfo,
						_T("wChorusDepth"),
						*((PUSHORT)(&pData[0]))); 
				}
				break;

			default:
				bRetVal = FALSE;
				break;
			}
		}
		break;

	case DYN_RANGE_COMP_PROCESS:
		{
			switch(controlSelector)
			{
			case DR_ENABLE_CONTROL:
				{
					if(bOnlyText)
					{
						strReqInfo = _T("DR_ENABLE_CONTROL");
						break;
					}

					if(nDataLen < 1)
					{
						bRetVal = FALSE;
						break;
					}

					m_infoGen.GenerateTableEntry(strReqInfo,
						_T("bEnable"),
						pData[0]); 
				}
				break;

			case COMPRESSION_RATE_CONTROL:
				{
					if(bOnlyText)
					{
						strReqInfo = _T("COMPRESSION_RATIO_CONTROL");
						break;
					}

					if(nDataLen < 2)
					{
						bRetVal = FALSE;
						break;
					}

					m_infoGen.GenerateTableEntry(strReqInfo,
						_T("wRatio"),
						*((PUSHORT)(&pData[0]))); 
				}
				break;

			case MAXAMPL_CONTROL:
				{
					if(bOnlyText)
					{
						strReqInfo = _T("MAXAMPL_CONTROL");
						break;
					}

					if(nDataLen < 2)
					{
						bRetVal = FALSE;
						break;
					}

					m_infoGen.GenerateTableEntry(strReqInfo,
						_T("wMaxAmpl"),
						*((PUSHORT)(&pData[0]))); 
				}
				break;

			case THRESHOLD_CONTROL:
				{
					if(bOnlyText)
					{
						strReqInfo = _T("THRESHOLD_CONTROL");
						break;
					}

					if(nDataLen < 2)
					{
						bRetVal = FALSE;
						break;
					}

					m_infoGen.GenerateTableEntry(strReqInfo,
						_T("wThreshold"),
						*((PUSHORT)(&pData[0]))); 
				}
				break;

			case ATTACK_TIME:
				{
					if(bOnlyText)
					{
						strReqInfo = _T("ATTACK_TIME_CONTROL");
						break;
					}

					if(nDataLen < 2)
					{
						bRetVal = FALSE;
						break;
					}

					m_infoGen.GenerateTableEntry(strReqInfo,
						_T("wAttackTime"),
						*((PUSHORT)(&pData[0]))); 
				}
				break;

			case RELEASE_TIME:
				{
					if(bOnlyText)
					{
						strReqInfo = _T("RELEASE_TIME_CONTROL");
						break;
					}

					if(nDataLen < 2)
					{
						bRetVal = FALSE;
						break;
					}

					m_infoGen.GenerateTableEntry(strReqInfo,
						_T("wReleaseTime"),
						*((PUSHORT)(&pData[0]))); 
				}
				break;

			default:
				bRetVal = FALSE;
				break;
			}
		}
		break;

	default:
		bRetVal = FALSE;
		break;
	}

	return bRetVal;
}

/*
DESCRIPTION:

  Generate Extension Unit Control Selector (CS) info

ARGUMENTS:

  [IN] opType			- AUD_CS_GET_TEXT or AUD_CS_GET_PACKET_INFO

  [IN] controlSelector	- Control Selector

  [IN] pData			- Points to request data

  [IN] nDataLen			- Request data length

  [OUT] strReqInfo		- Control selector name

RETURN:

  BOOL
*/
BOOL CAudInfoGen::GetExtUnitCSInfo(GetAudCSOpType opType, UCHAR controlSelector,
								   PUCHAR pData, ULONG nDataLen,
								   CString& strReqInfo)
{
	BOOL bRetVal = TRUE;
	BOOL bOnlyText = FALSE;
	CString strBuffer;

	if(opType == AUD_CS_GET_TEXT)
	{
		bOnlyText = TRUE;
	}

	switch(controlSelector)
	{
	case XU_ENABLE_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("XU_ENABLE_CONTROL");
				break;
			}

			if(nDataLen < 1)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bOn"),
				pData[0]); 
		}
		break;

	default:
		bRetVal = FALSE;
		break;
	}

	return bRetVal;
}

/*
DESCRIPTION:

  Generate Audio Control Interface Descriptor Code

ARGUMENTS:

  [IN] pData			- Points to data (If descriptor)

  [IN] nDataLen			- Data Length

  [OUT] strInfoCode		- Info Code

RETURN:

  BOOL
*/
BOOL CAudInfoGen::GetAudioControlIfCode(PUCHAR pData, ULONG nDataLen, 
										CString &strInfoCode)
{
	BOOL bRetVal = TRUE;
	PAUDIO_IF_COMMON_DESC audioDesc = (PAUDIO_IF_COMMON_DESC)pData;
	BYTE i, j, n, p;
	CString strBuffer, strBitmap, strTemp;

	do
	{
		if(nDataLen < sizeof(AUDIO_IF_COMMON_DESC))
		{
			bRetVal = FALSE;
			break;
		}

		switch(audioDesc->bDescriptorSubType)
		{
		case HEADER:
			{
				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("AC Interface Header (CS_INTERFACE/HEADER)"));

				if(nDataLen < 8)
				{
					bRetVal = FALSE;
					break;
				}

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bcdADC"),
					*((PUSHORT)&pData[3]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wTotalLength"),
					*((PUSHORT)&pData[5]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bInCollection"),
					pData[7]);

				n = pData[7];

				if(nDataLen < (ULONG)(8 + n))
				{
					bRetVal = FALSE;
					break;
				}

				for(i=0; i < n; i++)
				{
					strBuffer.Format("baInterfaceNr(%d)", i+1);
					m_infoGen.GenerateTableEntry(strInfoCode,
						strBuffer,
						pData[8 + i]);
				}
			}
			break;

		case INPUT_TERMINAL:
			{
				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("AC Input Terminal (CS_INTERFACE/INPUT_TERMINAL)"));

				if(nDataLen < 12)
				{
					bRetVal = FALSE;
					break;
				}

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bTerminalID"),
					pData[3]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wTerminalType"),
					*((PUSHORT)&pData[4]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bAssocTerminal"),
					pData[6]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bNrChannels"),
					pData[7]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wChannelConfig"),
					*((PUSHORT)&pData[8]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("iChannelNames"),
					pData[10]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("iTerminal"),
					pData[11]);
			}
			break;

		case OUTPUT_TERMINAL:
			{
				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("AC Output Terminal (CS_INTERFACE/OUTPUT_TERMINAL)"));

				if(nDataLen < 9)
				{
					bRetVal = FALSE;
					break;
				}

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bTerminalID"),
					pData[3]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wTerminalType"),
					*((PUSHORT)&pData[4]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bAssocTerminal"),
					pData[6]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bSourceID"),
					pData[7]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("iTerminal"),
					pData[8]);
			}
			break;

		case MIXER_UNIT:
			{
				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("AC Mixer Unit (CS_INTERFACE/MIXER_UNIT)"));

				if(nDataLen < 10)
				{
					bRetVal = FALSE;
					break;
				}

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bUnitID"),
					pData[3]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bNrInPins"),
					pData[4]);

				p = pData[4];

				if(nDataLen < (ULONG)(9 + p))
				{
					bRetVal = FALSE;
					break;
				}

				for(i=0; i < p; i++)
				{
					strBuffer.Format("baSourceID(%d)", i+1);
					m_infoGen.GenerateTableEntry(strInfoCode,
						strBuffer, 
						pData[5+i]);
				}

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bNrChannels"),
					pData[5+p]);

				strBuffer.Format("%X %X", pData[6+p], pData[7+p]);
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wChannelConfig"),
					strBuffer);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("iChannelNames"),
					pData[8+p]);

				if(nDataLen < (ULONG)pData[0])
				{
					bRetVal = FALSE;
					break;
				}

				strTemp = _T("");
				for(i=0; i < (pData[0] - (10 + p)); i++)
				{
					strBuffer.Format("%X ", pData[9 + p + i]);
					strTemp += strBuffer;
				}

				if((pData[0] - (10 + p)) > 0)
				{
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("bmControls"),
						strTemp);
				}
				else
				{
					bRetVal = FALSE;
					break;
				}

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("iMixer"),
					pData[9 + p + i]);
			}
			break;

		case SELECTOR_UNIT:
			{
				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("AC Selector Unit (CS_INTERFACE/SELECTOR_UNIT)"));

				if(nDataLen < 6)
				{
					bRetVal = FALSE;
					break;
				}

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bUnitID"),
					pData[3]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bNrInPins"),
					pData[4]);

				p = pData[4];

				if(nDataLen < (ULONG)(6 + p))
				{
					bRetVal = FALSE;
					break;
				}

				for(i=0; i < p; i++)
				{
					strBuffer.Format("baSourceID(%d)", i+1);
					m_infoGen.GenerateTableEntry(strInfoCode,
						strBuffer,
						pData[5+i]);
				}

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("iSelector"),
					pData[5+p]);
			}
			break;

		case FEATURE_UNIT:
			{
				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("AC Feature Unit (CS_INTERFACE/FEATURE_UNIT)"));

				if(nDataLen < 7)
				{
					bRetVal = FALSE;
					break;
				}

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bUnitID"),
					pData[3]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bSourceID"),
					pData[4]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bControlSize"),
					pData[5]);

				n = pData[5];

				if(nDataLen < (ULONG)pData[0])
				{
					bRetVal = FALSE;
					break;
				}

				if((pData[0] - 7) <= 0)
				{
					bRetVal = FALSE;
					break;
				}

				for(i=0; i < (pData[0] - 7); i += n)
				{
					strTemp = _T("");
					for(j=0; j < n; j++)
					{
						strBuffer.Format("%X ", pData[6 + i + j]);
						strTemp += strBuffer;
					}
					strBuffer.Format("bmaControls(%d)", i/n);
					m_infoGen.GenerateTableEntry(strInfoCode,
						strBuffer,
						strTemp);
				}

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("iFeature"),
					pData[6 + i]);
			}
			break;

		case PROCESSING_UNIT:
			{
				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("AC Processing Unit (CS_INTERFACE/PROCESSING_UNIT)"));

				if(nDataLen < 13)
				{
					bRetVal = FALSE;
					break;
				}

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bUnitID"),
					pData[3]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wProcessType"),
					*((PUSHORT)&pData[4]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bNrInPins"),
					pData[6]);

				p = pData[6];

				if(nDataLen < (ULONG)(12 + p))
				{
					bRetVal = FALSE;
					break;
				}

				for(i=0; i < p; i++)
				{
					strBuffer.Format("baSourceID(%d)", i+1);
					m_infoGen.GenerateTableEntry(strInfoCode,
						strBuffer,
						pData[7+i]);
				}

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bNrChannels"),
					pData[7+p]);

				strBuffer.Format("%X %X", pData[8+p], pData[9+p]);
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wChannelConfig"),
					strBuffer);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("iChannelNames"),
					pData[10+p]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bControlSize"),
					pData[11+p]);

				n = pData[11+p];

				if(nDataLen < (ULONG)(13+p+n))
				{
					bRetVal = FALSE;
					break;
				}

				strTemp = _T("");
				for(i=0; i < n; i++)
				{
					strBuffer.Format("%X ", pData[12+p+i]);
					strTemp += strBuffer;
				}

				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bmControls"),
					strTemp);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("iProcessing"),
					pData[12+p+n]);
			}
			break;

		case EXTENSION_UNIT:
			{
				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("AC Extension Unit (CS_INTERFACE/EXTENSION_UNIT)"));

				if(nDataLen < 13)
				{
					bRetVal = FALSE;
					break;
				}

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bUnitID"),
					pData[3]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wExtensionCode"),
					*((PUSHORT)&pData[4]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bNrInPins"),
					pData[6]);

				p = pData[6];

				if(nDataLen < (ULONG)(12 + p))
				{
					bRetVal = FALSE;
					break;
				}

				for(i=0; i < p; i++)
				{
					strBuffer.Format("baSourceID(%d)", i+1);
					m_infoGen.GenerateTableEntry(strInfoCode,
						strBuffer,
						pData[7+i]);
				}

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bNrChannels"),
					pData[7+p]);

				strBuffer.Format("%X %X", pData[8+p], pData[9+p]);
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wChannelConfig"),
					strBuffer);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("iChannelNames"),
					pData[10+p]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bControlSize"),
					pData[11+p]);

				n = pData[11+p];

				if(nDataLen < (ULONG)(13+p+n))
				{
					bRetVal = FALSE;
					break;
				}

				strTemp = _T("");
				for(i=0; i < n; i++)
				{
					strBuffer.Format("%X ", pData[12+p+i]);
					strTemp += strBuffer;
				}

				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bmControls"),
					strTemp);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("iExtension"),
					pData[12+p+n]);
			}
			break;

		//case ASSOC_INTERFACE:
		//	{
		//		m_infoGen.GenerateTableSeperator(strInfoCode, 
		//			_T("AC Associated Interface Desc (CS_INTERFACE/ASSOC_INTERFACE)"));

		//		if(nDataLen < 4)
		//		{
		//			bRetVal = FALSE;
		//			break;
		//		}

		//		m_infoGen.GenerateTableEntry(strInfoCode,
		//			_T("bInterfaceNr"),
		//			pData[3]);
		//	}
		//	break;

		default:
			break;
		}
	}
	while(FALSE);

	return bRetVal;
}

/*
DESCRIPTION:

  Generate Audio Streaming Interface Descriptor Code

ARGUMENTS:

  [IN] pData			- Points to data (If descriptor)

  [IN] nDataLen			- Data Length

  [OUT] strInfoCode		- Info Code

RETURN:

  BOOL
*/
BOOL CAudInfoGen::GetAudioStreamingIfCode(PUCHAR pData, ULONG nDataLen, 
										  CString &strInfoCode)
{
	BOOL bRetVal = TRUE;
	PAUDIO_IF_COMMON_DESC audioDesc = (PAUDIO_IF_COMMON_DESC)pData;

	do
	{
		if(nDataLen < sizeof(AUDIO_IF_COMMON_DESC))
		{
			bRetVal = FALSE;
			break;
		}

		switch(audioDesc->bDescriptorSubType)
		{
		case AS_GENERAL:
			{
				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("AS General (CS_INTERFACE/AS_GENERAL)"));

				if(nDataLen < 7)
				{
					bRetVal = FALSE;
					break;
				}

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bTerminalLink"),
					pData[3]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bDelay"),
					pData[4]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wFormatTag"),
					*((PUSHORT)&pData[5]));
			}
			break;

		default:
			break;
		}
	}
	while(FALSE);

	return bRetVal;
}

/*
DESCRIPTION:

  Generate Audio Endpoint Descriptor Code

ARGUMENTS:

  [IN] pData			- Points to data (EP descriptor)

  [IN] nDataLen			- Data Length

  [OUT] strInfoCode		- Info Code

RETURN:

  BOOL
*/
BOOL CAudInfoGen::GetAudioEndpointCode(PUCHAR pData, ULONG nDataLen, 
									   CString &strInfoCode)
{
	BOOL bRetVal = TRUE;
	PAUDIO_IF_COMMON_DESC audioDesc = (PAUDIO_IF_COMMON_DESC)pData;

	do
	{
		if(nDataLen < sizeof(AUDIO_IF_COMMON_DESC))
		{
			bRetVal = FALSE;
			break;
		}

		switch(audioDesc->bDescriptorSubType)
		{
		case EP_GENERAL:
			{
				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("AS General Desc (CS_INTERFACE/EP_GENERAL)"));

				if(nDataLen < 7)
				{
					bRetVal = FALSE;
					break;
				}

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bmAttributes"),
					pData[3]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bLockDelayUnits"),
					pData[4]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wLockDelay"),
					*((PUSHORT)&pData[5]));
			}
			break;

		default:
			break;
		}
	}while(FALSE);

	return bRetVal;
}
