/***************************************************************************
*
* Copyright (C) 2004-2014 SysNucleus
*
* NAME:
*	
*	VidInfoGen.cpp
*
* DESCRIPTION:
*
*	Implementation of the CVidInfoGen Class 
*
*	Decodes USB Video class specific requests / descriptors
*	
*
* HISTORY: 
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	Jan 01, 2008	- 1.0	-	Sreejith	-	Initial Version
*
*	July 24, 2008	- 1.0.0.2 -	Sreejith	-	Fixed 64bit compatability issues
*
*	Nov 18, 2008	- 1.0.0.3 - Sreejith	-	Added GetClassDetails API
*
*	Sep 29, 2014	- 1.1.0.5 -	Sreejith	-	Updated to VC 1.5 specification
*
****************************************************************************/

#include "stdafx.h"
#include "VidDecoder.h"
#include "VidInfoGen.h"
#include "..\USBTrace\wdm.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

/*
DESCRIPTION:

  Creates and returns CVidInfoGen Instance

ARGUMENTS:

  None

RETURN:

  CVidInfoGen* , Points to created SICInfoGen instance
*/
VIDINFOGEN_API CVidInfoGen* CreateDecoderInstance()
{
	return new CVidInfoGen;
}

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CVidInfoGen::CVidInfoGen(): \
	m_bInitialized(FALSE), m_nNumIdTableEntries(0)
{

}

CVidInfoGen::~CVidInfoGen()
{

}

