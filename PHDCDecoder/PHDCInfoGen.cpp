/***************************************************************************
*
* Copyright (C) 2004-2009 SysNucleus
*
* NAME:
*	
*	PHDCInfoGen.cpp
*
* DESCRIPTION:
*
*	Implementation of the CPHDCInfoGen Class 
*
*	Decodes Personal Healthcare Devices class specific requests
*	
*
* HISTORY: 
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	Sep 08, 2009	-	1.0	-	Dhanya		-	Initial Version
*
****************************************************************************/

#include "stdafx.h"
#include "PHDCDecoder.h"
#include "PHDCInfoGen.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

/*
DESCRIPTION:

  Creates and returns CPHDCInfoGen Instance

ARGUMENTS:

  None

RETURN:

  CPHDCInfoGen* , Points to created PHDCInfoGen instance
*/
PHDCINFOGEN_API CPHDCInfoGen* CreateDecoderInstance()
{
	return new CPHDCInfoGen;
}

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CPHDCInfoGen::CPHDCInfoGen()
{
}

CPHDCInfoGen::~CPHDCInfoGen()
{
}

void CPHDCInfoGen::Release()
{
	delete this;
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
BOOL CPHDCInfoGen::GetDeviceClassDetails(int nStyle, 
										 PUSB_CONFIGURATION_DESCRIPTOR configDesc, 
										 ULONG configDescLen, 
										 PCHAR pchInfoBuffer, 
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
			_T("Personal Healthcare Class Specific Info"));

		bRetVal = GeneratePHDCDescriptorInfo(configDesc, configDescLen, strInfoCode);
	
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
BOOL CPHDCInfoGen::GetRequestText(UCHAR byRequestType, UCHAR byRequest,
								  USHORT wValue, USHORT wIndex,
								  PUCHAR pData, ULONG nDataLen,
								  PCHAR pchReqBuffer, PUSHORT pReqBufferLen)
{
	CString strReqText;
	BOOL bRetVal = TRUE;

	do
	{
		if(byRequestType == TRANSFER_TYPE_BULKORINTERRUPT)
		{
			// Bulk In/OUT Meta-Data
			bRetVal = FALSE;
			break;
		}
		else
		{
			switch(byRequest)
			{
			case PHDC_GET_STATUS:
				strReqText = _T("Get Status");
				break;

			case PHDC_CLEAR_FEATURE:
				strReqText = _T("Clear Feature");
				break;

			case PHDC_SET_FEATURE:
				strReqText = _T("Set Feature");
				break;

			default:
				bRetVal = FALSE;
				break;			
			}

			if(!bRetVal)
			{
				break;
			}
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

  Generate Info Code for PHDC data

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
BOOL CPHDCInfoGen::GetInfoCode(int nStyle, UCHAR byRequestType, UCHAR byRequest, 
							   USHORT wValue, USHORT wIndex, BOOL in,
							   PUCHAR pData, ULONG nDataLen,
							   PCHAR pchInfoBuffer, PUSHORT pInfoBufferLen)
{
	CString strInfoCode, strBuffer, strData;
	BOOL bRetVal = TRUE;
		
	do
	{
		m_infoGen.m_nStyle = nStyle;
		strInfoCode.Empty();

		if(byRequestType == TRANSFER_TYPE_BULKORINTERRUPT)
		{
			ULONG usIndex = 0;
			BYTE bmLatencyReliability = 0;

			// META-DATA
			if(nDataLen < 16)
			{
				bRetVal = FALSE;
				break;
			}

			// Check signature

			if(0 != memcmp(pData, "PhdcQoSSignature", 16))
			{
				bRetVal = FALSE;
				break;
			}

			m_infoGen.GenerateHeaderCode(strInfoCode, _T("Meta-Data Message Preamble"));
			m_infoGen.GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));

			// Generate request details

			m_infoGen.GenerateTableEntry(strInfoCode, _T("aSignature"), "PhdcQoSSignature");
			nDataLen = nDataLen - 16;
			usIndex = 16;

			if(nDataLen < 4)
			{
				bRetVal = FALSE;
				break;
			}
			
			m_infoGen.GenerateTableEntry(strInfoCode, _T("bNumTransfers"), pData[usIndex++]);
			m_infoGen.GenerateTableEntry(strInfoCode, _T("bQoSEncodingVersion"), pData[usIndex++]);
			
			bmLatencyReliability = pData[usIndex++];
			
			if((bmLatencyReliability & 0x01) == 1)
			{
				strBuffer = _T("Low.Good");
			}
			else if((bmLatencyReliability & 0x02) == 1)
			{
				strBuffer = _T("Medium.Good");
			}				
			else if((bmLatencyReliability & 0x04) == 1)
			{
				strBuffer = _T("Medium.Better");
			}
			else if((bmLatencyReliability & 0x08) == 1)
			{
				strBuffer = _T("Medium.Best");
			}
			else if((bmLatencyReliability & 0x10) == 1)
			{
				strBuffer = _T("High.Best");
			}
			else if((bmLatencyReliability & 0x20) == 1)
			{
				strBuffer = _T("VeryHigh.Best");
			}
			else
			{
				strBuffer.Format("0x%X", bmLatencyReliability);
			}

			m_infoGen.GenerateTableEntry(strInfoCode, _T("bmLatencyReliability"), strBuffer);
			m_infoGen.GenerateTableEntry(strInfoCode, _T("bOpaqueDataSize"), pData[usIndex++]);

			nDataLen = nDataLen - 4;
			strBuffer.Empty();

			for(ULONG i=0; i < nDataLen; i++)
			{
				strData.Format("0x%X ", pData[usIndex++]);
				strBuffer.Append(strData);
			}

			m_infoGen.GenerateTableEntry(strInfoCode, _T("bOpaqueData"), strBuffer);	
			m_infoGen.GenerateTableEpilog(strInfoCode);
			
			bRetVal = TRUE;
			break;
		}
		else
		{
			switch(byRequest)
			{
			case PHDC_GET_STATUS:
				{
					m_infoGen.GenerateHeaderCode(strInfoCode, _T("GET STATUS"));
					m_infoGen.GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));

					// Generate request details

					m_infoGen.GenerateTableEntry(strInfoCode, _T("Interface"),
						wIndex);

					if(in && pData && (nDataLen == 2))
					{
						// Information Returned from a PHDC Class-defined Get Data Status Request
						strBuffer.Format("%s, %s", pData[0], pData[1]);
						m_infoGen.GenerateTableEntry(strInfoCode, _T("Endpoint bitmap"), 
							strBuffer);
					}

					m_infoGen.GenerateTableEpilog(strInfoCode);
				}
				break;

			case PHDC_SET_FEATURE:
				{
					m_infoGen.GenerateHeaderCode(strInfoCode, _T("SET_FEATURE"));
					m_infoGen.GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));

					// Generate request details

					m_infoGen.GenerateTableEntry(strInfoCode, _T("bQoSEncodingVersion"),
						HIBYTE(wValue));

					m_infoGen.GenerateTableEntry(strInfoCode, _T("Interface"),
						wIndex);

					m_infoGen.GenerateTableEpilog(strInfoCode);
				}
				break;

			case PHDC_CLEAR_FEATURE:
				{
					m_infoGen.GenerateHeaderCode(strInfoCode, _T("CLEAR_FEATURE"));
					m_infoGen.GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));

					// Generate request details

					m_infoGen.GenerateTableEntry(strInfoCode, _T("Interface"),
						wIndex);

					m_infoGen.GenerateTableEpilog(strInfoCode);
				}
				break;
			default:
				bRetVal = FALSE;
			}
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

  Generate PHDC Class Function Descriptor Info

