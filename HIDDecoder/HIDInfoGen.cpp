/***************************************************************************
*
* Copyright (C) 2004-2014 SysNucleus
*
* NAME:
*	
*	HIDInfoGen.cpp
*
* DESCRIPTION:
*
*	Implementation of the CHIDInfoGen Class 
*
*	Parses and generates information for HID reports
*	
*
* HISTORY: 
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	Apr 25, 2007	-	1.0	-	Sreejith	-	Initial Version
*
*	Nov 7, 2008		-	1.0.1-	Dhanya		-	Implemented GetDeviceClassDetails
*
*	Sep 23, 2014	-	1.1	-	Sreejith	-	Updated Usage Strings (Hut1_12v2.pdf)
*
****************************************************************************/

#include "stdafx.h"
#include "HIDDecoder.h"
#include "InfoGen.h"
#include "HIDInfoGen.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

/*
DESCRIPTION:

  Creates and returns CHIDInfoGen Instance

ARGUMENTS:

  None

RETURN:

  CHIDInfoGen* , Points to created HIDInfoGen instance
*/
HIDINFOGEN_API CHIDInfoGen* CreateDecoderInstance()
{
	return new CHIDInfoGen;
}

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CHIDInfoGen::CHIDInfoGen()
{
	m_bDeviceOpened = FALSE;
}

CHIDInfoGen::~CHIDInfoGen()
{
	CloseDevice();
}

void CHIDInfoGen::Release()
{
	delete this;
}

/*
DESCRIPTION:

  Open an HID device

ARGUMENTS:

  [IN] VendorID			- VID of the device

  [IN] ProductID		- PID of the device

  [IN] pchSerialNumber	- Serial Number of the device

RETURN:

  BOOL
*/
BOOL CHIDInfoGen::OpenDevice(unsigned int VendorID, unsigned int ProductID, PCHAR pchSerialNumber)
{
	// Close if already opened

	if(m_bDeviceOpened)
	{
		m_hidDevice.CloseDevice();
	}

	// Code modified in V1.0.3.9 to include device serial number while
	// opening device

	// Find and open device

	if(pchSerialNumber)
	{
		m_bDeviceOpened = m_hidDevice.FindDevice(VendorID, ProductID, pchSerialNumber);
	}
	else
	{
		m_bDeviceOpened = m_hidDevice.FindDevice(VendorID, ProductID);
	}

	return m_bDeviceOpened;
}

/*
DESCRIPTION:

  Close an already opened HID device

ARGUMENTS:

  None

RETURN:

  None
*/
void CHIDInfoGen::CloseDevice()
{
	if(m_bDeviceOpened)
	{
		m_hidDevice.CloseDevice();

		m_bDeviceOpened = FALSE;
	}
}

/*
DESCRIPTION:

  Generate Info Code for HID Report

ARGUMENTS:

  [IN] ReportType	- Type of report (Input, Output, Feature)

  [IN] Report		- Report buffer

  [IN] ReportLength	- Report length

  [OUT] strInfoCode	- Display Code

RETURN:

  BOOL
*/
BOOL CHIDInfoGen::GetReportInfoCode(HIDP_REPORT_TYPE ReportType, UCHAR ReportID,
								  PUCHAR Report, ULONG ReportLength, 
								  CString& strInfoCode)
{
	int i = 0;
	BOOL bRetVal = FALSE, bNextItem;
	HID_ITEM_DATA itemData = {0};
	
	USHORT nReportLength = 0;
	PCHAR pReportBuffWithID = NULL;

	do
	{
		if(!m_bDeviceOpened || !ReportLength)
		{
			break;
		}

		// Get report length from capabilities 

		nReportLength = m_hidDevice.GetReportLenFromCapab(ReportType);

		if(nReportLength == (ReportLength+1))
		{
			// Report ID is missing.
			// Allocate new report buffer with ID

			pReportBuffWithID = (PCHAR)malloc(nReportLength);

			if(!pReportBuffWithID)
			{
				break;
			}

			memcpy(pReportBuffWithID+1, Report, ReportLength);

			pReportBuffWithID[0] = ReportID;
		}
		else if(nReportLength != ReportLength)
		{
			// Error: Report length mismatch. 
			break;
		}
		else
		{
			pReportBuffWithID = (PCHAR)Report;
		}

		// Unpack report

		bRetVal = m_hidDevice.UnPackReportToHidData(ReportType, 
			pReportBuffWithID, nReportLength);

		if(!bRetVal)
		{
			break;
		}

		m_infoGen.GenerateTableProlog(strInfoCode, _T("Usage"), _T("Value"));

		// Get each item details
		do
		{
			bNextItem = m_hidDevice.GetItemData(ReportType, &itemData, i);

			if(bNextItem)
			{
				CString strUsage,strUsagePage;				

				GetUsageStrings(&itemData, strUsagePage, strUsage);				
				strUsagePage=strUsagePage+"/"+strUsage;
				
				// Generate item entry
				if(itemData.IsButton)
				{
					m_infoGen.GenerateTableEntry(strInfoCode,
						strUsagePage, (itemData.RawValue)?_T("ON"):_T("OFF"));
				}
				else
				{
					m_infoGen.GenerateTableEntry(strInfoCode, 
						strUsagePage, itemData.RawValue);
				}

				i++;
			}

		}while(bNextItem);		

		// Failed, if no items in the report
		if(0 == i)
		{
			bRetVal = FALSE;
			break;
		}

		m_infoGen.GenerateTableEpilog(strInfoCode);

	}while(FALSE);

	if(pReportBuffWithID && ((ULONG_PTR)pReportBuffWithID != (ULONG_PTR)Report))
	{
		free(pReportBuffWithID);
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
BOOL CHIDInfoGen::GetRequestText(UCHAR byRequestType, UCHAR byRequest,
								 USHORT wValue, USHORT wIndex,
								 PUCHAR pData, ULONG nDataLen,
								 PCHAR pchReqBuffer, PUSHORT pReqBufferLen)
{
	CString strReqText;
	BOOL bRetVal = TRUE;

	switch(byRequest)
	{
	case GET_REPORT:
		strReqText = _T("GetReport");
		break;
		
	case GET_IDLE:
		strReqText = _T("GetIdle");
		break;
		
	case GET_PROTOCOL:
		strReqText = _T("GetProtocol");
		break;
		
	case SET_REPORT:
		strReqText = _T("SetReport");
		break;
		
	case SET_IDLE:
		strReqText = _T("SetIdle");
		break;
		
	case SET_PROTOCOL:
		strReqText = _T("SetProtocol");
		break;

	default:
		bRetVal = FALSE;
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

  Generate Info Code for HID data

ARGUMENTS:

  [IN] nStyle		- HTML/TEXT

  [IN] byRequestType- bmRequestType

  [IN] byRequest	- bRequest of request

  [IN] wValue		- wValue of request

  [IN] wIndex		- wIndex of request

  [IN] in			- Incoming or not

  [IN] pData		- Points to request data

  [IN] nDataLen		- Request data length

  [OUT] pchInfoBuffer		- Info buffer

  [IN][OUT] pInfoBufferLen	- Info buffer length	

RETURN:

  void
*/
BOOL CHIDInfoGen::GetInfoCode(int nStyle, UCHAR byRequestType, UCHAR byRequest, 
							  USHORT wValue, USHORT wIndex, BOOL in,
							  PUCHAR pData, ULONG nDataLen,
							  PCHAR pchInfoBuffer, PUSHORT pInfoBufferLen)
{
	BOOL bRetVal = TRUE;
	CString strInfoCode;

	do
	{
		m_infoGen.m_nStyle = nStyle;

		strInfoCode.Empty();

		if(0 == byRequest)
		{
			// Input report at bulk in endpoint

			m_infoGen.GenerateHeaderCode(strInfoCode, _T("HID Report"));

			bRetVal = GetReportInfoCode(HidP_Input, 0, pData, nDataLen, strInfoCode);

			break;
		}

		switch(byRequest)
		{
		case GET_REPORT:
			{
				UCHAR uReportType, uReportID;
				CString strReportType;

				m_infoGen.GenerateHeaderCode(strInfoCode, _T("GET_REPORT"));
				m_infoGen.GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));

				// Generate request details

				uReportType = HIBYTE(wValue);
				uReportID = LOBYTE(wValue);

				switch(uReportType)
				{
				case 01:
					strReportType = _T("Input");
					break;

				case 02:
					strReportType = _T("Output");
					break;

				case 03:
					strReportType = _T("Feature");
					break;

				default:
					strReportType.Format("%d", uReportType);
					break;
				}

				m_infoGen.GenerateTableEntry(strInfoCode, _T("Report Type"), 
					strReportType);

				m_infoGen.GenerateTableEntry(strInfoCode, _T("Report ID"),
					uReportID);

				m_infoGen.GenerateTableEntry(strInfoCode, _T("Interface"),
					wIndex);

				m_infoGen.GenerateTableEpilog(strInfoCode);

				m_infoGen.GenerateSpaceCode(strInfoCode);

				// Generate report details

				if(in && pData && nDataLen && m_bDeviceOpened)
				{
					bRetVal = GetReportInfoCode((HIDP_REPORT_TYPE)uReportType, uReportID, 
						pData, nDataLen, strInfoCode);
				}
			}
			break;
			
		case GET_IDLE:
			{
				UCHAR uReportID;

				m_infoGen.GenerateHeaderCode(strInfoCode, _T("GET_IDLE"));
				m_infoGen.GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));

				// Generate request details

				uReportID = LOBYTE(wValue);

				m_infoGen.GenerateTableEntry(strInfoCode, _T("Report ID"),
					uReportID);

				m_infoGen.GenerateTableEntry(strInfoCode, _T("Interface"),
					wIndex);

				if(in && pData && nDataLen)
				{
					m_infoGen.GenerateTableEntry(strInfoCode, _T("Idle Rate"),
						pData[0]);
				}

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;
			
		case GET_PROTOCOL:
			{
				m_infoGen.GenerateHeaderCode(strInfoCode, _T("GET_PROTOCOL"));
				m_infoGen.GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));

				// Generate request details

				m_infoGen.GenerateTableEntry(strInfoCode, _T("Interface"),
					wIndex);

				if(in && pData && nDataLen)
				{
					CString strProtocol;

					switch(pData[0])
					{
					case 0:
						strProtocol = _T("Boot Protocol");
						break;

					case 1:
						strProtocol = _T("Report Protocol");
						break;

					default:
						strProtocol.Format("0x%X", pData[0]);
					}

					m_infoGen.GenerateTableEntry(strInfoCode, _T("Protocol"),
						strProtocol);
				}

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;
			
		case SET_REPORT:
			{
				UCHAR uReportType, uReportID;
				CString strReportType;

				m_infoGen.GenerateHeaderCode(strInfoCode, _T("SET_REPORT"));
				m_infoGen.GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));

				// Generate request details

				uReportType = HIBYTE(wValue);
				uReportID = LOBYTE(wValue);

				switch(uReportType)
				{
				case 01:
					strReportType = _T("Input");
					break;

				case 02:
					strReportType = _T("Output");
					break;

				case 03:
					strReportType = _T("Feature");
					break;

				default:
					strReportType.Format("%d", uReportType);
					break;
				}

				m_infoGen.GenerateTableEntry(strInfoCode, _T("Report Type"), 
					strReportType);

				m_infoGen.GenerateTableEntry(strInfoCode, _T("Report ID"),
					uReportID);

				m_infoGen.GenerateTableEntry(strInfoCode, _T("Interface"),
					wIndex);

				m_infoGen.GenerateTableEpilog(strInfoCode);

				m_infoGen.GenerateSpaceCode(strInfoCode);

				// Generate report details

				if(!in && pData && nDataLen && m_bDeviceOpened)
				{
					bRetVal = GetReportInfoCode((HIDP_REPORT_TYPE)uReportType, uReportID, 
						pData, nDataLen, strInfoCode);
				}
			}
			break;
			
		case SET_IDLE:
			{
				UCHAR uReportID;
				UCHAR uIdleRate;

				m_infoGen.GenerateHeaderCode(strInfoCode, _T("SET_IDLE"));
				m_infoGen.GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));

				// Generate request details

				uReportID = LOBYTE(wValue);
				uIdleRate = HIBYTE(wValue);

				m_infoGen.GenerateTableEntry(strInfoCode, _T("Report ID"),
					uReportID);

				m_infoGen.GenerateTableEntry(strInfoCode, _T("Interface"),
					wIndex);

				m_infoGen.GenerateTableEntry(strInfoCode, _T("Idle Rate"),
					uIdleRate);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;
			
		case SET_PROTOCOL:
			{
				CString strProtocol;

				m_infoGen.GenerateHeaderCode(strInfoCode, _T("SET_PROTOCOL"));
				m_infoGen.GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));

				// Generate request details

				m_infoGen.GenerateTableEntry(strInfoCode, _T("Interface"),
					wIndex);

				switch(wValue)
				{
				case 0:
					strProtocol = _T("Boot Protocol");
					break;

				case 1:
					strProtocol = _T("Report Protocol");
					break;

				default:
					strProtocol.Format("0x%X", pData[0]);
				}

				m_infoGen.GenerateTableEntry(strInfoCode, _T("Protocol"),
					strProtocol);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		default:
			bRetVal = FALSE;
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

  Generate HID Descriptor Info

ARGUMENTS:

  [IN] nStyle			- HTML/TEXT

  [IN] configDesc		- Pointer to PUSB_CONFIGURATION_DESCRIPTOR structure

  [IN] configDescLen	- Length of Configuration descriptor

RETURN:

  BOOL
*/
BOOL CHIDInfoGen::GenerateHIDDescriptorInfo(PUSB_CONFIGURATION_DESCRIPTOR configDesc,
											ULONG configDescLen, 
											CString &strInfoCode)
{
	ULONG_PTR logDataEndAddr = NULL;
	PUSB_COMMON_DESCRIPTOR commonDesc = NULL;	
	USHORT usIndex = 0;
	ULONG nDataLen = 0;
	BOOL bRetVal = FALSE, bParseError = FALSE;
	
	do
	{
		if(!configDesc || !configDescLen)
		{
			UT_LOG("[CHIDInfoGen::GenerateHIDDescriptorInfo] error : incorrect input parameters \n");
			break;
		}

		m_infoGen.GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));
		m_infoGen.GenerateTableSeperator(strInfoCode, _T("HID Descriptor"));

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
			case CS_HID:
				{					
					UCHAR ucNumDesc = 0;
					CString strBuffer, strTemp;
					PUCHAR pData = (PUCHAR)commonDesc;
					
					if(nDataLen < 6)
					{
						bParseError = TRUE;
						break;
					}
					nDataLen = nDataLen - 6;
					
					m_infoGen.GenerateTableEntry(strInfoCode, 
						_T("bLength"),
						pData[usIndex++]); 

					switch(pData[usIndex++])
					{						
					case CS_HID:
						strBuffer = "HID Descriptor";
						break;
					case CS_REPORT:
						strBuffer = "Report Descriptor";
						break;
					case CS_PHYSICAL:
						strBuffer = "Physical Descriptor";
						break;
					default:
						strBuffer = "Reserved/Undefined";
						break;						
					}

					m_infoGen.GenerateTableEntry(strInfoCode, _T("bDescriptorType"), strBuffer); 	
					m_infoGen.GenerateTableEntry(strInfoCode, _T("bcdHID"), *((PUSHORT)(&pData[usIndex]))); 
					usIndex+=2;
					m_infoGen.GenerateTableEntry(strInfoCode, _T("bCountryCode"),pData[usIndex++]); 	
					ucNumDesc = pData[usIndex];
					m_infoGen.GenerateTableEntry(strInfoCode, _T("bNumDescriptors"),pData[usIndex++]); 	

					if(nDataLen < (ULONG)(ucNumDesc * 3))
					{
						bParseError = TRUE;
						UT_LOG("[CHIDInfoGen::GenerateHIDDescriptorInfo] parse error ! \n");
						break;
					}

					nDataLen = nDataLen - (ucNumDesc * 3);

					for(USHORT i = 0; i < ucNumDesc ; i++)
					{
						switch(pData[usIndex++])
						{						
						case 0x21:
							strBuffer = "HID Descriptor";
							break;
						case 0x22:
							strBuffer = "Report Descriptor";
							break;
						case 0x23:
							strBuffer = "Physical Descriptor";
							break;
						default:
							strBuffer.Format("Undefined (0x%X)", pData[usIndex-1]);
							break;						
						}

						strTemp.Format("bDescriptorType(%d)", i+1);
						m_infoGen.GenerateTableEntry(strInfoCode, strTemp, strBuffer);

						strTemp.Format("wDescriptorLength(%d)", i+1);
						m_infoGen.GenerateTableEntry(strInfoCode, strTemp, *((PUSHORT)(&pData[usIndex]))); 
						usIndex+=2;						
					}					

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
		m_infoGen.GenerateSpaceCode(strInfoCode);

	}while(FALSE);
	
	return bRetVal;
}

