/***************************************************************************
*
* Copyright (C) 2004-2013 SysNucleus
*
* NAME:
*	
*	Log.cpp
*
* DESCRIPTION:
*
*	Implementation of logging. Getting and displaying logged data.
*	
*
* HISTORY: 
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	Sep 30, 2004	-	1.0	-	Sreejith	-	Initial Version
*
*	July 14,2005	-	1.1	-	Sreejith	-	Device Name displayed *always*.
*
*	Sep 24, 2005	-	1.1	-	Sreejith	-	Added functions for application
*												logging (UT_LOG)
*
*	Feb 6, 2006		-	1.3	-	Sreejith	-	1. Added Background Logging
*												2. Added Continuous Logging
*
*	Mar 21, 2007	-	2.0	-	Sreejith	-	1. Improved logging performance
*												2. Added class decoding
*
*	Dec 28, 2008	-	2.0.2-	Sreejith	-	1. Fixed autoscroll problem
*												2. Changed capture buffer full
*												   text for eval version
*												3. Added data snippet
*
*	Feb 19, 2008	-	2.1.0-	Sreejith	-	Timestamp format modified 
*
*	March 19, 2008	-	2.1.0-	Sreejith	-	1. Modified DeteleTillThisEntry
*												   to fix scrolling problem while 
*												   continous capture
*												2. Fixed the autoscroll problem
*												   in main logging thread
*
*	Dec 08, 2008	-	2.2.6-	Sreejith,	-	1. Fixed bug in ProcessContinuousCapturing
*								Dhanya			2. Added 'capture to file' feature
*
*	Jan 3, 2012		-	2.7	-	Sreejith	-	Capture buffer (mem mapped file) has been
*												modified to map sections/views in small chunks
*												to decrease memory requirements. 
*
*	March 28, 2013	-	2.8	-	Sreejith	-	Added support for system timestamp (along with 
*												high precision timestamps)
*
****************************************************************************/

#include "stdafx.h"
#include <winioctl.h>
#include "UtDrvCtl.h"
#include "DriverMon.h"
#include "log.h"

#include "wdm.h"
#include "ntddk.h"
#include "ntstatus.h"
#include "..\utdrv\ioctl.h"
#include "IrpUrbTextUtils.h"
#include "DeviceClassManager.h"

extern CDeviceClassManager g_deviceClassManager;
extern ULONG logBufferSize;

HANDLE hFileAppLog; 
CFile  *pFileAppLog;

int nSequenceNumber = 0;
ULONG splitBufferCount = 0;
UCHAR g_tsType = TS_TYPE_PRECISION;

