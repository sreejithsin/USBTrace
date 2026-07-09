/***************************************************************************
*
* Copyright (C) 2004-2009 SysNucleus
*
* NAME:
*	
*	CDCInfoGen.cpp
*
* DESCRIPTION:
*
*	Implementation of the CCDCInfoGen Class 
*
*	Decodes USB Communication Device Class specific requests
*	
*
* HISTORY: 
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	Jan 14, 2009	- 1.0	-	Dhanya &	-		Initial Version
*								Sreejith
*
****************************************************************************/

#include "StdAfx.h"
#include "CDCInfoGen.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

/*
DESCRIPTION:

  Creates and returns CCDCInfoGen Instance

ARGUMENTS:

  None

RETURN:

  CCDCInfoGen* , Points to created CDCInfoGen instance
*/
CDCINFOGEN_API CCDCInfoGen* CreateDecoderInstance()
{
	return new CCDCInfoGen;
}

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CCDCInfoGen::CCDCInfoGen():m_bInitialized(FALSE)
{
}

CCDCInfoGen::~CCDCInfoGen(void)
{
}

void CCDCInfoGen::Release()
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
BOOL CCDCInfoGen::Init(PUSB_CONFIGURATION_DESCRIPTOR configDesc, ULONG configDescLen, 
					   UCHAR subClassCode, UCHAR protocolCode)
{
	BOOL bRetVal = TRUE;
	ULONG_PTR logDataEndAddr = NULL;
	PUSB_COMMON_DESCRIPTOR commonDesc = NULL;
	UCHAR curInterfaceClass = 0;
	BOOL bFinishedParsing = FALSE;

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

					// Find the interrupt IN endpoint under the
					// CDC class (class code: 0x02) interface

					if((curInterfaceClass == 0x02) && \
						(USB_ENDPOINT_TYPE_INTERRUPT == \
						(endpointDesc->bmAttributes & USB_ENDPOINT_TYPE_MASK)))
					{
						// Check if IN
						if(USB_ENDPOINT_DIRECTION_IN(endpointDesc->bEndpointAddress))
						{
							m_bNotificationEndpointAddr = endpointDesc->bEndpointAddress;
							bFinishedParsing = TRUE;
						}
					}
				}
				break;
			}

			if(!bFinishedParsing && commonDesc->bLength)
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
BOOL CCDCInfoGen::GetRequestText(UCHAR byRequestType, UCHAR byRequest,
								 USHORT wValue, USHORT wIndex,
								 PUCHAR pData, ULONG nDataLen,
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
		
		// Get request name

		if(TRANSFER_TYPE_BULKORINTERRUPT == byRequestType) // Notification
		{
			if(m_bNotificationEndpointAddr != wValue) 
			{
				// Request does not belong to notification endpoint
				// Ignore
				bRetVal = FALSE;
				break;
			}

			// Data must contain setup packet (first 8 bytes)
			// followed by variable length data

			if(nDataLen < 8)
			{
				bRetVal = FALSE;
				break;
			}

			// Extract setup packet values from header

			byRequest	= pData[1];			

			bRetVal = GetNotificationNames(byRequest, strReqText);
		}
		else // Request
		{
			bRetVal = GetRequestNames(byRequest, strReqText);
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
BOOL CCDCInfoGen::GetInfoCode(int nStyle, UCHAR byRequestType, UCHAR byRequest, 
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

		if(TRANSFER_TYPE_BULKORINTERRUPT == byRequestType) // Notification
		{
			if(m_bNotificationEndpointAddr != wValue) 
			{
				// Request does not belong to notification endpoint
				// Ignore
				bRetVal = FALSE;
				break;
			}

			// Data must contain setup packet (first 8 bytes)
			// followed by variable length data

			if(nDataLen < 8)
			{
				bRetVal = FALSE;
				break;
			}

			// Extract setup packet values from header

			byRequest	= pData[1];
			wValue		= *((PUSHORT)(&pData[2]));
			wIndex		= *((PUSHORT)(&pData[4]));

			// Generate notification code

			bRetVal = GenerateNotificationCode(byRequest, wValue, wIndex, 
				pData+8, nDataLen-8, strInfoCode);			
		}
		else // Requests
		{
			// Generate request code

			bRetVal = GenerateRequestCode(byRequest, wValue, 
				wIndex, pData, nDataLen, strInfoCode);						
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

  Generate Info Code for Communication Device Class Specific Descriptors
  (CDC Class Specific Descriptors)

ARGUMENTS:

  [IN] nStyle			- HTML/TEXT

  [IN] configDesc		- Points to configuration descriptor

  [IN] configDescLen	- Configuration descriptor length

  [OUT] pchInfoBuffer	- Points to Info buffer

  [OUT] pInfoBufferLen	- Points to Info buffer length

RETURN:

  void
*/
BOOL CCDCInfoGen::GetDeviceClassDetails(int nStyle, 
        PUSB_CONFIGURATION_DESCRIPTOR configDesc, ULONG configDescLen,
        PCHAR pchInfoBuffer, PUSHORT pInfoBufferLen) 
{
	BOOL bRetVal = TRUE, bIgnoreDesc = FALSE, bParseError = FALSE;
	CString strInfoCode, strBuffer;
	ULONG_PTR logDataEndAddr = NULL;	
	PUSB_COMMON_DESCRIPTOR commonDesc = NULL;
	UCHAR bInterfaceSubClass = 0;	
	
	do
	{
		if(!m_bInitialized)
		{
			bRetVal = FALSE;
			break;
		}

		if(!configDesc || !configDescLen)
		{
			bRetVal = FALSE;
			break;
		}

		m_infoGen.m_nStyle = nStyle;
		strInfoCode.Empty();	

		m_infoGen.GenerateHeaderCode(strInfoCode, _T("CDC Class Specific Descriptors"));		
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
			case CS_INTERFACE:
				{
					PUCHAR pData = (PUCHAR)commonDesc;
					GenerateFunctionDescriptorCode(pData, commonDesc->bLength, strInfoCode);					
				}
				break;

			case CS_ENDPOINT:				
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

	}while(FALSE);

	if(bRetVal)
	{
		ULONG ulStrLen = strInfoCode.GetLength();
		USHORT usBufferLen = *pInfoBufferLen;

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

  Generate CDC Function Descriptor Code

ARGUMENTS:

  [IN] pData			- Points to data (If descriptor)

  [IN] nDataLen			- Data Length

  [OUT] strInfoCode		- Info Code

RETURN:

  BOOL
*/
BOOL CCDCInfoGen::GenerateFunctionDescriptorCode(PUCHAR pData, 
												 ULONG nDataLen, 
												 CString &strInfoCode)
{
	BOOL bRetVal = TRUE;	
	CString strBuffer;
	USHORT usIndex = 2, usCount = 0;	

	do
	{
		if(nDataLen < 3)
		{
			bRetVal = FALSE;
			break;
		}

		switch(pData[usIndex++])
		{
		case CDC_HEADER:
			{
				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("Header Functional Descriptor"));

				if(nDataLen < 5)
				{
					bRetVal = FALSE;
					break;
				}													
				
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bcdCDC"), 
					*((PUSHORT)(&pData[usIndex]))); 
				usIndex+=2;					
			}
			break;

		case CALL_MANAGEMENT:
			{
				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("Call Management Functional Descriptor"));
				
				if(nDataLen < 5)
				{
					bRetVal = FALSE;
					break;
				}
				
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bmCapabilities"), 
					pData[usIndex++]); 
				
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bDataInterface"), 
					pData[usIndex++]); 								

				//TODO- Decode bmCapabilities 
				//D0: 0 - device does not handle call
				//D0: 1 - device handles call management itself
				//D1: 0 - device sends/receives call management only over
				//		  Communication class interface
				//D1: 1 - device sends/receives call management over data class interface
			}
			break;

		case ABSTRACT_CONTROL_MANAGEMENT:
			{
				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("Abstract Control Management Functional Descriptor"));
				
				if(nDataLen < 4)
				{
					bRetVal = FALSE;
					break;
				}
				
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bmCapabilities"), 
					pData[usIndex++]); 
				
				//TODO - Decode capabilities
				//D7..D4: RESERVED (Reset to zero)
				//D3: 1 - Device supports the notification
				//Network_Connection.
				//D2: 1 - Device supports the request
				//Send_Break
				//D1: 1 - Device supports the request
				//combination of Set_Line_Coding,
				//Set_Control_Line_State,
				//Get_Line_Coding, and the notification Serial_State.
				//D0: 1 - Device supports the request combination of Set_Comm_Feature,
				//Clear_Comm_Feature,and Get_Comm_Feature.
			}
			break;

		case DIRECT_LINE_MANAGEMENT:
			{
				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("Direct Line Functional Descriptor"));
				
				if(nDataLen < 4)
				{
					bRetVal = FALSE;
					break;
				}
				
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bmCapabilities"), 
					pData[usIndex++]); 
				
				//TODO - Decode capabilities
				//D7..D3: RESERVED (Reset to zero)
				//D2: 1 - Device requires extra
				//Pulse_Setup request during pulse
				//dialing sequence to disengage
				//holding circuit. (see Section 6.2.8)
				//D1: 1 - Device supports the request
				//combination of
				//Set_Aux_Line_State,
				//Ring_Aux_Jack, and notification
				//Aux_Jack_Hook_State.
				//D0: 1 - Device supports the request
				//combination of Pulse_Setup, Send_Pulse, and Set_Pulse_Time
			}
			break;

		case TELEPHONE_RINGER:
			{
				USHORT usVolSteps = 0;

				m_infoGen.GenerateTableSeperator(strInfoCode, 
				_T("Telephone Ringer Functional Descriptor"));
			
				if(nDataLen < 5)
				{
					bRetVal = FALSE;
					break;
				}

				usVolSteps = pData[usIndex++];
				switch(usVolSteps)
				{
				case 0:					
					strBuffer.Format("256 discrete volume steps");					
					break;
				case 1:
					strBuffer.Format("1 discrete volume step");
					break;
				case 2:
					strBuffer.Format("2 discrete volume steps");
					break;
				case 3:
					strBuffer.Format("3 discrete volume steps");
					break;
				default: 
					strBuffer.Format("0x%X", usVolSteps);
					break;
				}

				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bRingerVolSteps"), 
					strBuffer); 
				
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bNumRingerPatterns"), 
					pData[usIndex++]); 			
			}
			break;

		case TELEPHONE_OPERATIONAL_MODES:
			{						
				m_infoGen.GenerateTableSeperator(strInfoCode, 
				_T("Telephone Operational Mode Functional Descriptor"));
				
				if(nDataLen < 4)
				{
					bRetVal = FALSE;
					break;
				}
				
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bmCapabilities"), 
					pData[usIndex++]); 				

				//TODO - Decode capabilities
				//D7..D3: RESERVED (Reset to zero)
				//D2: 0 - Does not support Computer Centric mode.
				//	  1 - Supports Computer Centric mode.
				//D1: 0 - Does not support Standalone mode.
				//	  1 - Supports Standalone mode.
				//D0: 0 - Does not support Simple mode.
				//	  1 - Supports Simple mode.
			}
			break;	

		case TELEPHONE_CALL_LINE_STATE_REPORTING: 
			{
				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("Telephone Call Line State Reporting Functional Descriptor"));
			
				if(nDataLen < 7)
				{
					bRetVal = FALSE;
					break;
				}

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bmCapabilities"),
					*((PULONG)&pData[usIndex]));
				usIndex += 4;
			
				//D31-D6: RESERVED (Reset to zero)
				//D5: 0 – Does not support line state change notification.
				//	  1 – Does support line state change notification.
				//D4: 0 – Cannot report dual tone multifrequency (DTMF) digits input 
				//			remotely over the telephone line.
				//	  1 – Can report DTMF digits input remotely over the telephone line.
				//D3: 0 – Reports only incoming ringing.
				//    1 – Reports incoming distinctive ringing patterns.
				//D2: 0 – Does not report caller ID.
				//    1 – Reports caller ID information.
				//D1: 0 – Reports only dialing state.
				//	  1 – Reports ringback, busy, and fast busy states.
				//D0: 0 – Reports only dialtone (does not differentiate between 
				//			normal and interrupted dialtone).
				//    1 – Reports interrupted dialtone in addition to normal dialtone.
			}
			break;

		case UNION:
			{
				usCount = 0;

				m_infoGen.GenerateTableSeperator(strInfoCode,
					_T("Union Functional Descriptor"));

				if(nDataLen < 4)
				{
					bRetVal = FALSE;
					break;
				}

				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bControlInterface"), 
					pData[usIndex++]); 

				while(usIndex < nDataLen)
				{
					strBuffer.Format("bSubordinateInterface(0x%X)", usCount++);
					m_infoGen.GenerateTableEntry(strInfoCode, 
						strBuffer,
						pData[usIndex++]); 
				}
			}
			break;

		case COUNTRY_SELECTION:
			{	
				usCount = 0;

				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("Country Selection Functional Descriptor"));

				if(nDataLen < 4)
				{
					bRetVal = FALSE;
					break;
				}

				//TODO - Parse Date field
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("iCountryCodeRelDate"), 
					pData[usIndex++]); 

				while((ULONG)(usIndex+1) < nDataLen)
				{
					strBuffer.Format("wCountryCode(0x%X)", usCount++);
					m_infoGen.GenerateTableEntry(strInfoCode, 
						strBuffer, 
						*((PUSHORT)(&pData[usIndex]))); 							
					usIndex += 2;
				}

			}
			break;

		case USB_TERMINAL:
			{		
				usCount = 0;

				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("USB Terminal Functional Descriptor"));

				if(nDataLen < 7)
				{
					bRetVal = FALSE;
					break;
				}

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bEntityId"),
					pData[usIndex++]); 
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bInInterfaceNo"), 
					pData[usIndex++]); 
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bOutInterfaceNo"),
					pData[usIndex++]); 
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bmOptions"), 
					pData[usIndex++]); 
				
				//TODO - Parse the field
				//D7..D1: RESERVED (Reset to zero)
				//D0: Protocol wrapper usage
				//		0 - No wrapper used, 1 - Wrapper used

				while(usIndex < nDataLen)
				{
					strBuffer.Format("bChildId(0x%X)", usCount++);
					m_infoGen.GenerateTableEntry(strInfoCode, 
						strBuffer, 
						pData[usIndex++]); 
				}
			}
			break;

		case NETWORK_CHANNEL_TERMINAL:
			{
				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("Network Channel Terminal Functional Descriptor"));						

				if(nDataLen < 7)
				{
					bRetVal = FALSE;
					break;
				}

				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bEntityId"), 
					pData[usIndex++]); 
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("iName"), 
					pData[usIndex++]); 
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bChannelIndex"), 
					pData[usIndex++]); 
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bPhysicalInterface"), 
					pData[usIndex++]); 			

				//TODO - Parse
				//0 – None, 1 – ISDN, 2 to 200 – RESERVED (future use),201 to 255 - Vendor specific
			}
			break;

		case PROTOCOL_UNIT:
			{
				usCount = 0;

				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("Protocol Unit Functional Descriptor"));												
				
				if(nDataLen < 5)
				{
					bRetVal = FALSE;
					break;
				}
				
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bEntityId"), 
					pData[usIndex++]); 
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bProtocol"), 
					pData[usIndex++]); 
				
				while(usIndex < nDataLen)
				{
					strBuffer.Format("bChildId(0x%X) ", usCount++);
					m_infoGen.GenerateTableEntry(strInfoCode, 
						strBuffer, 
						pData[usIndex++]); 
				}
			}
			break;

		case CDC_EXTENSION_UNIT:
			{				
				usCount = 0;

				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("Extension Unit Functional Descriptor"));												
				
				if(nDataLen < 6)
				{
					bRetVal = FALSE;
					break;
				}
				
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bEntityId"), 
					pData[usIndex++]); 
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bExtensionCode"), 
					pData[usIndex++]); 
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("iName"), 
					pData[usIndex++]); 
				
				while(usIndex < nDataLen)
				{
					strBuffer.Format("bChildId(0x%X)", usCount++);
					m_infoGen.GenerateTableEntry(strInfoCode, 
						strBuffer, 
						pData[usIndex++]); 
				}
			}
			break;

		case MULTI_CHANNEL_MANAGEMENT:
			{
				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("Multi-Channel Management Functional Descriptor"));
				
				if(nDataLen < 4)
				{
					bRetVal = FALSE;
					break;
				}
				
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bmCapabilities"), 
					pData[usIndex++]); 

				//TODO - Parse Capabilities
				//D7..D3: RESERVED (Reset to zero)
				//D2: 1 – Device supports the request Set_Unit_Parameter.
				//D1: 1 – Device supports the request Clear_Unit_Parameter.
				//D0: 1 – Device stores Unit parameters in non-volatile memory.
			}
			break;

		case CAPI_CONTROL_MANAGEMENT:
			{	
				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("CAPI Control Management Functional Descriptor"));
				
				if(nDataLen < 4)
				{
					bRetVal = FALSE;
					break;
				}
				
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bmCapabilities"), 
					pData[usIndex++]); 

				//TODO - Parse Capabilities
				//D7..D1: RESERVED (reset to zero).
				//D0: 1 – device is an Intelligent CAPI device
				//    0 – device is a Simple CAPI device						
			}
			break;

		case ETHERNET_NETWORKING:
			{
				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("Ethernet Networking Functional Descriptor"));
				
				if(nDataLen < 13)
				{
					bRetVal = FALSE;
					break;
				}
				
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("iMACAddress"), 
					pData[usIndex++]); 

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bmEthernetStatistics"),
					*((PULONG)&pData[usIndex]));
				usIndex += 4;

				m_infoGen.GenerateTableEntry(strInfoCode, 
					"wMaxSegmentSize", 
					*((PUSHORT)(&pData[usIndex]))); 							
				usIndex += 2;

				m_infoGen.GenerateTableEntry(strInfoCode, 
					"wNumberMCFilters", 
					*((PUSHORT)(&pData[usIndex]))); 							
				usIndex += 2;

				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bNumberPowerFilters"), 
					pData[usIndex++]); 
			}
			break;

		case ATM_NETWORKING:
			{
				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("ATM Networking Functional Descriptor"));
				
				if(nDataLen < 12)
				{
					bRetVal = FALSE;
					break;
				}

				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("iEndSystemIdentifier"),
					pData[usIndex++]); 

				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bmDataCapabilities"), 
					pData[usIndex++]); 

				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bmATMDeviceStatistics"), 
					pData[usIndex++]); 

				m_infoGen.GenerateTableEntry(strInfoCode, 
					"wType2MaxSegmentSize", 
					*((PUSHORT)(&pData[usIndex]))); 							
				usIndex += 2;

				m_infoGen.GenerateTableEntry(strInfoCode, 
					"wType3MaxSegmentSize", 
					*((PUSHORT)(&pData[usIndex]))); 							
				usIndex += 2;

				m_infoGen.GenerateTableEntry(strInfoCode, 
					"wMaxVC", 
					*((PUSHORT)(&pData[usIndex]))); 							
				usIndex += 2;						
			}
			break;

		case WIRELESS_HANDSET_CONTROL_MODEL:
			{
				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("Wireless Handset Control Model Functional Descriptor"));
				
				if(nDataLen < 5)
				{
					bRetVal = FALSE;
					break;
				}
				
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bcdVersion"), 
					*((PUSHORT)(&pData[usIndex]))); 							
				usIndex += 2;
			}
			break;

		case MOBILE_DIRECT_LINE_MODEL:
			{
				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("Mobile Direct Line Model Functional Descriptor"));
				
				if(nDataLen < 21)
				{
					bRetVal = FALSE;
					break;
				}
				
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bcdVersion"), 
					*((PUSHORT)(&pData[usIndex]))); 							
				usIndex += 2;

				strBuffer = _T("");
				for(usCount = 0; usCount < 16; usCount++)
				{
					CString strTemp;
					strTemp.Format("0x%X ", pData[usIndex++]);
					strBuffer += strTemp;
				}
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bGUID[16]"),
					strBuffer);
			}
			break;

		case MDLM_DETAIL:
			{				
				usCount = 0;

				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("MDLM Detail Functional Descriptor"));												
				
				if(nDataLen < 4)
				{
					bRetVal = FALSE;
					break;
				}
				
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bGuidDescriptorType"), 
					pData[usIndex++]); 
				
				strBuffer = _T("");
				while(usIndex < nDataLen)
				{
					CString strTemp;
					strTemp.Format("0x%X ", pData[usCount++]);
					strBuffer += strTemp;
				}
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bDetailData[]"), 
					strBuffer); 
			}
			break;

		case DEVICE_MANAGEMENT_MODEL:
			{
				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("Device Management Model Functional Descriptor"));
				
				if(nDataLen < 7)
				{
					bRetVal = FALSE;
					break;
				}
				
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bcdVersion"), 
					*((PUSHORT)(&pData[usIndex]))); 							
				usIndex += 2;
				
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wMaxCommand"), 
					*((PUSHORT)(&pData[usIndex]))); 							
				usIndex += 2;
			}
			break;

		case OBEX:
			{
				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("OBEX Functional Descriptor"));
				
				if(nDataLen < 5)
				{
					bRetVal = FALSE;
					break;
				}
				
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bcdVersion"), 
					*((PUSHORT)(&pData[usIndex]))); 							
				usIndex += 2;
				
			}
			break;

		case COMMAND_SET:
			{
				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("Command Set Functional Descriptor"));
				
				if(nDataLen < 22)
				{
					bRetVal = FALSE;
					break;
				}
				
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bcdVersion"), 
					*((PUSHORT)(&pData[usIndex]))); 							
				usIndex += 2;

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("iCommandSet"), 
					pData[usIndex++]); 							

				strBuffer = _T("");
				for(usCount = 0; usCount < 16; usCount++)
				{
					CString strTemp;
					strTemp.Format("0x%X ", pData[usIndex++]);
					strBuffer += strTemp;
				}
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bGUID[16]"),
					strBuffer);
			}
			break;

		case COMMAND_SET_DETAIL:
			{
				usCount = 0;

				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("Command Set Detail Functional Descriptor"));												
				
				if(nDataLen < 4)
				{
					bRetVal = FALSE;
					break;
				}
				
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bGuidDescriptorType"), 
					pData[usIndex++]); 
				
				strBuffer = _T("");
				while(usIndex < nDataLen)
				{
					CString strTemp;
					strTemp.Format("0x%X ", pData[usCount++]);
					strBuffer += strTemp;
				}
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bDetailData[]"), 
					strBuffer); 
			}
			break;

		case TELEPHONE_MODEL:
			{
				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("Telephone Control Model Functional Descriptor"));
				
				if(nDataLen < 7)
				{
					bRetVal = FALSE;
					break;
				}
				
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("bcdVersion"), 
					*((PUSHORT)(&pData[usIndex]))); 							
				usIndex += 2;
				
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("wMaxCommand"), 
					*((PUSHORT)(&pData[usIndex]))); 							
				usIndex += 2;
			}
			break;

		default:						
			{
				m_infoGen.GenerateTableSeperator(strInfoCode, 
					_T("Reserved/Undefined Functional Descriptor"));
				// TODO: Expand first 3 fields
			}
			break;	
		}

	}while(FALSE);

	return bRetVal;
}

