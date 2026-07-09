/***************************************************************************
*
* Copyright (C) 2004-2014 SysNucleus
*
* NAME:
*	
*	log.c
*
* DESCRIPTION:
*
*	Handles IRP/IOStack/URB Logging
*
*
* HISTORY: 
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	Sep 23, 2004	-	1.0	-	Sreejith	-	Initial Version
*
*	Sep 17, 2005	-	1.1	-	Sreejith	-	utdrv_serializeUrbData:
*												No data logging for reads
*												from OUT endpoint & writes 
*												to IN endpoint.
*
*	Feb 24, 2007	-	1.3.1	Sreejith	-	Fixed bug in ISOCH read
*
*	Mar 21, 2007	-	2.0		Sreejith	-	Modified utdrv_getLogDataFromQueue
*												to get logData from n number of
*												logData packets in the queue
*
*												Added support for
*												CONTROL_TRANSFER_EX for Vista
*
*	Oct 15, 2007	-	2.0.1 -	Sreejith	-	Added support for Vista
*												URB_FUNCTION_GET_PIPE_IO_POLICY
*												URB_FUNCTION_SET_PIPE_IO_POLICY
*
*												utdrv_copyTransferBuffer made
*												more stable (Dec 28, 2007)
*
*	Feb 19, 2008	-	2.0.2 - Sreejith	-	1.TimeStamp function modified 
*												using KeQueryPerformanceCounter
*
*												2.utdrv_createLogData modified by
*												adding irpPtr as seperate parameter
*
*	June 11, 2008	-	2.1.1 -	Sreejith	-	Optimization turned off for 
*												utdrv_timeStamp function.
*
*	January 6, 2012	-	2.2	-	Sreejth		-	System Buffer and MDL addresses
*												verified in utdrv_serializeIrpData
*
*	March 18, 2013	-	2.3	-	Sreejith	-	1. Removed endpoint address checking in
*												utdrv_serializeUrbData - USB 3.0 endpoint
*												address is not available currently
*
*												2. Modified utdrv_timeStamp to optionally
*												timestamp requests in System time.
*
*	Sep 10, 2014	-	2.4	-	Sreejith	-	Added Pipe Information Monitoring for 
*												USB 3.0 endpoint address translation
*
****************************************************************************/

#include "precomp.h"

extern GLOBAL_STORAGE globalStorage;