ARGUMENTS:

  [IN] nStyle			- HTML/TEXT

  [IN] configDesc		- Pointer to PUSB_CONFIGURATION_DESCRIPTOR structure

  [IN] configDescLen	- Length of Configuration descriptor

RETURN:

  BOOL
*/
BOOL CPHDCInfoGen::GeneratePHDCDescriptorInfo(PUSB_CONFIGURATION_DESCRIPTOR configDesc, 
											  ULONG configDescLen, 
											  CString &strInfoCode)
{
	BOOL bRetVal = FALSE, bParseError = FALSE;
	PUSB_COMMON_DESCRIPTOR commonDesc = NULL;
	ULONG_PTR logDataEndAddr = NULL;
	CString strBuffer;
	ULONG nDataLen = 0;
	USHORT usIndex = 0;

	do
	{
		if(!configDesc || !configDescLen)
		{
			break;
		}

		m_infoGen.GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));			

		// Get device class info from the configuration descriptor

		commonDesc = (PUSB_COMMON_DESCRIPTOR)configDesc;
		logDataEndAddr = (ULONG_PTR)commonDesc + configDescLen;
		nDataLen = configDescLen;

		// Iterate through descriptors

		while(
			(((ULONG_PTR)commonDesc + sizeof(USB_COMMON_DESCRIPTOR)) < logDataEndAddr) &&
			(((ULONG_PTR)commonDesc + commonDesc->bLength) <= logDataEndAddr)
			)		
		{
			switch(commonDesc->bDescriptorType)
			{
			case PHDC_CLASSFUNCTION_DESCRIPTOR:
				{	
					usIndex = 0;
					strBuffer.Empty();
					PUCHAR pData = (PUCHAR)commonDesc;
					
					if(nDataLen < 4)
					{
						bParseError = TRUE;
						break;
					}
				
					m_infoGen.GenerateTableSeperator(strInfoCode, _T("PHDC Class Function Descriptor"));

					m_infoGen.GenerateTableEntry(strInfoCode, 
						_T("bLength"),
						pData[usIndex++]); 

					switch(pData[usIndex++])
					{						
					case PHDC_CLASSFUNCTION_DESCRIPTOR:
						strBuffer = "0x20 (PHDC Class Function Descriptor)";
						break;

					default:
						strBuffer.Format("0x%X (Invalid)", pData[usIndex-1]);
						break;						
					}

					m_infoGen.GenerateTableEntry(strInfoCode, _T("bDescriptorType"), strBuffer); 
		
					if(pData[usIndex] == PHDC_VENDOR)
					{
						strBuffer = _T("0x01 (PHDC_VENDOR)");
					}
					else if(pData[usIndex] == PHDC_11073_20601)
					{
						strBuffer = _T("0x02 (ISO/IEEE 11073-20601 Optimized Exchange Protocol)");
					}
					else
					{
						strBuffer.Format("0x%X (Invalid)", pData[usIndex]);
					}

					m_infoGen.GenerateTableEntry(strInfoCode, _T("bPHDCDataCode"), strBuffer); 
					usIndex++;

					m_infoGen.GenerateTableEntry(strInfoCode, _T("bmCapability"), pData[usIndex]); 
					
					m_infoGen.GenerateTableSeperatorEpilog(strInfoCode);
				}
				break;

			case PHDC_QOS_DESCRIPTOR:
				{
					PUCHAR pData = (PUCHAR)commonDesc;
					BYTE bmLatencyReliability = 0;
					usIndex = 0;
					
					if(nDataLen < 4)
					{
						bParseError = TRUE;
						break;
					}

					strBuffer.Empty();

					m_infoGen.GenerateTableSeperator(strInfoCode, _T("PHDC QOS Descriptor"));

					m_infoGen.GenerateTableEntry(strInfoCode, 
						_T("bLength"),
						pData[usIndex++]); 

					switch(pData[usIndex++])
					{
					case PHDC_QOS_DESCRIPTOR:
						strBuffer = "0x21 (PHDC QOS Descriptor)";
						break;

					default:
						strBuffer.Format("0x%X (Invalid)", pData[usIndex-1]);
						break;											
					}

					m_infoGen.GenerateTableEntry(strInfoCode, _T("bDescriptorType"), strBuffer); 

					m_infoGen.GenerateTableEntry(strInfoCode, _T("bQoSEncodingVersion"), (pData[usIndex++])); 

					bmLatencyReliability = pData[usIndex++];

					if((bmLatencyReliability & 0x01) == 1)
					{
						strBuffer = _T("Low.Good");
					}
					else if((bmLatencyReliability & 0x02) == 1)
					{
						strBuffer = _T("Medium.Good");
					}				
					else if((bmLatencyReliability & 0x04) == 1)
					{
						strBuffer = _T("Medium.Better");
					}
					else if((bmLatencyReliability & 0x08) == 1)
					{
						strBuffer = _T("Medium.Best");
					}
					else if((bmLatencyReliability & 0x10) == 1)
					{
						strBuffer = _T("High.Best");
					}
					else if((bmLatencyReliability & 0x20) == 1)
					{
						strBuffer = _T("VeryHigh.Best");
					}
					else
					{
						strBuffer.Format("0x%X", bmLatencyReliability);
					}

					m_infoGen.GenerateTableEntry(strInfoCode, _T("bmLatencyReliability"), strBuffer);
					
					m_infoGen.GenerateTableSeperatorEpilog(strInfoCode);
				}
				break;

			case PHDC_METADATA_DESCRIPTOR:
				{
					usIndex = 0;
					PUCHAR pData = (PUCHAR)commonDesc;
					CString strData;
					
					if(nDataLen < 2)
					{
						bParseError = TRUE;
						break;
					}

					strBuffer.Empty();

					m_infoGen.GenerateTableSeperator(strInfoCode, _T("PHDC Meta-Data Descriptor"));

					m_infoGen.GenerateTableEntry(strInfoCode, 
						_T("bLength"),
						pData[usIndex++]); 

					switch(pData[usIndex++])
					{
					case PHDC_QOS_DESCRIPTOR:
						strBuffer = "PHDC Meta-Data Descriptor";
						break;

					default:
						strBuffer.Format("0x%X (Invalid)", pData[usIndex-1]);
						break;											
					}

					m_infoGen.GenerateTableEntry(strInfoCode, _T("bDescriptorType"), strBuffer); 

					strBuffer.Empty();

					for(int i = 0; i < (commonDesc->bLength - 2); i++)
					{
						strData.Format("0x%X ", pData[usIndex + i]);
						strBuffer.Append(strData);
					}

					m_infoGen.GenerateTableEntry(strInfoCode, _T("bOpaqueData"), strBuffer); 

					m_infoGen.GenerateTableSeperatorEpilog(strInfoCode);
				}
				break;

			case PHDC_11073PHD_FUNCTION_DESCRIPTOR:
				{
					CString strData;
					usIndex = 0;
					BYTE bNumDevSpecs = 0;
					PUCHAR pData = (PUCHAR)commonDesc;
					
					if(nDataLen < 4)
					{
						bParseError = TRUE;
						break;
					}

					strBuffer.Empty();

					m_infoGen.GenerateTableSeperator(strInfoCode, _T("PHDC Function Extension Descriptor"));

					m_infoGen.GenerateTableEntry(strInfoCode, 
						_T("bLength"),
						pData[usIndex++]); 

					switch(pData[usIndex++])
					{
					case PHDC_11073PHD_FUNCTION_DESCRIPTOR:
						strBuffer = "0x30 (PHDC Function Extension Descriptor)";
						break;

					default:
						strBuffer.Format("0x%X (Invalid)", pData[usIndex-1]);
						break;											
					}

					m_infoGen.GenerateTableEntry(strInfoCode, _T("bDescriptorType"), strBuffer);

					// Next Byte is reserved
					usIndex++;

					bNumDevSpecs = pData[usIndex++];
					m_infoGen.GenerateTableEntry(strInfoCode, _T("bNumDevSpecs"), bNumDevSpecs);

					if((nDataLen - 4) < (ULONG)(bNumDevSpecs * 2))
					{
						bParseError = TRUE;
						break;
					}

					strBuffer.Empty();

					for(ULONG i = 0; i < bNumDevSpecs; i++)
					{
						strData.Format("0x%X ", *((PUSHORT)pData[usIndex]));
						strBuffer.Append(strData);
						usIndex+=2;
					}

					m_infoGen.GenerateTableEntry(strInfoCode, _T("wDevSpecializations"), strBuffer);					

					m_infoGen.GenerateTableSeperatorEpilog(strInfoCode);
				}
				break;

			default:
				break;			
			}

			if(bParseError == TRUE)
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
		m_infoGen.GenerateSpaceCode(strInfoCode);

	}while(FALSE);

	return bRetVal;
}