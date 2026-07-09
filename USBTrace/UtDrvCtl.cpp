/***************************************************************************
*
* Copyright (C) 2004 SysNucleus
*
* NAME:
*	
*	UtDrvCtl.cpp (UtDrvCtl - UsbTrace Driver Control)
*
*
* DESCRIPTION:
*
*	Implementation of the CUtDrvCtl Class 
*	
*
*
* HISTORY: 
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	Sep 30, 2004	-	1.0	-	Sreejith	-	Initial Version
*
****************************************************************************/

#include "stdafx.h"
#include "UtDrvCtl.h"
#include "log.h"

#include <CRTDBG.H>
#include <string.h>
#include <winioctl.h>
#include <Winsvc.h>

CUtDrvCtl::CUtDrvCtl()
{
	m_driverLoaded = FALSE;
	m_hService = 0;
	m_hDriver = INVALID_HANDLE_VALUE;

	strcpy_s(m_driverName, sizeof(m_driverName), UTDRV_NAME);
	strcpy_s(m_serviceName, sizeof(m_serviceName), UTDRV_SERVICE_NAME);
}

CUtDrvCtl::~CUtDrvCtl()
{
}

/*
DESCRIPTION:

  Loads device driver.

  1.Creates driver service.
  2.Starts service

ARGUMENTS:

  None

RETURN:

  BOOL
*/
BOOL CUtDrvCtl::LoadDriver()
{
	BOOL retVal = FALSE;
	CHAR driverPath[MAX_PATH] = {0};
	SC_HANDLE hSCManager = NULL;

	do
	{
		if(m_driverLoaded)
		{
			break;
		}

		_ASSERT(m_driverName);
		_ASSERT(m_serviceName);

		// Get path to driver binary

		if(0 == GetWindowsDirectory(driverPath, MAX_PATH))
		{
			UT_LOG("[LoadDriver]GetWindowsDirectory Failed");

			retVal = FALSE;
			break;
		}

		strcat_s(driverPath, "\\system32\\drivers\\");
		strcat_s(driverPath, m_driverName);

		// Get handle to SCManager

		hSCManager = OpenSCManager(NULL, NULL, SC_MANAGER_ALL_ACCESS);

		if(NULL == hSCManager)
		{
			UT_LOG("[LoadDriver]OpenSCManager Failed");

			retVal = FALSE;
			break;
		}

		// Check opening service

		m_hService = OpenService(hSCManager, m_serviceName, SERVICE_ALL_ACCESS);

		if(NULL == m_hService)
		{
			// Service does not exist. So create service

			// Create service

			m_hService = CreateService(hSCManager,
				m_serviceName,
				m_serviceName,
				SERVICE_ALL_ACCESS,
				SERVICE_KERNEL_DRIVER,
				SERVICE_DEMAND_START,
				SERVICE_ERROR_NORMAL,
				driverPath,
				NULL,
				NULL,
				NULL,
				NULL,
				NULL);

			if(NULL == m_hService)
			{
				UT_LOG("[LoadDriver]CreateService Failed");

				retVal = FALSE;
				break;
			}
		}

		// Start service

		retVal = StartService(m_hService, 0, NULL);

		if(FALSE == retVal)
		{
			if(ERROR_SERVICE_ALREADY_RUNNING != GetLastError())
			{
				UT_LOG("[LoadDriver]StartService Failed");
				
				// Close service handle

				CloseServiceHandle(m_hService);
				
				break;
			}
		}

		// Open handle

		retVal = OpenDriverHandle();

		if(FALSE == retVal)
		{
			UT_LOG("[LoadDriver]OpenDriverHandle Failed");

			// Close service handle

			CloseServiceHandle(m_hService);

			break;
		}

		m_driverLoaded = TRUE;

	}while(FALSE);

	if(NULL != hSCManager)
	{
		CloseServiceHandle(hSCManager);
	}

	return retVal;
}