/*
DESCRIPTION:

  Thread which gets and displays logged data

ARGUMENTS:

  [IN] pParam	- Points to loggingThread Parameter

RETURN:

  UINT
*/
UINT LoggingThread(LPVOID pParam)
{
	BOOL retVal = FALSE, filterPass = FALSE, terminateThread = FALSE;
	BOOL dataCheckedIn = FALSE;
	DWORD bytesRet = 0;
	int i;
	
	PLOG_PARAM logParam = NULL;
	CMainFrame *pMainFrame = NULL;
	CListCtrl *pListLogData = NULL;
	CUtDrvCtl *pUtDrvCtl = NULL;
	CDriverMon *pDriverMon = NULL;
	CSFHelper *pSFHelper = NULL, *pSFTrigger = NULL;
	CUSBView *pUSBView = NULL;
	PCHAR deviceName = NULL;

	GET_LOGDATA_SIZE_IN inGetLogDataSize = {0};
	
	PVOID data = NULL;
	ULONG dataSize = 0;

	PLOG_DATA logData = NULL;
	ULONG logDataSize = 0;

	DWORD dwEvent = 0;

	do
	{
		// Get and check input parameters

		logParam		= (PLOG_PARAM)pParam;

		pMainFrame		= logParam->pMainFrame;
		pListLogData	= logParam->pLogList;
		pUtDrvCtl		= logParam->pUtDrvCtl;
		pDriverMon		= logParam->pDriverMon;
		pSFHelper		= logParam->pSFHelper;
		pSFTrigger		= logParam->pSFTrigger;

		if((NULL == logParam) || (NULL == pMainFrame) || (NULL == pListLogData) || \
			(NULL == pUtDrvCtl) || (NULL == pDriverMon) || (NULL == pSFHelper) || \
			(NULL == pSFTrigger))
		{
			break;
		}

		g_tsType = pMainFrame->m_uchTimeStampType;

		UT_LOG("[LoggingThread] Activated!");

		splitBufferCount = 0;

		pUSBView = &(pMainFrame->m_wndUSBView.m_wndDlg);

		// Logging loop

		while(TRUE)
		{
			// Wait for events:
			// TerminateEvent or LogDataAvailableEvent or NewDeviceArrivalEvent
			
			dwEvent = WaitForMultipleObjects(3,
						logParam->hEvents,
						FALSE,
						INFINITE);

			while(TRUE)
			{
				// Process the events which are SET

				if(!ProcessEvents(logParam, pDriverMon, pUtDrvCtl))
				{
					// Terminate logging thread
					
					AfxEndThread(0, TRUE);
					return 0;
				}

				// Get logData Size

				memset(&inGetLogDataSize, 0, sizeof(GET_LOGDATA_SIZE_IN));

				retVal = pUtDrvCtl->SendControl(
					IOCTL_UTDRV_GET_LOGDATA_SIZE,
					NULL,
					0,
					&inGetLogDataSize,
					sizeof(GET_LOGDATA_SIZE_IN),
					&bytesRet);

				if((FALSE == retVal) || (0 == inGetLogDataSize.dataLen))
				{
					break;
				}

				// Allocate for logData packets and initialize

				dataSize = inGetLogDataSize.dataLen;
				data = malloc(dataSize);

				if(NULL == data)
				{
					// Stop monitoring

					::PostMessage(pMainFrame->m_hWnd, WM_TOGGLE_CAPTURE, 0, 0);

					// Terminate logging thread
					
					AfxEndThread(0, TRUE);

					return 0;
				}

				// Get logData

				retVal = pUtDrvCtl->SendControl(
					IOCTL_UTDRV_GET_LOGDATA,
					&inGetLogDataSize.numPackets,
					sizeof(USHORT),
					data,
					dataSize,
					&bytesRet);

				if(FALSE == retVal)
				{
					free(data);
					data = NULL;
					break;
				}

				// Populate log view list

				logData = (PLOG_DATA)data;

				// Added in V2.1.0, Build 41 on March 19, 2008
				// dataCheckedIn variable keeps track whether data
				// is actualled checked in to the log view, this is 
				// used to adjust autoscrolling

				dataCheckedIn = FALSE;

				for(i=0; i < inGetLogDataSize.numPackets; i++)
				{
					logDataSize = logData->logDataSize;

					// Check log buffer size limitations

					if(LogBufferFull(pMainFrame, logBufferSize, logDataSize))
					{
						// Terminate logging thread
						terminateThread = TRUE;
						break;
					}

					// Apply Filter

					filterPass = ApplyFilter(logData, logParam, &deviceName);

					if(!filterPass)
					{
						// Continue with next packet
						logData = (PLOG_DATA)((ULONG_PTR)logData + logDataSize);
						continue;
					}

					// Modified for enabling Capture to File 
					// on Dec 18th 2008, V2.2.6 (Build 55)
					
					if(pMainFrame->m_bCaptureToFile)
					{
						if(pMainFrame->m_pFileHandle)
						{
							// Add LogData

							try
							{
								pMainFrame->m_pFileHandle->Write(logData, 
									logDataSize);							
								logBufferSize += logDataSize;
							}
							catch(CFileException *e)
							{
								e->Delete();
								terminateThread = TRUE;
							}

							if(terminateThread)
							{
								break;
							}
						}
					}
					else						
					{
						// Facilitate Continuous Capturing

						if(pMainFrame->m_bCaptureNonStop)
						{
							ProcessContinuousCapturing(pListLogData, pMainFrame,
								&logBufferSize, logDataSize);
						}

						// Check in logged data

						if(!CheckInLoggedData(logParam, logData, logDataSize, 
							&logBufferSize, deviceName))
						{
							// Terminate logging thread
							terminateThread = TRUE;
							break;
						}
						else
						{
							dataCheckedIn = TRUE;
						}
					}

					// Check Trigger

					if(CheckTriggerCondition(pSFTrigger, pMainFrame, logData))
					{
						// Terminate logging thread
						terminateThread = TRUE;
						break;
					}

					// Next packet

					logData = (PLOG_DATA)((ULONG_PTR)logData + logDataSize);

					// Auto Scroll

					if(0 == i%50)
					{
						AutoScroll(logParam);
					}
				}

				// Added in V2.0.1, Build 37 on Dec 28, 2007
				// to make scrolling consistent

				// Modified in V2.1.0 Build 41 on March 19, 2008
				// to avoid unnecesarry scrolling to the last logged
				// data even when no data is checked in but is captured (hub)

				if(dataCheckedIn)
				{
					AutoScroll(logParam);
				}

				// Free allocation for logData packets

				free(data);
				data = NULL;

				if(terminateThread)
				{
					AutoScroll(logParam);
					AfxEndThread(0, TRUE);
					return 0;
				}
			}
		}

	}while(FALSE);

	// Stop monitoring

	::PostMessage(pMainFrame->m_hWnd, WM_TOGGLE_CAPTURE, 0, 0);

	return 0;
}