void CVidInfoGen::Release()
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
BOOL CVidInfoGen::Init(PUSB_CONFIGURATION_DESCRIPTOR configDesc, ULONG configDescLen, 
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
					PVIDEO_IF_COMMON_DESC videoIfCommonDesc = \
						(PVIDEO_IF_COMMON_DESC)commonDesc;

					if(m_nNumIdTableEntries < MAX_IDTABLE_ENTRIES)
					{
						if(SC_VIDEOCONTROL == curInterfaceSubClass)
						{
							PVIDEO_VC_IF_COMMON_DESC vcIfCommonDesc = \
								(PVIDEO_VC_IF_COMMON_DESC)videoIfCommonDesc;

							// Save Unit/Terminal ID to table along with 
							// interface number

							m_idTable[m_nNumIdTableEntries].bInterfaceNumber = 
								curInterfaceNumber;
						
							m_idTable[m_nNumIdTableEntries].bInterfaceSubClass = 
								curInterfaceSubClass;
						
							m_idTable[m_nNumIdTableEntries].entityID =
								vcIfCommonDesc->bEntityId;
					
							if(VC_INPUT_TERMINAL != vcIfCommonDesc->bDescriptorSubType)
							{						
								m_idTable[m_nNumIdTableEntries].entityType = 
									vcIfCommonDesc->bDescriptorSubType;
							}
							else
							{
								// For getting ITT_CAMERA for camera terminal

								m_idTable[m_nNumIdTableEntries].entityType = 
									*((PUSHORT)((PUCHAR)vcIfCommonDesc + 4));
							}

							m_nNumIdTableEntries++;

						}
						else if(SC_VIDEOSTREAMING == curInterfaceSubClass)
						{
							// Save interface number and interface sub class

							m_idTable[m_nNumIdTableEntries].bInterfaceNumber = 
								curInterfaceNumber;
						
							m_idTable[m_nNumIdTableEntries].bInterfaceSubClass = 
								curInterfaceSubClass;
						
							m_idTable[m_nNumIdTableEntries].entityID = 0;
						
							m_idTable[m_nNumIdTableEntries].entityType = 0;

							m_nNumIdTableEntries++;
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
BOOL CVidInfoGen::GetDeviceClassDetails(int nStyle, 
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

		m_infoGen.GenerateHeaderCode(strInfoCode, _T("Video Class Specific Descriptors"));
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
					case SC_VIDEOCONTROL:
						strBuffer += _T(", Video Control");
						break;
					
					case SC_VIDEOSTREAMING:
						strBuffer += _T(", Video Streaming");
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
					if(SC_VIDEOCONTROL == bInterfaceSubClass)
					{
						bRetVal = GetVideoControlIfCode((PUCHAR)commonDesc, 
							(ULONG)((ULONG_PTR)commonDesc - logDataEndAddr), 
							strInfoCode);
					}
					else if(SC_VIDEOSTREAMING == bInterfaceSubClass)
					{
						bRetVal = GetVideoStreamingIfCode((PUCHAR)commonDesc, 
							(ULONG)((ULONG_PTR)commonDesc - logDataEndAddr), 
							strInfoCode);
					}
				}
				break;

			case USB_ENDPOINT_DESCRIPTOR_TYPE:
				{
					PUSB_ENDPOINT_DESCRIPTOR endpointDesc = \
						(PUSB_ENDPOINT_DESCRIPTOR)commonDesc;

					if(SC_VIDEOCONTROL == bInterfaceSubClass)
					{
						if(USB_ENDPOINT_TYPE_INTERRUPT == 
							(endpointDesc->bmAttributes & USB_ENDPOINT_TYPE_MASK))
						{
							strBuffer.Format("Endpoint #%d, Interrupt", 
								endpointDesc->bEndpointAddress);
						}
					}

					m_infoGen.GenerateTableSeperator(strInfoCode, strBuffer);
				}
				break;

			case CS_ENDPOINT:
				{
					bRetVal = GetVideoEndpointCode((PUCHAR)commonDesc,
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
BOOL CVidInfoGen::GetRequestText(UCHAR byRequestType, UCHAR byRequest,
								 USHORT wValue, USHORT wIndex,
								 PUCHAR pData, ULONG nDataLen,
								 PCHAR pchReqBuffer, PUSHORT pReqBufferLen)
{
	CString strReqText, strControlSelName;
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

		// Get request name

		bRetVal = GetRequestName(byRequest, strReqText);

		if(!bRetVal)
		{
			break;
		}

		// Try get Control Selector name

		if(GetControlSelInfo(CS_GET_TEXT, wValue, wIndex, pData,
			nDataLen, strControlSelName))
		{
			strReqText += _T("/") + strControlSelName;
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
BOOL CVidInfoGen::GetInfoCode(int nStyle, UCHAR byRequestType, UCHAR byRequest, 
							  USHORT wValue, USHORT wIndex, BOOL in,
							  PUCHAR pData, ULONG nDataLen,
							  PCHAR pchInfoBuffer, PUSHORT pInfoBufferLen)
{
	BOOL bRetVal = TRUE;
	CString strInfoCode, strBuffer;
	CString strReqName, strControlSelName;
	CString strParamBlockInfo;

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
			// Generate isoch/bulk video & still image payload header info

			bRetVal = GetVideoPayLoadInfo(pData, nDataLen, strInfoCode);			
			break;
		}

		// Header
		{
			// Get request name

			bRetVal = GetRequestName(byRequest, strReqName);

			if(!bRetVal)
			{
				break;
			}

			// Get Control Selector name

			bRetVal = GetControlSelInfo(CS_GET_TEXT, wValue, wIndex, pData,
				nDataLen, strControlSelName);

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

		// Entity ID
		m_infoGen.GenerateTableEntry(strInfoCode,
			_T("Entity ID"),
			HIBYTE(wIndex));

		// Interface
		m_infoGen.GenerateTableEntry(strInfoCode,
			_T("Interface"),
			LOBYTE(wIndex));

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

			bRetVal = GetControlSelInfo(CS_GET_PACKET_INFO, wValue, 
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

  Generate isoch/bulk video & still image payload info

ARGUMENTS:

  [IN] byRequest	- bRequest of request

  [OUT] strReqName	- Request name

RETURN:

  BOOL
*/
BOOL CVidInfoGen::GetVideoPayLoadInfo(PUCHAR pData, ULONG nDataLen,
									  CString &strInfoCode)
{
	BOOL bRetVal = TRUE;
	UCHAR bHeaderLength, bmHeaderInfo;
	ULONG curOffset;
	BOOL bPresentationTime, bSourceClockRef;
	CString strBuffer;

	do
	{
		if(nDataLen < VIDEO_PL_HEADER_MINLEN)
		{
			bRetVal = FALSE;
			break;
		}

		m_infoGen.GenerateHeaderCode(strInfoCode,
			_T("Video & Still Image Payload Header"));

		m_infoGen.GenerateTableProlog(strInfoCode, 
			_T("Parameter"), _T("Value"));

		// bHeaderLength
		{
			bHeaderLength = pData[0];

			m_infoGen.GenerateTableEntry(strInfoCode,
				_T("bHeaderLength"),
				bHeaderLength);
		}

		if(nDataLen < bHeaderLength)
		{
			bRetVal = FALSE;
			break;
		}

		// bmHeaderInfo
		{
			bmHeaderInfo = pData[1];

			m_infoGen.GenerateTableEntry(strInfoCode,
				_T("bmHeaderInfo"),
				bmHeaderInfo);

			m_infoGen.GenerateTableEntry(strInfoCode,
				_T("Frame ID"),
				bmHeaderInfo & 0x01);

			m_infoGen.GenerateTableEntry(strInfoCode,
				_T("End of Frame"),
				(bmHeaderInfo & 0x02) >> 1);

			bPresentationTime = (bmHeaderInfo & 0x04) >> 2;

			m_infoGen.GenerateTableEntry(strInfoCode,
				_T("Presentation Time"),
				bPresentationTime);

			bSourceClockRef = (bmHeaderInfo & 0x08) >> 3;

			m_infoGen.GenerateTableEntry(strInfoCode,
				_T("Source Clock Reference"),
				bSourceClockRef);

			m_infoGen.GenerateTableEntry(strInfoCode,
				_T("Still Image"),
				(bmHeaderInfo & 0x20) >> 5);

			m_infoGen.GenerateTableEntry(strInfoCode,
				_T("Error"),
				(bmHeaderInfo & 0x40) >> 6);

			m_infoGen.GenerateTableEntry(strInfoCode,
				_T("End of header"),
				(bmHeaderInfo & 0x80) >> 7);
		}

		curOffset = 0x02;

		if(bPresentationTime)
		{
			if(nDataLen < (curOffset+4))
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strInfoCode,
				_T("dwPresentationTime"),
				*((PULONG)&pData[curOffset]));

			curOffset += 4;
		}

		if(bSourceClockRef)
		{
			if(nDataLen < (curOffset+6))
			{
				bRetVal = FALSE;
				break;
			}

			strBuffer.Format("%X %X %X %X %X %X",
				pData[curOffset+0], pData[curOffset+1], pData[curOffset+2],
				pData[curOffset+3], pData[curOffset+4], pData[curOffset+5]);

			m_infoGen.GenerateTableEntry(strInfoCode,
				_T("scrSourceClock"),
				strBuffer);
		}

		m_infoGen.GenerateTableEpilog(strInfoCode);

	}while(FALSE);

	return bRetVal;
}

/*
DESCRIPTION:

  Get request name from request code (Eg: "SET_CUR", "GET_INFO" etc)

ARGUMENTS:

  [IN] byRequest	- bRequest of request

  [OUT] strReqName	- Request name

RETURN:

  BOOL
*/
BOOL CVidInfoGen::GetRequestName(UCHAR byRequest, CString& strReqName)
{
	BOOL bRetVal = TRUE;

	strReqName.Empty();

	switch(byRequest)
	{
	case RC_UNDEFINED:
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

	case GET_MIN:
		{
			strReqName = _T("GET_MIN");
		}
		break;

	case GET_MAX:
		{
			strReqName = _T("GET_MAX");
		}
		break;

	case GET_RES:
		{
			strReqName = _T("GET_RES");
		}
		break;

	case GET_LEN:
		{
			strReqName = _T("GET_LEN");
		}
		break;

	case GET_INFO:
		{
			strReqName = _T("GET_INFO");
		}
		break;

	case GET_DEF:
		{
			strReqName = _T("GET_DEF");
		}
		break;

	case GET_CUR_ALL:
		{
			strReqName = _T("GET_CUR_ALL");
		}
		break;

	case GET_MIN_ALL:
		{
			strReqName = _T("GET_MIN_ALL");
		}
		break;

	case GET_MAX_ALL:
		{
			strReqName = _T("GET_MAX_ALL");
		}
		break;

	case GET_RES_ALL:
		{
			strReqName = _T("GET_RES_ALL");
		}
		break;

	case GET_DEF_ALL:
		{
			strReqName = _T("GET_DEF_ALL");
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
UCHAR CVidInfoGen::GetIfSubClassName(UCHAR interfaceNumber)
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
USHORT CVidInfoGen::GetEntityType(UCHAR interfaceNumber, UCHAR entityID)
{
	USHORT entityType = 0;

	for(int i=0; i < m_nNumIdTableEntries; i++)
	{
		if((m_idTable[i].bInterfaceNumber == interfaceNumber) && \
			(m_idTable[i].entityID == entityID))
		{
			entityType = m_idTable[i].entityType;
			break;
		}
	}
	
	return entityType;
}

/*
DESCRIPTION:

  Generate Control Selector (CS) text name / packet info

ARGUMENTS:

  [IN] opType		- CS_GET_TEXT or CS_GET_PACKET_INFO

  [IN] wValue		- wValue of request

  [IN] wIndex		- wIndex of request

  [IN] pData		- Points to request data

  [IN] nDataLen		- Request data length

  [OUT] strReqInfo	- Control selector name

RETURN:

  BOOL
*/
BOOL CVidInfoGen::GetControlSelInfo(GetCSOpType opType,
									USHORT wValue, USHORT wIndex, 
									PUCHAR pData, ULONG nDataLen,
									CString& strReqInfo)
{
	BOOL bRetVal = TRUE;
	UCHAR interfaceSubClass;
	USHORT entityType;
	UCHAR controlSelector, interfaceNumber, entityID;

	// Find whether interface is Control or Streaming
	// Low byte of wIndex is interface/endpoint number
	
	// !Warning:
	// It is assumed that the low byte will always be
	// an interface number. If endpoint number comes here
	// the approach would fail. Reason; endpoint number
	// is not mentioned to be present in the requests

	interfaceSubClass = GetIfSubClassName(LOBYTE(wIndex));

	// High byte of wIndex will be an entity ID (non-zero)
	// in case of Unit/Terminal control requests.
	// If high byte is zero, then it is an interface control request
	
	entityID = HIBYTE(wIndex);

	interfaceNumber = LOBYTE(wIndex);

	// High byte of wValue contains Control Selector

	controlSelector = HIBYTE(wValue);

	if(SC_VIDEOCONTROL == interfaceSubClass)
	{
		if(0 == entityID)
		{
			// Get Interface CS Info

			bRetVal = GetInterfaceCSInfo(opType, controlSelector, 
				pData, nDataLen, strReqInfo);
		}
		else
		{
			// Get descriptor subtype

			entityType = GetEntityType(interfaceNumber, entityID);

			// Get Unit & Terminal CS

			switch(entityType)
			{
			case ITT_CAMERA:
				{
					bRetVal = GetCameraCSInfo(opType, controlSelector,
						pData, nDataLen, strReqInfo);
				}
				break;

			case VC_SELECTOR_UNIT:
				{
					bRetVal = GetSelectorCSInfo(opType, controlSelector,
						pData, nDataLen, strReqInfo);
				}
				break;

			case VC_PROCESSING_UNIT:
				{
					bRetVal = GetProcessingCSInfo(opType, controlSelector,
						pData, nDataLen, strReqInfo);
				}
				break;

			case VC_EXTENSION_UNIT:
				{
					bRetVal = GetExtensionCSInfo(opType, controlSelector,
						pData, nDataLen, strReqInfo);
				}
				break;

			case VC_ENCODING_UNIT:
				{
					bRetVal = GetEncodingCSInfo(opType, controlSelector,
						pData, nDataLen, strReqInfo);
				}
				break;

			default:
				bRetVal = FALSE;
				break;
			}
		}
	}
	else if(SC_VIDEOSTREAMING == interfaceSubClass)
	{
		bRetVal = GetStreamingCSInfo(opType, controlSelector, pData,
			nDataLen, strReqInfo);
	}
	else
	{
		bRetVal = FALSE;
	}

	return bRetVal;
}

/*
DESCRIPTION:

  Generate Interface Control Selector (CS) info

ARGUMENTS:

  [IN] opType			- CS_GET_TEXT or CS_GET_PACKET_INFO

  [IN] controlSelector	- Control Selector

  [IN] pData			- Points to request data

  [IN] nDataLen			- Request data length

  [OUT] strReqInfo		- Control selector name

RETURN:

  BOOL
*/
BOOL CVidInfoGen::GetInterfaceCSInfo(GetCSOpType opType, UCHAR controlSelector,
									 PUCHAR pData, ULONG nDataLen,
									 CString& strReqInfo)
{
	BOOL bRetVal = TRUE;
	BOOL bOnlyText = FALSE;
	CString strBuffer;

	if(opType == CS_GET_TEXT)
	{
		bOnlyText = TRUE;
	}

	switch(controlSelector)
	{
	case VC_CONTROL_UNDEFINED:
		bRetVal = FALSE;
		break;

	case VC_VIDEO_POWER_MODE_CONTROL:	
		{
			if(bOnlyText)
			{
				strReqInfo = _T("VIDEO_POWER_MODE_CONTROL");
				break;
			}

			if(nDataLen < 1)
			{
				bRetVal = FALSE;
				break;
			}

			// bDevicePowerMode
			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bDevicePowerMode"),
				pData[0]);

			// Power Mode Setting
			{
				switch(pData[0] & 0x0F)
				{
				case 0:
					strBuffer = _T("Full Power Mode");
					break;

				case 1:
					strBuffer = _T("Device Dependent Mode");
					break;

				default:
					strBuffer.Format("0x%X", pData[0] & 0x0F);
					break;
				}

				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("Power Mode Setting"),
					strBuffer);
			}

			// Device Dependent	Mode supported ?
			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("Device Dependent Mode Support"),
				(pData[0] & 0x10) ? _T("Yes") : _T("No"));

			// Powered by USB
			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("USB"),
				(pData[0] & 0x20) ? _T("Yes") : _T("No"));

			// Powered by Battery
			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("Battery"),
				(pData[0] & 0x40) ? _T("Yes") : _T("No"));
			
			// Powered by AC
			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("AC"),
				(pData[0] & 0x80) ? _T("Yes") : _T("No"));
		}
		break;

	case VC_REQUEST_ERROR_CODE_CONTROL:	
		{
			if(bOnlyText)
			{
				strReqInfo = _T("REQUEST_ERROR_CODE_CONTROL");
				break;
			}

			if(nDataLen < 1)
			{
				bRetVal = FALSE;
				break;
			}

			switch(pData[0])
			{
			case 0x00:
				strBuffer = _T("0x00: No error");
				break;

			case 0x01:
				strBuffer = _T("0x01: Not ready");
				break;

			case 0x02:
				strBuffer = _T("0x02: Wrong state");
				break;

			case 0x03:
				strBuffer = _T("0x03: Power");
				break;

			case 0x04:
				strBuffer = _T("0x04: Out of range");
				break;

			case 0x05:
				strBuffer = _T("0x05: Invalid unit");
				break;

			case 0x06:
				strBuffer = _T("0x06: Invalid control");
				break;

			case 0x07:
				strBuffer = _T("0x07: Invalid Request");
				break;

			default:
				strBuffer.Format("0x%X", pData[0]);
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bRequestErrorCode"),
				strBuffer);
		}
		break;

	// Only for UVC 1.0
	case VC_REQUEST_INDICATE_HOST_CLOCK_CONTROL:	
		{
			if(bOnlyText)
			{
				strReqInfo = _T("REQUEST_INDICATE_HOST_CLOCK_CONTROL");
				break;
			}

			if(nDataLen < 4)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("dwHostClockFreq"),
				*((PULONG)pData));	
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

  Generate Camera Control Selector (CS) info

ARGUMENTS:

  [IN] opType			- CS_GET_TEXT or CS_GET_PACKET_INFO

  [IN] controlSelector	- Control Selector

  [IN] pData			- Points to request data

  [IN] nDataLen			- Request data length

  [OUT] strReqInfo		- Control selector name

RETURN:

  BOOL
*/
BOOL CVidInfoGen::GetCameraCSInfo(GetCSOpType opType, UCHAR controlSelector,
								  PUCHAR pData, ULONG nDataLen,
								  CString& strReqInfo)
{
	BOOL bRetVal = TRUE;
	BOOL bOnlyText = FALSE;
	CString strBuffer;

	if(opType == CS_GET_TEXT)
	{
		bOnlyText = TRUE;
	}

	switch(controlSelector)
	{
	case CT_SCANNING_MODE_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("SCANNING_MODE_CONTROL");
				break;
			}

			if(nDataLen < 1)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bScanningMode"),
				pData[0] ? _T("1: Progressive") : _T("0: Interlaced"));
		}
		break;

	case CT_AE_MODE_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("AE_MODE_CONTROL");
				break;
			}

			if(nDataLen < 1)
			{
				bRetVal = FALSE;
				break;
			}

			strBuffer.Format("0x%X", pData[0]);

			if(pData[0] & 0x01)
			{
				strBuffer += _T(" Manual");
			}

			if(pData[0] & 0x02)
			{
				strBuffer += _T(" Auto");
			}

			if(pData[0] & 0x04)
			{
				strBuffer += _T(" Shutter Priority");
			}

			if(pData[0] & 0x08)
			{
				strBuffer += _T(" Aperture Priority");
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bAutoExposureMode"),
				strBuffer);
		}
		break;

	case CT_AE_PRIORITY_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("AE_PRIORITY_CONTROL");
				break;
			}

			if(nDataLen < 1)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bAutoExposurePriority"),
				pData[0]);
		}
		break;

	case CT_EXPOSURE_TIME_ABSOLUTE_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("EXPOSURE_TIME_ABSOLUTE_CONTROL");
				break;
			}

			if(nDataLen < 4)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("dwExposureTimeAbsolute"),
				*((PULONG)pData));	
		}
		break;

	case CT_EXPOSURE_TIME_RELATIVE_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("EXPOSURE_TIME_RELATIVE_CONTROL");
				break;
			}

			if(nDataLen < 1)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bExposureTimeRelative"),
				pData[0]);	
		}
		break;

	case CT_FOCUS_ABSOLUTE_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("FOCUS_ABSOLUTE_CONTROL");
				break;
			}

			if(nDataLen < 2)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("wFocusAbsolute"),
				*((PUSHORT)pData));	
		}
		break;

	case CT_FOCUS_RELATIVE_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("FOCUS_RELATIVE_CONTROL");
				break;
			}

			if(nDataLen < 2)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bFocusRelative"),
				pData[0]);	

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bSpeed"),
				pData[1]);	
		}
		break;

	case CT_FOCUS_AUTO_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("FOCUS_AUTO_CONTROL");
				break;
			}

			if(nDataLen < 1)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bFocusAuto"),
				pData[0]);	
		}
		break;

	case CT_IRIS_ABSOLUTE_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("IRIS_ABSOLUTE_CONTROL");
				break;
			}

			if(nDataLen < 2)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("wIrisAbsolute"),
				*((PUSHORT)pData));	
		}
		break;

	case CT_IRIS_RELATIVE_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("IRIS_RELATIVE_CONTROL");
				break;
			}

			if(nDataLen < 1)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bIrisRelative"),
				pData[0]);	
		}
		break;

	case CT_ZOOM_ABSOLUTE_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("ZOOM_ABSOLUTE_CONTROL");
				break;
			}

			if(nDataLen < 2)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("wObjectiveFocalLength"),
				*((PUSHORT)pData));	
		}
		break;

	case CT_ZOOM_RELATIVE_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("ZOOM_RELATIVE_CONTROL");
				break;
			}

			if(nDataLen < 3)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bZoom"),
				pData[0]);	
			
			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bDigitalZoom"),
				pData[1]);	

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bSpeed"),
				pData[2]);	
		}
		break;

	case CT_PANTILT_ABSOLUTE_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("PANTILT_ABSOLUTE_CONTROL");
				break;
			}

			if(nDataLen < 8)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("dwPanAbsolute"),
				*((PULONG)&pData[0]));	
			
			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("dwTiltAbsolute"),
				*((PULONG)&pData[4]));	
		}
		break;

	case CT_PANTILT_RELATIVE_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("PANTILT_RELATIVE_CONTROL");
				break;
			}

			if(nDataLen < 4)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bPanRelative"),
				pData[0]);	
			
			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bPanSpeed"),
				pData[1]);	

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bTiltRelative"),
				pData[2]);	
			
			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bTiltSpeed"),
				pData[3]);	
		}
		break;

	case CT_ROLL_ABSOLUTE_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("ROLL_ABSOLUTE_CONTROL");
				break;
			}

			if(nDataLen < 2)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("wRollAbsolute"),
				*((PUSHORT)pData));			
		}
		break;

	case CT_ROLL_RELATIVE_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("ROLL_RELATIVE_CONTROL");
				break;
			}

			if(nDataLen < 2)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bRollRelative"),
				pData[0]);			

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bSpeed"),
				pData[1]);			
		}
		break;

	case CT_PRIVACY_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("PRIVACY_CONTROL");
				break;
			}

			if(nDataLen < 1)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bPrivacy"),
				pData[0]);			
		}
		break;

	case CT_FOCUS_SIMPLE_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("CT_FOCUS_SIMPLE_CONTROL");
				break;
			}

			if(nDataLen < 1)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bFocus"),
				pData[0]);			
		}
		break;

	case CT_WINDOW_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("CT_WINDOW_CONTROL");
				break;
			}
		}
		break;

	case CT_REGION_OF_INTEREST_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("CT_REGION_OF_INTEREST_CONTROL");
				break;
			}

			if(nDataLen < 10)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("wROI_Top"),
				*((PUSHORT)pData));			

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("wROI_Left"),
				*((PUSHORT)pData[2]));			

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("wROI_Bottom"),
				*((PUSHORT)pData[4]));			

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("wROI_Right"),
				*((PUSHORT)pData[6]));			

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bmAutoControls"),
				*((PUSHORT)pData[8]));			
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

  Generate Selector Control Selector (CS) info

