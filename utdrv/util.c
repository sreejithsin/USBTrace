/***************************************************************************
*
* Copyright (C) 2004-2014 SysNucleus
*
* NAME:
*	
*	util.c
*
* DESCRIPTION:
*
*	General utility routines
*
*
* HISTORY: 
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	Sep 12, 2004	-	1.0	-	Sreejith	-	Initial Version
*
*	July 13, 2005	-	1.1	-	Sreejith	-	Added utdrv_writeMemorySafe
*
*	Sep 30, 2005	-	1.1	-	Sreejith	-	Removed getting lower device
*												object in the function,
*												utdrv_fillDeviceObjectInfo
*
*	Nov 8, 2005		-	1.2	-	Sreejith	-	Made the g_writeSafeLock
*												dispatcher object global,
*												to avoid crashes.
*
*	June 2, 2010	-	2.1.6 -	Sreejith	-	Added mem validation checks in
*												utdrv_getEndPointAddress 
*
*	March 18, 2013	-	2.3	-	Sreejith	-	Modified utdrv_getEndPointAddress to
*												_not_ get EP address for USB 3.0
*
*	August 28, 2014	-	2.4	-	Sreejith	-	Added utdrv_resetDevice
*												Added utdrv_sniffPipeInfo
*
****************************************************************************/

#include "precomp.h"

extern GLOBAL_STORAGE globalStorage;

// Added in v1.2
//
// SpinLock for utdrv_writeMemorySafe.
// Dispatcher objects should be allocated from
// NonPaged memory. 

KSPIN_LOCK g_writeSafeLock; 

/*
DESCRIPTION:

  Finds deviceObject given symbolic link name

ARGUMENTS:

  [IN]  symbolicLinkName - Points to symbolic link name

  [OUT] deviceObject	 - Points to Pointer to deviceObject

RETURN:

  NTSTATUS
*/
NTSTATUS
utdrv_getDeviceObject(
					  IN PCHAR symbolicLinkName,
					  OUT PDEVICE_OBJECT *deviceObject
					  )
{
	NTSTATUS status;
	ANSI_STRING objectNameAnsi;
	UNICODE_STRING objectName;
	PFILE_OBJECT fileObject = NULL;

	utdrv_dbgPrint(("utdrv_getDeviceObject:[enter]"));
	utdrv_dbgPrint(("utdrv_getDeviceObject:[argument] *deviceObject = %X",
		deviceObject));
	utdrv_dbgPrint(("utdrv_getDeviceObject:[argument] symbolicLinkName = %X\n",
		symbolicLinkName));

	//
	// This function uses IoGetDeviceObjectPointer to get the
	// device object pointer from device name. IoGetDeviceObject
	// pointer fails if the IR_MJ_CREATE is failed/not handled
	// by the corresponding device. 
	//
	// In cases where IoGetDeviceObjectPointer fails 
	// IRP_MN_QUERY_DEVICE_RELATIONS/BusRelations is used.
	// 
	// ASSUMPTION:
	// Host controllers and (root) hubs are expected to 
	// pass IoGetDeviceObjectPointer.
	//
	
	do
	{
		if(NULL == symbolicLinkName)
		{
			status = STATUS_UNSUCCESSFUL;
			break;
		}

		// Convert symbolicLinkName to unicode

		RtlInitAnsiString(&objectNameAnsi, symbolicLinkName);

		status = RtlAnsiStringToUnicodeString(
			&objectName,
			&objectNameAnsi,
			TRUE);

		if(!NT_SUCCESS(status))
		{
			utdrv_dbgPrint(("utdrv_getDeviceObject:[error] \
				RtlAnsiStringToUnicodeString failed"));
			
			break;
		}

		// Get DeviceObject Pointer

		status = IoGetDeviceObjectPointer(&objectName,
			FILE_READ_DATA,
			&fileObject,
			deviceObject);

		if(!NT_SUCCESS(status))
		{
			utdrv_dbgPrint(("utdrv_getDeviceObject:[error] \
				IoGetDeviceObjectPointer failed"));
			
			break;
		}

		// Dereference object

		ObDereferenceObject(fileObject);

	}while(FALSE);

	// TODO:
	// Free objectName.Buffer

	utdrv_dbgPrint(("utdrv_getDeviceObject:[exit] status = %X\n", 
		status));
	
	return status;
}

