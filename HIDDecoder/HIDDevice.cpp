/***************************************************************************
*
* Copyright (C) 2004-2007 SysNucleus
*
* NAME:
*	
*	HIDDevice.cpp
*
* DESCRIPTION:
*
*	Implementation of the CHidDevice Class 
*
*	Wrapper over Microsoft HID APIs
*	
*
* HISTORY: 
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	May 5, 2007	-	1.0		-	Sreejith	-	Initial Version
*
*	Nov 7, 2008	-	1.0.1	-	Dhanya		-	Added HID Class Specific Descriptor 
*												(HID, Report Desc) decoding														
*
****************************************************************************/

#include "stdafx.h"
#include "HidDevice.h"

HANDLE hFileAppLog; 
CFile  *pFileAppLog;
#define UT_APPLOG_FILENAME "hidlog.txt"

CHidDevice::CHidDevice()
{
	// Default constructor

	m_hDeviceHandle = INVALID_HANDLE_VALUE;
	m_pPreparsedData = NULL;
	m_bDeviceDetected = FALSE;

    m_pInputButtonCaps = NULL;
    m_pInputValueCaps = NULL;

    m_pOutputButtonCaps = NULL;
    m_pOutputValueCaps = NULL;

    m_pFeatureButtonCaps = NULL;
    m_pFeatureValueCaps = NULL;

	m_pHidData = NULL;

	CreateAppLogFile();
}

CHidDevice::~CHidDevice()
{
	// Destructor

	CloseDevice();
	CloseAppLogFile();
}

/*
DESCRIPTION:

  Constructor

ARGUMENTS:

  [IN] VendorID			- VID of the device

  [IN] ProductID		- PID of the device

  [IN] SerialNumber		- Serial number of the device

RETURN:

  None
*/
CHidDevice::CHidDevice(unsigned int VendorID, unsigned int ProductID, 
					   CString SerialNumber)
{
	CHidDevice();

	CHidDevice::m_idVendor = VendorID;
	CHidDevice::m_idProduct = ProductID;
	CHidDevice::m_strSerialNumber = SerialNumber;

	FindDevice(VendorID, ProductID, SerialNumber);
}