/*
DESCRIPTION:

  Creates LOG_DATA

ARGUMENTS:

  [IN] deviceObject		 - Points to DeviceObject

  [IN] lowerDeviceObject - Points to the lower DeviceObjet

  [IN] irpPtr			 - IRP Pointer

  [IN] irp				 - Points to IRP

  [IN] stack			 - Points to IRP stack location

  [IN] in				 - whether IRP is IN(comming) or OUT(going)

  [OUT] logData			 - Points to logData address

RETURN:

  VOID
*/
VOID
utdrv_createLogData(
					IN PDEVICE_OBJECT deviceObject,
					IN PDEVICE_OBJECT lowerDeviceObject,
					IN PIRP irpPtr,
					IN PIRP irp,
					IN PIO_STACK_LOCATION stack,
					IN BOOLEAN in,
					OUT PLOG_DATA *logData
					)
{
	BOOLEAN urbPresent = FALSE;
	BOOLEAN internalUsbIoctlDataPresent = FALSE;
	BOOLEAN displayBuffer = FALSE;
	BOOLEAN byPassRequest = FALSE;

	PURB urb = NULL;
	ULONG controlCode = 0;

	UCHAR majorFunction = 0;
	UCHAR minorFunction = 0;
	UCHAR endPointAddress = 0;
	
	ULONG urbSize = 0;
	ULONG serializedLogDataSize = 0;
	ULONG logDataSize = 0;
	PULONG bufferPtr = 0;

	utdrv_dbgPrint(("utdrv_createLogData:[enter]"));
	utdrv_dbgPrint(("utdrv_createLogData:[argument] deviceObject = %X",
		deviceObject));
	utdrv_dbgPrint(("utdrv_createLogData:[argument] lowerDeviceObject = %X",
		lowerDeviceObject));
	utdrv_dbgPrint(("utdrv_createLogData:[argument] irp = %X",
		irp));
	utdrv_dbgPrint(("utdrv_createLogData:[argument] stack = %X",
		stack));
	utdrv_dbgPrint(("utdrv_createLogData:[argument] in = %X",
		in));
	utdrv_dbgPrint(("utdrv_createLogData:[argument] logData = %X\n",
		logData));
	
	// Note:
	// deviceObject can be NULL
	
	ASSERTMSG("irp cannot be NULL", irp);
	ASSERTMSG("logData cannot be NULL", logData);
	ASSERTMSG("stack cannot be NULL", stack);

	do
	{
		// Check added on Dec 10, 2005 (V1.2, Build 14)
		// to improve driver stability

		if((NULL == irp) || (NULL == logData) || (NULL == stack))
		{
			break;
		}

		if((globalStorage.numMonitoredDevices == 1) && 
			(globalStorage.monitorTable[0].pipeInfoMonitor == TRUE) &&
			(globalStorage.monitorTable[0].count == 1))
		{
			// Currently no devices are selected for monitoring 
			// from application. Only USB3.0 hub driver is being
			// monitored for Pipe Information

			// No need to capture
			byPassRequest = TRUE;
		}

		// 
		// The logData structure contains a variable sized
		// part to store the URB contents and also the 
		// IRP/URB serialized buffer contents.
		// Before allocating space for logData structure
		// find the memory required
		//
		
		if(stack)
		{
			majorFunction = stack->MajorFunction;
			minorFunction = stack->MinorFunction;

			controlCode = stack->Parameters.DeviceIoControl.IoControlCode;

			//
			// Find serialized data size 
			//
			do
			{
				// If Urb (IOCTL_INTERNAL_USB_SUBMIT_URB)
				
				if((IRP_MJ_INTERNAL_DEVICE_CONTROL == majorFunction) && \
					(IOCTL_INTERNAL_USB_SUBMIT_URB == controlCode))
				{
					urb = (PURB)stack->Parameters.Others.Argument1;

					if(urb)
					{
						if(in)
						{
							// Sniff URB for Pipe Information and update data
							// for pipeHandle to EPAddr translation for USB 3.0

							utdrv_sniffPipeInfo(irp, urb);
						}

						if(byPassRequest)
						{
							break;
						}

						urbPresent = TRUE;
						
						urbSize = urb->UrbHeader.Length;

						// Get serialized urb data size
						
						if(urbSize)
						{		
							serializedLogDataSize = utdrv_serializeUrbData(urb, 
								NULL, 
								in,
								&displayBuffer,
								&endPointAddress);
						}
					}
					break;
				}

				if(byPassRequest)
				{
					break;
				}
				
				// If other Usb Internal IOCTLs
				
				if(IRP_MJ_INTERNAL_DEVICE_CONTROL == majorFunction)
				{
					// Get Internal IOCTL data size

					serializedLogDataSize = utdrv_serializeUsbInternalIoctl(irp, 
						stack, 
						NULL, 
						in,
						&displayBuffer);

					if(serializedLogDataSize)
					{
						internalUsbIoctlDataPresent = TRUE;
						break;
					}

				}

				// Other cases
				{
					// Get IRP buffer size

					serializedLogDataSize = utdrv_serializeIrpData(irp, 
						stack, 
						NULL, 
						in,
						&displayBuffer);
				}

			}while(FALSE);
		}

		if(byPassRequest)
		{
			break;
		}

		// If urbSize is zero, 
		// set urbSize as size of urb header

		if(0 == urbSize)
		{
			urbSize = sizeof(struct _URB_HEADER);
		}

		logDataSize = FIELD_OFFSET(LOG_DATA, urbHeader) + \
			urbSize + serializedLogDataSize;

		// Allocate memory for logData

		*logData = ExAllocatePoolWithTag(NonPagedPool,
			logDataSize,
			UTDRV_TAG);

		if(*logData == NULL)
		{
			utdrv_dbgPrint(("utdrv_createLogData:[error]" \
				"ExAllocatePoolWithTag(logData) failed"));
			
			break;
		}
		
		// Clean logData

		RtlZeroMemory(*logData, logDataSize);

		// Create LOG_DATA

		(*logData)->logDataSize = logDataSize;

		(*logData)->in = in;

		(*logData)->threadId = PsGetCurrentThreadId();

		utdrv_timeStamp(*logData);

		(*logData)->deviceObject = deviceObject;

		(*logData)->lowerDeviceObject = lowerDeviceObject;

		(*logData)->irpPtr = irpPtr;

		if(irp)
		{
			RtlCopyMemory(&((*logData)->irp),
				irp,
				sizeof(IRP));
		}

		if(stack)
		{
			RtlCopyMemory(&((*logData)->stack),
				stack,
				sizeof(IO_STACK_LOCATION));
		}

		(*logData)->bufferLen = serializedLogDataSize;

		(*logData)->displayBuffer = displayBuffer;

		(*logData)->urbPresent = urbPresent;

		(*logData)->endPointAddresss = endPointAddress;
		
		// Attach variable part

		bufferPtr = (PVOID)(((PUCHAR)&(*logData)->urbHeader) + urbSize);

		if(urbPresent) // URB
		{
			// Fill URB structure

			RtlCopyMemory(&((*logData)->urbHeader), urb, urbSize);

			// Attach URB transferBuffer

			if(serializedLogDataSize)
			{
				utdrv_serializeUrbData(urb, bufferPtr, in, &displayBuffer, &endPointAddress);
			}
		}
		else if(internalUsbIoctlDataPresent) // Internal USB IOCTL
		{
			// Attach internal USB IOCTL data

			utdrv_serializeUsbInternalIoctl(irp, stack, bufferPtr, in, &displayBuffer);
		}
		else if(serializedLogDataSize) // IRP
		{
			// Attach IRP transferBuffer

			utdrv_serializeIrpData(irp, stack, bufferPtr, in, &displayBuffer);
		}

	}while(FALSE);

	utdrv_dbgPrint(("utdrv_createLogData:[exit]\n"));
}

// Added on June 11, 2008 (Build 46, V2.1.1)
// Turn optimization off for utdrv_timeStamp
// Optimized function will not load the driver in Win2k
// Compiled code calls _alldvrm which is not present in 
// Win2k's ntoskrnl.exe

#pragma optimize("", off)

