/***************************************************************************
*
* Copyright (C) 2004-2013 SysNucleus
*
* NAME:
*	
*	Init.c
*
* DESCRIPTION:
*
*	Driver initialization routines
*
*
* HISTORY:
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	Sep 12, 2004	-	1.0	-	Sreejith	-	Initial Version
*
****************************************************************************/

#include "precomp.h"

#ifdef ALLOC_PRAGMA
#pragma alloc_text(INIT, DriverEntry)
#pragma alloc_text(PAGE, utdrv_create)
#pragma alloc_text(PAGE, utdrv_close)
#pragma alloc_text(PAGE, utdrv_unload)
#endif

GLOBAL_STORAGE globalStorage;

extern KSPIN_LOCK g_writeSafeLock; 

/*
DESCRIPTION:

  Driver Entry Point

ARGUMENTS:

  [IN] driverObject - Points to driver object

  [IN] registryPath - Points to unicode string representing the
					  path to the driver specific key in the
					  registry
RETURN:

  NTSTATUS
*/
NTSTATUS 
DriverEntry(
			IN PDRIVER_OBJECT driverObject,
			IN PUNICODE_STRING registryPath
			)
{
	NTSTATUS status;

	// TODO: store registryPath in global structure

	utdrv_dbgPrint(("DriverEntry:[enter]\n"));
	utdrv_dbgPrint(("DriverEntry:[argument] driverObject = %X",
		driverObject));
	utdrv_dbgPrint(("DriverEntry:[argument] registryPath = %X\n",
		registryPath));

	driverObject->MajorFunction[IRP_MJ_CREATE] = utdrv_create;
	driverObject->MajorFunction[IRP_MJ_CLOSE] = utdrv_close;
	driverObject->MajorFunction[IRP_MJ_DEVICE_CONTROL] = utdrv_dispatchControl;

	driverObject->DriverUnload = utdrv_unload;

	status = utdrv_createDevice(driverObject);

	utdrv_dbgPrint(("DriverEntry:[exit] Status = %X\n",
		status));

	return status;
}

/*
DESCRIPTION:

  Create Device

ARGUMENTS:

  [IN] driverObject	- Points to driver object

RETURN:

  NTSTATUS
*/
NTSTATUS
utdrv_createDevice(
				IN PDRIVER_OBJECT driverObject
				)
{

	NTSTATUS status = STATUS_SUCCESS;
	UNICODE_STRING deviceName;
	PDEVICE_OBJECT deviceObject = NULL;

	utdrv_dbgPrint(("utdrv_createDevice:[enter]"));
	utdrv_dbgPrint(("utdrv_createDevice:[argument] driverObject = %X\n",
		driverObject));

	do
	{
		ASSERT(driverObject);

		// Create device object

		RtlInitUnicodeString(&deviceName,
			UTDRV_DEVICE_NAME);

		status = IoCreateDevice(driverObject,
			0,
			&deviceName,
			FILE_DEVICE_UNKNOWN,
			FILE_DEVICE_SECURE_OPEN,
			TRUE,
			&deviceObject);

		if(!NT_SUCCESS(status))
		{
			utdrv_dbgPrint(("utdrv_createDevice:[error] " \
				"IoCreateDevice failed"));

			break;
		}

		// Clean globalStorage

		RtlZeroMemory(&globalStorage, sizeof(GLOBAL_STORAGE));

		// Create symbolic link

		RtlInitUnicodeString(&globalStorage.dosDeviceName, 
			UTDRV_DOSDEVICE_NAME);

		status = IoCreateSymbolicLink(&globalStorage.dosDeviceName, 
			&deviceName);

		if(!NT_SUCCESS(status))
		{
			utdrv_dbgPrint(("utdrv_createDevice:[error] " \
				"IoCreateSymbolicLink failed"));

			IoDeleteDevice(deviceObject);

			break;
		}

		// Store deviceObject

		globalStorage.deviceObject = deviceObject;

		// Initialize numMonitoredDevices

		globalStorage.numMonitoredDevices = 0;
		
		// Initialize tableLock

		KeInitializeSpinLock(&globalStorage.tableLock);

		// Initialize logQueue
		{
			utdrv_initQ(&globalStorage.logQueue);

			KeInitializeSpinLock(&globalStorage.logQueueLock);
		}

		// Initialize newDeviceQueue
		{
			utdrv_initQ(&globalStorage.newDeviceQueue);

			KeInitializeSpinLock(&globalStorage.newDeviceQueueLock);
		}

		// Initialize events
		{
			globalStorage.logDataAvailableEvent = NULL;
			globalStorage.newDeviceArrivalEvent = NULL;
		}

		// Initialize g_writeSafeLock

		KeInitializeSpinLock(&g_writeSafeLock);

		// Initialize timestamp type
		globalStorage.tsType = TS_TYPE_PRECISION;
	}
	while(FALSE);

	utdrv_dbgPrint(("utdrv_createDevice:[exit] status = %X\n", 
		status));

	return status;
}