/*
DESCRIPTION:

  Auto scroll to the last logged request

ARGUMENTS:

  [IN] logParam		- Points to LOG_PARAM

RETURN:

  None
*/
void AutoScroll(PLOG_PARAM logParam)
{
	if(logParam->bAutoScroll)
	{
		int index = logParam->pLogList->GetItemCount() - 1;

		logParam->pLogList->EnsureVisible(index, TRUE);
	}
}

/*
DESCRIPTION:

  Check the events SET and process them

ARGUMENTS:

  [IN] logParam		- Points to LOG_PARAM

  [IN] pDriverMon	- Points to CDriverMon object

  [IN] pUtDrvCtl	- Points to CUtDrvCtl object

RETURN:

  BOOL, FALSE if TerminateEvent is SET
*/
BOOL ProcessEvents(PLOG_PARAM logParam, CDriverMon *pDriverMon, CUtDrvCtl *pUtDrvCtl)
{
	BOOL retVal = TRUE;
	DWORD dwEvent;	

	do
	{
		// Check for TerminateEvent

		dwEvent = WaitForSingleObject(
			logParam->hEvents[TERMINATE_EVENT],
			0);

		if(WAIT_OBJECT_0 == dwEvent)
		{
			// Terminate logging thread
			retVal = FALSE;
			break;
		}

		// Check for NewDeviceArrivalEvent

		dwEvent = WaitForSingleObject(
			logParam->hEvents[DEVARRIVAL_EVENT],
			0);

		if(WAIT_OBJECT_0 == dwEvent)
		{
			// Reset event

			ResetEvent(logParam->hEvents[DEVARRIVAL_EVENT]);

			// Get newly arrived devices

			UpdateNewlyArrivedDevices(pDriverMon, pUtDrvCtl);
		}
	
	}while(FALSE);

	return retVal;
}

/*
DESCRIPTION:

  Check in logData to internal buffers

ARGUMENTS:

  [IN] logParam			- Points to LOG_PARAM

  [IN] logData			- Points to LOG_DATA

  [IN] logDataSize		- Size of logData

  [IN] pLogBufferSize	- Points to log buffer size

  [IN] deviceName		- Points to device name string

RETURN:

  BOOL, TRUE if check in is successfull
*/
BOOL CheckInLoggedData(PLOG_PARAM logParam, PLOG_DATA logData, ULONG logDataSize, 
					   PULONG pLogBufferSize, PCHAR deviceName)
{
	BOOL retVal = FALSE;
	CMainFrame *pMainFrame = logParam->pMainFrame;
	PLOG_DATA targetLogData;

	do
	{
		// Copy logData to memory mapped log buffer file

		targetLogData = (PLOG_DATA)pMainFrame->GetMappedAddress((ULONG_PTR)pMainFrame->m_pLogBufferCurrent);

		if(!targetLogData)
		{
			break;
		}

		memcpy(targetLogData, logData, logDataSize);

		if(FALSE == pMainFrame->m_bCaptureBackground)
		{
			// Display logged data

			retVal = AddLogDataToList(logParam->pLogList,
				targetLogData,
				(ULONG_PTR)pMainFrame->m_pLogBufferCurrent, 
				deviceName, 
				logParam->bAutoScroll); 
		}
		else
		{
			// Bypass. Don't add logData to UI if
			// background logging is enabled.

			pMainFrame->m_nLogToLoad++;
			retVal = TRUE;
		}

	}while(FALSE);

	if(FALSE == retVal)
	{
		// Log might have reached its maximum size limit.
		// Or adding new list view entry might have failed.
		// In either case stop monitoring and exit thread

		::PostMessage(pMainFrame->m_hWnd, WM_TOGGLE_CAPTURE, 0, 0);
	}
	else
	{
		pMainFrame->m_pLogBufferCurrent = \
			(PVOID)((ULONG_PTR)pMainFrame->m_pLogBufferCurrent + logDataSize);

		*pLogBufferSize += logDataSize;
	}

	return retVal;
}