/*
DESCRIPTION:

  Finds lowerDeviceObject of a given deviceObject

ARGUMENTS:

  [IN]  fdo					- Points to functional device object

  [OUT] lowerDeviceObject	- Points to Pointer to lowerDeviceObject

RETURN:

  NTSTATUS
*/
NTSTATUS
utdrv_getLowerDeviceObject(
						   IN PDEVICE_OBJECT fdo,
						   OUT PDEVICE_OBJECT *lowerDeviceObject
						   )
{
	NTSTATUS status = STATUS_UNSUCCESSFUL;
	PDEVICE_OBJECT pdo = NULL;
	PDEVICE_OBJECT lDevObj = NULL;
	PDEVICE_OBJECT  uDevObj = NULL;

	utdrv_dbgPrint(("utdrv_getLowerDeviceObject:[enter]"));
	utdrv_dbgPrint(("utdrv_getLowerDeviceObject:[argument] fdo = %X",
		fdo));
	utdrv_dbgPrint(("utdrv_getLowerDeviceObject:[argument] lowerDeviceObject = %X\n",
		lowerDeviceObject));
	
	do
	{
		// Get device PDO first

		status = utdrv_getTargetDevicePdo(fdo, &pdo);

		if(!NT_SUCCESS(status))
		{
			utdrv_dbgPrint(("utdrv_getLowerDeviceObject:[error] " \
				"utdrv_getTargetDevicePdo failed"));
			
			break;
		}

		// Now, find the lowerDeviceObject of the fdo

		lDevObj = pdo;

		while(TRUE)
		{
			// Get attached device

			uDevObj = lDevObj->AttachedDevice;

			// If uDevObj is NULL then
			// lDevObj has no device object attached
			// to it

			if(NULL == uDevObj)
			{
				status = STATUS_UNSUCCESSFUL;
				break;
			}

			// Check if uDevObj equals fdo
			
			if(uDevObj == fdo)
			{
				// Match found. uDevObj equals fdo
				// Now, fdo->lowerDeviceObject == lDevObj

				break;
			}
			else
			{
				lDevObj = uDevObj;
			}
		}

		if(NT_SUCCESS(status))
		{
			*lowerDeviceObject = lDevObj;
		}

	}while(FALSE);

	utdrv_dbgPrint(("utdrv_getLowerDeviceObject:[exit] status = %X\n", 
		status));
	
	return status;
}

/*
DESCRIPTION:

  Get PDO of a given deviceObject using
  IRP_MN_QUERY_DEVICE_RELATIONS/TargetDeviceRelation

ARGUMENTS:

  [IN]  fdo	- Points to functional device object

  [OUT] pdo	- Points to Pointer to PDO

RETURN:

  NTSTATUS
*/
NTSTATUS
utdrv_getTargetDevicePdo(
						 IN PDEVICE_OBJECT fdo,
						 OUT PDEVICE_OBJECT *pdo
						 )
{
	NTSTATUS status;
	KEVENT event;
	PIRP irp = NULL;
	IO_STATUS_BLOCK ioStatusBlock;
	PIO_STACK_LOCATION stack = NULL;
	PDEVICE_RELATIONS deviceRelations = NULL;

	utdrv_dbgPrint(("utdrv_GetTargetDevicePdo:[enter]"));
	utdrv_dbgPrint(("utdrv_GetTargetDevicePdo:[argument] fdo = %X",
		fdo));
	utdrv_dbgPrint(("utdrv_GetTargetDevicePdo:[argument] pdo = %X\n",
		pdo));

	do
	{
		// Initialize event

		KeInitializeEvent(&event, NotificationEvent, FALSE);

		// Build IRP

		irp = IoBuildSynchronousFsdRequest(IRP_MJ_PNP,
			fdo,
			NULL,
			0,
			NULL,
			&event,
			&ioStatusBlock);

		if(NULL == irp)
		{
			utdrv_dbgPrint(("utdrv_GetTargetDevicePdo:[error] " \
				"IoBuildSynchronousFsdRequest failed"));

			status = STATUS_INSUFFICIENT_RESOURCES;
			break;
		}

		// Setup stack

		stack = IoGetNextIrpStackLocation(irp);
		stack->MinorFunction = IRP_MN_QUERY_DEVICE_RELATIONS;
		stack->Parameters.QueryDeviceRelations.Type = TargetDeviceRelation;

		// Initialize status to error in case the bus driver decides 
		// not to set it correctly

		irp->IoStatus.Status = STATUS_NOT_SUPPORTED;

		// Send IRP

		status = IoCallDriver(fdo, irp);

		// Wait if STATUS_PENDING

		if(STATUS_PENDING == status)
		{
			KeWaitForSingleObject(&event, Executive, KernelMode, FALSE, NULL);
			status = ioStatusBlock.Status;
		}

		// Get pdo on STATUS_SUCCESS

		if(NT_SUCCESS(status))
		{
			deviceRelations = (PDEVICE_RELATIONS)ioStatusBlock.Information;

			if(deviceRelations)
			{
				// Get device pdo address

				*pdo = deviceRelations->Objects[0];

				// Free deviceRelations

				ExFreePool(deviceRelations);

				// Dereference PDO
				//
				// The bus driver, before giving the PDO
				// in response to TargetDeviceRelation
				// references the PDO (ObRefereceObject)

				ObDereferenceObject(*pdo);
			}
		}
		else
		{
			utdrv_dbgPrint(("utdrv_GetTargetDevicePdo:[error] " \
				"IoCallDriver failed"));
		}

	}while(FALSE);

	utdrv_dbgPrint(("utdrv_GetTargetDevicePdo:[exit] status = %X\n", 
		status));

	return status;
}