/*
DESCRIPTION:

  Finds and open an HID device

ARGUMENTS:

  [IN] VendorID			- VID of the device

  [IN] ProductID		- PID of the device

  [IN] SerialNumber		- Serial number of the device

RETURN:

  None
*/
BOOL CHidDevice::FindDevice(unsigned int VendorID, unsigned int ProductID, 
							CString SerialNumber)
{
	CString						CurDeviceSerialNumber;
	TCHAR						SerialNumberBuff[MAX_PATH];
	HIDD_ATTRIBUTES				Attributes;
	SP_DEVICE_INTERFACE_DATA	devInfoData;
	bool						LastDevice = FALSE;
	int							MemberIndex = 0;
	bool						MyDeviceDetected = FALSE; 
	LONG						Result;
	HANDLE						hDevInfo;
	DWORD						Length = 0, Required = 0;
	GUID						HidGuid;				

	UT_LOG("[CHidDevice::FindDevice] enter\n");

	PSP_DEVICE_INTERFACE_DETAIL_DATA detailData = NULL;

	m_hDeviceHandle = NULL;

	CHidDevice::m_idVendor = VendorID;
	CHidDevice::m_idProduct = ProductID;
	CHidDevice::m_strSerialNumber = SerialNumber;

	// Get HID device GUID

	HidD_GetHidGuid(&HidGuid);	

	// Enumerate the HID devices present in the system

	hDevInfo=SetupDiGetClassDevs 
		(&HidGuid, 
		NULL, 
		NULL, 
		DIGCF_PRESENT|DIGCF_INTERFACEDEVICE);

	if(!hDevInfo)
	{
		UT_LOG("[CHidDevice::FindDevice] SetupDiGetClassDevs Failed %X\n", GetLastError());
		return MyDeviceDetected;
	}
		
	devInfoData.cbSize = sizeof(devInfoData);

	// Check through the devices present &
	// check for our device

	MemberIndex = 0;
	LastDevice = FALSE;

	do
	{
		MyDeviceDetected=FALSE;
		
		Result=SetupDiEnumDeviceInterfaces 
			(hDevInfo, 
			0, 
			&HidGuid, 
			MemberIndex, 
			&devInfoData);
		
		if(Result)
		{
			// A device has been detected. Get more information about it.
			//
			// Get the Length value.
			// The call will return with a "buffer too small" 
			// error which can be ignored.

			Result = SetupDiGetDeviceInterfaceDetail 
				(hDevInfo, 
				&devInfoData, 
				NULL, 
				0, 
				&Length, 
				NULL);

			// Allocate memory for the hDevInfo structure, 
			// using the returned Length.

			if(detailData)
			{
				free(detailData);
			}

			detailData = (PSP_DEVICE_INTERFACE_DETAIL_DATA)malloc(Length);

			if(!detailData)
			{
				break;
			}

			// Call again with the correct buffer size
			
			detailData->cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA);

			Result = SetupDiGetDeviceInterfaceDetail(
				hDevInfo, 
				&devInfoData, 
				detailData, 
				Length, 
				&Required, 
				NULL);

			if(!Result)
			{
				UT_LOG("[CHidDevice::FindDevice] SetupDiGetDeviceInterfaceDetail Failed ! %X\n", GetLastError());
				break;
			}

			// Open handle to the device

			m_hDeviceHandle=CreateFile(
				detailData->DevicePath, 
				0, 
				FILE_SHARE_READ|FILE_SHARE_WRITE, 
				(LPSECURITY_ATTRIBUTES)NULL,
				OPEN_EXISTING, 
				0, 
				NULL);

			if(INVALID_HANDLE_VALUE == m_hDeviceHandle)
			{
				UT_LOG("[CHidDevice::FindDevice] CreateFile Failed ! %X\n", GetLastError());
				break;
			}

			// Get device attributes (VID/PID)

			Attributes.Size = sizeof(Attributes);

			Result = HidD_GetAttributes(
				m_hDeviceHandle, 
				&Attributes);

			if(!Result)
			{
				UT_LOG("[CHidDevice::FindDevice] HidD_GetAttributes Failed ! %X\n", GetLastError());
				break;
			}

			// Get device serial number

			Result = HidD_GetSerialNumberString(
				m_hDeviceHandle,
				SerialNumberBuff,
				MAX_PATH);

			if(!Result)
			{
				UT_LOG("[CHidDevice::FindDevice] HidD_GetSerialNumberString Failed ! %X\n", GetLastError());
				// break;
			}

			CurDeviceSerialNumber = SerialNumberBuff;
			
			MyDeviceDetected = FALSE;

			// Check for match
			
			if((Attributes.VendorID == VendorID) && (Attributes.ProductID == ProductID))
			{
				UT_LOG("[CHidDevice::FindDevice] VID PID Matched !\n");

				if((SerialNumber == "0") || (CurDeviceSerialNumber == SerialNumber))
				{
					// Capabilities read successfully
					
					MyDeviceDetected = TRUE;
					m_bDeviceDetected = TRUE;

					// Get the device's capablities.

					if(!GetDeviceCapabilities())
					{
						UT_LOG("[CHidDevice::FindDevice] GetDeviceCapabilities Failed !\n");
						// Failed to read capabilities. No good.
						break;
					}
				}
				else 
				{
					UT_LOG("[CHidDevice::FindDevice] Serial Mismatch !\n");
				}
			}
			else
			{
				CloseHandle(m_hDeviceHandle);
			}
		}  
		else
		{
			// No more device present

			LastDevice=TRUE;
		}

		// Next device

		MemberIndex = MemberIndex + 1;

	} 
	while(!LastDevice && !MyDeviceDetected);

	if(detailData)
	{
		free(detailData);
	}

	SetupDiDestroyDeviceInfoList(hDevInfo);

	UT_LOG("[CHidDevice::FindDevice] exit %X\n", MyDeviceDetected);

	return MyDeviceDetected;
}