/*
DESCRIPTION:

  Checks if trigger should be activated

ARGUMENTS:

  [IN] pSFTrigger	- Points to CSFHelper object

  [IN] pMainFrame	- Points to CMainFrame object

  [IN] logData		- Points to LOG_DATA

RETURN:

  BOOL, TRUE if trigger condition is satified
*/
BOOL CheckTriggerCondition(CSFHelper *pSFTrigger, CMainFrame *pMainFrame,
						   PLOG_DATA logData)
{
	BOOL triggerPass = FALSE;

	if(pSFTrigger->m_bApplyTrigger)
	{
		if(pSFTrigger->CheckForMatch(logData))
		{
			// Stop monitoring

			::PostMessage(pMainFrame->m_hWnd, WM_TOGGLE_CAPTURE, 0, 0);

			// Prompt user

			MessageBox(NULL, "Trigger condition satisfied !", 
				"USBTrace", 
				MB_ICONINFORMATION);

			triggerPass = TRUE;
		}
	}

	return triggerPass;
}

/*
DESCRIPTION:

  Process continuous capturing

ARGUMENTS:

  [IN] pListLogData			- Points to log list control

  [IN] pMainFrame			- Points to CMainFrame object

  [IN][OUT] pLogBufferSize	- Points to log buffer size

  [IN] logDataSize			- Size of logData

RETURN:

  void
*/
void ProcessContinuousCapturing(CListCtrl *pListLogData, CMainFrame *pMainFrame, 
							   ULONG *pLogBufferSize, ULONG logDataSize)
{
	ULONG logBufferSize = *pLogBufferSize;

	if(logBufferSize <= (ULONG)(pMainFrame->m_maxLogBufferSize/2) && \
		((logBufferSize + logDataSize) > (ULONG)(pMainFrame->m_maxLogBufferSize/2)) \
	  )
	{
		// We are logging in Buffer #1
		// Buffer #1 cannot accomodate the current logData

		if(!pMainFrame->m_bCaptureBackground)
		{
			// Delete all log entries in Buffer #2
			DeleteTillThisEntry(pListLogData, pMainFrame->m_nLogFilledBufferCount);

			// Store the itemcount (last seq number) in Buffer #1
			pMainFrame->m_nLogFilledBufferCount = pListLogData->GetItemCount();
		}
		else
		{
			// Capture in background

			// Remove entries in Buffer #2
			pMainFrame->m_nLogToLoad -= splitBufferCount;

			nSequenceNumber += splitBufferCount;

			// Store num entries in Buffer #1
			splitBufferCount = pMainFrame->m_nLogToLoad;

			pMainFrame->m_pLogBuffer1End = pMainFrame->m_pLogBufferCurrent;
		}

		// Continuous log starts from Buffer #1 base

		pMainFrame->m_pLogContinuousBufferBase = \
			pMainFrame->m_pLogBufferBase;

		// Move to start of Buffer #2

		pMainFrame->m_pLogBufferCurrent = \
			pMainFrame->m_pLogBuffer2Base;

		*pLogBufferSize = pMainFrame->m_maxLogBufferSize/2;
	}
	//
	// '>' changed to '>=' on March 28, 2008, V2.1.0 Build 42
	//
	else if((logBufferSize + logDataSize) >= (ULONG)pMainFrame->m_maxLogBufferSize)
	{
		// We are logging in Buffer #2 & 
		// Buffer #2 cannot accomodate the current logData

		if(!pMainFrame->m_bCaptureBackground)
		{
			// Delete all log entries in Buffer #1
			DeleteTillThisEntry(pListLogData, pMainFrame->m_nLogFilledBufferCount);

			// Store the itemcount in Buffer #1
			pMainFrame->m_nLogFilledBufferCount = pListLogData->GetItemCount();
		}
		else
		{
			// Capture in background

			// Remove entries in Buffer #1
			pMainFrame->m_nLogToLoad -= splitBufferCount;

			nSequenceNumber += splitBufferCount;
			
			// Store num entries in Buffer #2
			splitBufferCount = pMainFrame->m_nLogToLoad;

			pMainFrame->m_pLogBuffer2End = pMainFrame->m_pLogBufferCurrent;
		}

		// Continuous log starts from Buffer #2 base

		pMainFrame->m_pLogContinuousBufferBase = \
			pMainFrame->m_pLogBuffer2Base;

		// Move to start of Buffer #1

		pMainFrame->m_pLogBufferCurrent = \
			pMainFrame->m_pLogBufferBase;

		*pLogBufferSize = 0;
	}
}

