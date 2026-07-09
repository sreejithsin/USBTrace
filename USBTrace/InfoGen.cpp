/***************************************************************************
*
* Copyright (C) 2004-2013 SysNucleus
*
* NAME:
*	
*	InfoGen.cpp
*
* DESCRIPTION:
*
*	Implementation of CInfoGen.
*   Generate Display Code for general information to be displayed
*	in the Info View (Browser_Control)
*	
*
* HISTORY: 
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	Sep 30, 2004	-	1.0	-	Sreejith	-	Initial Version
*
*	Aug 21, 2005	-	1.1	-	Sreejith	-	Generate_HubInformation 
*												modified not to diplay
*												HubIsBusPowered field.
*
*	Oct 27, 2005	-	1.2	-	Sreejith	-	Added AddBufferCode for
*												for displaying data buffer
*												in tooltip
*
*												Added GetSysInfoCode for
*												displaying system information
*
*												Modified Display Code generation
*												to generate info code for
*												tooltips also.(m_bEnableTables)
*
*	Jan 29, 2006	-	1.3	-	Sreejith	-	Modified code to generate info
*												as HTML/XML/TOOLTIP/TEXT
*
*												Decoded 'value' parameter of
*												CONTROL_TRANFER
*
*												Descriptors decoded and displayed
*												for GET_DESCRIPTOR & 
*												SET_DESCRIPTOR requests
*
*	Sep 05, 2006	-	1.3.1 -	Sreejith	-	Added Generate_DeviceDetailData
*												to display detailed information
*												(hardwareId, serviceName, setup
*												class, guid, symlink etc) for
*												device tree items
*
*	July 30, 2007	-	2.0	-	Sreejith	-	Included (For Vista)
*												URB_FUNCTION_CONTROL_TRANSFER_EX
*
*	Oct 15, 2007	-	2.0.1-	Sreejith	-	Fixed Generate_ControlClassOrVendorRequest
*												Added:
*												URB_FUNCTION_SET_PIPE_IO_POLICY
*												URB_FUNCTION_GET_PIPE_IO_POLICY
*
*	May 1, 2009		-	2.2.8-	Dhanya		-	1. Added Interface Association  
*												Descriptor & String descriptor 
*												decoding
*
*												2. Added decoding of new UserMode IOCTLS 
*												IOCTL_USB_GET_HUB_CAPABILITIES,
*												IOCTL_USB_GET_HUB_CAPABILITIES_Ex,
*												IOCTL_USB_GET_NODE_CONNECTION_INFORMATION_EX,
*												IOCTL_USB_HUB_CYCLE_PORT and
*												IOCTL_USB_USER_REQUEST 
*
*	April 19, 2010	-	2.5.4-	Dhanya		-	Added USB 3.0 Support
*
*	Feb 14, 2011	-	2.6	-	Sreejith	-	1. Added URB_FUNCTION_GET_MS_FEATURE_DESCRIPTOR
*												2. VID/PID Decoding
*
*	Dec 23, 2011	-	2.7	-	Sreejith	-	1. Added decoding of USB_DEVICE_QUALIFIER_DESCRIPTOR
*												2. Decodes all strings referenced (STRING_DESCIPTOR)
*												   in device/configuration/interface descriptors
*
*	March 20, 2013	-	2.8	-	Sreejith	-	1. AddBufferCode performance improvement by using 
*												   hashing for hex to string conversion
*												2. Added bConfigurationValue for Configuration
*												   Descriptor decoding
*												3. HTML Info Gen made W3C compliant
*
****************************************************************************/

#include "stdafx.h"
#include "USBTrace.h"
#include "InfoGen.h"
#include "IrpUrbTextUtils.h"
#include ".\SysInfo\SysInfoDefs.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

CString g_strHexHash[] =
{
	"00", "01", "02", "03", "04", "05", "06", "07", "08", "09", "0A", "0B", "0C", "0D", "0E", "0F",
	"10", "11", "12", "13", "14", "15", "16", "17", "18", "19", "1A", "1B", "1C", "1D", "1E", "1F",
	"20", "21", "22", "23", "24", "25", "26", "27", "28", "29", "2A", "2B", "2C", "2D", "2E", "2F",
	"30", "31", "32", "33", "34", "35", "36", "37", "38", "39", "3A", "3B", "3C", "3D", "3E", "3F",
	"40", "41", "42", "43", "44", "45", "46", "47", "48", "49", "4A", "4B", "4C", "4D", "4E", "4F",
	"50", "51", "52", "53", "54", "55", "56", "57", "58", "59", "5A", "5B", "5C", "5D", "5E", "5F",
	"60", "61", "62", "63", "64", "65", "66", "67", "68", "69", "6A", "6B", "6C", "6D", "6E", "6F",
	"70", "71", "72", "73", "74", "75", "76", "77", "78", "79", "7A", "7B", "7C", "7D", "7E", "7F",
	"80", "81", "82", "83", "84", "85", "86", "87", "88", "89", "8A", "8B", "8C", "8D", "8E", "8F",
	"90", "91", "92", "93", "94", "95", "96", "97", "98", "99", "9A", "9B", "9C", "9D", "9E", "9F",
	"A0", "A1", "A2", "A3", "A4", "A5", "A6", "A7", "A8", "A9", "AA", "AB", "AC", "AD", "AE", "AF",
	"B0", "B1", "B2", "B3", "B4", "B5", "B6", "B7", "B8", "B9", "BA", "BB", "BC", "BD", "BE", "BF",
	"C0", "C1", "C2", "C3", "C4", "C5", "C6", "C7", "C8", "C9", "CA", "CB", "CC", "CD", "CE", "CF",
	"D0", "D1", "D2", "D3", "D4", "D5", "D6", "D7", "D8", "D9", "DA", "DB", "DC", "DD", "DE", "DF",
	"E0", "E1", "E2", "E3", "E4", "E5", "E6", "E7", "E8", "E9", "EA", "EB", "EC", "ED", "EE", "EF",
	"F0", "F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8", "F9", "FA", "FB", "FC", "FD", "FE", "FF"
};


//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CInfoGen::CInfoGen()
{
	m_nStyle = INFOGEN_STYLE_HTML;

	m_addressLimit = NULL;
}


CInfoGen::~CInfoGen()
{
}

/*
DESCRIPTION:

  Generate Display Code for displaying system information

ARGUMENTS:

  [OUT] strInfoCode		- Display Code

RETURN:

  BOOL
*/
BOOL CInfoGen::GetSysInfoCode(CString& strInfoCode)
{
	BOOL retVal = FALSE;
	CString strBuffer;

	do
	{
		// Clear

		strInfoCode.Empty();

		// Generate code for Header String

		GenerateHeaderCode(strInfoCode, _T("System Information"));

		GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));
		{
			GenerateTableEntry(strInfoCode, 
				_T("Computer Name"),
				QueryComputerName());

			GenerateTableEntry(strInfoCode, 
				_T("User Name"),
				QueryUserName());

			GenerateTableEntry(strInfoCode, 
				_T("Explorer Version"),
				DetermineIEVer());
			
			GenerateTableEntry(strInfoCode, 
				_T("Total Memory"),
				QueryTotalRAM());
			
			GenerateTableEntry(strInfoCode, 
				_T("Free Memory"),
				QueryFreeRAM());
		}
		GenerateTableEpilog(strInfoCode);

		retVal = TRUE;
	}
	while(FALSE);

	return retVal;
}

/*
DESCRIPTION:

  Generate Display Code for displaying info about
  usb device selected in USB Device Tree which is to
  be diplayed in the Info View (Browser_Control)

ARGUMENTS:

  [IN] headerStr		- Points to header string

  [IN] usbDeviceInfo	- Points to USBDEVICEINFO

  [OUT] strInfoCode		- Display Code

RETURN:

  BOOL
*/
BOOL CInfoGen::GetUSBTreeInfoCode(PCHAR headerStr, 
								  PUSBDEVICEINFO usbDeviceInfo, 
								  CString& strInfoCode)
{
	BOOL retVal = FALSE;
	CString strBuffer;

	do
	{
		if((NULL == headerStr) || (NULL == usbDeviceInfo))
		{
			TRACE("[GetUSBTreeInfoCode]Invalid input parameter");
			break;
		}

		// Clear

		strInfoCode.Empty();

		//
		// Generate HTML Info Code
		//
		{
			strBuffer = headerStr;

			// Generate code for Header String

			GenerateHeaderCode(strInfoCode, strBuffer);

			// Added in v1.3.1
			// Generate Device Details Info
			{
				Generate_DeviceDetailData(usbDeviceInfo, strInfoCode);
			}

			// Hub Information

			if(NULL != usbDeviceInfo->hubInfo)
			{
				GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));

				Generate_HubInformation(
					&(usbDeviceInfo->hubInfo->u.HubInformation),
					strInfoCode);

				GenerateTableEpilog(strInfoCode);

				// Leave space
				GenerateSpaceCode(strInfoCode);
			}

			// Connection Information

			if(NULL != usbDeviceInfo->connectionInfo)
			{
				ULONG usbConnectionInfoSize = 0;

				GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));

				usbConnectionInfoSize = sizeof(USB_NODE_CONNECTION_INFORMATION) + \
					sizeof(USB_PIPE_INFO) * 30;

				Generate_NodeConnectionInformationEx(
					usbDeviceInfo->connectionInfo,
					usbConnectionInfoSize,
					usbDeviceInfo->stringDescs,
					strInfoCode);

				GenerateTableEpilog(strInfoCode);

				// Leave space
				GenerateSpaceCode(strInfoCode);
			}

			// Configuration Descriptor

			if((NULL != usbDeviceInfo->configDesc) && \
			   (0 != usbDeviceInfo->configDescLen))
			{
				GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));

				Generate_GrandUnifiedDescriptor(
					(PUSB_CONFIGURATION_DESCRIPTOR)(usbDeviceInfo->configDesc + 1),
					usbDeviceInfo->configDescLen,
					usbDeviceInfo->stringDescs,
					strInfoCode);

				GenerateTableEpilog(strInfoCode);

				// Leave space
				GenerateSpaceCode(strInfoCode);
			}
		}

		retVal = TRUE;
	}
	while(FALSE);

	return retVal;
}

/*
DESCRIPTION:

  Generate Display Code for displaying info about
  usb device selected in Driver Tree which is to
  be diplayed in the Info View (Browser_Control)

ARGUMENTS:

  [IN] headerStr		- Points to header string

  [IN] usbDeviceInfo	- Points to USBDEVICEINFO

  [OUT] strInfoCode		- Display Code

RETURN:

  BOOL
*/
BOOL CInfoGen::GetDriverTreeInfoCode(PCHAR headerStr, 
									 PUSBDEVICEINFO usbDeviceInfo, 
									 CString& strInfoCode)
{
	BOOL retVal = FALSE;
	CString strBuffer;

	do
	{
		if((NULL == headerStr) || (NULL == usbDeviceInfo))
		{
			TRACE("[GetDriverTreeInfoCode]Invalid input parameter");
			break;
		}

		// Clear

		strInfoCode.Empty();

		//
		// Generate HTML Info Code
		//
		{
			strBuffer = headerStr;

			// Generate code for Header String

			GenerateHeaderCode(strInfoCode, strBuffer);

			GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));
			{
				// Device Name
				if(usbDeviceInfo->deviceName)
				{
					strBuffer = usbDeviceInfo->deviceName;

					GenerateTableEntry(strInfoCode,
						_T("Device Name"),
						strBuffer);
				}
				
				// Service Name
				if(usbDeviceInfo->serviceName)
				{
					strBuffer = usbDeviceInfo->serviceName;

					GenerateTableEntry(strInfoCode,
						_T("Service Name"),
						strBuffer);
				}

				// Driver binary 
				if(usbDeviceInfo->driverBinaryPathName)
				{
					strBuffer = usbDeviceInfo->driverBinaryPathName;

					GenerateTableEntry(strInfoCode,
						_T("Driver binary"),
						strBuffer);
				}

				// Device Object Address
				if(usbDeviceInfo->deviceObjectAddress)
				{
					GenerateTableEntry(strInfoCode,
						_T("Device Object"),
						(ULONG)usbDeviceInfo->deviceObjectAddress);
				}
			}
			GenerateTableEpilog(strInfoCode);
		}

		retVal = TRUE;
	}
	while(FALSE);

	return retVal;
}

/*
DESCRIPTION:

  Generate Display Code for displaying general
  information about the logData which is to
  be diplayed in the Info View (Browser_Control)

ARGUMENTS:

  [IN] logData		- Points to LOG_DATA

  [OUT] strInfoCode - Display Code

RETURN:

  BOOL
*/
BOOL CInfoGen::GetInfoCode(PLOG_DATA logData, CString& strInfoCode)
{
	BOOL retVal = TRUE;
	BOOL isInternalUsbIoctl = FALSE;
	BOOL isUserModeUsbIoctl = FALSE;
	CString strBuffer;

	do
	{
		if(NULL == logData)
		{
			break;
		}

		// Calculate the (last valid addess within the logData) + 1

		m_addressLimit = PVOID((ULONG_PTR)logData + logData->logDataSize);

		// Clear

		strInfoCode.Empty();

		//
		// Generate HTML Info Code
		//
		{
			// Get Header String

			GetHeaderString(logData, strBuffer);

			// Generate code for Header String

			GenerateHeaderCode(strInfoCode, strBuffer);

			// Generate code for displaying info
			// in a table (parameter, value)

			if(logData->urbPresent)
			{
				// Generate code for Urb Table
				
				GenerateUrbTableCode(logData, strInfoCode); 
			}
			else
			{
				// Generate general info

				GenerateGeneralInfoCode(logData, strInfoCode);
				
				// Leave space

				GenerateSpaceCode(strInfoCode);

				// Generate code for Usb Internal IOCTLs
				
				isInternalUsbIoctl = GenerateInternalUsbIoctlCode(logData, strInfoCode);

				if(isInternalUsbIoctl)
				{
					break;
				}

				// Generate code for Usb UserMode IOCTLs

				isUserModeUsbIoctl = GenerateUsermodeUsbIoctlCode(logData, strInfoCode);

				if(isUserModeUsbIoctl)
				{
					break;
				}

				// Generate code for Irp Table

				GenerateIrpTableCode(logData, strInfoCode);
			}
		}

	}while(FALSE);

	m_addressLimit = NULL;

	return retVal;
}

/*
DESCRIPTION:

  Generates Display Code to display general Irp Info

ARGUMENTS:

  [IN]  logData		- Points to LOG_DATA

  [OUT] strInfoCode - Display Code

RETURN:

  VOID
*/
VOID CInfoGen::GenerateGeneralInfoCode(PLOG_DATA logData, CString& strInfoCode)
{
	CString buffer;
	CHAR strStatus[MAX_PATH];

	do
	{
		if(NULL == logData)
		{
			break;
		}

		// Generate table header
		GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));
		{
			GenerateTableEntry(strInfoCode,
				_T("IRP"),
				(ULONG_PTR)logData->irpPtr);

			strcpy_s(strStatus, sizeof(strStatus), 
				GetNTStatusString(logData->irp.IoStatus.Status));
			buffer.Format("%s (0x%X)", strStatus, logData->irp.IoStatus.Status);

			GenerateTableEntry(strInfoCode,
				_T("Status"),
				buffer);

			if(logData->deviceObject)
			{
				GenerateTableEntry(strInfoCode,
					_T("Device Object"),
					(ULONG)logData->deviceObject);
			}
		}
		// Generate Table Epilog
		GenerateTableEpilog(strInfoCode);
	}
	while(FALSE);
}

/*
DESCRIPTION:

  Generates Display Code to display Irp Info Table

ARGUMENTS:

  [IN]  logData		- Points to LOG_DATA

  [OUT] strInfoCode - Display Code

RETURN:

  VOID
*/
VOID CInfoGen::GenerateIrpTableCode(PLOG_DATA logData, CString& strInfoCode)
{
	// TODO
}

/*
DESCRIPTION:

  Generates Display Code to display UserMode USB IOCTL Info Table

ARGUMENTS:

  [IN]  logData		- Points to LOG_DATA

  [OUT] strInfoCode - Display Code

RETURN:

  [OUT] (BOOL)isUserModeUsbIoctl - Indicates whether the logData corresponds
								   to a user mode usb ioctl
*/
BOOL CInfoGen::GenerateUsermodeUsbIoctlCode(PLOG_DATA logData, CString& strInfoCode)
{
	BOOL isUserModeUsbIoctl = TRUE;
	PVOID userModeUsbIoctlDataPtr = NULL;
	CString strBuffer;

	do
	{
		if(NULL == logData)
		{
			isUserModeUsbIoctl = FALSE;
			break;
		}

		if(IRP_MJ_DEVICE_CONTROL != logData->stack.MajorFunction)
		{
			isUserModeUsbIoctl = FALSE;
			break;
		}

		userModeUsbIoctlDataPtr = \
			(PVOID)((PUCHAR)&(logData->urbHeader) + sizeof(struct _URB_HEADER));

		switch(logData->stack.Parameters.DeviceIoControl.IoControlCode)
		{

		case IOCTL_USB_HCD_GET_STATS_1:
			{
				PHCD_STAT_INFORMATION_1 hcdStatInfo1 = 
					(PHCD_STAT_INFORMATION_1)userModeUsbIoctlDataPtr;

				if(logData->bufferLen < sizeof(HCD_STAT_INFORMATION_1))
				{
					break;
				}

				GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));
				{
					Generate_HCDStatInfo1(hcdStatInfo1, strInfoCode);
				}
				GenerateTableEpilog(strInfoCode);
			}
			break;

		case IOCTL_USB_HCD_GET_STATS_2:
			{
				PHCD_STAT_INFORMATION_2 hcdStatInfo2 = 
					(PHCD_STAT_INFORMATION_2)userModeUsbIoctlDataPtr;

				if(logData->bufferLen < sizeof(HCD_STAT_INFORMATION_2))
				{
					break;
				}

				GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));
				{
					Generate_HCDStatInfo2(hcdStatInfo2, strInfoCode);
				}
				GenerateTableEpilog(strInfoCode);
			}
			break;

		case IOCTL_USB_HCD_DISABLE_PORT:
		case IOCTL_USB_HCD_ENABLE_PORT:
		case IOCTL_USB_DIAGNOSTIC_MODE_ON:
		case IOCTL_USB_DIAGNOSTIC_MODE_OFF:
			{
				// No I/O params for these IOCTLs
			}
			break;

		// Note:
		//
		// IOCTL_USB_GET_ROOT_HUB_NAME & IOCTL_USB_GET_NODE_INFORMATION
		// has the same control code. To distinguish between the two
		// the size of the buffer is checked against 
		// sizeof(USB_NODE_INFORMATION). Buffer len for
		// IOCTL_USB_GET_ROOT_HUB_NAME is variable. 
		//
		// Warning: Todo: 
		//
		// If buffer len for GET_ROOT_HUB_NAME equals sizeof(USB_NODE_INFORMATION)
		//

		case IOCTL_USB_GET_NODE_INFORMATION:
			{
				if(logData->bufferLen == sizeof(USB_NODE_INFORMATION))
				{
					PUSB_NODE_INFORMATION usbNodeInfo = 
						(PUSB_NODE_INFORMATION)userModeUsbIoctlDataPtr;

					GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));
					{
						Generate_NodeInformation(usbNodeInfo, strInfoCode);
					}
					GenerateTableEpilog(strInfoCode);
				}
				else // case IOCTL_USB_GET_ROOT_HUB_NAME
				{
					PUSB_ROOT_HUB_NAME rootHubName = \
						(PUSB_ROOT_HUB_NAME)userModeUsbIoctlDataPtr;

					PCHAR strRootHubName = NULL;
			
					if((logData->bufferLen  == 0) || \
					   (logData->bufferLen < rootHubName->ActualLength))
					{
						break;
					}
			
					GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));
					{
						strRootHubName = WideStrToMultiStr(rootHubName->RootHubName);

						if(strRootHubName)
						{
							GenerateTableEntry(strInfoCode,
								_T("Root Hub Name"),
								strRootHubName);

							free(strRootHubName);
						}
						else
						{
							GenerateTableEntry(strInfoCode,
								_T("Root Hub Name"),
								_T("-"));
						}
					}
					GenerateTableEpilog(strInfoCode);
				}

				break;
			}

		case IOCTL_GET_HCD_DRIVERKEY_NAME:
			{
				PUSB_HCD_DRIVERKEY_NAME hcdDriverKeyName = 
					(PUSB_HCD_DRIVERKEY_NAME)userModeUsbIoctlDataPtr;

				PCHAR strDriverKeyName = NULL;

				if((logData->bufferLen  == 0) || \
				   (logData->bufferLen < hcdDriverKeyName->ActualLength))
				{
					break;
				}

				GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));
				{
					strDriverKeyName = WideStrToMultiStr(hcdDriverKeyName->DriverKeyName);

					if(strDriverKeyName)
					{
						GenerateTableEntry(strInfoCode,
							_T("HCD DriverKeyName"),
							strDriverKeyName);

						free(strDriverKeyName);
					}
					else
					{
						GenerateTableEntry(strInfoCode,
							_T("HCD DriverKeyName"),
							_T("-"));
					}
				}
				GenerateTableEpilog(strInfoCode);
			}
			break;

		case IOCTL_USB_GET_NODE_CONNECTION_INFORMATION:
			{
				PUSB_NODE_CONNECTION_INFORMATION usbNodeConnInfo = 
					(PUSB_NODE_CONNECTION_INFORMATION)userModeUsbIoctlDataPtr;

				if(logData->bufferLen < sizeof(USB_NODE_CONNECTION_INFORMATION))
				{
					break;
				}

				GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));
				{
					Generate_NodeConnectionInformation(usbNodeConnInfo, 
						logData->bufferLen,
						strInfoCode);
				}
				GenerateTableEpilog(strInfoCode);
			}
			break;

		case IOCTL_USB_GET_NODE_CONNECTION_ATTRIBUTES:
			{
				PUSB_NODE_CONNECTION_ATTRIBUTES usbNodeConnAttr =
					(PUSB_NODE_CONNECTION_ATTRIBUTES)userModeUsbIoctlDataPtr;

				if(logData->bufferLen < sizeof(USB_NODE_CONNECTION_ATTRIBUTES))
				{
					break;
				}

				GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));
				{
					GenerateTableEntry(strInfoCode,
						_T("ConnectionIndex"),
						usbNodeConnAttr->ConnectionIndex);

					GetUsbConnectionStatusText(usbNodeConnAttr->ConnectionStatus, strBuffer);

					GenerateTableEntry(strInfoCode,
						_T("ConnectionStatus"),
						strBuffer);

					GenerateTableEntry(strInfoCode,
						_T("PortAttributes"),
						usbNodeConnAttr->PortAttributes);
				}
				GenerateTableEpilog(strInfoCode);
			}
			break;

		case IOCTL_USB_GET_DESCRIPTOR_FROM_NODE_CONNECTION:
			{
				PUSB_DESCRIPTOR_REQUEST usbDescriptorRequest = \
					(PUSB_DESCRIPTOR_REQUEST)userModeUsbIoctlDataPtr;

				if(logData->bufferLen < sizeof(USB_DESCRIPTOR_REQUEST))
				{
					break;
				}

				GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));
				{
					Generate_DescriptorRequest(logData, usbDescriptorRequest, strInfoCode);
				}
				GenerateTableEpilog(strInfoCode);
			}
			break;

		case IOCTL_USB_GET_NODE_CONNECTION_NAME:
			{
				PUSB_NODE_CONNECTION_NAME nodeConnName = 
					(PUSB_NODE_CONNECTION_NAME)userModeUsbIoctlDataPtr;

				PCHAR strNodeConnectionName = NULL;

				if((logData->bufferLen  == 0) || \
				   (logData->bufferLen < nodeConnName->ActualLength))
				{
					break;
				}

				GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));
				{
					GenerateTableEntry(strInfoCode,
						_T("ConnectionIndex"),
						nodeConnName->ConnectionIndex);

					strNodeConnectionName = WideStrToMultiStr(nodeConnName->NodeName);

					if(strNodeConnectionName)
					{
						GenerateTableEntry(strInfoCode,
							_T("NodeName"),
							strNodeConnectionName);

						free(strNodeConnectionName);
					}
					else
					{
						GenerateTableEntry(strInfoCode,
							_T("NodeName"),
							_T("-"));
					}
				}
				GenerateTableEpilog(strInfoCode);
			}
			break;

		case IOCTL_USB_DIAG_IGNORE_HUBS_ON:
		case IOCTL_USB_DIAG_IGNORE_HUBS_OFF:
			{
				// No I/O params for these IOCTLs
			}
			break;

		case IOCTL_USB_GET_NODE_CONNECTION_DRIVERKEY_NAME:
			{
				PUSB_NODE_CONNECTION_DRIVERKEY_NAME nodeConnDriverKeyName = 
					(PUSB_NODE_CONNECTION_DRIVERKEY_NAME)userModeUsbIoctlDataPtr;

				PCHAR strDriverKeyName = NULL;

				if((logData->bufferLen  == 0) || \
				   (logData->bufferLen < nodeConnDriverKeyName->ActualLength))
				{
					break;
				}

				GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));
				{
					GenerateTableEntry(strInfoCode,
						_T("ConnectionIndex"),
						nodeConnDriverKeyName->ConnectionIndex);

					strDriverKeyName = \
						WideStrToMultiStr(nodeConnDriverKeyName->DriverKeyName);

					if(strDriverKeyName)
					{
						GenerateTableEntry(strInfoCode,
							_T("DriverKeyName"),
							nodeConnDriverKeyName->DriverKeyName);

						free(strDriverKeyName);
					}
					else
					{
						GenerateTableEntry(strInfoCode,
							_T("DriverKeyName"),
							_T("-"));
					}
				}
				GenerateTableEpilog(strInfoCode);
			}
			break;

		case IOCTL_USB_GET_HUB_CAPABILITIES:		
			{
				PUSB_HUB_CAPABILITIES getHUBCap = 
					(PUSB_HUB_CAPABILITIES)userModeUsbIoctlDataPtr;

				if(logData->bufferLen < sizeof(USB_HUB_CAPABILITIES))
				{
					break;
				}

				GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));
				
				strBuffer = (getHUBCap->HubIs2xCapable) ? _T("TRUE"):_T("FALSE");
				GenerateTableEntry(strInfoCode, _T("HubIs2xCapable"), strBuffer);

				GenerateTableEpilog(strInfoCode);
			}
			break;

		case IOCTL_USB_GET_HUB_CAPABILITIES_EX:
			{
				PUSB_HUB_CAPABILITIES_EX getHUBCapEx = 
					(PUSB_HUB_CAPABILITIES_EX)userModeUsbIoctlDataPtr;

				if(logData->bufferLen < sizeof(USB_HUB_CAPABILITIES_EX))
				{
					break;
				}

				GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));
				
				GenerateTableEntry(strInfoCode, _T("Hub Capabilities Flag"), 
					getHUBCapEx->CapabilityFlags.ul);

				strBuffer = (getHUBCapEx->CapabilityFlags.HubIsHighSpeedCapable) ? 
					_T("TRUE"):_T("FALSE");
				GenerateTableEntry(strInfoCode, _T("HubIsHighSpeedCapable"), 
					strBuffer);

				strBuffer = (getHUBCapEx->CapabilityFlags.HubIsHighSpeed) ? 
					_T("TRUE"):_T("FALSE");
				GenerateTableEntry(strInfoCode, _T("HubIsHighSpeed"), strBuffer);

				strBuffer = (getHUBCapEx->CapabilityFlags.HubIsMultiTtCapable) ? 
					_T("TRUE"):_T("FALSE");
				GenerateTableEntry(strInfoCode, _T("HubIsMultiTtCapable"), strBuffer);
				
				strBuffer = (getHUBCapEx->CapabilityFlags.HubIsMultiTt) ? 
					_T("TRUE"):_T("FALSE");
				GenerateTableEntry(strInfoCode, _T("HubIsMultiTt"), strBuffer);

				strBuffer = (getHUBCapEx->CapabilityFlags.HubIsRoot) ? 
					_T("TRUE"):_T("FALSE");
				GenerateTableEntry(strInfoCode, _T("HubIsRoot"), strBuffer);

				strBuffer = (getHUBCapEx->CapabilityFlags.HubIsArmedWakeOnConnect) ?
					_T("TRUE"):_T("FALSE");
				GenerateTableEntry(strInfoCode, _T("HubIsArmedWakeOnConnect"), 
					strBuffer);

				strBuffer = (getHUBCapEx->CapabilityFlags.HubIsBusPowered) ? 
					_T("TRUE"):_T("FALSE");
				GenerateTableEntry(strInfoCode, _T("HubIsBusPowered"), strBuffer);

				GenerateTableEpilog(strInfoCode);
			}
			break;

		case IOCTL_USB_GET_NODE_CONNECTION_INFORMATION_EX:
			{
				PUSB_NODE_CONNECTION_INFORMATION_EX usbNodeConnInfoEx = 
					(PUSB_NODE_CONNECTION_INFORMATION_EX)userModeUsbIoctlDataPtr;

				if(logData->bufferLen < sizeof(USB_NODE_CONNECTION_INFORMATION_EX))
				{
					break;
				}

				GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));
				
				Generate_NodeConnectionInformationEx(usbNodeConnInfoEx, 
						logData->bufferLen,
						NULL,
						strInfoCode);
				
				GenerateTableEpilog(strInfoCode);
			}
			break;

		case IOCTL_USB_HUB_CYCLE_PORT:
			{
				// No I/O params for these IOCTL
			}
			break;

		case IOCTL_USB_USER_REQUEST:
			{
				PUSBUSER_REQUEST_HEADER usbUserReq = 
					(PUSBUSER_REQUEST_HEADER)userModeUsbIoctlDataPtr;

				if(logData->bufferLen < sizeof(USBUSER_REQUEST_HEADER))
				{
					break;
				}
				
				GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));

				GenerateTableEntry(strInfoCode, _T("UsbUserRequest"), 
					usbUserReq->UsbUserRequest);

				switch(usbUserReq->UsbUserStatusCode)
				{
				case UsbUserSuccess:
					strBuffer = _T("UsbUserSuccess");
					break;

				case UsbUserNotSupported:
					strBuffer = _T("UsbUserNotSupported");
					break;

				case UsbUserInvalidRequestCode: 
					strBuffer = _T("UsbUserInvalidRequestCode");
					break;

				case UsbUserFeatureDisabled: 
					strBuffer = _T("UsbUserFeatureDisabled");
					break;

				case UsbUserInvalidHeaderParameter: 
					strBuffer = _T("UsbUserInvalidHeaderParameter");
					break;

				case UsbUserInvalidParameter: 
					strBuffer = _T("UsbUserInvalidParameter");
					break;

				case UsbUserMiniportError:
					strBuffer = _T("UsbUserMiniportError");
					break;

				case UsbUserBufferTooSmall:
					strBuffer = _T("UsbUserBufferTooSmall");
					break;

				case UsbUserErrorNotMapped:
					strBuffer = _T("UsbUserErrorNotMapped");
					break;

				case UsbUserDeviceNotStarted:
					strBuffer = _T("UsbUserDeviceNotStarted");
					break;

				case UsbUserNoDeviceConnected:
					strBuffer = _T("UsbUserNoDeviceConnected");
					break;

				default:
					strBuffer.Format("0x%X (UnKnown StatusCode)", usbUserReq->UsbUserStatusCode);
					break;
				}

				GenerateTableEntry(strInfoCode, _T("UsbUserStatusCode"), strBuffer);
				GenerateTableEntry(strInfoCode, _T("Request BufferLength"), usbUserReq->RequestBufferLength);
				GenerateTableEntry(strInfoCode, _T("ActualBufferLength"), usbUserReq->ActualBufferLength);

				// Generate USB user request data info

				Generate_UserRequest(userModeUsbIoctlDataPtr, strInfoCode,
					logData->bufferLen);				

				GenerateTableEpilog(strInfoCode);
			}
			break;

		default:
			isUserModeUsbIoctl = FALSE;
			break;
		}
	}
	while(FALSE);

	return isUserModeUsbIoctl;
}