/*
DESCRIPTION:

  Get device Object from device name using
  IRP_MN_QUERY_DEVICE_RELATION/BusRelations

NOTE:

  !!Warning!!
  This Pnp Irp is documented as NOT to be used by
  a driver. This is meant to be used only by the
  Pnp Manager. 

IMPLEMENTATION NOTE:

  This function is used to get the device objects of the usb devices 
  which fails IoGetDeviceObjectPointer (or fails IRP_MJ_CREATE).

  IRP_MN_QUERY_DEVICE_RELATION(BusRelations) is sent to the hub device
  object to which the device is attached. In return the hub DO returns 
  the list of PDOs created by it. Among these PDOs, find the DO whose
  name matches the given device name. Find the attached device of that 
  PDO to get the device DO

ARGUMENTS:

  [IN] symbolicLinkName		  - Points to symboliclink name of the device

  [IN] parentSymbolicLinkName - Points to the symboliclink name of the 
								parent device

  [OUT] deviceObject		  - Points to the address of the device object

RETURN:

  NTSTATUS
*/
NTSTATUS
utdrv_getDeviceObjectMethod2(
							 IN PCHAR symbolicLinkName,
							 IN PCHAR parentSymbolicLinkName,
							 OUT PDEVICE_OBJECT *deviceObject
							 )
{
	NTSTATUS status;
	KEVENT event;
	PIRP irp = NULL;
	IO_STATUS_BLOCK ioStatusBlock;
	PIO_STACK_LOCATION stack = NULL;
	PDEVICE_RELATIONS deviceRelations = NULL;

	PDEVICE_OBJECT parentDeviceObject = NULL;

	utdrv_dbgPrint(("utdrv_getDeviceObjectMethod2:[enter]"));
	utdrv_dbgPrint(("utdrv_getDeviceObjectMethod2:[argument] symbolicLinkName = %X",
		symbolicLinkName));
	utdrv_dbgPrint(("utdrv_getDeviceObjectMethod2:[argument] parentSymbolicLinkName = %X",
		parentSymbolicLinkName));
	utdrv_dbgPrint(("utdrv_getDeviceObjectMethod2:[argument] deviceObject = %X\n",
		deviceObject));

	do
	{
		*deviceObject = NULL;

		// Get the device object of the parent device

		status = utdrv_getDeviceObject(parentSymbolicLinkName, &parentDeviceObject);

		if(!NT_SUCCESS(status))
		{
			utdrv_dbgPrint(("utdrv_getDeviceObjectMethod2:[error] " \
				"utdrv_getDeviceObject failed"));
			break;
		}

		// Initialize event

		KeInitializeEvent(&event, NotificationEvent, FALSE);

		// Build IRP

		irp = IoBuildSynchronousFsdRequest(IRP_MJ_PNP,
			parentDeviceObject,
			NULL,
			0,
			NULL,
			&event,
			&ioStatusBlock);

		if(NULL == irp)
		{
			utdrv_dbgPrint(("utdrv_getDeviceObjectMethod2:[error] " \
				"IoBuildSynchronousFsdRequest failed"));

			status = STATUS_INSUFFICIENT_RESOURCES;
			break;
		}

		// Setup stack

		stack = IoGetNextIrpStackLocation(irp);
		stack->MinorFunction = IRP_MN_QUERY_DEVICE_RELATIONS;
		stack->Parameters.QueryDeviceRelations.Type = BusRelations;

		// Initialize status to error in case the bus driver decides 
		// not to set it correctly

		irp->IoStatus.Status = STATUS_NOT_SUPPORTED;

		// Send IRP

		status = IoCallDriver(parentDeviceObject, irp);

		// Wait if STATUS_PENDING

		if(STATUS_PENDING == status)
		{
			KeWaitForSingleObject(&event, Executive, KernelMode, FALSE, NULL);
			status = ioStatusBlock.Status;
		}

		if(NT_SUCCESS(status))
		{
			deviceRelations = (PDEVICE_RELATIONS)ioStatusBlock.Information;

			if(deviceRelations)
			{
				ULONG i = 0;

				for(i=0; i < deviceRelations->Count; i++)
				{
					// Get device pdo address

					PDEVICE_OBJECT pdo = deviceRelations->Objects[i];

					// Dereference PDO
					//
					// The bus driver, before giving the PDO
					// in response to BusRelations
					// references the PDO (ObRefereceObject)

					ObDereferenceObject(pdo);

					// Check if the device object matches the
					// given device name

					status = utdrv_doesDOMatch(pdo, symbolicLinkName);

					if(NT_SUCCESS(status))
					{
						*deviceObject = pdo->AttachedDevice;
						break;
					}
				}

				// Free deviceRelations

				ExFreePool(deviceRelations);
			}
		}
		else
		{
			utdrv_dbgPrint(("utdrv_getDeviceObjectMethod2:[error] " \
				"IoCallDriver failed"));
		}

	}while(FALSE);

	utdrv_dbgPrint(("utdrv_getDeviceObjectMethod2:[exit] status = %X\n", 
		status));

	return status;
}