/*
DESCRIPTION:

  Time stamps the logData

ARGUMENTS:

  [IN]  logData - Points to LOG_DATA

RETURN:

  VOID
*/
VOID
utdrv_timeStamp(
				IN PLOG_DATA logData
				)
{
	LARGE_INTEGER systemTime, localTime;
	LARGE_INTEGER timeFreq, currTime, elapsedTime;
	PTIME_FIELDS timeFields = NULL;

	utdrv_dbgPrint(("utdrv_timeStamp:[enter]"));
	utdrv_dbgPrint(("utdrv_timeStamp:[argument] logData = %X\n",
		logData));

	do
	{
		if(globalStorage.tsType == TS_TYPE_PRECISION)
		{
			// Timer code modified in V2.0.2 Build 39 (19th Feb, 2008)
			// Now resolution is in microseconds. Time format is [Seconds.uSeconds]
		
			// Get current clock tick count
			// currTime - Number of ticks since the system booted
			// timeFreq - Ticks per Second

			currTime = KeQueryPerformanceCounter(&timeFreq);

			// Get elapsed clock ticks

			elapsedTime.QuadPart = 
				currTime.QuadPart - globalStorage.captureStartTime.QuadPart;

			// Calculated elapsed seconds

			logData->timeStamp.second = 
				(ULONG)(elapsedTime.QuadPart/timeFreq.QuadPart);

			// Calculate elapsed micro seconds

			logData->timeStamp.mSecond = 
				(LONG)((elapsedTime.QuadPart%timeFreq.QuadPart)*1000000/timeFreq.QuadPart);
		}
		else // System clock time
		{
			timeFields = (PTIME_FIELDS)ExAllocatePoolWithTag(NonPagedPool,
				sizeof(TIME_FIELDS),
				UTDRV_TAG);

			if(NULL == timeFields)
			{
				utdrv_dbgPrint(("utdrv_timeStamp:[error] " \
					"ExAllocatePoolWithTag(timeFields)"));
				break;
			}

			// Get System Time

			KeQuerySystemTime(&systemTime);

			// Convert to Local Time

			ExSystemTimeToLocalTime(&systemTime, &localTime);

			RtlTimeToTimeFields(&localTime, timeFields);

			// Init TimeStamp field

			logData->timeStamp.hour = timeFields->Hour;
			logData->timeStamp.minute = timeFields->Minute;
			logData->timeStamp.second = timeFields->Second;
			logData->timeStamp.mSecond = timeFields->Milliseconds * 1000;

			ExFreePool(timeFields);
		}
	}
	while(FALSE);

	utdrv_dbgPrint(("utdrv_timeStamp:[exit]\n"));
}

#pragma optimize("", on)

/*
DESCRIPTION:

  Serialize Irp Data and Write to pData

ARGUMENTS:

  [IN]  irp	  - Points to IRP

  [IN]  stack - Points to IRP stack location

  [OUT] pData - Points to the location where
				the serialized data is to 
				written

  [IN]  in	  - whether IRP is IN(comming) or OUT(going)

  [OUT] displayBuffer - Whether the buffer is to be displayed or not

RETURN:

  [OUT] irpDataSize - Size of the IRP serialized contents
*/
ULONG 
utdrv_serializeIrpData(
					   IN PIRP irp,
					   IN PIO_STACK_LOCATION stack,
					   OUT PVOID dest,
					   IN BOOLEAN in,
					   OUT BOOLEAN *displayBuffer
					   )
{
	ULONG irpDataSize = 0;
	PVOID systemBuffer = NULL;
	PMDL mdl = NULL;

	utdrv_dbgPrint(("utdrv_serializeIrpData:[enter]"));
	utdrv_dbgPrint(("utdrv_serializeIrpData:[argument] irp = %X",
		irp));
	utdrv_dbgPrint(("utdrv_serializeIrpData:[argument] dest = %X",
		dest));
	utdrv_dbgPrint(("utdrv_serializeIrpData:[argument] in = %X",
		in));
	utdrv_dbgPrint(("utdrv_serializeIrpData:[argument] displayBuffer = %X\n",
		*displayBuffer));

	ASSERTMSG("Irp cannot be NULL", irp);
	ASSERTMSG("stack cannot be NULL", stack);

	do
	{
		if((NULL == irp) || (NULL == stack))
		{
			break;
		}

		*displayBuffer = FALSE;

		// Added in V2.2, Jan 2012 (Issue : Crash during hub enumeration)
		// Verified SystemBuffer & MDL addresses

		if(stack->DeviceObject)
		{
			if (stack->DeviceObject->Flags & DO_BUFFERED_IO)
			{
				systemBuffer = irp->AssociatedIrp.SystemBuffer;
			}
			if (stack->DeviceObject->Flags & DO_DIRECT_IO)
			{
				mdl = irp->MdlAddress;
			}
		}

		switch(stack->MajorFunction)
		{
		case IRP_MJ_READ:
			{
				//
				// Read requests will have data when
				// the request is completed or when
				// received in a completion routine
				//
				if(in)
				{
					if((irp->IoStatus.Status == STATUS_SUCCESS) && 
						(irp->IoStatus.Information != 0))
					{
						*displayBuffer = TRUE;

						utdrv_copyTransferBuffer(dest,
							&irpDataSize,
							systemBuffer,
							mdl,
							(ULONG)irp->IoStatus.Information);
					}
				}
			}
			break;

		case IRP_MJ_WRITE:
			{
				//
				// Write requests will have data when
				// the request is passed to a lower
				// level driver (iocalldriver) or
				// when received in a dispatch routine
				//
				if(!in)
				{
					*displayBuffer = TRUE;

					utdrv_copyTransferBuffer(dest,
						&irpDataSize,
						systemBuffer,
						mdl,
						stack->Parameters.Write.Length);
				}
			}
			break;

		case IRP_MJ_DEVICE_CONTROL:
			{
				// TODO:
				// Logging Type3InputBuffer

				if(in)
				{
					*displayBuffer = TRUE;

					utdrv_copyTransferBuffer(dest,
						&irpDataSize,
						systemBuffer,
						mdl,
						stack->Parameters.DeviceIoControl.OutputBufferLength);
				}
				else 
				{
					*displayBuffer = TRUE;

					utdrv_copyTransferBuffer(dest,
						&irpDataSize,
						systemBuffer,
						mdl,
						stack->Parameters.DeviceIoControl.InputBufferLength);
				}
			}
			break;

		//
		// TODO:
		// Other IRP_MJ_XXXs (IRP_MJ_POWER, ...)
		//

		default:
			break;
		}

	}while(FALSE);
	
	utdrv_dbgPrint(("utdrv_serializeIrpData:[exit] irpDataSize = %X\n",
		irpDataSize));
	
	return irpDataSize;
}