/*
DESCRIPTION:

  Generates Display Code to display Internal USB IOCTL Info Table

ARGUMENTS:

  [IN]  logData		- Points to LOG_DATA

  [OUT] strInfoCode - Display Code

RETURN:

  [OUT] (BOOL)isInternalUsbIoctl - Indicates whether the logData corresponds
								   to an internal usb ioctl
*/
BOOL CInfoGen::GenerateInternalUsbIoctlCode(PLOG_DATA logData, CString& strInfoCode)
{
	BOOL isInternalUsbIoctl = TRUE;
	PVOID intUsbIoctlDataPtr = NULL;
	CString buffer;

	do
	{
		if(NULL == logData)
		{
			isInternalUsbIoctl = FALSE;
			break;
		}

		if(IRP_MJ_INTERNAL_DEVICE_CONTROL != logData->stack.MajorFunction)
		{
			isInternalUsbIoctl = FALSE;
			break;
		}

		intUsbIoctlDataPtr = \
			(PVOID)((PUCHAR)&(logData->urbHeader) + sizeof(struct _URB_HEADER));

		switch(logData->stack.Parameters.DeviceIoControl.IoControlCode)
		{
		case IOCTL_INTERNAL_USB_RESET_PORT:
			// No I/O params for this IOCTL
			break;

		case IOCTL_INTERNAL_USB_GET_ROOTHUB_PDO:
			{
				GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));
				{
					GenerateTableEntry(strInfoCode, 
						_T("Root Hub PDO"),
						(ULONG_PTR)logData->stack.Parameters.Others.Argument1);

					GenerateTableEntry(strInfoCode, 
						_T("Host Controller FDO"),
						(ULONG_PTR)logData->stack.Parameters.Others.Argument2);
				}
				GenerateTableEpilog(strInfoCode);
			}
			break;

		case IOCTL_INTERNAL_USB_GET_PORT_STATUS:
			{
				if(logData->bufferLen < sizeof(ULONG))
				{
					break;
				}

				GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));
				{
					ULONG portStatus = *((PULONG)intUsbIoctlDataPtr);

					buffer.Format("0x%X", portStatus);

					buffer += _T(" (");

					if(portStatus & USBD_PORT_ENABLED)
					{
						buffer += _T("Enabled, ");
					}
					else
					{
						buffer += _T("Disabled, ");
					}

					if(portStatus & USBD_PORT_CONNECTED)
					{
						buffer += _T("Connected");
					}
					else
					{
						buffer += _T("Not Connected");
					}

					buffer += _T(")");

					GenerateTableEntry(strInfoCode,
						_T("Port Status"),
						buffer);
				}
				GenerateTableEpilog(strInfoCode);
			}
			break;

		case IOCTL_INTERNAL_USB_ENABLE_PORT:
			// No I/O params for this IOCTL
			break;

		case IOCTL_INTERNAL_USB_SUBMIT_IDLE_NOTIFICATION:
			{
				// TODO:

				// This IOCTL data is currently not logged by
				// the urdrv driver since its input structure 
				// comes as a Type3InputBuffer. 
			}
			break;

		case IOCTL_INTERNAL_USB_GET_HUB_COUNT:
			{
				if(logData->bufferLen < sizeof(ULONG))
				{
					break;
				}

				GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));
				{
					ULONG hubCount = *((PULONG)intUsbIoctlDataPtr);

					GenerateTableEntry(strInfoCode,
						_T("Hub Count"),
						hubCount);
				}
				GenerateTableEpilog(strInfoCode);
			}
			break;

		case IOCTL_INTERNAL_USB_CYCLE_PORT:
			// No I/O params for this IOCTL
			break;

		case IOCTL_INTERNAL_USB_GET_HUB_NAME:
			{
				PUSB_ROOT_HUB_NAME rootHubName = (PUSB_ROOT_HUB_NAME)intUsbIoctlDataPtr;

				if((logData->bufferLen  == 0) || \
				   (logData->bufferLen < rootHubName->ActualLength))
				{
					break;
				}

				// Check added in V2.4.3, Build 70 on Jan 12, 2010
				if(rootHubName->ActualLength == 0)
				{
					break;
				}

				GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));
				{
					CHAR buffer[MAX_PATH];
					int len;

					len = (rootHubName->ActualLength - sizeof(rootHubName->ActualLength))/sizeof(WCHAR);
					
					WideCharToMultiByte(CP_ACP,
						0,
						rootHubName->RootHubName,
						len,
						buffer,
						len,
						NULL,
						NULL);

					buffer[len] = '\0';

					GenerateTableEntry(strInfoCode,
						_T("Root Hub Name"),
						buffer);
				}
				GenerateTableEpilog(strInfoCode);
			}
			break;

		case IOCTL_INTERNAL_USB_GET_BUS_INFO:
			{
				PUSB_BUS_NOTIFICATION usbBusNotification = \
					(PUSB_BUS_NOTIFICATION)intUsbIoctlDataPtr;

				if(logData->bufferLen < sizeof(USB_BUS_NOTIFICATION))
				{
					break;
				}

				GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));
				{
					// NOTE:
					// usbBusNotification->NotificationType will be
					// AcquireBusInfo and is implied. So its not shown

					GenerateTableEntry(strInfoCode,
						_T("Total Bandwidth"),
						(ULONG)usbBusNotification->TotalBandwidth);

					GenerateTableEntry(strInfoCode,
						_T("Consumed Bandwidth"),
						(ULONG)usbBusNotification->ConsumedBandwidth);

					GenerateTableEntry(strInfoCode,
						_T("Controller Name Length"),
						(ULONG)usbBusNotification->ControllerNameLength);
				}
				GenerateTableEpilog(strInfoCode);
			}
			break;

		case IOCTL_INTERNAL_USB_GET_CONTROLLER_NAME:
			{
				PUSB_HUB_NAME hubName = (PUSB_HUB_NAME)intUsbIoctlDataPtr;
				ULONG_PTR length = (ULONG_PTR)logData->stack.Parameters.Others.Argument2;

				if(logData->bufferLen < length)
				{
					break;
				}
				
				GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));
				{
					CHAR buffer[MAX_PATH];
					int len;

					len = (hubName->ActualLength - sizeof(hubName->ActualLength))/sizeof(WCHAR);
					
					WideCharToMultiByte(CP_ACP,
						0,
						hubName->HubName,
						len,
						buffer,
						len,
						NULL,
						NULL);

					buffer[len] = '\0';

					GenerateTableEntry(strInfoCode,
						_T("Hub Name"),
						buffer
						);
				}
				GenerateTableEpilog(strInfoCode);
			}
			break;

		case IOCTL_INTERNAL_USB_GET_BUSGUID_INFO:
			// TODO
			// Undocumented
			break;

		case IOCTL_INTERNAL_USB_GET_PARENT_HUB_INFO:
			// TODO
			// Undocumented
			break;

		case IOCTL_INTERNAL_USB_GET_DEVICE_HANDLE:
			// TODO
			// Undocumented
			break;

		default:
			isInternalUsbIoctl = FALSE;
			break;
		}
	}
	while(FALSE);

	return isInternalUsbIoctl;
}

/*
DESCRIPTION:

  Generates Display Code to display Endpoint Address

ARGUMENTS:

  [IN]  endPointAddress	- Endpoint Address

  [OUT] strInfoCode		- Display Code

RETURN:

  VOID
*/
VOID CInfoGen::GenerateEndpointAddress(UCHAR endPointAddress, CString& strInfoCode)
{
	// Added in v2.8, March 28, 2013
	// Endpoint address is 0xFF for devices plugged in to USB 3.0 
	// Limitation of USBTrace : unable to find EP address from pipeHandle for 3.0 bus,
	// Hence not displayed.

	if(endPointAddress != 0xFF)
	{
		GenerateTableEntry(strInfoCode,
			_T("EndpointAddress"),
			(ULONG)endPointAddress);
	}
}

/*
DESCRIPTION:

  Generates Display Code to display Urb Info Table

ARGUMENTS:

  [IN]  logData		- Points to LOG_DATA

  [OUT] strInfoCode - Display Code

RETURN:

  VOID
*/
VOID CInfoGen::GenerateUrbTableCode(PLOG_DATA logData, CString& strInfoCode)
{
	PURB urb = NULL;
	CString buffer;
	CHAR strUSBDStatus[MAX_PATH];

	do
	{
		if(NULL == logData)
		{
			break;
		}

		urb = (PURB)(&logData->urbHeader);

		// Generate table header

		GenerateTableProlog(strInfoCode, _T("Urb Field"), _T("Value"));

		// Generate Urb Header Info
		{
			// Length
			GenerateTableEntry(strInfoCode,
				_T("Length"),
				(ULONG)urb->UrbHeader.Length);
			
			// Status

			strcpy_s(strUSBDStatus, sizeof(strUSBDStatus), GetUSBDStatusText(urb->UrbHeader.Status));
			buffer.Format("%s (0x%X)", strUSBDStatus, urb->UrbHeader.Status);

			GenerateTableEntry(strInfoCode,
				_T("USBD Status"),
				buffer);
		}

		switch(logData->urbHeader.Function)
		{
		case URB_FUNCTION_SELECT_INTERFACE:
			{
				Generate_SelectInterface(logData, strInfoCode);
			}
			break;
		
		case URB_FUNCTION_SELECT_CONFIGURATION:
			{
				Generate_SelectConfiguration(logData, strInfoCode);
			}
			break;
		
		case URB_FUNCTION_RESET_PIPE :
		case URB_FUNCTION_ABORT_PIPE:
#ifdef _XP_DDK
		case URB_FUNCTION_SYNC_RESET_PIPE:
		case URB_FUNCTION_SYNC_CLEAR_STALL:
#endif
			{
				struct _URB_PIPE_REQUEST *urbPipeRequest;

				urbPipeRequest = &(urb->UrbPipeRequest);

				GenerateEndpointAddress(logData->endPointAddresss, strInfoCode);

				GenerateTableEntry(strInfoCode,
					_T("PipeHandle"),
					(ULONG_PTR)urbPipeRequest->PipeHandle);
					
			}
			break;
		
		case URB_FUNCTION_TAKE_FRAME_LENGTH_CONTROL:
		case URB_FUNCTION_RELEASE_FRAME_LENGTH_CONTROL:
			{
				// No extra urb parameter
			}
			break;

		case URB_FUNCTION_GET_FRAME_LENGTH:
			{
				struct _URB_GET_FRAME_LENGTH *urbGetFrameLength;
				
				urbGetFrameLength = &(urb->UrbGetFrameLength);

				GenerateTableEntry(strInfoCode,
					_T("FrameLength"),
					(ULONG)urbGetFrameLength->FrameLength);

				GenerateTableEntry(strInfoCode,
					_T("FrameNumber"),
					(ULONG)urbGetFrameLength->FrameNumber);
			}
			break;

		case URB_FUNCTION_SET_FRAME_LENGTH:
			{
				struct _URB_SET_FRAME_LENGTH *urbSetFrameLength;
				
				urbSetFrameLength = &(urb->UrbSetFrameLength);

				GenerateTableEntry(strInfoCode,
					_T("FrameLengthDelta"),
					(ULONG)urbSetFrameLength->FrameLengthDelta);
			}
			break;

		case URB_FUNCTION_GET_CURRENT_FRAME_NUMBER:
			{
				struct _URB_GET_CURRENT_FRAME_NUMBER *urbGetCurrentFrameNumber;
				
				urbGetCurrentFrameNumber = &(urb->UrbGetCurrentFrameNumber);

				GenerateTableEntry(strInfoCode,
					_T("FrameNumber"),
					(ULONG)urbGetCurrentFrameNumber->FrameNumber);
			}
			break;

		case URB_FUNCTION_CONTROL_TRANSFER:
			{
				Generate_ControlTransfer(logData, strInfoCode);
			}
			break;

		// Added in V2.0, July 30, 2007
		// For Vista Compatability

		case URB_FUNCTION_CONTROL_TRANSFER_EX:
			{
				Generate_ControlTransferEx(logData, strInfoCode);
			}
			break;

		// Added in V2.0.1 on Oct 17, 2007

		case URB_FUNCTION_GET_PIPE_IO_POLICY:
		case URB_FUNCTION_SET_PIPE_IO_POLICY:
			{
				Generate_PipeIoPolicy(logData, strInfoCode);
			}
			break;
		
		case URB_FUNCTION_BULK_OR_INTERRUPT_TRANSFER:
			{
				Generate_BulkOrInterruptTransfer(logData, strInfoCode);
			}
			break;

		case URB_FUNCTION_ISOCH_TRANSFER:
			{
				Generate_IsochTransfer(logData, strInfoCode);
			}
			break;

		case URB_FUNCTION_GET_DESCRIPTOR_FROM_DEVICE:
		case URB_FUNCTION_GET_DESCRIPTOR_FROM_ENDPOINT:
		case URB_FUNCTION_GET_DESCRIPTOR_FROM_INTERFACE:
		case URB_FUNCTION_SET_DESCRIPTOR_TO_DEVICE:
		case URB_FUNCTION_SET_DESCRIPTOR_TO_ENDPOINT:
		case URB_FUNCTION_SET_DESCRIPTOR_TO_INTERFACE:
			{
				Generate_ControlDescriptorRequest(logData, strInfoCode);
			}
			break;

		case URB_FUNCTION_GET_STATUS_FROM_DEVICE:
		case URB_FUNCTION_GET_STATUS_FROM_INTERFACE:
		case URB_FUNCTION_GET_STATUS_FROM_ENDPOINT:
		case URB_FUNCTION_GET_STATUS_FROM_OTHER:
			{
				Generate_GetStatusRequest(logData, strInfoCode);
			}
			break;

		case URB_FUNCTION_SET_FEATURE_TO_DEVICE:
		case URB_FUNCTION_SET_FEATURE_TO_INTERFACE:
		case URB_FUNCTION_SET_FEATURE_TO_ENDPOINT:
		case URB_FUNCTION_SET_FEATURE_TO_OTHER:
		case URB_FUNCTION_CLEAR_FEATURE_TO_DEVICE:
		case URB_FUNCTION_CLEAR_FEATURE_TO_INTERFACE:
		case URB_FUNCTION_CLEAR_FEATURE_TO_ENDPOINT:
		case URB_FUNCTION_CLEAR_FEATURE_TO_OTHER:
			{
				struct _URB_CONTROL_FEATURE_REQUEST *urbControlFeatureRequest;
				
				urbControlFeatureRequest = &(urb->UrbControlFeatureRequest);

				GenerateTableEntry(strInfoCode,
					_T("UrbLink"),
					(ULONG_PTR)urbControlFeatureRequest->UrbLink);

				GenerateTableEntry(strInfoCode,
					_T("FeatureSelector"),
					(ULONG)urbControlFeatureRequest->FeatureSelector);
				
				GenerateTableEntry(strInfoCode,
					_T("Index"),
					(ULONG)urbControlFeatureRequest->Index);
			}
			break;
		
		case URB_FUNCTION_VENDOR_DEVICE:
		case URB_FUNCTION_VENDOR_INTERFACE:
		case URB_FUNCTION_VENDOR_ENDPOINT:
		case URB_FUNCTION_VENDOR_OTHER:
		case URB_FUNCTION_CLASS_DEVICE:
		case URB_FUNCTION_CLASS_INTERFACE:
		case URB_FUNCTION_CLASS_ENDPOINT:
		case URB_FUNCTION_CLASS_OTHER:
			{
				Generate_ControlClassOrVendorRequest(logData, strInfoCode);
			}
			break;

		case URB_FUNCTION_GET_INTERFACE:
			{
				Generate_ControlGetInterfaceRequest(logData, strInfoCode);
			}
			break;

		case URB_FUNCTION_GET_CONFIGURATION:
			{
				Generate_ControlGetConfigurationRequest(logData, strInfoCode);
			}
			break;

		// Added in V2.6, Feb 2011

		case URB_FUNCTION_GET_MS_FEATURE_DESCRIPTOR:
			{
				Generate_ControlGetOSFeatureDescRequest(logData, strInfoCode);
			}
			break;

		default:
			{
				// TODO
			}
			break;
		}

		// Generate Table Epilog

		GenerateTableEpilog(strInfoCode);

	}while(FALSE);
}

/*
DESCRIPTION:

  Generates Display Code to display Urb Info Table for
  _URB_SECLECT_INTERFACE

ARGUMENTS:

  [IN]  logData		- Points to LOG_DATA

  [OUT] strInfoCode - Display Code

RETURN:

  VOID
*/
VOID CInfoGen::Generate_SelectInterface(PLOG_DATA logData, CString& strInfoCode)
{
	PURB urb = NULL;
	struct _URB_SELECT_INTERFACE *urbSelectInterface = NULL;

	do
	{
		if(NULL == logData)
		{
			break;
		}

		urb = (PURB)(&(logData->urbHeader));

		urbSelectInterface = &(urb->UrbSelectInterface);

		GenerateTableEntry(strInfoCode, 
			_T("ConfigurationHandle"),
			(ULONG_PTR)urbSelectInterface->ConfigurationHandle);

		GenerateTableSeperator(strInfoCode, _T("Interface Information"));

		Generate_InterfaceInformation(&urbSelectInterface->Interface, strInfoCode);

		GenerateTableSeperatorEpilog(strInfoCode);

	}while(FALSE);
}