/*
DESCRIPTION:

  Generate Info Code for HID Device Button Control 

ARGUMENTS:

  [IN] pHidButtonCaps		- Pointer to HID_BUTTON_CAPS structure

  [IN] usNumButtonCaps		- Number of Button controls 

RETURN:

  VOID
*/
CString CHIDInfoGen::DisplayButtonCaps(PHIDP_BUTTON_CAPS pHidButtonCaps, 
									   USHORT usNumButtonCaps)
{
	CString strInfoCode, strUsagePage, strUsage;
	
	strInfoCode.Empty();		
	strUsagePage.Empty();
	strUsage.Empty();
	
	m_infoGen.GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));
	m_infoGen.GenerateTableSeperator(strInfoCode, _T("HID Button Capabilities"));

	for(USHORT i = 0; i < usNumButtonCaps; i++)
	{
		HID_ITEM_DATA itemData;
		CString strBuffer;
		BOOL bRetStatus = FALSE;

		strBuffer.Format("Button  #%d", i);							
		m_infoGen.GenerateTableSeperator(strInfoCode, strBuffer);

		itemData.Usage = NULL;
		itemData.UsagePage = pHidButtonCaps[i].UsagePage;
		bRetStatus = GetUsageStrings(&itemData, strUsagePage, strUsage);

		if(bRetStatus == TRUE)
		{
			m_infoGen.GenerateTableEntry(strInfoCode, _T("Usage Page"), 
										strUsagePage);
			strUsagePage.Empty();
		}
		else
		{
			m_infoGen.GenerateTableEntry(strInfoCode, _T("Usage Page"), 
										pHidButtonCaps[i].UsagePage);								
		}

		m_infoGen.GenerateTableEntry(strInfoCode, _T("Report ID "), 
									pHidButtonCaps[i].ReportID);
		m_infoGen.GenerateTableEntry(strInfoCode, _T("IsAlias"), 
									(pHidButtonCaps[i].IsAlias)?"Yes":"No");
		m_infoGen.GenerateTableEntry(strInfoCode, _T("BitField"), 
									pHidButtonCaps[i].BitField);
		m_infoGen.GenerateTableEntry(strInfoCode, _T("LinkCollection"), 
									pHidButtonCaps[i].LinkCollection);
		m_infoGen.GenerateTableEntry(strInfoCode, _T("LinkUsage"), 
									pHidButtonCaps[i].LinkUsage);
		m_infoGen.GenerateTableEntry(strInfoCode, _T("LinkUsagePage"), 
									pHidButtonCaps[i].LinkUsagePage);
		m_infoGen.GenerateTableEntry(strInfoCode, _T("IsRange"), 
									(pHidButtonCaps[i].IsRange)?"Yes":"No");							
		m_infoGen.GenerateTableEntry(strInfoCode, _T("IsStringRange"), 
									(pHidButtonCaps[i].IsStringRange)?"Yes":"No");
		m_infoGen.GenerateTableEntry(strInfoCode, _T("IsDesignatorRange"), 
									(pHidButtonCaps[i].IsDesignatorRange)?"Yes":"No");
		m_infoGen.GenerateTableEntry(strInfoCode, _T("IsAbsolute"), 
									(pHidButtonCaps[i].IsAbsolute)?"Yes":"No");		

		if(pHidButtonCaps[i].IsRange == TRUE)
		{
			m_infoGen.GenerateTableEntry(strInfoCode, _T("Usage Min"), 
										pHidButtonCaps[i].Range.UsageMin);
			m_infoGen.GenerateTableEntry(strInfoCode, _T("Usage Max"), 
										pHidButtonCaps[i].Range.UsageMax);
			m_infoGen.GenerateTableEntry(strInfoCode, _T("String Min"), 
										pHidButtonCaps[i].Range.StringMin);
			m_infoGen.GenerateTableEntry(strInfoCode, _T("String Max"), 
										pHidButtonCaps[i].Range.StringMax);
			m_infoGen.GenerateTableEntry(strInfoCode, _T("Designator Min"), 
										pHidButtonCaps[i].Range.DesignatorMin);
			m_infoGen.GenerateTableEntry(strInfoCode, _T("Designator Max"), 
										pHidButtonCaps[i].Range.DesignatorMax);
			m_infoGen.GenerateTableEntry(strInfoCode, _T("DataIndex Min"), 
										pHidButtonCaps[i].Range.DataIndexMin);
			m_infoGen.GenerateTableEntry(strInfoCode, _T("DataIndex Max"), 
										pHidButtonCaps[i].Range.DataIndexMax);
		}
		else if(pHidButtonCaps[i].IsRange == false)
		{
			HID_ITEM_DATA itemData;
			BOOL bRetStatus = FALSE;

			itemData.Usage = pHidButtonCaps[i].NotRange.Usage;
			itemData.UsagePage = pHidButtonCaps[i].UsagePage;	
			bRetStatus = GetUsageStrings(&itemData, strUsagePage, strUsage);

			if(bRetStatus == TRUE)
			{
				m_infoGen.GenerateTableEntry(strInfoCode, _T("Usage"), strUsage);
				strUsagePage.Empty();
				strUsage.Empty();				
			}
			else
			{
				m_infoGen.GenerateTableEntry(strInfoCode, _T("Usage"), 
											pHidButtonCaps[i].NotRange.Usage);									
			}

			m_infoGen.GenerateTableEntry(strInfoCode, _T("StringIndex"), 
										pHidButtonCaps[i].NotRange.StringIndex);									
			m_infoGen.GenerateTableEntry(strInfoCode, _T("DesignatorIndex"), 
										pHidButtonCaps[i].NotRange.DesignatorIndex);									
			m_infoGen.GenerateTableEntry(strInfoCode, _T("DataIndex"), 
										pHidButtonCaps[i].NotRange.DataIndex);									
		}
	}//end for	
	
	m_infoGen.GenerateTableEpilog(strInfoCode);
	m_infoGen.GenerateSpaceCode(strInfoCode);

	return strInfoCode;
}

/*
DESCRIPTION:

  Generate Info Code for HID Device Control Value

ARGUMENTS:

  [IN] pHidValueCaps		- Pointer to HID_VALUE_CAPS structure

  [IN] usNumValueCaps		- Number of Control values

RETURN:

  BOOL
*/
CString CHIDInfoGen::DisplayValueCaps(PHIDP_VALUE_CAPS pHidValueCaps,
									  USHORT usNumValueCaps)
{
	CString strInfoCode, strUsagePage, strUsage;
	
	strInfoCode.Empty();		
	strUsagePage.Empty();
	strUsage.Empty();
	
	m_infoGen.GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));
	m_infoGen.GenerateTableSeperator(strInfoCode, _T("HID Value Capabilities"));

	for(USHORT i = 0; i < usNumValueCaps; i++)
	{	
		HID_ITEM_DATA itemData;
		CString strBuffer;
		BOOL bRetStatus = FALSE;

		itemData.Usage = 0;
		itemData.UsagePage = pHidValueCaps[i].UsagePage;

		strBuffer.Format("Button  #%d", i);							
		m_infoGen.GenerateTableSeperator(strInfoCode, strBuffer);				
		m_infoGen.GenerateTableEntry(strInfoCode, _T("ReportID"), pHidValueCaps[i].ReportID);

		bRetStatus = GetUsageStrings(&itemData, strUsagePage, strUsage);
		if(bRetStatus == TRUE)
		{
			m_infoGen.GenerateTableEntry(strInfoCode, _T("Usage Page"), strUsagePage);
			strUsagePage.Empty();			
		}
		else
		{
			m_infoGen.GenerateTableEntry(strInfoCode, _T("Usage Page"), pHidValueCaps[i].UsagePage);			
		}

		m_infoGen.GenerateTableEntry(strInfoCode, _T("ReportID"), pHidValueCaps[i].ReportID);			
		m_infoGen.GenerateTableEntry(strInfoCode, _T("IsAlias"), (pHidValueCaps[i].IsAlias)?"Yes":"No");			
		m_infoGen.GenerateTableEntry(strInfoCode, _T("BitField"), pHidValueCaps[i].BitField);			
		m_infoGen.GenerateTableEntry(strInfoCode, _T("LinkCollection"), pHidValueCaps[i].LinkCollection);			
		m_infoGen.GenerateTableEntry(strInfoCode, _T("LinkUsage"), pHidValueCaps[i].LinkUsage);			
		m_infoGen.GenerateTableEntry(strInfoCode, _T("LinkUsagePage"), pHidValueCaps[i].LinkUsagePage);			
		m_infoGen.GenerateTableEntry(strInfoCode, _T("IsRange"),(pHidValueCaps[i].IsRange)?"Yes":"No");			
		m_infoGen.GenerateTableEntry(strInfoCode, _T("IsStringRange"),(pHidValueCaps[i].IsStringRange)?"Yes":"No");					
		m_infoGen.GenerateTableEntry(strInfoCode, _T("IsDesignatorRange"),(pHidValueCaps[i].IsDesignatorRange)?"Yes":"No");			
		m_infoGen.GenerateTableEntry(strInfoCode, _T("IsAbsolute"),(pHidValueCaps[i].IsAbsolute)?"Yes":"No");			
		m_infoGen.GenerateTableEntry(strInfoCode, _T("HasNull"), pHidValueCaps[i].HasNull);			
		m_infoGen.GenerateTableEntry(strInfoCode, _T("BitSize"), pHidValueCaps[i].BitSize);			
		m_infoGen.GenerateTableEntry(strInfoCode, _T("ReportCount"), pHidValueCaps[i].ReportCount);			
		m_infoGen.GenerateTableEntry(strInfoCode, _T("Units"), pHidValueCaps[i].Units);			
		m_infoGen.GenerateTableEntry(strInfoCode, _T("UnitsExp"), pHidValueCaps[i].UnitsExp);			
		m_infoGen.GenerateTableEntry(strInfoCode, _T("LogicalMax"), pHidValueCaps[i].LogicalMax);			
		m_infoGen.GenerateTableEntry(strInfoCode, _T("LogicalMin"), pHidValueCaps[i].LogicalMin);			
		m_infoGen.GenerateTableEntry(strInfoCode, _T("PhysicalMax"), pHidValueCaps[i].PhysicalMax);			
		m_infoGen.GenerateTableEntry(strInfoCode, _T("PhysicalMin"), pHidValueCaps[i].PhysicalMin);			

		if(pHidValueCaps[i].IsRange)
		{
			m_infoGen.GenerateTableEntry(strInfoCode, _T("UsageMin"), pHidValueCaps[i].Range.UsageMin);			
			m_infoGen.GenerateTableEntry(strInfoCode, _T("UsageMax"), pHidValueCaps[i].Range.UsageMax);			
			m_infoGen.GenerateTableEntry(strInfoCode, _T("StringMin"), pHidValueCaps[i].Range.StringMin);			
			m_infoGen.GenerateTableEntry(strInfoCode, _T("StringMax"), pHidValueCaps[i].Range.StringMax);			
			m_infoGen.GenerateTableEntry(strInfoCode, _T("DesignatorMin"), pHidValueCaps[i].Range.DesignatorMin);			
			m_infoGen.GenerateTableEntry(strInfoCode, _T("DesignatorMax"), pHidValueCaps[i].Range.DesignatorMax);			
			m_infoGen.GenerateTableEntry(strInfoCode, _T("DataIndexMin"), pHidValueCaps[i].Range.DataIndexMin);			
			m_infoGen.GenerateTableEntry(strInfoCode, _T("DataIndexMax"), pHidValueCaps[i].Range.DataIndexMax);			
		}
		else
		{
			HID_ITEM_DATA itemData;
			BOOLEAN bRetStatus = FALSE;

			itemData.Usage = pHidValueCaps[i].NotRange.Usage;
			itemData.UsagePage = pHidValueCaps[i].UsagePage;

			bRetStatus = GetUsageStrings(&itemData, strUsagePage, strUsage);
			if(bRetStatus)
			{
				m_infoGen.GenerateTableEntry(strInfoCode, _T("Usage"), strUsage);							
				strUsagePage.Empty();			
				strUsage.Empty();							
			}
			else
			{
				m_infoGen.GenerateTableEntry(strInfoCode, _T("Usage"), pHidValueCaps[i].NotRange.Usage);							
			}

			m_infoGen.GenerateTableEntry(strInfoCode, _T("StringIndex"), pHidValueCaps[i].NotRange.StringIndex);			
			m_infoGen.GenerateTableEntry(strInfoCode, _T("DesignatorIndex"), pHidValueCaps[i].NotRange.DesignatorIndex);			
			m_infoGen.GenerateTableEntry(strInfoCode, _T("DataIndex"), pHidValueCaps[i].NotRange.DataIndex);			
		}
	}

	m_infoGen.GenerateTableEpilog(strInfoCode);
	m_infoGen.GenerateSpaceCode(strInfoCode);
	
	return strInfoCode;
}