/*
DESCRIPTION:

  Gets name (ANSI_STRING) of the given
  object

ARGUMENTS:

  [IN] object		- Points to Object

  [OUT] objectName	- Points to Object Name

NOTE:

  objectName should be freed later using RtlFreeAnsiString upon
  successful completion of this function.

RETURN:

  NTSTATUS
*/
NTSTATUS
utdrv_getObjectName(
					IN PVOID object,
					OUT PANSI_STRING objectName
					)
{
	NTSTATUS status = STATUS_UNSUCCESSFUL;
	ULONG reqLength = 0;
	POBJECT_NAME_INFORMATION objectNameInfo = NULL;

	utdrv_dbgPrint(("utdrv_getObjectName:[enter]"));
	utdrv_dbgPrint(("utdrv_getObjectName:[argument] object = %X",
		object));
	utdrv_dbgPrint(("utdrv_getObjectName:[argument] objectName = %X\n",
		objectName));

	ASSERTMSG("object: NULL not expected", object);
	ASSERTMSG("objectName: NULL not expected", objectName);

	do
	{
		if((NULL == object) || (NULL == objectName))
		{
			break;
		}

		// Find length required to hold object name information

		status = ObQueryNameString(object, NULL, 0, &reqLength);

		if(STATUS_INFO_LENGTH_MISMATCH != status)
		{
			utdrv_dbgPrint(("utdrv_getObjectName:[error] " \
				"ObQueryNameString(1) failed"));
			break;
		}

		// Allocate memory for object name information

		objectNameInfo = ExAllocatePoolWithTag(NonPagedPool,
			reqLength,
			UTDRV_TAG);

		// Get device name

		status = ObQueryNameString(object, objectNameInfo, reqLength, &reqLength);

		if(!NT_SUCCESS(status))
		{
			utdrv_dbgPrint(("utdrv_getObjectName:[error] " \
				"ObQueryNameString(2) failed"));
			break;
		}

		// Convert device name from unicode to ansi

		status = RtlUnicodeStringToAnsiString(objectName,
			&objectNameInfo->Name,
			TRUE);

		if(!NT_SUCCESS(status))
		{
			utdrv_dbgPrint(("utdrv_getObjectName:[error] " \
				"RtlUnicodeStringToAnsiString failed"));
			break;
		}
	}
	while(FALSE);

	if(objectNameInfo)
	{
		ExFreePool(objectNameInfo);
	}

	utdrv_dbgPrint(("utdrv_getObjectName:[exit] status = %X\n", 
		status));
	
	return status;
}

/*
DESCRIPTION:

  Checks if the given device object corresponds
  to the given device name

ARGUMENTS:

  [IN] deviceObject - Points to Device Object

  [IN] deviceName	- Points to Device Name

RETURN:

  NTSTATUS
*/
NTSTATUS
utdrv_doesDOMatch(
				  IN PDEVICE_OBJECT deviceObject,
				  IN PCHAR deviceName
				  )
{
	NTSTATUS status = STATUS_UNSUCCESSFUL;
	ANSI_STRING deviceNameAnsi;
	SIZE_T compEqual = 0;

	utdrv_dbgPrint(("utdrv_doesDOMatch:[enter]"));
	utdrv_dbgPrint(("utdrv_doesDOMatch:[argument] deviceObject = %X",
		deviceObject));
	utdrv_dbgPrint(("utdrv_doesDOMatch:[argument] deviceName = %X\n",
		deviceName));

	ASSERTMSG("deviceObject: NULL not expected", deviceObject);
	ASSERTMSG("deviceName: NULL not expected", deviceName);

	do
	{
		// Clean

		RtlZeroMemory(&deviceNameAnsi, sizeof(ANSI_STRING));

		// Get Device Object Name

		status = utdrv_getObjectName(deviceObject, &deviceNameAnsi);

		if(!NT_SUCCESS(status))
		{
			utdrv_dbgPrint(("utdrv_doesDOMatch:[error] " \
				"utdrv_getObjectName failed"));
			break;
		}

		// Check for device name match

		compEqual = RtlCompareMemory(deviceNameAnsi.Buffer,
			deviceName,
			deviceNameAnsi.Length);

		if(compEqual == deviceNameAnsi.Length)
		{
			status = STATUS_SUCCESS;
		}
		else
		{
			status = STATUS_UNSUCCESSFUL;
		}

	}while(FALSE);

	// Cleanup

	if(deviceNameAnsi.Buffer)
	{
		RtlFreeAnsiString(&deviceNameAnsi);
	}

	utdrv_dbgPrint(("utdrv_doesDOMatch:[exit] status = %X\n", 
		status));

	return status;
}