/*
DESCRIPTION:

  Serialize Urb Data and Write to pData

ARGUMENTS:

  [IN]  urb	  - Points to URB

  [OUT] pData - Points to the location where
				the serialized data is to 
				written

  [IN]  in	  - whether IRP is IN(comming) or OUT(going)

  [OUT] displayBuffer	- Whether the buffer is to be displayed or not

  [OUT] endPointAddress - Points to Endpoint Address

RETURN:

  [OUT] urbDataSize - Size of the URB serialized contents
*/
ULONG 
utdrv_serializeUrbData(
					   IN PURB urb,
					   OUT PVOID dest,
					   IN BOOLEAN in,
					   OUT BOOLEAN *displayBuffer,
					   OUT PUCHAR endPointAddress
					   )
{
	ULONG urbDataSize = 0;

	utdrv_dbgPrint(("utdrv_serializeUrbData:[enter]"));
	utdrv_dbgPrint(("utdrv_serializeUrbData:[argument] urb = %X",
		urb));
	utdrv_dbgPrint(("utdrv_serializeUrbData:[argument] dest = %X",
		dest));
	utdrv_dbgPrint(("utdrv_serializeUrbData:[argument] in = %X",
		in));
	utdrv_dbgPrint(("utdrv_serializeUrbData:[argument] displayBuffer = %X\n",
		*displayBuffer));

	ASSERTMSG("urb cannot be NULL", urb);

	*displayBuffer = FALSE;
	
	switch(urb->UrbHeader.Function)
	{

	case URB_FUNCTION_SELECT_CONFIGURATION:
		{
			struct _URB_SELECT_CONFIGURATION *selectConfiguration = NULL;

			selectConfiguration = &(urb->UrbSelectConfiguration);

			if(selectConfiguration->Hdr.Length >= \
				FIELD_OFFSET(struct _URB_SELECT_CONFIGURATION, ConfigurationHandle))
			{
				PUSB_CONFIGURATION_DESCRIPTOR configurationDesc = NULL;

				configurationDesc = selectConfiguration->ConfigurationDescriptor;

				urbDataSize = (configurationDesc)? \
					configurationDesc->wTotalLength :
					0;

				if(urbDataSize && dest)
				{
					RtlCopyMemory(dest, configurationDesc, urbDataSize);
				}
			}
		}
		break;

    case URB_FUNCTION_RESET_PIPE:
    case URB_FUNCTION_ABORT_PIPE:
#ifdef _XP_DDK
	case URB_FUNCTION_SYNC_RESET_PIPE:
	case URB_FUNCTION_SYNC_CLEAR_STALL:
#endif
		{
			// Get endpoint address

			struct _URB_PIPE_REQUEST *pipeRequest = &(urb->UrbPipeRequest);
			*endPointAddress = utdrv_getEndPointAddress(pipeRequest->PipeHandle);
		}
		break;

    case URB_FUNCTION_SELECT_INTERFACE:
    case URB_FUNCTION_TAKE_FRAME_LENGTH_CONTROL:
    case URB_FUNCTION_RELEASE_FRAME_LENGTH_CONTROL:
    case URB_FUNCTION_GET_FRAME_LENGTH:
    case URB_FUNCTION_SET_FRAME_LENGTH:
    case URB_FUNCTION_GET_CURRENT_FRAME_NUMBER:
	case URB_FUNCTION_SET_FEATURE_TO_DEVICE:
    case URB_FUNCTION_SET_FEATURE_TO_INTERFACE:
    case URB_FUNCTION_SET_FEATURE_TO_ENDPOINT:
    case URB_FUNCTION_SET_FEATURE_TO_OTHER:
    case URB_FUNCTION_CLEAR_FEATURE_TO_DEVICE:
    case URB_FUNCTION_CLEAR_FEATURE_TO_INTERFACE:
    case URB_FUNCTION_CLEAR_FEATURE_TO_ENDPOINT:
    case URB_FUNCTION_CLEAR_FEATURE_TO_OTHER:
	// Added in V2.0.1, Oct 15, 2007
	case URB_FUNCTION_SET_PIPE_IO_POLICY:
	case URB_FUNCTION_GET_PIPE_IO_POLICY:
		{
        
			// No extra data to be serialized other than
			// that in the URB structure itself
        
		}
		break;

    case URB_FUNCTION_CONTROL_TRANSFER:
		{
			struct _URB_CONTROL_TRANSFER *controlTransfer = NULL;
			BOOLEAN read = FALSE;

			controlTransfer = &(urb->UrbControlTransfer);
			read = (BOOLEAN)(controlTransfer->TransferFlags & USBD_TRANSFER_DIRECTION_IN);

			if( // Read path data
				((TRUE == read) && in) 

				|| 

				// Write path data
				((FALSE == read) && (!in))
			)
			{
				// Copy TransferBuffer

				*displayBuffer = TRUE;

				utdrv_copyTransferBuffer(dest,
					&urbDataSize,
					controlTransfer->TransferBuffer,
					controlTransfer->TransferBufferMDL,
					controlTransfer->TransferBufferLength);
			}
		}
		break;

	// Added in V2.0, July 30, 2007
	// for Vista compatibility

    case URB_FUNCTION_CONTROL_TRANSFER_EX:
		{
			struct _URB_CONTROL_TRANSFER_EX *controlTransferEx = \
				(struct _URB_CONTROL_TRANSFER_EX *)urb;

			BOOLEAN read = \
				(BOOLEAN)(controlTransferEx->TransferFlags & USBD_TRANSFER_DIRECTION_IN);

			if( // Read path data
				((TRUE == read) && in) 

				|| 

				// Write path data
				((FALSE == read) && (!in))
			)
			{
				// Copy TransferBuffer

				*displayBuffer = TRUE;

				utdrv_copyTransferBuffer(dest,
					&urbDataSize,
					controlTransferEx->TransferBuffer,
					controlTransferEx->TransferBufferMDL,
					controlTransferEx->TransferBufferLength);
			}
		}
		break;

	case URB_FUNCTION_BULK_OR_INTERRUPT_TRANSFER:
		{
			struct _URB_BULK_OR_INTERRUPT_TRANSFER *bulkOrInterruptTransfer = NULL;
			BOOLEAN read = FALSE;

			bulkOrInterruptTransfer = &(urb->UrbBulkOrInterruptTransfer);
			read = (BOOLEAN)(bulkOrInterruptTransfer->TransferFlags & USBD_TRANSFER_DIRECTION_IN);

			// Get endpoint address

			*endPointAddress = utdrv_getEndPointAddress(
				bulkOrInterruptTransfer->PipeHandle);

			if( // Read path data
				((TRUE == read) && in) 

				|| 

				// Write path data
				((FALSE == read) && (!in))
			)
			{
				// Copy TransferBuffer

				*displayBuffer = TRUE;

				utdrv_copyTransferBuffer(dest,
					&urbDataSize,
					bulkOrInterruptTransfer->TransferBuffer,
					bulkOrInterruptTransfer->TransferBufferMDL,
					bulkOrInterruptTransfer->TransferBufferLength);
			}
		}
		break;

	case URB_FUNCTION_ISOCH_TRANSFER:
		{
			struct _URB_ISOCH_TRANSFER *isochTransfer = NULL;
			BOOLEAN read = FALSE;

			isochTransfer = &(urb->UrbIsochronousTransfer);
			read = (BOOLEAN)(isochTransfer->TransferFlags & USBD_TRANSFER_DIRECTION_IN);

			// Get endpoint address

			*endPointAddress = utdrv_getEndPointAddress(isochTransfer->PipeHandle);

			// Code modified on Jan 31, 2007
			//
			// Read path handled differently from write
			// TransferBufferLength contains the data
			// read from the device, upon return from HCD.
			//
			// To calculate the real length of the transferBuffer,
			// find the boundary of the last iso packet

			if( // Read path data
				((TRUE == read) && in) && \
				(isochTransfer->TransferBufferLength > 0)
			)
			{
				ULONG numberOfPackets = isochTransfer->NumberOfPackets;
				ULONG dummySize;

				// Copy TransferBuffer

				*displayBuffer = TRUE;

				// Compute transferBuffer length

				urbDataSize = isochTransfer->IsoPacket[numberOfPackets-1].Offset + \
					isochTransfer->IsoPacket[numberOfPackets-1].Length;

				utdrv_copyTransferBuffer(dest,
					&dummySize,
					isochTransfer->TransferBuffer,
					isochTransfer->TransferBufferMDL,
					urbDataSize);
			}

			if( // Write path data
				((FALSE == read) && (!in))
			)
			{
				// Copy TransferBuffer

				*displayBuffer = TRUE;

				utdrv_copyTransferBuffer(dest,
					&urbDataSize,
					isochTransfer->TransferBuffer,
					isochTransfer->TransferBufferMDL,
					isochTransfer->TransferBufferLength);
			}
		}
		break;
    
	case URB_FUNCTION_SET_DESCRIPTOR_TO_DEVICE:
    case URB_FUNCTION_SET_DESCRIPTOR_TO_ENDPOINT:
    case URB_FUNCTION_SET_DESCRIPTOR_TO_INTERFACE:
		{
			struct _URB_CONTROL_DESCRIPTOR_REQUEST *descriptorReq = NULL;

			// Write Path
			if(!in) 
			{
				descriptorReq = &(urb->UrbControlDescriptorRequest);

				// Copy TransferBuffer

				*displayBuffer = TRUE;

				utdrv_copyTransferBuffer(dest,
					&urbDataSize,
					descriptorReq->TransferBuffer,
					descriptorReq->TransferBufferMDL,
					descriptorReq->TransferBufferLength);
			}
		}
		break;

    case URB_FUNCTION_GET_DESCRIPTOR_FROM_DEVICE:
    case URB_FUNCTION_GET_DESCRIPTOR_FROM_ENDPOINT:
    case URB_FUNCTION_GET_DESCRIPTOR_FROM_INTERFACE:
		{
			struct _URB_CONTROL_DESCRIPTOR_REQUEST *descriptorReq = NULL;

			// Read Path 
			if(in) 
			{
				descriptorReq = &(urb->UrbControlDescriptorRequest);

				// Copy TransferBuffer

				*displayBuffer = TRUE;

				utdrv_copyTransferBuffer(dest,
					&urbDataSize,
					descriptorReq->TransferBuffer,
					descriptorReq->TransferBufferMDL,
					descriptorReq->TransferBufferLength);
			}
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
			struct _URB_CONTROL_VENDOR_OR_CLASS_REQUEST *classOrVendorReq = NULL;
			BOOLEAN read = FALSE;

			classOrVendorReq = &(urb->UrbControlVendorClassRequest);
			read = (BOOLEAN)(classOrVendorReq->TransferFlags & USBD_TRANSFER_DIRECTION_IN);
			
			if( // Read path data
				((TRUE == read) && in) 

				|| 

				// Write path data
				((FALSE == read) && (!in))
			)
			{
				// Copy TransferBuffer

				*displayBuffer = TRUE;

				utdrv_copyTransferBuffer(dest,
					&urbDataSize,
					classOrVendorReq->TransferBuffer,
					classOrVendorReq->TransferBufferMDL,
					classOrVendorReq->TransferBufferLength);
			}
		}
		break;
			
	case URB_FUNCTION_GET_STATUS_FROM_DEVICE:
    case URB_FUNCTION_GET_STATUS_FROM_INTERFACE:
    case URB_FUNCTION_GET_STATUS_FROM_ENDPOINT:
    case URB_FUNCTION_GET_STATUS_FROM_OTHER:
		{
			struct _URB_CONTROL_GET_STATUS_REQUEST *statusReq = NULL;

			// Read Path
			if(in) 
			{
				statusReq = &(urb->UrbControlGetStatusRequest);

				// Copy TransferBuffer

				*displayBuffer = TRUE;

				utdrv_copyTransferBuffer(dest,
					&urbDataSize,
					statusReq->TransferBuffer,
					statusReq->TransferBufferMDL,
					statusReq->TransferBufferLength);
			}
		}
		break;

    case URB_FUNCTION_GET_INTERFACE:
		{
			struct _URB_CONTROL_GET_INTERFACE_REQUEST *interfaceReq = NULL;

			// Read Path
			if(in) 
			{
				interfaceReq = &(urb->UrbControlGetInterfaceRequest);

				// Copy TransferBuffer

				*displayBuffer = TRUE;

				utdrv_copyTransferBuffer(dest,
					&urbDataSize,
					interfaceReq->TransferBuffer,
					interfaceReq->TransferBufferMDL,
					interfaceReq->TransferBufferLength);
			}
		}
		break;

    case URB_FUNCTION_GET_CONFIGURATION:
		{
			struct _URB_CONTROL_GET_CONFIGURATION_REQUEST *configReq = NULL;

			// Read Path
			if(in) 
			{
				configReq = &(urb->UrbControlGetConfigurationRequest);

				// Copy TransferBuffer

				*displayBuffer = TRUE;

				utdrv_copyTransferBuffer(dest,
					&urbDataSize,
					configReq->TransferBuffer,
					configReq->TransferBufferMDL,
					configReq->TransferBufferLength);
			}
		}
		break;
	
	default:
		break;
	}

	utdrv_dbgPrint(("utdrv_serializeUrbData:[exit] urbDataSize = %X\n",
		urbDataSize));
	
	return urbDataSize;
}