/*
DESCRIPTION:

  Check if log buffer is full

ARGUMENTS:

  [IN] pMainFrame		- CMainFrame pointer

  [IN] logBufferSize	- Size of the log buffer

  [IN] logDataSize		- Size of logData

RETURN:

  BOOL, TRUE if log buffer is full.
*/
BOOL LogBufferFull(CMainFrame *pMainFrame, ULONG logBufferSize, ULONG logDataSize)
{
	BOOL logFull = FALSE;
	BOOL bNonStopCapture = FALSE;

	// Added in V2.2.6 Build 55
	// When 'capture to file' is enabled, non-stop
	// capturing will be internally disabled

	if(!pMainFrame->m_bCaptureToFile)
	{
		bNonStopCapture = pMainFrame->m_bCaptureNonStop;
	}

	if(!bNonStopCapture  && \
	   ((logBufferSize + logDataSize) >= pMainFrame->m_maxLogBufferSize))
	{
		// Stop monitoring

		::PostMessage(pMainFrame->m_hWnd, WM_TOGGLE_CAPTURE, 0, 0);

		// Prompt user

		MessageBox(NULL, "The capture buffer has reached its maximum size limit. "
			"Capture operation is stopped.\n\n"
			"To prevent this happening again, please increase the size of the capture buffer.\n\n"
			"Before starting the next capture, please clear the log.\n",
			"USBTrace",
			MB_ICONINFORMATION);

		logFull = TRUE;
	}

	if(bNonStopCapture  && \
	   (logDataSize > pMainFrame->m_maxLogBufferSize/2))
	{
		// Stop monitoring

		::PostMessage(pMainFrame->m_hWnd, WM_TOGGLE_CAPTURE, 0, 0);

		// Prompt user

		MessageBox(NULL, "Continuous capture had to be stopped.\n"
			"Requests with individual size larger than capture buffer size were encountered.\n"
			"To prevent this happening again, please increase the size of the capture buffer.\n\n"
			"Before starting the next capture, please clear the log.\n",
			"USBTrace",
			MB_ICONINFORMATION);

		logFull = TRUE;
	}

	return logFull;
}

/*
DESCRIPTION:

  Apply filter to captured logData

ARGUMENTS:

  [IN] logData		- Points to LOG_DATA

  [IN] logParam		- Points to LOG_PARAM

  [OUT] deviceName	- Device Name corresponding to logData	

RETURN:

  BOOL, TRUE if passed through filter
*/
BOOL ApplyFilter(PLOG_DATA logData, PLOG_PARAM logParam, PCHAR *deviceName)
{
	BOOL filterPass;
	CMainFrame *pMainFrame = logParam->pMainFrame;
	CUSBView *pUSBView = &(pMainFrame->m_wndUSBView.m_wndDlg);

	// 1. Filter the logData against the deviceObjects under monitor
	// 2. Filter against any custom filters selected by the user

	filterPass = FilterLogData(logData, 
		logParam->pDriverMon, 
		pUSBView,
		logParam->pSFHelper, 
		deviceName);

	// 3. If the logData is initiated by USBTrace itself, then discard

	if(!logData->urbPresent && (pMainFrame->m_threadId == logData->threadId))
	{
		filterPass = FALSE;
	}

	return filterPass;
}

/*
DESCRIPTION:

  Delete all log entries till the given sequence number

ARGUMENTS:

  [IN] pListLogData	- Points to ListCtrl

  [IN] nSeqNum		- Last sequence number to be deleted

RETURN:

  VOID
*/
VOID DeleteTillThisEntry(CListCtrl *pListLogData, UINT nSeqNum)
{
	pListLogData->ShowWindow(FALSE);

	for(int i=nSeqNum; i >= 1; i--)
	{
		pListLogData->DeleteItem(i-1);
	}

	pListLogData->ShowWindow(TRUE);
}