ARGUMENTS:

  [IN] opType			- CS_GET_TEXT or CS_GET_PACKET_INFO

  [IN] controlSelector	- Control Selector

  [IN] pData			- Points to request data

  [IN] nDataLen			- Request data length

  [OUT] strReqInfo		- Control selector name

RETURN:

  BOOL
*/
BOOL CVidInfoGen::GetSelectorCSInfo(GetCSOpType opType, UCHAR controlSelector,
									PUCHAR pData, ULONG nDataLen,
								    CString& strReqInfo)
{
	BOOL bRetVal = TRUE;
	CString strBuffer;

	do
	{
		if(SU_INPUT_SELECT_CONTROL != controlSelector)
		{
			bRetVal = FALSE;
			break;
		}

		if(opType == CS_GET_TEXT)
		{
			strReqInfo = _T("INPUT_SELECT_CONTROL");
			break;
		}

		if(nDataLen < 1)
		{
			bRetVal = FALSE;
			break;
		}
		
		m_infoGen.GenerateTableEntry(strReqInfo,
			_T("bSelector"),
			pData[0]);

	}while(FALSE);

	return bRetVal;
}

/*
DESCRIPTION:

  Generate Processing Control Selector (CS) info

ARGUMENTS:

  [IN] opType			- CS_GET_TEXT or CS_GET_PACKET_INFO

  [IN] controlSelector	- Control Selector

  [IN] pData			- Points to request data

  [IN] nDataLen			- Request data length

  [OUT] strReqInfo		- Control selector name

RETURN:

  BOOL
*/
BOOL CVidInfoGen::GetProcessingCSInfo(GetCSOpType opType, UCHAR controlSelector,
									  PUCHAR pData, ULONG nDataLen,
								      CString& strReqInfo)
{
	BOOL bRetVal = TRUE;
	BOOL bOnlyText = FALSE;
	CString strBuffer;

	if(opType == CS_GET_TEXT)
	{
		bOnlyText = TRUE;
	}

	switch(controlSelector)
	{
	case PU_BACKLIGHT_COMPENSATION_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("BACKLIGHT_COMPENSATION_CONTROL");
				break;
			}

			if(nDataLen < 2)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("wBacklightCompensation"),
				*((PUSHORT)pData));			
		}
		break;

	case PU_BRIGHTNESS_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("BRIGHTNESS_CONTROL");
				break;
			}

			if(nDataLen < 2)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("wBrightness"),
				*((PUSHORT)pData));			
		}
		break;

	case PU_CONTRAST_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("CONTRAST_CONTROL");
				break;
			}

			if(nDataLen < 2)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("wContrast"),
				*((PUSHORT)pData));			
		}
		break;

	case PU_GAIN_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("GAIN_CONTROL");
				break;
			}

			if(nDataLen < 2)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("wGain"),
				*((PUSHORT)pData));			
		}
		break;

	case PU_POWER_LINE_FREQUENCY_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("POWER_LINE_FREQUENCY_CONTROL");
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
				strBuffer = _T("0: Disabled");
				break;

			case 1:
				strBuffer = _T("1: 50 Hz");
				break;

			case 2:
				strBuffer = _T("2: 60 Hz");
				break;

			default:
				strBuffer.Format("0x%X", pData[0]);
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bPowerLineFrequency"),
				strBuffer);			
		}
		break;

	case PU_HUE_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("HUE_CONTROL");
				break;
			}

			if(nDataLen < 2)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("wHue"),
				*((PUSHORT)pData));			
		}
		break;

	case PU_HUE_AUTO_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("HUE_AUTO_CONTROL");
				break;
			}

			if(nDataLen < 1)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bHueAuto"),
				pData[0]);			
		}
		break;

	case PU_SATURATION_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("SATURATION_CONTROL");
				break;
			}

			if(nDataLen < 2)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("wSaturation"),
				*((PUSHORT)pData));			
		}
		break;

	case PU_SHARPNESS_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("SHARPNESS_CONTROL");
				break;
			}

			if(nDataLen < 2)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("wSharpness"),
				*((PUSHORT)pData));			
		}
		break;

	case PU_GAMMA_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("GAMMA_CONTROL");
				break;
			}

			if(nDataLen < 2)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("wGamma"),
				*((PUSHORT)pData));			
		}
		break;

	case PU_WHITE_BALANCE_TEMPERATURE_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("WHITE_BALANCE_TEMPERATURE_CONTROL");
				break;
			}

			if(nDataLen < 2)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("wWhiteBalanceTemperature"),
				*((PUSHORT)pData));			
		}
		break;

	case PU_WHITE_BALANCE_TEMPERATURE_AUTO_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("WHITE_BALANCE_TEMPERATURE_AUTO_CONTROL");
				break;
			}

			if(nDataLen < 1)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bWhiteBalanceTemperatureAuto"),
				pData[0]);			
		}
		break;

	case PU_WHITE_BALANCE_COMPONENT_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("WHITE_BALANCE_COMPONENT_CONTROL");
				break;
			}

			if(nDataLen < 4)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("wWhiteBalanceBlue"),
				*((PUSHORT)&pData[0]));			

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("wWhiteBalanceRed"),
				*((PUSHORT)&pData[2]));			
		}
		break;

	case PU_WHITE_BALANCE_COMPONENT_AUTO_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("WHITE_BALANCE_COMPONENT_AUTO_CONTROL");
				break;
			}

			if(nDataLen < 1)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bWhiteBalanceComponentAuto"),
				pData[0]);			
		}
		break;

	case PU_DIGITAL_MULTIPLIER_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("DIGITAL_MULTIPLIER_CONTROL");
				break;
			}

			if(nDataLen < 2)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("wMultiplierStep"),
				*((PUSHORT)pData));			
		}
		break;

	case PU_DIGITAL_MULTIPLIER_LIMIT_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("DIGITAL_MULTIPLIER_LIMIT_CONTROL");
				break;
			}

			if(nDataLen < 2)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("wMultiplierLimit"),
				*((PUSHORT)pData));			
		}
		break;

	case PU_ANALOG_VIDEO_STANDARD_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("ANALOG_VIDEO_STANDARD_CONTROL");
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
				strBuffer = _T("0: None");
				break;

			case 1: 
				strBuffer = _T("1: NTSC - 525/60");
				break;

			case 2: 
				strBuffer = _T("2: PAL - 625/50");
				break;

			case 3: 
				strBuffer = _T("3: SECAM - 625/50");
				break;

			case 4: 
				strBuffer = _T("4: NTSC - 625/50");
				break;

			case 5: 
				strBuffer = _T("5: PAL - 525/60");
				break;

			default:
				strBuffer.Format("0x%X", pData[0]);
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bVideoStandard"),
				strBuffer);			
		}
		break;

	case PU_ANALOG_LOCK_STATUS_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("ANALOG_LOCK_STATUS_CONTROL");
				break;
			}

			if(nDataLen < 1)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bStatus"),
				pData[0]);			
		}
		break;

	case PU_CONTRAST_AUTO_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("PU_CONTRAST_AUTO_CONTROL");
				break;
			}

			if(nDataLen < 1)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bContrastAuto"),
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

  Generate Extension Control Selector (CS) info