/*
DESCRIPTION:

  Opens driver and saves handle

ARGUMENTS:

  None

RETURN:

  BOOL
*/
BOOL CUtDrvCtl::OpenDriverHandle()
{
	BOOL retVal = FALSE;

	do
	{
		if(NULL == m_hService)
		{
			TRACE("[OpenDriverHandle]Service not created");
			break;
		}

		// Open handle

		m_hDriver = CreateFile(UTDRV_SYMLINK_NAME,
			(GENERIC_READ|GENERIC_WRITE),
			0,
			NULL,
			OPEN_EXISTING,
			0,
			NULL);

		if(INVALID_HANDLE_VALUE == m_hDriver)
		{
			TRACE("[OpenDriverHandle]CreateFile failed");
			
			break;
		}

		retVal = TRUE;
		
	}while(FALSE);

	return retVal;
}

/*
DESCRIPTION:

  Close driver handle

ARGUMENTS:

  None

RETURN:

  BOOL
*/
BOOL CUtDrvCtl::CloseDriverHandle()
{
	BOOL retVal = FALSE;

	do
	{
		if(INVALID_HANDLE_VALUE == m_hDriver)
		{
			TRACE("[CloseDriverHandle]Driver handle Invalid");
			break;
		}

		// Close handle

		retVal = CloseHandle(m_hDriver);

	}while(FALSE);

	return retVal;
}


/*
DESCRIPTION:

  UnLoads device driver service.

ARGUMENTS:

  None

RETURN:

  BOOL
*/
BOOL CUtDrvCtl::UnLoadDriver()
{
	BOOL retVal = FALSE;
	SC_HANDLE hSCManager = NULL;
	SC_HANDLE hService = NULL;

	do
	{
 		if(FALSE == m_driverLoaded)
		{
			TRACE("[UnLoadDriver]Driver not loaded");
			break;
		}

		retVal = CloseDriverHandle();

		if(FALSE == retVal)
		{
			TRACE("[UnLoadDriver]CloseDriverHandle Failed");
		}

		#ifdef UTDRV_UNLOAD_DRIVER
		{
			SERVICE_STATUS serviceStatus;

			//-------------------------------------------------
			// Note: UTDRV not unloaded for reliability
			//-------------------------------------------------
			// Unloading the driver on application exit leads
			// to system crash if IRPs are returned with
			// STATUS_PENDING by any of the drivers which
			// were monitored.
			//
			// As a workaround/fix the utdrv service
			// is never unloaded/deleted once started
			//-------------------------------------------------

			// Stop service

			retVal = ControlService(m_hService, SERVICE_CONTROL_STOP, &serviceStatus);

			if(FALSE == retVal)
			{
				TRACE("[UnLoadDriver]ControlService SERVICE_CONTROL_STOP Failed");
			}

			// Delete service

			retVal = DeleteService(m_hService);

			if(FALSE == retVal)
			{
				TRACE("[UnLoadDriver]DeleteService Failed");
			}
		}
		#endif

		m_driverLoaded = FALSE;

	}while(FALSE);

	if(NULL != m_hService)
	{
		CloseServiceHandle(m_hService);
	}

	return retVal;
}

/*
DESCRIPTION:

  Sends IOCTLs to utdrv

ARGUMENTS:

  [IN]  controlCode	- IOCTL Code
  [IN]  inBuffer	- Pointer to input buffer
  [IN]  inSize		- Pointer to input buffer size
  [OUT] outBuffer	- Pointer to output buffer
  [OUT] outSize		- Pointer to output buffer size
  [OUT] bytesRet	- Pointer to bytes returned

RETURN:

  BOOL
*/
BOOL CUtDrvCtl::SendControl(DWORD controlCode, LPVOID inBuffer, DWORD inSize,
							LPVOID outBuffer, DWORD outSize, LPDWORD bytesRet)
{
	BOOL retVal = FALSE;
	
	do
	{
		if(FALSE == m_driverLoaded)
		{
			TRACE("[SendControl] Driver	not loaded");

			break;
		}

		retVal = DeviceIoControl(m_hDriver, 
			controlCode,
			inBuffer,
			inSize,
			outBuffer,
			outSize,
			bytesRet,
			0);

		if(FALSE == retVal)
		{
			TRACE("[SendControl]DeviceIoControl failed");
			break;
		}

	}while(FALSE);

	return retVal;
}