/*
DESCRIPTION:

  Retreive device capabilities and preparsed data

ARGUMENTS:

  None

RETURN:

  BOOL
*/
BOOL CHidDevice::GetDeviceCapabilities(void)
{
	NTSTATUS ntStatus;
	BOOL bRetVal = FALSE;

	do
	{
		// Get device preparsed data

		bRetVal = HidD_GetPreparsedData(m_hDeviceHandle,
			&m_pPreparsedData);

		if(!bRetVal)
		{
			break;
		}

		// Get caps

		ntStatus = HidP_GetCaps(m_pPreparsedData, &m_sCaps);

		if(HIDP_STATUS_SUCCESS != ntStatus)
		{
			bRetVal = FALSE;
			break;
		}

		// Input 

		bRetVal = GetButtonAndValueCaps(HidP_Input,
			&m_pInputButtonCaps,
			m_sCaps.NumberInputButtonCaps,
			&m_pInputValueCaps,
			m_sCaps.NumberInputValueCaps);

		if(!bRetVal)
		{
			break;
		}

		// Output

		bRetVal = GetButtonAndValueCaps(HidP_Output,
			&m_pOutputButtonCaps,
			m_sCaps.NumberOutputButtonCaps,
			&m_pOutputValueCaps,
			m_sCaps.NumberOutputValueCaps);

		if(!bRetVal)
		{
			break;
		}

		// Feature

		bRetVal = GetButtonAndValueCaps(HidP_Feature,
			&m_pFeatureButtonCaps,
			m_sCaps.NumberFeatureButtonCaps,
			&m_pFeatureValueCaps,
			m_sCaps.NumberFeatureValueCaps);

		if(!bRetVal)
		{
			break;
		}
	}
	while(FALSE);

	if(!bRetVal)
	{
		// If failed, close device

		CloseDevice();
	}

	return bRetVal;
}

/*
DESCRIPTION:

  Retreives Button & Value capabilities

ARGUMENTS:

  [IN] ReportType		- Report Type (Input, Output, Feature)

  [OUT] pButtonCaps		- Points to address of Button Capability Array

  [IN] NumButtons		- Number of Buttons

  [OUT] pValueCaps		- Points to address of Value Capability Array

  [IN] NumValues		- Number of Values

RETURN:

  BOOL
*/
BOOL CHidDevice::GetButtonAndValueCaps(HIDP_REPORT_TYPE  ReportType,
									   PHIDP_BUTTON_CAPS *pButtonCaps,
									   USHORT NumButtons,
									   PHIDP_VALUE_CAPS  *pValueCaps,
									   USHORT NumValues)
{
	NTSTATUS status;
	BOOL bRetVal = FALSE;

	do
	{
		// Buttons
		if(NumButtons)
		{
			// Allocate capability arrays

			*pButtonCaps = (PHIDP_BUTTON_CAPS)
				malloc(NumButtons * sizeof(HIDP_BUTTON_CAPS));

			if(NULL == pButtonCaps)
			{
				break;
			}

			// Get Button Capability Array

			status = HidP_GetButtonCaps(ReportType, *pButtonCaps,
				&NumButtons, m_pPreparsedData);

			if(HIDP_STATUS_SUCCESS != status)
			{
				bRetVal = FALSE;
				break;
			}
		}

		// Values
		if(NumValues)
		{
			// Allocate capability arrays

			*pValueCaps = (PHIDP_VALUE_CAPS)
				malloc(NumValues * sizeof(HIDP_VALUE_CAPS));

			if(NULL == pValueCaps)
			{
				break;
			}

			// Get Value Capability Array

			status = HidP_GetValueCaps(ReportType, *pValueCaps, 
				&NumValues, m_pPreparsedData);

			if(HIDP_STATUS_SUCCESS != status)
			{
				bRetVal = FALSE;
				break;
			}
		}

		bRetVal = TRUE;
	}
	while(FALSE);

	return bRetVal;
}

/*
DESCRIPTION:

  Get expected report buffer length

ARGUMENTS:

  [IN] ReportType	- Report Type (Input, Output, Feature)

RETURN:

  USHORT (Report Length)
*/
USHORT CHidDevice::GetReportLenFromCapab(HIDP_REPORT_TYPE ReportType)
{
	USHORT ReportLen;

	switch(ReportType)
	{
	case HidP_Input:
		ReportLen = m_sCaps.InputReportByteLength;
		break;
	
	case HidP_Output:
		ReportLen = m_sCaps.OutputReportByteLength;
		break;

	case HidP_Feature:
		ReportLen = m_sCaps.FeatureReportByteLength;
		break;
	}

	return ReportLen;
}