ARGUMENTS:

  [IN] opType			- CS_GET_TEXT or CS_GET_PACKET_INFO

  [IN] controlSelector	- Control Selector

  [IN] pData			- Points to request data

  [IN] nDataLen			- Request data length

  [OUT] strReqInfo		- Control selector name

RETURN:

  BOOL
*/
BOOL CVidInfoGen::GetExtensionCSInfo(GetCSOpType opType, UCHAR controlSelector,
									 PUCHAR pData, ULONG nDataLen,
								     CString& strReqInfo)
{
	BOOL bRetVal = TRUE;
	BOOL bOnlyText = FALSE;
	CString strBuffer, strTemp;
	int i;

	if(opType == CS_GET_TEXT)
	{
		bOnlyText = TRUE;
	}

	switch(controlSelector)
	{
	case EU_SELECT_LAYER_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("EU_SELECT_LAYER_CONTROL");
				break;
			}

			if(nDataLen < 2)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("wLayerOrViewID"),
				*((PUSHORT)pData));			
		}
		break;

	case EU_PROFILE_TOOLSET_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("EU_PROFILE_TOOLSET_CONTROL");
				break;
			}

			if(nDataLen < 2)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("wProfile"),
				*((PUSHORT)pData));			
		}
		break;

	case EU_VIDEO_RESOLUTION_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("EU_VIDEO_RESOLUTION_CONTROL");
				break;
			}

			if(nDataLen < 4)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("wWidth"),
				*((PUSHORT)pData));			

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("wHeight"),
				*((PUSHORT)pData[2]));			
		}
		break;

	case EU_MIN_FRAME_INTERVAL_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("EU_MIN_FRAME_INTERVAL_CONTROL");
				break;
			}

			if(nDataLen < 4)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("dwFrameInterval"),
				*((PULONG)pData));			
		}
		break;

	case EU_SLICE_MODE_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("EU_SLICE_MODE_CONTROL");
				break;
			}

			if(nDataLen < 4)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("wSliceMode"),
				*((PUSHORT)pData));			

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("wSliceConfigSetting"),
				*((PUSHORT)pData[2]));			
		}
		break;

	case EU_RATE_CONTROL_MODE_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("EU_RATE_CONTROL_MODE_CONTROL");
				break;
			}

			if(nDataLen < 1)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bRateControlMode"),
				*((PUCHAR)pData));			
		}
		break;

	case EU_AVERAGE_BITRATE_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("EU_AVERAGE_BITRATE_CONTROL");
				break;
			}

			if(nDataLen < 4)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("dwAverageBitRate"),
				*((PULONG)pData));			
		}
		break;

	case EU_CPB_SIZE_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("EU_CPB_SIZE_CONTROL");
				break;
			}

			if(nDataLen < 4)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("dwCPBsize"),
				*((PULONG)pData));			
		}
		break;

	case EU_PEAK_BIT_RATE_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("EU_PEAK_BIT_RATE_CONTROL");
				break;
			}

			if(nDataLen < 4)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("dwPeakBitRate"),
				*((PULONG)pData));			
		}
		break;

	case EU_QUANTIZATION_PARAMS_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("EU_QUANTIZATION_PARAMS_CONTROL");
				break;
			}

			if(nDataLen < 6)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("wQpPrime_I"),
				*((PUSHORT)pData));			

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("wQpPrime_P"),
				*((PUSHORT)pData[2]));			

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("wQpPrime_B"),
				*((PUSHORT)pData[4]));			
		}
		break;

	case EU_SYNC_REF_FRAME_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("EU_SYNC_REF_FRAME_CONTROL");
				break;
			}

			if(nDataLen < 4)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bSyncFrameType"),
				*((PUCHAR)pData));			

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("wSyncFrameInterval"),
				*((PUSHORT)pData[1]));			

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bGradualDecoderRefresh"),
				*((PUCHAR)pData[3]));			
		}
		break;

	case EU_LTR_BUFFER_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("EU_LTR_BUFFER_CONTROL");
				break;
			}

			if(nDataLen < 2)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bNumHostControlLTRBuffers"),
				*((PUCHAR)pData));			

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bTrustMode"),
				*((PUCHAR)pData[1]));			
		}
		break;

	case EU_LTR_PICTURE_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("EU_LTR_PICTURE_CONTROL");
				break;
			}

			if(nDataLen < 2)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bPutAtPositionInLTRBuffer"),
				*((PUCHAR)pData));			

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bLTRMode"),
				*((PUCHAR)pData[1]));			
		}
		break;

	case EU_LTR_VALIDATION_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("EU_LTR_VALIDATION_CONTROL");
				break;
			}

			if(nDataLen < 2)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bmValidLTRs"),
				*((PUSHORT)pData));			
		}
		break;

	case EU_LEVEL_IDC_LIMIT_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("EU_LEVEL_IDC_LIMIT_CONTROL");
				break;
			}

			if(nDataLen < 1)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bLevelIDC"),
				*((PUCHAR)pData));			
		}
		break;

	case EU_SEI_PAYLOADTYPE_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("EU_SEI_PAYLOADTYPE_CONTROL");
				break;
			}

			if(nDataLen < 8)
			{
				bRetVal = FALSE;
				break;
			}

			strBuffer = _T("");
			for(i=0; i < 8; i++)
			{
				strTemp.Format("%X ", pData[i]);
				strBuffer += strTemp;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bmSEIMessages"),
				strBuffer);
		}
		break;

	case EU_QP_RANGE_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("EU_QP_RANGE_CONTROL");
				break;
			}

			if(nDataLen < 2)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bMinQp"),
				*((PUCHAR)pData));			

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bMaxQp"),
				*((PUCHAR)pData[1]));			
		}
		break;

	case EU_PRIORITY_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("EU_PRIORITY_CONTROL");
				break;
			}

			if(nDataLen < 1)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bPriority"),
				*((PUCHAR)pData));			
		}
		break;

	case EU_START_OR_STOP_LAYER_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("EU_START_OR_STOP_LAYER_CONTROL");
				break;
			}

			if(nDataLen < 1)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bUpdate"),
				*((PUCHAR)pData));			
		}
		break;

	case EU_ERROR_RESILIENCY_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("EU_ERROR_RESILIENCY_CONTROL");
				break;
			}

			if(nDataLen < 2)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bmErrorResiliencyFeatures"),
				*((PUSHORT)pData));			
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

  Generate Encoding Control Selector (CS) info