/*
DESCRIPTION:

  Copies TransferBuffer (or MDL) for serialization

ARGUMENTS:

  [IN] dest					- Points to destination address

  [OUT] dataSize			- Points to serialized data size

  [IN] transferBuffer		- Points to TransferBuffer

  [IN] transferBufferMDL	- Points to TransferBufferMDL

  [IN] size					- size of data to be serialized

RETURN:

  VOID
*/
VOID
utdrv_copyTransferBuffer(
						 IN PVOID dest,
						 IN PULONG dataSize,
						 IN PVOID transferBuffer,
						 IN PMDL transferBufferMDL,
						 IN ULONG size
						 )
{
	PVOID transferBufferPtr = NULL;

	utdrv_dbgPrint(("utdrv_copyTransferBuffer:[enter]"));
	utdrv_dbgPrint(("utdrv_copyTransferBuffer:[argument] dest = %X",
		dest));
	utdrv_dbgPrint(("utdrv_copyTransferBuffer:[argument] dataSize = %X",
		dataSize));
	utdrv_dbgPrint(("utdrv_copyTransferBuffer:[argument] transferBuffer = %X",
		transferBuffer));
	utdrv_dbgPrint(("utdrv_copyTransferBuffer:[argument] transferBufferMDL = %X",
		transferBufferMDL));
	utdrv_dbgPrint(("utdrv_copyTransferBuffer:[argument] size = %X\n",
		size));

	do
	{
		// Initialize dataSize

		*dataSize = 0;

		if(transferBuffer)
		{
			transferBufferPtr = transferBuffer;
		}
		else if(transferBufferMDL)
		{
			// Added on Dec 28, 2007 in V2.0.1 Build 37
			// to make the driver more stable 
			// (Info from crash dumps and tested in customer fixes)

			if(KeGetCurrentIrql() >= DISPATCH_LEVEL)
			{
				if(FALSE == (transferBufferMDL->MdlFlags & \
					(MDL_MAPPED_TO_SYSTEM_VA | MDL_SOURCE_IS_NONPAGED_POOL)))
				{
					// Current Irql is >= DISPATCH_LEVEL and
					// the physical pages described by the mdl 
					// are not resident. So, avoid the crash. 
					// TransferBuffer contents for this request are lost. 
					// But,the system is saved!
					
					// Note:-
					// This break hides data read/written from/to mass storage device,
					// which if let through will not crash the system					
					
					break;
				}
			}

			transferBufferPtr = MmGetSystemAddressForMdlSafe(transferBufferMDL,
				NormalPagePriority);
		}
		else
		{
			// No transferBuffer or transferBufferMDL
			break;
		}

		if(dest && transferBufferPtr && size)
		{
			// Copy buffer
			RtlCopyMemory(dest, transferBufferPtr, size);
			*dataSize = size;
		}
		else
		{
			*dataSize = size;
		}

	}while(FALSE);
	
	utdrv_dbgPrint(("utdrv_copyTransferBuffer:[exit]\n"));
}