/*
DESCRIPTION:

  Unpack report data to HIDP_DATA array

ARGUMENTS:

  [IN] ReportType	- Report Type (Input, Output, Feature)

  [IN] Report		- Report buffer

  [IN] ReportLength	- Length of the report

RETURN:

  BOOL
*/
BOOL CHidDevice::UnPackReportToHidData(HIDP_REPORT_TYPE ReportType, 
									   PCHAR Report, ULONG ReportLength)
{
	BOOL bRetVal = FALSE;
	NTSTATUS status = 0;

	do
	{
		if(!m_bDeviceDetected)
		{
			break;
		}

		if(m_pHidData)
		{
			free(m_pHidData);
			m_nHidDataLen = 0;
		}

		// Get length of HIDP_DATA struct array

		m_nHidDataLen = HidP_MaxDataListLength(ReportType, m_pPreparsedData);

		if(!m_nHidDataLen)
		{
			break;
		}

		// Allocate data

		m_pHidData = (PHIDP_DATA)malloc(m_nHidDataLen * sizeof(HIDP_DATA));

		if(!m_pHidData)
		{
			break;
		}

		// Unpack report to data list

		status = HidP_GetData(ReportType, m_pHidData, &m_nHidDataLen, 
			m_pPreparsedData, Report, ReportLength);

		if(HIDP_STATUS_SUCCESS != status)
		{
			bRetVal = FALSE;
			break;
		}

		m_hidReportType = ReportType;

		bRetVal = TRUE;
	}
	while(FALSE);

	return bRetVal;
}

/*
DESCRIPTION:

  Get item data. Data reg an item in the report buffer

ARGUMENTS:

  [IN] ReportType		- Report Type (Input, Output, Feature)

  [IN][OUT] ItemData	- Points to HID_ITEM_DATA

  [IN] ItemIndex		- Index of item in the report

RETURN:

  BOOL
*/
BOOL CHidDevice::GetItemData(HIDP_REPORT_TYPE ReportType, PHID_ITEM_DATA ItemData,
							 ULONG ItemIndex)
{
	BOOL bRetVal = FALSE;
	PHIDP_DATA pHidData = NULL;

	do
	{
		// Validate

		if((ReportType != m_hidReportType) || (ItemIndex >= m_nHidDataLen))
		{
			break;
		}

		// Get Data

		pHidData = &(m_pHidData[ItemIndex]);

		// Fill value

		ItemData->RawValue = pHidData->RawValue;

		// Parse capability arrays and 
		// fill ItemData (Usage/Usage Page)

		bRetVal = GetItemDetails(pHidData->DataIndex, ItemData);
	}
	while(FALSE);

	return bRetVal;
}