ARGUMENTS:

  [IN] opType			- CS_GET_TEXT or CS_GET_PACKET_INFO

  [IN] controlSelector	- Control Selector

  [IN] pData			- Points to request data

  [IN] nDataLen			- Request data length

  [OUT] strReqInfo		- Control selector name

RETURN:

  BOOL
*/
BOOL CVidInfoGen::GetEncodingCSInfo(GetCSOpType opType, UCHAR controlSelector,
									 PUCHAR pData, ULONG nDataLen,
								     CString& strReqInfo)
{
	BOOL bRetVal = FALSE;

	// Encoding Unit has no defined Control Selectors.
	// The decoding is failed due to this reason !

	return bRetVal;
}

/*
DESCRIPTION:

  Generate Video Streaming Control Selector (CS) info

ARGUMENTS:

  [IN] opType			- CS_GET_TEXT or CS_GET_PACKET_INFO

  [IN] controlSelector	- Control Selector

  [IN] pData			- Points to request data

  [IN] nDataLen			- Request data length

  [OUT] strReqInfo		- Control selector name

RETURN:

  BOOL
*/
BOOL CVidInfoGen::GetStreamingCSInfo(GetCSOpType opType, UCHAR controlSelector,
									 PUCHAR pData, ULONG nDataLen,
									 CString& strReqInfo)
{
	BOOL bRetVal = TRUE;
	BOOL bOnlyText = FALSE;
	CString strBuffer, strTemp;
	int i;

	if(opType == CS_GET_TEXT)
	{
		bOnlyText = TRUE;
	}

	switch(controlSelector)
	{
	case VS_PROBE_CONTROL:
	case VS_COMMIT_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = (VS_PROBE_CONTROL == controlSelector) ? \
					_T("PROBE_CONTROL") : _T("COMMIT_CONTROL");

				break;
			}

			if(nDataLen < 26)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bmHint"),
				*((PUSHORT)&pData[0]));

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bFormatIndex"),
				pData[2]);

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bFrameIndex"),
				pData[3]);

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("dwFrameInterval"),
				*((PULONG)&pData[4]));

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("wKeyFrameRate"),
				*((PUSHORT)&pData[8]));

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("wPFrameRate"),
				*((PUSHORT)&pData[10]));

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("wCompQuality"),
				*((PUSHORT)&pData[12]));

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("wCompWindowSize"),
				*((PUSHORT)&pData[14]));

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("wDelay"),
				*((PUSHORT)&pData[16]));

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("dwMaxVideoFrameSize"),
				*((PULONG)&pData[18]));

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("dwMaxPayloadTransferSize"),
				*((PULONG)&pData[22]));

			// Proceed further for UVC 1.1 only

			if(nDataLen < 34)
			{
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("dwClockFrequency"),
				*((PULONG)&pData[26]));
		
			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bmFramingInfo"),
				pData[30]);

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bPreferedVersion"),
				pData[31]);
			
			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bMinVersion"),
				pData[32]);

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bMaxVersion"),
				pData[33]);

			// Proceed further for UVC 1.5 only

			if(nDataLen < 48)
			{
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bUsage"),
				pData[34]);

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bBitDepthLuma"),
				pData[35]);

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bmSettings"),
				pData[36]);

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bMaxNumberOfRefFramesPlus1"),
				pData[37]);

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bmRateControlModes"),
				*((PUSHORT)&pData[38]));

			strBuffer = _T("");
			for(i=0; i < 8; i++)
			{
				strTemp.Format("%X ", pData[40+i]);
				strBuffer += strTemp;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bmLayoutPerStream"),
				strBuffer);
		}
		break;

	case VS_STILL_PROBE_CONTROL:
	case VS_STILL_COMMIT_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = (VS_STILL_PROBE_CONTROL == controlSelector) ? \
					_T("STILL_PROBE_CONTROL") : _T("STILL_COMMIT_CONTROL");
				break;
			}

			if(nDataLen < 11)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bFormatIndex"),
				pData[0]);
			
			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bFrameIndex"),
				pData[1]);
			
			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bCompressionIndex"),
				pData[2]);

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("dwMaxVideoFrameSize"),
				*((PULONG)&pData[3]));

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("dwMaxPayloadTransferSize"),
				*((PULONG)&pData[7]));
		}
		break;

	case VS_SYNCH_DELAY_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("SYNCH_DELAY_CONTROL");
				break;
			}

			if(nDataLen < 2)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("wDelay"),
				*((PUSHORT)&pData[0]));
		}
		break;

	case VS_STILL_IMAGE_TRIGGER_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("STILL_IMAGE_TRIGGER_CONTROL");
				break;
			}

			if(nDataLen < 1)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bTrigger"),
				pData[0]);
		}
		break;

	case VS_STREAM_ERROR_CODE_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("STREAM_ERROR_CODE_CONTROL");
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
				strBuffer = _T("0: No Error");
				break;

			case 1:
				strBuffer = _T("1: Protected content");
				break;

			case 2:
				strBuffer = _T("2: Input buffer underrun");
				break;

			case 3:
				strBuffer = _T("3: Data discontinuity");
				break;

			case 4:
				strBuffer = _T("4: Output buffer underrun");
				break;

			case 5:
				strBuffer = _T("5: Output buffer overrun");
				break;

			case 6:
				strBuffer = _T("6: Format change");
				break;

			case 7:
				strBuffer = _T("7: Still image capture error");
				break;

			case 8:
				strBuffer = _T("8: Unknown error");
				break;

			default:
				strBuffer.Format("0x%X", pData[0]);
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bStreamErrorCode"),
				strBuffer);
		}
		break;

	case VS_GENERATE_KEY_FRAME_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("GENERATE_KEY_FRAME_CONTROL");
				break;
			}

			if(nDataLen < 1)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bGenerateKeyFrame"),
				pData[0]);
		}
		break;

	case VS_UPDATE_FRAME_SEGMENT_CONTROL:
		{
			if(bOnlyText)
			{
				strReqInfo = _T("UPDATE_FRAME_SEGMENT_CONTROL");
				break;
			}

			if(nDataLen < 2)
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bStartFrameSegment"),
				pData[0]);

			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("bEndFrameSegment"),
				pData[1]);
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

  Generate Video Streaming Interface Descriptor Code

ARGUMENTS:

  [IN] pData			- Points to data (If descriptor)

  [IN] nDataLen			- Data Length

  [OUT] strInfoCode		- Info Code

RETURN:

  BOOL