/*
DESCRIPTION:

  Serialize Internal Usb Ioctl Data 
  and Write to pData

ARGUMENTS:

  [IN]  irp	  - Points to IRP

  [IN]  stack - Points to IRP stack location

  [OUT] pData - Points to the location where
				the serialized data is to 
				written

  [IN]  in	  - whether IRP is IN(comming) or OUT(going)

  [OUT] displayBuffer - Whether buffer is to be displayed or not

RETURN:

  [OUT] intUsbDataSize - Size of the IRP serialized contents
*/
ULONG
utdrv_serializeUsbInternalIoctl(
								IN PIRP irp,
								IN PIO_STACK_LOCATION stack,
								OUT PVOID dest,
							    IN BOOLEAN in,
								OUT BOOLEAN *displayBuffer
								)
{
	ULONG intUsbDataSize = 0;

	utdrv_dbgPrint(("utdrv_serializeUsbInternalIoctl:[enter]"));
	utdrv_dbgPrint(("utdrv_serializeUsbInternalIoctl:[argument] irp = %X",
		irp));
	utdrv_dbgPrint(("utdrv_serializeUsbInternalIoctl:[argument] dest = %X",
		dest));
	utdrv_dbgPrint(("utdrv_serializeUsbInternalIoctl:[argument] in = %X",
		in));
	utdrv_dbgPrint(("utdrv_serializeUsbInternalIoctl:[argument] displayBuffer = %X\n",
		*displayBuffer));

	ASSERTMSG("Irp cannot be NULL", irp);
	ASSERTMSG("stack cannot be NULL", stack);

	do
	{
		if((NULL == irp) || (NULL == stack))
		{
			break;
		}

		if(IRP_MJ_INTERNAL_DEVICE_CONTROL != stack->MajorFunction)
		{
			break;
		}

		*displayBuffer = FALSE;

		switch(stack->Parameters.DeviceIoControl.IoControlCode)
		{
		case IOCTL_INTERNAL_USB_GET_PORT_STATUS:
			{
				/*
				This IOCTL returns the current status of the devices upstream
				port.

				Parameters.Others.Argument1 =
					pointer to port status register (ULONG)

				status bits are:

				USBD_PORT_ENABLED
				USBD_PORT_CONNECTED
				*/

				// Read Path
				if(in) 
				{
					intUsbDataSize = sizeof(ULONG);

					if(dest && stack->Parameters.Others.Argument1)
					{
						RtlCopyMemory(dest, 
							(PVOID)stack->Parameters.Others.Argument1,
							intUsbDataSize);
					}
				}
			}
			break;

		case IOCTL_INTERNAL_USB_GET_HUB_COUNT:
			{
				/*
				This IOCTL is used internally by the hub driver, it returns the
				number of hubs between the device and the root hub.

				Parameters.Others.Argument1 =
					pointer to be count of hubs in chain;
				*/

				// Read Path
				if(in) 
				{
					intUsbDataSize = sizeof(ULONG);

					if(dest && stack->Parameters.Others.Argument1)
					{
						RtlCopyMemory(dest, 
							(PVOID)stack->Parameters.Others.Argument1,
							intUsbDataSize);
					}
				}
			}
			break;

		case IOCTL_INTERNAL_USB_GET_HUB_NAME:
			{
				/*
				Input
				Parameters.DeviceIoControl.OutputBufferLength is the length of the 
				buffer (in bytes) passed in the Irp->AssociatedIrp.SystemBuffer field.
				
				Irp->AssociatedIrp.SystemBuffer points to a USB_ROOT_HUB_NAME structure.

				Output
				Irp->AssociatedIrp.SystemBuffer is filled with the root hub's 
				symbolic name.
				*/

				// Read Path
				if(in) 
				{
					intUsbDataSize = \
						stack->Parameters.DeviceIoControl.OutputBufferLength;

					if(dest && irp->AssociatedIrp.SystemBuffer && intUsbDataSize)
					{
						RtlCopyMemory(dest, 
							(PVOID)irp->AssociatedIrp.SystemBuffer,
							intUsbDataSize);
					}
				}
			}
			break;

		case IOCTL_INTERNAL_USB_GET_BUS_INFO:
			{
				/*
				Input
				Parameters.Others.Argument1 should be a pointer 
				to a PUSB_BUS_NOTIFICATION structure.

				Output
				Parameters.Others.Argument1 points to a PUSB_BUS_NOTIFICATION 
				structure that has the TotalBandwidth, ConsumedBandwidth, and 
				ControllerNameLength fields filled in
				*/

				// Read Path
				if(in) 
				{
					intUsbDataSize = sizeof(USB_BUS_NOTIFICATION);

					if(dest && stack->Parameters.Others.Argument1)
					{
						RtlCopyMemory(dest,
							(PVOID)stack->Parameters.Others.Argument1,
							intUsbDataSize);
					}
				}
			}
			break;

		case IOCTL_INTERNAL_USB_GET_CONTROLLER_NAME:
			{
				/*
				Input
				Parameters.Others.Argument1 should be a pointer to a 
				USB_HUB_NAME structure that will be filled in with 
				the name of the host controller.

				Parameters.Others.Argument2 should be a ULONG specifying 
				the length of the buffer (in bytes) in Parameters.Others.Argument1.

				Output
				The bus driver will fill the buffer pointed to by 
				Parameters.Others.Argument2 with the host controller 
				device name. It will be filled only up to the length 
				specified in Parameters.Others.Argument1.
				*/
	
				// Read Path
				if(in) 
				{
					RtlCopyMemory(&intUsbDataSize,
						&stack->Parameters.Others.Argument2,
						sizeof(ULONG));
			
					if(dest && stack->Parameters.Others.Argument1 && intUsbDataSize)
					{
						RtlCopyMemory(dest,
							(PVOID)stack->Parameters.Others.Argument1,
							intUsbDataSize);
					}
				}
			}
			break;

		}

	}while(FALSE);

	utdrv_dbgPrint(("utdrv_serializeUsbInternalIoctl:[exit] intUsbDataSize = %X\n",
		intUsbDataSize));

	return intUsbDataSize;
}