/*
DESCRIPTION:

  Update newly arrived devices (DEVICE_OBJECTs)

ARGUMENTS:

  [IN] pDriverMon	- Points to CDriverMon Object Instance

  [IN] pUtDrvCtl	- Points to CUtDrvCtl (Driver Control) Instance

RETURN:

  VOID
*/
VOID UpdateNewlyArrivedDevices(CDriverMon *pDriverMon, CUtDrvCtl *pUtDrvCtl)
{
	BOOL retVal;
	DWORD bytesRet;
	PDEVICE_OBJECT newDeviceObject = NULL;
	PMONITORED_DRIVER monitoredDriver = NULL;
	LONG numMonitoredDrivers = 0;

	UT_LOG("[UpdateNewlyArrivedDevices]Enter");

	do
	{
		// Send GET_NEW_DEVOBJECT IOCTL

		UT_LOG("[UpdateNewlyArrivedDevices]SendControl(IOCTL_UTDRV_GET_NEW_DEVOBJECT)");

		retVal = pUtDrvCtl->SendControl(IOCTL_UTDRV_GET_NEW_DEVOBJECT, 
			NULL, 
			0,
			&newDeviceObject,
			sizeof(newDeviceObject),
			&bytesRet);

		UT_LOG("[UpdateNewlyArrivedDevices]SendControl retVal = %d", retVal);

		if(FALSE == retVal)
		{
			break;
		}

		// Clean MONITORED_DRIVER

		numMonitoredDrivers = InterlockedExchangeAdd(
			&pDriverMon->m_nNumMonitoredDrivers,
			0);

		memset(&(pDriverMon->m_sMonitoredDrivers[numMonitoredDrivers]),
			0,
			sizeof(MONITORED_DRIVER));

		monitoredDriver = &pDriverMon->m_sMonitoredDrivers[numMonitoredDrivers];

		// Add new DEVICE_OBJECT
		
		monitoredDriver->IATPatchInfo.deviceObject = newDeviceObject;

		// Set bNewlyArrivedDevice Flag

		monitoredDriver->bNewlyArrivedDevice = TRUE; 

		// Increment number of monitored drivers count

		InterlockedIncrement(&(pDriverMon->m_nNumMonitoredDrivers));
	}
	while(retVal);

	UT_LOG("[UpdateNewlyArrivedDevices]Exit");
}

/*
DESCRIPTION:

  Filters logData. Decides if the log is to be displayed

ARGUMENTS:

  [IN] logData		- Points to LOG_DATA

  [IN] pDriverMon	- Points to CDriverMon Object Instance

  [IN] pUSBView		- Points to CUSBView Object instance

  [IN] pSFHelper	- Points to CSFHelper Object Instance

  [OUT] deviceName	- Points to the address of the deviceName string
					  This parameter on return can be NULL

RETURN:

  BOOL (TRUE if log is to be displayed)
*/
BOOL FilterLogData(PLOG_DATA logData, 
				   CDriverMon *pDriverMon,
				   CUSBView *pUSBView,
				   CSFHelper *pSFHelper, 
				   PCHAR *deviceName)
{
	BOOL retVal = FALSE;
	PMONITORED_DRIVER pMonitoredDriver = NULL;
	PUSBDEVICEINFO usbDeviceInfo = NULL;
	ULONG numMonitoredDrivers = 0;
	LONG i = 0, j = 0, numDrivers = 0;

	do
	{
		*deviceName = NULL;

		// Check if the log corresponds to monitored device_objects

		pMonitoredDriver = pDriverMon->m_sMonitoredDrivers;

		numDrivers = InterlockedExchangeAdd(&(pDriverMon->m_nNumMonitoredDrivers), 0);

		for(i = numDrivers; i > 0; i--)
		{
			// Ignore if hidden entry

			if(pMonitoredDriver[i-1].bHide || 
				pMonitoredDriver[i-1].IATPatchInfo.pipeInfoMonitor)
			{
				continue;
			}

			// Filter

			usbDeviceInfo = pMonitoredDriver[i-1].usbDeviceInfo;

			for(j = 0; j < 2; j++)
			{
				if(usbDeviceInfo)
				{
					if(logData->deviceObject && \
					   (logData->deviceObject == usbDeviceInfo->deviceObjectAddress)) 
					{
						*deviceName = usbDeviceInfo->deviceName;
						retVal = TRUE;
						break;
					}

					if(logData->lowerDeviceObject && \
					   (logData->lowerDeviceObject == usbDeviceInfo->deviceObjectAddress))
					{
						retVal = TRUE;
					}
				}

				usbDeviceInfo = pMonitoredDriver[i-1].lowerUsbDeviceInfo;
			}

			// Filter against Newly Arrived devices

			if(pMonitoredDriver[i-1].bNewlyArrivedDevice)
			{
				if((logData->deviceObject == pMonitoredDriver[i-1].IATPatchInfo.deviceObject) || \
				   (logData->lowerDeviceObject == pMonitoredDriver[i-1].IATPatchInfo.deviceObject))
				{
					retVal = TRUE;

					#ifdef DEVICE_CLASS_DECODING_ENABLED
					{
						g_deviceClassManager.ProcessRequest(logData);
					}
					#endif
				}		
			}

			if(*deviceName)
			{
				break;
			}
		}

		// Added on 14th July, 2005 to display
		// device name always instead of device 
		// object address

		// Get device name if not already found

		if(NULL == *deviceName)
		{
			pUSBView->FindDeviceNameWrapper(logData->deviceObject, deviceName);
		}

		// Check if the log corresponds to selected filters

		if(retVal)
		{
			if(pSFHelper->m_bApplyFilter)
			{
				retVal = pSFHelper->CheckForMatch(logData);
			}
		}
	}
	while(FALSE);

	return retVal;
}