*/
BOOL CVidInfoGen::GetVideoStreamingIfCode(PUCHAR pData, ULONG nDataLen, 
										  CString &strInfoCode)
{
	BOOL bRetVal = TRUE;
	PVIDEO_IF_COMMON_DESC videoDesc = (PVIDEO_IF_COMMON_DESC)pData;
	BYTE i, j, n, p;
	CString strBuffer, strBitmap, strTemp;

	do
	{
		if(nDataLen < sizeof(VIDEO_IF_COMMON_DESC))
		{
			bRetVal = FALSE;
			break;
		}

		switch(videoDesc->bDescriptorSubType)
		{
		case VS_INPUT_HEADER:
			{
				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("VS Input Header (CS_INTERFACE/VS_INPUT_HEADER)"));

				if(nDataLen < 13)
				{
					bRetVal = FALSE;
					break;
				}

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bNumFormats"),
					pData[3]);

				p = pData[3];

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wTotalLength"),
					*((PUSHORT)&pData[4]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bEndpointAddress"),
					pData[6]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bmInfo"),
					pData[7]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bTerminalLink"),
					pData[8]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bStillCaptureMethod"),
					pData[9]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bTriggerSupport"),
					pData[10]);
				
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bTriggerUsage"),
					pData[11]);
				
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bControlSize"),
					pData[12]);

				n = pData[12];

				if(nDataLen < (ULONG)(13 + p*n))
				{
					bRetVal = FALSE;
					break;
				}

				for(i=0; i < p; i++)
				{
					strBuffer.Format("bmaControls(%d)", i+1);
					strBitmap = _T("");
					for(j=0; j < n; j++)
					{
						strTemp.Format("%X ", pData[13 + i*n + j]);
						strBitmap += strTemp;
					}
					m_infoGen.GenerateTableEntry(strInfoCode,
						strBuffer, strTemp);
				}
			}
			break;

		case VS_OUTPUT_HEADER:
			{
				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("VS Output Header (CS_INTERFACE/VS_OUTPUT_HEADER)"));

				if(nDataLen < 9)
				{
					bRetVal = FALSE;
					break;
				}

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bNumFormats"),
					pData[3]);

				p = pData[3];

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wTotalLength"),
					*((PUSHORT)&pData[4]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bEndpointAddress"),
					pData[6]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bTerminalLink"),
					pData[7]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bControlSize"),
					pData[8]);

				n = pData[8];

				if(nDataLen < (ULONG)(9 + p*n))
				{
					bRetVal = FALSE;
					break;
				}

				for(i=0; i < p; i++)
				{
					strBuffer.Format("bmaControls(%d)", i+1);
					strBitmap = _T("");
					for(j=0; j < n; j++)
					{
						strTemp.Format("%X ", pData[9 + i*n + j]);
						strBitmap += strTemp;
					}
					m_infoGen.GenerateTableEntry(strInfoCode,
						strBuffer, strTemp);
				}
			}
			break;

		case VS_STILL_IMAGE_FRAME:
			{
				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("VS Still Image Frame (CS_INTERFACE/VS_STILL_IMAGE_FRAME)"));

				if(nDataLen < 5)
				{
					bRetVal = FALSE;
					break;
				}

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bEndpointAddress"),
					pData[3]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bNumImageSizePatterns"),
					pData[4]);

				n = pData[4];

				if(nDataLen < (ULONG)(6 + 4*n))
				{
					bRetVal = FALSE;
					break;
				}

				for(i=0; i < n; i++)
				{
					strTemp.Format("wWidth(%d)", i+1);
					m_infoGen.GenerateTableEntry(strInfoCode,
						strTemp, *((PUSHORT)&pData[5 + 4*i]));

					strTemp.Format("wHeight(%d)", i+1);
					m_infoGen.GenerateTableEntry(strInfoCode,
						strTemp, *((PUSHORT)&pData[7 + 4*i]));
				}

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bNumCompressionPattern"),
					pData[5 + 4*n]);

				p = pData[5 + 4*n];

				if(nDataLen < (ULONG)(6 + 4*n + p))
				{
					bRetVal = FALSE;
					break;
				}

				for(i=0; i < p; i++)
				{
					strTemp.Format("bCompression(%d)", i+1);
					m_infoGen.GenerateTableEntry(strInfoCode,
						strTemp, pData[6 + 4*n + i]);
				}
			}
			break;

		case VS_FORMAT_UNCOMPRESSED:
			{
				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("VS Format Uncompressed (CS_INTERFACE/VS_FORMAT_UNCOMPRESSED)"));

				if(nDataLen < 27)
				{
					bRetVal = FALSE;
					break;
				}

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bFormatIndex"),
					pData[3]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bNumFrameDescriptors"),
					pData[4]);

				strBuffer = _T("");
				for(i=0; i < 16; i++)
				{
					strTemp.Format("%X ", pData[5+i]);
					strBuffer += strTemp;
				}
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("guidFormat"),
					strBuffer);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bBitsPerPixel"),
					pData[21]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bDefaultFrameIndex"),
					pData[22]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bAspectRatioX"),
					pData[23]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bAspectRatioY"),
					pData[24]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bmInterlaceFlags"),
					pData[25]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bCopyProtect"),
					pData[26]);
			}
			break;

		case VS_FRAME_UNCOMPRESSED:
			{
				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("VS Frame Uncompressed (CS_INTERFACE/VS_FRAME_UNCOMPRESSED)"));

				if(nDataLen < 26)
				{
					bRetVal = FALSE;
					break;
				}

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bFrameIndex"),
					pData[3]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bmCapabilities"),
					pData[4]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wWidth"),
					*((PUSHORT)&pData[5]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wHeight"),
					*((PUSHORT)&pData[7]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("dwMinBitRate"),
					*((PULONG)&pData[9]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("dwMaxBitRate"),
					*((PULONG)&pData[13]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("dwMaxVideoFrameBufferSize"),
					*((PULONG)&pData[17]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("dwDefaultFrameInterval"),
					*((PULONG)&pData[21]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bFrameIntervalType"),
					pData[25]);

				n = pData[25];

				if(n)
				{
					// Discrete Frame Interval

					if(nDataLen < 38)
					{
						bRetVal = FALSE;
						break;
					}

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("dwMinFrameInterval"),
						*((PULONG)&pData[26]));

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("dwMaxFrameInterval"),
						*((PULONG)&pData[30]));

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("dwFrameIntervalStep"),
						*((PULONG)&pData[34]));
				}
				else
				{
					// Continuous Frame Interval

					if(nDataLen < (ULONG)(26 + n*4))
					{
						bRetVal = FALSE;
						break;
					}

					for(i=0; i < n; i++)
					{
						strBuffer.Format("dwFrameInterval(%d)", i+1);
						m_infoGen.GenerateTableEntry(strInfoCode,
							strBuffer,
							*((PULONG)&pData[26 + 4*i]));
					}
				}
			}
			break;

		case VS_FORMAT_STREAM_BASED:
			{
				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("VS Format Stream Based (CS_INTERFACE/VS_FORMAT_STREAM_BASED)"));

				if(nDataLen < 24)
				{
					bRetVal = FALSE;
					break;
				}

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bFormatIndex"),
					pData[3]);

				strBuffer = _T("");
				for(i=0; i < 16; i++)
				{
					strTemp.Format("%X ", pData[4+i]);
					strBuffer += strTemp;
				}
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("guidFormat"),
					strBuffer);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("dwPacketLength"),
					*((PULONG)&pData[20]));
			}
			break;

		case VS_FORMAT_MPEG2TS:
			{
				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("VS MPEG-2 TS Format (CS_INTERFACE/VS_FORMAT_MPEG2TS)"));

				if(nDataLen < 23)
				{
					bRetVal = FALSE;
					break;
				}

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bFormatIndex"),
					pData[3]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bDataOffset"),
					pData[4]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bPacketLength"),
					pData[5]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bStrideLength"),
					pData[6]);

				strBuffer = _T("");
				for(i=0; i < 16; i++)
				{
					strTemp.Format("%X ", pData[7+i]);
					strBuffer += strTemp;
				}
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("guidStrideFormat"),
					strBuffer);
			}
			break;

		case VS_FORMAT_MJPEG:
			{
				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("VS Motion-JPEG Video Format (CS_INTERFACE/VS_FORMAT_MJPEG)"));

				if(nDataLen < 11)
				{
					bRetVal = FALSE;
					break;
				}

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bFormatIndex"),
					pData[3]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bNumFrameDescriptors"),
					pData[4]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bmFlags"),
					pData[5]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bDefaultFrameIndex"),
					pData[6]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bAspectRatioX"),
					pData[7]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bAspectRatioY"),
					pData[8]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bmInterlaceFlags"),
					pData[9]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bCopyProtect"),
					pData[10]);
			}
			break;

		case VS_FRAME_MJPEG:
			{
				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("VS Motion-JPEG Video Frame (CS_INTERFACE/VS_FRAME_MJPEG)"));

				if(nDataLen < 26)
				{
					bRetVal = FALSE;
					break;
				}

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bFrameIndex"),
					pData[3]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bmCapabilities"),
					pData[4]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wWidth"),
					*((PUSHORT)&pData[5]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wHeight"),
					*((PUSHORT)&pData[7]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("dwMinBitRate"),
					*((PULONG)&pData[9]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("dwMaxBitRate"),
					*((PULONG)&pData[13]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("dwMaxVideoFrameBufferSize"),
					*((PULONG)&pData[17]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("dwDefaultFrameInterval"),
					*((PULONG)&pData[21]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bFrameIntervalType"),
					pData[25]);

				n = pData[25];

				if(n)
				{
					// Discrete Frame Interval

					if(nDataLen < 38)
					{
						bRetVal = FALSE;
						break;
					}

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("dwMinFrameInterval"),
						*((PULONG)&pData[26]));

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("dwMaxFrameInterval"),
						*((PULONG)&pData[30]));

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("dwFrameIntervalStep"),
						*((PULONG)&pData[34]));
				}
				else
				{
					// Continuous Frame Interval

					if(nDataLen < (ULONG)(26 + n*4))
					{
						bRetVal = FALSE;
						break;
					}

					for(i=0; i < n; i++)
					{
						strBuffer.Format("dwFrameInterval(%d)", i+1);
						m_infoGen.GenerateTableEntry(strInfoCode,
							strBuffer,
							*((PULONG)&pData[26 + 4*i]));
					}
				}
			}
			break;

		case VS_FORMAT_FRAME_BASED:
			{
				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("VS Format Frame Based (CS_INTERFACE/VS_FORMAT_FRAME_BASED)"));

				if(nDataLen < 28)
				{
					bRetVal = FALSE;
					break;
				}

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bFormatIndex"),
					pData[3]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bNumFrameDescriptors"),
					pData[4]);

				strBuffer = _T("");
				for(i=0; i < 16; i++)
				{
					strTemp.Format("%X ", pData[5+i]);
					strBuffer += strTemp;
				}
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("guidFormat"),
					strBuffer);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bBitsPerPixel"),
					pData[21]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bDefaultFrameIndex"),
					pData[22]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bAspectRatioX"),
					pData[23]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bAspectRatioY"),
					pData[24]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bmInterlaceFlags"),
					pData[25]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bCopyProtect"),
					pData[26]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bVariableSize"),
					pData[27]);
			}
			break;

		case VS_FRAME_FRAME_BASED:
			{
				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("VS Frame Based Payload Video Frame (CS_INTERFACE/VS_FRAME_FRAME_BASED)"));

				if(nDataLen < 26)
				{
					bRetVal = FALSE;
					break;
				}

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bFrameIndex"),
					pData[3]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bmCapabilities"),
					pData[4]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wWidth"),
					*((PUSHORT)&pData[5]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wHeight"),
					*((PUSHORT)&pData[7]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("dwMinBitRate"),
					*((PULONG)&pData[9]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("dwMaxBitRate"),
					*((PULONG)&pData[13]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("dwDefaultFrameInterval"),
					*((PULONG)&pData[17]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bFrameIntervalType"),
					pData[21]);

				n = pData[21];

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("dwBytesPerLine"),
					*((PULONG)&pData[22]));

				if(n)
				{
					// Discrete Frame Interval

					if(nDataLen < 38)
					{
						bRetVal = FALSE;
						break;
					}

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("dwMinFrameInterval"),
						*((PULONG)&pData[26]));

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("dwMaxFrameInterval"),
						*((PULONG)&pData[30]));

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("dwFrameIntervalStep"),
						*((PULONG)&pData[34]));
				}
				else
				{
					// Continuous Frame Interval

					if(nDataLen < (ULONG)(26 + n*4))
					{
						bRetVal = FALSE;
						break;
					}

					for(i=0; i < n; i++)
					{
						strBuffer.Format("dwFrameInterval(%d)", i+1);
						m_infoGen.GenerateTableEntry(strInfoCode,
							strBuffer,
							*((PULONG)&pData[26 + 4*i]));
					}
				}
			}
			break;

		case VS_FORMAT_DV:
			{
				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("VS DV Format (CS_INTERFACE/VS_FORMAT_DV)"));

				if(nDataLen < 9)
				{
					bRetVal = FALSE;
					break;
				}

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bFormatIndex"),
					pData[3]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("dwMaxVideoFrameBufferSize"),
					*((PULONG)&pData[4]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bFormatType"),
					pData[8]);
			}
			break;

		case VS_COLORFORMAT:
			{
				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("VS Color Format (CS_INTERFACE/VS_COLORFORMAT)"));

				if(nDataLen < 6)
				{
					bRetVal = FALSE;
					break;
				}

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bColorPrimaries"),
					pData[3]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bTransferCharacteristics"),
					pData[4]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bMatrixCoefficients"),
					pData[5]);
			}
			break;

		case VS_FRAME_VP8:
			{
				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("VS VP8 Based Payload Video Frame (CS_INTERFACE/VS_FRAME_VP8)"));

				if(nDataLen < 31)
				{
					bRetVal = FALSE;
					break;
				}

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bFrameIndex"),
					pData[3]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wWidth"),
					*((PUSHORT)&pData[4]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wHeight"),
					*((PUSHORT)&pData[6]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bmSupportedUsages"),
					*((PULONG)&pData[8]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bmCapabilities"),
					*((PUSHORT)&pData[12]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bmScalabilityCapabilities"),
					*((PULONG)&pData[14]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("dwMinBitRate"),
					*((PULONG)&pData[18]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("dwMaxBitRate"),
					*((PULONG)&pData[22]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("dwDefaultFrameInterval"),
					*((PULONG)&pData[26]));

				n = pData[30];

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bNumFrameIntervals"),
					n);

				// Frame Intervals

				if(nDataLen < (ULONG)(31 + n*4))
				{
					bRetVal = FALSE;
					break;
				}

				for(i=0; i < n; i++)
				{
					strBuffer.Format("dwFrameInterval(%d)", i+1);
					m_infoGen.GenerateTableEntry(strInfoCode,
						strBuffer,
						*((PULONG)&pData[31 + 4*i]));
				}
			}
			break;

		case VS_FORMAT_VP8:
		case VS_FORMAT_VP8_SIMULCAST:
			{
				if(nDataLen < 13)
				{
					bRetVal = FALSE;
					break;
				}

				if(videoDesc->bDescriptorSubType == VS_FORMAT_VP8)
				{
					m_infoGen.GenerateTableSeperator(strInfoCode, 
						_T("VS VP8 Format (CS_INTERFACE/VS_FORMAT_VP8)"));
				}
				else if(videoDesc->bDescriptorSubType == VS_FORMAT_VP8_SIMULCAST)
				{
					m_infoGen.GenerateTableSeperator(strInfoCode, 
						_T("VS VP8 Format Simulcast (CS_INTERFACE/VS_FORMAT_VP8_SIMULCAST)"));
				}
				else
				{
					bRetVal = FALSE;
					break;
				}

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bFormatIndex"),
					pData[3]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bNumFrameDescriptors"),
					pData[4]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bDefaultFrameIndex"),
					pData[5]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bMaxCodecConfigDelay"),
					pData[6]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bSupportedPartitionCount"),
					pData[7]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bmSupportedSyncFrameTypes"),
					pData[8]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bResolutionScaling"),
					pData[9]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bmSupportedRateControlModes"),
					pData[10]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wMaxMBperSec"),
					*((PUSHORT)&pData[11]));
			}
			break;

		case VS_FRAME_H264:
			{
				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("VS Frame H264 Based Payload Video Frame (CS_INTERFACE/VS_FRAME_H264)"));

				if(nDataLen < 44)
				{
					bRetVal = FALSE;
					break;
				}

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bFrameIndex"),
					pData[3]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wWidth"),
					*((PUSHORT)&pData[4]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wHeight"),
					*((PUSHORT)&pData[6]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wSARwidth"),
					*((PUSHORT)&pData[8]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wSARheight"),
					*((PUSHORT)&pData[10]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wProfile"),
					*((PUSHORT)&pData[12]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bLevelIDC"),
					pData[14]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wConstrainedToolset"),
					*((PUSHORT)&pData[15]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bmSupportedUsages"),
					*((PULONG)&pData[17]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bmCapabilities"),
					*((PUSHORT)&pData[21]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bmSVCCapabilities"),
					*((PULONG)&pData[23]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bmMVCCapabilities"),
					*((PULONG)&pData[27]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("dwMinBitRate"),
					*((PULONG)&pData[31]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("dwMaxBitRate"),
					*((PULONG)&pData[35]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("dwDefaultFrameInterval"),
					*((PULONG)&pData[39]));

				n = pData[43];

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bNumFrameIntervals"),
					n);

				// Frame Intervals

				if(nDataLen < (ULONG)(44 + n*4))
				{
					bRetVal = FALSE;
					break;
				}

				for(i=0; i < n; i++)
				{
					strBuffer.Format("dwFrameInterval(%d)", i+1);
					m_infoGen.GenerateTableEntry(strInfoCode,
						strBuffer,
						*((PULONG)&pData[44 + 4*i]));
				}
			}
			break;

		case VS_FORMAT_H264:
		case VS_FORMAT_H264_SIMULCAST:
			{
				if(nDataLen < 52)
				{
					bRetVal = FALSE;
					break;
				}

				if(videoDesc->bDescriptorSubType == VS_FORMAT_H264)
				{
					m_infoGen.GenerateTableSeperator(strInfoCode, 
						_T("VS H264 Format (CS_INTERFACE/VS_FORMAT_H264)"));
				}
				else if(videoDesc->bDescriptorSubType == VS_FORMAT_H264_SIMULCAST)
				{
					m_infoGen.GenerateTableSeperator(strInfoCode, 
						_T("VS H264 Format Simulcast (CS_INTERFACE/VS_FORMAT_H264_SIMULCAST)"));
				}
				else
				{
					bRetVal = FALSE;
					break;
				}

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bFormatIndex"),
					pData[3]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bNumFrameDescriptors"),
					pData[4]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bDefaultFrameIndex"),
					pData[5]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bMaxCodecConfigDelay"),
					pData[6]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bmSupportedSliceModes"),
					pData[7]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bmSupportedSyncFrameTypes"),
					pData[8]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bResolutionScaling"),
					pData[9]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bmSupportedRateControlModes"),
					pData[11]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wMaxMBperSecOneResolutionNoScalability"),
					*((PUSHORT)&pData[12]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wMaxMBperSecTwoResolutionsNoScalability"),
					*((PUSHORT)&pData[14]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wMaxMBperSecThreeResolutionsNoScalability"),
					*((PUSHORT)&pData[16]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wMaxMBperSecFourResolutionsNoScalability"),
					*((PUSHORT)&pData[18]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wMaxMBperSecOneResolutionTemporalScalability"),
					*((PUSHORT)&pData[20]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wMaxMBperSecTwoResolutionsTemporalScalablility"),
					*((PUSHORT)&pData[22]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wMaxMBperSecThreeResolutionsTemporalScalability"),
					*((PUSHORT)&pData[24]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wMaxMBperSecFourResolutionsTemporalScalability"),
					*((PUSHORT)&pData[26]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wMaxMBperSecOneResolutionTemporalQualityScalability"),
					*((PUSHORT)&pData[28]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wMaxMBperSecTwoResolutionsTemporalQualityScalability"),
					*((PUSHORT)&pData[30]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wMaxMBperSecThreeResolutionsTemporalQualityScalablity"),
					*((PUSHORT)&pData[32]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wMaxMBperSecFourResolutionsTemporalQualityScalability"),
					*((PUSHORT)&pData[34]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wMaxMBperSecOneResolutionsTemporalSpatialScalability"),
					*((PUSHORT)&pData[36]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wMaxMBperSecTwoResolutionsTemporalSpatialScalability"),
					*((PUSHORT)&pData[38]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wMaxMBperSecThreeResolutionsTemporalSpatialScalability"),
					*((PUSHORT)&pData[40]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wMaxMBperSecFourResolutionsTemporalSpatialScalability"),
					*((PUSHORT)&pData[42]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wMaxMBperSecOneResolutionFullScalability"),
					*((PUSHORT)&pData[44]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wMaxMBperSecTwoResolutionsFullScalability"),
					*((PUSHORT)&pData[46]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wMaxMBperSecThreeResolutionsFullScalability"),
					*((PUSHORT)&pData[48]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wMaxMBperSecFourResolutionsFullScalability"),
					*((PUSHORT)&pData[50]));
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

  Generate Video Control Interface Descriptor Code

ARGUMENTS:

  [IN] pData			- Points to data (If descriptor)

  [IN] nDataLen			- Data Length

  [OUT] strInfoCode		- Info Code

RETURN:

  BOOL
*/
BOOL CVidInfoGen::GetVideoControlIfCode(PUCHAR pData, ULONG nDataLen, 
										CString &strInfoCode)
{
	BOOL bRetVal = TRUE;
	PVIDEO_IF_COMMON_DESC videoDesc = (PVIDEO_IF_COMMON_DESC)pData;
	BYTE i, n, p;
	CString strBuffer;

	do
	{
		if(nDataLen < sizeof(VIDEO_IF_COMMON_DESC))
		{
			bRetVal = FALSE;
			break;
		}

		switch(videoDesc->bDescriptorSubType)
		{
		case VC_HEADER:
			{
				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("VC Interface Header (CS_INTERFACE/VC_HEADER)"));

				if(nDataLen < 12)
				{
					bRetVal = FALSE;
					break;
				}

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bcdUVC"),
					*((PUSHORT)&pData[3]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wTotalLength"),
					*((PUSHORT)&pData[5]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("dwClockFrequency"),
					*((PULONG)&pData[7]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bInCollection"),
					pData[11]);

				n = pData[11];

				if(nDataLen < (ULONG)(12 + n))
				{
					bRetVal = FALSE;
					break;
				}

				for(i=0; i < n; i++)
				{
					strBuffer.Format("baInterfaceNr(%d)", i);
					m_infoGen.GenerateTableEntry(strInfoCode,
						strBuffer, pData[12 + i]);
				}
			}
			break;

		case VC_INPUT_TERMINAL:
			{
				BOOL bCamera = FALSE;

				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("VC Input Terminal (CS_INTERFACE/VC_INPUT_TERMINAL)"));

				if(nDataLen < 8)
				{
					bRetVal = FALSE;
					break;
				}

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bTerminalID"),
					pData[3]);

				if(ITT_CAMERA == *((PUSHORT)&pData[4]))
				{
					bCamera = TRUE;
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("wTerminalType"),
						_T("ITT_CAMERA"));
				}
				else
				{
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("wTerminalType"),
						*((PUSHORT)&pData[4]));
				}

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bAssocTerminal"),
					pData[6]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("iTerminal"),
					pData[7]);

				if(bCamera)
				{
					if(nDataLen < 15)
					{
						bRetVal = FALSE;
						break;
					}

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("wObjectiveFocalLengthMin"),
						*((PUSHORT)&pData[8]));

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("wObjectiveFocalLengthMax"),
						*((PUSHORT)&pData[10]));

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("wOcularFocalLength"),
						*((PUSHORT)&pData[12]));
				}
			}
			break;

		case VC_OUTPUT_TERMINAL:
			{
				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("VC Output Terminal (CS_INTERFACE/VC_OUTPUT_TERMINAL)"));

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

		case VC_SELECTOR_UNIT:
			{
				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("VC Selector Unit (CS_INTERFACE/VC_SELECTOR_UNIT)"));

				if(nDataLen < 5)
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

				n = pData[4];

				if(nDataLen < (ULONG)(n + 6))
				{
					bRetVal = FALSE;
					break;
				}

				for(i=0; i < n; i++)
				{
					strBuffer.Format("baSourceID(%d)", i+1);
					m_infoGen.GenerateTableEntry(strInfoCode,
						strBuffer,
						pData[5 + i]);
				}

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("iSelector"),
					pData[5+i]);
			}
			break;

		case VC_PROCESSING_UNIT:
			{
				CString strTemp;

				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("VC Processing Unit (CS_INTERFACE/VC_PROCESSING_UNIT)"));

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
					_T("wMaxMultiplier"),
					*((PUSHORT)&pData[5]));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bControlSize"),
					pData[7]);

				n = pData[7];

				if(nDataLen < (ULONG)(10 + n))
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("");
				for(i=0; i < n; i++)
				{
					strTemp.Format("%X ", pData[8+i]); 
					strBuffer += strTemp;
				}
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bmControls"),
					strBuffer);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("iProcessing"),
					pData[8+n]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bmVideoStandards"),
					pData[9+n]);
			}
			break;

		case VC_EXTENSION_UNIT:
			{
				CString strTemp;

				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("VC Extension Unit (CS_INTERFACE/VC_EXTENSION_UNIT)"));

				if(nDataLen < 24)
				{
					bRetVal = FALSE;
					break;
				}

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bUnitID"),
					pData[3]);

				strBuffer = _T("");
				for(i=0; i < 16; i++)
				{
					strTemp.Format("%X ", pData[4+i]);
					strBuffer += strTemp;
				}
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("guidExtensionCode"),
					strBuffer);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bNumControls"),
					pData[20]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bNrInPins"),
					pData[21]);

				n = pData[21];
				if(nDataLen < (ULONG)(22 + n))
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("");
				for(i=0; i < n; i++)
				{
					strBuffer.Format("baSourceID(%d)", i+1); 
					m_infoGen.GenerateTableEntry(strInfoCode,
						strBuffer,
						pData[22+i]);
				}

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bControlSize"),
					pData[22+n]);

				p = pData[22+n];
				if(nDataLen < (ULONG)(22+p+n))
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("");
				for(i=0; i < p; i++)
				{
					strTemp.Format("%X ", pData[23+n+i]);
					strBuffer += strTemp;
				}
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bmControls"),
					strBuffer);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("iExtension"),
					pData[23+n+p]);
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

  Generate Video Endpoint Descriptor Code

ARGUMENTS:

  [IN] pData			- Points to data (EP descriptor)

  [IN] nDataLen			- Data Length

  [OUT] strInfoCode		- Info Code

RETURN:

  BOOL
*/
BOOL CVidInfoGen::GetVideoEndpointCode(PUCHAR pData, ULONG nDataLen, 
									   CString &strInfoCode)
{
	BOOL bRetVal = TRUE;
	PVIDEO_IF_COMMON_DESC videoDesc = (PVIDEO_IF_COMMON_DESC)pData;
	CString strBuffer;

	do
	{
		if(nDataLen < sizeof(VIDEO_IF_COMMON_DESC))
		{
			bRetVal = FALSE;
			break;
		}

		switch(videoDesc->bDescriptorSubType)
		{
		case EP_INTERRUPT:
			{
				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("VC Interrupt Endpoint (CS_ENDPOINT/EP_INTERRUPT)"));

				if(nDataLen < 5)
				{
					bRetVal = FALSE;
					break;
				}

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wMaxTransferSize"),
					*((PUSHORT)&pData[3]));
			}
			break;

		default:
			break;
		}

	}while(FALSE);

	return bRetVal;
}
