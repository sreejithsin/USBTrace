/***************************************************************************
*
* Copyright (C) 2004-2014 SysNucleus
*
* NAME:
*	
*	DriverMon.cpp
*
* DESCRIPTION:
*
*	Implementation of the CDriverMon Class 
*	
*
* HISTORY: 
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	Sep 30, 2004	-	1.0	-	Sreejith	-	Initial Version
*
*	Jan 5, 2006		-	1.2	-	Sreejith	-	Added check in StartMonitor 
*												to find if more than
*												UTDRV_MAX_MONITOR_DEVICES
*												are selected to be monitored
*
*	June 5, 2007	-	2.0	-	Sreejith	-	Added device class decoding
*
*	Sep 10, 2014	-	3.0	-	Sreejith	-	USB 3.0 Support - Monitor PipeInfo
*												/ Reset device (hub PDO)
*
****************************************************************************/

#include "stdafx.h"
#include "windows.h"
#include "DriverMon.h"
#include "UtDrvCtl.h"
#include "USBTrace.h"
#include "log.h"
#include <winioctl.h>
#include "DeviceClassManager.h"

extern CDeviceClassManager g_deviceClassManager;

CDriverMon::CDriverMon()
{
	InterlockedExchange(&m_nNumMonitoredDrivers, 0);

	InterlockedExchange(&m_nNumMonitoredHubDrivers, 0);
}

CDriverMon::~CDriverMon()
{
}

/*
DESCRIPTION:

  User mode part which get IAT Patch Address for
  kernel mode API monitoring.(IofCallDriver & IofCompleteRequest)

  1.Creates file mapping of driver binary image
  2.Parses IAT desciptors and saves IAT address for 
	the given API

ARGUMENTS:

  [IN] driverName	- Points to the name of
					  the driver to be monitored

  [IN] IATPatchInfo	- Points to the IATPATCH_INFO union

  [IN] apiCode		- Either IofCallDriver or IofCompleteRequest
					  (enum values)

RETURN:

  BOOL
*/