/*
DESCRIPTION:

  Gets info of child device objects of the given driver

ARGUMENTS:

  [IN] inGetChildDeviceObjects	- Points to GET_CHILD_DEVICE_OBJECTS_IN structure

  [OUT] outDeviceObjectsInfo	- Points to DEVICE_OBJECTS_INFO_OUT structure

RETURN:

  NTSTATUS
*/
NTSTATUS
utdrv_getChildDeviceObjectsInfo(
								IN PGET_CHILD_DEVICE_OBJECTS_IN inGetChildDeviceObjects,
								OUT PDEVICE_OBJECTS_INFO_OUT outDeviceObjectsInfo
								)
{
	NTSTATUS status = STATUS_UNSUCCESSFUL;
	ANSI_STRING driverNameAnsi;
	UNICODE_STRING driverName;

	PDRIVER_OBJECT driverObject = NULL;
	PDEVICE_OBJECT deviceObject = NULL;

	ULONG i = 0;

	utdrv_dbgPrint(("utdrv_getChildDeviceObjectsInfo:[enter]"));
	utdrv_dbgPrint(("utdrv_getChildDeviceObjectsInfo:[argument] inGetChildDeviceObjects = %X",
		inGetChildDeviceObjects));
	utdrv_dbgPrint(("utdrv_getChildDeviceObjectsInfo:[argument] outDeviceObjectsInfo = %X\n",
		outDeviceObjectsInfo));

	ASSERTMSG("inGetChildDeviceObjects: NULL not expected", inGetChildDeviceObjects);
	ASSERTMSG("outDeviceObjectsInfo: NULL not expected", outDeviceObjectsInfo);

	do
	{
		if((NULL == inGetChildDeviceObjects) || (NULL == outDeviceObjectsInfo))
		{
			break;
		}
		
		// Convert driverName to unicode

		RtlInitAnsiString(&driverNameAnsi, inGetChildDeviceObjects->driverName);

		status = RtlAnsiStringToUnicodeString(
			&driverName,
			&driverNameAnsi,
			TRUE);

		if(!NT_SUCCESS(status))
		{
			utdrv_dbgPrint(("utdrv_getChildDeviceObjectsInfo:[error] \
				RtlAnsiStringToUnicodeString failed"));
			
			break;
		}

		// Get DRIVER_OBJECT
		{
			status = ObReferenceObjectByName(&driverName,
				OBJ_CASE_INSENSITIVE,
				NULL,
				FILE_READ_DATA,
				*IoDriverObjectType,
				KernelMode,
				NULL,
				&driverObject);

			if(!NT_SUCCESS(status))
			{
				utdrv_dbgPrint(("utdrv_getChildDeviceObjectsInfo:[error] \
					ObReferenceObjectByName failed"));
				break;
			}

			ObDereferenceObject(driverObject);
			RtlFreeUnicodeString(&driverName);
		}

		// Get first DEVICE_OBJECT

		deviceObject = driverObject->DeviceObject;

		// Iterate through the device object chain
		// adding info to the the out buffer

		while(deviceObject)
		{
			if(inGetChildDeviceObjects->numberOfDeviceObjects)
			{
				// Check if requested number of device objects
				// is exeeded

				if(i > inGetChildDeviceObjects->numberOfDeviceObjects)
				{
					break;
				}

				// Fill output struct

				status = utdrv_fillDeviceObjectInfo(deviceObject, 
					driverObject,
					&outDeviceObjectsInfo->devObjectInfo[i]);

				if(!NT_SUCCESS(status))
				{
					utdrv_dbgPrint(("utdrv_getChildDeviceObjectsInfo:[error] \
						utdrv_fillDeviceObjectInfo failed"));

					break;
				}
			}

			// Next 
			
			i++;
			deviceObject = deviceObject->NextDevice;
		}

		if(NT_SUCCESS(status))
		{
			outDeviceObjectsInfo->numberOfDeviceObjects = i;
		}
		else
		{
			outDeviceObjectsInfo->numberOfDeviceObjects = 0;
		}
	}
	while(FALSE);

	utdrv_dbgPrint(("utdrv_getChildDeviceObjectsInfo:[exit] status = %X\n", 
		status));

	return status;
}