/*
DESCRIPTION:

  Generate Info Code for HID Device Class data

ARGUMENTS:

  [IN] nStyle				- HTML/TEXT

  [IN] configDesc			- Pointer to USB_CONFIGURATION_DESCRIPTOR structure

  [IN] configDescLen		- Length of Configuration descriptor

  [OUT] pchInfoBuffer		- Info buffer

  [IN][OUT] pInfoBufferLen	- Info buffer length	

RETURN:

  BOOL
*/
BOOL CHIDInfoGen::GetDeviceClassDetails(int nStyle, 
										PUSB_CONFIGURATION_DESCRIPTOR configDesc, 
										ULONG configDescLen,
										PCHAR pchInfoBuffer, 
										PUSHORT pInfoBufferLen)
{
	BOOL bRetVal = TRUE, bRetStatus = FALSE;
	CString strInfoCode, strUsagePage,strUsage;
	PHIDP_CAPS pHidCaps = NULL;
	HID_ITEM_DATA itemData;

	UT_LOG("[CHIDInfoGen::GetDeviceClassDetails] enter \n");

	do
	{
		if(!configDesc || !configDescLen || !pInfoBufferLen)
		{
			UT_LOG("[CHIDInfoGen::GetDeviceClassDetails] error : incorrect input parameters !\n");
			bRetVal = FALSE;
			break;
		}

		m_infoGen.m_nStyle = nStyle;
		strInfoCode.Empty();	

		m_infoGen.GenerateHeaderCode(strInfoCode, _T("HID Class Specific Info"));

		// Generate HID descriptor info

		bRetVal = GenerateHIDDescriptorInfo(configDesc, 
			configDescLen, strInfoCode);
		if(bRetVal == FALSE)
		{
			UT_LOG("[CHIDInfoGen::GetDeviceClassDetails] GenerateHIDDescriptorInfo failed ! \n");
			break;
		}
		
		// Get HID capabilities

		bRetVal = m_hidDevice.GetHIDCapabilities(&pHidCaps);	
		if(bRetVal == FALSE)
		{
			UT_LOG("[CHIDInfoGen::GetDeviceClassDetails] GetHIDCapabilities failed ! \n");
			break;
		}
		
		// Displaying HID Capabilitiess(hidCaps)

		itemData.Usage = pHidCaps->Usage;
		itemData.UsagePage = pHidCaps->UsagePage;

		m_infoGen.GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));
		m_infoGen.GenerateTableSeperator(strInfoCode, _T("HID Capabilities"));

		// Generate request details

		bRetVal = GetUsageStrings(&itemData, strUsagePage, strUsage);
		if(bRetVal)
		{
			m_infoGen.GenerateTableEntry(strInfoCode, _T("Usage Page"), 
				strUsagePage);
			m_infoGen.GenerateTableEntry(strInfoCode, _T("Usage"), 
				strUsage);

			strUsagePage.Empty();
			strUsage.Empty();
		}
		else
		{
			m_infoGen.GenerateTableEntry(strInfoCode, _T("Usage Page"), 
				pHidCaps->UsagePage);
			m_infoGen.GenerateTableEntry(strInfoCode, _T("Usage"), 
				pHidCaps->Usage);				
		}

		m_infoGen.GenerateTableEntry(strInfoCode, _T("Input Report Byte Length"), 
				pHidCaps->InputReportByteLength);
		m_infoGen.GenerateTableEntry(strInfoCode, _T("Output Report Byte Length"), 
				pHidCaps->OutputReportByteLength);
		m_infoGen.GenerateTableEntry(strInfoCode, _T("Feature Report Byte Length"), 
				pHidCaps->FeatureReportByteLength);
		m_infoGen.GenerateTableEntry(strInfoCode, _T("Number of LinkCollection Nodes"), 
				pHidCaps->NumberLinkCollectionNodes);
		m_infoGen.GenerateTableEntry(strInfoCode, _T("Number of Input Button Caps"), 
				pHidCaps->NumberInputButtonCaps);
		m_infoGen.GenerateTableEntry(strInfoCode, _T("Number of Input Value Caps"), 
				pHidCaps->NumberInputValueCaps);
		m_infoGen.GenerateTableEntry(strInfoCode, _T("Number of Input DataIndices"), 
				pHidCaps->NumberInputDataIndices);
		m_infoGen.GenerateTableEntry(strInfoCode, _T("Number of Output Button Caps"), 
				pHidCaps->NumberOutputButtonCaps);
		m_infoGen.GenerateTableEntry(strInfoCode, _T("Number of Output Value Caps"), 
				pHidCaps->NumberOutputValueCaps);
		m_infoGen.GenerateTableEntry(strInfoCode, _T("Number of Output DataIndices"), 
				pHidCaps->NumberOutputDataIndices);
		m_infoGen.GenerateTableEntry(strInfoCode, _T("Number of Feature Button Caps"), 
				pHidCaps->NumberFeatureButtonCaps);
		m_infoGen.GenerateTableEntry(strInfoCode, _T("Number of Feature Value Caps"), 
				pHidCaps->NumberFeatureValueCaps);
		m_infoGen.GenerateTableEntry(strInfoCode, _T("Number of Feature DataIndices"), 
				pHidCaps->NumberFeatureDataIndices);
		m_infoGen.GenerateTableEpilog(strInfoCode);
		m_infoGen.GenerateSpaceCode(strInfoCode);

		// INPUT Capabilities
		if(pHidCaps->NumberInputButtonCaps > 0)
		{	
			PHIDP_BUTTON_CAPS pHidButtonCaps;
			PHIDP_VALUE_CAPS pHidValueCaps;

			bRetStatus = m_hidDevice.GetHIDItemCapabilities(HidP_Input, &pHidButtonCaps, &pHidValueCaps);

			if(bRetStatus && pHidButtonCaps && pHidValueCaps)
			{
				strInfoCode += DisplayButtonCaps(pHidButtonCaps, pHidCaps->NumberInputButtonCaps);				
				strInfoCode += DisplayValueCaps(pHidValueCaps, pHidCaps->NumberInputValueCaps);					
			}
		}

		// OUTPUT Capabilities
		if(pHidCaps->NumberOutputButtonCaps > 0)
		{
			PHIDP_BUTTON_CAPS pHidButtonCaps = NULL;
			PHIDP_VALUE_CAPS pHidValueCaps = NULL;

			bRetStatus = m_hidDevice.GetHIDItemCapabilities(HidP_Output, &pHidButtonCaps, &pHidValueCaps);
			
			if(bRetStatus && pHidButtonCaps && pHidValueCaps)
			{
				strInfoCode += DisplayButtonCaps(pHidButtonCaps, pHidCaps->NumberInputButtonCaps);				
				strInfoCode += DisplayValueCaps(pHidValueCaps, pHidCaps->NumberInputValueCaps);
			}
		}

		// Feature Capabilities
		if(pHidCaps->NumberFeatureButtonCaps > 0)
		{
			PHIDP_BUTTON_CAPS pHidButtonCaps = NULL;
			PHIDP_VALUE_CAPS pHidValueCaps = NULL;

			bRetStatus = m_hidDevice.GetHIDItemCapabilities(HidP_Output, &pHidButtonCaps, &pHidValueCaps);

			if(bRetStatus && pHidButtonCaps && pHidValueCaps)
			{
				strInfoCode += DisplayButtonCaps(pHidButtonCaps, pHidCaps->NumberInputButtonCaps);				
				strInfoCode += DisplayValueCaps(pHidValueCaps, pHidCaps->NumberInputValueCaps);
			}
		}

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

	UT_LOG("[CHIDInfoGen::GetDeviceClassDetails] exit %x \n", bRetVal);

	return bRetVal;
}