BOOL CDriverMon::GetPatchAddress(PCHAR driverName, \
								 PIATPATCH_INFO IATPatchInfo,
								 UCHAR apiCode)
{
	BOOL retVal = TRUE;
	PDWORD base = NULL;
	CHAR fullDriverPath[MAX_PATH] = {0};
	CHAR apiName[MAX_PATH] = {0};
	HANDLE hFileHandle = NULL;
	HANDLE hMapHandle = NULL;
	HANDLE hUTDriver = NULL;
	DWORD retBytes = 0;

	IMAGE_DOS_HEADER *dosHeader = NULL;
	IMAGE_OPTIONAL_HEADER *optHeader = NULL;
	IMAGE_IMPORT_DESCRIPTOR *importDescriptor = NULL;
	IMAGE_THUNK_DATA *thunkData = NULL;

	UINT numEntries = 0;
	DWORD firstThunk = 0;
	PBYTE mapBuffer = NULL;
	PCHAR functionName = NULL;

	UT_LOG("[GetPatchAddress]Enter");

	do
	{
		_ASSERT(driverName);
		_ASSERT(IATPatchInfo);

		if(NULL == driverName)
		{
			UT_LOG("[GetPatchAddress]Argument: driverName is NULL");

			retVal = FALSE;
			break;
		}
		
		if(NULL == IATPatchInfo)
		{
			UT_LOG("[GetPatchAddress]Argument: driverName is NULL");

			retVal = FALSE;
			break;
		}

		UT_LOG("[GetPatchAddress]Argument driverName = %s", driverName);
		UT_LOG("[GetPatchAddress]Argument apiCode = %d", apiCode);

		switch(apiCode)
		{
		case IofCallDriver:
			strcpy_s(apiName, sizeof(apiName), FNAME_IOCALLDRIVER);
			break;

		case IofCompleteRequest:
			strcpy_s(apiName, sizeof(apiName), FNAME_IOCOMPLETEREQUEST);
			break;

		case PoCallDriver:
			strcpy_s(apiName, sizeof(apiName), FNAME_POCALLDRIVER);
			break;

		case IoCreateDevice:
			strcpy_s(apiName, sizeof(apiName), FNAME_IOCREATEDEVICE);
			break;

		default:
			_ASSERT(FALSE);
			UT_LOG("[GetPatchAddress]Invalid apiCode");
		}
		
		if(NULL == apiName)
		{
			break;
		}

		retVal = GetDriverBaseAddress(driverName, &base);

		// Check if the driver base addr was located 
		// successfully

		if(FALSE == retVal)
		{
			UT_LOG("[GetPatchAddress]Failed to find driver");

			retVal = FALSE;
			break;
		}

		// Check if the driverName is of the form
		// \??\<full_path>
		
		if(driverName[1] == '?' && driverName[2] == '?')
		{
			// Copy full_path to fullDriverPath

			strcpy_s(fullDriverPath, sizeof(fullDriverPath), (driverName + 4));
		}
		else 
		{
			// driverName is expected to be in the form
			// \system32\drivers\<driver_name>
			// Make it a full path name
			
			if(0 == GetWindowsDirectory(fullDriverPath, MAX_PATH))
			{
				UT_LOG("[GetPatchAddress]GetWindowsDirectory Failed");

				retVal = FALSE;
				break;
			}

			// Check if driverName starts with \SystemRoot\			

			if(strstr(driverName, SYSTEM_ROOT))
			{
				// Remove '\SystemRoot\'
				driverName = strstr(driverName, SYSTEM_ROOT) + strlen(SYSTEM_ROOT);
			}

			strcat_s(fullDriverPath, sizeof(fullDriverPath), "\\");
			strcat_s(fullDriverPath, sizeof(fullDriverPath), driverName);
		}

		//
		// Code modified on Oct 29, 2006, V1.3.1
		//
		// dwShareMode parameter of CreateFile changed 
		// from (GENERIC_READ | GENERIC_WRITE) to FILE_SHARE_READ
		// to make Windows Vista compatibility.
		// 

		// Open file handle

		hFileHandle = CreateFile(fullDriverPath,
			FILE_SHARE_READ, 
			0,
			0,
			OPEN_EXISTING,
			FILE_ATTRIBUTE_SYSTEM,
			0);

		if(INVALID_HANDLE_VALUE == hFileHandle)
		{
			UT_LOG("[GetPatchAddress]CreateFile failed %d %s", 
				GetLastError(), fullDriverPath);

			retVal = FALSE;
			break;
		}

		// Map driver binary into memory and get pointer to
		// Import directory

		hMapHandle = CreateFileMapping(hFileHandle,
			0,
			PAGE_READONLY|SEC_IMAGE,
			0,
			0,
			NULL);

		if(INVALID_HANDLE_VALUE == hMapHandle)
		{
			UT_LOG("[GetPatchAddress]CreateFileMapping failed");

			retVal = FALSE;
			break;
		}

		mapBuffer = (PBYTE) MapViewOfFile(hMapHandle, 
			FILE_MAP_READ,
			0,
			0,
			0);

		if(NULL == mapBuffer)
		{
			UT_LOG("[GetPatchAddress]MapViewOfFile failed");

			retVal = FALSE;
			break;
		}

		// Find the address of the "address of functions to be hooked"
		// in Import_Table of the driver module
		// (IofCallDriver & IofCompleteRequest)
		//
		// Reference: 
		// http://msdn.microsoft.com/msdnmag/issues/02/03/PE2/default.aspx

		dosHeader = (IMAGE_DOS_HEADER *) mapBuffer;

		optHeader =	(IMAGE_OPTIONAL_HEADER *) \
			((BYTE*) dosHeader + dosHeader->e_lfanew+24);

		importDescriptor = (IMAGE_IMPORT_DESCRIPTOR *) \
			((BYTE*) dosHeader+optHeader->DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress);

		// Iterate through the import descriptors

		while(importDescriptor->FirstThunk)
		{
			thunkData = (IMAGE_THUNK_DATA *) \
				((BYTE*) dosHeader + importDescriptor->OriginalFirstThunk);

			firstThunk = importDescriptor->FirstThunk;

			numEntries = 0;

			// Find number of entries in this IAT

			while(thunkData->u1.Function)
			{
				functionName = \
					(PCHAR)((PBYTE)dosHeader + (unsigned)thunkData->u1.AddressOfData+2);

				if(0 == _stricmp(functionName, apiName))
				{
					// Fill IOCTL structure with the IAT Address

					switch(apiCode)
					{
					case IofCallDriver:

						IATPatchInfo->IofCallDriver_IATAddress = \
							(PVOID)(((ULONG_PTR)base + firstThunk) + numEntries*sizeof(ULONG_PTR));
						break;

					case IofCompleteRequest:

						IATPatchInfo->IofCompleteRequest_IATAddress = \
							(PVOID)(((ULONG_PTR)base + firstThunk) + numEntries*sizeof(ULONG_PTR));
						break;

					case PoCallDriver:

						IATPatchInfo->PoCallDriver_IATAddress = \
							(PVOID)(((ULONG_PTR)base + firstThunk) + numEntries*sizeof(ULONG_PTR));
						break;

					case IoCreateDevice:

						IATPatchInfo->IoCreateDevice_IATAddress = \
							(PVOID)(((ULONG_PTR)base + firstThunk) + numEntries*sizeof(ULONG_PTR));
						break;

					default:
						UT_LOG("[GetPatchAddress]Invalid apiCode");
						break;
					}

					// We can finsh parsing INT/IAT now

					break;
				}
				
				numEntries++; thunkData++; 
			}

			importDescriptor++;
		}

	}while(FALSE);

	if(NULL != mapBuffer)
	{
		UnmapViewOfFile(mapBuffer);
		mapBuffer = NULL;
	}

	if(NULL != hMapHandle)
	{
		CloseHandle(hMapHandle);
		hMapHandle = NULL;
	}
	
	if(INVALID_HANDLE_VALUE != hFileHandle)
	{
		CloseHandle(hFileHandle);
		hFileHandle = INVALID_HANDLE_VALUE;
	}

	UT_LOG("[GetPatchAddress]Exit retVal = %d", retVal);

	return retVal;
}