/*
DESCRIPTION:

  Gets device stack info attached to the given device object.

ARGUMENTS:

  [IN] inGetDeviceStack			- Points to Device Stack IN structure

  [OUT] outDeviceObjectsInfo	- Points to Device Objects Info 

RETURN:

  NTSTATUS
*/
NTSTATUS
utdrv_getDeviceStackInfo(
						 IN PGET_DEVICE_STACK_IN inGetDeviceStack,
						 OUT PDEVICE_OBJECTS_INFO_OUT outDeviceObjectsInfo
						 )
{
	NTSTATUS status = STATUS_SUCCESS;
	PDEVICE_OBJECT deviceObject = NULL;
	PDEVICE_OBJECT attDeviceObject = NULL;
	ULONG i = 0;

	utdrv_dbgPrint(("utdrv_getAttDeviceObjectInfo:[enter]"));
	utdrv_dbgPrint(("utdrv_getAttDeviceObjectInfo:[argument] inGetDeviceStack = %X",
		inGetDeviceStack));
	utdrv_dbgPrint(("utdrv_getAttDeviceObjectInfo:[argument] outDeviceObjectsInfo = %X\n",
		outDeviceObjectsInfo));

	ASSERTMSG("inGetDeviceStack: NULL not expected", inGetDeviceStack);
	ASSERTMSG("outDeviceObjectsInfo: NULL not expected", outDeviceObjectsInfo);

	do
	{
		if((NULL == inGetDeviceStack) || (NULL == outDeviceObjectsInfo))
		{
			status = STATUS_UNSUCCESSFUL;
			break;
		}

		deviceObject = (PDEVICE_OBJECT)(inGetDeviceStack->deviceObjectAddress);

		attDeviceObject = deviceObject->AttachedDevice;

		while(attDeviceObject)
		{
			if(inGetDeviceStack->numberOfDeviceObjects)
			{
				// Fill output struct

				status = utdrv_fillDeviceObjectInfo(attDeviceObject, 
					attDeviceObject->DriverObject,
					&outDeviceObjectsInfo->devObjectInfo[i]);

				if(!NT_SUCCESS(status))
				{
					utdrv_dbgPrint(("utdrv_getAttDeviceObjectInfo:[error] \
						utdrv_fillDeviceObjectInfo failed"));

					break;
				}
			}

			// Next

			i++;
			attDeviceObject = attDeviceObject->AttachedDevice;
		}

		if(NT_SUCCESS(status))
		{
			outDeviceObjectsInfo->numberOfDeviceObjects = i;
		}
		else
		{
			outDeviceObjectsInfo->numberOfDeviceObjects = 0;
		}
	}
	while(FALSE);

	utdrv_dbgPrint(("utdrv_getAttDeviceObjectInfo:[exit] status = %X\n", 
		status));

	return status;
}

/*
DESCRIPTION:

  Fills _DEVICE_OBJECT_INFO_OUT structure

ARGUMENTS:

  [IN]  deviceObject			- Points to Device Object

  [OUT] deviceObjectInfo		- Points to Device Object Info struct

RETURN:

  NTSTATUS
*/
NTSTATUS
utdrv_fillDeviceObjectInfo(
						   IN PDEVICE_OBJECT deviceObject,
						   IN PDRIVER_OBJECT driverObject,
						   OUT PDEVICE_OBJECT_INFO deviceObjectInfo
						   )
{
	NTSTATUS status = STATUS_UNSUCCESSFUL;
	PDEVICE_OBJECT lowerDeviceObject = NULL;
	
	ANSI_STRING deviceObjectName;
	ANSI_STRING serviceName;

	utdrv_dbgPrint(("utdrv_fillDeviceObjectInfo:[enter]"));
	utdrv_dbgPrint(("utdrv_fillDeviceObjectInfo:[argument] deviceObject = %X",
		deviceObject));
	utdrv_dbgPrint(("utdrv_fillDeviceObjectInfo:[argument] deviceObjectInfo = %X\n",
		deviceObjectInfo));

	ASSERTMSG("deviceObject: NULL not expected", deviceObject);
	ASSERTMSG("deviceObjectInfo: NULL not expected", deviceObjectInfo);

	do
	{
		if((NULL == deviceObject) || (NULL == deviceObjectInfo))
		{
			break;
		}

		// Clean

		RtlZeroMemory(deviceObjectInfo, sizeof(DEVICE_OBJECT_INFO));

		// Fill output struct

		// DeviceObject Address

		deviceObjectInfo->deviceObjectAddress = (PVOID)deviceObject;

		// Added in V2.1.2.10, to prevent crash when 
		// deviceObject->driverObject is accessed during start capture

		// DriverObject address

		deviceObjectInfo->driverObjectAddress = (PVOID)driverObject;

		// DeviceName
		{
			// Clean

			RtlZeroMemory(&deviceObjectName, sizeof(ANSI_STRING));

			// Get Device Object Name

			status = utdrv_getObjectName(deviceObject, &deviceObjectName);

			if(!NT_SUCCESS(status))
			{
				utdrv_dbgPrint(("utdrv_getDeviceObjectInfo:[error] \
					utdrv_getObjectName failed"));
				break;
			}

			RtlCopyMemory(deviceObjectInfo->deviceName,
				deviceObjectName.Buffer,
				deviceObjectName.Length);

			// Add NULL

			deviceObjectInfo->deviceName[deviceObjectName.Length] = '\0';
		}

		// Service Name
		{
			// Clean

			RtlZeroMemory(&serviceName, sizeof(ANSI_STRING));

			// Get Service Name

			status = RtlUnicodeStringToAnsiString(&serviceName,
				&deviceObject->DriverObject->DriverExtension->ServiceKeyName,
				TRUE);

			if(!NT_SUCCESS(status))
			{
				utdrv_dbgPrint(("utdrv_getDeviceObjectInfo:[error] \
					RtlUnicodeStringToAnsiString failed"));
				break;
			}

			RtlCopyMemory(deviceObjectInfo->serviceName,
				serviceName.Buffer,
				serviceName.Length);

			// Add NULL

			deviceObjectInfo->serviceName[serviceName.Length] = '\0';
		}
	}
	while(FALSE);

	// Cleanup

	if(deviceObjectName.Buffer)
	{
		RtlFreeAnsiString(&deviceObjectName);
	}

	if(serviceName.Buffer)
	{
		RtlFreeAnsiString(&serviceName);
	}

	utdrv_dbgPrint(("utdrv_fillDeviceObjectInfo:[exit] status = %X\n", 
		status));

	return status;
}