/*
DESCRIPTION:

  Free all resources allocated in DriverEntry

ARGUMENTS:

  None

RETURN:

  VOID
*/
VOID
utdrv_deInit()
{
	utdrv_dbgPrint(("utdrv_deInit:[enter]\n"));

	// Dereference events if registered

	if(globalStorage.logDataAvailableEvent)
	{
		ObDereferenceObject(globalStorage.logDataAvailableEvent);

		globalStorage.logDataAvailableEvent = NULL;
	}

	if(globalStorage.newDeviceArrivalEvent)
	{
		ObDereferenceObject(globalStorage.newDeviceArrivalEvent);

		globalStorage.newDeviceArrivalEvent = NULL;
	}

	// Free all queues (logData and newDeviceQueue)

	utdrv_freeAllQueues();

	utdrv_dbgPrint(("utdrv_deInit:[exit]\n"));
}

/*
DESCRIPTION:

  Free all Queues

ARGUMENTS:

  None

RETURN:

  VOID
*/
VOID
utdrv_freeAllQueues()
{
	PLOG_DATA logData = NULL;
	PDEVICE_OBJECT deviceObject = NULL;
	ULONG deviceObjectAddrLen = 0;
	ULONG logDataLen = 0;
	KIRQL oldIrql;

	utdrv_dbgPrint(("utdrv_freeAllQueues:[enter]\n"));

	// Free all LOG_DATA items in the queue

	KeAcquireSpinLock(&globalStorage.logQueueLock, &oldIrql);
	{
		while(!utdrv_isQueueEmpty(&globalStorage.logQueue))
		{
			utdrv_popQ(&globalStorage.logQueue, &logData, &logDataLen);

			if(logData)
			{
				ExFreePool(logData);
			}
		}
	}
	KeReleaseSpinLock(&globalStorage.logQueueLock, oldIrql);

	// Free all PDEVICE_OBJECT items in the queue

	KeAcquireSpinLock(&globalStorage.newDeviceQueueLock, &oldIrql);
	{
		while(!utdrv_isQueueEmpty(&globalStorage.newDeviceQueue))
		{
			utdrv_popQ(&globalStorage.newDeviceQueue, &deviceObject, &deviceObjectAddrLen);
		}
	}
	KeReleaseSpinLock(&globalStorage.newDeviceQueueLock, oldIrql);

	utdrv_dbgPrint(("utdrv_freeAllQueues:[exit]\n"));
}

/*
DESCRIPTION:

  Free all resources allocated in DriverEntry

ARGUMENTS:

  [IN] driverObject - Points to driver object

RETURN:

  VOID
*/
VOID
utdrv_unload(
			 IN PDRIVER_OBJECT driverObject
			 )
{
	utdrv_dbgPrint(("utdrv_unload:[enter]\n"));
	utdrv_dbgPrint(("utdrv_unload:[argument] driverObject = %X\n",
		driverObject));

	ASSERTMSG("SymboliclinkName: Non NULL expected", 
		&globalStorage.dosDeviceName);

	// Delete symbolic link

	IoDeleteSymbolicLink(&globalStorage.dosDeviceName);
	
	// Delete device object

	IoDeleteDevice(globalStorage.deviceObject);

	// Free all resources

	utdrv_deInit();

	utdrv_dbgPrint(("utdrv_unload:[exit]\n"));
}