/*
DESCRIPTION:

  Generate Class-Specific Request Code for Communication Device data

ARGUMENTS:

  [IN] byRequest	- bRequest of request

  [IN] wValue		- wValue of request

  [IN] wIndex		- wIndex of request 

  [IN] pData		- Points to request data

  [IN] nDataLen		- Request data length

  [OUT] strInfoCode	- Points to Code string

RETURN:

  BOOL
*/
BOOL CCDCInfoGen::GenerateRequestCode(UCHAR byRequest, 
							  USHORT wValue, USHORT wIndex, PUCHAR pData, 
							  ULONG nDataLen, CString& strInfoCode)
{
	BOOL retVal = TRUE;
	CString strReqName, strWValue, strWLength, strData, strDataSep;
	
	do
	{
		// Request
		retVal = GetDecodedRequest(byRequest, wValue, wIndex, pData, nDataLen, 
			strReqName, strWValue, strWLength, strData, strDataSep);
		if(retVal == FALSE)
		{
			break;
		}

		m_infoGen.GenerateHeaderCode(strInfoCode, strReqName);
		m_infoGen.GenerateTableProlog(strInfoCode, 
			_T("Parameter"), _T("Value"));

		// wValue
		if(!strWValue.IsEmpty())
		{
			ParseString(strInfoCode, strWValue, wValue, TRUE);
		}

		// Interface
		m_infoGen.GenerateTableEntry(strInfoCode, _T("Interface"), wIndex);

		// wLength
		if(!strWLength.IsEmpty())
		{
			m_infoGen.GenerateTableEntry(strInfoCode,
				strWLength, nDataLen);
		}

		// Data 

		if(!strDataSep.IsEmpty())
		{
			m_infoGen.GenerateTableSeperator(strInfoCode, strDataSep);
		}

		if(!strData.IsEmpty())
		{
			ParseString(strInfoCode, strData, 0, FALSE);
		}

		m_infoGen.GenerateTableEpilog(strInfoCode);
	}
	while(FALSE);

	return retVal;
}