/*
DESCRIPTION:

  Gets Endpoint Address from PipeHandle.

ARGUMENTS:

  [IN] pipeHandle - Pipe Handle

RETURN:

  UCHAR - Endpoint address
*/
UCHAR
utdrv_getEndPointAddress(
						 IN USBD_PIPE_HANDLE pipeHandle
						 )
{
	UCHAR epAddr = 0;
	int i;

	utdrv_dbgPrint(("utdrv_getEndPointAddress:[enter]"));
	utdrv_dbgPrint(("utdrv_getEndPointAddress:[argument] pipeHandle = %X\n",
		pipeHandle));
	
	//------------------------------------------------
	// ! Warning !
	//------------------------------------------------
	// This function uses undocumented information.
	// In Win2k/WinXp PipeHandle is the address of a 
	// structure, whose byte in the 6th offset is the
	// endpoint address
	//
	// P I P (E/H) X X EA <- Enpoint Address
	// ----------- ---
	//     ^        ^
	//  signature   unkown field
	//------------------------------------------------

	//---------------------------------------------------------
	// Code check for USB 3.0 whose drivers are provided
	// by NEC. The pipe handle is an array index and not 
	// a pointer to a structure like MS hcd drivers. So
	// ignore finding EP address for USB 3.0 till MS releases
	// 3.0 HCD drivers
	//---------------------------------------------------------

	if(pipeHandle && MmIsAddressValid(pipeHandle) && ((PCHAR)pipeHandle)[0] == 'P')
	{
		epAddr = *((PUCHAR)((PUCHAR)pipeHandle + 6));
	}
	else
	{
		// Invalid endpoint marker

		epAddr = 0xFF;

		// Check stored PIPE_DATA for PipeHandle and get EP Address

		for(i=0; i < globalStorage.numPipeEntries; i++)
		{
			if(globalStorage.pipeData[i].pipeHandle == pipeHandle)
			{
				epAddr = globalStorage.pipeData[i].epAddress;
				break;
			}
		}
	}

	utdrv_dbgPrint(("utdrv_getEndPointAddress:[exit] epAddr = %X\n", 
		epAddr));
	
	return epAddr;
}

/*
DESCRIPTION:

  Write safely to memory. This is used to patch 
  kernel mode code without bugchecks.

  Reference:
  http://msdn.microsoft.com/msdnmag/issues/1000/VTrace/default.aspx
  (Look under "Implementing VTrace in Windows 2000 ")

ARGUMENTS:

  [IN] dest		- Points to destination

  [IN] source	- Points to source

  [IN] length	- Length to write

RETURN:

  NTSTATUS - Status of the operation
*/
NTSTATUS 
utdrv_writeMemorySafe(char *dest, char *source, UCHAR length)
{
	NTSTATUS status = STATUS_UNSUCCESSFUL;
	KIRQL oldirql;
	PMDL mdl;
	PVOID writableAddress;

	utdrv_dbgPrint(("utdrv_writeMemorySafe:[enter]"));
	utdrv_dbgPrint(("utdrv_writeMemorySafe:[argument] dest = %X",
		dest));
	utdrv_dbgPrint(("utdrv_writeMemorySafe:[argument] source = %X",
		source));
	utdrv_dbgPrint(("utdrv_writeMemorySafe:[argument] length = %X\n",
		length));
	
	do
	{
		// Allocate MDL and map physical address to
		// writable NonPagedPool

		mdl = IoAllocateMdl((PVOID)dest, length, FALSE, FALSE, NULL);

		if(NULL == mdl)
		{
			utdrv_dbgPrint(("utdrv_writeMemorySafe:[error] \
				IoAllocateMdl failed"));
			break;
		}

		MmProbeAndLockPages(mdl, KernelMode, IoWriteAccess);

		writableAddress = MmGetSystemAddressForMdlSafe(mdl, NormalPagePriority);

		if(NULL == writableAddress)
		{
			utdrv_dbgPrint(("utdrv_writeMemorySafe:[error] \
				MmMapLockedPages failed"));

			MmUnlockPages(mdl);
			IoFreeMdl(mdl);
			break;
		}

		// It is imperative that no context switch happens during the
		// copying, so we protect the write with a spin lock. (Context
		// switches are disabled while a spin lock is held.)

		KeAcquireSpinLock(&g_writeSafeLock, &oldirql);
		{
			RtlCopyMemory(writableAddress, source, length);	
		}
		KeReleaseSpinLock(&g_writeSafeLock, oldirql);

		MmUnlockPages(mdl);
		IoFreeMdl(mdl);

		status = STATUS_SUCCESS;
	}
	while(FALSE);

	utdrv_dbgPrint(("utdrv_writeMemorySafe:[exit] status = %X\n", 
		status));
	
	return status;
}