/*
DESCRIPTION:

  Adds LOG_DATA to queue

ARGUMENTS:

  [IN] logData - Points to logged data

RETURN:

  NTSTATUS
*/
NTSTATUS
utdrv_addLogDataToQueue(
						IN PLOG_DATA logData
						)
{
	NTSTATUS status;
	KIRQL oldIrql;

	utdrv_dbgPrint(("utdrv_addLogDataToQueue:[enter]"));
	utdrv_dbgPrint(("utdrv_addLogDataToQueue:[argument] logData = %X\n",
		logData));
	
	ASSERTMSG("logData cannot be NULL", logData);
	ASSERTMSG("logData->logDataSize cannot be 0", logData->logDataSize);

	do
	{
		if(NULL == logData)
		{
			status = STATUS_INVALID_PARAMETER;
			break;
		}

		if(0 == logData->logDataSize)
		{
			status = STATUS_INVALID_PARAMETER;
			break;
		}

		oldIrql = KeGetCurrentIrql();

		if(oldIrql <= DISPATCH_LEVEL)
		{
			// Acquire logQueueLock

			KeAcquireSpinLock(&globalStorage.logQueueLock, &oldIrql);
		}

		// Add LOG_DATA to queue

		status = utdrv_pushQ(&globalStorage.logQueue, 
			logData,
			logData->logDataSize);

		// SET logDataAvailableEvent

		if(globalStorage.logDataAvailableEvent)
		{
			KeSetEvent(globalStorage.logDataAvailableEvent,
				EVENT_INCREMENT,
				FALSE);
		}
		
		if(oldIrql <= DISPATCH_LEVEL)
		{
			// Release logQueueLock

			KeReleaseSpinLock(&globalStorage.logQueueLock, oldIrql);
		}

	}while(FALSE);

	utdrv_dbgPrint(("utdrv_addLogDataToQueue:[exit] status = %X\n",
		status));
	
	return status;	
}