/*
DESCRIPTION:

  Checks if the given driver is among the 
  list of loaded driver modules and returns the
  base address of the binary in memory.

  1.Gets list of loaded modules.
  2.Search for module named <driverName>
  3.Save its base address

ARGUMENTS:

  [IN] driverName - Points to the name of
					the driver to be monitored

  [OUT] base	  - The pointer to base address of the binary in
					memory is returned in this parameter

RETURN:

  BOOL

  Returns FALSE if the driver is not found among the currently
  loaded modules
*/
BOOL CDriverMon::GetDriverBaseAddress(char *driverName, PDWORD *base)
{
	BOOL retVal = TRUE;
	NTSTATUS status;
	HMODULE hNtDll = NULL;
	PQuerySysInfo ZwQuerySystemInformation = NULL;
	SYSTEM_MODULE_INFORMATION sysModuleInfo;
	SYSTEM_MODULE_INFORMATION *sys = NULL;
	ULONG retSize = 0;
	PBYTE sysModuleInfoArray = NULL;
	ULONG drvCount, i;
	PCHAR fullPathName = NULL;
	PCHAR tempDriverName = NULL;
	PCHAR srcDriverName = NULL;

	UT_LOG("[GetDriverBaseAddress]Enter");

	do
	{
		_ASSERT(driverName);

		*base = NULL;
		
		// Extract driver name from full path name

		srcDriverName = strrchr(driverName, '\\');

		if(NULL == srcDriverName)
		{
			srcDriverName = driverName;
		}
		else
		{
			srcDriverName += 1;
		}

		// Get ntdll.dll handle

		hNtDll = GetModuleHandle("ntdll.dll");

		if(NULL == hNtDll)
		{
			UT_LOG("[GetDriverBaseAddress]Failed to open ntdll.dll");

			retVal = FALSE;
			break;
		}

		// Get address of ZwQuerySystemInformation

		ZwQuerySystemInformation = (PQuerySysInfo) GetProcAddress(hNtDll,
			"ZwQuerySystemInformation");

		if(NULL == ZwQuerySystemInformation)
		{
			UT_LOG("[GetDriverBaseAddress]GetProcAddres ZwQuerySystemInformation failed");

			retVal = FALSE;
			break;
		}

		// (1) Call ZwQuerySystemInformation to
		// get the total size of system module info

		status = ZwQuerySystemInformation(11, 
			&sysModuleInfo,
			sizeof(SYSTEM_MODULE_INFORMATION),
			&retSize);

		if(!NT_SUCCESS(status) && (status != STATUS_INFO_LENGTH_MISMATCH))
		{
			UT_LOG("[GetDriverBaseAddress]ZwQuerySystemInformation failed");

			retVal = FALSE;
			break;
		}

		sysModuleInfoArray = new BYTE[retSize];

		// (2) Call ZwQuerySystemInformation to
		// get retrieve the system module info

		status = ZwQuerySystemInformation(11,
			sysModuleInfoArray,
			retSize,
			&retSize);

		if(!NT_SUCCESS(status))
		{
			UT_LOG("[GetDriverBaseAddress]ZwQuerySystemInformation failed");

			retVal = FALSE;
			break;
		}

		sys = (PSYSTEM_MODULE_INFORMATION) &sysModuleInfoArray[MODULE_INFO_START];

		drvCount = retSize / sizeof(SYSTEM_MODULE_INFORMATION);

		// Parse the driver list for driverName

		for(i = 0; i < drvCount; i++)
		{
			fullPathName = (PCHAR)sys->ImageName;

			// Extract driver name from full path name

			tempDriverName = strrchr(fullPathName, '\\');

			if(NULL == tempDriverName)
			{
				tempDriverName = fullPathName;
			}
			else
			{
				tempDriverName += 1;
			}

			// Compare with driverName

			if(0 == _stricmp(srcDriverName, tempDriverName))
			{
				*base = (PDWORD)sys->Base;
				break;
			}

			sys++;
		}

		if(NULL == *base)
		{
			retVal = FALSE;
		}

	}while(FALSE);

	if(sysModuleInfoArray)
	{
		delete sysModuleInfoArray;
	}

	UT_LOG("[GetDriverBaseAddress]Exit retVal = %d", retVal);

	return retVal;
}