/*
DESCRIPTION:

  Decode UPage and Usage

ARGUMENTS:

  [IN] pItemData		- Points to HID_ITEM_DATA

  [OUT] strUsagePage	- UsagePage string

  [OUT] strUsage		- Usage/Usage string

RETURN:

  BOOL
*/
BOOL CHIDInfoGen::GetUsageStrings(PHID_ITEM_DATA pItemData, CString& strUsagePage, 
								  CString &strUsage)
{
	BOOL bRetStatus = TRUE;

	strUsagePage.Format("UsagePage:0x%X", pItemData->UsagePage);
	strUsage.Format("Usage:0x%X", pItemData->Usage);

	switch(pItemData->UsagePage)
	{
	case 0x01:
		{
			strUsagePage = "Generic Desktop";

			switch(pItemData->Usage)
			{
			case 0x00: strUsage = "Undefined"; break;
			case 0x01: strUsage = "Pointer"; break;
			case 0x02: strUsage = "Mouse"; break;
			case 0x03: strUsage = "Reserved"; break;
			case 0x04: strUsage = "Joystick"; break;
			case 0x05: strUsage = "Game Pad"; break;
			case 0x06: strUsage = "Keyboard"; break;
			case 0x07: strUsage = "Keypad"; break;
			case 0x08: strUsage = "Multi-axis Controller"; break;
			case 0x30: strUsage = "X"; break;
			case 0x31: strUsage = "Y"; break;
			case 0x32: strUsage = "Z"; break;
			case 0x33: strUsage = "Rx"; break;
			case 0x34: strUsage = "Ry"; break;
			case 0x35: strUsage = "Rz"; break;
			case 0x36: strUsage = "Slider"; break;
			case 0x37: strUsage = "Dial"; break;
			case 0x38: strUsage = "Wheel"; break;
			case 0x39: strUsage = "Hat Switch"; break;
			case 0x3A: strUsage = "Counted Buffer"; break;
			case 0x3B: strUsage = "Byte Count"; break;
			case 0x3C: strUsage = "Motion Wakeup"; break;
			case 0x40: strUsage = "Vx"; break;
			case 0x41: strUsage = "Vy"; break;
			case 0x42: strUsage = "Vz"; break;
			case 0x43: strUsage = "Vbrx"; break;
			case 0x44: strUsage = "Vbry"; break;
			case 0x45: strUsage = "Vbrx"; break;
			case 0x46: strUsage = "Vno"; break;
			case 0x47: strUsage = "Feature Notification"; break;
			case 0x48: strUsage = "Resolution Multiplier"; break;
			case 0x80: strUsage = "System Control"; break;
			case 0x81: strUsage = "System Power Down"; break;
			case 0x82: strUsage = "System Sleep"; break;
			case 0x83: strUsage = "System Wake Up"; break;
			case 0x84: strUsage = "System Context Menu"; break;
			case 0x85: strUsage = "System Main Menu"; break;
			case 0x86: strUsage = "System App Menu"; break;
			case 0x87: strUsage = "System Menu Help"; break;
			case 0x88: strUsage = "System Menu Exit"; break;
			case 0x89: strUsage = "System Menu Select"; break;
			case 0x8A: strUsage = "System Menu Right"; break;
			case 0x8B: strUsage = "System Menu Left"; break;
			case 0x8C: strUsage = "System Menu Up"; break;
			case 0x8D: strUsage = "System Menu Down"; break;
			case 0x8E: strUsage = "System Cold Restart"; break;
			case 0x8F: strUsage = "System Warm Restart"; break;
			case 0x90: strUsage = "D-pad Up"; break;
			case 0x91: strUsage = "D-pad Down"; break;
			case 0x92: strUsage = "D-pad Right"; break;
			case 0x93: strUsage = "D-pad Left"; break;
				
			case 0xA0: strUsage = "System Dock"; break;
			case 0xA1: strUsage = "System Undock"; break;
			case 0xA2: strUsage = "System Setup"; break;
			case 0xA3: strUsage = "System Break"; break;
			case 0xA4: strUsage = "System Debugger Break"; break;
			case 0xA5: strUsage = "Application Break"; break;
			case 0xA6: strUsage = "Application Debugger Break"; break;
			case 0xA7: strUsage = "System Speaker Mute"; break;
			case 0xA8: strUsage = "System Hibernate"; break;
			case 0xB0: strUsage = "System Display Invert"; break;
			case 0xB1: strUsage = "System Display Internal"; break;
			case 0xB2: strUsage = "System Display External"; break;
			case 0xB3: strUsage = "System Display Both"; break;
			case 0xB4: strUsage = "System Display Dual"; break;
			case 0xB5: strUsage = "System Display Toggle Int/Ext"; break;
			case 0xB6: strUsage = "System Display Swap Primary/Secondary"; break;
			case 0xB7: strUsage = "System Display LCD Autoscale"; break;

			default:
				{
					bRetStatus = FALSE;
					strUsage.Format("Usage:0x%X", pItemData->Usage);
				}
			}
		}
		break;

	case 0x02:
		{
			strUsagePage = "Simulation Controls";

			switch(pItemData->Usage)
			{
			case 0x00: strUsage = "Undefined"; break;
			case 0x01: strUsage = "Flight Simulation Device"; break;
			case 0x02: strUsage = "Automobile Simulation Device"; break;
			case 0x03: strUsage = "Tank Simulation Device"; break;
			case 0x04: strUsage = "Spaceship Simulation Device"; break;
			case 0x05: strUsage = "Submarine Simulation Device"; break;
			case 0x06: strUsage = "Sailing Simulation Device"; break;
			case 0x07: strUsage = "Motorcycle Simulation Device"; break;
			case 0x08: strUsage = "Sports Simulation Device"; break;
			case 0x09: strUsage = "Airplane Simulation Device"; break;
			case 0x0A: strUsage = "Helicopter Simulation Device"; break;
			case 0x0B: strUsage = "Magic Carpet Simulation Device"; break;
			case 0x0C: strUsage = "Bicycle"; break;
			case 0x20: strUsage = "Flight Control Stick"; break;
			case 0x21: strUsage = "Flight Stick"; break;
			case 0x22: strUsage = "Cyclic Control"; break;
			case 0x23: strUsage = "Cyclic Trim"; break;
			case 0x24: strUsage = "Flight Yoke"; break;
			case 0x25: strUsage = "Track Control"; break;
			case 0x26: strUsage = "Driving Control"; break;
			case 0xB0: strUsage = "Aileron"; break;
			case 0xB1: strUsage = "Aileron Trim"; break;
			case 0xB2: strUsage = "Anti-Torque Control"; break;
			case 0xB3: strUsage = "Auto-pilot Enable"; break;
			case 0xB4: strUsage = "Chaff Release"; break;
			case 0xB5: strUsage = "Collective Control"; break;
			case 0xB6: strUsage = "Dive Brake"; break;
			case 0xB7: strUsage = "Electronic Counter Measures"; break;
			case 0xB8: strUsage = "Elevator"; break;
			case 0xB9: strUsage = "Elevator Trim"; break;
			case 0xBA: strUsage = "Rudder"; break;
			case 0xBB: strUsage = "Throttle"; break;
			case 0xBC: strUsage = "Flight Communication"; break;
			case 0xBD: strUsage = "Flare Release"; break;
			case 0xBE: strUsage = "Landing Gear"; break;
			case 0xBF: strUsage = "Toe Brake"; break;
			case 0xC0: strUsage = "Trigger"; break;
			case 0xC1: strUsage = "Weapons Arm"; break;
			case 0xC2: strUsage = "Weapons Select"; break;
			case 0xC3: strUsage = "Wing Flaps"; break;
			case 0xC4: strUsage = "Accelerator"; break;
			case 0xC5: strUsage = "Brake"; break;
			case 0xC6: strUsage = "Clutch"; break;
			case 0xC7: strUsage = "Shifter"; break;
			case 0xC8: strUsage = "Steering"; break;
			case 0xC9: strUsage = "Turret Direction"; break;
			case 0xCA: strUsage = "Barrel Elevation"; break;
			case 0xCB: strUsage = "Dive Plane"; break;
			case 0xCC: strUsage = "Ballast"; break;
			case 0xCD: strUsage = "Bicycle Crank"; break;
			case 0xCE: strUsage = "Handle Bars"; break;
			case 0xCF: strUsage = "Front Brake"; break;
			case 0xD0: strUsage = "Rear Brake"; break;
			default:
				{
					bRetStatus = FALSE;
					strUsage.Format("Usage:0x%X", pItemData->Usage);
				}
			}
		}
		break;

	case 0x03:
		{
			strUsagePage = "VR Controls";

			switch(pItemData->Usage)
			{
			case 0x00: strUsage = "Unidentified"; break;
			case 0x01: strUsage = "Belt"; break;
			case 0x02: strUsage = "Body Suit"; break;
			case 0x03: strUsage = "Flexor"; break;
			case 0x04: strUsage = "Glove"; break;
			case 0x05: strUsage = "Head Tracker"; break;
			case 0x06: strUsage = "Head Mounted Display"; break;
			case 0x07: strUsage = "Hand Tracker"; break;
			case 0x08: strUsage = "Oculometer"; break;
			case 0x09: strUsage = "Vest"; break;
			case 0x0A: strUsage = "Animatronic Device"; break;
			case 0x20: strUsage = "Stereo Enable"; break;
			case 0x21: strUsage = "Display Enable"; break;
			default:
				{
					bRetStatus = FALSE;
					strUsage.Format("Usage:0x%X", pItemData->Usage);
				}
			}
		}
		break;

	case 0x04:
		{
			strUsagePage = "Sports Controls";

			switch(pItemData->Usage)
			{
			case 0x00: strUsage = "Unidentified"; break;
			case 0x01: strUsage = "Baseball Bat"; break;
			case 0x02: strUsage = "Golf Club"; break;
			case 0x03: strUsage = "Rowing Machine"; break;
			case 0x04: strUsage = "Treadmill"; break;
			case 0x30: strUsage = "Oar"; break;
			case 0x31: strUsage = "Slope"; break;
			case 0x32: strUsage = "Rate"; break;
			case 0x33: strUsage = "Stick Speed"; break;
			case 0x34: strUsage = "Stick Face Angle"; break;
			case 0x35: strUsage = "Stick Heel/Toe"; break;
			case 0x36: strUsage = "Stick Follow Through"; break;
			case 0x37: strUsage = "Stick Tempo"; break;
			case 0x38: strUsage = "Stick Type"; break;
			case 0x39: strUsage = "Stick Height"; break;
			case 0x50: strUsage = "Putter"; break;
			case 0x51: strUsage = "1 Iron"; break;
			case 0x52: strUsage = "2 Iron"; break;
			case 0x53: strUsage = "3 Iron"; break;
			case 0x54: strUsage = "4 Iron"; break;
			case 0x55: strUsage = "5 Iron"; break;
			case 0x56: strUsage = "6 Iron"; break;
			case 0x57: strUsage = "7 Iron"; break;
			case 0x58: strUsage = "8 Iron"; break;
			case 0x59: strUsage = "9 Iron"; break;
			case 0x5A: strUsage = "10 Iron"; break;
			case 0x5B: strUsage = "11 Iron"; break;
			case 0x5C: strUsage = "Sand Wedge"; break;
			case 0x5D: strUsage = "Loft Wedge"; break;
			case 0x5E: strUsage = "Power Wedge"; break;
			case 0x5F: strUsage = "1 Wood"; break;
			case 0x60: strUsage = "3 Wood"; break;
			case 0x61: strUsage = "5 Wood"; break;
			case 0x62: strUsage = "7 Wood"; break;
			case 0x63: strUsage = "9 Wood"; break;
			default:
				{
					bRetStatus = FALSE;
					strUsage.Format("Usage:0x%X", pItemData->Usage);
				}
			}
		}
		break;

	case 0x05:
		{
			strUsagePage = "Game Controls";

			switch(pItemData->Usage)
			{
			case 0x00: strUsage = "Undefined"; break;
			case 0x01: strUsage = "3D Game Controller"; break;
			case 0x02: strUsage = "Pinball Device"; break;
			case 0x03: strUsage = "Gun Device"; break;
			case 0x20: strUsage = "Point of View"; break;
			case 0x21: strUsage = "Turn Right/Left"; break;
			case 0x22: strUsage = "Pitch Right/Left"; break;
			case 0x23: strUsage = "Roll Forward/Backward"; break;
			case 0x24: strUsage = "Move Right/Left"; break;
			case 0x25: strUsage = "Move Forward/Backward"; break;
			case 0x26: strUsage = "Move Up/Down"; break;
			case 0x27: strUsage = "Lean Right/Left"; break;
			case 0x28: strUsage = "Lean Forward/Backward"; break;
			case 0x29: strUsage = "Height of POV"; break;
			case 0x2A: strUsage = "Flipper"; break;
			case 0x2B: strUsage = "Secondary Flipper"; break;
			case 0x2C: strUsage = "Bump"; break;
			case 0x2D: strUsage = "New Game"; break;
			case 0x2E: strUsage = "Shoot Ball"; break;
			case 0x2F: strUsage = "Player"; break;
			case 0x30: strUsage = "Gun Bolt"; break;
			case 0x31: strUsage = "Gun Clip"; break;
			case 0x32: strUsage = "Gun Selector"; break;
			case 0x33: strUsage = "Gun Single Shot"; break;
			case 0x34: strUsage = "Gun Burst"; break;
			case 0x35: strUsage = "Gun Automatic"; break;
			case 0x36: strUsage = "Gun Safety"; break;
			case 0x37: strUsage = "Gamepad Fire/Jump"; break;
			case 0x39: strUsage = "Gamepad Trigger"; break;			
			default:
				{
					bRetStatus = FALSE;
					strUsage.Format("Usage:0x%X", pItemData->Usage);
				}
			}
		}
		break;

	case 0x06:
		{
			strUsagePage = "Generic Device Controls";

			switch(pItemData->Usage)
			{
			case 0x00: strUsage = "Undefined"; break;
			case 0x20: strUsage = "Battery Strength"; break;
			case 0x21: strUsage = "Wireless Channel"; break;
			case 0x22: strUsage = "Wireless ID"; break;
			case 0x23: strUsage = "Discover Wireless Control"; break;
			case 0x24: strUsage = "Security Code Character Entered"; break;
			case 0x25: strUsage = "Security Code Character Erased"; break;
			case 0x26: strUsage = "Security Code Cleared"; break;
			default:
				{
					bRetStatus = FALSE;
					strUsage.Format("Usage:0x%X", pItemData->Usage);
				}
			}
		}
		break;

	case 0x07:
		{
			strUsagePage = "Keyboard";

			switch(pItemData->Usage)
			{
			case 0x00: strUsage = "Reserved (no event indicated)"; break;
			case 0x01: strUsage = "Keyboard ErrorRollOver"; break;
			case 0x02: strUsage = "Keyboard POSTFail"; break;
			case 0x03: strUsage = "Keyboard ErrorUndefined"; break;
			case 0x04: strUsage = "Keyboard a and A"; break;
			case 0x05: strUsage = "Keyboard b and B"; break;
			case 0x06: strUsage = "Keyboard c and C"; break;
			case 0x07: strUsage = "Keyboard d and D"; break;
			case 0x08: strUsage = "Keyboard e and E"; break;
			case 0x09: strUsage = "Keyboard f and F"; break;
			case 0x0A: strUsage = "Keyboard g and G"; break;
			case 0x0B: strUsage = "Keyboard h and H"; break;
			case 0x0C: strUsage = "Keyboard i and I"; break;
			case 0x0D: strUsage = "Keyboard j and J"; break;
			case 0x0E: strUsage = "Keyboard k and K"; break;
			case 0x0F: strUsage = "Keyboard l and L"; break;
			case 0x10: strUsage = "Keyboard m and M"; break;
			case 0x11: strUsage = "Keyboard n and N"; break;
			case 0x12: strUsage = "Keyboard o and O"; break;
			case 0x13: strUsage = "Keyboard p and P"; break;
			case 0x14: strUsage = "Keyboard q and Q"; break;
			case 0x15: strUsage = "Keyboard r and R"; break;
			case 0x16: strUsage = "Keyboard s and S"; break;
			case 0x17: strUsage = "Keyboard t and T"; break;
			case 0x18: strUsage = "Keyboard u and U"; break;
			case 0x19: strUsage = "Keyboard v and V"; break;
			case 0x1A: strUsage = "Keyboard w and W"; break;
			case 0x1B: strUsage = "Keyboard x and X"; break;
			case 0x1C: strUsage = "Keyboard y and Y"; break;
			case 0x1D: strUsage = "Keyboard z and Z"; break;
			case 0x1E: strUsage = "Keyboard 1 and !"; break;
			case 0x1F: strUsage = "Keyboard 2 and @"; break;
			case 0x20: strUsage = "Keyboard 3 and #"; break;
			case 0x21: strUsage = "Keyboard 4 and $"; break;
			case 0x22: strUsage = "Keyboard 5 and %"; break;
			case 0x23: strUsage = "Keyboard 6 and ^"; break;
			case 0x24: strUsage = "Keyboard 7 and &"; break;
			case 0x25: strUsage = "Keyboard 8 and *"; break;
			case 0x26: strUsage = "Keyboard 9 and ("; break;
			case 0x27: strUsage = "Keyboard 0 and )"; break;
			case 0x28: strUsage = "Keyboard Return (ENTER)"; break;
			case 0x29: strUsage = "Keyboard ESCAPE"; break;
			case 0x2A: strUsage = "Keyboard DELETE (Backspace)"; break;
			case 0x2B: strUsage = "Keyboard Tab"; break;
			case 0x2C: strUsage = "Keyboard Spacebar"; break;
			case 0x2D: strUsage = "Keyboard - and (underscore)"; break;
			case 0x2E: strUsage = "Keyboard = and +"; break;
			case 0x2F: strUsage = "Keyboard [ and {"; break;
			case 0x30: strUsage = "Keyboard ] and }"; break;
			case 0x31: strUsage = "Keyboard \\ and |"; break;
			case 0x32: strUsage = "Keyboard Non-US # and ~"; break;
			case 0x33: strUsage = "Keyboard ; and :"; break;
			case 0x34: strUsage = "Keyboard ' and \""; break;
			case 0x35: strUsage = "Keyboard Grave Accent and Tilde"; break;
			case 0x36: strUsage = "Keyboard, and <"; break;
			case 0x37: strUsage = "Keyboard . and >"; break;
			case 0x38: strUsage = "Keyboard / and ?"; break;
			case 0x39: strUsage = "Keyboard Caps Lock"; break;
			case 0x3A: strUsage = "Keyboard F1"; break;
			case 0x3B: strUsage = "Keyboard F2"; break;
			case 0x3C: strUsage = "Keyboard F3"; break;
			case 0x3D: strUsage = "Keyboard F4"; break;
			case 0x3E: strUsage = "Keyboard F5"; break;
			case 0x3F: strUsage = "Keyboard F6"; break;
			case 0x40: strUsage = "Keyboard F7"; break;
			case 0x41: strUsage = "Keyboard F8"; break;
			case 0x42: strUsage = "Keyboard F9"; break;
			case 0x43: strUsage = "Keyboard F10"; break;
			case 0x44: strUsage = "Keyboard F11"; break;
			case 0x45: strUsage = "Keyboard F12"; break;
			case 0x46: strUsage = "Keyboard PrintScreen"; break;
			case 0x47: strUsage = "Keyboard Scroll Lock"; break;
			case 0x48: strUsage = "Keyboard Pause"; break;
			case 0x49: strUsage = "Keyboard Insert"; break;
			case 0x4A: strUsage = "Keyboard Home"; break;
			case 0x4B: strUsage = "Keyboard PageUp"; break;
			case 0x4C: strUsage = "Keyboard Delete Forward"; break;
			case 0x4D: strUsage = "Keyboard End"; break;
			case 0x4E: strUsage = "Keyboard PageDown"; break;
			case 0x4F: strUsage = "Keyboard RightArrow"; break;
			case 0x50: strUsage = "Keyboard LeftArrow"; break;
			case 0x51: strUsage = "Keyboard DownArrow"; break;
			case 0x52: strUsage = "Keyboard UpArrow"; break;
			case 0x53: strUsage = "Keypad Num Lock and Clear"; break;
			case 0x54: strUsage = "Keypad /"; break;
			case 0x55: strUsage = "Keypad *"; break;
			case 0x56: strUsage = "Keypad -"; break;
			case 0x57: strUsage = "Keypad +"; break;
			case 0x58: strUsage = "Keypad ENTER"; break;
			case 0x59: strUsage = "Keypad 1 and End"; break;
			case 0x5A: strUsage = "Keypad 2 and Down Arrow"; break;
			case 0x5B: strUsage = "Keypad 3 and PageDn"; break;
			case 0x5C: strUsage = "Keypad 4 and Left Arrow"; break;
			case 0x5D: strUsage = "Keypad 5"; break;
			case 0x5E: strUsage = "Keypad 6 and Right Arrow"; break;
			case 0x5F: strUsage = "Keypad 7 and Home"; break;
			case 0x60: strUsage = "Keypad 8 and Up Arrow"; break;
			case 0x61: strUsage = "Keypad 9 and PageUp"; break;
			case 0x62: strUsage = "Keypad 0 and Insert"; break;
			case 0x63: strUsage = "Keypad . and Delete"; break;
			case 0x64: strUsage = "Keyboard Non-US \\ and |"; break;
			case 0x65: strUsage = "Keyboard Application"; break;
			case 0x66: strUsage = "Keyboard Power"; break;
			case 0x67: strUsage = "Keypad ="; break;
			case 0x68: strUsage = "Keyboard F13"; break;
			case 0x69: strUsage = "Keyboard F14"; break;
			case 0x6A: strUsage = "Keyboard F15"; break;
			case 0x6B: strUsage = "Keyboard F16"; break;
			case 0x6C: strUsage = "Keyboard F17"; break;
			case 0x6D: strUsage = "Keyboard F18"; break;
			case 0x6E: strUsage = "Keyboard F19"; break;
			case 0x6F: strUsage = "Keyboard F20"; break;
			case 0x70: strUsage = "Keyboard F21"; break;
			case 0x71: strUsage = "Keyboard F22"; break;
			case 0x72: strUsage = "Keyboard F23"; break;
			case 0x73: strUsage = "Keyboard F24"; break;
			case 0x74: strUsage = "Keyboard Execute"; break;
			case 0x75: strUsage = "Keyboard Help"; break;
			case 0x76: strUsage = "Keyboard Menu"; break;
			case 0x77: strUsage = "Keyboard Select"; break;
			case 0x78: strUsage = "Keyboard Stop"; break;
			case 0x79: strUsage = "Keyboard Again"; break;
			case 0x7A: strUsage = "Keyboard Undo"; break;
			case 0x7B: strUsage = "Keyboard Cut"; break;
			case 0x7C: strUsage = "Keyboard Copy"; break;
			case 0x7D: strUsage = "Keyboard Paste"; break;
			case 0x7E: strUsage = "Keyboard Find"; break;
			case 0x7F: strUsage = "Keyboard Mute"; break;
			case 0x80: strUsage = "Keyboard Volume Up"; break;
			case 0x81: strUsage = "Keyboard Volume Down"; break;
			case 0x82: strUsage = "Keyboard Locking Caps Lock"; break;
			case 0x83: strUsage = "Keyboard Locking Num Lock"; break;
			case 0x84: strUsage = "Keyboard Locking Scroll Lock"; break;
			case 0x85: strUsage = "Keypad Comma"; break;
			case 0x86: strUsage = "Keypad Equal Sign"; break;
			case 0x87: strUsage = "Keyboard International1"; break;
			case 0x88: strUsage = "Keyboard International2"; break;
			case 0x89: strUsage = "Keyboard International3"; break;
			case 0x8A: strUsage = "Keyboard International4"; break;
			case 0x8B: strUsage = "Keyboard International5"; break;
			case 0x8C: strUsage = "Keyboard International6"; break;
			case 0x8D: strUsage = "Keyboard International7"; break;
			case 0x8E: strUsage = "Keyboard International8"; break;
			case 0x8F: strUsage = "Keyboard International9"; break;
			case 0x90: strUsage = "Keyboard LANG1"; break;
			case 0x91: strUsage = "Keyboard LANG2"; break;
			case 0x92: strUsage = "Keyboard LANG3"; break;
			case 0x93: strUsage = "Keyboard LANG4"; break;
			case 0x94: strUsage = "Keyboard LANG5"; break;
			case 0x95: strUsage = "Keyboard LANG6"; break;
			case 0x96: strUsage = "Keyboard LANG7"; break;
			case 0x97: strUsage = "Keyboard LANG8"; break;
			case 0x98: strUsage = "Keyboard LANG9"; break;
			case 0x99: strUsage = "Keyboard Alternate Erase"; break;
			case 0x9A: strUsage = "Keyboard SysReq/Attention"; break;
			case 0x9B: strUsage = "Keyboard Cancel"; break;
			case 0x9C: strUsage = "Keyboard Clear"; break;
			case 0x9D: strUsage = "Keyboard Prior"; break;
			case 0x9E: strUsage = "Keyboard Return"; break;
			case 0x9F: strUsage = "Keyboard Separator"; break;
			case 0xA0: strUsage = "Keyboard Out"; break;
			case 0xA1: strUsage = "Keyboard Oper"; break;
			case 0xA2: strUsage = "Keyboard Clear/Again"; break;
			case 0xA3: strUsage = "Keyboard CrSel/Props"; break;
			case 0xA4: strUsage = "Keyboard ExSel"; break;
			case 0xB0: strUsage = "Keypad 00"; break;
			case 0xB1: strUsage = "Keypad 000"; break;
			case 0xB2: strUsage = "Thousands Separator"; break;
			case 0xB3: strUsage = "Deciman Separator"; break;
			case 0xB4: strUsage = "Currency Unit"; break;
			case 0xB5: strUsage = "Currency Sub-unit"; break;
			case 0xB6: strUsage = "Keypad ("; break;
			case 0xB7: strUsage = "Keypad )"; break;
			case 0xB8: strUsage = "Keypad {"; break;
			case 0xB9: strUsage = "Keypad }"; break;
			case 0xBA: strUsage = "Keypad Tab"; break;
			case 0xBB: strUsage = "Keypad Backspace"; break;
			case 0xBC: strUsage = "Keypad A"; break;
			case 0xBD: strUsage = "Keypad B"; break;
			case 0xBE: strUsage = "Keypad C"; break;
			case 0xBF: strUsage = "Keypad D"; break;
			case 0xC0: strUsage = "Keypad E"; break;
			case 0xC1: strUsage = "Keypad F"; break;
			case 0xC2: strUsage = "Keypad XOR"; break;
			case 0xC3: strUsage = "Keypad ^"; break;
			case 0xC4: strUsage = "Keypad %"; break;
			case 0xC5: strUsage = "Keypad <"; break;
			case 0xC6: strUsage = "Keypad >"; break;
			case 0xC7: strUsage = "Keypad &"; break;
			case 0xC8: strUsage = "Keypad &&"; break;
			case 0xC9: strUsage = "Keypad |"; break;
			case 0xCA: strUsage = "Keypad ||"; break;
			case 0xCB: strUsage = "Keypad :"; break;
			case 0xCC: strUsage = "Keypad #"; break;
			case 0xCD: strUsage = "Keypad Space"; break;
			case 0xCE: strUsage = "Keypad @"; break;
			case 0xCF: strUsage = "Keypad !"; break;
			case 0xD0: strUsage = "Keypad Memory Store"; break;
			case 0xD1: strUsage = "Keypad Memory Recall"; break;
			case 0xD2: strUsage = "Keypad Memory Clear"; break;
			case 0xD3: strUsage = "Keypad Memory Add"; break;
			case 0xD4: strUsage = "Keypad Memory Subtract"; break;
			case 0xD5: strUsage = "Keypad Memory Multiply"; break;
			case 0xD6: strUsage = "Keypad Divide"; break;
			case 0xD7: strUsage = "Keypad +/-"; break;
			case 0xD8: strUsage = "Keypad Clear"; break;
			case 0xD9: strUsage = "Keypad Clear Entry"; break;
			case 0xDA: strUsage = "Keypad Binary"; break;
			case 0xDB: strUsage = "Keypad Octal"; break;
			case 0xDC: strUsage = "Keypad Decimal"; break;
			case 0xDD: strUsage = "Keypad Hexadecimal"; break;
			case 0xE0: strUsage = "Keyboard LeftControl"; break;
			case 0xE1: strUsage = "Keyboard LeftShift"; break;
			case 0xE2: strUsage = "Keyboard LeftAlt"; break;
			case 0xE3: strUsage = "Keyboard Left GUI"; break;
			case 0xE4: strUsage = "Keyboard RightControl"; break;
			case 0xE5: strUsage = "Keyboard RightShift"; break;
			case 0xE6: strUsage = "Keyboard RightAlt"; break;
			case 0xE7: strUsage = "Keyboard Right GUI"; break;
			default:
				{
					bRetStatus = FALSE;
					strUsage.Format("Usage:0x%X", pItemData->Usage);
				}
			}
		}
		break;
	
	case 0x08:
		{
			strUsagePage = "LED";

			switch(pItemData->Usage)
			{
			case 0x00: strUsage = "Undefined"; break;
			case 0x01: strUsage = "Num Lock"; break;
			case 0x02: strUsage = "Caps Lock"; break;
			case 0x03: strUsage = "Scroll Lock"; break;
			case 0x04: strUsage = "Compose"; break;
			case 0x05: strUsage = "Kana"; break;
			case 0x06: strUsage = "Power"; break;
			case 0x07: strUsage = "Shift"; break;
			case 0x08: strUsage = "Do Not Disturb"; break;
			case 0x09: strUsage = "Mute"; break;
			case 0x0A: strUsage = "Tone Enable"; break;
			case 0x0B: strUsage = "High Cut Filter"; break;
			case 0x0C: strUsage = "Low Cut Filter"; break;
			case 0x0D: strUsage = "Equalizer Enable"; break;
			case 0x0E: strUsage = "Sound Field On"; break;
			case 0x0F: strUsage = "Surround Field On"; break;
			case 0x10: strUsage = "Repeat"; break;
			case 0x11: strUsage = "Stereo"; break;
			case 0x12: strUsage = "Sampling Rate Detect"; break;
			case 0x13: strUsage = "Spinning"; break;
			case 0x14: strUsage = "CAV"; break;
			case 0x15: strUsage = "CLV"; break;
			case 0x16: strUsage = "Recording Format Detect"; break;
			case 0x17: strUsage = "Off-Hook"; break;
			case 0x18: strUsage = "Ring"; break;
			case 0x19: strUsage = "Message Waiting"; break;
			case 0x1A: strUsage = "Data Mode"; break;
			case 0x1B: strUsage = "Battery Operation"; break;
			case 0x1C: strUsage = "Battery OK"; break;
			case 0x1D: strUsage = "Battery Low"; break;
			case 0x1E: strUsage = "Speaker"; break;
			case 0x1F: strUsage = "Head Set"; break;
			case 0x20: strUsage = "Hold"; break;
			case 0x21: strUsage = "Microphone"; break;
			case 0x22: strUsage = "Coverage"; break;
			case 0x23: strUsage = "Night Mode"; break;
			case 0x24: strUsage = "Send Calls"; break;
			case 0x25: strUsage = "Call Pickup"; break;
			case 0x26: strUsage = "Conference"; break;
			case 0x27: strUsage = "Stand-by"; break;
			case 0x28: strUsage = "Camera On"; break;
			case 0x29: strUsage = "Camera Off"; break;
			case 0x2A: strUsage = "On-Line"; break;
			case 0x2B: strUsage = "Off-Line"; break;
			case 0x2C: strUsage = "Busy"; break;
			case 0x2D: strUsage = "Ready"; break;
			case 0x2E: strUsage = "Paper-Out"; break;
			case 0x2F: strUsage = "Paper-Jam"; break;
			case 0x30: strUsage = "Remote"; break;
			case 0x31: strUsage = "Forward"; break;
			case 0x32: strUsage = "Reverse"; break;
			case 0x33: strUsage = "Stop"; break;
			case 0x34: strUsage = "Rewind"; break;
			case 0x35: strUsage = "Fast Forward"; break;
			case 0x36: strUsage = "Play"; break;
			case 0x37: strUsage = "Pause"; break;
			case 0x38: strUsage = "Record"; break;
			case 0x39: strUsage = "Error"; break;
			case 0x3A: strUsage = "Usage Selected Indicator"; break;
			case 0x3B: strUsage = "Usage In Use Indicator"; break;
			case 0x3C: strUsage = "Usage Multi Mode Indicator"; break;
			case 0x3D: strUsage = "Indicator On"; break;
			case 0x3E: strUsage = "Indicator Flash"; break;
			case 0x3F: strUsage = "Indicator Slow Blink"; break;
			case 0x40: strUsage = "Indicator Fast Blink"; break;
			case 0x41: strUsage = "Indicator Off"; break;
			case 0x42: strUsage = "Flash On Time"; break;
			case 0x43: strUsage = "Slow Blink On Time"; break;
			case 0x44: strUsage = "Slow Blink Off Time"; break;
			case 0x45: strUsage = "Fast Blink On Time"; break;
			case 0x46: strUsage = "Fast Blink Off Time"; break;
			case 0x47: strUsage = "Usage Indicator Color"; break;
			case 0x48: strUsage = "Red"; break;
			case 0x49: strUsage = "Green"; break;
			case 0x4A: strUsage = "Amber"; break;
			case 0x4B: strUsage = "Generic Indicator"; break;
			case 0x4C: strUsage = "System Suspend"; break;
			case 0x4D: strUsage = "External Power Connected"; break;
			default:
				{
					bRetStatus = FALSE;
					strUsage.Format("Usage:0x%X", pItemData->Usage);
				}
			}
		}
		break;

	case 0x09:
		{
			strUsagePage= "Button";
			if(pItemData->Usage)
			{				
				strUsage.Format("Button %d", pItemData->Usage);
			}
			else
			{
				strUsage = "No Button Pressed";
			}
		}
		break;

	case 0x0A:
		{
			strUsagePage= "Ordinal";
			if(pItemData->Usage)
			{
				strUsage.Format("Instance %d", pItemData->Usage);
			}
			else
			{
				strUsage = "Unused";
			}
		}
		break;

	case 0x0B:
		{
			strUsagePage = "Telephony";

			switch(pItemData->Usage)
			{
			case 0x00: strUsage = "Unassigned"; break;
			case 0x01: strUsage = "Phone"; break;
			case 0x02: strUsage = "Answering Machine"; break;
			case 0x03: strUsage = "Message Controls"; break;
			case 0x04: strUsage = "Handset"; break;
			case 0x05: strUsage = "Headset"; break;
			case 0x06: strUsage = "Telephony Key Pad"; break;
			case 0x07: strUsage = "Programmable Button"; break;
			case 0x20: strUsage = "Hook Switch"; break;
			case 0x21: strUsage = "Flash"; break;
			case 0x22: strUsage = "Feature"; break;
			case 0x23: strUsage = "Hold"; break;
			case 0x24: strUsage = "Redial"; break;
			case 0x25: strUsage = "Transfer"; break;
			case 0x26: strUsage = "Drop"; break;
			case 0x27: strUsage = "Park"; break;
			case 0x28: strUsage = "Forward Calls"; break;
			case 0x29: strUsage = "Alternate Function"; break;
			case 0x2A: strUsage = "Line"; break;
			case 0x2B: strUsage = "Speaker Phone"; break;
			case 0x2C: strUsage = "Conference"; break;
			case 0x2D: strUsage = "Ring Enable"; break;
			case 0x2E: strUsage = "Ring Select"; break;
			case 0x2F: strUsage = "Phone Mute"; break;
			case 0x30: strUsage = "Caller ID"; break;
			case 0x31: strUsage = "Send"; break;
			case 0x50: strUsage = "Speed Dial"; break;
			case 0x51: strUsage = "Store Number"; break;
			case 0x52: strUsage = "Recall Number"; break;
			case 0x53: strUsage = "Phone Directory"; break;
			case 0x70: strUsage = "Voice Mail"; break;
			case 0x71: strUsage = "creen Calls"; break;
			case 0x72: strUsage = "Do Not Disturb"; break;
			case 0x73: strUsage = "Message"; break;
			case 0x74: strUsage = "Answer On/Off"; break;
			case 0x90: strUsage = "Inside Dial Tone"; break;
			case 0x91: strUsage = "Outside Dial Tone"; break;
			case 0x92: strUsage = "Inside Ring Tone"; break;
			case 0x93: strUsage = "Outside Ring Tone"; break;
			case 0x94: strUsage = "Priority Ring Tone"; break;
			case 0x95: strUsage = "Inside Ringback"; break;
			case 0x96: strUsage = "Priority Ringback"; break;
			case 0x97: strUsage = "Line Busy Tone"; break;
			case 0x98: strUsage = "Reorder Tone"; break;
			case 0x99: strUsage = "Call Waiting Tone"; break;
			case 0x9A: strUsage = "Confirmation Tone 1"; break;
			case 0x9B: strUsage = "Confirmation Tone 2"; break;
			case 0x9C: strUsage = "Tones Off"; break;
			case 0x9D: strUsage = "Outside Ringback"; break;
			case 0x9E: strUsage = "Ringer"; break;
			case 0xB0: strUsage = "Phone Key 0"; break;
			case 0xB1: strUsage = "Phone Key 1"; break;
			case 0xB2: strUsage = "Phone Key 2"; break;
			case 0xB3: strUsage = "Phone Key 3"; break;
			case 0xB4: strUsage = "Phone Key 4"; break;
			case 0xB5: strUsage = "Phone Key 5"; break;
			case 0xB6: strUsage = "Phone Key 6"; break;
			case 0xB7: strUsage = "Phone Key 7"; break;
			case 0xB8: strUsage = "Phone Key 8"; break;
			case 0xB9: strUsage = "Phone Key 9"; break;
			case 0xBA: strUsage = "Phone Key Star"; break;
			case 0xBB: strUsage = "Phone Key Pound"; break;
			case 0xBC: strUsage = "Phone Key A"; break;
			case 0xBD: strUsage = "Phone Key B"; break;
			case 0xBE: strUsage = "Phone Key C"; break;
			case 0xBF: strUsage = "Phone Key D"; break;			
			default:
				{	
					bRetStatus = FALSE;
					strUsage.Format("Usage:0x%X", pItemData->Usage);
				}
			}
		}
		break;

	case 0x0C:
		{
			strUsagePage = "Consumer";

			switch(pItemData->Usage)
			{
			case 0x00: strUsage = "Unassigned"; break;
			case 0x01: strUsage = "Consumer Control"; break;
			case 0x02: strUsage = "Numeric Key Pad"; break;
			case 0x03: strUsage = "Programmable Buttons"; break;
			case 0x04: strUsage = "Microphone"; break;
			case 0x05: strUsage = "Headphone"; break;
			case 0x06: strUsage = "Graphic Equalizer"; break;
			case 0x20: strUsage = "+10"; break;
			case 0x21: strUsage = "+100"; break;
			case 0x22: strUsage = "AM/PM"; break;
			case 0x30: strUsage = "Power"; break;
			case 0x31: strUsage = "Reset"; break;
			case 0x32: strUsage = "Sleep"; break;
			case 0x33: strUsage = "Sleep After"; break;
			case 0x34: strUsage = "Sleep Mode"; break;
			case 0x35: strUsage = "Illumination"; break;
			case 0x36: strUsage = "Function Buttons"; break;
			case 0x40: strUsage = "Menu"; break;
			case 0x41: strUsage = "Menu  Pick"; break;
			case 0x42: strUsage = "Menu Up"; break;
			case 0x43: strUsage = "Menu Down"; break;
			case 0x44: strUsage = "Menu Left"; break;
			case 0x45: strUsage = "Menu Right"; break;
			case 0x46: strUsage = "Menu Escape"; break;
			case 0x47: strUsage = "Menu Value Increase"; break;
			case 0x48: strUsage = "Menu Value Decrease"; break;
			case 0x60: strUsage = "Data On Screen"; break;
			case 0x61: strUsage = "Closed Caption"; break;
			case 0x62: strUsage = "Closed Caption Select"; break;
			case 0x63: strUsage = "VCR/TV"; break;
			case 0x64: strUsage = "Broadcast Mode"; break;
			case 0x65: strUsage = "Snapshot"; break;
			case 0x66: strUsage = "Still"; break;
			case 0x80: strUsage = "Selection"; break;
			case 0x81: strUsage = "Assign Selection"; break;
			case 0x82: strUsage = "Mode Step"; break;
			case 0x83: strUsage = "Recall Last"; break;
			case 0x84: strUsage = "Enter Channel"; break;
			case 0x85: strUsage = "Order Movie"; break;
			case 0x86: strUsage = "Channel"; break;
			case 0x87: strUsage = "Media Selection"; break;
			case 0x88: strUsage = "Media Select Computer"; break;
			case 0x89: strUsage = "Media Select TV"; break;
			case 0x8A: strUsage = "Media Select WWW"; break;
			case 0x8B: strUsage = "Media Select DVD"; break;
			case 0x8C: strUsage = "Media Select Telephone"; break;
			case 0x8D: strUsage = "Media Select Program Guide"; break;
			case 0x8E: strUsage = "Media Select Video Phone"; break;
			case 0x8F: strUsage = "Media Select Games"; break;
			case 0x90: strUsage = "Media Select Messages"; break;
			case 0x91: strUsage = "Media Select CD"; break;
			case 0x92: strUsage = "Media Select VCR"; break;
			case 0x93: strUsage = "Media Select Tuner"; break;
			case 0x94: strUsage = "Quit"; break;
			case 0x95: strUsage = "Help"; break;
			case 0x96: strUsage = "Media Select Tape"; break;
			case 0x97: strUsage = "Media Select Cable"; break;
			case 0x98: strUsage = "Media Select Satellite"; break;
			case 0x99: strUsage = "Media Select Security"; break;
			case 0x9A: strUsage = "Media Select Home"; break;
			case 0x9B: strUsage = "Media Select Call"; break;
			case 0x9C: strUsage = "Channel Increment"; break;
			case 0x9D: strUsage = "Channel Decrement"; break;
			case 0x9E: strUsage = "Media Select SAP"; break;
			case 0xA0: strUsage = "VCR Plus"; break;
			case 0xA1: strUsage = "Once"; break;
			case 0xA2: strUsage = "Daily"; break;
			case 0xA3: strUsage = "Weekly"; break;
			case 0xA4: strUsage = "Monthly"; break;
			case 0xB0: strUsage = "Play"; break;
			case 0xB1: strUsage = "Pause"; break;
			case 0xB2: strUsage = "Record"; break;
			case 0xB3: strUsage = "Fast Forward"; break;
			case 0xB4: strUsage = "Rewind"; break;
			case 0xB5: strUsage = "Scan Next Track"; break;
			case 0xB6: strUsage = "Scan Previous Track"; break;
			case 0xB7: strUsage = "Stop"; break;
			case 0xB8: strUsage = "Eject"; break;
			case 0xB9: strUsage = "Random Play"; break;
			case 0xBA: strUsage = "Select Disc"; break;
			case 0xBB: strUsage = "Enter Disc"; break;
			case 0xBC: strUsage = "Repeat"; break;
			case 0xBD: strUsage = "Tracking"; break;
			case 0xBE: strUsage = "Track Normal"; break;
			case 0xBF: strUsage = "Slow Tracking"; break;
			case 0xC0: strUsage = "Frame Forward"; break;
			case 0xC1: strUsage = "Frame Back"; break;
			case 0xC2: strUsage = "Mark"; break;
			case 0xC3: strUsage = "Clear Mark"; break;
			case 0xC4: strUsage = "Repeat From Mark"; break;
			case 0xC5: strUsage = "Return To Mark"; break;
			case 0xC6: strUsage = "Search Mark Forward"; break;
			case 0xC7: strUsage = "Search Mark Backwards"; break;
			case 0xC8: strUsage = "Counter Reset"; break;
			case 0xC9: strUsage = "Show Counter"; break;
			case 0xCA: strUsage = "Tracking Increment"; break;
			case 0xCB: strUsage = "Tracking Decrement"; break;
			case 0xCC: strUsage = "Stop/Eject"; break;
			case 0xE0: strUsage = "Volume"; break;
			case 0xE1: strUsage = "Balance"; break;
			case 0xE2: strUsage = "Mute"; break;
			case 0xE3: strUsage = "Bass"; break;
			case 0xE4: strUsage = "Treble"; break;
			case 0xE5: strUsage = "Bass Boost"; break;
			case 0xE6: strUsage = "Surround Mode"; break;
			case 0xE7: strUsage = "Loudness"; break;
			case 0xE8: strUsage = "MPX"; break;
			case 0xE9: strUsage = "Volume Up"; break;
			case 0xEA: strUsage = "Volume Down"; break;
			case 0xF0: strUsage = "Speed Select"; break;
			case 0xF1: strUsage = "Playback Speed"; break;
			case 0xF2: strUsage = "Standard Play"; break;
			case 0xF3: strUsage = "Long Play"; break;
			case 0xF4: strUsage = "Extended Play"; break;
			case 0xF5: strUsage = "Slow"; break;
			case 0x100: strUsage = "Fan Enable"; break;
			case 0x101: strUsage = "Fan Speed"; break;
			case 0x102: strUsage = "Light"; break;
			case 0x103: strUsage = "Light Illumination Level"; break;
			case 0x104: strUsage = "Climate Control Enable"; break;
			case 0x105: strUsage = "Room Temperature"; break;
			case 0x106: strUsage = "Security Enable"; break;
			case 0x107: strUsage = "Fire Alarm"; break;
			case 0x108: strUsage = "Police Alarm"; break;
			case 0x109: strUsage = "Proximity"; break;
			case 0x10A: strUsage = "Motion"; break;
			case 0x10B: strUsage = "Duress Alarm"; break;
			case 0x10C: strUsage = "Holdup Alarm"; break;
			case 0x10D: strUsage = "Medical Alarm"; break;
			case 0x150: strUsage = "Balance Right"; break;
			case 0x151: strUsage = "Balance Left"; break;
			case 0x152: strUsage = "Bass Increment"; break;
			case 0x153: strUsage = "Bass Decrement"; break;
			case 0x154: strUsage = "Treble Increment"; break;
			case 0x155: strUsage = "Treble Decrement"; break;
			case 0x160: strUsage = "Speaker System"; break;
			case 0x161: strUsage = "Channel Left"; break;
			case 0x162: strUsage = "Channel Right"; break;
			case 0x163: strUsage = "Channel Center"; break;
			case 0x164: strUsage = "Channel Front"; break;
			case 0x165: strUsage = "Channel Center Front"; break;
			case 0x166: strUsage = "Channel Side"; break;
			case 0x167: strUsage = "Channel Surround"; break;
			case 0x168: strUsage = "Channel Low Frequency Enhancement"; break;
			case 0x169: strUsage = "Channel Top"; break;
			case 0x16A: strUsage = "Channel Unknown"; break;
			case 0x170: strUsage = "Sub-channel"; break;
			case 0x171: strUsage = "Sub-channel Increment"; break;
			case 0x172: strUsage = "Sub-channel Decrement"; break;
			case 0x173: strUsage = "Alternate Audio Increment"; break;
			case 0x174: strUsage = "Alternate Audio Decrement"; break;
			case 0x180: strUsage = "Application Launch Buttons"; break;
			case 0x181: strUsage = "AL Launch Button Configuration Tool"; break;
			case 0x182: strUsage = "AL Programmable Button Configuration"; break;
			case 0x183: strUsage = "AL Consumer Control Configuration"; break;
			case 0x184: strUsage = "AL Word Processor"; break;
			case 0x185: strUsage = "AL Text Editor"; break;
			case 0x186: strUsage = "AL Spreadsheet"; break;
			case 0x187: strUsage = "AL Graphics Editor"; break;
			case 0x188: strUsage = "AL Presentation App"; break;
			case 0x189: strUsage = "AL Database App"; break;
			case 0x18A: strUsage = "AL Email Reader"; break;
			case 0x18B: strUsage = "AL Newsreader"; break;
			case 0x18C: strUsage = "AL Voicemail"; break;
			case 0x18D: strUsage = "AL Contacts/Address Book"; break;
			case 0x18E: strUsage = "AL Calendar/Schedule"; break;
			case 0x18F: strUsage = "AL Task/Project Manager"; break;
			case 0x190: strUsage = "AL Log/Journal/Timecard"; break;
			case 0x191: strUsage = "AL Checkbook/Finance"; break;
			case 0x192: strUsage = "AL Calculator"; break;
			case 0x193: strUsage = "AL A/V Capture/Playback"; break;
			case 0x194: strUsage = "AL Local Machine Browser"; break;
			case 0x195: strUsage = "AL LAN/WAN Browser"; break;
			case 0x196: strUsage = "AL Internet Browser"; break;
			case 0x197: strUsage = "AL Remote Networking/ISP Connect"; break;
			case 0x198: strUsage = "AL Network Conference"; break;
			case 0x199: strUsage = "AL Network Chat"; break;
			case 0x19A: strUsage = "AL Telephony/Dialer"; break;
			case 0x19B: strUsage = "AL Logon"; break;
			case 0x19C: strUsage = "AL Logoff"; break;
			case 0x19D: strUsage = "AL Logon/Logoff"; break;
			case 0x19E: strUsage = "AL Terminal Lock/Screensaver"; break;
			case 0x19F: strUsage = "AL Control Panel"; break;
			case 0x1A0: strUsage = "AL Command Line Processor/Run"; break;
			case 0x1A1: strUsage = "AL Process/Task Manager"; break;
			case 0x1A2: strUsage = "AL Select Tast/Application"; break;
			case 0x1A3: strUsage = "AL Next Task/Application"; break;
			case 0x1A4: strUsage = "AL Previous Task/Application"; break;
			case 0x1A5: strUsage = "AL Preemptive Halt Task/Application"; break;
			case 0x1A6: strUsage = "AL Integrated Help Center"; break;
			case 0x1A7: strUsage = "AL Documents"; break;
			case 0x1A8: strUsage = "AL Thesaurus"; break;
			case 0x1A9: strUsage = "AL Dictionary"; break;
			case 0x1AA: strUsage = "AL Desktop"; break;
			case 0x1AB: strUsage = "AL Spell Check"; break;
			case 0x1AC: strUsage = "AL Grammar Check"; break;
			case 0x1AD: strUsage = "AL Wireless Status"; break;
			case 0x1AE: strUsage = "AL Keyboard Layout"; break;
			case 0x1AF: strUsage = "AL Virus Protection"; break;			
			case 0x1B0: strUsage = "AL Encryption"; break;
			case 0x1B1: strUsage = "AL Screen Saver"; break;
			case 0x1B2: strUsage = "AL Alarms"; break;
			case 0x1B3: strUsage = "AL Clock"; break;
			case 0x1B4: strUsage = "AL File Browser"; break;
			case 0x1B5: strUsage = "AL Power Status"; break;
			case 0x1B6: strUsage = "AL Image Browser"; break;
			case 0x1B7: strUsage = "AL Audio Browser"; break;
			case 0x1B8: strUsage = "AL Movie Browser"; break;
			case 0x1B9: strUsage = "AL Digital Rights Manager"; break;
			case 0x1BA: strUsage = "AL Digital Wallet"; break;
			case 0x1BC: strUsage = "AL Instant Messaging"; break;
			case 0x1BD: strUsage = "AL OEM Features/Tips/Tutorial Browser"; break;
			case 0x1BE: strUsage = "AL OEM Help"; break;
			case 0x1BF: strUsage = "AL Online Community"; break;
			case 0x1C0: strUsage = "AL Entertainment Content Browser"; break;
			case 0x1C1: strUsage = "AL Online Shopping Browser"; break;
			case 0x1C2: strUsage = "AL SmartCard Information/Help"; break;
			case 0x1C3: strUsage = "AL Market Monitor/Finance Browser"; break;
			case 0x1C4: strUsage = "AL Customized Corporate News Browser"; break;
			case 0x1C5: strUsage = "AL Online Activity Browser"; break;
			case 0x1C6: strUsage = "AL Research/Search Browser"; break;
			case 0x1C7: strUsage = "AL Audio Player"; break;
			case 0x200: strUsage = "Generic GUI Application Controls"; break;
			case 0x201: strUsage = "AC New"; break;
			case 0x202: strUsage = "AC Open"; break;
			case 0x203: strUsage = "AC Close"; break;
			case 0x204: strUsage = "AC Exit"; break;
			case 0x205: strUsage = "AC Maximize"; break;
			case 0x206: strUsage = "AC Minimize"; break;
			case 0x207: strUsage = "AC Save"; break;
			case 0x208: strUsage = "AC Print"; break;
			case 0x209: strUsage = "AC Properties"; break;
			case 0x21A: strUsage = "AC Undo"; break;
			case 0x21B: strUsage = "AC Copy"; break;
			case 0x21C: strUsage = "AC Cut"; break;
			case 0x21D: strUsage = "AC Paste"; break;
			case 0x21E: strUsage = "AC Select All"; break;
			case 0x21F: strUsage = "AC Find"; break;
			case 0x220: strUsage = "AC Find and Replace"; break;
			case 0x221: strUsage = "AC Search"; break;
			case 0x222: strUsage = "AC Go To"; break;
			case 0x223: strUsage = "AC Home"; break;
			case 0x224: strUsage = "AC Back"; break;
			case 0x225: strUsage = "AC Forward"; break;
			case 0x226: strUsage = "AC Stop"; break;
			case 0x227: strUsage = "AC Refresh"; break;
			case 0x228: strUsage = "AC Previous Link"; break;
			case 0x229: strUsage = "AC Next Link"; break;
			case 0x22A: strUsage = "AC Bookmarks"; break;
			case 0x22B: strUsage = "AC History"; break;
			case 0x22C: strUsage = "AC Subscriptions"; break;
			case 0x22D: strUsage = "AC Zoom In"; break;
			case 0x22E: strUsage = "AC Zoom Out"; break;
			case 0x22F: strUsage = "AC Zoom"; break;
			case 0x230: strUsage = "AC Full Screen View"; break;
			case 0x231: strUsage = "AC Normal View"; break;
			case 0x232: strUsage = "AC View Toggle"; break;
			case 0x233: strUsage = "AC Scroll Up"; break;
			case 0x234: strUsage = "AC Scroll Down"; break;
			case 0x235: strUsage = "AC Scroll"; break;
			case 0x236: strUsage = "AC Pan Left"; break;
			case 0x237: strUsage = "AC Pan Right"; break;
			case 0x238: strUsage = "AC Pan"; break;
			case 0x239: strUsage = "AC New Window"; break;
			case 0x23A: strUsage = "AC Tile Horizontally"; break;
			case 0x23B: strUsage = "AC Tile Vertically"; break;
			case 0x23C: strUsage = "AC Format"; break;
			case 0x23D: strUsage = "AC Edit"; break;
			case 0x23E: strUsage = "AC Bold"; break;
			case 0x23F: strUsage = "AC Italics"; break;
			case 0x240: strUsage = "AC Underline"; break;
			case 0x241: strUsage = "AC Strikethrough"; break;
			case 0x242: strUsage = "AC Subscript"; break;
			case 0x243: strUsage = "AC Superscript"; break;
			case 0x244: strUsage = "AC All Caps"; break;
			case 0x245: strUsage = "AC Rotate"; break;
			case 0x246: strUsage = "AC Resize"; break;
			case 0x247: strUsage = "AC Flip Horizontal"; break;
			case 0x248: strUsage = "AC Flip Vertical"; break;
			case 0x249: strUsage = "AC Mirror Horizontal"; break;
			case 0x24A: strUsage = "AC Mirror Vertical"; break;
			case 0x24B: strUsage = "AC Front Select"; break;
			case 0x24C: strUsage = "AC Font Color"; break;
			case 0x24D: strUsage = "AC Font Size"; break;
			case 0x24E: strUsage = "AC Justify Left"; break;
			case 0x24F: strUsage = "AC Justity Center H"; break;
			case 0x250: strUsage = "AC Justify Right"; break;
			case 0x251: strUsage = "AC Justify Block H"; break;
			case 0x252: strUsage = "AC Justify Top"; break;
			case 0x253: strUsage = "AC Justify Center V"; break;
			case 0x254: strUsage = "AC Justify Bottom"; break;
			case 0x255: strUsage = "AC Justify Block V"; break;
			case 0x256: strUsage = "AC Indent Decrease"; break;
			case 0x257: strUsage = "AC Indent Increase"; break;
			case 0x258: strUsage = "AC Numbered List"; break;
			case 0x259: strUsage = "AC Restart Numbering"; break;
			case 0x25A: strUsage = "AC Bulleted List"; break;
			case 0x25B: strUsage = "AC Promote"; break;
			case 0x25C: strUsage = "AC Demote"; break;
			case 0x25D: strUsage = "AC Yes"; break;
			case 0x25E: strUsage = "AC No"; break;
			case 0x25F: strUsage = "AC Cancel"; break;
			case 0x260: strUsage = "AC Catalog"; break;
			case 0x261: strUsage = "AC Buy/Checkout"; break;
			case 0x262: strUsage = "AC Add to Cart"; break;
			case 0x263: strUsage = "AC Expand"; break;
			case 0x264: strUsage = "AC Expand All"; break;
			case 0x265: strUsage = "AC Collapse"; break;
			case 0x266: strUsage = "AC Collapse All"; break;
			case 0x267: strUsage = "AC Print Preview"; break;
			case 0x268: strUsage = "AC Paste Special"; break;
			case 0x269: strUsage = "AC Insert Mode"; break;
			case 0x26A: strUsage = "AC Delete"; break;
			case 0x26B: strUsage = "AC Lock"; break;
			case 0x26C: strUsage = "AC Unlock"; break;
			case 0x26D: strUsage = "AC Protect"; break;
			case 0x26E: strUsage = "AC Unprotect"; break;
			case 0x26F: strUsage = "AC Attach Comment"; break;
			case 0x270: strUsage = "AC Delete Comment"; break;
			case 0x271: strUsage = "AC View Comment"; break;
			case 0x272: strUsage = "AC Select Word"; break;
			case 0x273: strUsage = "AC Select Sentence"; break;
			case 0x274: strUsage = "AC Select Paragraph"; break;
			case 0x275: strUsage = "AC Select Column"; break;
			case 0x276: strUsage = "AC Select Row"; break;
			case 0x277: strUsage = "AC Select Table"; break;
			case 0x278: strUsage = "AC Select Object"; break;
			case 0x279: strUsage = "AC Redo/Repeat"; break;
			case 0x27A: strUsage = "AC Sort"; break;
			case 0x27B: strUsage = "AC Sort Ascending"; break;
			case 0x27C: strUsage = "AC Sort Descending"; break;
			case 0x27D: strUsage = "AC Filter"; break;
			case 0x27E: strUsage = "AC Set Clock"; break;
			case 0x27F: strUsage = "AC View Clock"; break;
			case 0x280: strUsage = "AC Select Time Zone"; break;
			case 0x281: strUsage = "AC Edit Time Zones"; break;
			case 0x282: strUsage = "AC Set Alarm"; break;
			case 0x283: strUsage = "AC Clear Alarm"; break;
			case 0x284: strUsage = "AC Snooze Alarm"; break;
			case 0x285: strUsage = "AC Reset Alarm"; break;
			case 0x286: strUsage = "AC Synchronize"; break;
			case 0x287: strUsage = "AC Send/Receive"; break;
			case 0x288: strUsage = "AC Send To"; break;
			case 0x289: strUsage = "AC Reply"; break;
			case 0x28A: strUsage = "AC Reply All"; break;
			case 0x28B: strUsage = "AC Forward Msg"; break;
			case 0x28C: strUsage = "AC Send"; break;
			case 0x28D: strUsage = "AC Attach File"; break;
			case 0x28E: strUsage = "AC Upload"; break;
			case 0x28F: strUsage = "AC Download"; break;
			case 0x290: strUsage = "AC Set Borders"; break;
			case 0x291: strUsage = "AC Insert Row"; break;
			case 0x292: strUsage = "AC Insert Column"; break;
			case 0x293: strUsage = "AC Insert File"; break;
			case 0x294: strUsage = "AC Insert Picture"; break;
			case 0x295: strUsage = "AC Insert Object"; break;
			case 0x296: strUsage = "AC Insert Symbol"; break;
			case 0x297: strUsage = "AC Save and Close"; break;
			case 0x298: strUsage = "AC Rename"; break;
			case 0x299: strUsage = "AC Merge"; break;
			case 0x29A: strUsage = "AC Split"; break;
			case 0x29B: strUsage = "AC Distribute Horizontally"; break;
			case 0x29C: strUsage = "AC Distribute Vertically"; break;

			default:
				{
					bRetStatus = FALSE;
					strUsage.Format("Usage:0x%X", pItemData->Usage);
				}
			}
		}
		break;

	case 0x0D:
		{
			strUsagePage = "Digitizer";

			switch(pItemData->Usage)
			{
			case 0x00: strUsage = "Undefined"; break;
			case 0x01: strUsage = "Digitizer"; break;
			case 0x02: strUsage = "Pen"; break;
			case 0x03: strUsage = "Light Pen"; break;
			case 0x04: strUsage = "Touch Screen"; break;
			case 0x05: strUsage = "Touch Pad"; break;
			case 0x06: strUsage = "White Board"; break;
			case 0x07: strUsage = "Coordinate Measuring Machine"; break;
			case 0x08: strUsage = "3-D Digitizer"; break;
			case 0x09: strUsage = "Stereo Plotter"; break;
			case 0x0A: strUsage = "Articulated Arm"; break;
			case 0x0B: strUsage = "Armature"; break;
			case 0x0C: strUsage = "Multiple Point Digitizer"; break;
			case 0x0D: strUsage = "Free Space Wand"; break;
			case 0x20: strUsage = "Stylus"; break;
			case 0x21: strUsage = "Puck"; break;
			case 0x22: strUsage = "Finger"; break;
			case 0x30: strUsage = "Tip Pressure"; break;
			case 0x31: strUsage = "Barrel Pressure"; break;
			case 0x32: strUsage = "In Range"; break;
			case 0x33: strUsage = "Touch"; break;
			case 0x34: strUsage = "Untouch"; break;
			case 0x35: strUsage = "Tap"; break;
			case 0x36: strUsage = "Quality"; break;
			case 0x37: strUsage = "Data Valid"; break;
			case 0x38: strUsage = "Transducer Index"; break;
			case 0x39: strUsage = "Tablet Function Keys"; break;
			case 0x3A: strUsage = "Program Change Keys"; break;
			case 0x3B: strUsage = "Battery Strength"; break;
			case 0x3C: strUsage = "Invert"; break;
			case 0x3D: strUsage = "X Tilt"; break;
			case 0x3E: strUsage = "Y Tilt"; break;
			case 0x3F: strUsage = "Azimuth"; break;
			case 0x40: strUsage = "Altitude"; break;
			case 0x41: strUsage = "Twist"; break;
			case 0x42: strUsage = "Tip Switch"; break;
			case 0x43: strUsage = "Secondary Tip Switch"; break;
			case 0x44: strUsage = "Barrel Switch"; break;
			case 0x45: strUsage = "Eraser"; break;
			case 0x46: strUsage = "Tablet Pick"; break;
			default:
				{
					bRetStatus = FALSE;
					strUsage.Format("Usage:0x%X", pItemData->Usage);
				}
			}
		}
		break;

	case 0x0F:
		{
			strUsagePage = "Physical Interface Device";
			strUsage.Format("Usage:0x%X", pItemData->Usage);
		}
		break;

	case 0x10:
		{
			strUsagePage = "Unicode";
			strUsage.Format("Unicode Char:u%04x", pItemData->Usage);
		}
		break;

	case 0x14:
		{
			strUsagePage = "Alphanumeric Display";

			switch(pItemData->Usage)
			{
			case 0x00: strUsage = "Undefined"; break;
			case 0x01: strUsage = "Alphanumeric Display"; break;
			case 0x02: strUsage = "Bitmapped Display"; break;
			case 0x20: strUsage = "Display Attributes Report"; break;
			case 0x21: strUsage = "ASCII Character Set"; break;
			case 0x22: strUsage = "Data Read Back"; break;
			case 0x23: strUsage = "Font Read Back"; break;
			case 0x24: strUsage = "Display Control Report"; break;
			case 0x25: strUsage = "Clear Display"; break;
			case 0x26: strUsage = "Display Enable"; break;
			case 0x27: strUsage = "Screen Saver Delay"; break;
			case 0x28: strUsage = "Screen Saver Enable"; break;
			case 0x29: strUsage = "Vertical Scroll"; break;
			case 0x2A: strUsage = "Horizontal Scroll"; break;
			case 0x2B: strUsage = "Character Report"; break;
			case 0x2C: strUsage = "Display Data"; break;
			case 0x2D: strUsage = "Display Status"; break;
			case 0x2E: strUsage = "Stat Not Ready"; break;
			case 0x2F: strUsage = "Stat Ready"; break;
			case 0x30: strUsage = "Err Not a loadable character"; break;
			case 0x31: strUsage = "Err Font data cannot be read"; break;
			case 0x32: strUsage = "Cursor Position Report"; break;
			case 0x33: strUsage = "Row"; break;
			case 0x34: strUsage = "Column"; break;
			case 0x35: strUsage = "Rows"; break;
			case 0x36: strUsage = "Columns"; break;
			case 0x37: strUsage = "Cursor Pixel Positioning"; break;
			case 0x38: strUsage = "Cursor Mode"; break;
			case 0x39: strUsage = "Cursor Enable"; break;
			case 0x3A: strUsage = "Cursor Blink"; break;
			case 0x3B: strUsage = "Font Report"; break;
			case 0x3C: strUsage = "Font Data"; break;
			case 0x3D: strUsage = "Character Width"; break;
			case 0x3E: strUsage = "Character Height"; break;
			case 0x3F: strUsage = "Character Spacing Horizontal"; break;
			case 0x40: strUsage = "Character Spacing Vertical"; break;
			case 0x41: strUsage = "Unicode Character Set"; break;
			case 0x42: strUsage = "Font 7-Segment"; break;
			case 0x43: strUsage = "7-Segment Direct Map"; break;
			case 0x44: strUsage = "Font 14-Segment"; break;
			case 0x45: strUsage = "14-Segment Direct Map"; break;
			case 0x46: strUsage = "Display Brightness"; break;
			case 0x47: strUsage = "Display Contrast"; break;
			case 0x48: strUsage = "Character Attribute"; break;
			case 0x49: strUsage = "Attribute Readback"; break;
			case 0x4A: strUsage = "Attribute Data"; break;
			case 0x4B: strUsage = "Char Attr Enhance"; break;
			case 0x4C: strUsage = "Char Attr Underline"; break;
			case 0x4D: strUsage = "Char Attr Blink"; break;
			case 0x80: strUsage = "Bitmap Size X"; break;
			case 0x81: strUsage = "Bitmap Size Y"; break;
			case 0x83: strUsage = "Bit Depth Format"; break;
			case 0x84: strUsage = "Display Orientation"; break;
			case 0x85: strUsage = "Palette Report"; break;
			case 0x86: strUsage = "Palette Data Size"; break;
			case 0x87: strUsage = "Palette Data Offset"; break;
			case 0x88: strUsage = "Palette Data"; break;
			case 0x8A: strUsage = "Blit Report"; break;
			case 0x8B: strUsage = "Blit Rectangle X1"; break;
			case 0x8C: strUsage = "Blit Rectangle Y1"; break;
			case 0x8D: strUsage = "Blit Rectangle X2"; break;
			case 0x8E: strUsage = "Blit Rectangle Y2"; break;
			case 0x8F: strUsage = "Blit Data"; break;
			case 0x90: strUsage = "Soft Button"; break;
			case 0x91: strUsage = "Soft Button ID"; break;
			case 0x92: strUsage = "Soft Button Side"; break;
			case 0x93: strUsage = "Soft Button Offset 1"; break;
			case 0x94: strUsage = "Soft Button Offset 2"; break;
			case 0x95: strUsage = "Soft Button Report"; break;

			default:
				{
					bRetStatus = FALSE;
					strUsage.Format("Usage:0x%X", pItemData->Usage);
				}
			}
		}
		break;

	case 0x40:
		{
			strUsagePage = "Medical Instrument";

			switch(pItemData->Usage)
			{
			case 0x00: strUsage = "Undefined"; break;
			case 0x01: strUsage = "Medical Ultrasound"; break;
			case 0x20: strUsage = "VCR/Acquisition"; break;
			case 0x21: strUsage = "Freeze/Thaw"; break;
			case 0x22: strUsage = "Clip Store"; break;
			case 0x23: strUsage = "Update"; break;
			case 0x24: strUsage = "Next"; break;
			case 0x25: strUsage = "Save"; break;
			case 0x26: strUsage = "Print"; break;
			case 0x27: strUsage = "Microphone Enable"; break;
			case 0x40: strUsage = "Cine"; break;
			case 0x41: strUsage = "Transmit Power"; break;
			case 0x42: strUsage = "Volume"; break;
			case 0x43: strUsage = "Focus"; break;
			case 0x44: strUsage = "Depth"; break;
			case 0x60: strUsage = "Soft Step - Primary"; break;
			case 0x61: strUsage = "Soft Step - Secondary"; break;
			case 0x70: strUsage = "Depth Gain Compensation"; break;
			case 0x80: strUsage = "Zoom Select"; break;
			case 0x81: strUsage = "Zoom Adjust"; break;
			case 0x82: strUsage = "Spectral Doppler Mode Select"; break;
			case 0x83: strUsage = "Spectral Doppler Adjust"; break;
			case 0x84: strUsage = "Color Doppler Mode Select"; break;
			case 0x85: strUsage = "Color Doppler Adjust"; break;
			case 0x86: strUsage = "Motion Mode Select"; break;
			case 0x87: strUsage = "Motion Mode Adjust"; break;
			case 0x88: strUsage = "2-D Mode Select"; break;
			case 0x89: strUsage = "2-D Mode Adjust"; break;			
			case 0xA0: strUsage = "Soft Control Select"; break;
			case 0xA1: strUsage = "Soft Control Adjust"; break;

			default:
				{
					bRetStatus = FALSE;
					strUsage.Format("Usage:0x%X", pItemData->Usage);
				}
			}
		}
		break;

	case 0x80:
		{
			strUsagePage = "Monitor";

			switch(pItemData->Usage)
			{
			case 0x00: strUsage = "Undefined"; break;
			case 0x01: strUsage = "Monitor Control"; break;
			case 0x02: strUsage = "EDID Information"; break;
			case 0x03: strUsage = "VDIF Information"; break;
			case 0x04: strUsage = "VESA Version"; break;
			case 0x05: strUsage = "On Screen Display"; break;
			case 0x06: strUsage = "Auto Size Center"; break;
			case 0x07: strUsage = "Polarity Horz Synch"; break;
			case 0x08: strUsage = "Polarity Vert Synch"; break;
			case 0x09: strUsage = "Sync Type"; break;
			case 0x0A: strUsage = "Screen Position"; break;
			case 0x0B: strUsage = "Horizontal Frequency"; break;
			case 0x0C: strUsage = "Vertical Frequency"; break;
			default:
				{
					bRetStatus = FALSE;
					strUsage.Format("Usage:0x%X", pItemData->Usage);
				}
			}
		}
		break;

	case 0x81:
		{
			strUsagePage = "Monitor Enumerated Values";
			if(pItemData->Usage)
			{
				strUsage.Format("Enum %d", pItemData->Usage);
			}
			else
			{
				strUsage.Format("unassigned");
			}
		}
		break;

	case 0x82:
		{
			strUsagePage = "VESA Virtual Control";

			switch(pItemData->Usage)
			{
			case 0x10: strUsage = "Brightness"; break;
			case 0x12: strUsage = "Contrast"; break;
			case 0x16: strUsage = "Video Gain Red"; break;
			case 0x18: strUsage = "Video Gain Green"; break;
			case 0x1A: strUsage = "Video Gain Blue"; break;
			case 0x1C: strUsage = "Focus"; break;
			case 0x20: strUsage = "Horizontal Position"; break;
			case 0x22: strUsage = "Horizontal Size"; break;
			case 0x24: strUsage = "Horizontal Pincushion"; break;
			case 0x26: strUsage = "Horizontal Pincushion Balance"; break;
			case 0x28: strUsage = "Horizontal Misconvergence"; break;
			case 0x2A: strUsage = "Horizontal Linearity"; break;
			case 0x2C: strUsage = "Horizontal Linearity Balance"; break;
			case 0x30: strUsage = "Vertical Position"; break;
			case 0x32: strUsage = "Vertical Size"; break;
			case 0x34: strUsage = "Vertical Pincushion"; break;
			case 0x36: strUsage = "Vertical Pincushion Balance"; break;
			case 0x38: strUsage = "Vertical Misconvergence"; break;
			case 0x3A: strUsage = "Vertical Linearity"; break;
			case 0x3C: strUsage = "Vertical Linearity Balance"; break;
			case 0x40: strUsage = "Parallelogram Distortion"; break;
			case 0x42: strUsage = "Trapezoidal Distortion"; break;
			case 0x44: strUsage = "Tilt"; break;
			case 0x46: strUsage = "Top Corner Distortion Control"; break;
			case 0x48: strUsage = "Top Corner Distortion Balance"; break;
			case 0x4A: strUsage = "Bottom Corner Distortion Control"; break;
			case 0x4C: strUsage = "Bottom Corner Distortion Balance"; break;
			case 0x56: strUsage = "Moiré Horizontal"; break;
			case 0x58: strUsage = "Moiré Vertical"; break;
			case 0x5E: strUsage = "Input Level Select"; break;
			case 0x60: strUsage = "Input Source Select"; break;
			case 0x62: strUsage = "Stereo Mode"; break;
			case 0x6C: strUsage = "Video Black Level Red"; break;
			case 0x6E: strUsage = "Video Black Level Green"; break;
			case 0x70: strUsage = "Video Black Level Blue"; break;			
			default:
				{
					bRetStatus = FALSE;
					strUsage.Format("Usage:0x%X", pItemData->Usage);
				}
			}
		}
		break;

	case 0x83:
		{
			strUsagePage = "VESA Command";
			
			switch(pItemData->Usage)
			{
			case 0x00: strUsage += "Undefined"; break;
			case 0x01: strUsage += "Settings"; break;
			case 0x02: strUsage += "Degauss"; break;
			default:
				{
					bRetStatus = FALSE;
					strUsage.Format("Usage:0x%X", pItemData->Usage);
				}
			}
		}
		break;

	case 0x84:
		{
			strUsagePage = "Power Device";

			switch(pItemData->Usage)
			{
			case 0x00: strUsage = "Undefined"; break;
			case 0x01: strUsage = "iName"; break;
			case 0x02: strUsage = "PresentStatus"; break;
			case 0x03: strUsage = "ChangedStatus"; break;
			case 0x04: strUsage = "UPS"; break;
			case 0x05: strUsage = "PowerSupply"; break;
			case 0x10: strUsage = "BatterySystem"; break;
			case 0x11: strUsage = "BatterySystemID"; break;
			case 0x12: strUsage = "Battery"; break;
			case 0x13: strUsage = "BatteryID"; break;
			case 0x14: strUsage = "Charger"; break;
			case 0x15: strUsage = "ChargerID"; break;
			case 0x16: strUsage = "PowerConverter"; break;
			case 0x17: strUsage = "PowerConverterID"; break;
			case 0x18: strUsage = "OutletSystem"; break;
			case 0x19: strUsage = "OutletSystemID"; break;
			case 0x1A: strUsage = "Input"; break;
			case 0x1B: strUsage = "InputID"; break;
			case 0x1C: strUsage = "Output"; break;
			case 0x1D: strUsage = "OutputID"; break;
			case 0x1E: strUsage = "Flow"; break;
			case 0x1F: strUsage = "FlowID"; break;
			case 0x20: strUsage = "Outlet"; break;
			case 0x21: strUsage = "OutletID"; break;
			case 0x22: strUsage = "Gang"; break;
			case 0x23: strUsage = "GangID"; break;
			case 0x24: strUsage = "Sink"; break;
			case 0x25: strUsage = "SinkID"; break;
			case 0x30: strUsage = "Voltage"; break;
			case 0x31: strUsage = "Current"; break;
			case 0x32: strUsage = "Frequency"; break;
			case 0x33: strUsage = "ApparentPower"; break;
			case 0x34: strUsage = "ActivePower"; break;
			case 0x35: strUsage = "PercentLoad"; break;
			case 0x36: strUsage = "Temperature"; break;
			case 0x37: strUsage = "Humidity"; break;
			case 0x40: strUsage = "ConfigVoltage"; break;
			case 0x41: strUsage = "ConfigCurrent"; break;
			case 0x42: strUsage = "ConfigFrequency"; break;
			case 0x43: strUsage = "ConfigApparentPower"; break;
			case 0x44: strUsage = "ConfigActivePower"; break;
			case 0x45: strUsage = "ConfigPercentLoad"; break;
			case 0x46: strUsage = "ConfigTemperature"; break;
			case 0x47: strUsage = "ConfigHumidity"; break;
			case 0x50: strUsage = "SwitchOnControl"; break;
			case 0x51: strUsage = "SwitchOffControl"; break;
			case 0x52: strUsage = "ToggleControl"; break;
			case 0x53: strUsage = "LowVoltageTransfer"; break;
			case 0x54: strUsage = "HighVoltageTransfer"; break;
			case 0x55: strUsage = "DelayBeforeReboot"; break;
			case 0x56: strUsage = "DelayBeforeStartup"; break;
			case 0x57: strUsage = "DelayBeforeShutdown"; break;
			case 0x58: strUsage = "Test"; break;
			case 0x59: strUsage = "Vendorspecificcommand"; break;
			case 0x60: strUsage = "Present"; break;
			case 0x61: strUsage = "Good"; break;
			case 0x62: strUsage = "InternalFailure"; break;
			case 0x63: strUsage = "VoltageOutOfRange"; break;
			case 0x64: strUsage = "FrequencyOutOfRange"; break;
			case 0x65: strUsage = "Overload"; break;
			case 0x66: strUsage = "OverCharged"; break;
			case 0x67: strUsage = "OverTemperature"; break;
			case 0x68: strUsage = "ShutdownRequested"; break;
			case 0x69: strUsage = "ShutdownImminent"; break;
			case 0x6A: strUsage = "VendorSpecificAnswerValid"; break;
			case 0x6B: strUsage = "SwitchOn/Off"; break;
			case 0x6C: strUsage = "Switcheble"; break;
			case 0x6D: strUsage = "Used"; break;
			case 0x6E: strUsage = "Boost"; break;
			case 0x6F: strUsage = "Buck"; break;
			case 0x70: strUsage = "Initialized"; break;
			case 0x71: strUsage = "Tested"; break;
			default:
				{
					bRetStatus = FALSE;
					strUsage.Format("Usage:0x%X", pItemData->Usage);
				}
			}
		}
		break;

	case 0x85:
		{
			strUsagePage = "Battery System";

			switch(pItemData->Usage)
			{
			case 0x00: strUsage = "Undefined"; break;
			case 0x01: strUsage = "SMBBatteryMode"; break;
			case 0x02: strUsage = "SMBBatteryStatus"; break;
			case 0x03: strUsage = "SMBAlarmWarning"; break;
			case 0x04: strUsage = "SMBChargerMode"; break;
			case 0x05: strUsage = "SMBChargerStatus"; break;
			case 0x06: strUsage = "SMBChargerSpecInfo"; break;
			case 0x07: strUsage = "SMBSelectorState"; break;
			case 0x08: strUsage = "SMBSelectorPreset"; break;
			case 0x09: strUsage = "SMBSelectorInfo"; break;
			case 0x10: strUsage = "OptionalMfgFunction1"; break;
			case 0x11: strUsage = "OptionalMfgFunction2"; break;
			case 0x12: strUsage = "OptionalMfgFunction3"; break;
			case 0x13: strUsage = "OptionalMfgFunction4"; break;
			case 0x14: strUsage = "OptionalMfgFunction5"; break;
			case 0x15: strUsage = "ConnectionToSMBus"; break;
			case 0x16: strUsage = "OutputConnection"; break;
			case 0x17: strUsage = "ChargerConnection"; break;
			case 0x18: strUsage = "BatteryInsertion"; break;
			case 0x19: strUsage = "Usenext"; break;
			case 0x1A: strUsage = "OKToUse"; break;
			case 0x28: strUsage = "ManufacturerAccess"; break;
			case 0x29: strUsage = "RemainingCapacityLimit"; break;
			case 0x2A: strUsage = "RemainingTimeLimit"; break;
			case 0x2B: strUsage = "AtRate"; break;
			case 0x2C: strUsage = "CapacityMode"; break;
			case 0x2D: strUsage = "BroadcastToCharger"; break;
			case 0x2E: strUsage = "PrimaryBattery"; break;
			case 0x2F: strUsage = "ChargeController"; break;
			case 0x40: strUsage = "TerminateCharge"; break;
			case 0x41: strUsage = "TermminateDischarge"; break;
			case 0x42: strUsage = "BelowRemainingCapacityLimit"; break;
			case 0x43: strUsage = "RemainingTimeLimitExpired"; break;
			case 0x44: strUsage = "Charging"; break;
			case 0x45: strUsage = "Discharging"; break;
			case 0x46: strUsage = "FullyCharged"; break;
			case 0x47: strUsage = "FullyDischarged"; break;
			case 0x48: strUsage = "ConditionningFlag"; break;
			case 0x49: strUsage = "AtRateOK"; break;
			case 0x4A: strUsage = "SMBErrorCode"; break;
			case 0x4B: strUsage = "NeedReplacement"; break;
			case 0x60: strUsage = "AtRateTimeToFull"; break;
			case 0x61: strUsage = "AtRateTimeToEmpty"; break;
			case 0x62: strUsage = "AverageCurrent"; break;
			case 0x63: strUsage = "Maxerror"; break;
			case 0x64: strUsage = "RelativeStateOfCharge"; break;
			case 0x65: strUsage = "AbsoluteStateOfCharge"; break;
			case 0x66: strUsage = "RemainingCapacity"; break;
			case 0x67: strUsage = "FullChargeCapacity"; break;
			case 0x68: strUsage = "RunTimeToEmpty"; break;
			case 0x69: strUsage = "AverageTimeToEmpty"; break;
			case 0x6A: strUsage = "AverageTimeToFull"; break;
			case 0x6B: strUsage = "CycleCount"; break;
			case 0x80: strUsage = "BattPackModelLevel"; break;
			case 0x81: strUsage = "InternalChargeController"; break;
			case 0x82: strUsage = "PrimaryBatterySupport"; break;
			case 0x83: strUsage = "DesignCapacity"; break;
			case 0x84: strUsage = "SpecificationInfo"; break;
			case 0x85: strUsage = "ManufacturerDate"; break;
			case 0x86: strUsage = "SerialNumber"; break;
			case 0x87: strUsage = "iManufacturerName"; break;
			case 0x88: strUsage = "iDevicename"; break;
			case 0x89: strUsage = "iDeviceChemistery"; break;
			case 0x8A: strUsage = "iManufacturerData"; break;
			case 0x8B: strUsage = "Rechargeable"; break;
			case 0x8C: strUsage = "WarningCapacityLimit"; break;
			case 0x8D: strUsage = "CapacityGranularity1"; break;
			case 0x8E: strUsage = "CapacityGranularity2"; break;
			case 0xC0: strUsage = "InhibitCharge"; break;
			case 0xC1: strUsage = "EnablePolling"; break;
			case 0xC2: strUsage = "ResetToZero"; break;
			case 0xD0: strUsage = "ACPresent"; break;
			case 0xD1: strUsage = "BatteryPresent"; break;
			case 0xD2: strUsage = "PowerFail"; break;
			case 0xD3: strUsage = "AlarmInhibited"; break;
			case 0xD4: strUsage = "ThermistorUnderRange"; break;
			case 0xD5: strUsage = "ThermistorHot"; break;
			case 0xD6: strUsage = "ThermistorCold"; break;
			case 0xD7: strUsage = "ThermistorOverRange"; break;
			case 0xD8: strUsage = "VoltageOutOfRange"; break;
			case 0xD9: strUsage = "CurrentOutOfRange"; break;
			case 0xDA: strUsage = "CurrentNotRegulated"; break;
			case 0xDB: strUsage = "VoltageNotRegulated"; break;
			case 0xDC: strUsage = "MasterMode"; break;
			case 0xDD: strUsage = "ChargerBattery/HostControlled"; break;
			case 0xF0: strUsage = "ChargerSpecInfo"; break;
			case 0xF1: strUsage = "ChargerSpecRef"; break;
			case 0xF2: strUsage = "Level2"; break;
			case 0xF3: strUsage = "Level3"; break;
			default:
				{
					bRetStatus = FALSE;
					strUsage.Format("Usage:0x%X", pItemData->Usage);
				}
			}
		}
		break;

	case 0x8C:
		{
			strUsagePage = "Scale Device";
			strUsage.Format("Usage:0x%X", pItemData->Usage);
		}
		break;

	case 0x8D:
		{
			strUsagePage = "Bar Code Scanner";
			strUsage.Format("Usage:0x%X", pItemData->Usage);
		}
		break;

	case 0x8E:
		{
			strUsagePage = "Camera Control";
			strUsage.Format("Usage:0x%X", pItemData->Usage);
		}
		break;

	case 0x8F:
		{
			strUsagePage = "Arcade Device";
			strUsage.Format("Usage:0x%X", pItemData->Usage);
		}
		break;
	default : 
		{
			bRetStatus = FALSE;			
		}
		break;
	}
	return bRetStatus;
}

/*
DESCRIPTION:

  Decode descriptor type

ARGUMENTS:

  [IN] descType		- Descriptor Type

  [OUT] pchDescBuffer		- Desc buffer

  [IN][OUT] pDescBufferLen	- Desc buffer length	

RETURN:

  void
*/
void CHIDInfoGen::GetDescriptorType(UCHAR descType, 
									PUCHAR pchDescBuffer, 
									PUSHORT pDescBufferLen)
{
	CString strDescType;

	switch(descType)
	{
	case CS_HID:
		strDescType = _T("HID");
		break;

	case CS_REPORT:
		strDescType = _T("Report");
		break;

	case CS_PHYSICAL:
		strDescType = _T("Physical Descriptor");
		break;

	default:
		strDescType.Format("0x%X", descType);
	}

	// Update desc buffer if sufficient space is available

	if(pchDescBuffer && (*pDescBufferLen > strDescType.GetLength()))
	{
		memcpy(pchDescBuffer, strDescType.GetBuffer(0), strDescType.GetLength()+1);
	}

	// Update desc buffer space requirement (+1 for NULL char)

	*pDescBufferLen = strDescType.GetLength() + 1;
}