/*
DESCRIPTION:

  Force device re-enumeration 

ARGUMENTS:

  [IN]  pdo - Device Object Pointer

RETURN:

  NTSTATUS
*/
NTSTATUS
utdrv_resetDevice(IN PDEVICE_OBJECT pdo)
{
	NTSTATUS status = STATUS_SUCCESS;
	KEVENT event;
	PIRP irp = NULL;
	PIO_STACK_LOCATION stack = NULL;
	IO_STATUS_BLOCK iostatus;

	do
	{
		KeInitializeEvent(&event, NotificationEvent, FALSE);

		irp = IoBuildDeviceIoControlRequest(IOCTL_INTERNAL_USB_CYCLE_PORT, 
			pdo, NULL, 0, NULL, 0, TRUE, &event, &iostatus);

		if(NULL == irp)
		{
			utdrv_dbgPrint(("utdrv_resetDevice:[error] " \
				"IoBuildSynchronousFsdRequest failed"));
			status = STATUS_INSUFFICIENT_RESOURCES;
			break;
		}

		stack = IoGetNextIrpStackLocation(irp);
		stack->MajorFunction = IRP_MJ_INTERNAL_DEVICE_CONTROL;
		stack->Parameters.DeviceIoControl.IoControlCode = IOCTL_INTERNAL_USB_CYCLE_PORT;

		status = IoCallDriver(pdo, irp);

		if(status == STATUS_PENDING)
		{
			KeWaitForSingleObject(&event, Executive, KernelMode, FALSE,	NULL);
			status = iostatus.Status;
		}

	}while(FALSE);

	return status; 
}

/*
DESCRIPTION:

  Check URB for Pipe Information (for PipeHandle->EP-Addr translation)
  Sniffs only SELECT_CONFIGURATION & SELECT_INTERFACE calls

ARGUMENTS:

  [IN]  irp - Points to IRP

  [IN]  urb - Points to URB

RETURN:

  VOID
*/
VOID utdrv_sniffPipeInfo(IN PIRP irp, IN PURB urb)
{
	PUSBD_INTERFACE_INFORMATION interface = NULL;
	ULONG i, j;

	do
	{
		// Ignore requests without success status in IRP and URB

		if((irp->IoStatus.Status != STATUS_SUCCESS) ||
			(urb->UrbHeader.Status != USBD_STATUS_SUCCESS))
		{
			break;
		}

		// Get USBD_INTERFACE_INFORMATIO for SELECT_CONFIGURATION/INTERFACE

		switch(urb->UrbHeader.Function)
		{
		case URB_FUNCTION_SELECT_CONFIGURATION:
			interface = &((struct _URB_SELECT_CONFIGURATION *)urb)->Interface;
			break;

		case URB_FUNCTION_SELECT_INTERFACE:
			interface = &((struct _URB_SELECT_INTERFACE *)urb)->Interface;
			break;
		};

		// Ignore other requests

		if(NULL == interface)
		{
			break;
		}

		// Parse USBD_INTERFACE_INFORMATION and get PIPE_DATA

		for(i=0; i < interface->NumberOfPipes; i++)
		{
			PUSBD_PIPE_INFORMATION pipeInfo = &interface->Pipes[i];
			PIPE_DATA * pipeData = NULL; 

			if(globalStorage.numPipeEntries >= MAX_PIPE_DATA)
			{
				// No space left in Pipe Data table
				break;
			}

			// Check if pipeHandle is already present, thereby 
			// get the index (j) where to update PipeData

			for(j=0; j < globalStorage.numPipeEntries; j++)
			{
				pipeData = &globalStorage.pipeData[j];

				if(pipeData->pipeHandle == pipeInfo->PipeHandle)
				{
					break;
				}
			}

			// Add/Update

			pipeData = &globalStorage.pipeData[j];

			pipeData->pipeHandle = pipeInfo->PipeHandle;
			pipeData->epAddress = pipeInfo->EndpointAddress;

			if(j == globalStorage.numPipeEntries)
			{
				globalStorage.numPipeEntries++;
			}
		}
	}
	while(FALSE);
}