/*
DESCRIPTION:

  Starts driver monitoring

ARGUMENTS:

  [IN] driverName				- Points to the binary file name of
								  the driver to be monitored

  [IN] deviceObjectAddr			- DEVICE_OBJECT Address

  [IN] usbDeviceInfo			- Points to the USBDEVICEINFO associated with the
								  device. This parameter can be NULL.

  [IN] lowerUsbDeviceInfo		- Points to the USBDEVICEINFO of the lower device.
								  This parameter can be NULL.

  [IN] usbDeviceInfoForCD		- Points to PUSBDEVICEINFO for class decoding

  [IN] tsType					- Time Stamp Type

  [IN] bHide					- DeviceObject hidden while logging if TRUE

  [IN] pipeInfoMonitor			- Monitor for Pipe Information

RETURN:

  BOOL
*/
BOOL CDriverMon::StartMonitor(PCHAR driverName, 
							  ULONG_PTR deviceObjectAddr,
							  ULONG_PTR driverObjectAddr,
							  PUSBDEVICEINFO usbDeviceInfo,
							  PUSBDEVICEINFO lowerUsbDeviceInfo,
							  PUSBDEVICEINFO usbDeviceInfoForCD,
							  UCHAR tsType,
							  BOOL bHide,
							  BOOL pipeInfoMonitor)
{
	BOOL retVal = FALSE;
	PIATPATCH_INFO IATPatchInfo = NULL;
	BOOL driverAlreadyUnderMonitor = FALSE;
	CUtDrvCtl *pDrvCtl;
	DWORD bytesRet = 0;
	DWORD dwRetVal = 0;
	LONG driverIndex;
	ULONG_PTR upperDeviceObjectAddr = 0, lowerDeviceObjectAddr = 0;
	int i = 0;

	UT_LOG("[StartMonitor]Enter");

	do
	{
		if((NULL == driverName) || (0 == deviceObjectAddr))
		{
			UT_LOG("[StartMonitor]Invalid input parameter");
			break;
		}

		pDrvCtl = &((CUSBTraceApp *)AfxGetApp())->m_utDrvCtl;

		driverIndex = InterlockedExchangeAdd(&m_nNumMonitoredDrivers, 0);

		// Added on Jan 5, 2005 (V1.2, Build 16) to fix
		// the bug: to prevent monitoring more than 
		// UTDRV_MAX_MONITOR_DEVICES devices

		if(driverIndex >= UTDRV_MAX_MONITOR_DEVICES)
		{
			UT_LOG("[StartMonitor]Exceeded UTDRV_MAX_MONITOR_DEVICES");
			break;
		}

		// Clean MONITORED_DRIVER

		memset(&m_sMonitoredDrivers[driverIndex],
			0,
			sizeof(MONITORED_DRIVER));

		IATPatchInfo = &m_sMonitoredDrivers[driverIndex].IATPatchInfo;

		// Fill IofCallDriver IAT Address

		retVal = GetPatchAddress(driverName, IATPatchInfo, IofCallDriver);

		if(FALSE == retVal)
		{
			UT_LOG("[StartMonitor]GetPatchAddress Failed");
			break;
		}

		// Fill IofCompleteRequest IAT Address

		retVal = GetPatchAddress(driverName, IATPatchInfo, IofCompleteRequest);

		if(FALSE == retVal)
		{
			UT_LOG("[StartMonitor]GetPatchAddress Failed");
			break;
		}

		// Fill PoCallDriver IAT Address

		retVal = GetPatchAddress(driverName, IATPatchInfo, PoCallDriver);

		if(FALSE == retVal)
		{
			UT_LOG("[StartMonitor]GetPatchAddress Failed");
			break;
		}

		// Fill DEVICE_OBJECT address

		IATPatchInfo->deviceObject = (PDEVICE_OBJECT)deviceObjectAddr;

		// Fill DRIVER_OBJECT address

		IATPatchInfo->driverObject = (PDRIVER_OBJECT)driverObjectAddr;

		// Fill driver name

		if(!pipeInfoMonitor)
		{
			IATPatchInfo->driverName = driverName;
		}

		// Fill USBDEVICEINFOs in MONITOR_INFO

		m_sMonitoredDrivers[driverIndex].usbDeviceInfo = \
			usbDeviceInfo;

		m_sMonitoredDrivers[driverIndex].lowerUsbDeviceInfo = \
			lowerUsbDeviceInfo;

		// Fill bHide field

		m_sMonitoredDrivers[driverIndex].bHide = bHide;

		// Fill PipeInfoMonitor in IATPatchInfo

		m_sMonitoredDrivers[driverIndex].IATPatchInfo.pipeInfoMonitor = pipeInfoMonitor;

		// Set Time Stamping method 
		
		pDrvCtl->SendControl(IOCTL_UTDRV_SET_TS_TYPE,
			&tsType,
			sizeof(UCHAR),
			NULL,
			0,
			&bytesRet);

		// Send START_MONITOR IOCTL

		UT_LOG("[StartMonitor]SendControl(IOCTL_UTDRV_START_MONITOR)");

		retVal = pDrvCtl->SendControl(IOCTL_UTDRV_START_MONITOR, 
			IATPatchInfo, 
			sizeof(IATPATCH_INFO),
			IATPatchInfo,
			sizeof(IATPATCH_INFO),
			&bytesRet);

		UT_LOG("[StartMonitor]SendControl retVal = %d", retVal);

		if(retVal)
		{
			InterlockedIncrement(&m_nNumMonitoredDrivers);

			// Added in v2.0, June 05 2007
			// Add device to DeviceClassManager

			#ifdef DEVICE_CLASS_DECODING_ENABLED
			{
				upperDeviceObjectAddr = (usbDeviceInfo)? \
					usbDeviceInfo->deviceObjectAddress : 0;

				lowerDeviceObjectAddr = (lowerUsbDeviceInfo)? \
					lowerUsbDeviceInfo->deviceObjectAddress : 0;

				g_deviceClassManager.AddDevice(upperDeviceObjectAddr,
					lowerDeviceObjectAddr, usbDeviceInfoForCD);
			}
			#endif
		}

	}while(FALSE);

	UT_LOG("[StartMonitor]Exit retVal = %d", retVal);

	return retVal;
}