/*
DESCRIPTION:

  Generates Display Code to display Urb Info Table for
  USBD_INTERFACE_INFORMATION 

ARGUMENTS:

  [IN]  interfaceInfo	- Points to _USBD_INTERFACE_INFORMATION

  [OUT] strInfoCode		- Display Code

RETURN:

  VOID
*/
VOID CInfoGen::Generate_InterfaceInformation(PUSBD_INTERFACE_INFORMATION interfaceInfo,
											 CString& strInfoCode)
{
	CString buffer;

	GenerateTableEntry(strInfoCode,	
		_T("Length"),
		(ULONG)interfaceInfo->Length);

	GenerateTableEntry(strInfoCode,	
		_T("InterfaceNumber"),
		(ULONG)interfaceInfo->InterfaceNumber);

	GenerateTableEntry(strInfoCode,	
		_T("AlternateSetting"),
		(ULONG)interfaceInfo->AlternateSetting);
	
	GenerateTableEntry(strInfoCode,	
		_T("Class"),
		(ULONG)interfaceInfo->Class);
	
	GenerateTableEntry(strInfoCode,	
		_T("SubClass"),
		(ULONG)interfaceInfo->SubClass);

	GenerateTableEntry(strInfoCode,	
		_T("Protocol"),
		(ULONG)interfaceInfo->Protocol);

	GenerateTableEntry(strInfoCode,	
		_T("InterfaceHandle"),
		(ULONG_PTR)interfaceInfo->InterfaceHandle);

	GenerateTableEntry(strInfoCode,	
		_T("NumberOfPipes"),
		(ULONG)interfaceInfo->NumberOfPipes);

	if(interfaceInfo->NumberOfPipes)
	{
		GenerateTableSeperator(strInfoCode, _T("Pipe Information"));
	}

	for(ULONG i = 0; i < interfaceInfo->NumberOfPipes; i++)
	{
		// Check validity of Pipe to be accessed

		if(m_addressLimit && (&interfaceInfo->Pipes[i+1] > m_addressLimit))
		{
			break;
		}

		buffer.Format("Pipe #%d", i);

		GenerateTableSeperator(strInfoCode, buffer);

		Generate_PipeInformation(&interfaceInfo->Pipes[i], strInfoCode); 

		GenerateTableSeperatorEpilog(strInfoCode);
	}

	if(interfaceInfo->NumberOfPipes)
	{
		GenerateTableSeperatorEpilog(strInfoCode);
	}
}

/*
DESCRIPTION:

  Generates Display Code to display Urb Info Table for
  USBD_PIPE_INFORMATION 

ARGUMENTS:

  [IN]  pipeInfo		- Points to USBD_PIPE_INFORMATION

  [OUT] strInfoCode		- Display Code

RETURN:

  VOID
*/
VOID CInfoGen::Generate_PipeInformation(PUSBD_PIPE_INFORMATION pipeInfo, 
										CString& strInfoCode)
{
	CString buffer;

	GenerateTableEntry(strInfoCode,
		_T("MaximumPacketSize"),
		pipeInfo->MaximumPacketSize);

	GenerateEndpointAddress(pipeInfo->EndpointAddress, strInfoCode);

	GenerateTableEntry(strInfoCode,
		_T("Interval"),
		pipeInfo->Interval);

	// PipeType
	{
		switch(pipeInfo->PipeType)
		{
		case UsbdPipeTypeControl:
			buffer = _T("UsbdPipeTypeControl");
			break;

		case UsbdPipeTypeIsochronous:
			buffer = _T("UsbdPipeTypeIsochronous");
			break;

		case UsbdPipeTypeBulk:
			buffer = _T("UsbdPipeTypeBulk");
			break;

		case UsbdPipeTypeInterrupt:
			buffer = _T("UsbdPipeTypeInterrupt");
			break;

		default:
			buffer.Format("0x%X", pipeInfo->PipeType);
			break;
		}

		GenerateTableEntry(strInfoCode,
			_T("PipeType"),
			buffer);
	}

	GenerateTableEntry(strInfoCode,
		_T("PipeHandle"),
		(ULONG_PTR)pipeInfo->PipeHandle);

	GenerateTableEntry(strInfoCode,
		_T("MaximumTransferSize"),
		(ULONG)pipeInfo->MaximumTransferSize);
}

/*
DESCRIPTION:

  Generates Display Code to display Urb Info Table for
  _URB_SELECT_CONFIGURATION

ARGUMENTS:

  [IN]  logData		- Points to LOG_DATA

  [OUT] strInfoCode - Display Code

RETURN:

  VOID
*/
VOID CInfoGen::Generate_SelectConfiguration(PLOG_DATA logData, CString& strInfoCode)
{
	PURB urb = NULL;
	UCHAR numInterfaces = 0;
	USHORT urbSize = 0;
	CString buffer;
	struct _URB_SELECT_CONFIGURATION *urbSelectConfiguration = NULL;
	PUSB_CONFIGURATION_DESCRIPTOR usbConfigurationDescriptor = NULL;
	PUSBD_INTERFACE_INFORMATION interfaceInformation = NULL;

	do
	{
		if(NULL == logData)
		{
			break;
		}

		urb = (PURB)(&(logData->urbHeader));
		
		urbSize = logData->urbHeader.Length;

		urbSelectConfiguration = &(urb->UrbSelectConfiguration);

		// Proceed only if Configuration Descriptor is present

		if(logData->bufferLen < sizeof(USB_CONFIGURATION_DESCRIPTOR))
		{
			break;
		}

		// Configuration Handle
		GenerateTableEntry(strInfoCode,
			_T("ConfigurationHandle"),
			(ULONG_PTR)urbSelectConfiguration->ConfigurationHandle);

		// Configuration Descriptor
		{
			PUSB_CONFIGURATION_DESCRIPTOR usbConfigurationDescriptor = \
				(PUSB_CONFIGURATION_DESCRIPTOR) \
				((PUCHAR)&(logData->urbHeader) + urbSize);

			Generate_GrandUnifiedDescriptor(usbConfigurationDescriptor,
				logData->bufferLen, NULL, strInfoCode);
		}

		// Interface Information
		{
			// Get number of interfaces

			usbConfigurationDescriptor = (PUSB_CONFIGURATION_DESCRIPTOR) \
				((PUCHAR)&(logData->urbHeader) + urbSize);
			
			numInterfaces = usbConfigurationDescriptor->bNumInterfaces;

			interfaceInformation = &urbSelectConfiguration->Interface;
			
			// Generate code for displaying information
			// for each interface

			for(UCHAR i = 0; i < numInterfaces; i++)
			{
				// Check validity of interfaceInformation

				if(m_addressLimit && 
					(PVOID((ULONG_PTR)interfaceInformation + interfaceInformation->Length)
					> m_addressLimit)
				  )
				{
					break;
				}

				GenerateTableSeperator(strInfoCode, _T("Interface Information"));

				buffer.Format("Interface #%d", i);
				GenerateTableSeperator(strInfoCode, buffer);

				Generate_InterfaceInformation(interfaceInformation,
					strInfoCode);

				GenerateTableSeperatorEpilog(strInfoCode);
				GenerateTableSeperatorEpilog(strInfoCode);

				// Advance interfaceInformation pointer to the
				// start of the next interface information structure

				interfaceInformation = (PUSBD_INTERFACE_INFORMATION) \
					((ULONG_PTR)interfaceInformation + interfaceInformation->Length);
			}
		}
	}
	while(FALSE);
}

/*
DESCRIPTION:

  Generates Display Code to display Urb Info Table for
  _USB_CONFIGURATION_DESCRIPTOR 

ARGUMENTS:

  [IN]  usbConfigurationDescriptor	- Points to USB_CONFIGURATION_DESCRIPTOR

  [IN]	bufferLen					- Buffer Length of ConfDesc

  [IN]	stringDesc					- String Descriptor node start

  [OUT] strInfoCode					- Display Code

RETURN:

  VOID
*/
VOID CInfoGen::Generate_ConfigurationDescriptor(
							PUSB_CONFIGURATION_DESCRIPTOR usbConfigurationDescriptor,
							ULONG bufferLen,
							PSTRING_DESCRIPTOR_NODE stringDesc, 
							CString& strInfoCode)
{
	PURB urb = NULL;
	USHORT urbSize = 0;
	CString buffer;

	do
	{
		if((NULL == usbConfigurationDescriptor) || (0 == bufferLen))
		{
			break;
		}

		if(bufferLen < usbConfigurationDescriptor->bLength)
		{
			break;
		}

		GenerateTableSeperator(strInfoCode, _T("Configuration Descriptor"));

		GenerateTableEntry(strInfoCode,
			_T("bLength"),
			(ULONG)usbConfigurationDescriptor->bLength);

		GetDescriptorTypeText(usbConfigurationDescriptor->bDescriptorType, buffer);

		GenerateTableEntry(strInfoCode,
			_T("bDescriptorType"),
			buffer);

		GenerateTableEntry(strInfoCode,
			_T("wTotalLength"),
			(ULONG)usbConfigurationDescriptor->wTotalLength);

		GenerateTableEntry(strInfoCode,
			_T("bNumInterfaces"),
			(ULONG)usbConfigurationDescriptor->bNumInterfaces);

		GenerateTableEntry(strInfoCode,
			_T("bConfigurationValue"),
			(UCHAR)usbConfigurationDescriptor->bConfigurationValue);

		if(stringDesc)
		{
			GetStringDescriptorText(stringDesc, 
				usbConfigurationDescriptor->iConfiguration, buffer);
			GenerateTableEntry(strInfoCode,
				_T("iConfiguration"),
				buffer);
		}
		else
		{
			GenerateTableEntry(strInfoCode,
				_T("iConfiguration"),
				(ULONG)usbConfigurationDescriptor->iConfiguration);
		}

		//----------------------------------------------------------
		//  bmAttributes Decoding:
		//
		//	Bit Meaning 
		//  ------------
		//	0 - 4 Reserved. 
		//	5 Is set if this configuration supports remote wakeup. 
		//	6 Is set if this configuration is self-powered and does 
		//	  not use power from the bus. 
		//	7 Is set if this configuration is powered by the bus. 
		//
		//----------------------------------------------------------
		{
			UCHAR bmAttributes = usbConfigurationDescriptor->bmAttributes;

			buffer.Format("0x%X", bmAttributes);

			if(bmAttributes & 0xE0) // If any of the relevant bits are set
			{
				buffer += _T(" (");
			}
			{
				if(bmAttributes & 0x80)
				{
					buffer += _T(" Bus_Powered");
				}

				if(bmAttributes & 0x40)
				{
					buffer += _T(" Self_Powered");
				}

				if(bmAttributes & 0x20)
				{
					buffer += _T(" Remote_Wakeup");
				}
			}
			if(bmAttributes & 0xE0) // If any of the relevant bits are set
			{
				buffer += _T(" )");
			}

			GenerateTableEntry(strInfoCode,
				_T("bmAttributes"),
				buffer);
		}

		GenerateTableEntry(strInfoCode,
			_T("MaxPower"),
			(ULONG)usbConfigurationDescriptor->MaxPower);

		GenerateTableSeperatorEpilog(strInfoCode);
	}
	while(FALSE);
}

/*
DESCRIPTION:

  Generates Display Code to display Urb Info Table for
  _URB_CONTROL_TRANSFER

ARGUMENTS:

  [IN]  logData		- Points to LOG_DATA

  [OUT] strInfoCode - Display Code

RETURN:

  VOID
*/
VOID CInfoGen::Generate_ControlTransfer(PLOG_DATA logData, CString& strInfoCode)
{
	PURB urb = NULL;
	struct _URB_CONTROL_TRANSFER *urbControlTransfer = NULL;
	CString buffer, temp;

	do
	{
		if(NULL == logData)
		{
			break;
		}

		urb = (PURB)(&logData->urbHeader);

		urbControlTransfer = (struct _URB_CONTROL_TRANSFER *)(&urb->UrbControlTransfer);

		GenerateEndpointAddress(logData->endPointAddresss, strInfoCode);

		GenerateTableEntry(strInfoCode, 
			_T("PipeHandle"),
			(ULONG_PTR)urbControlTransfer->PipeHandle);

		// TransferFlags
		{
			ULONG transferFlags = urbControlTransfer->TransferFlags;
			
			buffer.Format("0x%X", transferFlags);

			buffer += _T(" (");
			{
				if(transferFlags & USBD_TRANSFER_DIRECTION_IN)
				{
					buffer += _T(" USBD_TRANSFER_DIRECTION_IN");
				}
				else
				{
					buffer += _T(" USBD_TRANSFER_DIRECTION_OUT");
				}

				if(transferFlags & USBD_SHORT_TRANSFER_OK)
				{
					buffer += _T(" USBD_SHORT_TRANSFER_OK");
				}
			}
			buffer += _T(" )");

			GenerateTableEntry(strInfoCode,
				_T("TransferFlags"),
				buffer);
		}

		GenerateTableEntry(strInfoCode,
			_T("TransferBufferLength"),
			(ULONG)urbControlTransfer->TransferBufferLength);

		GenerateTableEntry(strInfoCode,
			_T("TransferBuffer"),
			(ULONG_PTR)urbControlTransfer->TransferBuffer);

		GenerateTableEntry(strInfoCode,
			_T("TransferBufferMDL"),
			(ULONG_PTR)urbControlTransfer->TransferBufferMDL);

		GenerateTableEntry(strInfoCode,
			_T("UrbLink"),
			(ULONG_PTR)urbControlTransfer->UrbLink);

		// Setup Packet
		{
			buffer.Empty();

			for(ULONG i = 0; i < 8; i++)
			{
				temp.Format("0x%X ", urbControlTransfer->SetupPacket[i]);

				buffer = buffer + temp;
			}

			GenerateTableEntry(strInfoCode,
				_T("SetupPacket"),
				buffer);

			Generate_SetupPacket(logData,
				(PUCHAR)&urbControlTransfer->SetupPacket[0],
				(PUCHAR)&urbControlTransfer->SetupPacket[1],
				(PUSHORT)&urbControlTransfer->SetupPacket[2],
				(PUSHORT)&urbControlTransfer->SetupPacket[4],
				(PUSHORT)&urbControlTransfer->SetupPacket[6],
				strInfoCode);
		}				
	}
	while(FALSE);
}

/*
DESCRIPTION:

  Generates Display Code to display Urb Info Table for
  _URB_CONTROL_TRANSFER_EX

ARGUMENTS:

  [IN]  logData		- Points to LOG_DATA

  [OUT] strInfoCode - Display Code

RETURN:

  VOID
*/
VOID CInfoGen::Generate_ControlTransferEx(PLOG_DATA logData, CString& strInfoCode)
{
	PURB urb = NULL;
	struct _URB_CONTROL_TRANSFER_EX *urbControlTransferEx = NULL;
	CString buffer, temp;

	do
	{
		if(NULL == logData)
		{
			break;
		}

		urb = (PURB)(&logData->urbHeader);

		urbControlTransferEx = (struct _URB_CONTROL_TRANSFER_EX *)urb;

		GenerateEndpointAddress(logData->endPointAddresss, strInfoCode);

		GenerateTableEntry(strInfoCode, 
			_T("PipeHandle"),
			(ULONG_PTR)urbControlTransferEx->PipeHandle);

		// TransferFlags
		{
			ULONG transferFlags = urbControlTransferEx->TransferFlags;
			
			buffer.Format("0x%X", transferFlags);

			buffer += _T(" (");
			{
				if(transferFlags & USBD_TRANSFER_DIRECTION_IN)
				{
					buffer += _T(" USBD_TRANSFER_DIRECTION_IN");
				}
				else
				{
					buffer += _T(" USBD_TRANSFER_DIRECTION_OUT");
				}

				if(transferFlags & USBD_SHORT_TRANSFER_OK)
				{
					buffer += _T(" USBD_SHORT_TRANSFER_OK");
				}
			}
			buffer += _T(" )");

			GenerateTableEntry(strInfoCode,
				_T("TransferFlags"),
				buffer);
		}

		GenerateTableEntry(strInfoCode,
			_T("TransferBufferLength"),
			(ULONG)urbControlTransferEx->TransferBufferLength);

		GenerateTableEntry(strInfoCode,
			_T("TransferBuffer"),
			(ULONG_PTR)urbControlTransferEx->TransferBuffer);

		GenerateTableEntry(strInfoCode,
			_T("TransferBufferMDL"),
			(ULONG_PTR)urbControlTransferEx->TransferBufferMDL);

		GenerateTableEntry(strInfoCode,
			_T("Timeout"),
			(ULONG)urbControlTransferEx->Timeout);

		// Setup Packet
		{
			buffer.Empty();

			for(ULONG i = 0; i < 8; i++)
			{
				temp.Format("0x%X ", urbControlTransferEx->SetupPacket[i]);

				buffer = buffer + temp;
			}

			GenerateTableEntry(strInfoCode,
				_T("SetupPacket"),
				buffer);

			Generate_SetupPacket(logData,
				(PUCHAR)&urbControlTransferEx->SetupPacket[0],
				(PUCHAR)&urbControlTransferEx->SetupPacket[1],
				(PUSHORT)&urbControlTransferEx->SetupPacket[2],
				(PUSHORT)&urbControlTransferEx->SetupPacket[4],
				(PUSHORT)&urbControlTransferEx->SetupPacket[6],
				strInfoCode);
		}				
	}
	while(FALSE);
}

/*
DESCRIPTION:

  Generates Display Code to display Urb Info Table for
  _URB_PIPE_IO_POLICY

ARGUMENTS:

  [IN]  logData		- Points to LOG_DATA

  [OUT] strInfoCode - Display Code

RETURN:

  VOID
*/
VOID CInfoGen::Generate_PipeIoPolicy(PLOG_DATA logData, CString& strInfoCode)
{
	PURB urb = NULL;
	struct _URB_PIPE_IO_POLICY *urbPipeIoPolicy = NULL;

	do
	{
		if(NULL == logData)
		{
			break;
		}

		urb = (PURB)(&logData->urbHeader);

		urbPipeIoPolicy = (struct _URB_PIPE_IO_POLICY *)urb;

		GenerateEndpointAddress(logData->endPointAddresss, strInfoCode);

		GenerateTableEntry(strInfoCode, 
			_T("PipeHandle"),
			(ULONG_PTR)urbPipeIoPolicy->PipeHandle);

		GenerateTableEntry(strInfoCode,
			_T("UsbIoPriority"),
			(ULONG)urbPipeIoPolicy->UsbIoParamters.UsbIoPriority);

		GenerateTableEntry(strInfoCode,
			_T("UsbMaxPendingIrps"),
			(ULONG)urbPipeIoPolicy->UsbIoParamters.UsbMaxPendingIrps);

		GenerateTableEntry(strInfoCode,
			_T("UsbMaxControllerTransfer"),
			(ULONG)urbPipeIoPolicy->UsbIoParamters.UsbMaxControllerTransfer);
	}
	while(FALSE);
}

/*
DESCRIPTION:

  Generates Display Code to display Urb Info Table for
  _URB_BULK_OR_INTERRUPT_TRANSFER

ARGUMENTS:

  [IN]  logData		- Points to LOG_DATA

  [OUT] strInfoCode - Display Code

RETURN:

  VOID
*/
VOID CInfoGen::Generate_BulkOrInterruptTransfer(PLOG_DATA logData, CString& strInfoCode)
{
	PURB urb = NULL;
	struct _URB_BULK_OR_INTERRUPT_TRANSFER *urbBulkOrInterruptTransfer = NULL;
	CString buffer;

	do
	{
		if(NULL == logData)
		{
			break;
		}

		urb = (PURB)(&logData->urbHeader);

		urbBulkOrInterruptTransfer = \
			(struct _URB_BULK_OR_INTERRUPT_TRANSFER *)(&urb->UrbBulkOrInterruptTransfer);

		GenerateEndpointAddress(logData->endPointAddresss, strInfoCode);

		GenerateTableEntry(strInfoCode, 
			_T("PipeHandle"),
			(ULONG_PTR)urbBulkOrInterruptTransfer->PipeHandle);

		// TransferFlags
		{
			ULONG transferFlags = urbBulkOrInterruptTransfer->TransferFlags;
			
			buffer.Format("0x%X", transferFlags);

			buffer += _T(" (");
			{
				if(transferFlags & USBD_TRANSFER_DIRECTION_IN)
				{
					buffer += _T(" USBD_TRANSFER_DIRECTION_IN");
				}
				else
				{
					buffer += _T(" USBD_TRANSFER_DIRECTION_OUT");
				}

				if(transferFlags & USBD_SHORT_TRANSFER_OK)
				{
					buffer += _T(" USBD_SHORT_TRANSFER_OK");
				}
			}
			buffer += _T(" )");
			
			GenerateTableEntry(strInfoCode,
				_T("TransferFlags"),
				buffer);
		}

		GenerateTableEntry(strInfoCode,
			_T("TransferBufferLength"),
			(ULONG)urbBulkOrInterruptTransfer->TransferBufferLength);

		GenerateTableEntry(strInfoCode,
			_T("TransferBuffer"),
			(ULONG_PTR)urbBulkOrInterruptTransfer->TransferBuffer);

		GenerateTableEntry(strInfoCode,
			_T("TransferBufferMDL"),
			(ULONG)urbBulkOrInterruptTransfer->TransferBufferMDL);

		GenerateTableEntry(strInfoCode,
			_T("UrbLink"),
			(ULONG_PTR)urbBulkOrInterruptTransfer->UrbLink);

	}
	while(FALSE);
}

/*
DESCRIPTION:

  Generates Display Code to display Urb Info Table for
  _URB_ISOCH_TRANSFER

ARGUMENTS:

  [IN]  logData		- Points to LOG_DATA

  [OUT] strInfoCode - Display Code

RETURN:

  VOID
*/
VOID CInfoGen::Generate_IsochTransfer(PLOG_DATA logData, CString& strInfoCode)
{
	PURB urb = NULL;
	struct _URB_ISOCH_TRANSFER *urbIsochTransfer = NULL;
	CString buffer;
	CHAR strUSBDStatus[MAX_PATH];

	do
	{
		if(NULL == logData)
		{
			break;
		}

		urb = (PURB)(&logData->urbHeader);

		urbIsochTransfer = \
			(struct _URB_ISOCH_TRANSFER *)(&urb->UrbIsochronousTransfer);

		GenerateEndpointAddress(logData->endPointAddresss, strInfoCode);

		GenerateTableEntry(strInfoCode, 
			_T("PipeHandle"),
			(ULONG_PTR)urbIsochTransfer->PipeHandle);

		// TransferFlags
		{
			ULONG transferFlags = urbIsochTransfer->TransferFlags;
			
			buffer.Format("0x%X", transferFlags);

			buffer += _T(" (");
			{
				if(transferFlags & USBD_TRANSFER_DIRECTION_IN)
				{
					buffer += _T(" USBD_TRANSFER_DIRECTION_IN");
				}
				else
				{
					buffer += _T(" USBD_TRANSFER_DIRECTION_OUT");
				}

				if(transferFlags & USBD_SHORT_TRANSFER_OK)
				{
					buffer += _T(" USBD_SHORT_TRANSFER_OK");
				}

				if(transferFlags & USBD_START_ISO_TRANSFER_ASAP)
				{
					buffer += _T(" USBD_START_ISO_TRANSFER_ASAP");
				}
			}
			buffer += _T(" )");

			GenerateTableEntry(strInfoCode,
				_T("TransferFlags"),
				buffer);
		}

		GenerateTableEntry(strInfoCode,
			_T("TransferBufferLength"),
			(ULONG)urbIsochTransfer->TransferBufferLength);

		GenerateTableEntry(strInfoCode,
			_T("TransferBuffer"),
			(ULONG_PTR)urbIsochTransfer->TransferBuffer);

		GenerateTableEntry(strInfoCode,
			_T("TransferBufferMDL"),
			(ULONG)urbIsochTransfer->TransferBufferMDL);

		GenerateTableEntry(strInfoCode,
			_T("StartFrame"),
			(ULONG)urbIsochTransfer->StartFrame);

		GenerateTableEntry(strInfoCode,
			_T("NumberOfPackets"),
			(ULONG)urbIsochTransfer->NumberOfPackets);

		GenerateTableEntry(strInfoCode,
			_T("ErrorCount"),
			(ULONG)urbIsochTransfer->ErrorCount);

		// Added on Nov 29th, 2005 in V1.2 (Build 13) 
		// to reduce the size of isoch tooltips.

		if(INFOGEN_STYLE_TOOLTIPS == m_nStyle)
		{
			break;
		}

		GenerateTableSeperator(strInfoCode, _T("Iso Packet Descriptor"));

		for(ULONG i = 0; i < urbIsochTransfer->NumberOfPackets; i++)
		{
			// Check validity of the IsoPacket

			if(m_addressLimit && 
				(&urbIsochTransfer->IsoPacket[i+1] > m_addressLimit)
			  )
			{
				break;
			}

			buffer.Format("IsoPacket #%d", i);

			GenerateTableSeperator(strInfoCode, buffer);

			GenerateTableEntry(strInfoCode,
				_T("Offset"),
				(ULONG)urbIsochTransfer->IsoPacket[i].Offset);

			GenerateTableEntry(strInfoCode,
				_T("Length"),
				(ULONG)urbIsochTransfer->IsoPacket[i].Length);
			
			// Status

			strcpy_s(strUSBDStatus, sizeof(strUSBDStatus),
				GetUSBDStatusText(urbIsochTransfer->IsoPacket[i].Status));

			buffer.Format("%s (0x%X)", 
				strUSBDStatus, 
				urbIsochTransfer->IsoPacket[i].Status);

			GenerateTableEntry(strInfoCode,
				_T("Status"),
				buffer);

			GenerateTableSeperatorEpilog(strInfoCode);
		}

		GenerateTableSeperatorEpilog(strInfoCode);
	}
	while(FALSE);
}