/*
DESCRIPTION:

  Get item datails by parsing the capability arrays

ARGUMENTS:

  [IN] DataIndex		- DataIndex of the item

  [IN][OUT] ItemData	- Points to HID_ITEM_DATA

RETURN:

  BOOL
*/
BOOL CHidDevice::GetItemDetails(USHORT DataIndex, PHID_ITEM_DATA ItemData)
{
	BOOL bRetVal = FALSE, bMatched = FALSE;

	PHIDP_BUTTON_CAPS pButtonCaps = NULL;
	PHIDP_VALUE_CAPS pValueCaps = NULL;

	USHORT nMaxButtonCapLen = 0, nMaxValueCapLen = 0, i;

	// Get button/value capability arrays based on report type

	switch(m_hidReportType)
	{
	case HidP_Input:
		{
			pButtonCaps = m_pInputButtonCaps;
			nMaxButtonCapLen = m_sCaps.NumberInputButtonCaps;

			pValueCaps = m_pInputValueCaps;
			nMaxValueCapLen = m_sCaps.NumberInputValueCaps;
		}
		break;

	case HidP_Output:
		{
			pButtonCaps = m_pOutputButtonCaps;
			nMaxButtonCapLen = m_sCaps.NumberOutputButtonCaps;

			pValueCaps = m_pOutputValueCaps;
			nMaxValueCapLen = m_sCaps.NumberOutputValueCaps;
		}
		break;

	case HidP_Feature:
		{
			pButtonCaps = m_pFeatureButtonCaps;
			nMaxButtonCapLen = m_sCaps.NumberFeatureButtonCaps;

			pValueCaps = m_pFeatureValueCaps;
			nMaxValueCapLen = m_sCaps.NumberFeatureValueCaps;
		}
		break;
	}

	do
	{
		// 1. Parse button arrays for data index

		for(i=0; i < nMaxButtonCapLen; i++)
		{
			if(pButtonCaps[i].IsRange)
			{
				if((pButtonCaps[i].Range.DataIndexMin <= DataIndex) && \
					(DataIndex <= pButtonCaps[i].Range.DataIndexMax))
				{
					bMatched = TRUE;

					ItemData->UsagePage = pButtonCaps[i].UsagePage;
					
					ItemData->Usage = pButtonCaps[i].Range.UsageMin + 
						(DataIndex - pButtonCaps[i].Range.DataIndexMin);

					break;
				}
			}
			else
			{
				if(DataIndex == pButtonCaps[i].NotRange.DataIndex)
				{
					bMatched = TRUE;

					ItemData->UsagePage = pButtonCaps[i].UsagePage;
					ItemData->Usage = pButtonCaps[i].NotRange.Usage;

					break;
				}
			}
		}

		if(bMatched)
		{
			ItemData->IsButton = TRUE;
			bRetVal = TRUE;
			break;
		}

		// 2. Parse value arrays for data index

		for(i=0; i < nMaxValueCapLen; i++)
		{
			if(pValueCaps[i].IsRange)
			{
				if((pValueCaps[i].Range.DataIndexMin <= DataIndex) && \
					(DataIndex <= pValueCaps[i].Range.DataIndexMax))
				{
					bMatched = TRUE;

					ItemData->UsagePage = pValueCaps[i].UsagePage;
					
					ItemData->Usage = pValueCaps[i].Range.UsageMin + 
						(DataIndex - pValueCaps[i].Range.DataIndexMin);

					break;
				}
			}
			else
			{
				if(DataIndex == pValueCaps[i].NotRange.DataIndex)
				{
					bMatched = TRUE;

					ItemData->UsagePage = pValueCaps[i].UsagePage;
					ItemData->Usage = pValueCaps[i].NotRange.Usage;

					break;
				}
			}
		}

		if(bMatched)
		{
			ItemData->IsButton = FALSE;
			bRetVal = TRUE;
			break;
		}
	}
	while(FALSE);

	return bRetVal;
}

/*
DESCRIPTION:

  Retrieves HID Device capabilities

ARGUMENTS:
	
	[OUT] pHidCaps	- Pointer to HIDP_CAPS structure

RETURN:

 BOOL
*/
BOOL CHidDevice::GetHIDCapabilities(PHIDP_CAPS *pHidCaps)
{
	BOOL bRetStatus = FALSE;

	do
	{
		if(pHidCaps == NULL)
		{
			break;
		}

		*pHidCaps = &m_sCaps;
		bRetStatus = TRUE;

	}while(FALSE);
	
	return bRetStatus;	
}

/*
DESCRIPTION:

  Retrieves HID Device Input/Output/Feature Buttons and values

ARGUMENTS:
	
	{IN] itemType		- HID Item Type(Input/Output/Feature)

	[OUT] pHidButton	- Pointer to PHIDP_BUTTON_CAPS structure

	[OUT] pHidValue		- Pointer to HIDP_VALUE_CAPS structure

RETURN:

 BOOL
*/
BOOL CHidDevice::GetHIDItemCapabilities(int itemType, PHIDP_BUTTON_CAPS *pHidButtonCaps,
										PHIDP_VALUE_CAPS *pHidValueCaps)
{
	BOOL bRetStatus = TRUE;

	do
	{
		if(pHidButtonCaps == NULL || pHidValueCaps == NULL)
		{
			bRetStatus = FALSE;
			break;
		}

		switch(itemType)
		{
		case HidP_Input:
			{
				*pHidButtonCaps = m_pInputButtonCaps;
				*pHidValueCaps = m_pInputValueCaps;				
			}
			break;

		case HidP_Output:
			{
				*pHidButtonCaps = m_pOutputButtonCaps;
				*pHidValueCaps = m_pOutputValueCaps;			
			}
			break;
	
		case HidP_Feature:
			{
				*pHidButtonCaps = m_pFeatureButtonCaps;
				*pHidValueCaps = m_pFeatureValueCaps;			
			}
			break;

		default:
			bRetStatus = FALSE;
			break;
		}

	}while(FALSE);

	return bRetStatus;	
}