/*
DESCRIPTION:

  Stops (all) driver monitoring.

ARGUMENTS:

  [IN] pipeInfoMonitor	- Stops driver monitoring based on this flag

RETURN:

  BOOL
*/
BOOL CDriverMon::StopMonitor(BOOL pipeInfoMonitor)
{
	BOOL retVal = FALSE;
	CUtDrvCtl *pDrvCtl;
	PIATPATCH_INFO IATPatchInfo = NULL;
	IATPATCH_INFO tempPatchInfo = {0};
	DWORD bytesRet = 0;
	LONG i = 0, numDrivers = 0;

	UT_LOG("[StopMonitor]Enter");

	do
	{
		pDrvCtl = &((CUSBTraceApp *)AfxGetApp())->m_utDrvCtl;

		numDrivers = InterlockedExchangeAdd(&m_nNumMonitoredDrivers, 0);
		
		for(i = 0; i < numDrivers; i++)
		{
			// Validate and STOP_MONITOR

			if((FALSE == m_sMonitoredDrivers[i].bNewlyArrivedDevice) && 
				(pipeInfoMonitor == m_sMonitoredDrivers[i].IATPatchInfo.pipeInfoMonitor))
			{
				IATPatchInfo = (PIATPATCH_INFO)&m_sMonitoredDrivers[i].IATPatchInfo;

				// Added on April 19, 2005 to prevent crash due to
				// device removal
				//
				// Check if driver image is still in memory

				if(!pipeInfoMonitor && IATPatchInfo->driverName)
				{
					// Added (memset) on November 14, 2005 to prevent crash while
					// stopping capturing host controller drivers whose
					// IoCallDriver address returned by GetPatchAddress is NULL

					memset(&tempPatchInfo, 0, sizeof(IATPATCH_INFO));

					retVal = GetPatchAddress(IATPatchInfo->driverName, 
						&tempPatchInfo, 
						IofCallDriver);

					if((FALSE == retVal) || \
						(IATPatchInfo->IofCallDriver_IATAddress != tempPatchInfo.IofCallDriver_IATAddress))
					{
						// In utdrv if driverName is NULL then
						// re-patching of driver image is not done

						IATPatchInfo->driverName = NULL;
					}
				}

				// Send STOP_MONITOR IOCTL

				UT_LOG("[StopMonitor]SendControl(IOCTL_UTDRV_STOP_MONITOR)");

				retVal = pDrvCtl->SendControl(IOCTL_UTDRV_STOP_MONITOR, 
					IATPatchInfo, 
					sizeof(IATPATCH_INFO),
					NULL,
					0,
					&bytesRet);

				UT_LOG("[StopMonitor]SendControl retVal = %d", retVal);
			}
			
			//
			// StopMonitor called from UI (user initiated) will stop all drivers
			// other than the one monitored (3.0 hub driver) for pipe information
			//
			// 3.0 Hub driver monitoring for pipe information (where pipeInfoMonitor==true)
			// is stopped in a separate call during application exit (OnClosE)
			//
			if(pipeInfoMonitor == m_sMonitoredDrivers[i].IATPatchInfo.pipeInfoMonitor)
			{
				InterlockedDecrement(&m_nNumMonitoredDrivers);
			}
		}

	}while(FALSE);

	UT_LOG("[StopMonitor]Exit retVal = %d", retVal);

	return retVal;
}