/*
DESCRIPTION:

  Generates Display Code to display Urb Info Table for
  _URB_CONTROL_DESCRIPTOR_REQUEST

ARGUMENTS:

  [IN]  logData		- Points to LOG_DATA

  [OUT] strInfoCode - Display Code

RETURN:

  VOID
*/
VOID CInfoGen::Generate_ControlDescriptorRequest(PLOG_DATA logData, CString& strInfoCode)
{
	PURB urb = NULL;
	CString buffer;
	struct _URB_CONTROL_DESCRIPTOR_REQUEST *urbControlDescriptorRequest = NULL;

	do
	{
		if(NULL == logData)
		{
			break;
		}

		urb = (PURB)(&(logData->urbHeader));
		urbControlDescriptorRequest = &(urb->UrbControlDescriptorRequest);

		GenerateTableEntry(strInfoCode, 
			_T("TransferBufferLength"),
			(ULONG)urbControlDescriptorRequest->TransferBufferLength);

		GenerateTableEntry(strInfoCode, 
			_T("TransferBuffer"),
			(ULONG_PTR)urbControlDescriptorRequest->TransferBuffer);

		GenerateTableEntry(strInfoCode, 
			_T("TransferBufferMDL"),
			(ULONG)urbControlDescriptorRequest->TransferBufferMDL);

		GenerateTableEntry(strInfoCode, 
			_T("UrbLink"),
			(ULONG_PTR)urbControlDescriptorRequest->UrbLink);

		GenerateTableEntry(strInfoCode, 
			_T("Index"),
			(ULONG)urbControlDescriptorRequest->Index);

		// DescriptorType
		{
			switch(urbControlDescriptorRequest->DescriptorType)
			{
			case USB_DEVICE_DESCRIPTOR_TYPE:
				buffer = _T("USB_DEVICE_DESCRIPTOR_TYPE");
				break;

			case USB_CONFIGURATION_DESCRIPTOR_TYPE:
				buffer = _T("USB_CONFIGURATION_DESCRIPTOR_TYPE");
				break;

			case USB_STRING_DESCRIPTOR_TYPE:
				buffer = _T("USB_STRING_DESCRIPTOR_TYPE");
				break;

			case USB_INTERFACE_DESCRIPTOR_TYPE:
				buffer = _T("USB_INTERFACE_DESCRIPTOR_TYPE");
				break;

			case USB_ENDPOINT_DESCRIPTOR_TYPE:
				buffer = _T("USB_ENDPOINT_DESCRIPTOR_TYPE");
				break;

			case USB_DEVICE_QUALIFIER_DESCRIPTOR_TYPE:
				buffer = _T("USB_DEVICE_QUALIFIER_DESCRIPTOR_TYPE");
				break;

			case USB_CONFIG_POWER_DESCRIPTOR_TYPE:
				buffer = _T("USB_CONFIG_POWER_DESCRIPTOR_TYPE");
				break;

			case USB_INTERFACE_POWER_DESCRIPTOR_TYPE:
				buffer = _T("USB_INTERFACE_POWER_DESCRIPTOR_TYPE");
				break;

			case USB_OTG_DESCRIPTOR_TYPE:
				buffer = _T("USB_OTG_DESCRIPTOR_TYPE");
				break;

			case USB_DEBUG_DESCRIPTOR_TYPE:
				buffer = _T("USB_DEBUG_DESCRIPTOR_TYPE");
				break;

			case USB_INTERFACE_ASSOCIATION_DESCRIPTOR_TYPE:
				buffer = _T("USB_INTERFACE_ASSOCIATION_DESCRIPTOR_TYPE");
				break;

			// Added for USB 3.0 Support 

			case USB_SUPERSPEED_ENDPOINT_COMPDESC_TYPE:
				buffer = _T("USB_SUPERSPEED_ENDPOINT_COMPANION_DESCRIPTOR_TYPE");
				break;

			case USB_BOS_DESCRIPTOR_TYPE:
				buffer = _T("USB_BOS_DESCRIPTOR_TYPE");
				break;

			case USB_DEVICE_CAPABILITY_DESCRIPTOR_TYPE:
				buffer = _T("USB_DEVICE_CAPABILITY_DESCRIPTOR_TYPE");
				break;

			default:
				buffer.Format("0x%X", urbControlDescriptorRequest->DescriptorType);
				break;
			}

			GenerateTableEntry(strInfoCode, 
				_T("DescriptorType"),
				buffer);
		}

		GenerateTableEntry(strInfoCode, 
			_T("LanguageId"),
			(ULONG)urbControlDescriptorRequest->LanguageId);

		// Display Descriptors

		Generate_DescriptorInfo(urbControlDescriptorRequest->DescriptorType,
			logData,
			strInfoCode);

	}while(FALSE);
}

/*
DESCRIPTION:

  Generates code to display descriptors

ARGUMENTS:

  [IN]	descriptorType	- USB Descriptor Type

  [IN]	logData			- Points to LOG_DATA 

  [OUT] strInfoCode		- Display code

RETURN:

  VOID
*/
VOID CInfoGen::Generate_DescriptorInfo(UCHAR descriptorType, PLOG_DATA logData, 
									   CString &strInfoCode)
{
	PVOID usbDescriptor = NULL;
	PURB urb = NULL;
	USHORT urbSize = 0;

	urb = (PURB)(&(logData->urbHeader));
	urbSize = logData->urbHeader.Length;
	usbDescriptor = (PVOID)((PUCHAR)&(logData->urbHeader) + urbSize);

	switch(descriptorType)
	{
	case USB_DEVICE_DESCRIPTOR_TYPE:
		{
			PUSB_DEVICE_DESCRIPTOR usbDeviceDescriptor = \
				(PUSB_DEVICE_DESCRIPTOR)usbDescriptor;

			if(logData->bufferLen < usbDeviceDescriptor->bLength)
			{
				break;
			}

			Generate_DeviceDescriptor(usbDeviceDescriptor, NULL, strInfoCode);
		}
		break;

	case USB_CONFIGURATION_DESCRIPTOR_TYPE:
		{
			PUSB_CONFIGURATION_DESCRIPTOR usbConfigurationDescriptor = \
				(PUSB_CONFIGURATION_DESCRIPTOR)usbDescriptor;

			Generate_GrandUnifiedDescriptor(usbConfigurationDescriptor, 
				logData->bufferLen, NULL, strInfoCode);
		}
		break;

	case USB_STRING_DESCRIPTOR_TYPE:
		{
			Generate_StringDescriptor(logData, strInfoCode);
		}
		break;

	case USB_INTERFACE_DESCRIPTOR_TYPE:
		{
			PUSB_INTERFACE_DESCRIPTOR usbInterfaceDescriptor = \
				(PUSB_INTERFACE_DESCRIPTOR)usbDescriptor;

			if(logData->bufferLen < usbInterfaceDescriptor->bLength)
			{
				break;
			}

			Generate_InterfaceDescriptor(usbInterfaceDescriptor, NULL, strInfoCode);
		}
		break;

	case USB_ENDPOINT_DESCRIPTOR_TYPE:
		{
			PUSB_ENDPOINT_DESCRIPTOR usbEndpointDescriptor = \
				(PUSB_ENDPOINT_DESCRIPTOR)usbDescriptor;

			if(logData->bufferLen < usbEndpointDescriptor->bLength)
			{
				break;
			}
			
			Generate_EndpointDescriptor(usbEndpointDescriptor, strInfoCode);
		}
		break;

		// Added in V2.7 Build #76, December 23, 2011

	case USB_DEVICE_QUALIFIER_DESCRIPTOR_TYPE:
		{
			PUSB_DEVICE_QUALIFIER_DESCRIPTOR usbDeviceQualifierDescriptor = \
				(PUSB_DEVICE_QUALIFIER_DESCRIPTOR)usbDescriptor;

			if(logData->bufferLen < usbDeviceQualifierDescriptor->bLength)
			{
				break;
			}

			Generate_DeviceQualifierDescriptor(usbDeviceQualifierDescriptor, strInfoCode);
		}
	}
}

/*
DESCRIPTION:

  Generates Display Code to display Urb Info Table for
  USB_DEVICE_DESCRIPTOR

ARGUMENTS:

  [IN]  usbDeviceDescriptor		- Points to USB_DEVICE_DESCRIPTOR

  [IN]	stringDesc				- String Descriptor node start

  [OUT] strInfoCode				- Display Code

RETURN:

  VOID
*/
VOID CInfoGen::Generate_DeviceDescriptor(PUSB_DEVICE_DESCRIPTOR usbDeviceDescriptor, 
										 PSTRING_DESCRIPTOR_NODE stringDesc, CString& strInfoCode)
{
	CString strClass, strSubClass, strProtocol;
	CString strBuffer;

	do
	{
		if(NULL == usbDeviceDescriptor)
		{
			break;
		}

		GenerateTableSeperator(strInfoCode, _T("Device Descriptor"));
		{
			GenerateTableEntry(strInfoCode,
				_T("bLength"),
				usbDeviceDescriptor->bLength);

			// bcdUSB
			{
				switch(usbDeviceDescriptor->bcdUSB)
				{
				case 0x0100:
					strBuffer.Format("0x0100 (USB 1.0)");
					break;
				case 0x0110:
					strBuffer.Format("0x0110 (USB 1.1)");
					break;
				case 0x0200:
					strBuffer.Format("0x0200 (USB 2.0)");
					break;
				case 0x0300:
					strBuffer.Format("0x0300 (USB 3.0)");
					break;
				default:
					strBuffer.Format("0x%X", usbDeviceDescriptor->bcdUSB);
					break;
				}

				GenerateTableEntry(strInfoCode,
					_T("bcdUSB"),
					strBuffer);
			}
			GetClassText(usbDeviceDescriptor->bDeviceClass,
				usbDeviceDescriptor->bDeviceSubClass,
				usbDeviceDescriptor->bDeviceProtocol,
				strClass,
				strSubClass,
				strProtocol);
			
			GenerateTableEntry(strInfoCode,
				_T("bDeviceClass"),
				strClass);

			GenerateTableEntry(strInfoCode,
				_T("bDeviceSubClass"),
				strSubClass);

			GenerateTableEntry(strInfoCode,
				_T("bDeviceProtocol"),
				strProtocol);

			GenerateTableEntry(strInfoCode,
				_T("bMaxPacketSize0"),
				usbDeviceDescriptor->bMaxPacketSize0);

			// Code modified in V2.6, March 2011

			// Decode VID/PID
			{
				CString strVendor="", strProduct="";

				GetUsbVIDPID(usbDeviceDescriptor->idVendor, 
					usbDeviceDescriptor->idProduct, strVendor, strProduct);

				// VID
				strBuffer.Format("0x%X", usbDeviceDescriptor->idVendor);
				if(strVendor != "")
				{
					strBuffer += " (" + strVendor + ")";
				}
				GenerateTableEntry(strInfoCode,
					_T("idVendor"),
					strBuffer);

				// PID
				strBuffer.Format("0x%X", usbDeviceDescriptor->idProduct);
				if(strProduct != "")
				{
					strBuffer += " (" + strProduct + ")";
				}
				GenerateTableEntry(strInfoCode,
					_T("idProduct"),
					strBuffer);
			}

			GenerateTableEntry(strInfoCode,
				_T("bcdDevice"),
				usbDeviceDescriptor->bcdDevice);

			if(stringDesc)
			{
				// Added in V2.7, Dec 2011

				GetStringDescriptorText(stringDesc, usbDeviceDescriptor->iManufacturer, strBuffer);
				GenerateTableEntry(strInfoCode, _T("iManufacturer"), strBuffer);

				GetStringDescriptorText(stringDesc, usbDeviceDescriptor->iProduct, strBuffer);
				GenerateTableEntry(strInfoCode, _T("iProduct"), strBuffer);

				GetStringDescriptorText(stringDesc, usbDeviceDescriptor->iSerialNumber, strBuffer);
				GenerateTableEntry(strInfoCode, _T("iSerialNumber"), strBuffer);
			}
			else
			{
				GenerateTableEntry(strInfoCode,
					_T("iManufacturer"),
					usbDeviceDescriptor->iManufacturer);

				GenerateTableEntry(strInfoCode,
					_T("iProduct"),
					usbDeviceDescriptor->iProduct);

				GenerateTableEntry(strInfoCode,
					_T("iSerialNumber"),
					usbDeviceDescriptor->iSerialNumber);
			}

			GenerateTableEntry(strInfoCode,
				_T("bNumConfigurations"),
				usbDeviceDescriptor->bNumConfigurations);
		}
		GenerateTableSeperatorEpilog(strInfoCode);
	}
	while(FALSE);
}