/*
DESCRIPTION:

  Adds LOG_DATA to list control.

ARGUMENTS:

  [IN] pListLogData		- Points to CListCtrl displaying 
						  log headers

  [IN] logData			- Points to LOG_DATA

  [IN] logDataOffset	- Offset of logData within capture buffer	

  [IN] deviceName	- Points to the DeviceName 

  [IN] bAutoScroll	- Whether to auto scroll the log list to the most recent entry

RETURN:

  BOOL
*/
BOOL AddLogDataToList(CListCtrl *pListLogData, 
					  PLOG_DATA logData, 
					  ULONG_PTR logDataOffset,
					  PCHAR deviceName,
					  BOOL bAutoScroll)
{
	BOOL retVal = TRUE;
	ULONG i, index;
	CString strBuffer, strBufferType, strType;

	ASSERT(pListLogData);
	ASSERT(logData);

	do
	{
		index = pListLogData->GetItemCount();

		// Check for list view limit

		if(index == INT_MAX)
		{
			UT_LOG("[AddLogDataToList]ListView : Max limit reached\n");

			retVal = FALSE;

			break;
		}

		// Sequence Number

		strBuffer.Format("%d", nSequenceNumber++);

		if((-1) == pListLogData->InsertItem(index, strBuffer))
		{
			UT_LOG("[AddLogDataToList]InsertItem(pListLogData) failed\n");

			retVal = FALSE;

			break;
		}

		// Added in v1.3.1, Sep 18,2006
		// Start of log Entry
		
		if(!logData->irpPtr && (START_OF_LOG == logData->threadId))
		{
			strBuffer = _T("START");
			pListLogData->SetItemText(index, LOG_LIST_COLUMN_TYPE, strBuffer);

			if(g_tsType == TS_TYPE_PRECISION)
			{
				strBuffer = _T("0.000000");
			}
			else if(g_tsType == TS_TYPE_SYSTEM)
			{
				SYSTEMTIME timeSys;
				GetLocalTime(&timeSys);

				strBuffer.Format("%d.%d.%d.%03d", timeSys.wHour, timeSys.wMinute,
					timeSys.wSecond, timeSys.wMilliseconds);
			}

			pListLogData->SetItemText(index, LOG_LIST_COLUMN_TS, strBuffer);

			strBuffer = _T("START OF LOG");
			pListLogData->SetItemText(index, LOG_LIST_COLUMN_REQUEST, strBuffer);

			pListLogData->SetItem(index, 0, LVIF_IMAGE, NULL, 2, 
					0, LVIS_OVERLAYMASK, NULL);

			pListLogData->SetItemData(index, -1);

			break;
		}

		// Set LOG_DATA as context

		pListLogData->SetItemData(
			index,
			logDataOffset);

		// TimeStamp format modified in V2.1.0 Build 39 (Feb 19, 2008)
		// to [Seconds.MicroSeconds] & the timing resolution has been improved

		// Time Stamp

		if(g_tsType == TS_TYPE_PRECISION)
		{
			strBuffer.Format("%d.%06ld", logData->timeStamp.second,
				logData->timeStamp.mSecond);
		}
		// Added System TimeStamp option
		else if(g_tsType == TS_TYPE_SYSTEM)
		{
			strBuffer.Format("%d.%d.%d.%03d", logData->timeStamp.hour,
				logData->timeStamp.minute, logData->timeStamp.second,
				(logData->timeStamp.mSecond/1000));
		}
	
		pListLogData->SetItemText(index, LOG_LIST_COLUMN_TS, strBuffer);

		// Request Type & Request Code
		{
			// Get request type text
			strBufferType = GetTypeText(logData);

			// Get request code text
			GetRequestText(logData, strBuffer);

			// Added on July 12, 2007 (v2.0)
			// Get class specific request text & type text if available

			#ifdef DEVICE_CLASS_DECODING_ENABLED
			{
				CString strClassReq;

				if(g_deviceClassManager.GetRequestInfo(GET_REQUEST_TEXT, INFOGEN_STYLE_TEXT, 
					logData, strClassReq, strType))
				{
					strBuffer = _T("(") + strClassReq + _T(") ") + strBuffer;
					strBufferType = strType;
				}
			}
			#endif

			// Request Type (Stack.MajorFunction/Class Type)
			pListLogData->SetItemText(index, LOG_LIST_COLUMN_TYPE, strBufferType);

			// Request code
			pListLogData->SetItemText(index, LOG_LIST_COLUMN_REQUEST, strBuffer);
		}

		// I/O

		pListLogData->SetItemText(index, LOG_LIST_COLUMN_IO, GetDirection(logData));

		// Endpoint Number

		if(0xFF != logData->endPointAddresss)
		{
			strBuffer.Format("%X", logData->endPointAddresss);
		}
		else
		{
			strBuffer = "-";
		}
		
		pListLogData->SetItemText(index, LOG_LIST_COLUMN_ENDPOINT, strBuffer);

		// Target Device Object

		if(deviceName)
		{
			pListLogData->SetItemText(index, LOG_LIST_COLUMN_DO, deviceName);
		}
		else
		{
			strBuffer.Format("0x%X", logData->deviceObject);
			pListLogData->SetItemText(index, LOG_LIST_COLUMN_DO, strBuffer);
		}

		// IRP

		strBuffer.Format("0x%X", logData->irpPtr);
		pListLogData->SetItemText(index, LOG_LIST_COLUMN_IRP, strBuffer);

		// Status

		strBuffer = GetNTStatusString(logData->irp.IoStatus.Status);
		pListLogData->SetItemText(index, LOG_LIST_COLUMN_STATUS, strBuffer);

		// Data Snippet

		if(logData->displayBuffer)
		{
			CString strData;
			PVOID bufferPtr;
			USHORT urbSize = 0;

			strBuffer.Empty();

			urbSize = (logData->urbPresent) ? logData->urbHeader.Length : \
											sizeof(struct _URB_HEADER);

			bufferPtr = (PVOID)((PUCHAR)&(logData->urbHeader) + urbSize);

			for(i=0; (i < logData->bufferLen) && (i < MAX_DATA_SNIP_LEN); i++)
			{
				strData.Format("%02X ", ((PUCHAR)bufferPtr)[i]);
				strBuffer += strData;
			}

			if(i < logData->bufferLen)
			{
				strBuffer += _T("..");
			}

			pListLogData->SetItemText(index, LOG_LIST_COLUMN_DATA, strBuffer);
		}

		// Data Length

		strBuffer.Format("%ld", (logData->displayBuffer)?logData->bufferLen:0);
		pListLogData->SetItemText(index, LOG_LIST_COLUMN_BUFFERLEN, strBuffer);

		// Added on May 25, 2009 in v2.3.9 (Build 62)
		// Set Comment Icon as NULL

		if(logData->pComment)
		{
			pListLogData->SetItem(index, 0, LVIF_IMAGE, NULL, 
				1, 0, LVIS_OVERLAYMASK, NULL);
		}

	}while(FALSE);

	return retVal;
}

/*
DESCRIPTION:

  Get direction text

ARGUMENTS:

  [IN] logData		- Points to LOG_DATA

RETURN:

  Direction string
*/
PCHAR GetDirection(PLOG_DATA logData)
{
	if(logData->in)
	{
		return "IN";
	}
	else
	{
		return "OUT";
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
	CHAR buffer[UTAPP_DBGBUFFER_LEN] = {0};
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