/*
DESCRIPTION:

  Activates monitoring Hub Driver for IoCreateDevice
  ie New device arrival

ARGUMENTS:

  [IN] driverName	- Points to the binary file name of
					  the hub driver to be monitored

  [IN] deviceObject	- DEVICE_OBJECT address of one of the 
					  child device objects of this driver

  [IN] tsType		- Timestamp type

RETURN:

  BOOL
*/
BOOL CDriverMon::ActivateDeviceArrivalMonitor(PCHAR driverName, PDEVICE_OBJECT deviceObject, PDRIVER_OBJECT driverObject, UCHAR tsType)
{
	BOOL retVal = FALSE;
	PIATPATCH_INFO IATPatchInfo = NULL;
	BOOL driverAlreadyUnderMonitor = FALSE;
	CUtDrvCtl *pDrvCtl;
	DWORD bytesRet = 0;
	DWORD dwRetVal = 0;
	LONG driverIndex = 0;
	int i = 0;
	CHAR hubDriverName[MAX_PATH];

	UT_LOG("[ActivateDeviceArrivalMonitor]Enter");

	do
	{
		if((NULL == driverName) || (0 == deviceObject))
		{
			break;
		}

		UT_LOG("[ActivateDeviceArrivalMonitor]Argument driverName = %s", driverName);
		UT_LOG("[ActivateDeviceArrivalMonitor]Argument deviceObject = %d", deviceObject);

		pDrvCtl = &((CUSBTraceApp *)AfxGetApp())->m_utDrvCtl;

		driverIndex = InterlockedExchangeAdd(&m_nNumMonitoredHubDrivers, 0);

		// Clean MONITORED_DRIVER

		memset(&m_sMonitoredHubDrivers[driverIndex],
			0,
			sizeof(MONITORED_DRIVER));

		IATPatchInfo = &m_sMonitoredHubDrivers[driverIndex].IATPatchInfo;

		// Fill IoCreateDevice IAT Address

		strcpy_s(hubDriverName, sizeof(hubDriverName), driverName);

		//
		// Added in v3.0 for USB 3.0 device enumeration monitoring
		//
		// For USB 3.0 Hubs, instead of monitoring hub driver for IoCreateDevice,
		// monitor the WDF helper (lib) system file for the same, where the device
		// creation code is actually run
		//
		PCHAR pUsb30HubMatch = strstr(hubDriverName, USB30_HUBDRIVER);
		if(pUsb30HubMatch)
		{
			// Monitor Wdf0x000.sys library instead
			strcpy_s(pUsb30HubMatch, 
				MAX_PATH - (strlen(hubDriverName) - strlen(pUsb30HubMatch)),
				WDF_LIB_DRIVER);
		}

		retVal = GetPatchAddress(hubDriverName, IATPatchInfo, IoCreateDevice);

		if(FALSE == retVal)
		{
			UT_LOG("[ActivateDeviceArrivalMonitor]GetPatchAddress Failed");
			break;
		}

		// Send START_MONITOR_FOR_DEVARRIVAL IOCTL

		UT_LOG("[ActivateDeviceArrivalMonitor]\
			SendControl(IOCTL_UTDRV_START_MONITOR_FOR_DEVARRIVAL)");

		retVal = pDrvCtl->SendControl(IOCTL_UTDRV_START_MONITOR_FOR_DEVARRIVAL, 
			IATPatchInfo, 
			sizeof(IATPATCH_INFO),
			NULL,
			0,
			&bytesRet);

		UT_LOG("[ActivateDeviceArrivalMonitor]SendControl retVal = %d", retVal);

		if(FALSE == retVal)
		{
			break;
		}

		InterlockedIncrement(&m_nNumMonitoredHubDrivers);

		// START_MONITOR (bHide = TRUE)

		retVal = StartMonitor(driverName, deviceObject, driverObject, 
			NULL, NULL, NULL, tsType, TRUE);

	}while(FALSE);

	UT_LOG("[ActivateDeviceArrivalMonitor]Exit retVal = %d", retVal);

	return retVal;
}