/*
DESCRIPTION:

  Copy LOG_DATA from given number of packets to destination address

ARGUMENTS:

  [IN][OUT] data	- Points to address which starts LOG_DATA list

  [IN] numPackets	- Number of data packets to read

RETURN:

  NTSTATUS
*/
NTSTATUS
utdrv_getLogDataFromQueue(
						  IN OUT PVOID data,
						  IN OUT USHORT numPackets
						  )
{
	NTSTATUS status = STATUS_UNSUCCESSFUL;
	KIRQL oldIrql;
	PLOG_DATA logData = NULL;
	ULONG logDataLen = 0;
	int i = 0;
	
	utdrv_dbgPrint(("utdrv_getLogDataFromQueue:[enter]"));
	utdrv_dbgPrint(("utdrv_getLogDataFromQueue:[argument] data = %X",
		data));
	utdrv_dbgPrint(("utdrv_getLogDataFromQueue:[argument] numPackets = %X\n",
		numPackets));

	PAGED_CODE();

	ASSERTMSG("data cannot be NULL", data);
	ASSERTMSG("numPackets cannot be Zero", numPackets);

	do
	{
		if((NULL == data) || (0 == numPackets))
		{
			status = STATUS_INVALID_PARAMETER;
			break;
		}

		// Acquire logQueueLock
		KeAcquireSpinLock(&globalStorage.logQueueLock, &oldIrql);
		{
			while(!utdrv_isQueueEmpty(&globalStorage.logQueue) && (i < numPackets))
			{
				// Get LOG_DATA to queue

				status = utdrv_popQ(&globalStorage.logQueue, 
					&logData,
					&logDataLen);

				if(!NT_SUCCESS(status))
				{
					break;
				}

				// Copy & Free data

				RtlCopyMemory(data, logData, logDataLen);
				ExFreePool(logData);

				// Advance
				i++;
				data = (PVOID)((ULONG_PTR)data + logDataLen);
			}

			if(i != numPackets)
			{
				status = STATUS_UNSUCCESSFUL;
			}
		}
		// Release logQueueLock
		KeReleaseSpinLock(&globalStorage.logQueueLock, oldIrql);

	}while(FALSE);

	utdrv_dbgPrint(("utdrv_getLogDataFromQueue:[exit] status = %X\n",
		status));
	
	return status;	
}