/*
DESCRIPTION:

  Close device

ARGUMENTS:

  None

RETURN:

  None
*/
void CHidDevice::CloseDevice() 
{
	if(m_bDeviceDetected)
	{
		// Free preparsed data

		if(m_pPreparsedData)
		{
			HidD_FreePreparsedData(m_pPreparsedData);

			m_pPreparsedData = NULL;
		}

		// Free capability arrays

		if(m_pInputButtonCaps) free(m_pInputButtonCaps);
		if(m_pInputValueCaps) free(m_pInputValueCaps);
		if(m_pOutputButtonCaps) free(m_pOutputButtonCaps);
		if(m_pOutputValueCaps) free(m_pOutputValueCaps);
		if(m_pFeatureButtonCaps) free(m_pFeatureButtonCaps);
		if(m_pFeatureValueCaps) free(m_pFeatureValueCaps);

		m_pInputButtonCaps = m_pOutputButtonCaps = m_pFeatureButtonCaps = NULL;
			
		m_pInputValueCaps = m_pOutputValueCaps = m_pFeatureValueCaps = NULL;

		// Free Hid Data List

		if(m_pHidData)
		{
			free(m_pHidData);
			m_pHidData = NULL;
		}

		// Close device

		CloseHandle(m_hDeviceHandle);

		m_bDeviceDetected = FALSE;
	}
}

/*
DESCRIPTION:

  Formats the application log file name

ARGUMENTS:

  [IN]	pStrAppLogFileName	-	Points to string which receives
								the application log file name

RETURN:

  VOID
*/
VOID GetAppLogFileName(PCHAR strAppLogFileName)
{
	PCHAR pchEnd = NULL;

	do
	{
		if(0 == GetModuleFileName(AfxGetInstanceHandle(), 
			strAppLogFileName, MAX_PATH))
		{
			strcpy_s(strAppLogFileName, MAX_PATH, UT_APPLOG_FILENAME);
			break;
		}

		pchEnd = strrchr(strAppLogFileName, '\\');

		if(pchEnd)
		{
			*(pchEnd + 1) = NULL;
		}
		else
		{
			strcpy_s(strAppLogFileName, MAX_PATH, UT_APPLOG_FILENAME);
			break;
		}

		strcat_s(strAppLogFileName, MAX_PATH, UT_APPLOG_FILENAME);
	}
	while(FALSE);
}

/*
DESCRIPTION:

  Create application log file. 
  Used for error reporting

ARGUMENTS:

  None

RETURN:

  TRUE on success
*/
VOID CreateAppLogFile()
{
	CHAR strAppLogFileName[MAX_PATH];

	// Format application log file name

	GetAppLogFileName(strAppLogFileName);

	// Create application log file

	hFileAppLog = CreateFile(strAppLogFileName,
		GENERIC_WRITE, 
		0,
		NULL, 
		CREATE_ALWAYS,
		FILE_FLAG_WRITE_THROUGH,
		NULL);

	if(INVALID_HANDLE_VALUE != hFileAppLog)
	{
		pFileAppLog = new CFile(hFileAppLog);
	}
	else
	{
		pFileAppLog = NULL;
	}
}

/*
DESCRIPTION:

  Write message to application log.

ARGUMENTS:

  [IN] pchMessage	-	Points to message string

RETURN:

  VOID
*/
VOID UT_LOG(PCHAR pchMessage, ...)
{
	CHAR buffer[1000] = {0};
	va_list list;
	LONG lArgCount;

	va_start(list, pchMessage);
	lArgCount = vsprintf_s(buffer, sizeof(buffer), pchMessage, list);
	va_end(list);

	if(pFileAppLog && lArgCount)
	{
		pFileAppLog->Write(buffer, (UINT)strlen(buffer));
		pFileAppLog->Write("\r\n", 2);
	}
}

/*
DESCRIPTION:

  Close application log file.

ARGUMENTS:

  None

RETURN:

  VOID
*/
VOID CloseAppLogFile()
{
	if(pFileAppLog) 
	{
		pFileAppLog->Close();

		delete pFileAppLog;
	}
}