/*
DESCRIPTION:

  Deactivate monitoring hub drivers for device arrival

ARGUMENTS:

  None

RETURN:

  BOOL
*/
BOOL CDriverMon::DeactivateDeviceArrivalMonitor()
{
	BOOL retVal = FALSE;
	CUtDrvCtl *pDrvCtl;
	DWORD bytesRet = 0;
	LONG i = 0, numDrivers = 0;

	UT_LOG("[DeactivateDeviceArrivalMonitor]Enter");

	do
	{
		pDrvCtl = &((CUSBTraceApp *)AfxGetApp())->m_utDrvCtl;

		numDrivers = InterlockedExchangeAdd(&m_nNumMonitoredHubDrivers, 0);
		
		for(i = 0; i < numDrivers; i++)
		{
			// Send STOP_MONITOR_FOR_DEVARRIVAL IOCTL

			UT_LOG("[DeactivateDeviceArrivalMonitor]\
				SendControl(IOCTL_UTDRV_STOP_MONITOR_FOR_DEVARRIVAL)");

			retVal = pDrvCtl->SendControl(IOCTL_UTDRV_STOP_MONITOR_FOR_DEVARRIVAL, 
				&m_sMonitoredHubDrivers[i].IATPatchInfo, 
				sizeof(IATPATCH_INFO),
				NULL,
				0,
				&bytesRet);

			UT_LOG("[DeactivateDeviceArrivalMonitor]SendControl retVal = %d", retVal);
		}

		InterlockedExchange(&m_nNumMonitoredHubDrivers, 0);

	}while(FALSE);

	UT_LOG("[DeactivateDeviceArrivalMonitor]Exit retVal = %d", retVal);

	return retVal;
}

/*
DESCRIPTION:

  Reset Device (Force device re-enumeration)

  This is called for each device plugged into USB 3.0 port 
  after monitoring USB3Hub driver for Pipe Information

ARGUMENTS:

  [IN] driverName	- Points to the hub PDO name of
					  the device to be reset

RETURN:

  BOOL
*/
BOOL CDriverMon::ResetDevice(PUSBDEVICEINFO usbDevInfo)
{
	BOOL retVal = FALSE;
	CUtDrvCtl *pDrvCtl;
	DWORD bytesRet = 0;

	UT_LOG("[ResetDevice]Enter - %s %d", usbDevInfo->deviceDetails.pdoName,
		strlen(usbDevInfo->deviceDetails.pdoName));

	do
	{
		pDrvCtl = &((CUSBTraceApp *)AfxGetApp())->m_utDrvCtl;

		retVal = pDrvCtl->SendControl(IOCTL_UTDRV_RESET_DEVICE,
			&usbDevInfo->deviceObjectAddress,
			sizeof(usbDevInfo->deviceObjectAddress),
			NULL,
			0,
			&bytesRet);
	}
	while(FALSE);

	UT_LOG("[ResetDevice]Exit retVal = %d", retVal);

	return retVal;
}