/*
DESCRIPTION:

  Get request name from request code 
  (Eg: "SEND_ENCAPSULATED_COMMAND", "SET_COMM_FEATURE" etc)

ARGUMENTS:

  [IN] byRequest	- bRequest of request

  [OUT] strReqName	- Request name

RETURN:

  BOOL
*/
BOOL CCDCInfoGen::GetRequestNames(UCHAR byRequest, CString& strReqName)
{
	BOOL bRetVal = TRUE;

	strReqName.Empty();
	
	switch(byRequest)
	{
	case SEND_ENCAPSULATED_COMMAND:
		{
			strReqName = _T("SEND_ENCAPSULATED_COMMAND");				
		}
		break;

	case GET_ENCAPSULATED_RESPONSE:
		{
			strReqName = _T("GET_ENCAPSULATED_RESPONSE");					
		}
		break;

	case SET_COMM_FEATURE:
		{
			strReqName = _T("SET_COMM_FEATURE");			
		}
		break;
	
	case GET_COMM_FEATURE:
		{
			strReqName = _T("GET_COMM_FEATURE");			
		}
		break;

	case CLEAR_COMM_FEATURE:
		{
			strReqName = _T("CLEAR_COMM_FEATURE");			
		}
		break;

	case SET_AUX_LINE_STATE:
		{
			strReqName = _T("SET_AUX_LINE_STATE");		
		}
		break;

	case SET_HOOK_STATE:
		{
			strReqName = _T("SET_HOOK_STATE");			
		}
		break;

	case PULSE_SETUP:
		{
			strReqName = _T("PULSE_SETUP");
		}
		break;

	case SEND_PULSE:
		{
			strReqName = _T("SEND_PULSE");
		}
		break;

	case SET_PULSE_TIME:
		{
			strReqName = _T("SET_PULSE_TIME");
		}
		break;

	case RING_AUX_JACK:
		{
			strReqName = _T("RING_AUX_JACK");
		}
		break;

	case SET_LINE_CODING:
		{
			strReqName = _T("SET_LINE_CODING");
		}
		break;
	
	case GET_LINE_CODING:
		{
			strReqName = _T("GET_LINE_CODING");
		}
		break;
	
	case SET_CONTROL_LINE_STATE:
		{
			strReqName = _T("SET_CONTROL_LINE_STATE");
		}
		break;
	
	case SEND_BREAK:
		{
			strReqName = _T("SEND_BREAK");
		}
		break;

	case SET_RINGER_PARMS:
		{
			strReqName = _T("SET_RINGER_PARMS");
		}
		break;
	
	case GET_RINGER_PARMS:
		{
			strReqName = _T("GET_RINGER_PARMS");
		}
		break;

	case SET_OPERATION_PARMS:
		{
			strReqName = _T("SET_OPERATION_PARMS");
		}
		break;
	
	case GET_OPERATION_PARMS:
		{
			strReqName = _T("GET_OPERATION_PARMS");
		}
		break;

	case SET_LINE_PARMS:
		{
			strReqName = _T("SET_LINE_PARMS");
		}
		break;
	
	case GET_LINE_PARMS:
		{
			strReqName = _T("GET_LINE_PARMS");
		}
		break;

	case DIAL_DIGITS:
		{
			strReqName = _T("DIAL_DIGITS");	
		}
		break;
	
	case SET_UNIT_PARAMETER:
		{
			strReqName = _T("SET_UNIT_PARAMETER");
		}
		break;
		
	case GET_UNIT_PARAMETER:
		{
			strReqName = _T("GET_UNIT_PARAMETER");
		}
		break;

	case CLEAR_UNIT_PARAMETER:
		{
			strReqName = _T("CLEAR_UNIT_PARAMETER");
		}
		break;
	
	case GET_PROFILE:
		{
			strReqName = _T("GET_PROFILE");	
		}
		break;
	
	case SET_ETHERNET_MULTICAST_FILTERS:
		{
			strReqName = _T("SET_ETHERNET_MULTICAST_FILTERS");
		}
		break;
	
	case SET_ETHERNET_POWER_MANAGEMENT_PATTERNFILTER:
		{
			strReqName = _T("SET_ETHERNET_POWER_MANAGEMENT_PATTERN_FILTER");
		}
		break;

	case GET_ETHERNET_POWER_MANAGEMENT_PATTERNFILTER:
		{
			strReqName = _T("GET_ETHERNET_POWER_MANAGEMENT_PATTERN_FILTER");
		}
		break;

	case SET_ETHERNET_PACKET_FILTER:
		{
			strReqName = _T("SET_ETHERNET_PACKET_FILTER");
		}
		break;

	case GET_ETHERNET_STATISTIC:
		{
			strReqName = _T("GET_ETHERNET_STATISTIC");
		}
		break;

	case SET_ATM_DATA_FORMAT:
		{
			strReqName = _T("SET_ATM_DATA_FORMAT");
		}
		break;

	case GET_ATM_DEVICE_STATISTICS:
		{
			strReqName = _T("GET_ATM_DEVICE_STATISTICS");
		}
		break;

	case SET_ATM_DEFAULT_VC:
		{
			strReqName = _T("SET_ATM_DEFAULT_VC");	
		}
		break;

	case GET_ATM_VC_STATISTICS:
		{
			strReqName = _T("GET_ATM_VC_STATISTICS");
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

  Get request decoded string from request code 
  (Eg: "SEND_ENCAPSULATED_COMMAND", "SET_COMM_FEATURE" etc)

ARGUMENTS:

  [IN] byRequest	- bRequest of request

  [IN] wValue		- wValue of request

  [IN] wIndex		- wIndex of request 

  [IN] pData		- Points to request data

  [IN] nDataLen		- Request data length

  [OUT] strReqName	- Request name

  [OUT] strWValue	- wValue name

  [OUT] strWLength	- DataLength name

  [OUT] strData		- Data name
 
  [OUT] strDataSep	- Data Name as a seperator

RETURN:

  BOOL
*/
BOOL CCDCInfoGen::GetDecodedRequest(UCHAR byRequest, USHORT wValue, USHORT wIndex,
									PUCHAR pData, ULONG nDataLen, CString& strReqName,
									CString& strWValue, CString& strWLength, 
									CString& strData, CString& strDataSep)
{
	CString strBuffer;
	BOOL bRetVal = TRUE;
	USHORT index = 0;

	strReqName.Empty();
	strWValue.Empty();
	strWLength.Empty();
	strData.Empty();
	strDataSep.Empty();

	switch(byRequest)
	{
	case SEND_ENCAPSULATED_COMMAND:
		{
			strReqName = _T("SEND_ENCAPSULATED_COMMAND");	
			strWLength = _T("Data length");
			strData	   = _T("Control Protocol-based command");
		}
		break;

	case GET_ENCAPSULATED_RESPONSE:
		{
			strReqName = _T("GET_ENCAPSULATED_RESPONSE");		
			strWLength = _T("Data length");
			strData	   = _T("Protocol-dependent data");
		}
		break;

	case SET_COMM_FEATURE:
	case GET_COMM_FEATURE:	
	case CLEAR_COMM_FEATURE:
		{
			strWValue  = _T("Feature Selector");			

			if(byRequest == SET_COMM_FEATURE)
			{
				strReqName	= _T("SET_COMM_FEATURE");
				strWLength	= _T("Length of State Data");
				strDataSep	= _T("State");
			}
			else if(byRequest == GET_COMM_FEATURE)
			{
				strReqName	= _T("GET_COMM_FEATURE");
				strWLength	= _T("Length of Status Data");
				strDataSep	= _T("Status");	
			}
			else if(byRequest == CLEAR_COMM_FEATURE)
			{
				strReqName = _T("CLEAR_COMM_FEATURE");
			}

			switch(wValue)
			{
			case 0x00:
				{
					strWValue.Append("?0x00(RESERVED)");					
				}
				break;

			case 0x01:
				{
					strWValue.Append("?0x01(ABSTRACT_STATE)");	

					if((byRequest == SET_COMM_FEATURE || \
						byRequest == GET_COMM_FEATURE) && \
						(nDataLen > 1))
					{						
						if((pData[0] & 0x01)  == 0)
						{
							strData.Format("Idle Setting?Endpoints will \
								continue to accept/offer data");				
						}
						else
						{
							strData.Format("Idle Setting?All of the endpoints \
								    will not accept data");				
						}

						if((pData[0] & 0x02)  == 0)
						{
							strData.Append(">Data Multiplexed State?Disabled");				
						}
						else
						{
							strData.Append(">Data Multiplexed State?Enabled");				
						}
					}
				}
				break;

			case 0x02:
				{
					strWValue.Append("?0x02(COUNTRY_SETTING)");				

					if((byRequest == SET_COMM_FEATURE || \
						byRequest == GET_COMM_FEATURE) && \
						(nDataLen > 1))
					{
							strData.Format("Country Code?0x%X, 0x%X", pData[0], pData[1]);	
					}
				}
				break;

			default:
				{
					strWValue.Format("Feature Selector?0x%X(UNKNOWN)",wValue);									
				}
				break;
			}
		}
		break;

	case SET_AUX_LINE_STATE:
		{
			strReqName = _T("SET_AUX_LINE_STATE");

			if(wValue == 0)
			{
				strWValue  = _T("State?Connect");		
			}
			else if(wValue == 1)
			{
				strWValue  = _T("State?Disconnect");		
			}
			else
			{
				strWValue.Format("State?0x%X(UNKNOWN)", wValue);
			}
		}
		break;

	case SET_HOOK_STATE:
		{
			strReqName = _T("SET_HOOK_STATE");
			strWValue  = _T("Relay Config");

			switch(wValue)
			{
			case 0x00:
				{
					strWValue.Append("?0x00(ON_HOOK)");					
				}
				break;

			case 0x01:
				{
					strWValue.Append("?0x01(OFF_HOOK)");				
				}
				break;

			case 0x02:
				{
					strWValue.Append("?0x02(SNOOPING)");				
				}
				break;

			default:
				{
					strWValue.Format("Relay Config?0x%X(UNKNOWN)",wValue);									
				}
				break;
			}
		}
		break;

	case PULSE_SETUP:
		{
			strReqName = _T("PULSE_SETUP");
			strWValue  = _T("Enable/Disable");
		}
		break;

	case SEND_PULSE:
		{
			strReqName = _T("SEND_PULSE");
			strWValue  = _T("Cycles");
		}
		break;

	case SET_PULSE_TIME:
		{
			strReqName = _T("SET_PULSE_TIME");
			strWValue  = _T("Timing");
		}
		break;

	case RING_AUX_JACK:
		{
			strReqName = _T("RING_AUX_JACK");
			strWValue  = _T("Number of Rings");
		}
		break;

	case SET_LINE_CODING:	
	case GET_LINE_CODING:
		{
			ULONG dteRate = 0;	
	
			if(byRequest == GET_LINE_CODING)
			{
				strReqName = _T("GET_LINE_CODING");	
			}
			else
			{
				strReqName = _T("SET_LINE_CODING");
			}

			index = 0;
			strWLength = _T("Size of line coding structure");
			strDataSep = _T("Line Coding Structure");
			
			if(nDataLen >= 7)
			{
				dteRate = *((PULONG)(&pData[index]));
				strData.Format("dwDTERate?0x%X", dteRate);				
				index+= 4;
				
				strBuffer.Format(">bCharFormat?%d", pData[index]);
				strData.Append(strBuffer);

				switch(pData[index++])
				{
				case 0:
					strData.Append("(1 stop bit)");				
					break;

				case 1:
					strData.Append("(1.5 stop bits)");				
					break;

				case 2:
					strData.Append("(2 stop bits)");				
					break;

				default:					
					strBuffer.Format("0x%X(UNKNOWN)", pData[index-1]);
					strData.Append(strBuffer);
					break;
				}					

				strBuffer.Format(">bParityType?%d", pData[index]);
				strData.Append(strBuffer);

				switch(pData[index++])
				{
				case 0:
					strData.Append("(None)");				
					break;

				case 1:
					strData.Append("(Odd)");				
					break;

				case 2:
					strData.Append("(Even)");				
					break;
				
				case 3:
					strData.Append("(Mark)");				
					break;

				case 4:
					strData.Append("(Space)");				
					break;

				default:					
					strData.Append("(Unknown)");
					break;
				}		
				
				strBuffer.Format(">bDataBits?0x%X", pData[index++]);
				strData.Append(strBuffer);							
			}
		}
		break;
	
	case SET_CONTROL_LINE_STATE:
		{
			strReqName = _T("SET_CONTROL_LINE_STATE");
			strWValue.Format("Control Signal Bitmap?0x%X", wValue);

			if((wValue & 0x01) == 0)
			{
				strWValue.Append("(DTE is not Present");					
			}
			else
			{
				strWValue.Append("(DTE is Present");					
			}

			if((wValue & 0x02) == 0)
			{
				strWValue.Append(", Deactivate carrier)");					
			}
			else
			{
				strWValue.Append(", Activate carrier)");					
			}
		}
		break;
	
	case SEND_BREAK:
		{
			strReqName = _T("SEND_BREAK");
			strWValue  = _T("Duration of Break");
		}
		break;

	case SET_RINGER_PARMS:
	case GET_RINGER_PARMS:
		{
			index = 0;

			if(byRequest == SET_RINGER_PARMS)
			{
				strReqName = _T("SET_RINGER_PARMS");
			}
			else
			{
				strReqName = _T("GET_RINGER_PARMS");
			}

			strWLength = _T("Length");			
						
			if(nDataLen >= 4)
			{
				strDataSep = _T("Ringer Configuration bitmap");		
				strData.Format("Ringer Pattern Type?0x%X", pData[index++]);
				strBuffer.Format(">Ringer Volume Setting?%d", pData[index++]);
				strData.Append(strBuffer);
				index++;
				
				if((pData[index++] & 0x80) == 0)
				{
					strData.Append(">Does Ringer Exist?No");
				}
				else
				{
					strData.Append(">Does Ringer Exist?Yes");
				}	
			}
		}
		break;

	case SET_OPERATION_PARMS:
		{
			strReqName = _T("SET_OPERATION_PARMS");
			strWValue  = _T("Operation Mode");

			switch(wValue)
			{
			case 0x00:
				{
					strWValue.Append("?0x00(Simple Mode)");					
				}
				break;

			case 0x01:
				{
					strWValue.Append("?0x01(Standalone Mode)");				
				}
				break;

			case 0x02:
				{
					strWValue.Append("?0x02(Host Centric Mode)");				
				}
				break;

			default:
				{
					strWValue.Format("Operation Mode?0x%X(UNKNOWN)",wValue);									
				}
				break;
			}
		}
		break;
	
	case GET_OPERATION_PARMS:
		{
			USHORT opMode	= 0;

			strReqName = _T("GET_OPERATION_PARMS");		
			strWLength = _T("Length");
			strData	   = _T("Operation Mode");	

			if(nDataLen >= 2)
			{
				opMode	= *((PUSHORT)(&pData[0]));
				switch(opMode)
				{
				case 0x00:
					{
						strData.Append("?0x00(Simple Mode)");					
					}
					break;

				case 0x01:
					{
						strData.Append("?0x01(Standalone Mode)");				
					}
					break;

				case 0x02:
					{
						strData.Append("?0x02(Host Centric Mode)");				
					}
					break;

				default:
					{
						strData.Format("Operation Mode?0x%X(UNKNOWN)",opMode);									
					}
					break;
				}
			}
		}
		break;

	case SET_LINE_PARMS:
		{
			strReqName = _T("SET_LINE_PARMS");
			strWValue  = _T("Lines State Change");
			strWLength = _T("Length of Data");

			switch(wValue)
			{
			case 0x00:
				{
					strWValue.Append("?0x00(Drop the active call on the line)");					
				}
				break;

			case 0x01:
				{
					strWValue.Append("?0x01(Start a new call on the line)");				
				}
				break;

			case 0x02:
				{
					strWValue.Append("?0x02(Apply ringing to the line)");				
				}
				break;

			case 0x03:
				{
					strWValue.Append("?0x03(Remove ringing from the line)");				
				}
				break;

			case 0x04:
				{
					strWValue.Append("?0x04(Switch to a specific call on the line)");				
				}
				break;

			default:
				{
					strWValue.Format("Line State Change Value?0x%X(UNKNOWN)",wValue);									
				}
				break;
			}
		}
		break;
	
	case GET_LINE_PARMS:
		{
			USHORT	wLen = 0, count = 0;
			ULONG	ulLineParam = 0;
			index = 0;
			
			strReqName	= _T("GET_LINE_PARMS");	
			strWLength	= _T("Size of Structure");
			strDataSep	= _T("Line Status Information structure");		

			if(nDataLen < 10)
			{
				break;
			}

			wLen	= *((PUSHORT)(&pData[index]));
			index += 2;
			strData.Format("wLength?0x%X", wLen);

			ulLineParam	= *((PULONG)(&pData[index]));
			index += 4;
			strBuffer.Format(">dwRingerBitmap?0x%X", ulLineParam);
			strData.Append(strBuffer);

			// Line State BitMap

			ulLineParam	= *((PULONG)(&pData[index]));			
			strBuffer.Format(">dwLineState?0x%X", ulLineParam); 
			strData.Append(strBuffer);
			strBuffer.Format(">Active call Index?0x%X", pData[index]);
			strData.Append(strBuffer);

			if((pData[index+3] & 0x80) == 0)
			{
				strData.Append(">Active Flag?0(No Activity on the Line)");
			}
			else
			{
				strData.Append(">Active Flag?1(Line is active)");
			}

			index += 4;
			while((ULONG)(index+4) <= nDataLen)
			{
				ulLineParam	= *((PULONG)(&pData[index]));			
				strBuffer.Format(">dwCallState(%d)?0x%X", count++, ulLineParam);
				strData.Append(strBuffer);

				strData.Append(">Call state value");

				switch(pData[index])
				{
				case 0x00:
					strData.Append("?0x0(Call is idle)");
					break;

				case 0x01:
					strData.Append("?0x01(Typical dial tone)");
					break;
				
				case 0x02:
					strData.Append("?0x02(Interrupted dial tone)");
					break;

				case 0x03:
					strData.Append("?0x03(Dialling is in progress)");
					break;
				
				case 0x04:
					strData.Append("?0x04(Ringback)");
					
					if(pData[index + 1] == 0)
					{
						strData.Append(">Call State Change Value?0(Normal)");
					}
					else if(pData[index + 1] == 1)
					{
						strData.Append(">Call State Change Value?1(Busy)");
					}
					else if(pData[index + 1] == 2)
					{
						strData.Append(">Call State Change Value?2(Fast Busy)");
					}
					else if(pData[index + 1] > 2 && pData[index + 1] < 255)
					{
						strData.Append(">Call State Change Value?Reserved");
					}
					else if(pData[index + 1] == 255)
					{
						strData.Append(">Call State Change Value?255(Unknown Ringback type)");						
					}
					break;
				
				case 0x05:
					strData.Append("?Connected");
					
					if(pData[index + 1] == 0)
					{
						strData.Append(">Call State Change Value?0(Voice Connection)");
					}
					else if(pData[index + 1] == 1)
					{
						strData.Append(">Call State Change Value?1(Answering machine connection)");
					}
					else if(pData[index + 1] == 2)
					{
						strData.Append(">Call State Change Value?2(Fax machine connection)");
					}
					else if(pData[index + 1] == 3)
					{
						strData.Append(">Call State Change Value?3(Data Modem connection)");
					}
					else if(pData[index + 1] > 3 && pData[index + 1] < 255)
					{
						strData.Append(">Call State Change Value?Reserved");
					}
					else if(pData[index + 1] == 255)
					{
						strData.Append(">Call State Change Value?255(Unknown Connection type)");
					}
					break;
				
				case 0x06:					
					strData.Append("?Incoming call");
					strBuffer.Format(">Ringing Pattern?0x%X (Ringing Pattern %d)", pData[index+1], pData[index+1]+1);
					strData.Append(strBuffer);					
					break;

				default:
					strData.Append("?Unknown");
					break;				
				}

				if((pData[index+3] & 0x80) == 0)
				{
					strData.Append(">Active flag?0(No Active call)");
				}
				else
				{
					strData.Append(">Active flag?1(Call is active)");
				}

				index+=4;
			}
		}
		break;

	case DIAL_DIGITS:
		{
			strReqName = _T("DIAL_DIGITS");		
			strWLength = _T("Length of Dialing String");
			strData	   = _T("Dialing string");	

			//TODO - Characters in a Dialing can be decoded
		}
		break;
	
	case SET_UNIT_PARAMETER:	
	case GET_UNIT_PARAMETER:
	case CLEAR_UNIT_PARAMETER:
		{
			if(byRequest == GET_UNIT_PARAMETER)
			{
				strReqName = _T("GET_UNIT_PARAMETER");								
			}
			else if(byRequest == CLEAR_UNIT_PARAMETER)
			{
					strReqName = _T("CLEAR_UNIT_PARAMETER");								
			}
			else if(byRequest == SET_UNIT_PARAMETER)
			{
				strReqName = _T("SET_UNIT_PARAMETER");
			}

			strWLength	= _T("Length of Unit Parameter");
			strData		= _T("Unit Parameter");			
			strWValue.Format("Unit Parameter Structure?0x%X (bEntityId - 0x%X, \
							 bParameterIndex - 0x%X", wValue, (wValue & 0xFF00) >> 8, \
							 wValue & 0xFF);			
		}		
		break;

	case GET_PROFILE:
		{
			strReqName = _T("GET_PROFILE");	
			strWLength = _T("Length");
			strData	   = _T("Profile Information");
		}
		break;
	
	case SET_ETHERNET_MULTICAST_FILTERS:
		{
			strReqName = _T("SET_ETHERNET_MULTICAST_FILTERS");
			strWValue  = _T("Number of filters");
			strWLength = _T("Length");
			strData	   = _T("Multicast address list");
		}
		break;
	
	case SET_ETHERNET_POWER_MANAGEMENT_PATTERNFILTER:
		{
			strReqName = _T("SET_ETHERNET_POWER_MANAGEMENT_PATTERN_FILTER");
			strWValue  = _T("Filter number");
			strWLength = _T("Size of structure");
			strData	   = _T("Power management pattern filter structure");

			//TODO - Power Management Pattern Filter Structure
		}
		break;

	case GET_ETHERNET_POWER_MANAGEMENT_PATTERNFILTER:
		{
			strReqName = _T("GET_ETHERNET_POWER_MANAGEMENT_PATTERN_FILTER");
			strWValue  = _T("Filter number");
			strWLength = _T("Length");			
			strData	   = _T("Pattern active boolean");

			if(nDataLen > 1)
			{
				USHORT activeBool	= *((PUSHORT)(&pData[0]));
				strData.Format("Pattern active boolean?0x%X", activeBool);

				if(activeBool == 0x0000)
				{
					strData.Append("(No Pattern Set/ Prior attempt to set \
								   the filter failed)");
				}
				else if(activeBool == 0x0001)
				{
					strData.Append("(Active pattern set)");
				}
			}
		}
		break;

	case SET_ETHERNET_PACKET_FILTER:
		{
			strReqName = _T("SET_ETHERNET_PACKET_FILTER");
			strWValue  = _T("Packet Filter Bitmap");

			if((wValue & 0x01) == 0)
			{
				strWValue.Append("?PACKET_TYPE_PROMISCUOUS - Disabled");					
			}
			else
			{
				strWValue.Append("?PACKET_TYPE_PROMISCUOUS - All frames are forwarded upto the host");					
			}

			if((wValue & 0x02) == 0)
			{
				strWValue.Append("?PACKET_TYPE_ALL_MULTICAST - Disabled");					
			}
			else
			{
				strWValue.Append("?PACKET_TYPE_ALL_MULTICAST - All multicast frames are forwarded upto the host");					
			}

			if((wValue & 0x04) == 0)
			{
				strWValue.Append("?PACKET_TYPE_DIRECTED - Disabled");					
			}
			else
			{
				strWValue.Append("?PACKET_TYPE_DIRECTED - Directed packets are forwarded upto the host");					
			}

			if((wValue & 0x08) == 0)
			{
				strWValue.Append("?PACKET_TYPE_BROADCAST - Disabled");					
			}
			else
			{
				strWValue.Append("?PACKET_TYPE_BROADCAST - All broadcast packets are forwarded upto the host");					
			}

			if((wValue & 0x10) == 0)
			{
				strWValue.Append("?PACKET_TYPE_MULTICAST - Disabled");					
			}
			else
			{
				strWValue.Append("?PACKET_TYPE_MULTICAST - All multicast packets are forwarded upto the host");					
			}
		}
		break;

	case GET_ETHERNET_STATISTIC:
		{
			strReqName = _T("GET_ETHERNET_STATISTIC");
			strWValue  = _T("FeatureSelector");
			strWLength = _T("Length");
			strData	   = _T("Statistic Data");

			switch(wValue)
			{
			case 0x00:
				{
					strWValue.Append("?0x00(RESERVED)");					
				}
				break;

			case 0x01:
				{
					strWValue.Append("?0x01(XMIT_OK)");				
				}
				break;

			case 0x02:
				{
					strWValue.Append("?0x02(RCV_OK)");				
				}
				break;

			case 0x03:
				{
					strWValue.Append("?0x03(XMIT_ERROR)");				
				}
				break;

			case 0x04:
				{
					strWValue.Append("?0x04(RCV_ERROR)");				
				}
				break;

			case 0x05:
				{
					strWValue.Append("?0x05(RCV_NO_BUFFER)");				
				}
				break;

			case 0x06:
				{
					strWValue.Append("?0x06(DIRECTED_BYTES_XMIT)");				
				}
				break;

			case 0x07:
				{
					strWValue.Append("?0x07(DIRECTED_FRAMES_XMIT)");				
				}
				break;

			case 0x08:
				{
					strWValue.Append("?0x08(MULTICAST_BYTES_XMIT)");				
				}
				break;
				
			case 0x09:
				{
					strWValue.Append("?0x09(MULTICAST_FRAMES_XMIT)");				
				}
				break;
				
			case 0x0A:
				{
					strWValue.Append("?0x0A(BROADCAST_BYTES_XMIT)");				
				}
				break;
				
			case 0x0B:
				{
					strWValue.Append("?0x0B(BROADCAST_FRAMES_XMIT)");				
				}
				break;
				
			case 0x0C:
				{
					strWValue.Append("?0x0C(DIRECTED_BYTES_RCV)");				
				}
				break;
				
			case 0x0D:
				{
					strWValue.Append("?0x0D(DIRECTED_FRAMES_RCV)");				
				}
				break;

			case 0x0E:
				{
					strWValue.Append("?0x0E(MULTICAST_BYTES_RCV)");				
				}
				break;

			case 0x0F:
				{
					strWValue.Append("?0x0F(MULTICAST_FRAMES_RCV)");				
				}
				break;

			case 0x10:
				{
					strWValue.Append("?0x10(BROADCAST_BYTES_RCV)");				
				}
				break;

			case 0x11:
				{
					strWValue.Append("?0x11(BROADCAST_FRAMES_RCV)");				
				}
				break;
				
			case 0x12:
				{
					strWValue.Append("?0x12(RCV_CRC_ERROR)");				
				}				
				break;

			case 0x13:
				{
					strWValue.Append("?0x13(TRANSMIT_QUEUE_LENGTH)");				
				}				
				break;

			case 0x14:
				{
					strWValue.Append("?0x14(RCV_ERROR_ALIGNMENT)");				
				}	
				break;

			case 0x15:
				{
					strWValue.Append("?0x15(XMIT_ONE_COLLISION)");				
				}
				break;

			case 0x16:
				{
					strWValue.Append("?0x16(XMIT_MORE_COLLISIONS)");				
				}
				break;
			
			case 0x17:
				{
					strWValue.Append("?0x17(XMIT_DEFERRED)");				
				}
				break;
			
			case 0x18:
				{
					strWValue.Append("?0x18(XMIT_MAX_COLLISIONS)");				
				}
				break;
				
			case 0x19:
				{
					strWValue.Append("?0x19(RCV_OVERRUN)");				
				}
				break;
			
			case 0x1A:
				{
					strWValue.Append("?0x1A(XMIT_UNDERRUN)");				
				}
				break;
			
			case 0x1B:
				{
					strWValue.Append("?0x1B(XMIT_HEARTBEAT_FAILURE)");				
				}
				break;

			case 0x1C:
				{
					strWValue.Append("?0x1C(XMIT_TIMES_CRS_LOST)");				
				}
				break;
			
			case 0x1D:
				{
					strWValue.Append("?0x1D(XMIT_LATE_COLLISIONS)");				
				}
				break;
			
			default:
				{
					strWValue.Format("Statistics Feature Selector?0x%X(UNKNOWN)",wValue);									
				}
				break;
			}
		}
		break;

	case SET_ATM_DATA_FORMAT:
		{
			strReqName = _T("SET_ATM_DATA_FORMAT");
			strWValue  = _T("Data Format");

			switch(wValue)
			{
			case 0x01:
				{
					strWValue.Append("?0x01(Type 1 format)");				
				}
				break;

			case 0x02:
				{
					strWValue.Append("?0x02(Type 2 format)");				
				}
				break;

			case 0x03:
				{
					strWValue.Append("?0x03(Type 3 format)");				
				}
				break;

			default:
				{
					strWValue.Format("Data Format?0x%X(UNKNOWN)",wValue);									
				}
				break;
			}
		}
		break;

	case GET_ATM_DEVICE_STATISTICS:
		{
			strReqName = _T("GET_ATM_DEVICE_STATISTICS");
			strWValue  = _T("Feature Selector");
			strWLength = _T("Length");
			strData	   = _T("Statistic Data");

			switch(wValue)
			{			
			case 0x00:
				{
					strWValue.Append("?0x00(Reserved)");				
				}
				break;

			case 0x01:
				{
					strWValue.Append("?0x01(US_CELLS_SENT)");				
				}
				break;

			case 0x02:
				{
					strWValue.Append("?0x02(DS_CELLS_RECEIVED)");				
				}
				break;

			case 0x03:
				{
					strWValue.Append("?0x03(DS_CELLS_USB_CONGESTION)");				
				}
				break;

			case 0x04:
				{
					strWValue.Append("?0x04(DS_CELLS_AAL5_CRC_ERROR)");				
				}
				break;

			case 0x05:
				{
					strWValue.Append("?0x05(DS_CELLS_HEC_ERROR)");				
				}
				break;
			
			case 0x06:
				{
					strWValue.Append("?0x06(DS_CELLS_HEC_ERROR_CORRECTED)");				
				}
				break;

			default:
				{
					strWValue.Format("Feature Selector?0x%X(UNKNOWN)",wValue);									
				}
				break;
			}
		}
		break;

	case SET_ATM_DEFAULT_VC:
		{
			strReqName = _T("SET_ATM_DEFAULT_VC");	
			strWLength = _T("Length");
			strData	   = _T("VPI/VCI");		
		}
		break;

	case GET_ATM_VC_STATISTICS:
		{
			strReqName = _T("GET_ATM_VC_STATISTICS");
			strWValue  = _T("FeatureSelector");
			strWLength = _T("Length");
			strData	   = _T("Statistic Data");

			switch(wValue)
			{			
			case 0x00:
				{
					strWValue.Append("?0x00(Reserved)");				
				}
				break;

			case 0x01:
				{
					strWValue.Append("?0x01(VC_US_CELLS_SENT)");				
				}
				break;

			case 0x02:
				{
					strWValue.Append("?0x02(VC_DS_CELLS_RECEIVED)");				
				}
				break;
			
			default:
				{
					strWValue.Format("ATM VC Selector?0x%X(UNKNOWN)",wValue);									
				}
				break;
			}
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

  Generate Class-Specific Notification Code for Communication Device data

ARGUMENTS:

  [IN] bNotification	- bRequest of request

  [IN] wValue			- wValue of request

  [IN] wIndex			- wIndex of request

  [IN] pData			- Points to request data

  [IN] nDataLen			- Request data length

  [OUT] strInfoCode		- Points to Code string

RETURN:

  BOOL
*/
BOOL CCDCInfoGen::GenerateNotificationCode(UCHAR bNotification, 
							  USHORT wValue, USHORT wIndex, 
							  PUCHAR pData, ULONG nDataLen,
							  CString& strInfoCode)
{
	BOOL retVal = TRUE;
	CString strNotificationName, strWValue;
	CString strWLength, strData, strDataSep;	

	do
	{
		// Notification

		retVal = GetDecodedNotification(bNotification, wValue, wIndex, 
			pData, nDataLen, strNotificationName, 
			strWValue, strWLength, strData, strDataSep);
		if(retVal == FALSE)
		{
			break;
		}

		m_infoGen.GenerateHeaderCode(strInfoCode, strNotificationName);
		m_infoGen.GenerateTableProlog(strInfoCode, 
			_T("Parameter"), _T("Value"));

		m_infoGen.GenerateTableEntry(strInfoCode,_T("Notification"), 
			strNotificationName);

		// wValue
		if(!strWValue.IsEmpty())
		{
			ParseString(strInfoCode, strWValue, wValue, TRUE);
		}

		// Interface
		m_infoGen.GenerateTableEntry(strInfoCode,_T("Interface"), wIndex);

		// wLength
		if(!strWLength.IsEmpty())
		{
			m_infoGen.GenerateTableEntry(strInfoCode,
				strWLength, nDataLen);
		}

		// Data 

		if(!strDataSep.IsEmpty())
		{
			m_infoGen.GenerateTableSeperator(strInfoCode, strDataSep);
		}

		if(!strData.IsEmpty())
		{
			ParseString(strInfoCode, strData, 0, FALSE);
		}

		m_infoGen.GenerateTableEpilog(strInfoCode);
	}
	while(FALSE);

	return retVal;
}

/*
DESCRIPTION:

  Get Notification name from Notification code
  (Eg: "NETWORK_CONNECTION", "RESPONSE_AVAILABLE" etc)

ARGUMENTS:

  [IN] bNotification			- bNotification of request

  [OUT] strNotificationName		- Notification Name 
  
RETURN:

  BOOL
*/
BOOL CCDCInfoGen::GetNotificationNames(UCHAR bNotification, CString& strNotificationName)
{
	BOOL bRetVal = TRUE;

	strNotificationName.Empty();

	switch(bNotification)
	{	

	case NETWORK_CONNECTION:
		{
			strNotificationName = _T("NETWORK_CONNECTION");				
		}
		break;

	case RESPONSE_AVAILABLE:
		{
			strNotificationName = _T("RESPONSE_AVAILABLE");				
		}
		break;

	case AUX_JACK_HOOK_STATE:
		{
			strNotificationName = _T("AUX_JACK_HOOK_STATE");							
		}
		break;

	case RING_DETECT:
		{
			strNotificationName = _T("RING_DETECT");				
		}
		break;

	case SERIAL_STATE:
		{
			strNotificationName = _T("SERIAL_STATE");							
		}
		break;

	case CALL_STATE_CHANGE:
		{
			strNotificationName = _T("CALL_STATE_CHANGE");				
		}
		break;

	case LINE_STATE_CHANGE:
		{
			strNotificationName = _T("LINE_STATE_CHANGE");		
		}
		break;

	case CONNECTION_SPEED_CHANGE:
		{
			strNotificationName = _T("CONNECTION_SPEED_CHANGE");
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

  Get Decoded Notification from Notification code
  (Eg: "NETWORK_CONNECTION", "RESPONSE_AVAILABLE" etc)

ARGUMENTS:

  [IN] bNotification			- bNotification of request

  [IN] wValue					- wValue

  [IN] wIndex					- wIndex

  [IN] pData					- Data

  [IN] nDataLen					- Data Length

  [OUT] strNotificationName		- Notification Name 

  [OUT] strWValue				- WValue Name 

  [OUT] strWLength				- Length Field Name 

  [OUT] strData					- Data field name

  [OUT] strDataSep				- Data Name as seperator

RETURN:

  BOOL
*/
BOOL CCDCInfoGen::GetDecodedNotification(UCHAR bNotification, USHORT wValue, 
										 USHORT wIndex, PUCHAR pData, 
										 ULONG nDataLen, 
										 CString& strNotificationName,
										 CString& strWValue, CString& strWLength,
										 CString& strData, CString& strDataSep)
{
	BOOL bRetVal = TRUE;
	CString strBuffer;

	strNotificationName.Empty();
	strWValue.Empty();
	strWLength.Empty();
	strData.Empty();
	strDataSep.Empty();

	switch(bNotification)
	{
	case NETWORK_CONNECTION:
		{
			strNotificationName = _T("NETWORK_CONNECTION");	
			strWValue  = _T("Connection Status");			

			switch(wValue)
			{			
			case 0x00:
				{
					strWValue.Append("?0x00(Disconnect)");				
				}
				break;

			case 0x01:
				{
					strWValue.Append("?0x01(Connected)");				
				}
				break;
			
			default:
				{
					strWValue.Format("Connection Status?0x%X(Invalid)",wValue);									
				}
				break;
			}
		}
		break;

	case RESPONSE_AVAILABLE:
		{
			strNotificationName = _T("RESPONSE_AVAILABLE");				
		}
		break;

	case AUX_JACK_HOOK_STATE:
		{
			strNotificationName = _T("AUX_JACK_HOOK_STATE");				
			strWValue  = _T("Hook State");

			if(wValue == 0)
			{
				strWValue.Append("?0x00(On Hook)");				
			}
			else if(wValue == 1)
			{
				strWValue.Append("?0x01(Off Hook)");				
			}
			else
			{
				strWValue.Format("Hook State?0x%X(Invalid)",wValue);
			}
		}
		break;

	case RING_DETECT:
		{
			strNotificationName = _T("RING_DETECT");				
		}
		break;

	case SERIAL_STATE:
		{
			USHORT stateBmp;
			
			strNotificationName	= _T("SERIAL_STATE");				
			strWLength			= _T("Data Length");			

			if(nDataLen < 2)
			{
				break;
			}
			
			stateBmp = *((PUSHORT)(&pData[0]));
			strDataSep = _T("UART State bitmap");

			strData.Format("bRxCarrier?%d", !(stateBmp&0x01));
			strBuffer.Format(">bTxCarrier?%d", !(stateBmp&0x02));
			strData.Append(strBuffer);
			strBuffer.Format(">bBreak?%d", !(stateBmp&0x04));
			strData.Append(strBuffer);
			strBuffer.Format(">bRingSignal?%d", !(stateBmp&0x08));
			strData.Append(strBuffer);
			strBuffer.Format(">bFraming?%d", !(stateBmp&0x10));
			strData.Append(strBuffer);
			strBuffer.Format(">bParity?%d", !(stateBmp&0x20));
			strData.Append(strBuffer);
			strBuffer.Format(">bOverRun?%d", !(stateBmp&0x40));			
			strData.Append(strBuffer);
		}
		break;

	case CALL_STATE_CHANGE:
		{
			BYTE callIndex		= 0;
			strNotificationName = _T("CALL_STATE_CHANGE");							
			strWLength			= _T("Data Length");
			strData				= _T("Call state change additional info");
			
			strWValue.Format("Call Index?%d", (wValue & 0xF0) >> 8);
			strWValue.Append(">Call State Change Value");
			
			switch(wValue & 0x0F)
			{			
			case 0x00:
				{
					strWValue.Append("?0x00(RESERVED)");				
				}
				break;

			case 0x01:
				{
					strWValue.Append("?0x01(Call has become idle)");				
				}
				break;

			case 0x02:
				{
					strWValue.Append("?0x02(Dialing)");				
				}
				break;
			
			case 0x03:
				{
					strWValue.Append("?0x03(Ringback)");	

					if(nDataLen > 0)
					{
						if(pData[0] == 0)
						{
							strData.Append("?Normal");
						}
						else if(pData[0] == 1)
						{
							strData.Append("?Busy");
						}
						else if(pData[0] == 2)
						{
							strData.Append("?Fast Busy");
						}	
						else if(pData[0] > 2 && pData[0] < 255)
						{
							strData.Append("?Reserved");
						}
						else if(pData[0] == 255)
						{
							strData.Append("?255(Unknown ringback type)");
						}
					}
				}
				break;
			
			case 0x04:
				{
					strWValue.Append("?0x04(Connected)");				
					if(nDataLen > 0)
					{
						if(pData[0] == 0)
						{
							strData.Append("?Voice connection");
						}
						else if(pData[0] == 1)
						{
							strData.Append("?Answering machine connection");
						}
						else if(pData[0] == 2)
						{
							strData.Append("?Fax machine connection");
						}
						else if(pData[0] == 3)
						{
							strData.Append("?Data modem connection");
						}
						else if(pData[0] > 3 && pData[0] < 255)
						{
							strData.Append("?Reserved");
						}
						else 
						{
							strData.Append("Unknown connection type");
						}
					}
				}
				break;
			
			case 0x05:
				{
					USHORT index = 0;

					strWValue.Append("?0x05(Incoming Call)");									
					
					if(nDataLen >= 4)
					{
						strDataSep	= _T("Incoming call extra data");
						
						if(pData[index] < 4)
						{
							strData.Format("Ringing Pattern?Ringing Pattern %d", pData[index]+1);
						}
						else
						{
							strData.Format("Ringing Pattern?Reserved");
						}
					}
				}
				break;
			
			default:
				{
					strWValue.Format("Call State Change Value?0x%X(UNKNOWN)", 
						wValue);									
				}
				break;
			}
		}
		break;

	case LINE_STATE_CHANGE:
		{
			strNotificationName = _T("LINE_STATE_CHANGE");							
			strWValue = _T("Line State Change Value");
			strWLength = _T("Length of Data");
			strData    = _T("Line State structure");

			switch(wValue)
			{			
			case 0x00:
				{
					strWValue.Append("?0x00(Line has become idle)");				
				}
				break;

			case 0x01:
				{
					strWValue.Append("?0x01(Line connected to hold position)");				
				}
				break;

			case 0x02:
				{
					strWValue.Append("?0x02(Hook-switch has gone off hook)");				
				}
				break;
			
			case 0x03:
				{
					strWValue.Append("?0x03(Hook-switch has gone on hook)");				
				}
				break;
			
			default:
				{
					strWValue.Format("Line State Change Value?0x%X(Invalid)",wValue);									
				}
				break;
			}
		}
		break;

	case CONNECTION_SPEED_CHANGE:
		{
			strNotificationName = _T("CONNECTION_SPEED_CHANGE");							
			strWLength = _T("Data Length");

			if(nDataLen > 7)
			{
				ULONG usbBitRate, dsBitRate;

				usbBitRate	= *((PULONG)&pData[0]);
				dsBitRate	= *((PULONG)&pData[4]);

				strData.Format("Connection Speed Change Structure?USBBITRate - 0x%X,\
							  DSBitRate - 0x%X", usbBitRate, dsBitRate);				
			}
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

  Parse the string and create corresponding Table entry   

ARGUMENTS:

  [OUT] strInfoCode		- Info Code

  [IN] strValue			- String to be parsed

  [IN] value			- Value 

  [IN] isValue			- Is value wValue or Data ?
  
RETURN:

  BOOL
*/
BOOL CCDCInfoGen::ParseString(CString& strInfoCode, CString strValue, 
							  USHORT value, BOOL isValue)
{
	BOOL bEndLoop = FALSE;
	CString strTmpField, strTmpValue;
	int len, index;

	while(!bEndLoop)
	{
		len = strValue.GetLength();

		index = strValue.Find(_T('?'));

		if(index >= 0)
		{
			strTmpField = strValue.Left(index);

			int index2	= strValue.Find(_T('>'));
			if(index2 >= 0)
			{
				strTmpValue	= strValue.Mid(index+1, index2-(index+1));
				strValue	= strValue.Right(len-(index2+1));
			}
			else
			{
				strTmpValue	= strValue.Right(len-(index+1));					
				bEndLoop	= TRUE;	 
			}
			
			m_infoGen.GenerateTableEntry(strInfoCode,
				strTmpField, strTmpValue);		
		}
		else
		{
			if(isValue)
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					strValue, value);
			}
			else
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					strValue, _T("See Data Buffer"));
			
			}

			bEndLoop = TRUE;
		}
	}

	return TRUE;
}