/*
DESCRIPTION:

  Generates Display Code to display Urb Info Table for
  Grand Unified Descriptor (Confugration/Interfaces/Endpoints)

ARGUMENTS:

  [IN]  usbConfigurationDescriptor	- Points to USB_CONFIGURATION_DESCRIPTOR 

  [IN]  bufferLen					- Length of the ConfDesc buffer

  [IN]	stringDesc					- String Descriptor node start

  [OUT] strInfoCode					- Display Code

RETURN:

  VOID
*/
VOID CInfoGen::Generate_GrandUnifiedDescriptor(
						PUSB_CONFIGURATION_DESCRIPTOR usbConfigurationDescriptor, 
						ULONG bufferLen,
						PSTRING_DESCRIPTOR_NODE stringDesc,
						CString& strInfoCode)
{
	ULONG_PTR logDataEndAddr = NULL;
	PUSB_COMMON_DESCRIPTOR commonDesc = NULL;
	UCHAR endpointType = 0xFF;

	do
	{
		if((NULL == usbConfigurationDescriptor) || (0 == bufferLen))
		{
			break;
		}

		commonDesc = (PUSB_COMMON_DESCRIPTOR)usbConfigurationDescriptor;
		
		logDataEndAddr = (ULONG_PTR)commonDesc + bufferLen;

		// Iterate through the descriptors and generate InfoCode

		while(
			(((ULONG_PTR)commonDesc + sizeof(USB_COMMON_DESCRIPTOR)) < logDataEndAddr) &&
			(((ULONG_PTR)commonDesc + commonDesc->bLength) <= logDataEndAddr)
			)
		{
			switch(commonDesc->bDescriptorType)
			{
			case USB_CONFIGURATION_DESCRIPTOR_TYPE:
				{
					Generate_ConfigurationDescriptor(
						(PUSB_CONFIGURATION_DESCRIPTOR)commonDesc,
						bufferLen,
						stringDesc,
						strInfoCode);
				}
				break;

			case USB_INTERFACE_DESCRIPTOR_TYPE:
				{
					Generate_InterfaceDescriptor(
						(PUSB_INTERFACE_DESCRIPTOR)commonDesc,
						stringDesc,
						strInfoCode);
				}
				break;

			case USB_ENDPOINT_DESCRIPTOR_TYPE:
				{
					Generate_EndpointDescriptor(
						(PUSB_ENDPOINT_DESCRIPTOR)commonDesc, 
						strInfoCode);
					endpointType = ((PUSB_ENDPOINT_DESCRIPTOR)commonDesc)->bmAttributes & 0x3;
				}
				break;

			case USB_INTERFACE_ASSOCIATION_DESCRIPTOR_TYPE:
				{
					Generate_InterfaceAssociationDescriptor(
						(PUSB_INTERFACE_ASSOCIATION_DESCRIPTOR)commonDesc, 
						strInfoCode);
				}
				break;

			// Added for USB 3.0 Support

			case USB_SUPERSPEED_ENDPOINT_COMPDESC_TYPE:
				{
					Generate_SuperspeedEndpointCompanionDescriptor(
						(PUSB_SUPERSPEED_ENDPOINT_COMPANION_DESCRIPTOR)commonDesc, 
						endpointType,
						strInfoCode);

					endpointType = 0xFF;
				}
				break;

			case USB_BOS_DESCRIPTOR_TYPE:
				{
					Generate_BOSDescriptor((PUSB_BOS_DESCRIPTOR)commonDesc, strInfoCode);
				}
				break;

			case USB_DEVICE_CAPABILITY_DESCRIPTOR_TYPE:
				{
					Generate_DeviceCapabilityDescriptor(
						(PUSB_DEVICE_CAPABILITY_DESCRIPTOR)commonDesc, strInfoCode);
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
	}
	while(FALSE);
}

/*
DESCRIPTION:

  Generates Display Code to display Urb Info Table for
  USB_STRING_DESCRIPTOR

ARGUMENTS:

  [IN]  logData		- Points to LOG_DATA

  [OUT] strInfoCode - Display Code

RETURN:

  VOID
*/
VOID CInfoGen::Generate_StringDescriptor(PLOG_DATA logData, CString& strInfoCode)
{
	CString strBuffer, strTemp;
	USHORT urbSize = 0;
	int nStrLen;					
	PURB pUrb = NULL;
	PUSB_STRING_DESCRIPTOR usbStringDescriptor = NULL;
	struct _URB_CONTROL_DESCRIPTOR_REQUEST *urbControlDescriptorRequest = NULL;

	do
	{
		if(NULL == logData)
		{
			break;
		}

		pUrb = (PURB)&(logData->urbHeader);
		urbSize = logData->urbHeader.Length;

		usbStringDescriptor = (PUSB_STRING_DESCRIPTOR) \
			((PUCHAR)&(logData->urbHeader) + urbSize);

		if(logData->bufferLen < usbStringDescriptor->bLength)
		{
			break;
		}

		GenerateTableSeperator(strInfoCode, _T("String Descriptor"));
		{
			GenerateTableEntry(strInfoCode,
				_T("bLength"),
				usbStringDescriptor->bLength);		

			nStrLen = logData->bufferLen - \
				FIELD_OFFSET(USB_STRING_DESCRIPTOR, bString);
			if(nStrLen <= 0)
			{
				break;
			}

			if(0 == pUrb->UrbControlDescriptorRequest.Index)
			{
				for(int i=0; i < nStrLen/2; i++)
				{
					switch(usbStringDescriptor->bString[i])
					{
					case 0x0409:
						strBuffer.Format("0x%4X (English - United States)", usbStringDescriptor->bString[i]);
						break;

					case 0x0407:
						strBuffer.Format("0x%4X (German - Standard)", usbStringDescriptor->bString[i]);
						break;

					default:
						strBuffer.Format("0x%4X", usbStringDescriptor->bString[i]);
						break;
					}

					strTemp.Format("wLANGID[%d]",i);
					GenerateTableEntry(strInfoCode,
						strTemp,
						strBuffer);
				}
			}
			else
			{
				if(usbStringDescriptor->bLength)
				{
					WCHAR *pwString;
					
					nStrLen += 2;

					pwString = (WCHAR *)malloc(nStrLen);
					if(!pwString)
					{
						break;
					}
					memset(pwString, 0, nStrLen);

					memcpy(pwString, usbStringDescriptor->bString, nStrLen-2);
					strBuffer = (LPCWSTR)pwString;

					free(pwString);
					
					GenerateTableEntry(strInfoCode,
						_T("bString"),
						strBuffer);
				}
				else
				{
					GenerateTableEntry(strInfoCode,
						_T("bString"),
						_T(" "));
				}
			}
		}
		GenerateTableSeperatorEpilog(strInfoCode);
	}
	while(FALSE);
}

/*
DESCRIPTION:

  Generates Display Code to display Urb Info Table for
  USB_INTERFACE_DESCRIPTOR

ARGUMENTS:

  [IN]  usbInterfaceDescriptor	- Points to USB_INTERFACE_DESCRIPTOR

  [IN]	stringDesc				- String Descriptor node start

  [OUT] strInfoCode				- Display Code

RETURN:

  VOID
*/
VOID CInfoGen::Generate_InterfaceDescriptor(
										PUSB_INTERFACE_DESCRIPTOR usbInterfaceDescriptor,
										PSTRING_DESCRIPTOR_NODE stringDesc, 
										CString& strInfoCode)
{
	CString strBuffer;
	CString strClass, strSubClass, strProtocol;

	GenerateTableSeperator(strInfoCode, _T("Interface Descriptor"));
	{
		GenerateTableEntry(strInfoCode,
			_T("bLength"),
			usbInterfaceDescriptor->bLength);

		GenerateTableEntry(strInfoCode,
			_T("bInterfaceNumber"),
			usbInterfaceDescriptor->bInterfaceNumber);

		GenerateTableEntry(strInfoCode,
			_T("bAlternateSetting"),
			usbInterfaceDescriptor->bAlternateSetting);

		GenerateTableEntry(strInfoCode,
			_T("bNumEndpoints"),
			usbInterfaceDescriptor->bNumEndpoints);

		GetClassText(usbInterfaceDescriptor->bInterfaceClass,
			usbInterfaceDescriptor->bInterfaceSubClass,
			usbInterfaceDescriptor->bInterfaceProtocol,
			strClass,
			strSubClass,
			strProtocol);

		GenerateTableEntry(strInfoCode,
			_T("bInterfaceClass"),
			strClass);

		GenerateTableEntry(strInfoCode,
			_T("bInterfaceSubClass"),
			strSubClass);

		GenerateTableEntry(strInfoCode,
			_T("bInterfaceProtocol"),
			strProtocol);

		if(stringDesc)
		{
			GetStringDescriptorText(stringDesc, 
				usbInterfaceDescriptor->iInterface, strBuffer);
			GenerateTableEntry(strInfoCode,
				_T("iInterface"),
				strBuffer);
		}
		else
		{
			GenerateTableEntry(strInfoCode,
				_T("iInterface"),
				usbInterfaceDescriptor->iInterface);
		}
	}
	GenerateTableSeperatorEpilog(strInfoCode);
}

/*
DESCRIPTION:

  Generates Display Code to display Urb Info Table for
  USB_DEVICE_QUALIFIER_DESCRIPTOR

ARGUMENTS:

  [IN]  usbDeviceQualifierDescriptor	- Points to USB_DEVICE_QUALIFIER_DESCRIPTOR

  [OUT] strInfoCode						- Display Code

RETURN:

  VOID
*/
VOID CInfoGen::Generate_DeviceQualifierDescriptor(PUSB_DEVICE_QUALIFIER_DESCRIPTOR usbDeviceQualifierDescriptor,
												CString& strInfoCode)
{
	CString strBuffer, strClass, strSubClass, strProtocol;

	GenerateTableSeperator(strInfoCode, _T("Device Qualifier Descriptor"));
	{
		// bLength
		GenerateTableEntry(strInfoCode,
			_T("bLength"),
			usbDeviceQualifierDescriptor->bLength);

		// bcdUSB
		{
			switch(usbDeviceQualifierDescriptor->bcdUSB)
			{
			case 0x0100:
				strBuffer.Format("0x0100 (USB 1.0)");
				break;
			case 0x0110:
				strBuffer.Format("0x0110 (USB 1.1)");
				break;
			case 0x0200:
				strBuffer.Format("0x0200 (USB 2.0)");
				break;
			case 0x0300:
				strBuffer.Format("0x0300 (USB 3.0)");
				break;
			default:
				strBuffer.Format("0x%X", usbDeviceQualifierDescriptor->bcdUSB);
				break;
			}

			GenerateTableEntry(strInfoCode,
				_T("bcdUSB"),
				strBuffer);
		}

		GetClassText(usbDeviceQualifierDescriptor->bDeviceClass,
			usbDeviceQualifierDescriptor->bDeviceSubClass,
			usbDeviceQualifierDescriptor->bDeviceProtocol,
			strClass,
			strSubClass,
			strProtocol);
			
		GenerateTableEntry(strInfoCode,
			_T("bDeviceClass"),
			strClass);

		GenerateTableEntry(strInfoCode,
			_T("bDeviceSubClass"),
			strSubClass);

		GenerateTableEntry(strInfoCode,
			_T("bDeviceProtocol"),
			strProtocol);

		GenerateTableEntry(strInfoCode,
			_T("bMaxPacketSize0"),
			usbDeviceQualifierDescriptor->bMaxPacketSize0);

		GenerateTableEntry(strInfoCode,
			_T("bNumConfigurations"),
			usbDeviceQualifierDescriptor->bNumConfigurations);
	}
	GenerateTableSeperatorEpilog(strInfoCode);
}

/*
DESCRIPTION:

  Generates Display Code to display Urb Info Table for
  USB_ENDPOINT_DESCRIPTOR

ARGUMENTS:

  [IN]  usbEndpointDescriptor	- Points to USB_ENDPOINT_DESCRIPTOR

  [OUT] strInfoCode				- Display Code

RETURN:

  VOID
*/
VOID CInfoGen::Generate_EndpointDescriptor(PUSB_ENDPOINT_DESCRIPTOR usbEndpointDescriptor,
										  CString& strInfoCode)
{
	CString buffer;

	GenerateTableSeperator(strInfoCode, _T("Endpoint Descriptor"));
	{
		GenerateTableEntry(strInfoCode,
			_T("bLength"),
			usbEndpointDescriptor->bLength);

		// bEndpointAddress
		{
			if(usbEndpointDescriptor->bEndpointAddress & 0x80)
			{
				buffer.Format("0x%X [IN]", usbEndpointDescriptor->bEndpointAddress);
			}
			else
			{
				buffer.Format("0x%X [OUT]", usbEndpointDescriptor->bEndpointAddress);
			}

			GenerateTableEntry(strInfoCode,
				_T("bEndpointAddress"),
				buffer);
		}

		// bmAttributes
		{
			buffer.Format("0x%X", usbEndpointDescriptor->bmAttributes);

			buffer += _T(" (");
			
			// 2 lower-order bytes specify the endpoint type

			switch(usbEndpointDescriptor->bmAttributes & 0x3)
			{
			case USB_ENDPOINT_TYPE_CONTROL:
				buffer += _T("USB_ENDPOINT_TYPE_CONTROL");
				break;

			case USB_ENDPOINT_TYPE_ISOCHRONOUS:
				buffer += _T("USB_ENDPOINT_TYPE_ISOCHRONOUS");
				break;
			
			case USB_ENDPOINT_TYPE_BULK:
				buffer += _T("USB_ENDPOINT_TYPE_BULK");
				break;
			
			case USB_ENDPOINT_TYPE_INTERRUPT:
				buffer += _T("USB_ENDPOINT_TYPE_INTERRUPT");
				break;

			default:
				buffer += _T("USB_ENDPOINT_TYPE_UNKNOWN");
				break;
			}
			
			buffer += _T(")");

			GenerateTableEntry(strInfoCode,
				_T("bmAttributes"),
				buffer);
		}

		GenerateTableEntry(strInfoCode,
			_T("wMaxPacketSize"),
			usbEndpointDescriptor->wMaxPacketSize);

		GenerateTableEntry(strInfoCode,
			_T("bInterval"),
			usbEndpointDescriptor->bInterval);
	}
	GenerateTableSeperatorEpilog(strInfoCode);
}

/*
DESCRIPTION:

  Generates Display Code to display Urb Info Table for
  USB_INTERFACE_ASSOCIATION_DESCRIPTOR

ARGUMENTS:

  [IN]  usbInterfaceAssociationDescriptor	- Points to USB_INTERFACE_ASSOCIATION_DESCRIPTOR

  [OUT] strInfoCode							- Display Code

RETURN:

  VOID
*/
VOID CInfoGen::Generate_InterfaceAssociationDescriptor(
										  PUSB_INTERFACE_ASSOCIATION_DESCRIPTOR usbInterfaceAssociationDescriptor,
										  CString& strInfoCode)
{
	CString strBuffer, strClass, strSubClass, strProtocol;

	GenerateTableSeperator(strInfoCode, _T("Interface Association Descriptor"));
	{
		GenerateTableEntry(strInfoCode,
			_T("bLength"),
			usbInterfaceAssociationDescriptor->bLength);

		GetDescriptorTypeText(usbInterfaceAssociationDescriptor->bDescriptorType, strBuffer);

		GenerateTableEntry(strInfoCode,
			_T("bDescriptorType"),
			strBuffer);

		GenerateTableEntry(strInfoCode,
			_T("bFirstInterface"),
			usbInterfaceAssociationDescriptor->bFirstInterface);
				
		GenerateTableEntry(strInfoCode,
			_T("bInterfaceCount"),
			usbInterfaceAssociationDescriptor->bInterfaceCount);

		GetClassText(usbInterfaceAssociationDescriptor->bFunctionClass,
				usbInterfaceAssociationDescriptor->bFunctionSubClass,
				usbInterfaceAssociationDescriptor->bFunctionProtocol,
				strClass,
				strSubClass,
				strProtocol);
					
		GenerateTableEntry(strInfoCode,
			_T("bFunctionClass"),
			strClass);
						
		GenerateTableEntry(strInfoCode,
			_T("bFunctionSubClass"),
			strSubClass);
							
		GenerateTableEntry(strInfoCode,
			_T("bFunctionProtocol"),
			strProtocol);
								
		GenerateTableEntry(strInfoCode,
			_T("iFunction"),
			usbInterfaceAssociationDescriptor->iFunction);
	}
	GenerateTableSeperatorEpilog(strInfoCode);
}

/*
DESCRIPTION:

  Generates Display Code to display Urb Info Table for
  _URB_CONTROL_GET_STATUS_REQUEST

ARGUMENTS:

  [IN]  logData		- Points to LOG_DATA

  [OUT] strInfoCode - Display Code

RETURN:

  VOID
*/
VOID CInfoGen::Generate_GetStatusRequest(PLOG_DATA logData, CString& strInfoCode)
{
	PURB urb = NULL;
	struct _URB_CONTROL_GET_STATUS_REQUEST *urbGetStatusRequest = NULL;

	do
	{
		if(NULL == logData)
		{
			break;
		}

		urb = (PURB)(&(logData->urbHeader));

		urbGetStatusRequest = &(urb->UrbControlGetStatusRequest);

		GenerateTableEntry(strInfoCode, 
			_T("TransferBufferLength"),
			(ULONG)urbGetStatusRequest->TransferBufferLength);

		GenerateTableEntry(strInfoCode, 
			_T("TransferBuffer"),
			(ULONG_PTR)urbGetStatusRequest->TransferBuffer);

		GenerateTableEntry(strInfoCode, 
			_T("TransferBufferMDL"),
			(ULONG)urbGetStatusRequest->TransferBufferMDL);

		GenerateTableEntry(strInfoCode, 
			_T("UrbLink"),
			(ULONG_PTR)urbGetStatusRequest->UrbLink);

		GenerateTableEntry(strInfoCode, 
			_T("Index"),
			(ULONG)urbGetStatusRequest->Index);

	}while(FALSE);
}

/*
DESCRIPTION:

  Generates Display Code to display Urb Info Table for
  _URB_CONTROL_VENDOR_OR_CLASS_REQUEST

ARGUMENTS:

  [IN]  logData		- Points to LOG_DATA

  [OUT] strInfoCode - Display Code

RETURN:

  VOID
*/
VOID CInfoGen::Generate_ControlClassOrVendorRequest(PLOG_DATA logData, 
													CString& strInfoCode)
{
	PURB urb = NULL;
	struct _URB_CONTROL_VENDOR_OR_CLASS_REQUEST *urbControlClassOrVendorRequest = NULL;
	CString buffer;

	do
	{
		if(NULL == logData)
		{
			break;
		}

		urb = (PURB)(&(logData->urbHeader));

		urbControlClassOrVendorRequest = &(urb->UrbControlVendorClassRequest);

		// TransferFlags
		{
			ULONG transferFlags = urbControlClassOrVendorRequest->TransferFlags;
			
			buffer.Format("0x%X", transferFlags);

			buffer += _T(" (");
			{
				if(transferFlags & USBD_TRANSFER_DIRECTION_IN)
				{
					buffer += _T(" USBD_TRANSFER_DIRECTION_IN");
				}
				else
				{
					buffer += _T(" USBD_TRANSFER_DIRECTION_OUT");
				}

				if(transferFlags & USBD_SHORT_TRANSFER_OK)
				{
					buffer += _T(" USBD_SHORT_TRANSFER_OK");
				}
			}
			buffer += _T(" )");

			GenerateTableEntry(strInfoCode,
				_T("TransferFlags"),
				buffer);
		}

		GenerateTableEntry(strInfoCode, 
			_T("TransferBufferLength"),
			(ULONG)urbControlClassOrVendorRequest->TransferBufferLength);

		GenerateTableEntry(strInfoCode, 
			_T("TransferBuffer"),
			(ULONG_PTR)urbControlClassOrVendorRequest->TransferBuffer);

		GenerateTableEntry(strInfoCode, 
			_T("TransferBufferMDL"),
			(ULONG)urbControlClassOrVendorRequest->TransferBufferMDL);

		GenerateTableEntry(strInfoCode, 
			_T("UrbLink"),
			(ULONG_PTR)urbControlClassOrVendorRequest->UrbLink);

		// Modified in V2.0.1, Build 33 on Oct 15, 2007
		// Replaced Generate_SetupPacket call with the code below

		GenerateTableEntry(strInfoCode, 
			_T("RequestTypeReservedBits"),
			(ULONG)urbControlClassOrVendorRequest->RequestTypeReservedBits);

		GenerateTableEntry(strInfoCode, 
			_T("Request"),
			(ULONG)urbControlClassOrVendorRequest->Request);

		GenerateTableEntry(strInfoCode, 
			_T("Value"),
			(ULONG)urbControlClassOrVendorRequest->Value);

		GenerateTableEntry(strInfoCode, 
			_T("Index"),
			(ULONG)urbControlClassOrVendorRequest->Index);

	}while(FALSE);
}

/*
DESCRIPTION:

  Generates Display Code to decode and display
  setup packet

ARGUMENTS:

  [IN] logData		- Points to LOG_DATA

  [IN] requestType	- Points to bmRequestType

  [IN] request		- Points to bRequest

  [IN] value		- Points to wValue

  [IN] index		- Points to wIndex

  [IN] length		- Points to wLength (This can be NULL)

  [OUT] strInfoCode - Display Code

RETURN:

  VOID
*/
VOID CInfoGen::Generate_SetupPacket(PLOG_DATA logData,
									PUCHAR requestType,
									PUCHAR request,
									PUSHORT value,
									PUSHORT index,
									PUSHORT length,
									CString& strInfoCode)
{
	CString buffer, buffer2;
	UCHAR reqType = 0;
	BOOL bStandardRequest = FALSE;

	// RequestType
	{
		reqType = *requestType;

		buffer.Format("0x%X ", reqType); 

		// Direction
		if(reqType & 0x80)
		{
			buffer += _T("(Direction: Device-to-host, ");
		}
		else
		{
			buffer += _T("(Direction: Host-to-device, ");
		}
		
		// Type
		switch((reqType & 0x60) >> 5)
		{
		case 0:
			buffer += _T("Type: Standard, ");
			bStandardRequest = TRUE;
			break;

		case 1:
			buffer += _T("Type: Class, ");
			break;

		case 2:
			buffer += _T("Type: Vendor, ");
			break;

		case 3:
			buffer += _T("Type: 3(Reserved), ");
			break;
		}

		// Recipient
		switch(reqType & 0x1F)
		{
		case 0:
			buffer += _T("Recipient: Device)");
			break;

		case 1:
			buffer += _T("Recipient: Interface)");
			break;

		case 2:
			buffer += _T("Recipient: Endpoint)");
			break;

		case 3:
			buffer += _T("Recipient: Other)");
			break;

		default:
			buffer2.Format("0x%X(Reserved))", (reqType & 0x1F)); 
			buffer += buffer2;
			break;
		}

		GenerateTableEntry(strInfoCode, 
			_T("RequestType"),
			buffer);
	}

	// Code modified to decode only standard requests
	// on July 23, 2007 in V2.0

	if(bStandardRequest)
	{
		// Decode only if a standard USB request
		GetRequestCodeText(*request, buffer);
	}
	else
	{
		// Class/Vendor requests
		buffer.Format("0x%X", *request);
	}

	GenerateTableEntry(strInfoCode,
		_T("Request"),
		buffer);

	// Code modified to decode only standard requests
	// on April 16, 2008 in V2.1.0
	//
	// Bug Found while implementing WUSB HWA class Decoder:
	// GET/SET DESCRIPTOR requests are also part of
	// WUSB Wire Adapter Class Specific Requests

	if(bStandardRequest && \
		((*request == GET_DESCRIPTOR) || (*request == SET_DESCRIPTOR)))
	{
		CString strDescType;

		GetDescriptorTypeText(((*value & 0xFF00) >> 8), strDescType);

		buffer.Format("0x%X (%s)", *value, strDescType);

		GenerateTableEntry(strInfoCode,
			_T("Value"),
			buffer);
	}
	else
	{
		GenerateTableEntry(strInfoCode,
			_T("Value"),
			(ULONG)(*value));
	}
	
	GenerateTableEntry(strInfoCode,
		_T("Index"),
		(ULONG)(*index));
	
	if(length)
	{
		GenerateTableEntry(strInfoCode,
			_T("Length"),
			(ULONG)(*length));
	}

	if((*request == GET_DESCRIPTOR) || (*request == SET_DESCRIPTOR))
	{
		Generate_DescriptorInfo(((*value & 0xFF00) >> 8),
			logData,
			strInfoCode);
	}
}

/*
DESCRIPTION:

  Generates Display Code to display Urb Info Table for
  _URB_CONTROL_GET_INTERFACE_REQUEST


ARGUMENTS:

  [IN]  logData		- Points to LOG_DATA

  [OUT] strInfoCode - Display Code

RETURN:

  VOID
*/
VOID CInfoGen::Generate_ControlGetInterfaceRequest(PLOG_DATA logData, 
												   CString& strInfoCode)
{
	PURB urb = NULL;
	struct _URB_CONTROL_GET_INTERFACE_REQUEST *urbGetInterfaceRequest = NULL;

	do
	{
		if(NULL == logData)
		{
			break;
		}

		urb = (PURB)(&(logData->urbHeader));

		urbGetInterfaceRequest = &(urb->UrbControlGetInterfaceRequest);

		GenerateTableEntry(strInfoCode, 
			_T("TransferBufferLength"),
			(ULONG)urbGetInterfaceRequest->TransferBufferLength);

		GenerateTableEntry(strInfoCode, 
			_T("TransferBuffer"),
			(ULONG_PTR)urbGetInterfaceRequest->TransferBuffer);

		GenerateTableEntry(strInfoCode, 
			_T("TransferBufferMDL"),
			(ULONG)urbGetInterfaceRequest->TransferBufferMDL);

		GenerateTableEntry(strInfoCode, 
			_T("UrbLink"),
			(ULONG_PTR)urbGetInterfaceRequest->UrbLink);

		GenerateTableEntry(strInfoCode, 
			_T("Interface"),
			(ULONG)urbGetInterfaceRequest->Interface);

	}while(FALSE);
}

/*
DESCRIPTION:

  Generates Display Code to display Urb Info Table for
  _URB_CONTROL_GET_CONFIGURATION_REQUEST

ARGUMENTS:

  [IN]  logData		- Points to LOG_DATA

  [OUT] strInfoCode - Display Code

RETURN:

  VOID
*/
VOID CInfoGen::Generate_ControlGetConfigurationRequest(PLOG_DATA logData, 
													   CString& strInfoCode)
{
	PURB urb = NULL;
	struct _URB_CONTROL_GET_CONFIGURATION_REQUEST *urbGetConfigurationRequest = NULL;

	do
	{
		if(NULL == logData)
		{
			break;
		}

		urb = (PURB)(&(logData->urbHeader));

		urbGetConfigurationRequest = &(urb->UrbControlGetConfigurationRequest);

		GenerateTableEntry(strInfoCode, 
			_T("TransferBufferLength"),
			(ULONG)urbGetConfigurationRequest->TransferBufferLength);

		GenerateTableEntry(strInfoCode, 
			_T("TransferBuffer"),
			(ULONG_PTR)urbGetConfigurationRequest->TransferBuffer);

		GenerateTableEntry(strInfoCode, 
			_T("TransferBufferMDL"),
			(ULONG)urbGetConfigurationRequest->TransferBufferMDL);

		GenerateTableEntry(strInfoCode, 
			_T("UrbLink"),
			(ULONG_PTR)urbGetConfigurationRequest->UrbLink);

	}while(FALSE);
}

/*
DESCRIPTION:

  Generates Display Code to display Urb Info Table for
  _URB_OS_FEATURE_DESCRIPTOR_REQUEST 

ARGUMENTS:

  [IN]  logData		- Points to LOG_DATA

  [OUT] strInfoCode - Display Code

RETURN:

  VOID
*/
VOID CInfoGen::Generate_ControlGetOSFeatureDescRequest(PLOG_DATA logData, 
													   CString& strInfoCode)
{
	PURB urb = NULL;
	struct _URB_OS_FEATURE_DESCRIPTOR_REQUEST *urbGetOSFeatureDescRequest = NULL;

	do
	{
		if(NULL == logData)
		{
			break;
		}

		urb = (PURB)(&(logData->urbHeader));

		urbGetOSFeatureDescRequest = &(urb->UrbOSFeatureDescriptorRequest);

		GenerateTableEntry(strInfoCode, 
			_T("TransferBufferLength"),
			(ULONG)urbGetOSFeatureDescRequest->TransferBufferLength);

		GenerateTableEntry(strInfoCode, 
			_T("TransferBuffer"),
			(ULONG_PTR)urbGetOSFeatureDescRequest->TransferBuffer);

		GenerateTableEntry(strInfoCode, 
			_T("TransferBufferMDL"),
			(ULONG)urbGetOSFeatureDescRequest->TransferBufferMDL);

		GenerateTableEntry(strInfoCode, 
			_T("UrbLink"),
			(ULONG_PTR)urbGetOSFeatureDescRequest->UrbLink);

		GenerateTableEntry(strInfoCode, 
			_T("Recipient"),
			(ULONG_PTR)urbGetOSFeatureDescRequest->Recipient);

		GenerateTableEntry(strInfoCode, 
			_T("InterfaceNumber"),
			(ULONG_PTR)urbGetOSFeatureDescRequest->InterfaceNumber);

		GenerateTableEntry(strInfoCode, 
			_T("MS_PageIndex"),
			(ULONG_PTR)urbGetOSFeatureDescRequest->MS_PageIndex);

		GenerateTableEntry(strInfoCode, 
			_T("MS_FeatureDescriptorIndex"),
			(ULONG_PTR)urbGetOSFeatureDescRequest->MS_FeatureDescriptorIndex);

	}while(FALSE);
}

/*
DESCRIPTION:

  Generates Code to display detailed information
  regarding the device (stored in usbDeviceInfo->deviceDetails struct)

ARGUMENTS:

  [IN]  usbDeviceInfo	- Points to USBDEVICEINFO 

  [OUT] strInfoCode		- Display Code

RETURN:

  VOID
*/
VOID CInfoGen::Generate_DeviceDetailData(PUSBDEVICEINFO usbDeviceInfo, 
										 CString& strInfoCode)
{
	PDEVICE_DETAILS deviceDetails;
	CString buffer;
	BOOL tableValid = FALSE;

	do
	{
		if(NULL == usbDeviceInfo)
		{
			break;
		}

		buffer = _T("");

		GenerateTableProlog(buffer, _T("Parameter"), _T("Value"));

		deviceDetails = &usbDeviceInfo->deviceDetails;

		// Hardware ID

		if(0 != strcmp(deviceDetails->hardwareId, ""))
		{
			tableValid = TRUE;

			GenerateTableEntry(buffer,
				_T("Hardware ID"),
				deviceDetails->hardwareId);
		}

		// Setup Class

		if(0 != strcmp(deviceDetails->setupClass, ""))
		{
			tableValid = TRUE;

			GenerateTableEntry(buffer,
				_T("Setup Class"),
				deviceDetails->setupClass);
		}

		// Class Guid

		if(0 != strcmp(deviceDetails->classGuid, ""))
		{
			tableValid = TRUE;

			GenerateTableEntry(buffer,
				_T("Class GUID"),
				deviceDetails->classGuid);
		}

		// PDO Name

		if(0 != strcmp(deviceDetails->pdoName, ""))
		{
			tableValid = TRUE;

			GenerateTableEntry(buffer,
				_T("PDO Name"),
				deviceDetails->pdoName);
		}

		// Service Name

		if(0 != strcmp(deviceDetails->serviceName, ""))
		{
			tableValid = TRUE;

			GenerateTableEntry(buffer,
				_T("Service Name"),
				deviceDetails->serviceName);
		}

		// Symbolic Link Name

		if(usbDeviceInfo->symbolicLinkName && \
			(0 != strcmp(usbDeviceInfo->symbolicLinkName, "")))
		{
			tableValid = TRUE;

			GenerateTableEntry(buffer,
				_T("Symbolic Link Name"),
				usbDeviceInfo->symbolicLinkName);
		}

		GenerateTableEpilog(buffer);
		
		GenerateSpaceCode(buffer);
	}
	while(FALSE);

	// Add table code only if 
	// atleast one entry exists

	if(tableValid)
	{
		strInfoCode += buffer;
	}
}

/*
DESCRIPTION:

  Generates Display Code to display Urb Info Table for
  _USB_HUB_INFORMATION 

ARGUMENTS:

  [IN]  hubInfo			- Points to _USB_HUB_INFORMATION 

  [OUT] strInfoCode		- Display Code

RETURN:

  VOID
*/
VOID CInfoGen::Generate_HubInformation(PUSB_HUB_INFORMATION hubInfo,
									   CString& strInfoCode)
{
	CString buffer;
	PUSB_HUB_DESCRIPTOR hubDescriptor = NULL;

	do
	{
		if(NULL == hubInfo)
		{
			break;
		}

		// Code commented on Aug 21, 2005 in v1.1
		// The HubIsBusPowered is not updated while enumerating the hub. 
		// It was displayed incorrectly (and always as Self Powered)
		//
		/*
		{
			// Power
			
			if(hubInfo->HubIsBusPowered)
			{
				buffer = _T("Bus Powered");
			}
			else
			{
				buffer = _T("Self Powered");
			}
			
			GenerateTableEntry(strInfoCode, 
				_T("Power"),
				buffer);
		}
		*/

		// Hub Descriptor
		{
			hubDescriptor = &hubInfo->HubDescriptor;

			if(NULL == hubDescriptor)
			{
				break;
			}
			
			GenerateTableSeperator(strInfoCode, _T("Hub Descriptor"));

			GenerateTableEntry(strInfoCode,
				_T("bDescriptorLength"),
				(ULONG)hubDescriptor->bDescriptorLength);

			GenerateTableEntry(strInfoCode,
				_T("bDescriptorType"),
				(ULONG)hubDescriptor->bDescriptorType);

			GenerateTableEntry(strInfoCode,
				_T("bNumberOfPorts"),
				(ULONG)hubDescriptor->bNumberOfPorts);

			GenerateTableEntry(strInfoCode,
				_T("wHubCharacteristics"),
				(ULONG)hubDescriptor->wHubCharacteristics);

			// Hub Characteristics Explained
			{
				USHORT hubChar = hubDescriptor->wHubCharacteristics;

				switch (hubChar & 0x0003)
				{
				case 0x0000:
					buffer = _T("Ganged");
					break;
				case 0x0001:
					buffer = _T("Individual");
					break;
				case 0x0002:
				case 0x0003:
					buffer = _T("None");
					break;
				default:
					buffer = _T("-");
					break;
				}

				GenerateTableEntry(strInfoCode,
					_T("Power switching"),
					buffer);

				switch (hubChar & 0x0004)
				{
				case 0x0000:
					buffer = _T("No");
					break;
				case 0x0004:
					buffer = _T("Yes");
					break;
				default:
					buffer = _T("-");
					break;
				}

				GenerateTableEntry(strInfoCode,
					_T("Compound device"),
					buffer);

				switch (hubChar & 0x0018)
				{
				case 0x0000:
					buffer = _T("Global");
					break;
				case 0x0008:
					buffer = _T("Individual");
					break;
				case 0x0010:
				case 0x0018:
					buffer = _T("None (Bus Power Only)");
					break;
				default:
					buffer = _T("-");
					break;
				}

				GenerateTableEntry(strInfoCode,
					_T("Over-current Protection"),
					buffer);
			}

			GenerateTableEntry(strInfoCode,
				_T("bPowerOnToPowerGood"),
				(ULONG)hubDescriptor->bPowerOnToPowerGood);

			GenerateTableEntry(strInfoCode,
				_T("bHubControlCurrent"),
				(ULONG)hubDescriptor->bHubControlCurrent);

			// Added for USB 3.0 Support 

			if((12 == hubDescriptor->bDescriptorLength) &&
				(USB_30_HUB_DESCRIPTOR_TYPE == hubDescriptor->bDescriptorType))
			{
				// Super Speed Hub Descriptor

				GenerateTableEntry(strInfoCode,
					_T("bHubHdrDecLat"),
					*((PUCHAR)((PUCHAR)hubDescriptor + 7)));

				GenerateTableEntry(strInfoCode,
					_T("wHubDelay"),
					*((PUSHORT)((PUCHAR)hubDescriptor + 8)));

				GenerateTableEntry(strInfoCode,
					_T("DeviceRemovable"),
					*((PUSHORT)((PUCHAR)hubDescriptor + 10)));
			}

			GenerateTableSeperatorEpilog(strInfoCode);
		}
	}
	while(FALSE);
}

/*
DESCRIPTION:

  Generates Display Code to display Urb Info Table for
  _USB_NODE_INFORMATION 

ARGUMENTS:

  [IN]  usbNodeInfo		- Points to _USB_NODE_INFORMATION 

  [OUT] strInfoCode		- Display Code

RETURN:

  VOID
*/
VOID CInfoGen::Generate_NodeInformation(PUSB_NODE_INFORMATION usbNodeInfo,
										CString& strInfoCode)
{
	CString buffer;

	do
	{
		if(NULL == usbNodeInfo)
		{
			break;
		}

		GenerateTableSeperator(strInfoCode, _T("USB Node Information"));

		// NodeType
		{
			switch(usbNodeInfo->NodeType)
			{
			case UsbHub:
				buffer = _T("UsbHub");
				break;

			case UsbMIParent:
				buffer = _T("UsbMIParent");
				break;

			default:
				buffer.Format("0x%X", usbNodeInfo->NodeType);
				break;
			}

			GenerateTableEntry(strInfoCode,
				_T("NodeType"),
				buffer);
		}

		// HubInformation
		if(UsbHub == usbNodeInfo->NodeType)
		{

			Generate_HubInformation(
				&usbNodeInfo->u.HubInformation,
				strInfoCode);
		}

		// MiParentInformation
		if(UsbMIParent == usbNodeInfo->NodeType)
		{
			GenerateTableEntry(strInfoCode,
				_T("NumberOfInterfaces"),
				(ULONG)usbNodeInfo->u.MiParentInformation.NumberOfInterfaces);
		}
		
		GenerateTableSeperatorEpilog(strInfoCode);
	}
	while(FALSE);
}

/*
DESCRIPTION:

  Generates Display Code to display Urb Info Table for
  _USB_NODE_CONNECTION_INFORMATION 

ARGUMENTS:

  [IN]  usbNodeConnInfo		- Points to _USB_NODE_CONNECTION_INFORMATION 

  [IN]  usbNodeConnInfoSize - Size of the usb node connection information struct

  [OUT] strInfoCode			- Display Code

RETURN:

  VOID
*/
VOID CInfoGen::Generate_NodeConnectionInformation(
									PUSB_NODE_CONNECTION_INFORMATION usbNodeConnInfo,
									ULONG usbNodeConnInfoSize,
									CString& strInfoCode)
{
	CString buffer;
	ULONG_PTR bufferEndAddress = NULL;

	do
	{
		if(NULL == usbNodeConnInfo)
		{
			break;
		}

		bufferEndAddress = (ULONG_PTR)usbNodeConnInfo + usbNodeConnInfoSize;

		GenerateTableSeperator(strInfoCode, _T("Connection Information"));

		GenerateTableEntry(strInfoCode,
			_T("ConnectionIndex"),
			(ULONG)usbNodeConnInfo->ConnectionIndex);

		GenerateTableEntry(strInfoCode,
			_T("CurrentConfigurationValue"),
			(ULONG)usbNodeConnInfo->CurrentConfigurationValue);

		// Is Device Low Speed ?
		{
			buffer = (usbNodeConnInfo->LowSpeed) ? _T("TRUE"):_T("FALSE");

			GenerateTableEntry(strInfoCode,
				_T("LowSpeed"),
				buffer);
		}

		// Is Device Hub ?
		{
			buffer = (usbNodeConnInfo->DeviceIsHub) ? _T("TRUE"):_T("FALSE");

			GenerateTableEntry(strInfoCode,
				_T("DeviceIsHub"),
				buffer);
		}

		GenerateTableEntry(strInfoCode,
			_T("DeviceAddress"),
			(ULONG)usbNodeConnInfo->DeviceAddress);

		GenerateTableEntry(strInfoCode,
			_T("NumberOfOpenPipes"),
			(ULONG)usbNodeConnInfo->NumberOfOpenPipes);

		GetUsbConnectionStatusText(usbNodeConnInfo->ConnectionStatus,
			buffer);

		GenerateTableEntry(strInfoCode,
			_T("ConnectionStatus"),
			buffer);

		// TODO:
		// !! WARNING !!
		// Check memory access violation while
		// accessing the pipes

		if(usbNodeConnInfo->NumberOfOpenPipes)
		{
			PUSB_PIPE_INFO pipeInfo = usbNodeConnInfo->PipeList;
			ULONG numPipes = usbNodeConnInfo->NumberOfOpenPipes;

			for(ULONG i = 0; i < numPipes; i++)
			{
				// Check for buffer overrun

				if(((ULONG_PTR)&pipeInfo[i] + sizeof(USB_PIPE_INFO)) > bufferEndAddress)
				{
					break;
				}

				buffer.Format("Pipe #%d", i);
				GenerateTableSeperator(strInfoCode, buffer);

				// Endpoint Descriptor
				
				Generate_EndpointDescriptor(
					&(pipeInfo[i].EndpointDescriptor), 
					strInfoCode);

				GenerateTableSeperatorEpilog(strInfoCode);
			}
		}

		GenerateTableSeperatorEpilog(strInfoCode);

		Generate_DeviceDescriptor(&usbNodeConnInfo->DeviceDescriptor,
			NULL, strInfoCode);
	}
	while(FALSE);
}

/*
DESCRIPTION:

  Generates Display Code to display Urb Info Table for
  _USB_NODE_CONNECTION_INFORMATION_EX 

ARGUMENTS:

  [IN]  usbNodeConnInfoEx	- Points to _USB_NODE_CONNECTION_INFORMATION_EX 

  [IN]  usbNodeConnInfoSize - Size of the usb node connection information struct

  [IN]	stringDesc			- String Descriptor node start

  [OUT] strInfoCode			- Display Code

RETURN:

  VOID
*/
VOID CInfoGen::Generate_NodeConnectionInformationEx(
									PUSB_NODE_CONNECTION_INFORMATION_EX usbNodeConnInfoEx,
									ULONG usbNodeConnInfoSize,
									PSTRING_DESCRIPTOR_NODE stringDesc,
									CString& strInfoCode)
{
	CString buffer;
	ULONG_PTR bufferEndAddress = NULL;

	do
	{
		if(NULL == usbNodeConnInfoEx)
		{
			break;
		}

		bufferEndAddress = (ULONG_PTR)usbNodeConnInfoEx + usbNodeConnInfoSize;

		GenerateTableSeperator(strInfoCode, _T("Connection Information"));

		GenerateTableEntry(strInfoCode,
			_T("ConnectionIndex"),
			(ULONG)usbNodeConnInfoEx->ConnectionIndex);

		GenerateTableEntry(strInfoCode,
			_T("CurrentConfigurationValue"),
			(ULONG)usbNodeConnInfoEx->CurrentConfigurationValue);

		// Code added in V2.7, Dec, 2011
		// Device Speed 
		{
			switch(usbNodeConnInfoEx->Speed)
			{
			case UsbLowSpeed:
				buffer = _T("0x0 (UsbLowSpeed)");
				break;

			case UsbFullSpeed:
				buffer = _T("0x1 (UsbFullSpeed)");
				break;

			case UsbHighSpeed:
				buffer = _T("0x2 (UsbHighSpeed)");
				break;

			case UsbSuperSpeed:
				buffer = _T("0x3 (UsbSuperSpeed)");
				break;

			default:
				buffer.Format("0x%X", usbNodeConnInfoEx->Speed);
				break;
			}

			GenerateTableEntry(strInfoCode,
				_T("Speed"),
				buffer);
		}

		// Is Device Hub ?
		{
			buffer = (usbNodeConnInfoEx->DeviceIsHub) ? _T("TRUE"):_T("FALSE");

			GenerateTableEntry(strInfoCode,
				_T("DeviceIsHub"),
				buffer);
		}

		GenerateTableEntry(strInfoCode,
			_T("DeviceAddress"),
			(ULONG)usbNodeConnInfoEx->DeviceAddress);

		GenerateTableEntry(strInfoCode,
			_T("NumberOfOpenPipes"),
			(ULONG)usbNodeConnInfoEx->NumberOfOpenPipes);

		GetUsbConnectionStatusText(usbNodeConnInfoEx->ConnectionStatus,
			buffer);

		GenerateTableEntry(strInfoCode,
			_T("ConnectionStatus"),
			buffer);

		// TODO:
		// !! WARNING !!
		// Check memory access violation while
		// accessing the pipes

		if(usbNodeConnInfoEx->NumberOfOpenPipes)
		{
			PUSB_PIPE_INFO pipeInfo = usbNodeConnInfoEx->PipeList;
			ULONG numPipes = usbNodeConnInfoEx->NumberOfOpenPipes;

			for(ULONG i = 0; i < numPipes; i++)
			{
				// Check for buffer overrun

				if(((ULONG_PTR)&pipeInfo[i] + sizeof(USB_PIPE_INFO)) > bufferEndAddress)
				{
					break;
				}

				buffer.Format("Pipe #%d", i);
				GenerateTableSeperator(strInfoCode, buffer);

				// Endpoint Descriptor
				
				Generate_EndpointDescriptor(
					&(pipeInfo[i].EndpointDescriptor), 
					strInfoCode);

				GenerateTableSeperatorEpilog(strInfoCode);
			}
		}

		GenerateTableSeperatorEpilog(strInfoCode);

		Generate_DeviceDescriptor(&usbNodeConnInfoEx->DeviceDescriptor,
			stringDesc, strInfoCode);
	}
	while(FALSE);
}

/*
DESCRIPTION:

  Generates Display Code to display USBUser Request details for
  USB_USER_REQUEST 

ARGUMENTS:

  [IN]	usbRequest		- Usb UserRequest
  
  [OUT] strInfoCode		- Display Code

  [IN]	nDataLen		- Data length

RETURN:

  VOID
*/
VOID CInfoGen::Generate_UserRequest(PVOID usbRequest, CString& strInfoCode,
									ULONG nDataLen)
{
	CString strBuffer;
	PUSBUSER_REQUEST_HEADER reqHeader;

	reqHeader = (PUSBUSER_REQUEST_HEADER)usbRequest;
	
	switch(reqHeader->UsbUserRequest)
	{
	case USBUSER_GET_CONTROLLER_INFO_0:
		{
			if(nDataLen < sizeof(USBUSER_CONTROLLER_INFO_0))
			{
				break;
			}

			PUSBUSER_CONTROLLER_INFO_0 usbUserControllerInfo = 
				(PUSBUSER_CONTROLLER_INFO_0)usbRequest;

			GenerateTableSeperator(strInfoCode, _T("USBUSER_GET_CONTROLLER_INFO_0"));
			
			PUSB_CONTROLLER_INFO_0 usbControllerInfo = &(usbUserControllerInfo->Info0);

			GenerateTableEntry(strInfoCode, _T("PciVendorId"), usbControllerInfo->PciVendorId);
			GenerateTableEntry(strInfoCode, _T("PciDeviceId"), usbControllerInfo->PciDeviceId);
			GenerateTableEntry(strInfoCode, _T("PciRevision"), usbControllerInfo->PciRevision);
			GenerateTableEntry(strInfoCode, _T("NumberOfRootPorts"), usbControllerInfo->NumberOfRootPorts);

			switch(usbControllerInfo->ControllerFlavor)
			{
			case USB_HcGeneric: 
				strBuffer = _T("USB_HcGeneric");
				break;
			case OHCI_Generic:
				strBuffer = _T("OHCI_Generic");
				break;
			case OHCI_Hydra:
				strBuffer = _T("OHCI_Hydra");
				break;
			case OHCI_NEC:
				strBuffer = _T("OHCI_NEC");
				break;
			case UHCI_Generic:
				strBuffer = _T("UHCI_Generic");
				break;
			case UHCI_Piix4:
				strBuffer = _T("UHCI_Piix4");
				break;
			case UHCI_Piix3:
				strBuffer = _T("UHCI_Piix3");
				break;
			case UHCI_Ich2:
				strBuffer = _T("UHCI_Ich2");
				break;
			case UHCI_Reserved204:
				strBuffer = _T("UHCI_Reserved204 (was ich2_2)");
				break;
			case UHCI_Ich1:
				strBuffer = _T("UHCI_Ich1");
				break;
			case UHCI_VIA:
				strBuffer = _T("UHCI_VIA");
				break;
			case EHCI_Generic:
				strBuffer = _T("EHCI_Generic");
				break;
			case EHCI_NEC:
				strBuffer = _T("EHCI_NEC");
				break;
			case EHCI_Lucent:
				strBuffer = _T("EHCI_Lucent");
				break;
			default:
				strBuffer.Format("0x%X (Unknown)", 
					usbControllerInfo->ControllerFlavor);
				break;
			}

			GenerateTableEntry(strInfoCode, _T("ControllerFlavor"), strBuffer);
			GenerateTableEntry(strInfoCode, _T("HcFeatureFlags"), usbControllerInfo->HcFeatureFlags);

			GenerateTableSeperatorEpilog(strInfoCode);
		}
		break;

	case USBUSER_GET_CONTROLLER_DRIVER_KEY:
		{
			if(nDataLen < sizeof(USBUSER_CONTROLLER_UNICODE_NAME))
			{
				break;
			}

			GenerateTableSeperator(strInfoCode, 
				_T("USBUSER_GET_CONTROLLER_DRIVER_KEY"));

			PUSBUSER_CONTROLLER_UNICODE_NAME usbCtrlUnicodeName = (PUSBUSER_CONTROLLER_UNICODE_NAME)(usbRequest);
			
			GenerateTableEntry(strInfoCode, _T("DriverKey Length"), usbCtrlUnicodeName->UnicodeName.Length);
			GenerateTableEntry(strInfoCode, _T("DriverKey"), usbCtrlUnicodeName->UnicodeName.String);

			GenerateTableSeperatorEpilog(strInfoCode);
		}
		break;

	case USBUSER_PASS_THRU:
		{
			CString strTemp;
			PCHAR pGUID;

			if(nDataLen < sizeof(USBUSER_PASS_THRU_REQUEST))
			{
				break;
			}
	
			GenerateTableSeperator(strInfoCode, _T("USBUSER_PASS_THRU"));

			PUSB_PASS_THRU_PARAMETERS usbPassThru = &(((PUSBUSER_PASS_THRU_REQUEST)usbRequest)->PassThru);

			strBuffer.Empty();

			pGUID = (PCHAR)&usbPassThru->FunctionGUID;

			for(ULONG i = 0; i < sizeof(GUID); i++)
			{
				strTemp.Format("%X ", pGUID[i]);
				strBuffer += strTemp;
			}

			GenerateTableEntry(strInfoCode, _T("FunctionGUID"), strBuffer);
			GenerateTableEntry(strInfoCode, _T("ParameterLength"), usbPassThru->ParameterLength);

			strBuffer.Empty();
			for(ULONG i = 0; i < 4; i++)
			{
				strTemp.Format("0x%X ", usbPassThru->Parameters[i]);
				strBuffer += strTemp;
			}
			GenerateTableEntry(strInfoCode, _T("Parameters"), strBuffer);

			GenerateTableSeperatorEpilog(strInfoCode);
		}
		break;

	case USBUSER_GET_POWER_STATE_MAP:
		{
			if(nDataLen < sizeof(USBUSER_POWER_INFO_REQUEST))
			{
				break;
			}
			   
			GenerateTableSeperator(strInfoCode, _T("USBUSER_GET_POWER_STATE_MAP"));

			PUSB_POWER_INFO usbPowerInfo = &(((PUSBUSER_POWER_INFO_REQUEST)(usbRequest))->PowerInformation);

			GenerateTableEntry(strInfoCode, _T("SystemState"), 
				GetWDMPowerStateText(usbPowerInfo->SystemState));
			GenerateTableEntry(strInfoCode, _T("HcDevicePowerState"), 
				GetWDMPowerStateText(usbPowerInfo->HcDevicePowerState));
			GenerateTableEntry(strInfoCode, _T("HcDeviceWake"), 
				GetWDMPowerStateText(usbPowerInfo->HcDeviceWake));
			GenerateTableEntry(strInfoCode, _T("HcSystemWake"), 
				GetWDMPowerStateText(usbPowerInfo->HcSystemWake));
			GenerateTableEntry(strInfoCode, _T("RhDevicePowerState"), 
				GetWDMPowerStateText(usbPowerInfo->RhDevicePowerState));
			GenerateTableEntry(strInfoCode, _T("RhDeviceWake"), 
				GetWDMPowerStateText(usbPowerInfo->RhDeviceWake));
			GenerateTableEntry(strInfoCode, _T("RhSystemWake"), 
				GetWDMPowerStateText(usbPowerInfo->RhSystemWake));
			GenerateTableEntry(strInfoCode, _T("LastSystemSleepState"), 
				GetWDMPowerStateText(usbPowerInfo->LastSystemSleepState));

			strBuffer = (usbPowerInfo->CanWakeup) ? _T("TRUE"):_T("FALSE");
			GenerateTableEntry(strInfoCode, _T("CanWakeup"), strBuffer);

			strBuffer = (usbPowerInfo->IsPowered) ? _T("TRUE"):_T("FALSE");
			GenerateTableEntry(strInfoCode, _T("IsPowered"), strBuffer);

			GenerateTableSeperatorEpilog(strInfoCode);
		}
		break;

	case USBUSER_GET_BANDWIDTH_INFORMATION:
		{
			if(nDataLen < sizeof(USBUSER_BANDWIDTH_INFO_REQUEST))
			{
				break;
			}

			GenerateTableSeperator(strInfoCode, _T("USBUSER_GET_BANDWIDTH_INFORMATION"));

			PUSB_BANDWIDTH_INFO usbBandwidthInfo = &(((PUSBUSER_BANDWIDTH_INFO_REQUEST)(usbRequest))->BandwidthInformation);

			GenerateTableEntry(strInfoCode, _T("DeviceCount"), 
				usbBandwidthInfo->DeviceCount);
			GenerateTableEntry(strInfoCode, _T("TotalBusBandwidth"), 
				usbBandwidthInfo->TotalBusBandwidth);
			GenerateTableEntry(strInfoCode, _T("Total32secBandwidth"), 
				usbBandwidthInfo->Total32secBandwidth);
			GenerateTableEntry(strInfoCode, _T("AllocedBulkAndControl"), 
				usbBandwidthInfo->AllocedBulkAndControl);
			GenerateTableEntry(strInfoCode, _T("AllocedIso"), 
				usbBandwidthInfo->AllocedIso);
			GenerateTableEntry(strInfoCode, _T("AllocedInterrupt_1ms"), 
				usbBandwidthInfo->AllocedInterrupt_1ms);
			GenerateTableEntry(strInfoCode, _T("AllocedInterrupt_2ms"), 
				usbBandwidthInfo->AllocedInterrupt_2ms);
			GenerateTableEntry(strInfoCode, _T("AllocedInterrupt_4ms"), 
				usbBandwidthInfo->AllocedInterrupt_4ms);
			GenerateTableEntry(strInfoCode, _T("AllocedInterrupt_8ms"),
				usbBandwidthInfo->AllocedInterrupt_8ms);
			GenerateTableEntry(strInfoCode, _T("AllocedInterrupt_16ms"),
				usbBandwidthInfo->AllocedInterrupt_16ms);
			GenerateTableEntry(strInfoCode, _T("AllocedInterrupt_32ms"),
				usbBandwidthInfo->AllocedInterrupt_32ms);

			GenerateTableSeperatorEpilog(strInfoCode);
		}
		break;

	case USBUSER_GET_BUS_STATISTICS_0:
		{
			if(nDataLen < sizeof(USBUSER_BUS_STATISTICS_0_REQUEST))
			{
				break;
			}

			GenerateTableSeperator(strInfoCode, _T("USBUSER_GET_BUS_STATISTICS_0"));

			PUSB_BUS_STATISTICS_0 usbBusStatistics = 
				&(((PUSBUSER_BUS_STATISTICS_0_REQUEST)(usbRequest))->BusStatistics0);

			GenerateTableEntry(strInfoCode, _T("DeviceCount"), 
				usbBusStatistics->DeviceCount);

			strBuffer.Format("%I64X", usbBusStatistics->CurrentSystemTime);
			GenerateTableEntry(strInfoCode, _T("CurrentSystemTime"), strBuffer);

			GenerateTableEntry(strInfoCode, _T("CurrentUsbFrame"), 
				usbBusStatistics->CurrentUsbFrame);
			GenerateTableEntry(strInfoCode, _T("BulkBytes"), 
				usbBusStatistics->BulkBytes);
			GenerateTableEntry(strInfoCode, _T("IsoBytes"), 
				usbBusStatistics->IsoBytes);
			GenerateTableEntry(strInfoCode, _T("InterruptBytes"), 
				usbBusStatistics->InterruptBytes);
			GenerateTableEntry(strInfoCode, _T("ControlDataBytes"), 
				usbBusStatistics->ControlDataBytes);
			GenerateTableEntry(strInfoCode, _T("PciInterruptCount"),
				usbBusStatistics->PciInterruptCount);
			GenerateTableEntry(strInfoCode, _T("HardResetCount"), 
				usbBusStatistics->HardResetCount);
			GenerateTableEntry(strInfoCode, _T("WorkerSignalCount"), 
				usbBusStatistics->WorkerSignalCount);
			GenerateTableEntry(strInfoCode, _T("CommonBufferBytes"), 
				usbBusStatistics->CommonBufferBytes);
			GenerateTableEntry(strInfoCode, _T("WorkerIdleTimeMs"), 
				usbBusStatistics->WorkerIdleTimeMs);

			strBuffer = (usbBusStatistics->RootHubEnabled) ? _T("TRUE"):_T("FALSE");
			GenerateTableEntry(strInfoCode, _T("RootHubEnabled"), strBuffer);

			GenerateTableEntry(strInfoCode, _T("RootHubDevicePowerState"), 
				usbBusStatistics->RootHubDevicePowerState);
			GenerateTableEntry(strInfoCode, _T("NameIndex"), 
				usbBusStatistics->NameIndex);

			GenerateTableSeperatorEpilog(strInfoCode);
		}
		break;

	case USBUSER_GET_ROOTHUB_SYMBOLIC_NAME:
		{
			if(nDataLen < sizeof(USBUSER_CONTROLLER_UNICODE_NAME))			
			{
				break;
			}

			GenerateTableSeperator(strInfoCode, _T("USBUSER_GET_ROOTHUB_SYMBOLIC_NAME"));

			PUSBUSER_CONTROLLER_UNICODE_NAME usbCtrlUnicodeName = (PUSBUSER_CONTROLLER_UNICODE_NAME)(usbRequest);
			
			GenerateTableEntry(strInfoCode, _T("SymbolicName Length"), 
				usbCtrlUnicodeName->UnicodeName.Length);
			GenerateTableEntry(strInfoCode, _T("SymbolicName"), 
				usbCtrlUnicodeName->UnicodeName.String);

			GenerateTableSeperatorEpilog(strInfoCode);
		}
		break;

	case USBUSER_GET_USB_DRIVER_VERSION:
		{
			if(nDataLen < sizeof(USBUSER_GET_DRIVER_VERSION))
			{
				break;
			}
		
			GenerateTableSeperator(strInfoCode, _T("USBUSER_GET_USB_DRIVER_VERSION"));

			PUSB_DRIVER_VERSION_PARAMETERS usbDriverVersion = &(((PUSBUSER_GET_DRIVER_VERSION)(usbRequest))->Parameters);

			GenerateTableEntry(strInfoCode, _T("DriverTrackingCode"), 
				usbDriverVersion->DriverTrackingCode);		
			GenerateTableEntry(strInfoCode, _T("USBDI_Version"), 
				usbDriverVersion->USBDI_Version);
			GenerateTableEntry(strInfoCode, _T("USBUSER_Version"), 
				usbDriverVersion->USBUSER_Version);

			strBuffer = (usbDriverVersion->CheckedPortDriver) ? _T("TRUE"):_T("FALSE");
			GenerateTableEntry(strInfoCode, _T("CheckedPortDriver"), strBuffer);

			strBuffer = (usbDriverVersion->CheckedMiniportDriver) ? _T("TRUE"):_T("FALSE");
			GenerateTableEntry(strInfoCode, _T("CheckedMiniportDriver"), strBuffer);

			GenerateTableEntry(strInfoCode, _T("USB_Version"), 
				usbDriverVersion->USB_Version);

			GenerateTableSeperatorEpilog(strInfoCode);
		}
		break;

	case USBUSER_GET_USB2_HW_VERSION:
		{
			if(nDataLen < sizeof(USBUSER_GET_USB2HW_VERSION))
			{
				break;
			}
			
			GenerateTableSeperator(strInfoCode, _T("USBUSER_GET_USB2_HW_VERSION"));

			PUSB_USB2HW_VERSION_PARAMETERS h2wVersionParams = &(((PUSBUSER_GET_USB2HW_VERSION)(usbRequest))->Parameters);
			
			GenerateTableEntry(strInfoCode, _T("Usb2HwRevision"), 
				h2wVersionParams->Usb2HwRevision);

			GenerateTableSeperatorEpilog(strInfoCode);
		}
		break;

	case USBUSER_USB_REFRESH_HCT_REG:
		{
			if(nDataLen < sizeof(USBUSER_REFRESH_HCT_REG))
			{
				break;
			}
			
			GenerateTableSeperator(strInfoCode, _T("USBUSER_USB_REFRESH_HCT_REG"));

			PUSBUSER_REFRESH_HCT_REG refreshHctReg = 
				(PUSBUSER_REFRESH_HCT_REG)(usbRequest);
			
			GenerateTableEntry(strInfoCode, _T("Flags"), refreshHctReg->Flags);

			GenerateTableSeperatorEpilog(strInfoCode);
		}
		break;

	case USBUSER_OP_SEND_ONE_PACKET:
		{
			CString strTemp;

			if(nDataLen < sizeof(USBUSER_SEND_ONE_PACKET))
			{
				break;
			}
			
			GenerateTableSeperator(strInfoCode, _T("USBUSER_OP_SEND_ONE_PACKET"));

			PPACKET_PARAMETERS packetParams = 
				&(((PUSBUSER_SEND_ONE_PACKET)(usbRequest))->PacketParameters);

			GenerateTableEntry(strInfoCode, _T("DeviceAddress"), 
				packetParams->DeviceAddress);
			GenerateEndpointAddress(packetParams->EndpointAddress, strInfoCode);
			GenerateTableEntry(strInfoCode, _T("MaximumPacketSize"), 
				packetParams->MaximumPacketSize);
			GenerateTableEntry(strInfoCode, _T("Timeout"), 
				packetParams->Timeout);
			GenerateTableEntry(strInfoCode, _T("Flags"), 
				packetParams->Flags);
			GenerateTableEntry(strInfoCode, _T("DataLength"),
				packetParams->DataLength);
			GenerateTableEntry(strInfoCode, _T("HubDeviceAddress"), 
				packetParams->HubDeviceAddress);
			GenerateTableEntry(strInfoCode, _T("PortTTNumber"), 
				packetParams->PortTTNumber);
			GenerateTableEntry(strInfoCode, _T("ErrorCount"), 
				packetParams->ErrorCount);

			GenerateTableEntry(strInfoCode, _T("UsbdStatusCode"), 
				GetUSBDStatusText(packetParams->UsbdStatusCode));

			strBuffer.Empty();
			for(ULONG i = 0; i < 4; i++)
			{
				strTemp.Format("0x%X ", packetParams->Data[i]);
				strBuffer = strBuffer + strTemp;
			}
			GenerateTableEntry(strInfoCode, _T("Data"), strBuffer);

			GenerateTableSeperatorEpilog(strInfoCode);
		}
		break;

	case USBUSER_OP_RAW_RESET_PORT:
		{
			if(nDataLen < sizeof(USBUSER_RAW_RESET_ROOT_PORT))
			{
				break;
			}
		
			GenerateTableSeperator(strInfoCode, _T("USBUSER_OP_RAW_RESET_PORT"));

			PRAW_RESET_PORT_PARAMETERS rawResetParams = 
				&(((PUSBUSER_RAW_RESET_ROOT_PORT)(usbRequest))->Parameters);

			GenerateTableEntry(strInfoCode, _T("PortNumber"), 
				rawResetParams->PortNumber);
			GenerateTableEntry(strInfoCode, _T("PortStatus"), 
				rawResetParams->PortStatus);

			GenerateTableSeperatorEpilog(strInfoCode);
		}
		break;

	case USBUSER_OP_OPEN_RAW_DEVICE:
		{
			if(nDataLen < sizeof(USBUSER_OPEN_RAW_DEVICE))
			{
				break;
			}
			
			GenerateTableSeperator(strInfoCode, _T("USBUSER_OP_OPEN_RAW_DEVICE"));

			PUSB_OPEN_RAW_DEVICE_PARAMETERS openRawDevParams = 
				&(((PUSBUSER_OPEN_RAW_DEVICE)(usbRequest))->Parameters);

			GenerateTableEntry(strInfoCode, _T("PortStatus"),
				openRawDevParams->PortStatus);
			GenerateTableEntry(strInfoCode, _T("MaxPacketEp0"), 
				openRawDevParams->MaxPacketEp0);

			GenerateTableSeperatorEpilog(strInfoCode);
		}
		break;

	case USBUSER_OP_CLOSE_RAW_DEVICE:
		{
			GenerateTableSeperator(strInfoCode, _T("USBUSER_OP_CLOSE_RAW_DEVICE"));
			GenerateTableSeperatorEpilog(strInfoCode);

			// Only 1 reserved member in the structure
		}
		break;

	case USBUSER_OP_SEND_RAW_COMMAND:
		{
			CString strTemp;

			if(nDataLen < sizeof(USBUSER_SEND_RAW_COMMAND))
			{
				break;
			}

			GenerateTableSeperator(strInfoCode, _T("USBUSER_OP_SEND_RAW_COMMAND"));

			PUSB_SEND_RAW_COMMAND_PARAMETERS sendRawCmdParams = 
				&(((PUSBUSER_SEND_RAW_COMMAND)(usbRequest))->Parameters);

			GenerateTableEntry(strInfoCode, _T("Usb_bmRequest"),
				sendRawCmdParams->Usb_bmRequest);
			GenerateTableEntry(strInfoCode, _T("Usb_bRequest"), 
				sendRawCmdParams->Usb_bRequest);
			GenerateTableEntry(strInfoCode, _T("Usb_wVlaue"), 
				sendRawCmdParams->Usb_wVlaue);
			GenerateTableEntry(strInfoCode, _T("Usb_bmRequest"), 
				sendRawCmdParams->Usb_bmRequest);
			GenerateTableEntry(strInfoCode, _T("Usb_wIndex"),
				sendRawCmdParams->Usb_wIndex);
			GenerateTableEntry(strInfoCode, _T("Usb_wLength"), 
				sendRawCmdParams->Usb_wLength);
			GenerateTableEntry(strInfoCode, _T("DeviceAddress"), 
				sendRawCmdParams->DeviceAddress);
			GenerateTableEntry(strInfoCode, _T("MaximumPacketSize"), 
				sendRawCmdParams->MaximumPacketSize);
			GenerateTableEntry(strInfoCode, _T("Timeout"),
				sendRawCmdParams->Timeout);
			GenerateTableEntry(strInfoCode, _T("DataLength"), 
				sendRawCmdParams->DataLength);
			
			GenerateTableEntry(strInfoCode, _T("UsbdStatusCode"), 
				GetUSBDStatusText(sendRawCmdParams->UsbdStatusCode));

			strBuffer.Empty();
			for(ULONG i = 0; i < 4; i++)
			{
				strTemp.Format("0x%X ", sendRawCmdParams->Data[i]);
				strBuffer = strBuffer + strTemp;
			}
			GenerateTableEntry(strInfoCode, _T("Data"), strBuffer);

			GenerateTableSeperatorEpilog(strInfoCode);
		}
		break;

	case USBUSER_SET_ROOTPORT_FEATURE:
	case USBUSER_CLEAR_ROOTPORT_FEATURE:
		{
			if(nDataLen < sizeof(USBUSER_ROOTPORT_FEATURE_REQUEST))
			{
				break;
			}

			if(reqHeader->UsbUserRequest == USBUSER_SET_ROOTPORT_FEATURE)
			{
				GenerateTableSeperator(strInfoCode, 
					_T("USBUSER_SET_ROOTPORT_FEATURE"));
			}
			else
			{
				GenerateTableSeperator(strInfoCode, 
					_T("USBUSER_SET_ROOTPORT_FEATURE"));
			}

			PRAW_ROOTPORT_FEATURE rawRootPortFeature =
				&(((PUSBUSER_ROOTPORT_FEATURE_REQUEST)(usbRequest))->Parameters);

			GenerateTableEntry(strInfoCode, _T("PortNumber"), 
				rawRootPortFeature->PortNumber);
			GenerateTableEntry(strInfoCode, _T("PortFeature"), 
				rawRootPortFeature->PortFeature);
			GenerateTableEntry(strInfoCode, _T("PortStatus"), 
				rawRootPortFeature->PortStatus);

			GenerateTableSeperatorEpilog(strInfoCode);
		}
		break;

	case USBUSER_GET_ROOTPORT_STATUS:
		{
			if(nDataLen < sizeof(USBUSER_ROOTPORT_PARAMETERS))
			{
				break;
			}

			GenerateTableSeperator(strInfoCode, _T("USBUSER_GET_ROOTPORT_STATUS"));

			PRAW_ROOTPORT_PARAMETERS rawRootPortParams = 
				&(((PUSBUSER_ROOTPORT_PARAMETERS)(usbRequest))->Parameters);

			GenerateTableEntry(strInfoCode, _T("PortNumber"), 
				rawRootPortParams->PortNumber);
			GenerateTableEntry(strInfoCode, _T("PortStatus"), 
				rawRootPortParams->PortStatus);

			GenerateTableSeperatorEpilog(strInfoCode);
		}		
		break;

	case USBUSER_INVALID_REQUEST:
		GenerateTableSeperator(strInfoCode, _T("USBUSER_INVALID_REQUEST"));
		GenerateTableSeperatorEpilog(strInfoCode);
		break;

	case USBUSER_OP_MASK_DEVONLY_API:
		GenerateTableSeperator(strInfoCode, _T("USBUSER_OP_MASK_DEVONLY_API"));
		GenerateTableSeperatorEpilog(strInfoCode);
		break;

	case USBUSER_OP_MASK_HCTEST_API:
		GenerateTableSeperator(strInfoCode, _T("USBUSER_OP_MASK_HCTEST_API"));
		GenerateTableSeperatorEpilog(strInfoCode);
		break;

	default:
		break;
	}
}

/*
DESCRIPTION:

  Generates Display Code to display Urb Info Table for
  _USB_DESCRIPTOR_REQUEST 

ARGUMENTS:

  [IN]	logData			- Points to LOG_DATA
  
  [IN]  usbNodeConnInfo	- Points to _USB_DESCRIPTOR_REQUEST  

  [OUT] strInfoCode		- Display Code

RETURN:

  VOID
*/
VOID CInfoGen::Generate_DescriptorRequest(PLOG_DATA logData, 
										  PUSB_DESCRIPTOR_REQUEST usbDescriptorRequest,
										  CString& strInfoCode)
{
	CString buffer, temp;

	do
	{
		if(NULL == usbDescriptorRequest)
		{
			break;
		}

		GenerateTableSeperator(strInfoCode, _T("Descriptor Request"));

		GenerateTableEntry(strInfoCode,
			_T("ConnectionIndex"),
			(ULONG)usbDescriptorRequest->ConnectionIndex);

		// Setup Packet
		{
			GenerateTableSeperator(strInfoCode, _T("Setup Packet"));

			Generate_SetupPacket(logData,
				&usbDescriptorRequest->SetupPacket.bmRequest,
				&usbDescriptorRequest->SetupPacket.bRequest,
				&usbDescriptorRequest->SetupPacket.wValue,
				&usbDescriptorRequest->SetupPacket.wIndex,
				&usbDescriptorRequest->SetupPacket.wLength,
				strInfoCode);

			GenerateTableSeperatorEpilog(strInfoCode);
		}

		// Data
		{
			USHORT dataLen = usbDescriptorRequest->SetupPacket.wLength;

			if(dataLen)
			{
				GenerateTableSeperator(strInfoCode, _T("Data"));
			}

			// Clean 

			buffer.Empty();

			for(USHORT i=0; i < dataLen; i++)
			{
				// Check validity of Data

				if(m_addressLimit && 
					(&usbDescriptorRequest->Data[i] >= m_addressLimit)
				  )
				{
					break;
				}

				temp.Format("0x%X ", usbDescriptorRequest->Data[i]);

				buffer = buffer + temp;
			}

			GenerateTableEntry(strInfoCode,
				_T("Data"),
				buffer);

			if(dataLen)
			{
				GenerateTableSeperatorEpilog(strInfoCode);
			}
		}

		GenerateTableSeperatorEpilog(strInfoCode);
	}
	while(FALSE);
}

/*
DESCRIPTION:

  Generates Display Code to display Urb Info Table for
  _HCD_STAT_INFORMATION_1 

ARGUMENTS:

  [IN]  hcdStatInfo1	- Points to _HCD_STAT_INFORMATION_1 

  [OUT] strInfoCode		- Display Code

RETURN:

  VOID
*/
VOID CInfoGen::Generate_HCDStatInfo1(PHCD_STAT_INFORMATION_1 hcdStatInfo1,
									 CString& strInfoCode)
{
	do
	{
		if(NULL == hcdStatInfo1)
		{
			break;
		}

		GenerateTableEntry(strInfoCode, 
			_T("ResetCounters"),
			(ULONG)hcdStatInfo1->ResetCounters);

		GenerateTableEntry(strInfoCode, 
			_T("TimeRead.HighPart"),
			(ULONG)hcdStatInfo1->TimeRead.HighPart);

		GenerateTableEntry(strInfoCode, 
			_T("TimeRead.LowPart"),
			(ULONG)hcdStatInfo1->TimeRead.LowPart);

		Generate_HCDStatCounters(&hcdStatInfo1->Counters, strInfoCode);

	}
	while(FALSE);
}

/*
DESCRIPTION:

  Generates Display Code to display Urb Info Table for
  _HCD_STAT_INFORMATION_2 

ARGUMENTS:

  [IN]  hcdStatInfo2	- Points to _HCD_STAT_INFORMATION_2 

  [OUT] strInfoCode		- Display Code

RETURN:

  VOID
*/
VOID CInfoGen::Generate_HCDStatInfo2(PHCD_STAT_INFORMATION_2 hcdStatInfo2,
									 CString& strInfoCode)
{
	do
	{
		if(NULL == hcdStatInfo2)
		{
			break;
		}

		GenerateTableEntry(strInfoCode, 
			_T("ResetCounters"),
			(ULONG)hcdStatInfo2->ResetCounters);

		GenerateTableEntry(strInfoCode, 
			_T("TimeRead.HighPart"),
			(ULONG)hcdStatInfo2->TimeRead.HighPart);

		GenerateTableEntry(strInfoCode, 
			_T("TimeRead.LowPart"),
			(ULONG)hcdStatInfo2->TimeRead.LowPart);

		GenerateTableEntry(strInfoCode, 
			_T("LockedMemoryUsed"),
			(ULONG)hcdStatInfo2->LockedMemoryUsed);

		Generate_HCDStatCounters(&hcdStatInfo2->Counters, strInfoCode);

		Generate_HCDIsoStatCounters(&hcdStatInfo2->IsoCounters, strInfoCode);
	}
	while(FALSE);
}

/*
DESCRIPTION:

  Generates Display Code to display Urb Info Table for
  _HCD_STAT_COUNTERS 

ARGUMENTS:

  [IN]  hcdStatCounters	- Points to _HCD_STAT_COUNTERS 

  [OUT] strInfoCode		- Display Code

RETURN:

  VOID
*/
VOID CInfoGen::Generate_HCDStatCounters(PHCD_STAT_COUNTERS hcdStatCounters,
										CString& strInfoCode)
{
	do
	{
		if(NULL == hcdStatCounters)
		{
			break;
		}

		GenerateTableSeperator(strInfoCode, _T("HCD_STAT_COUNTERS"));

		GenerateTableEntry(strInfoCode,
			_T("BytesTransferred"),
			(ULONG)hcdStatCounters->BytesTransferred);

		GenerateTableEntry(strInfoCode,
			_T("IsoMissedCount"),
			(ULONG)hcdStatCounters->IsoMissedCount);

		GenerateTableEntry(strInfoCode,
			_T("DataOverrunErrorCount"),
			(ULONG)hcdStatCounters->DataOverrunErrorCount);

		GenerateTableEntry(strInfoCode,
			_T("CrcErrorCount"),
			(ULONG)hcdStatCounters->CrcErrorCount);

		GenerateTableEntry(strInfoCode,
			_T("ScheduleOverrunCount"),
			(ULONG)hcdStatCounters->ScheduleOverrunCount);

		GenerateTableEntry(strInfoCode,
			_T("TimeoutErrorCount"),
			(ULONG)hcdStatCounters->TimeoutErrorCount);

		GenerateTableEntry(strInfoCode,
			_T("InternalHcErrorCount"),
			(ULONG)hcdStatCounters->InternalHcErrorCount);

		GenerateTableEntry(strInfoCode,
			_T("BufferOverrunErrorCount"),
			(ULONG)hcdStatCounters->BufferOverrunErrorCount);

		GenerateTableEntry(strInfoCode,
			_T("SWErrorCount"),
			(ULONG)hcdStatCounters->SWErrorCount);

		GenerateTableEntry(strInfoCode,
			_T("StallPidCount"),
			(ULONG)hcdStatCounters->StallPidCount);

		GenerateTableEntry(strInfoCode,
			_T("PortDisableCount"),
			(ULONG)hcdStatCounters->PortDisableCount);

		GenerateTableSeperatorEpilog(strInfoCode);
	}
	while(FALSE);
}

/*
DESCRIPTION:

  Generates Display Code to display Urb Info Table for
  _HCD_ISO_STAT_COUNTERS 

ARGUMENTS:

  [IN]  hcdIsoStatCounters	- Points to _HCD_ISO_STAT_COUNTERS 

  [OUT] strInfoCode		- Display Code

RETURN:

  VOID
*/
VOID CInfoGen::Generate_HCDIsoStatCounters(PHCD_ISO_STAT_COUNTERS hcdIsoStatCounters,
										   CString& strInfoCode)
{
	do
	{
		if(NULL == hcdIsoStatCounters)
		{
			break;
		}

		GenerateTableSeperator(strInfoCode, _T("HCD_ISO_STAT_COUNTERS"));

		GenerateTableEntry(strInfoCode,
			_T("LateUrbs"),
			(ULONG)hcdIsoStatCounters->LateUrbs);

		GenerateTableEntry(strInfoCode,
			_T("DoubleBufferedPackets"),
			(ULONG)hcdIsoStatCounters->DoubleBufferedPackets);

		GenerateTableEntry(strInfoCode,
			_T("TransfersCF_5ms"),
			(ULONG)hcdIsoStatCounters->TransfersCF_5ms);

		GenerateTableEntry(strInfoCode,
			_T("TransfersCF_2ms"),
			(ULONG)hcdIsoStatCounters->TransfersCF_2ms);

		GenerateTableEntry(strInfoCode,
			_T("TransfersCF_1ms"),
			(ULONG)hcdIsoStatCounters->TransfersCF_1ms);

		GenerateTableEntry(strInfoCode,
			_T("MaxInterruptLatency"),
			(ULONG)hcdIsoStatCounters->MaxInterruptLatency);

		GenerateTableEntry(strInfoCode,
			_T("BadStartFrame"),
			(ULONG)hcdIsoStatCounters->BadStartFrame);

		GenerateTableEntry(strInfoCode,
			_T("IsoPacketNotAccesed"),
			(ULONG)hcdIsoStatCounters->IsoPacketNotAccesed);

		GenerateTableEntry(strInfoCode,
			_T("IsoPacketHWError"),
			(ULONG)hcdIsoStatCounters->IsoPacketHWError);

		GenerateTableEntry(strInfoCode,
			_T("SmallestUrbPacketCount"),
			(ULONG)hcdIsoStatCounters->SmallestUrbPacketCount);

		GenerateTableEntry(strInfoCode,
			_T("LargestUrbPacketCount"),
			(ULONG)hcdIsoStatCounters->LargestUrbPacketCount);

		GenerateTableEntry(strInfoCode,
			_T("IsoCRC_Error"),
			(ULONG)hcdIsoStatCounters->IsoCRC_Error);

		GenerateTableEntry(strInfoCode,
			_T("IsoOVERRUN_Error"),
			(ULONG)hcdIsoStatCounters->IsoOVERRUN_Error);

		GenerateTableEntry(strInfoCode,
			_T("IsoINTERNAL_Error"),
			(ULONG)hcdIsoStatCounters->IsoINTERNAL_Error);

		GenerateTableEntry(strInfoCode,
			_T("IsoUNKNOWN_Error"),
			(ULONG)hcdIsoStatCounters->IsoUNKNOWN_Error);

		GenerateTableEntry(strInfoCode,
			_T("IsoBytesTransferred"),
			(ULONG)hcdIsoStatCounters->IsoBytesTransferred);

		GenerateTableEntry(strInfoCode,
			_T("LateMissedCount"),
			(ULONG)hcdIsoStatCounters->LateMissedCount);

		GenerateTableEntry(strInfoCode,
			_T("HWIsoMissedCount"),
			(ULONG)hcdIsoStatCounters->HWIsoMissedCount);

		GenerateTableSeperatorEpilog(strInfoCode);
	}
	while(FALSE);
}

/*
DESCRIPTION:

  Generates string to be displayed in the 
  header of the Info View

ARGUMENTS:

  [IN] logData		- Points to LOG_DATA

  [OUT] strHeader	- Header string

RETURN:

  VOID
*/
VOID CInfoGen::GetHeaderString(PLOG_DATA logData, CString& strHeader)
{
	BOOL isInternalUsbIoctl = FALSE;
	BOOL isUserModeUsbIoctl = FALSE;
	CString strMNText;

	do
	{
		// Clear
		strHeader.Empty();

		if(logData->urbPresent)
		{
			// URB
			strHeader = GetURBFunctionText(logData);
		}
		else
		{
			// Internal USB IOCTL
			isInternalUsbIoctl = GetInternalUsbIoctlText(logData, strHeader);

			if(isInternalUsbIoctl)
			{
				break;
			}

			// UserMode Usb IOCTL
			isUserModeUsbIoctl = GetUserModeUsbIoctlText(logData, strHeader);

			if(isUserModeUsbIoctl)
			{
				break;
			}

			// Normal IRP
			strHeader = GetIrpMJText(logData);
			strMNText = GetIrpMNText(logData);

			if("UNKNOWN" != strMNText)
			{
				strHeader += _T(" \\ ") + strMNText;
			}
		}

	}while(FALSE);
}

/*
DESCRIPTION:

  Generates Display Code to generate header

ARGUMENTS:

  [OUT] strInfoCode - Display Code

  [IN] strHeader	- Header string

RETURN:

  VOID
*/
VOID CInfoGen::GenerateHeaderCode(CString &strInfoCode, CString strHeader)
{

	if(INFOGEN_STYLE_HTML == m_nStyle)
	{

	#ifdef USE_INFOBG
		// Background bitmap
		strInfoCode = _T("\
			<BODY BACKGROUND=\"res://UsbTrace.exe/#2/#151\">");
	#endif

	#ifdef USE_INFOICON
		// Information Icon
		strInfoCode = _T("\
			<IMG SRC=\"res://UsbTrace.exe/#2/#154\">");
	#endif

	#ifdef USE_HEADER_TABLE
		// Header Prolog
		strInfoCode += _T("<CENTER>"
			"<TABLE WIDTH=\"100%\" BORDER=\"0\" CELLPADDING=\"10\" CELLSPACING=\"10\" STYLE=\"page-break-before: always\">"
				"<COL WIDTH=\"256*\">"
				"<THEAD>"
					"<TR>"
						"<TD WIDTH=\"100%\" BGCOLOR=\"#99ccff\">"
							"<P ALIGN=CENTER><B><FONT COLOR=\"#3366CC\" FACE=\"Arial, sans-serif\"><FONT SIZE=\"4\">");
	#else
		// Header Prolog
		strInfoCode += _T("<P ALIGN=CENTER><B><FONT COLOR=\"#3366CC\" FACE=\"Arial, sans-serif\"><FONT SIZE=\"4\">");
	#endif
						
		// Header Text
		strInfoCode += strHeader;

	#ifdef USE_HEADER_TABLE
		// Header Epilog
		strInfoCode += _T("</FONT></FONT></B></P><HR>"
						"</TD>"
					"</TR>"
				"</THEAD>"
			"</TABLE>"
		"</CENTER><HR>");
	#else
		// Header Epilog
		strInfoCode += _T("</FONT></FONT></B></P><HR>");
	#endif
	}
	else if(INFOGEN_STYLE_TOOLTIPS == m_nStyle)
	{
		// Header Text

		strInfoCode = _T("<b><font color=\"#900000\">") + strHeader + _T("</font></b><br>");
	}
	else if(INFOGEN_STYLE_XML == m_nStyle)
	{
		strInfoCode = _T("<LogType>") + strHeader + _T("</LogType>");
	}
	else if(INFOGEN_STYLE_TEXT == m_nStyle)
	{
		strInfoCode = strHeader + "\r\n";
	}
}

/*
DESCRIPTION:

  Generates Display Code for Info Table Prolog

ARGUMENTS:

  [OUT] strInfoCode		- Display Code

  [IN]  column1Label	- Label of first column

  [IN]  column2Label	- Label of second column

RETURN:

  VOID
*/
VOID CInfoGen::GenerateTableProlog(CString& strInfoCode, 
								   CString column1Label,
								   CString column2Label)
{
	if(INFOGEN_STYLE_HTML == m_nStyle)
	{
		strInfoCode += _T("<CENTER>"
		"<TABLE WIDTH=\"100%\" BORDER=\"1\" CELLPADDING=\"4\" CELLSPACING=\"0\" STYLE=\"page-break-before: always\">"
			"<COL WIDTH=\"128*\">"
			"<COL WIDTH=\"128*\">"
			"<THEAD>"
				"<TR>"
					"<TH WIDTH=\"50%\" BGCOLOR=\"#00335C\">"
						"<P><FONT FACE=\"Arial, sans-serif\" color=\"#FFFFFF\"><FONT SIZE=\"3\">");

		// Column 1 Label
		strInfoCode += column1Label;

		strInfoCode += _T("</FONT></FONT></P>"
					"</TH>"
					"<TH WIDTH=\"50%\" BGCOLOR=\"#00335C\">"
						"<P><FONT FACE=\"Arial, sans-serif\" color=\"#FFFFFF\"><FONT SIZE=\"3\">");

		// Column 2 Label
		strInfoCode += column2Label;

		strInfoCode += _T("</FONT></FONT></P>"
					"</TH>"
				"</TR>"
			"</THEAD>"
		"<TBODY>");
	}
	else if(INFOGEN_STYLE_TOOLTIPS == m_nStyle)
	{
		strInfoCode += _T("<br>");
	}
	else if(INFOGEN_STYLE_TEXT == m_nStyle)
	{
		strInfoCode += "\r\n";
	}
}

/*
DESCRIPTION:

  Generates Display Code for Info Table Entry

ARGUMENTS:

  [OUT] strInfoCode		- Display Code

  [IN]  column1Label	- Label of first column

  [IN]  column2Label	- Label of second column

RETURN:

  VOID
*/
VOID CInfoGen::GenerateTableEntry(CString& strInfoCode, 
								  CString column1Label,
								  CString column2Label)
{
	if(INFOGEN_STYLE_HTML == m_nStyle)
	{
		strInfoCode += _T("<TR>"
			"<TD WIDTH=\"50%\" BGCOLOR=\"#D3E5FA\">"
				"<P ALIGN=CENTER><FONT FACE=\"Arial, sans-serif\"><FONT SIZE=\"3\"><B>");

		// Column 1 Label
		strInfoCode += column1Label;

		strInfoCode += _T("</B></FONT></FONT></P>"
			"</TD>"
			"<TD WIDTH=\"50%\" BGCOLOR=\"#D3E5FA\">"
				"<P ALIGN=CENTER><FONT FACE=\"Arial, sans-serif\"><FONT SIZE=\"3\">");

		// Column 2 Label
		strInfoCode += column2Label;

		strInfoCode += _T("</FONT></FONT></P>"
			"</TD>"
		"</TR>");
	}
	else if(INFOGEN_STYLE_TOOLTIPS == m_nStyle)
	{
		// Column 1 Label
		strInfoCode += _T("<b><font color=\"#000090\">") + column1Label + _T(" : </font>");

		// Column 2 Label
		strInfoCode += column2Label + _T("</b><br>");
	}
	else if(INFOGEN_STYLE_XML == m_nStyle)
	{
		strInfoCode += _T("<Param><Name>") + column1Label + _T("</Name>");
		strInfoCode += _T("<Value>") + column2Label + _T("</Value></Param>");
	}
	else if(INFOGEN_STYLE_TEXT == m_nStyle)
	{
		strInfoCode += column1Label + ": " + column2Label + "\r\n";
	}
}

/*
DESCRIPTION:

  Generates Display Code for Info Table Entry

ARGUMENTS:

  [OUT] strInfoCode		- Display Code

  [IN]  column1Label	- Label of first column

  [IN]  column2Value	- Value of the second column

RETURN:

  VOID
*/
VOID CInfoGen::GenerateTableEntry(CString& strInfoCode, 
								  CString column1Label,
								  ULONG_PTR column2Value)
{
	CString column2Label;

	column2Label.Format("0x%IX", column2Value);

	GenerateTableEntry(strInfoCode, column1Label, column2Label);
}

/*
DESCRIPTION:

  Generates Display Code for Info Table Seperator

ARGUMENTS:

  [OUT] strInfoCode - Display Code

  [IN]  sepLabel	- Seperator label

RETURN:

  VOID
*/
VOID CInfoGen::GenerateTableSeperator(CString& strInfoCode, CString sepLabel)
{
	if(INFOGEN_STYLE_HTML == m_nStyle)
	{
		strInfoCode += _T("<TR>"
			"<TD COLSPAN=\"2\" WIDTH=\"100%\" BGCOLOR=\"#00335C\">"
				"<P ALIGN=CENTER><B><FONT FACE=\"Arial, sans-serif\" color=\"#FFFFFF\"><FONT SIZE=\"3\">");

		// Seperator Label
		strInfoCode += sepLabel;

		strInfoCode += _T("</FONT></FONT></B></P>"
			"</TD>"
		"</TR>");
	}
	else if(INFOGEN_STYLE_TOOLTIPS == m_nStyle)
	{
		// Seperator Label

		strInfoCode += _T("<br><b><font color=\"#900000\">") + sepLabel + _T("</font></b><br>");
	}
	else if(INFOGEN_STYLE_XML == m_nStyle)
	{
		strInfoCode += _T("<Group Type=\"") + sepLabel + _T("\">");
	}
	else if(INFOGEN_STYLE_TEXT == m_nStyle)
	{
		strInfoCode += "\r\n" + sepLabel + "\r\n";
	}
}

/*
DESCRIPTION:

  Generates Display Code for Info Table Seperator Epilog

ARGUMENTS:

  [OUT] strInfoCode - Display Code

RETURN:

  VOID
*/
VOID CInfoGen::GenerateTableSeperatorEpilog(CString& strInfoCode)
{
	if(INFOGEN_STYLE_XML == m_nStyle)
	{
		strInfoCode += _T("</Group>");
	}
}

/*
DESCRIPTION:

  Generates Display Code for Info Table Epilog

ARGUMENTS:

  [OUT] strInfoCode - Display Code

RETURN:

  VOID
*/
VOID CInfoGen::GenerateTableEpilog(CString& strInfoCode)
{
	if(INFOGEN_STYLE_HTML == m_nStyle)
	{
		strInfoCode += _T("</TBODY>"
			"</TABLE>"
		"</CENTER>");
	}
	else if(INFOGEN_STYLE_TEXT == m_nStyle)
	{
		strInfoCode += "\r\n";
	}
}

/*
DESCRIPTION:

  Generates space for seperation between tables

ARGUMENTS:

  [OUT] strInfoCode - Display Code

RETURN:

  VOID
*/
VOID CInfoGen::GenerateSpaceCode(CString& strInfoCode)
{
	if(INFOGEN_STYLE_HTML == m_nStyle)
	{
		strInfoCode += _T("<P><BR></P>");
	}
	else if(INFOGEN_STYLE_TEXT == m_nStyle)
	{
		strInfoCode += "\r\n";
	}
}

/*
DESCRIPTION:

  Generate html code for displaying data buffer 
  in tooltip

ARGUMENTS:

  [IN] logData		- Points to LOG_DATA

  [OUT] strInfoCode - Display Code

RETURN:

  VOID
*/
VOID CInfoGen::AddBufferCode(PLOG_DATA logData, CString& strInfoCode)
{
	CString strData;
	PVOID bufferPtr = NULL;
	USHORT urbSize = 0;
	ULONG i;

	do
	{
		if(NULL == logData)
		{
			break;
		}
		
		if(logData->urbPresent)
		{
			urbSize = logData->urbHeader.Length;
		}
		else
		{
			urbSize = sizeof(struct _URB_HEADER);
		}

		if(logData->bufferLen && logData->displayBuffer)
		{
			strData = "";

			bufferPtr = (PVOID)((PUCHAR)&(logData->urbHeader) + urbSize);

			for(i=0; (i < logData->bufferLen); i++)
			{
				// Display only 10 bytes of data in tooltips

				if((i >= 10) && (INFOGEN_STYLE_TOOLTIPS == m_nStyle))
				{
					break;
				}					

				strData += g_strHexHash[((PUCHAR)bufferPtr)[i]] + ' ';
			}

			if(INFOGEN_STYLE_TOOLTIPS == m_nStyle)
			{
				// Display data 
				// Only a maximum of 10 bytes are displayed.
				// Complete buffer can be viewed only in the buffer view.

				strInfoCode += _T("<b><font color=\"#000090\"><br>Data : </font><font color=\"#900090\">");

				strInfoCode += strData;

				if(i < logData->bufferLen)
				{
					strInfoCode += _T("...</font></b><font color=\"#000090\">(click and see buffer)</font>");
				}
				else
				{
					strInfoCode += _T("</font></b>");
				}
			}
			else if(INFOGEN_STYLE_HTML == m_nStyle)
			{
				strInfoCode += "<BR>";
				GenerateTableProlog(strInfoCode, "Parameter", "Value");
				{
					strData = "<b><font color=\"#000090\">" + strData + "</font></b>";
					GenerateTableEntry(strInfoCode, "Data", strData);
				}
				GenerateTableEpilog(strInfoCode);
			}
			else if(INFOGEN_STYLE_XML == m_nStyle)
			{
				strInfoCode += _T("<Data>") + strData + _T("</Data>");
			}
			else if(INFOGEN_STYLE_TEXT == m_nStyle)
			{
				strInfoCode += "** Data **\r\n" + strData + "\r\n\r\n";
			}
		}

	}while(FALSE);
}

/*
DESCRIPTION:

  Generates Display Code to display Urb Info Table for
  USB_SUPERSPEED_ENDPOINT_COMPANION_DESCRIPTOR

ARGUMENTS:

  [IN]  usbSuperSpeedCompaniorDescriptor	- Points to USB_SUPERSPEED_ENDPOINT_COMPANION_DESCRIPTOR

  [IN]	endpointType						- Endpoint type

  [OUT] strInfoCode							- Display Code

RETURN:

  VOID
*/
void CInfoGen::Generate_SuperspeedEndpointCompanionDescriptor(
	PUSB_SUPERSPEED_ENDPOINT_COMPANION_DESCRIPTOR usbSuperSpeedCompaniorDescriptor, 
	UCHAR endpointType,
	CString& strInfoCode)
{
	CString buffer;
	char strBuf[MAX_PATH];

	GenerateTableSeperator(strInfoCode, _T("SuperSpeed Endpoint Companion Descriptor"));
	{
		// bLength
		GenerateTableEntry(strInfoCode,
			_T("bLength"),
			usbSuperSpeedCompaniorDescriptor->bLength);

		// bMaxBurst
		GenerateTableEntry(strInfoCode,
			_T("bMaxBurst"),
			usbSuperSpeedCompaniorDescriptor->bMaxBurst);

		// bmAttributes
		{
			buffer.Format("0x%X", usbSuperSpeedCompaniorDescriptor->bmAttributes);
			buffer += _T(" (");
			
			if(USB_ENDPOINT_TYPE_BULK == endpointType)
			{
				sprintf_s(strBuf, MAX_PATH, _T("%d"), usbSuperSpeedCompaniorDescriptor->bmAttributes & 0x1F);
				buffer += _T("MaxStreams : ");
				buffer += strBuf;
			}
			else if((USB_ENDPOINT_TYPE_CONTROL == endpointType) || \
				(USB_ENDPOINT_TYPE_INTERRUPT == endpointType))
			{
				buffer += _T("Reserved");
			}
			else if(USB_ENDPOINT_TYPE_ISOCHRONOUS == endpointType)
			{
				sprintf_s(strBuf, MAX_PATH, _T("%d"), usbSuperSpeedCompaniorDescriptor->bmAttributes & 0x3);
				buffer += _T("Mult :");
				buffer += strBuf;				
			}
			else
			{
				buffer += _T("Unknown value");
			}
			
			buffer += _T(")");

			GenerateTableEntry(strInfoCode,
				_T("bmAttributes"),
				buffer);
		}

		// wBytesPerInterval
		GenerateTableEntry(strInfoCode,
			_T("wBytesPerInterval"),
			usbSuperSpeedCompaniorDescriptor->wByesPerInterval);
	}

	GenerateTableSeperatorEpilog(strInfoCode);
}

/*
DESCRIPTION:

  Generates Display Code to display Urb Info Table for
  USB_BOS_DESCRIPTOR.

ARGUMENTS:

  [IN]  usbBosDescriptor	- Points to USB_BOS_DESCRIPTOR

  [OUT] strInfoCode			- Display Code

RETURN:

  VOID
*/
VOID CInfoGen::Generate_BOSDescriptor(PUSB_BOS_DESCRIPTOR usbBosDescriptor, CString& strInfoCode)
{
	GenerateTableSeperator(strInfoCode, _T("Binary Device Object Store(BOS) Descriptor"));
	{
		GenerateTableEntry(strInfoCode,
			_T("bLength"),
			usbBosDescriptor->bLength);

		// wTotalLength
		GenerateTableEntry(strInfoCode,
			_T("wTotalLength"),
			usbBosDescriptor->wTotalLength);

		// bNumDeviceCaps
		GenerateTableEntry(strInfoCode,
			_T("bNumDeviceCaps"),
			usbBosDescriptor->bNumDeviceCaps);
	}
	GenerateTableSeperatorEpilog(strInfoCode);
}

/*
DESCRIPTION:

  Generates Display Code to display Urb Info Table for
  USB_DEVICE_CAPABILITY_DESCRIPTOR.

ARGUMENTS:

  [IN]  usbDeviceCapDescriptor	- Points to USB_DEVICE_CAPABILITY_DESCRIPTOR 

  [OUT] strInfoCode				- Display Code

RETURN:

  VOID
*/
VOID CInfoGen::Generate_DeviceCapabilityDescriptor(
	PUSB_DEVICE_CAPABILITY_DESCRIPTOR usbDeviceCapDescriptor, 
	CString& strInfoCode)
{
	CString strBuffer;

	GenerateTableSeperator(strInfoCode, _T("Device Capability Descriptor"));
	{
		GenerateTableEntry(strInfoCode,
			_T("bLength"),
			usbDeviceCapDescriptor->bLength);

		// bDevCapabilityType
		{
			switch(usbDeviceCapDescriptor->bDevCapabilityType)
			{
			case CAPABILITY_TYPE_WIRELESS_USB:
				strBuffer = _T("0x01 (CAPABILITY_TYPE_WIRELESS_USB)");
				break;

			case CAPABILITY_TYPE_USB20_EXTENSION:
				strBuffer = _T("0x02 (CAPABILITY_TYPE_USB20_EXTENSION)");
				break;

			case CAPABILITY_TYPE_SUPERSPEED_USB:
				strBuffer = _T("0x03 (CAPABILITY_TYPE_SUPERSPEED_USB)");
				break;

			case CAPABILITY_TYPE_CONTAINER_ID:
				strBuffer = _T("0x04 (CAPABILITY_TYPE_CONTAINER_ID)");
				break;

			default:
				strBuffer.Format("0x%X (Unknown Type)", usbDeviceCapDescriptor->bDevCapabilityType);
				break;
			}

			GenerateTableEntry(strInfoCode,
				_T("bDevCapabilityType"),
				strBuffer);
		}

		switch(usbDeviceCapDescriptor->bDevCapabilityType)
		{
		case CAPABILITY_TYPE_WIRELESS_USB:
			{
				// TODO:
			}
			break;

		case CAPABILITY_TYPE_USB20_EXTENSION:
			{
				Generate_USB20ExtensionDescriptor(
					(PUSB20_EXTENSION_DESCRIPTOR)(usbDeviceCapDescriptor), 
					strInfoCode);
			}
			break;

		case CAPABILITY_TYPE_SUPERSPEED_USB:
			{
				Generate_SuperSpeedDevCapDescriptor(
					(PSUPERSPEED_DEVICE_CAPABILITIES_DESCRIPTOR)(usbDeviceCapDescriptor),
					strInfoCode);
			}
			break;

		case CAPABILITY_TYPE_CONTAINER_ID:
			{
				Generate_ContainerIdDescriptor(
					(PCONTAINER_ID_DESCRIPTOR)(usbDeviceCapDescriptor),
					strInfoCode);
			}
			break;

		default:
			break;
		}
	}
	GenerateTableSeperatorEpilog(strInfoCode);
}

/*
DESCRIPTION:

  Generates Display Code to display Urb Info Table for
  USB20_EXTENSION_DESCRIPTOR. 

ARGUMENTS:

  [IN]  usb20ExtensionDescriptor	- Points to USB20_EXTENSION_DESCRIPTOR 

  [OUT] strInfoCode					- Display Code

RETURN:

  VOID
*/
VOID CInfoGen::Generate_USB20ExtensionDescriptor(PUSB20_EXTENSION_DESCRIPTOR usb20ExtensionDescriptor,
												 CString& strInfoCode)
{
	CString strBuffer;

	// bmAttributes

	strBuffer.Format("0x%X (LPM : %d)", usb20ExtensionDescriptor->bmAttributes,
		((usb20ExtensionDescriptor->bmAttributes & 0x2) >> 1));

	GenerateTableEntry(strInfoCode,	_T("bmAttributes"), strBuffer);
}

/*
DESCRIPTION:

  Generates Display Code to display Urb Info Table for
  SUPERSPEED_DEVICE_CAPABILITIES_DESCRIPTOR. 

ARGUMENTS:

  [IN]  superSpeedUsbDevCapDescriptor	- Points to SUPERSPEED_DEVICE_CAPABILITIES_DESCRIPTOR 

  [OUT] strInfoCode						- Display Code

RETURN:

  VOID
*/
VOID CInfoGen::Generate_SuperSpeedDevCapDescriptor(
	PSUPERSPEED_DEVICE_CAPABILITIES_DESCRIPTOR superSpeedUsbDevCapDescriptor, 
	CString& strInfoCode)
{
	CString strBuffer;

	// bmAttributes 

	strBuffer.Format("0x%X (LTM Capable : %d)", superSpeedUsbDevCapDescriptor->bmAttributes,
		((superSpeedUsbDevCapDescriptor->bmAttributes & 0x2) >> 1));

	GenerateTableEntry(strInfoCode, _T("bmAttributes"), strBuffer);

	// wSpeedsSupported
	GenerateTableEntry(strInfoCode,
		_T("wSpeedsSupported"),
		superSpeedUsbDevCapDescriptor->wSpeedsSupported);

	// bFunctionalitySupport
	GenerateTableEntry(strInfoCode,
		_T("bFunctionalitySupport"),
		superSpeedUsbDevCapDescriptor->bFunctionalitySupport);

	// bU1DevExitLat
	GenerateTableEntry(strInfoCode,
		_T("bU1DevExitLat"),
		superSpeedUsbDevCapDescriptor->bU1DevExitLat);

	// wU2DevEXitLat
	GenerateTableEntry(strInfoCode,
		_T("wU2DevEXitLat"),
		superSpeedUsbDevCapDescriptor->wU2DevEXitLat);
}

/*
DESCRIPTION:

  Generates Display Code to display Urb Info Table for
  CONTAINER_ID_DESCRIPTOR. 

ARGUMENTS:

  [IN]  containerIdDescriptor	- Points to CONTAINER_ID_DESCRIPTOR  

  [OUT] strInfoCode				- Display Code

RETURN:

  VOID
*/
VOID CInfoGen::Generate_ContainerIdDescriptor(PCONTAINER_ID_DESCRIPTOR containerIdDescriptor, 
									CString& strInfoCode)
{
	CString strBuffer, strTempBuffer;

	// Container ID
	
	strBuffer.Empty();

	for(int i = 0; i < 16; i++)
	{
		strTempBuffer.Format("0x%X ", containerIdDescriptor->ContainerID[i]);
		strBuffer += strTempBuffer;
	}
	
	GenerateTableEntry(strInfoCode,
		_T("Container ID"),
		strBuffer);
}

/*
DESCRIPTION:

  Get String at the given index from String Descriptor

ARGUMENTS:

  [IN] stringDesc		- String Descriptor start node

  [IN] index			- Index of string to get

  [OUT] stringDescText	- String in Descriptor at given index

RETURN:

  VOID
*/
VOID CInfoGen::GetStringDescriptorText(PSTRING_DESCRIPTOR_NODE stringDesc, UCHAR index,
									CString& stringDescText)
{
	CString strBuffer;
	stringDescText.Format("0x%X ", index);

	while(stringDesc && index)
	{
		if(stringDesc->DescriptorIndex == index)
		{
			int stringLen = 
				stringDesc->StringDescriptor->bLength - offsetof(USB_STRING_DESCRIPTOR, bString);
			WCHAR *pTemp = (WCHAR *)malloc(stringLen + sizeof(WCHAR));

			if(pTemp)
			{
				memset(pTemp, 0, stringLen + sizeof(WCHAR));
				memcpy(pTemp, stringDesc->StringDescriptor->bString, stringLen);				
				CString strTemp(pTemp);

				strBuffer.Format("(0x%X: %s) ", stringDesc->LanguageID, strTemp);
				stringDescText += strBuffer;

				free(pTemp);
			}
		}

		stringDesc = stringDesc->Next;
	}
}

/*
DESCRIPTION:

  Get serial number string of the device

ARGUMENTS:

  [IN] usbDeviceInfo	- Points to USBDEVICEINFO

  [OUT] strSerial		- Serial number string

RETURN:

  VOID
*/
VOID CInfoGen::GetDeviceSerialNumber(PUSBDEVICEINFO usbDeviceInfo, CString &strSerial)
{
	if(usbDeviceInfo && usbDeviceInfo->stringDescs && usbDeviceInfo->connectionInfo)
	{
		GetStringDescriptorText(usbDeviceInfo->stringDescs, 
			usbDeviceInfo->connectionInfo->DeviceDescriptor.iSerialNumber, strSerial);
	}
	else
	{
		strSerial = "0";
	}
}
