/***************************************************************************
*
* Copyright (C) 2004-2014 SysNucleus
*
* NAME:
*	
*	ioctl.c
*
* DESCRIPTION:
*
*	1. Handles IOCTLs
*	2. Implements funtions to monitor IoCallDriver, IoCompleteRequest,
*	   IoCreateDevice and various IRP_MJ_XXX IRPs of a given device
*
* HISTORY: 
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	Sep 12, 2004	-	1.0	-	Sreejith	-	Initial Version
*
*	July 13, 2005	-	1.1	-	Sreejith	-	Replaced all memory patching with
*												utdrv_writeMemorySafe
*
*	Dec 18, 2005	-	1.2	-	Sreejith	-	Logging code made more stable.
*												Access to all stack locations that
*												can potentially be invalid removed.
*
*												Driver Passes Verifier
*												(Win 2000 & 2003 Server)
*
*	Oct 12, 2006	-	1.3.1 -	Sreejith	-	Fixed bug in 
*												utdrv_addDeviceToTable:
*												Access of PagedCode after
*												acquiring spin lock.
*
*	Mar 21, 2007	-	2.0	-	Sreejith	-	Read logData as chunks to
*												improve performance
*
*	Feb 20, 2008	-	2.0.2-	Sreejith	-	Added code to free capture 
*												queues at the beginning of
*												each capture session
*
*	April 10, 2008	-	2.1.0-	Sreejith	-	Fixed bug : Restore stack->context
*												in completion routine
*
*	July 2, 2008	-	2.1.2-	Sreejith	-	Fixed bug : Restore CompRoutine
*												to NULL and Context to orginal value
*												from dummy completion routine
*
*	Nov 19, 2008	-	2.1.2.10-Sreejith	-	Fixed bug : deviceObject->driverObject
*												reference removed at capture time
*												(start_capture)
*
*	March 21, 2013	-	2.3	-	Sreejith	-	Added IOCTL_UTDRV_SET_TS_TYPE
*
*	August 28, 2014	-	2.4	-	Sreejith	-	Added IOCTL_UTDRV_RESET_DEVICE
*
****************************************************************************/

#include "precomp.h"

extern GLOBAL_STORAGE globalStorage;

/////////////////////////////////////////////////////////////////////
// Note:
// __stdcall functions will clean the stack before returning to
// the callee. So no need for cleaning stack from callee code
/////////////////////////////////////////////////////////////////////

/////////////////////////////////////////////////////////////////////
// CompletionRoutine(PDEVICE_OBJECT, PIRP, PVOID)
/////////////////////////////////////////////////////////////////////

/*
DESCRIPTION:

  CompletionRoutine_ProxyProlog: Calls to IofCompleteRequest 
  from lower layer driver are redirected to this function
  via CompletionRoutine address patch in the stack, during
  IofCallDriver

  This function:

  1.Saves current processor state
  2.Calls CompletionRoutine_Prolog with deviceObject, 
    irp & context as parameters.
  3.Restores saved processor state.
  4.Restore the original context (in the stack)
  5.Free allocated memory for new context
  6.Jmp to the original CompletionRoutine

ARGUMENTS:

  NONE

RETURN:

  VOID
*/
#ifndef _WIN64
__declspec(naked) void CompletionRoutine_ProxyProlog()
{
	_asm
	{
		//-------------------------------------------------------
		// Logging Section
		//-------------------------------------------------------
		
		// Save ebp

		push ebp

		// Make ebp point to current
		// stack pointer

		mov ebp, esp

		// Save regs and flags
				
		pushad
		pushfd

		// Push arguments (right to left)
		
		mov edx, [ebp+0x10]	// Context
		push edx
		mov edx, [ebp+0x0C]	// IRP
		push edx
		mov edx, [ebp+0x08]	// DeviceObject
		push edx

		// Call logging function
		
		// Note:
		// No need to clean stack after call
		// due to __stdcall calling convention

		call CompletionRoutine_Prolog

		// Restore regs and flags

		popfd
		popad
		
		// Restore ebp

		pop ebp

		//-------------------------------------------------------
		// This section will restore the original context and
		// make the call to the original CompletionRoutine
		//-------------------------------------------------------
		
		// Save ebp

		push ebp
		
		// Make ebp point to current 
		// stack pointer

		mov ebp, esp

		// Allocate space for storing
		// CompletionRoutine Address

		sub esp, 0x4

		// Save regs & flags

		pushad
		pushfd

		// Point eax to context

		mov eax, [ebp+0x10]

		// Point ecx to context->orgCompletionRoutine
		
		mov ecx, [eax+0x04]

		// Save CompletionRoutine Address
		// in the next stack location
		// (just like a local variable in
		//  a function)

		mov [ebp-0x4], ecx

		// Restore orginal context
		// context = context->orgContext

		mov ebx, [eax+0x0]
		mov [ebp+0x10], ebx

		// Free new context (allocated from IofCallDriver_Prolog)

		push eax
		call CompletionRoutine_ExFreePool

		// Restore regs & flags

		popfd
		popad
		
		// Copy orginal CompletionRoutine
		// address to eax

		mov eax, [ebp-0x04]
		
		// Free space allocated for
		// CompletionRoutine Address

		add esp, 0x4
		
		// Restore ebp

		pop ebp

		// Jump to orginal CompletionRoutine

		jmp eax
	
	}
}
#endif

/*
DESCRIPTION:

  Wrapper around ExFreePool. 
  Frees newContext.

ARGUMENTS:

  [IN] newContext	- Points to newContext

RETURN:

  VOID
*/
void __stdcall CompletionRoutine_ExFreePool(
											IN PVOID newContext
											)
{
	utdrv_dbgPrint(("CompletionRoutine_ExFreePool:[enter]"));
	utdrv_dbgPrint(("CompletionRoutine_ExFreePool:[argument] newContext = %X",
		newContext));

	ASSERTMSG("newContext must not be NULL", newContext);

	if(newContext)
	{
		// Free memory (NonPaged) allocated for newContext

		ExFreePool(newContext);
	}

	utdrv_dbgPrint(("CompletionRoutine_ExFreePool:[exit]\n"));
}

/*
DESCRIPTION:

  Log CompletionRoutine Parameters 
  (deviceObject, IRP, context)

ARGUMENTS:

  [IN] deviceObject	- Points to device object

  [IN] irp			- Points to IRP

  [IN] context		- Points to context

RETURN:

  VOID
*/
void __stdcall CompletionRoutine_Prolog(
										IN PDEVICE_OBJECT deviceObject,
										IN PIRP irp,
										IN PVOID context
										)
{
	PLOG_DATA logData = NULL;
	PIO_STACK_LOCATION stack = NULL;
	PNEW_CONTEXT newContext = NULL;

	utdrv_dbgPrint(("CompletionRoutine_Prolog:[enter]"));
	utdrv_dbgPrint(("CompletionRoutine_Prolog:[argument] deviceObject = %X",
		deviceObject));
	utdrv_dbgPrint(("CompletionRoutine_Prolog:[argument] irp = %X",
		irp));
	utdrv_dbgPrint(("CompletionRoutine_Prolog:[argument] context = %X\n",
		context));

	if(context)
	{
		newContext = (PNEW_CONTEXT)context;

		//------------------------------------------------------------------
		// When the CompletionRoutine is called by the lower level
		// driver, the deviceObject parameter may be NULL (If 
		// DeviceObject member of stack location was not orginally set)
		// In this case, for logging, use the deviceObject which
		// was saved in the newContext structure in IofCallDriver_Prolog
		//------------------------------------------------------------------

		if(NULL == deviceObject)
		{
			// Current stack location is not valid. Use
			// DeviceObject saved during IofCallDriver

			deviceObject = newContext->deviceObject;
		}

		// Added on April 10, 2008 in V2.1.0 Build 42
		// stack->Context is overwritten in IofCallDriver_Prolog.
		// Restore the overwritten value with orginal context here.
		//
		// Bug Fixed : 
		// Earlier, if driver accessed the stack->Context from its CR it 
		// would refer to newContext created by utdrv,not to orginal context

		utdrv_writeMemorySafe((char *)&newContext->stackPtr->Context,
			(char *)&newContext->orgContext,
			sizeof(PVOID));
		
		// Make the same modification in the saved stack copy

		newContext->stack.Context = newContext->orgContext;

		// Create LOG_DATA

		utdrv_createLogData(deviceObject, 
			newContext->lowerDeviceObject,
			irp,
			irp, 
			&newContext->stack, 
			TRUE, 
			&logData);

		if(logData)
		{
			// Add LOG_DATA to queue

			utdrv_addLogDataToQueue(logData);
		}
	}

	utdrv_dbgPrint(("CompletionRoutine_Prolog:[exit]\n"));
	
	return;
}

/////////////////////////////////////////////////////////////////////
// IoCreateDevice(    
//	IN PDRIVER_OBJECT DriverObject,
//  IN ULONG DeviceExtensionSize,
//  IN PUNICODE_STRING DeviceName OPTIONAL,
//  IN DEVICE_TYPE DeviceType,
//  IN ULONG DeviceCharacteristics,
//  IN BOOLEAN Exclusive,
//  OUT PDEVICE_OBJECT *DeviceObject
// )
/////////////////////////////////////////////////////////////////////

/*
DESCRIPTION:

  IoCreateDevice_ProxyEpilog: Return from IoCreateDevice is
  directed to this funtion

  This function:

  1.Saves current processor state
  2.Calls IoCreateDevice_Epilog with IoCreateDevice
    return value and pointer to new device_object as parameters.
  3.Restores saved processor state.
  4.Issue return (ret)

ARGUMENTS:

  NONE

RETURN:

  VOID
*/
#ifndef _WIN64
__declspec(naked) void IoCreateDevice_ProxyEpilog()
{
	_asm
	{
		mov ebp, esp

		// Save regs and flags

		pushad
		pushfd

		// Push arguments to IoCreateDevice_Epilog
		// (right to left)
		//
		// [ebp+0x20] contains address of 'address of device_object'
		// (PDEVICE_OBJECT *)
		//
		// EAX contains the return value 
		// from IoCreateDevice. Push EAX
		// to recieve return status
		// as argument in Epilog
		
		push eax
		push [ebp+0x20]
		call IoCreateDevice_Epilog

		// Setup return EIP address

		mov ecx, [ebp+0x4]
		mov [ebp+0x20], ecx

		// Restore regs and flags

		popfd
		popad

		// Restore bp orginally pushed from 
		// IoCreateDevice_ProxyProlog

		pop ebp

		// Clean stack upto EIP

		add esp, 0x1C // (7 Arguments) * 4

		ret
	}
}
#endif	

/*
DESCRIPTION:

  IoCreateDevice_ProxyProlog: Calls to IoCreateDevice are
  redirected to this function via IAT.
  This function:

  1.Saves current processor state
  2.Restores saved processor state.
  3.Pushes address of IoCreateDevice_ProxyEpilog to stack
    [This is done for logging return values upon return
	from IoCreateDevice]
  4.jump (jmp indirect) to the original IoCreateDevice routine

ARGUMENTS:

  NONE

RETURN:

  VOID
*/
#ifndef _WIN64
__declspec(naked) void IoCreateDevice_ProxyProlog()
{
	_asm
	{
		// Save ebp

		push ebp
		
		// Make ebp point to current 
		// stack pointer

		mov ebp, esp

		// Push arguments again

		mov eax, [ebp+0x20] // DeviceObject
		push eax
		mov eax, [ebp+0x1C] // Exclusive
		push eax
		mov eax, [ebp+0x18] // DeviceCharacteristics
		push eax
		mov eax, [ebp+0x14] // DeviceType
		push eax
		mov eax, [ebp+0x10] // DeviceName
		push eax
		mov eax, [ebp+0x0C] // DeviceExtensionSize
		push eax
		mov eax, [ebp+0x08] // DriverObject
		push eax

		// Push address of IoCreateDevice_ProxyEpilog 
		// as return EIP. So control transfers to 
		// IoCreateDevice_ProxyEpilog on return from
		// nt!IoCreateDevice

		push IoCreateDevice_ProxyEpilog
		
		// Jmp to the real IoCreateDevice

		jmp dword ptr globalStorage.orgIoCreateDeviceAddress
	}
}
#endif

/*
DESCRIPTION:

  Log IoCreateDevice Params & return value (status)

ARGUMENTS:

  [IN] deviceObject - Points to PDEVICE_OBJECT of the created device

  [IN] status		- NTSTATUS value returned by IoCreateDevice

RETURN:

  VOID
*/
void __stdcall IoCreateDevice_Epilog(
									IN PDEVICE_OBJECT *deviceObject,
									IN NTSTATUS status
									)
{
	KIRQL oldIrql;

	utdrv_dbgPrint(("IoCreateDevice_Epilog:[enter]"));
	utdrv_dbgPrint(("IoCreateDevice_Epilog:[argument] deviceObject = %X",
		*deviceObject));
	utdrv_dbgPrint(("IoCreateDevice_Epilog:[argument] status = %X\n",
		status));

	if(NT_SUCCESS(status) && deviceObject)
	{
		// Add newly created DEVICE_OBJECT to newDeviceQueue

		oldIrql = KeGetCurrentIrql();

		if(oldIrql <= DISPATCH_LEVEL)
		{
			// Acquire newDeviceQueueLock

			KeAcquireSpinLock(&globalStorage.newDeviceQueueLock, &oldIrql);
		}

		// Add PDEVICE_OBJECT to queue

		status = utdrv_pushQ(&globalStorage.newDeviceQueue, 
			*deviceObject,
			sizeof(ULONG_PTR));

		// SET newDeviceArrivalEvent

		if(globalStorage.newDeviceArrivalEvent)
		{
			KeSetEvent(globalStorage.newDeviceArrivalEvent,
				EVENT_INCREMENT,
				FALSE);
		}

		if(oldIrql <= DISPATCH_LEVEL)
		{
			// Release newDeviceQueueLock

			KeReleaseSpinLock(&globalStorage.newDeviceQueueLock, oldIrql);
		}

	}

	utdrv_dbgPrint(("IoCreateDevice_Epilog:[exit]\n"));

	return;
}

/////////////////////////////////////////////////////////////////////
// IoCallDriver(PDEVICE_OBJECT, PIRP)
/////////////////////////////////////////////////////////////////////

/*
DESCRIPTION:

  IofCallDriver_ProxyEpilog: Return from IofCalldriver is
  directed to this funtion

  This function:

  1.Saves current processor state
  2.Calls IofCallDriver_Epilog with IOCALLDRV_INFO
    address as parameter.
  3.Restores saved processor state.
  4.Issue return (ret)

ARGUMENTS:

  NONE

RETURN:

  VOID
*/
#ifndef _WIN64
__declspec(naked) void IofCallDriver_ProxyEpilog()
{
	_asm
	{
	    push ebp

		mov ebp, esp

		// Save regs and flags

		pushad
		pushfd

		// Push arguments for IofCallDriver_Epilog
		// [ebp+0x4] contains address of IOCALLDRV_INFO
		// eax contains the return NTSTATUS code
		
		push eax
		push [ebp+0x4]
		call IofCallDriver_Epilog

		// Restore regs and flags

		popfd
		popad

		pop ebp

		// Free space allocated for
		// storing IOCALLDRV_INFO address

		add esp, 0x4

		ret
	}
}
#endif

/*
DESCRIPTION:

  IofCallDriver_ProxyProlog: Calls to IofCallDriver are
  redirected to this function via IAT.
  This function:

  1.Saves current processor state
  2.Calls IofCallDriver_Prolog with devObj & irp
    as parameters.
  3.Restores saved processor state.
  4.Pushes address of IofCallDriver_ProxyEpilog to stack
    [This is done for logging return values upon return
	from IofCallDriver]
  5.jump (jmp indirect) to the original IofCallDriver routine

ARGUMENTS:

  NONE

RETURN:

  VOID
*/
#ifndef _WIN64
__declspec(naked) void IofCallDriver_ProxyProlog()
{
	_asm
	{
		// Save ebp

		push ebp
		
		// Make ebp point to current 
		// stack pointer

		mov ebp, esp

		// Allocate space for storing
		// IOCALLDRV_INFO Address

		sub esp, 0x4
		
		// Save regs and flags
		
		pushad
		pushfd

		// Fast calling convention uses 
		// ECX and EDX for the first 2 
		// arguments. Push (right to left)
		// them to recieve as arguments 
		// in Prolog

		push edx // IRP
		push ecx // Device Object

		call IofCallDriver_Prolog

		// Save IOCALLDRV_INFO Address
		// in the stack location
		// (just like a local variable in
		//  a function)

		mov [ebp-0x4], eax
		
		// Restore regs and flags

		popfd
		popad

		// Copy IOCALLDRV_INFO address
		// address to eax

		mov eax, [ebp-0x04]
		
		// Free stack space allocated for
		// storing IOCALLDRV_INFO Address

		add esp, 0x4
		
		// Restore ebp

		pop ebp

		// Push IOCALLDRV_INFO address
		// To be made available  
		// to IofCallDriver_ProxyEpilog

		push eax
		
		// Push address of ProxyEpilog so that
		// IP returns to ProxyEpilog after ret
		// from IofCallDriver

		push IofCallDriver_ProxyEpilog
		
		// Jmp to the real IofCallDriver

		jmp dword ptr globalStorage.orgIofCallDriverAddress
	}
}
#endif	

/*
DESCRIPTION:

  Dummy Completion Routine for IoCallDriver invocations
  which does not have CR installed.

  Log CompletionRoutine Parameters 
  (deviceObject, IRP, context)

ARGUMENTS:

  [IN] deviceObject	- Points to device object

  [IN] irp			- Points to IRP

  [IN] context		- Points to context

RETURN:

  VOID
*/
NTSTATUS CompletionRoutine_Dummy(
								 IN PDEVICE_OBJECT deviceObject,
								 IN PIRP irp,
								 IN PNEW_CONTEXT context
								 )
{
	PLOG_DATA logData = NULL;
	PIO_STACK_LOCATION stack = NULL;

	utdrv_dbgPrint(("CompletionRoutine_Dummy:[enter]"));
	utdrv_dbgPrint(("CompletionRoutine_Dummy:[argument] deviceObject = %X",
		deviceObject));
	utdrv_dbgPrint(("CompletionRoutine_Dummy:[argument] irp = %X",
		irp));
	utdrv_dbgPrint(("CompletionRoutine_Dummy:[argument] context = %X\n",
		context));

	if(NULL == deviceObject)
	{
		// Current stack location is not valid. Use
		// DeviceObject saved during IofCallDriver

		deviceObject = context->deviceObject;
	}

	// Added on July 2, 2008 (V2.1.2, Build 47)
	// Restore CompletionRoutine address to NULL & Context
	// Fixed bug reported with USB HID keyboard :
	// Only the first keypress was captured by USBTrace 
	// Reason : the IRPs/IRP_stacks were reused by the HID device stack.

	if(context->stackPtr)
	{
		context->stackPtr->CompletionRoutine = NULL;
		context->stackPtr->Context = context->orgContext;
	}

	// Create LOG_DATA

	utdrv_createLogData(deviceObject, 
		context->lowerDeviceObject,
		irp,
		irp, 
		&context->stack, 
		TRUE, 
		&logData);

	if(logData)
	{
		// Add LOG_DATA to queue

		utdrv_addLogDataToQueue(logData);
	}

	if((irp->CurrentLocation <= irp->StackCount) && irp->PendingReturned)
	{
		IoMarkIrpPending(irp);
	}

	ExFreePool(context);
	
	utdrv_dbgPrint(("CompletionRoutine_Dummy:[exit]\n"));
	
	return STATUS_SUCCESS;
}

/*
DESCRIPTION:

  1. Fills LOG_DATA struct with IofCallDriver Params.
  2. Patch CompletionRoutine address, if exists
  3. Returns address of filled IOCALLDRV_INFO

ARGUMENTS:

  [IN] deviceObject - Points to device object

  [IN]  irp		    - Points to IRP

RETURN:

  [OUT] ioCallDrvInfo - Points to IOCALLDRV_INFO
*/
PVOID __stdcall IofCallDriver_Prolog(
									IN PDEVICE_OBJECT deviceObject,
									IN PIRP irp
									)
{
	PDEVICE_OBJECT currDeviceObject = NULL, lowerDeviceObject = NULL;
	PLOG_DATA logData = NULL;
	PIO_STACK_LOCATION stack = NULL, currStack = NULL;
	PNEW_CONTEXT newContext = NULL;
	PVOID address = 0;
	PIOCALLDRV_INFO ioCallDrvInfo = NULL;

	UCHAR majorFunction = 0;
	ULONG controlCode = 0;

	utdrv_dbgPrint(("IofCallDriver_Prolog:[enter]"));
	utdrv_dbgPrint(("IofCallDriver_Prolog:[argument] deviceObject = %X",
		deviceObject));
	utdrv_dbgPrint(("IofCallDriver_Prolog:[argument] irp = %X\n",
		irp));

	// Modified on April 10, 2005 to get and display
	// the address of the DO which orginated this IRP
	// (which made the IoCallDriver call) instead of
	// displaying the lowerDeviceObject (target DO) always
	//
	// Get orginator deviceObject (currDeviceObject)
	//
	// Modified again on December 13, 2005 (V1.2, Build 14)
	// to get current stack location only if current stack
	// location is <= stack count.
	//

	if(irp->CurrentLocation <= irp->StackCount)
	{
		currStack = IoGetCurrentIrpStackLocation(irp);
	}

	if(currStack && currStack->DeviceObject)
	{
		currDeviceObject = currStack->DeviceObject;
	}
	else
	{
		currDeviceObject = deviceObject;
	}

	// Get the next stack location

	stack = IoGetNextIrpStackLocation(irp);

	if(stack && stack->DeviceObject)
	{
		lowerDeviceObject = stack->DeviceObject;
	}

	// Create LOG_DATA

	utdrv_createLogData(currDeviceObject, 
		lowerDeviceObject,
		irp,
		irp, 
		stack, 
		FALSE, 
		&logData);

	if(logData)
	{
		// Add LOG_DATA to queue

		utdrv_addLogDataToQueue(logData);
	}

	do
	{
		// Create IOCALLDRV_INFO 
		//
		// IofCallDriver_ProxyEpilog will receive this struct
		// as parameter.

		ioCallDrvInfo = (PIOCALLDRV_INFO)ExAllocatePoolWithTag(NonPagedPool,
			sizeof(IOCALLDRV_INFO),
			UTDRV_TAG);

		if(ioCallDrvInfo)
		{
			ioCallDrvInfo->lowerDeviceObject = lowerDeviceObject;
			ioCallDrvInfo->currDeviceObject = currDeviceObject;

			// Modified on Dec 18, 2005 (V1.2, Build 15) 
			// IRP & Stack location can be invalid during
			// IofCallDriver_Epilog. So, copy them instead
			// of saving the pointers. (Caught by verifier)

			RtlCopyMemory(&ioCallDrvInfo->irp, irp, sizeof(IRP));
			RtlCopyMemory(&ioCallDrvInfo->stack, stack, sizeof(IO_STACK_LOCATION));

			// Added on Feb 28, 2008 (V2.1.0, Build 39)
			// to correctly display IRP pointer in log view
			// for IoCallDriver Epilog (return)

			ioCallDrvInfo->irpPtr = irp;
		}

		// Allocate memory for new context

		newContext = (PNEW_CONTEXT)ExAllocatePoolWithTag(NonPagedPool,
			sizeof(NEW_CONTEXT),
			UTDRV_TAG);

		if(NULL == newContext)
		{
			break;
		}

		// Clean new context

		RtlZeroMemory(newContext, sizeof(NEW_CONTEXT));

		// Save the current CompletionRoutine address

		newContext->orgCompletionRoutine = stack->CompletionRoutine;

		// Save the current context pointer

		newContext->orgContext = stack->Context;

		// Modified on Dec 18, 2005 (V1.2, Build 15).
		// Stack location can be invalid during 
		// CompletionRoutine. So, copy the stack instead
		// of saving the pointer. (Caught by verifier)

		// Save the stack

		RtlCopyMemory(&newContext->stack, stack, sizeof(IO_STACK_LOCATION));

		// Added on April 10, 2008 in V2.1.0 Build 42
		// Save stack pointer (To restore Context from CR_Prolog)

		newContext->stackPtr = stack;

		// The DeviceObject to which this IRP is sent 
		// is stored in deviceObject field. This
		// is used for logging in CompletionRoutine_Prolog
		// if the stack->DeviceObject is NULL

		newContext->deviceObject = deviceObject;

		// Save lower(next) DeviceObject address

		newContext->lowerDeviceObject = lowerDeviceObject;

		//
		// Check if the CompletionRoutine is set
		//
		// Modified in Nov 18, 2006 V1.3.1 (Build 21)
		// & Integrated in to the production release
		// on July 6, 2007 V1.3.1 (Build 27)
		//
		// If no CompletionRoutine is set, 
		// set our own dummy CompletionRoutine to log
		// incoming IRPs
		//

		if(NULL == stack->CompletionRoutine)
		{
			IoSetCompletionRoutine(irp, 
				CompletionRoutine_Dummy, 
				newContext,
				TRUE,
				TRUE,
				TRUE);

			break;
		}
		else
		{
			// Patch CompletionRoutine address for logging

			#ifdef _WIN64
				address = &asmx64_CompletionRoutine_ProxyProlog;
			#else
				address = &CompletionRoutine_ProxyProlog;
			#endif
			
			utdrv_writeMemorySafe((char *)&stack->CompletionRoutine,
				(PVOID)&address,
				sizeof(PVOID));

			// Patch context with new context

			stack->Context = newContext;
		}
	}while(FALSE);

	utdrv_dbgPrint(("IofCallDriver_Prolog:[exit] ioCallDrvInfo = %X\n",
		ioCallDrvInfo));
	
	return ioCallDrvInfo;
}

/*
DESCRIPTION:

  Log IofCallDriver Params & return value (status)

ARGUMENTS:

  [IN] ioCallDrvInfo - Points to IOCALLDRV_INFO (Filled by IofCallDriver_Prolog)

  [IN] status		 - Return Status of IoCallDriver 

RETURN:

  VOID
*/
void __stdcall IofCallDriver_Epilog(
									IN PIOCALLDRV_INFO ioCallDrvInfo, 
									IN NTSTATUS status
									)
{
	PLOG_DATA logData = NULL;

	utdrv_dbgPrint(("IofCallDriver_Epilog:[enter]"));
	utdrv_dbgPrint(("IofCallDriver_Epilog:[argument] ioCallDrvInfo = %X",
		ioCallDrvInfo));
	utdrv_dbgPrint(("IofCallDriver_Epilog:[argument] status = %X\n",
		status));

	if(ioCallDrvInfo)
	{
		// The IRP which is to be logged was saved during
		// IofCallDriver_Prolog. So update the status code
		// in it.

		ioCallDrvInfo->irp.IoStatus.Status = status;
		
		// Create LOG_DATA

		utdrv_createLogData(ioCallDrvInfo->currDeviceObject,
			ioCallDrvInfo->lowerDeviceObject,
			ioCallDrvInfo->irpPtr,
			&ioCallDrvInfo->irp,
			&ioCallDrvInfo->stack,
			TRUE,
			&logData);

		if(logData)
		{
			// Add LOG_DATA to queue

			utdrv_addLogDataToQueue(logData);
		}
		

		ExFreePool(ioCallDrvInfo);
	}

	utdrv_dbgPrint(("IofCallDriver_Epilog:[exit]\n"));

	return;
}

/////////////////////////////////////////////////////////////////////
// PoCallDriver(PDEVICE_OBJECT, PIRP)
/////////////////////////////////////////////////////////////////////

/*
DESCRIPTION:

  PoCallDriver_ProxyEpilog: Return from PoCalldriver is
  directed to this funtion

  Note:
  This function uses the logging functions of IofCallDriver

  This function:

  1.Saves current processor state
  2.Calls IofCallDriver_Epilog with IOCALLDRV_INFO 
    address as parameter.
  3.Restores saved processor state.
  4.Issue return (ret)

ARGUMENTS:

  NONE

RETURN:

  VOID
*/
#ifndef _WIN64
__declspec(naked) void PoCallDriver_ProxyEpilog()
{
	_asm
	{
		mov ebp, esp

		// Save regs and flags

		pushad
		pushfd

		// Push arguments for IofCallDriver_Epilog
		// [ebp+0x4] contains address of IOCALLDRV_INFO
		// eax contains the return NTSTATUS code

		push eax
		push [ebp+0x0]
		call IofCallDriver_Epilog

		// Setup return EIP address

		mov ecx, [ebp+0x8]
		mov [ebp+0x10], ecx

		// Restore regs and flags

		popfd
		popad

		// Free space allocated for
		// storing IOCALLDRV_INFO address

		add esp, 0x4

		// Restore ebp orginally pushed from
		// PoCallDriver_ProxyProlog

		pop ebp

		// Clean stack upto EIP

		add esp, 0x8

		ret
	}
}
#endif

/*
DESCRIPTION:

  PoCallDriver_ProxyProlog: Calls to PoCallDriver are
  redirected to this function via IAT.

  Note:
  This function uses the logging functions of IofCallDriver

  This function:

  1.Saves current processor state
  2.Calls IofCallDriver_Prolog with devObj & irp
    as parameters.
  3.Restores saved processor state.
  4.Pushes address of PoCallDriver_ProxyEpilog to stack
    [This is done for logging return values upon return
	from PoCallDriver]
  5.jump (jmp indirect) to the original PoCallDriver routine

ARGUMENTS:

  NONE

RETURN:

  VOID
*/
#ifndef _WIN64
__declspec(naked) void PoCallDriver_ProxyProlog()
{
	_asm
	{
		// Save ebp

		push ebp
		
		// Make ebp point to current 
		// stack pointer

		mov ebp, esp

		// Allocate space for storing
		// IOCALLDRV_INFO Address

		sub esp, 0x4
		
		// Save regs and flags
		
		pushad
		pushfd

		// Push arguments (right to left)

		mov edx, [ebp+0x0C]	// IRP
		push edx
		mov edx, [ebp+0x08]	// DeviceObject
		push edx

		call IofCallDriver_Prolog

		// Save IOCALLDRV_INFO Address
		// in the stack location
		// (just like a local variable in
		//  a function)

		mov [ebp-0x4], eax
		
		// Restore regs and flags

		popfd
		popad

		// Copy IOCALLDRV_INFO address
		// address to eax

		mov eax, [ebp-0x04]
		
		// Free stack space allocated for
		// storing IOCALLDRV_INFO Address

		add esp, 0x4
		
		// Push IOCALLDRV_INFO address
		// To be made available  
		// to IofCallDriver_ProxyEpilog

		push eax

		// Push arguments to PoCallDriver (right to left)
		
		mov eax, [ebp+0x0C]	// IRP
		push eax
		mov eax, [ebp+0x08]	// DeviceObject
		push eax

		// Push address of ProxyEpilog so that
		// IP returns to ProxyEpilog after ret
		// from PoCallDriver

		push PoCallDriver_ProxyEpilog
		
		// Jmp to the real PoCallDriver

		jmp dword ptr globalStorage.orgPoCallDriverAddress
	}
}
#endif

/////////////////////////////////////////////////////////////////////
// IoCompleteRequest(PIRP, CCHAR)
/////////////////////////////////////////////////////////////////////

/*
DESCRIPTION:

  IofCompleteRequest_ProxyProlog: Calls to IofCompleteRequest are
  redirected to this function via IAT.
  This function:

  1.Saves current processor state
  2.Calls IofCompleteRequest_Prolog with irp & priority
    boost value as parameters.
  3.Restores saved processor state.
  4.jump (jmp indirect) to the original IofCompleteRequest routine

ARGUMENTS:

  NONE

RETURN:

  VOID
*/
#ifndef _WIN64
__declspec(naked) void IofCompleteRequest_ProxyProlog()
{
	_asm
	{
		// Save regs and flags
		
		pushad
		pushfd

		// Fast calling convention uses 
		// ECX and EDX for the first 2 
		// arguments. Push (right to left)
		// them to receive as arguments 
		// in Prolog
		
		push edx // Priority Boost
		push ecx // IRP
		call IofCompleteRequest_Prolog

		// Restore regs and flags

		popfd
		popad

		// Jmp to real IofCompleteRequest
		
		jmp dword ptr globalStorage.orgIofCompleteRequestAddress
	}
}
#endif

/*
DESCRIPTION:

  Log IofCompleteRequest Parameters (IRP and Priority Boost)

ARGUMENTS:

  [IN] irp				- Points to IRP

  [IN] priorityBoost	- Priority boost value

RETURN:

  VOID
*/
void __stdcall IofCompleteRequest_Prolog(
									IN PIRP irp,
									IN ULONG priorityBoost
									)
{
	PLOG_DATA logData = NULL;
	PIO_STACK_LOCATION stack = NULL;

	utdrv_dbgPrint(("IofCompleteRequest_Prolog:[enter]"));
	utdrv_dbgPrint(("IofCompleteRequest_Prolog:[argument] irp = %X",
		irp));
	utdrv_dbgPrint(("IofCompleteRequest_Prolog:[argument] priorityBoost = %X\n",
		priorityBoost));

	// Check added on Dec 18, 2005 (V1.2, Build 15)
	// to improve driver stability

	if(irp->CurrentLocation <= irp->StackCount)
	{
		// Get current stack location
		// Current stack location is expected
		// to be valid

		stack = IoGetCurrentIrpStackLocation(irp);

		// Create LOG_DATA

		utdrv_createLogData(stack->DeviceObject, 
			NULL,
			irp,
			irp, 
			stack, 
			TRUE, 
			&logData);

		if(logData)
		{
			// Add LOG_DATA to queue

			utdrv_addLogDataToQueue(logData);
		}
	}

	utdrv_dbgPrint(("IofCompleteRequest_Prolog:[exit]\n"));
	
	return;
}

/////////////////////////////////////////////////////////////////////
// Dispatch(PDEVICE_OBJECT, PIRP)
/////////////////////////////////////////////////////////////////////

/*
DESCRIPTION:

  Dispatch_ProxyProlog: IRP_MJ_XXXs are
  redirected to this function via DriverObject Patch.
  
  This function:

  1.Saves current processor state
  2.Calls Dispatch_Prolog with deviceObject
    & irp as parameters.
  3.Restores saved processor state.
  4.jmp to the original DispatchRoutine 

ARGUMENTS:

  NONE

RETURN:

  VOID
*/
#ifndef _WIN64
__declspec(naked) void Dispatch_ProxyProlog()
{
	_asm
	{
		// Save ebp

		push ebp

		// Make ebp point to current
		// stack pointer

		mov ebp, esp

		// Allocate space for storing
		// orginal DispatchRoutine Address

		sub esp, 0x4
		
		// Save regs and flags
		
		pushad
		pushfd

		// Push arguments (right to left)
		
		mov edx, [ebp+0x0C]	// IRP
		push edx
		mov edx, [ebp+0x08]	// DeviceObject
		push edx

		// Call logging function
		
		// Note:
		//
		// 1. No need to clean stack after call
		//    due to __stdcall calling convention
		//
		// 2. Dispatch_Prolog returns the orginal
		//    address of the DispatchRoutine in
		//    eax

		call Dispatch_Prolog

		// Save org DispatchRoutine Address
		// in the stack location
		// (just like a local variable in
		//  a function)

		mov [ebp-0x4], eax
		
		// Restore regs and flags

		popfd
		popad

		// Copy orginal DispatchRoutine
		// address to eax

		mov eax, [ebp-0x04]
		
		// Free stack space allocated for
		// DispatchRoutine Address

		add esp, 0x4
		
		// Restore ebp

		pop ebp

		// Jump to orginal DispatchRoutine

		jmp eax
	}
}
#endif

/*
DESCRIPTION:

  Log Dispatch Parameters (DeviceObject and IRP).
  Also returns the orginal DispatchRoutine Address
  of the current IRP_MJ_XXX request

ARGUMENTS:

  [IN] deviceObject	- Points to DeviceObject

  [IN] irp			- Points to IRP

RETURN:

  [OUT] orgDispatchRoutine - Contains address of the 
							 orginal DispatchRoutine

*/
PVOID __stdcall Dispatch_Prolog(
								IN PDEVICE_OBJECT deviceObject,
								IN PIRP irp
								)
{
	PVOID orgDispatchRoutine = 0;
	PIO_STACK_LOCATION stack = NULL;
	KIRQL oldIrql;
	ULONG i = 0;
	ULONG numMonitoredDevices = 0;
	PTABLE_NODE monitorTable = NULL;

	PLOG_DATA logData = NULL;
	
	utdrv_dbgPrint(("Dispatch_Prolog:[enter]"));
	utdrv_dbgPrint(("Dispatch_Prolog:[argument] deviceObject = %X",
		deviceObject));
	utdrv_dbgPrint(("Dispatch_Prolog:[argument] irp = %X\n",
		irp));

	// Get current stack.
	// Current stack location is expected to be
	// valid

	stack = IoGetCurrentIrpStackLocation(irp);

	// Create LOG_DATA

	utdrv_createLogData(deviceObject, 
		NULL,
		irp,
		irp, 
		stack, 
		FALSE, 
		&logData);

	if(logData)
	{
		// Add LOG_DATA to queue

		utdrv_addLogDataToQueue(logData);
	}
	
	oldIrql = KeGetCurrentIrql();

	if(oldIrql <= DISPATCH_LEVEL)
	{
		KeAcquireSpinLock(&globalStorage.tableLock, &oldIrql);
	}
	
	__try
	{
		monitorTable = globalStorage.monitorTable;

		InterlockedExchange(&numMonitoredDevices,
						globalStorage.numMonitoredDevices);

		// Search among the monitoredDevices list
		// for the given driverObjcet

		for(i = 0; i < numMonitoredDevices; i++)
		{
			// Check for matching driverObject

			if(monitorTable[i].driverObject == deviceObject->DriverObject)
			{
				orgDispatchRoutine = \
					(monitorTable[i].driverObjectCopy->MajorFunction[stack->MajorFunction]);
				break;
			}
		}
		
		//---------------------------------------
		// TODO:
		// If failed to find a match in the
		// monitorTable, point orgDispatchRoutine
		// to a 'lifeguard' handler which
		// will fail the IRP
		// --------------------------------------
	}
	__finally
	{
		if(oldIrql <= DISPATCH_LEVEL)
		{
			KeReleaseSpinLock(&globalStorage.tableLock, oldIrql);
		}
	}
	
	utdrv_dbgPrint(("Dispatch_Prolog:[exit] orgDispatchRoutine = %X\n",
		orgDispatchRoutine));
	
	return orgDispatchRoutine;
}

/*
DESCRIPTION:

  Handles IRP_MJ_DEVICE_CONTROL requests

ARGUMENTS:

  [IN] deviceObject - Points to device object

  [IN] irp		    - Points to IRP

RETURN:

  STATUS_SUCCESS
*/
NTSTATUS
utdrv_dispatchControl(
					  IN PDEVICE_OBJECT deviceObject,
					  IN PIRP irp
					  )
{
	NTSTATUS status;
	PIO_STACK_LOCATION stack = NULL;
	ULONG controlCode = 0;
	PLOG_DATA logData = NULL;
	ULONG logDataLen = 0;
	PCHAR symbolicLinkName = NULL;
	PCHAR parentSymbolicLinkName = NULL;
	PVOID address = 0;
	ULONG reqLength = 0;

	PIATPATCH_INFO IATPatchInfo = NULL;
	ULONG inBufferLength = 0;
	ULONG outBufferLength = 0;
	ULONG requiredOutputBufferLength;

	BOOLEAN alreadyUnderMonitor = FALSE;
	BOOLEAN stillNeedsToBeMonitored = FALSE;
	BOOLEAN canPatch = FALSE;

	PUSBTRACE_EVENTS usbTraceEvents = NULL;

	PVOID ioBuffer = NULL;
	PGET_LOGDATA_SIZE_IN inGetLogDataSize = NULL;
	PGET_DEVICE_STACK_IN inGetDeviceStack = NULL;
	PGET_CHILD_DEVICE_OBJECTS_IN inGetChildDeviceObjects = NULL;
	PDEVICE_OBJECTS_INFO_OUT outDeviceObjectsInfo = NULL;

	PDEVICE_OBJECT newDeviceObject = NULL;
	ULONG newDeviceObjectLen = 0;
	KIRQL oldIrql;
	USHORT numPackets = 0;

	utdrv_dbgPrint(("utdrv_dispatchControl:[enter]"));
	utdrv_dbgPrint(("utdrv_dispatchControl:[argument] deviceObject = %X",
		deviceObject));
	utdrv_dbgPrint(("utdrv_dispatchControl:[argument] irp = %X\n",
		irp));

	PAGED_CODE();

	stack = IoGetCurrentIrpStackLocation(irp);

	// Get IOCTL code

	controlCode = stack->Parameters.DeviceIoControl.IoControlCode;

	// Get user buffer length

	inBufferLength = stack->Parameters.DeviceIoControl.InputBufferLength;
	outBufferLength = stack->Parameters.DeviceIoControl.OutputBufferLength;

	switch(controlCode)
	{

	//
	// Registers the user mode events
	// a) LOG_DATA availability
	// b) NEW_DEVICE arrival
	//

	case IOCTL_UTDRV_REGISTER_EVENTS:
		
		utdrv_dbgPrint(("utdrv_dispatchControl:[Informational] Received \
								IOCTL_UTDRV_REGISTER_EVENTS"));

		// Check if a UserEvent has already been registered
		
		if((NULL != globalStorage.logDataAvailableEvent) || \
		   (NULL != globalStorage.newDeviceArrivalEvent))
		{
			utdrv_dbgPrint(("utdrv_dispatchControl:[Error] \
				Events already initialized"));
			
			status = STATUS_INVALID_DEVICE_STATE;
			irp->IoStatus.Status = status;
			irp->IoStatus.Information = 0;
			
			break;
		}

		// Check user input buffer length

		if(inBufferLength < sizeof(USBTRACE_EVENTS))
		{
			utdrv_dbgPrint(("utdrv_dispatchControl:[Error] \
				Invalid user input buffer size."));

			status = STATUS_INVALID_BUFFER_SIZE;
			irp->IoStatus.Status = status;
			irp->IoStatus.Information = 0;
			
			break;
		}

		// Get user supplied events handle

		usbTraceEvents = (PUSBTRACE_EVENTS)irp->AssociatedIrp.SystemBuffer;

		// Reference handle to EventObjects

		// LogDataAvailableEvent
		status = ObReferenceObjectByHandle(usbTraceEvents->logDataAvailableEvent,
			EVENT_MODIFY_STATE, 
			*ExEventObjectType,
			irp->RequestorMode,
			(PVOID *)&globalStorage.logDataAvailableEvent,
			NULL);

		if(!NT_SUCCESS(status))
		{
			utdrv_dbgPrint(("utdrv_dispatchControl:[Error] \
				ObReferenceObjectByHandle(logDataAvailableEvent) failed"));

			irp->IoStatus.Status = status;
			irp->IoStatus.Information = 0;
			
			break;
		}

		// NewDeviceArrivalEvent
		status = ObReferenceObjectByHandle(usbTraceEvents->newDeviceArrivalEvent,
			EVENT_MODIFY_STATE, 
			*ExEventObjectType,
			irp->RequestorMode,
			(PVOID *)&globalStorage.newDeviceArrivalEvent,
			NULL);

		if(!NT_SUCCESS(status))
		{
			utdrv_dbgPrint(("utdrv_dispatchControl:[Error] \
				ObReferenceObjectByHandle(newDeviceArrivalEvent) failed"));

			irp->IoStatus.Status = status;
			irp->IoStatus.Information = 0;
			
			break;
		}

		#ifdef _WIN64
		{
			// Windows X64 based initialization

			asmx64_SetCRAndDispatchFP(CompletionRoutine_Prolog,
				CompletionRoutine_ExFreePool,
				Dispatch_Prolog);

			asmx64_SetIoXXFP(IoCreateDevice_Epilog,
				IofCallDriver_Epilog,
				IofCallDriver_Prolog,
				IofCompleteRequest_Prolog);
		}
		#endif

		irp->IoStatus.Status = status;
		irp->IoStatus.Information = 0;

		break;

	//
	// Starts monitoring
	//

	case IOCTL_UTDRV_START_MONITOR:

		utdrv_dbgPrint(("utdrv_dispatchControl:[Informational] Received \
							IOCTL_UTDRV_START_MONITOR"));

		// Check user input buffer length

		if(inBufferLength < sizeof(IATPATCH_INFO))
		{
			utdrv_dbgPrint(("utdrv_dispatchControl:[Error] \
								Invalid user input buffer size."));

			status = STATUS_INVALID_BUFFER_SIZE;
			irp->IoStatus.Status = status;
			irp->IoStatus.Information = 0;
			
			break;
		}

		// Get input structure

		IATPatchInfo = (PIATPATCH_INFO)irp->AssociatedIrp.SystemBuffer;

		ASSERTMSG("IOCTL_UTDRV_START_MONITOR: Input Buffer must not" \
			"be NULL", IATPatchInfo);

		if((NULL == IATPatchInfo) || (NULL == IATPatchInfo->deviceObject))
		{
			utdrv_dbgPrint(("utdrv_dispatchControl:[Error] \
								Invalid user input parameter."));

			status = STATUS_INVALID_PARAMETER;
			irp->IoStatus.Status = status;
			irp->IoStatus.Information = 0;
			
			break;
		}

		// Add info to driver monitor table
		
		status = utdrv_addDeviceToTable(IATPatchInfo, &alreadyUnderMonitor);
		
		if(!NT_SUCCESS(status))
		{
			utdrv_dbgPrint(("utdrv_dispatchControl:[Error] \
								utdrv_addDriverToTable failed."));
			
			irp->IoStatus.Status = status;
			irp->IoStatus.Information = 0;
			
			break;
		}

		if(FALSE == alreadyUnderMonitor)
		{
			// Patch DriverObject

			utdrv_patchDriverObject(IATPatchInfo->driverObject);

			if(IATPatchInfo->IofCallDriver_IATAddress)
			{
				// Save current IAT address for IofCallDriver

				RtlCopyBytes(&globalStorage.orgIofCallDriverAddress,
					IATPatchInfo->IofCallDriver_IATAddress,
					sizeof(ULONG_PTR));
			
				// Patch IATAddress for IofCallDriver

				#ifdef _WIN64
					address = &asmx64_IofCallDriver_ProxyProlog;				
					asmx64_SetOrgIofCallDriverAddress(globalStorage.orgIofCallDriverAddress);
				#else
					address = &IofCallDriver_ProxyProlog;
				#endif

				utdrv_writeMemorySafe((PVOID)IATPatchInfo->IofCallDriver_IATAddress,
					(PVOID)&address,
					sizeof(ULONG_PTR));
			}

			if(IATPatchInfo->IofCompleteRequest_IATAddress)
			{
				// Save current IAT address for IofCompleteRequest

				RtlCopyBytes(&globalStorage.orgIofCompleteRequestAddress,
					IATPatchInfo->IofCompleteRequest_IATAddress,
					sizeof(ULONG_PTR));

				// Patch IATAddress for IofCompleteRequest

				#ifdef _WIN64
					address = &asmx64_IofCompleteRequest_ProxyProlog;
					asmx64_SetOrgIofCompleteRequestAddress(globalStorage.orgIofCompleteRequestAddress);
				#else
					address = &IofCompleteRequest_ProxyProlog;
				#endif

				utdrv_writeMemorySafe((PVOID)IATPatchInfo->IofCompleteRequest_IATAddress,
					(PVOID)&address,
					sizeof(ULONG_PTR));
			}

			if(IATPatchInfo->PoCallDriver_IATAddress)
			{
				// Save current IAT address for PoCallDriver

				RtlCopyBytes(&globalStorage.orgPoCallDriverAddress,
					IATPatchInfo->PoCallDriver_IATAddress,
					sizeof(ULONG_PTR));

				// Patch IATAddress for PoCallDriver

				#ifdef _WIN64
					address = &asmx64_PoCallDriver_ProxyProlog;
					asmx64_SetOrgPoCallDriverAddress(globalStorage.orgPoCallDriverAddress);
				#else
					address = &PoCallDriver_ProxyProlog;
				#endif

				utdrv_writeMemorySafe((char *)IATPatchInfo->PoCallDriver_IATAddress,
					(PVOID)&address,
					sizeof(ULONG_PTR));
			}	
		}

		status = STATUS_SUCCESS;
		irp->IoStatus.Status = status;
		irp->IoStatus.Information = sizeof(IATPATCH_INFO);

		break;

	//
	// Stops monitoring
	//

	case IOCTL_UTDRV_STOP_MONITOR:

		utdrv_dbgPrint(("utdrv_dispatchControl:[Informational] Received \
							IOCTL_UTDRV_STOP_MONITOR"));

		// Check user input buffer length

		if(inBufferLength < sizeof(IATPATCH_INFO))
		{
			utdrv_dbgPrint(("utdrv_dispatchControl:[Error] \
								Invalid user input buffer size."));

			status = STATUS_INVALID_BUFFER_SIZE;
			irp->IoStatus.Status = status;
			irp->IoStatus.Information = 0;

			break;
		}

		// Get input structure

		IATPatchInfo = (PIATPATCH_INFO)irp->AssociatedIrp.SystemBuffer;

		ASSERTMSG("IOCTL_UTDRV_STOP_MONITOR: Input Buffer must not" \
			"be NULL", IATPatchInfo);
		
		if(NULL == IATPatchInfo)
		{
			utdrv_dbgPrint(("utdrv_dispatchControl:[Error] \
								Invalid user input buffer."));

			status = STATUS_INVALID_PARAMETER;
			irp->IoStatus.Status = status;
			irp->IoStatus.Information = 0;
			
			break;
		}

		// Delete info from driver monitor table
		
		status = utdrv_deleteDeviceFromTable(IATPatchInfo,
			TRUE, // CheckMode = TRUE
			&stillNeedsToBeMonitored);

		if(!NT_SUCCESS(status))
		{
			utdrv_dbgPrint(("utdrv_dispatchControl:[Error] \
								utdrv_deleteDeviceFromTable failed."));
			
			irp->IoStatus.Status = status;
			irp->IoStatus.Information = 0;

			break;
		}

		// Added on April 19, 2005 to prevent crash due to
		// device removal
		//
		// Check if the driver image can be patched

		if((NULL != IATPatchInfo->driverName) || IATPatchInfo->pipeInfoMonitor)
		{
			canPatch = TRUE;
		}

		if((FALSE == stillNeedsToBeMonitored) && canPatch)  
		{
			// Restore DriverObject

			utdrv_restoreDriverObject(IATPatchInfo->driverObject);

			if(IATPatchInfo->IofCallDriver_IATAddress)
			{
				// Restore IATAddress for IofCallDriver
				
				utdrv_writeMemorySafe((PVOID)IATPatchInfo->IofCallDriver_IATAddress,
					(PVOID)&globalStorage.orgIofCallDriverAddress,
					sizeof(ULONG_PTR));
			}

			if(IATPatchInfo->IofCompleteRequest_IATAddress)
			{
				// Restore IATAddress for IofCompleteRequest
				
				utdrv_writeMemorySafe((PVOID)IATPatchInfo->IofCompleteRequest_IATAddress,
					(PVOID)&globalStorage.orgIofCompleteRequestAddress,
					sizeof(ULONG_PTR));
			}

			if(IATPatchInfo->PoCallDriver_IATAddress)
			{
				// Restore IATAddress for PoCallDriver
				
				utdrv_writeMemorySafe((PVOID)IATPatchInfo->PoCallDriver_IATAddress,
					(PVOID)&globalStorage.orgPoCallDriverAddress,
					sizeof(ULONG_PTR));
			}
		}

		// Delete info from driver monitor table
		
		status = utdrv_deleteDeviceFromTable(IATPatchInfo,
			FALSE, // CheckMode = FALSE
			&stillNeedsToBeMonitored);
		
		if(!NT_SUCCESS(status))
		{
			utdrv_dbgPrint(("utdrv_dispatchControl:[Error] \
								utdrv_deleteDriverFromTable failed."));
		}

		// Added on April 19, 2005
		// Free both logData and newDevice Queues so that
		// they do not appear/affect in the next monitoring
		// session

		utdrv_freeAllQueues();

		status = STATUS_SUCCESS;
		irp->IoStatus.Status = status;
		irp->IoStatus.Information = 0;

		break;

	//
	// Start monitor for device arrival (IoCreateDevice from hub driver)
	//

	case IOCTL_UTDRV_START_MONITOR_FOR_DEVARRIVAL:

		utdrv_dbgPrint(("utdrv_dispatchControl:[Informational] Received \
							IOCTL_UTDRV_START_MONITOR_FOR_DEVARRIVAL"));

		// Check user input buffer length

		if(inBufferLength < sizeof(IATPATCH_INFO))
		{
			utdrv_dbgPrint(("utdrv_dispatchControl:[Error] \
								Invalid user input buffer size."));

			status = STATUS_INVALID_BUFFER_SIZE;
			irp->IoStatus.Status = status;
			irp->IoStatus.Information = 0;
			
			break;
		}

		// Get input structure

		IATPatchInfo = (PIATPATCH_INFO)irp->AssociatedIrp.SystemBuffer;

		ASSERTMSG("IOCTL_UTDRV_START_MONITOR_FOR_DEVARRIVAL: Input Buffer must not" \
			"be NULL", IATPatchInfo);

		if(NULL == IATPatchInfo)
		{
			utdrv_dbgPrint(("utdrv_dispatchControl:[Error] \
								Invalid user input buffer."));

			status = STATUS_INVALID_PARAMETER;
			irp->IoStatus.Status = status;
			irp->IoStatus.Information = 0;
			
			break;
		}

		if(IATPatchInfo->IoCreateDevice_IATAddress)
		{
			// Save current IAT address for IoCreateDevice

			RtlCopyBytes(&globalStorage.orgIoCreateDeviceAddress,
				IATPatchInfo->IoCreateDevice_IATAddress,
				sizeof(ULONG_PTR));
		
			// Patch IATAddress for IoCreateDevice

			#ifdef _WIN64
				address = &asmx64_IoCreateDevice_ProxyProlog;
			#else
				address = &IoCreateDevice_ProxyProlog;
			#endif
			
			utdrv_writeMemorySafe((PVOID)IATPatchInfo->IoCreateDevice_IATAddress,
				(PVOID)&address,
				sizeof(ULONG_PTR));
		}

		#ifdef _WIN64
		{
			asmx64_SetOrgIoCreateDevice(globalStorage.orgIoCreateDeviceAddress);
		}
		#endif

		status = STATUS_SUCCESS;
		irp->IoStatus.Status = status;
		irp->IoStatus.Information = 0;

		break;

	//
	// Stop monitor for device arrival (IoCreateDevice from hub driver)
	//

	case IOCTL_UTDRV_STOP_MONITOR_FOR_DEVARRIVAL:

		utdrv_dbgPrint(("utdrv_dispatchControl:[Informational] Received \
							IOCTL_UTDRV_STOP_MONITOR_FOR_DEVARRIVAL"));

		// Check user input buffer length

		if(inBufferLength < sizeof(IATPATCH_INFO))
		{
			utdrv_dbgPrint(("utdrv_dispatchControl:[Error] \
								Invalid user input buffer size."));

			status = STATUS_INVALID_BUFFER_SIZE;
			irp->IoStatus.Status = status;
			irp->IoStatus.Information = 0;
			
			break;
		}

		// Get input structure

		IATPatchInfo = (PIATPATCH_INFO)irp->AssociatedIrp.SystemBuffer;

		ASSERTMSG("IOCTL_UTDRV_STOP_MONITOR_FOR_DEVARRIVAL: Input Buffer must not" \
			"be NULL", IATPatchInfo);

		if(NULL == IATPatchInfo)
		{
			utdrv_dbgPrint(("utdrv_dispatchControl:[Error] \
								Invalid user input buffer."));

			status = STATUS_INVALID_PARAMETER;
			irp->IoStatus.Status = status;
			irp->IoStatus.Information = 0;
			
			break;
		}

		if(IATPatchInfo->IoCreateDevice_IATAddress)
		{
			// Restore IATAddress for IoCreateDevice
			
			utdrv_writeMemorySafe((PVOID)IATPatchInfo->IoCreateDevice_IATAddress,
				(PVOID)&globalStorage.orgIoCreateDeviceAddress,
				sizeof(ULONG_PTR));
		}

		status = STATUS_SUCCESS;
		irp->IoStatus.Status = status;
		irp->IoStatus.Information = 0;

		break;

	//
	// Get newly arrived DEVICE_OBJECT from queue
	//

	case IOCTL_UTDRV_GET_NEW_DEVOBJECT:

		utdrv_dbgPrint(("utdrv_dispatchControl:[Informational] Received \
							IOCTL_UTDRV_GET_NEW_DEVOBJECT"));

		// Check user output buffer length

		if(outBufferLength < sizeof(ULONG))
		{
			utdrv_dbgPrint(("utdrv_dispatchControl:[Error] \
								Invalid user output buffer size."));

			status = STATUS_INVALID_BUFFER_SIZE;
			irp->IoStatus.Status = status;
			irp->IoStatus.Information = 0;
			
			break;
		}
		
		// Acquire newDeviceQueueLock
		KeAcquireSpinLock(&globalStorage.newDeviceQueueLock, &oldIrql);
		{
			if(!utdrv_isQueueEmpty(&globalStorage.newDeviceQueue))
			{
				// Get new DeviceObject from queue

				status = utdrv_popQ(&globalStorage.newDeviceQueue, 
					&newDeviceObject,
					&newDeviceObjectLen);
			}
			else
			{
				status = STATUS_UNSUCCESSFUL;
			}
		}		
		// Release newDeviceQueueLock
		KeReleaseSpinLock(&globalStorage.newDeviceQueueLock, oldIrql);

		if(NT_SUCCESS(status))
		{
			RtlCopyMemory((PVOID)irp->AssociatedIrp.SystemBuffer,
				(PVOID)&newDeviceObject,
				sizeof(PDEVICE_OBJECT));

			irp->IoStatus.Status = status;
			irp->IoStatus.Information = sizeof(PDEVICE_OBJECT);
		}
		else
		{
			utdrv_dbgPrint(("utdrv_dispatchControl:[error]" \
				"Pop(newDeviceQueue) failed"));

			irp->IoStatus.Status = status;
			irp->IoStatus.Information = 0;
		}

		break;
		
	//
	// Get size of the next LOG_DATA
	//

	case IOCTL_UTDRV_GET_LOGDATA_SIZE:

		utdrv_dbgPrint(("utdrv_dispatchControl:[Informational] Received \
							IOCTL_UTDRV_GET_LOGDATA_SIZE"));

		// Get input structure

		inGetLogDataSize = \
			(PGET_LOGDATA_SIZE_IN)irp->AssociatedIrp.SystemBuffer;

		logDataLen = utdrv_peekQueueDataSize(&globalStorage.logQueue, &numPackets);

		// Check user output buffer length

		if(outBufferLength < sizeof(GET_LOGDATA_SIZE_IN))
		{
			utdrv_dbgPrint(("utdrv_dispatchControl:[Error] \
								Invalid user output buffer size."));

			status = STATUS_INVALID_BUFFER_SIZE;
			irp->IoStatus.Status = status;
			irp->IoStatus.Information = 0;
			
			break;
		}

		// Copy back logdata_size info

		inGetLogDataSize->dataLen = logDataLen;
		inGetLogDataSize->numPackets = numPackets;
		
		status = STATUS_SUCCESS;
		irp->IoStatus.Status = status;
		irp->IoStatus.Information = sizeof(GET_LOGDATA_SIZE_IN);

		break;

	//
	// Get LOG_DATA
	//

	case IOCTL_UTDRV_GET_LOGDATA:

		utdrv_dbgPrint(("utdrv_dispatchControl:[Informational] Received \
							IOCTL_UTDRV_GET_LOGDATA"));

		// Check user input buffer length

		if(inBufferLength < sizeof(USHORT))
		{
			utdrv_dbgPrint(("utdrv_dispatchControl:[Error] \
								Invalid user input buffer size."));

			status = STATUS_INVALID_BUFFER_SIZE;
			irp->IoStatus.Status = status;
			irp->IoStatus.Information = 0;
			
			break;
		}
		
		// Get input buffer

		ioBuffer = irp->AssociatedIrp.SystemBuffer;

		// Get input data from input buffer (numPackets)

		RtlCopyMemory(&numPackets, ioBuffer, sizeof(USHORT));

		// Check user output buffer length

		logDataLen = utdrv_peekQueueDataSize(&globalStorage.logQueue, &numPackets);

		if(outBufferLength < logDataLen)
		{
			utdrv_dbgPrint(("utdrv_dispatchControl:[Error] \
								Invalid user output buffer size."));

			status = STATUS_INVALID_BUFFER_SIZE;
			irp->IoStatus.Status = status;
			irp->IoStatus.Information = 0;
			
			break;
		}

		// Get output buffer

		ioBuffer = MmGetSystemAddressForMdlSafe(irp->MdlAddress, NormalPagePriority);

		if(NULL == ioBuffer)
		{
			utdrv_dbgPrint(("utdrv_dispatchControl:[Error] \
								MmGetSystemAddressForMdlSafe for output buffer failed"));

			status = STATUS_UNSUCCESSFUL;
			irp->IoStatus.Status = status;
			irp->IoStatus.Information = 0;
			
			break;
		}
		
		// Get LOG_DATA from queue to output buffer

		status = utdrv_getLogDataFromQueue(ioBuffer, numPackets);

		if(NT_SUCCESS(status))
		{
			irp->IoStatus.Status = status;
			irp->IoStatus.Information = logDataLen;
		}
		else
		{
			utdrv_dbgPrint(("utdrv_dispatchControl:[error]" \
				"utdrv_getLogDataFromQueue failed"));

			irp->IoStatus.Status = status;
			irp->IoStatus.Information = 0;
		}

		break;

	//
	// Returns the DEVICE_OBJECTs which belongs to 
	// the given driver (dev_objs created by the given driver)
	//

	case IOCTL_UTDRV_GET_CHILD_DEVICE_OBJECTS:

		utdrv_dbgPrint(("utdrv_dispatchControl:[Informational] Received \
							IOCTL_UTDRV_GET_CHILD_DEVICE_OBJECTS"));

		// Check user input buffer length

		if(inBufferLength < sizeof(GET_CHILD_DEVICE_OBJECTS_IN))
		{
			utdrv_dbgPrint(("utdrv_dispatchControl:[Error] \
								Invalid user input buffer size."));

			status = STATUS_INVALID_BUFFER_SIZE;
			irp->IoStatus.Status = status;
			irp->IoStatus.Information = 0;
			
			break;
		}

		// Get input structure

		inGetChildDeviceObjects = \
			(PGET_CHILD_DEVICE_OBJECTS_IN)irp->AssociatedIrp.SystemBuffer;

		if(NULL == inGetChildDeviceObjects)
		{
			utdrv_dbgPrint(("utdrv_dispatchControl:[Error] \
								Invalid user input buffer."));

			status = STATUS_INVALID_PARAMETER;
			irp->IoStatus.Status = status;
			irp->IoStatus.Information = 0;
			
			break;
		}

		// Allocate output structure

		outDeviceObjectsInfo = \
			(PDEVICE_OBJECTS_INFO_OUT)ExAllocatePoolWithTag(NonPagedPool,
			outBufferLength,
			UTDRV_TAG);

		if(NULL == outDeviceObjectsInfo)
		{
			utdrv_dbgPrint(("utdrv_dispatchControl:[Error] \
								Failed to allocate output buffer."));

			status = STATUS_INSUFFICIENT_RESOURCES;
			irp->IoStatus.Status = status;
			irp->IoStatus.Information = 0;
			
			break;
		}
			

		// Check user output buffer length

		requiredOutputBufferLength = \
		sizeof(DEVICE_OBJECTS_INFO_OUT) + \
		(inGetChildDeviceObjects->numberOfDeviceObjects * sizeof(DEVICE_OBJECT_INFO));

		if(outBufferLength < requiredOutputBufferLength)
		{
			utdrv_dbgPrint(("utdrv_dispatchControl:[Error] \
								Invalid user output buffer size."));

			status = STATUS_INVALID_BUFFER_SIZE;
			irp->IoStatus.Status = status;
			irp->IoStatus.Information = 0;
			
			ExFreePool(outDeviceObjectsInfo);

			break;
		}

		// Get child device objects info

		status = utdrv_getChildDeviceObjectsInfo(inGetChildDeviceObjects,
			outDeviceObjectsInfo);

		if(!NT_SUCCESS(status))
		{
			utdrv_dbgPrint(("utdrv_dispatchControl:[Error] \
								utdrv_getChildDeviceObjectsInfo failed."));
			
			irp->IoStatus.Status = status;
			irp->IoStatus.Information = 0;
			
			ExFreePool(outDeviceObjectsInfo);

			break;
		}

		// Copy DeviceObjectsInfo to output buffer

		RtlCopyMemory(irp->AssociatedIrp.SystemBuffer,
			outDeviceObjectsInfo,
			outBufferLength);

		// Free memory allocated for output buffer

		ExFreePool(outDeviceObjectsInfo);

		status = STATUS_SUCCESS;
		irp->IoStatus.Status = status;
		irp->IoStatus.Information = outBufferLength;

		break;

	//
	// Returns all DEVICE_OBJECTs in the device stack 
	// of the given device object (all dev_objs below the given driver)
	//

	case IOCTL_UTDRV_GET_DEVICE_STACK:

		utdrv_dbgPrint(("utdrv_dispatchControl:[Informational] Received \
							IOCTL_UTDRV_GET_DEVICE_STACK"));

		// Check user input buffer length

		if(inBufferLength < sizeof(GET_DEVICE_STACK_IN))
		{
			utdrv_dbgPrint(("utdrv_dispatchControl:[Error] \
								Invalid user input buffer size."));

			status = STATUS_INVALID_BUFFER_SIZE;
			irp->IoStatus.Status = status;
			irp->IoStatus.Information = 0;
			
			break;
		}

		// Get input structure

		inGetDeviceStack = \
			(PGET_DEVICE_STACK_IN)irp->AssociatedIrp.SystemBuffer;

		if(NULL == inGetDeviceStack)
		{
			utdrv_dbgPrint(("utdrv_dispatchControl:[Error] \
								Invalid user input buffer."));

			status = STATUS_INVALID_PARAMETER;
			irp->IoStatus.Status = status;
			irp->IoStatus.Information = 0;
			
			break;
		}

		// Allocate output structure

		outDeviceObjectsInfo = \
			(PDEVICE_OBJECTS_INFO_OUT)ExAllocatePoolWithTag(NonPagedPool,
			outBufferLength,
			UTDRV_TAG);

		if(NULL == outDeviceObjectsInfo)
		{
			utdrv_dbgPrint(("utdrv_dispatchControl:[Error] \
								Failed to allocate output buffer."));

			status = STATUS_INSUFFICIENT_RESOURCES;
			irp->IoStatus.Status = status;
			irp->IoStatus.Information = 0;
			
			break;
		}
			
		// Check user output buffer length

		requiredOutputBufferLength = \
		sizeof(DEVICE_OBJECTS_INFO_OUT) + \
		(inGetDeviceStack->numberOfDeviceObjects * sizeof(DEVICE_OBJECT_INFO));

		if(outBufferLength < requiredOutputBufferLength)
		{
			utdrv_dbgPrint(("utdrv_dispatchControl:[Error] \
								Invalid user output buffer size."));

			status = STATUS_INVALID_BUFFER_SIZE;
			irp->IoStatus.Status = status;
			irp->IoStatus.Information = 0;
			
			ExFreePool(outDeviceObjectsInfo);

			break;
		}

		// Get device object info

		status = utdrv_getDeviceStackInfo(inGetDeviceStack, outDeviceObjectsInfo);

		if(!NT_SUCCESS(status))
		{
			utdrv_dbgPrint(("utdrv_dispatchControl:[Error] \
								utdrv_getDeviceStackInfo failed."));
			
			irp->IoStatus.Status = status;
			irp->IoStatus.Information = 0;
			
			ExFreePool(outDeviceObjectsInfo);

			break;
		}

		// Copy DeviceObjectsInfo to output buffer

		RtlCopyMemory(irp->AssociatedIrp.SystemBuffer,
			outDeviceObjectsInfo,
			outBufferLength);

		// Free memory allocated for output buffer

		ExFreePool(outDeviceObjectsInfo);
		
		status = STATUS_SUCCESS;
		irp->IoStatus.Status = status;
		irp->IoStatus.Information = outBufferLength;

		break;

	//
	// Set Timestamp type
	//

	case IOCTL_UTDRV_SET_TS_TYPE:

		utdrv_dbgPrint(("utdrv_dispatchControl:[Informational] Received \
							IOCTL_UTDRV_SET_TS_TYPE"));

		// Check user input buffer length

		if(inBufferLength < sizeof(UCHAR))
		{
			utdrv_dbgPrint(("utdrv_dispatchControl:[Error] \
								Invalid user input buffer size."));

			status = STATUS_INVALID_BUFFER_SIZE;
			irp->IoStatus.Status = status;
			irp->IoStatus.Information = 0;
			
			break;
		}
		
		// Get input buffer

		ioBuffer = irp->AssociatedIrp.SystemBuffer;

		// Get input data from input buffer (numPackets)

		RtlCopyMemory(&globalStorage.tsType, ioBuffer, sizeof(UCHAR));

		irp->IoStatus.Status = STATUS_SUCCESS;
		irp->IoStatus.Information = 0;
		break;

	case IOCTL_UTDRV_RESET_DEVICE:

		utdrv_dbgPrint(("utdrv_dispatchControl:[Informational] Received \
							IOCTL_UTRL_RESET_DEVICE"));

		// Check user input buffer length

		if(inBufferLength < sizeof(PDEVICE_OBJECT))
		{
			utdrv_dbgPrint(("utdrv_dispatchControl:[Error] \
								Invalid user input buffer size."));

			status = STATUS_INVALID_BUFFER_SIZE;
			irp->IoStatus.Status = status;
			irp->IoStatus.Information = 0;
			
			break;
		}
		
		// Get device object pointer
		RtlCopyMemory(&newDeviceObject, irp->AssociatedIrp.SystemBuffer, sizeof(PDEVICE_OBJECT));

		// Reset Device
		utdrv_resetDevice(newDeviceObject);

		irp->IoStatus.Status = STATUS_SUCCESS;
		irp->IoStatus.Information = 0;
		break;

	default:

		utdrv_dbgPrint(("utdrv_dispatchControl:[Informational] Received \
							IOCTL_UTDRV_XXX (Unknown)"));
		
		status = STATUS_INVALID_DEVICE_REQUEST;
		irp->IoStatus.Status = status;
		irp->IoStatus.Information = 0;

		ASSERTMSG("Unhandled DeviceIoControl Code", FALSE);

	}

	// Complete the IRP. 

	IoCompleteRequest(irp, IO_NO_INCREMENT);

	utdrv_dbgPrint(("utdrv_dispatchControl:[exit] Status = %X\n",
		status));

	return status;
}

/*
DESCRIPTION:

  Add [driverObject, driverObjectCopy]
  to the driver monitor table

ARGUMENTS:

  [IN]  IATPatchInfo		- Points to IATPATCH_INFO structure

  [OUT] alreadyUnderMonitor	- TRUE if the driver is already
							  in the list of monitored drivers

RETURN:

  NTSTATUS
*/
NTSTATUS
utdrv_addDeviceToTable(
					   IN PIATPATCH_INFO IATPatchInfo,
					   OUT BOOLEAN *alreadyUnderMonitor
					   )
{
	NTSTATUS status = STATUS_SUCCESS;
	KIRQL oldIrql;
	ULONG i = 0;
	ULONG numMonitoredDevices = 0;
	PTABLE_NODE monitorTableNode = NULL;
	PTABLE_NODE monitorTable = NULL;
	PDRIVER_OBJECT driverObject = NULL, driverObjectCopy = NULL;
	LARGE_INTEGER perfFreq;

	utdrv_dbgPrint(("utdrv_addDeviceToTable:[enter]"));
	utdrv_dbgPrint(("utdrv_addDeviceToTable:[argument] IATPatchInfo = %X",
		IATPatchInfo));
	utdrv_dbgPrint(("utdrv_addDeviceToTable:[argument] alreadyUnderMonitor = %X\n",
		alreadyUnderMonitor));

	PAGED_CODE();

	ASSERTMSG("IATPatchInfo must not be NULL", IATPatchInfo);
	ASSERTMSG("alreadyUnderMonitor must not be NULL", alreadyUnderMonitor);
	
	do
	{
		if((NULL == IATPatchInfo) || (NULL == IATPatchInfo->driverObject) || (NULL == alreadyUnderMonitor))
		{
			utdrv_dbgPrint(("utdrv_addDeviceToTable:[error] \
				driverObject is NULL"));

			status = STATUS_INVALID_PARAMETER;
			break;
		}

		driverObject = IATPatchInfo->driverObject;

		// Added in V1.3.1, Oct 12, 2006
		// To fix the crash while accessing driverObject
		// for copying after acquiring spin lock.
		//
		// Make driverObjectCopy (NonPaged Copy of driverObject)
		// before acquiring spin lock

		driverObjectCopy = (PDRIVER_OBJECT)ExAllocatePoolWithTag(
			NonPagedPool,
			sizeof(DRIVER_OBJECT),
			UTDRV_TAG);

		if(NULL == driverObjectCopy)
		{
			utdrv_dbgPrint(("utdrv_addDeviceToTable:[error] \
				Allocate driverObjectCopy failed!"));

			status = STATUS_INSUFFICIENT_RESOURCES;
			break;
		}

		RtlCopyBytes(driverObjectCopy, driverObject, sizeof(DRIVER_OBJECT));

		*alreadyUnderMonitor = FALSE;

		// Acquire tableLock

		KeAcquireSpinLock(&globalStorage.tableLock, &oldIrql);

		__try
		{

			monitorTable = globalStorage.monitorTable;

			InterlockedExchange(&numMonitoredDevices,
				globalStorage.numMonitoredDevices);

			// Check if the driver already exists 
			// in the current list of monitored drivers

			for(i=0; i < numMonitoredDevices; i++)
			{
				if(monitorTable[i].driverObject == driverObject)
				{
					InterlockedIncrement(&monitorTable[i].count);

					*alreadyUnderMonitor = TRUE;

					break;
				}
			}

			if(*alreadyUnderMonitor)
			{
				break;
			}
			
			// Check if the driver has reached the maximum limit of 
			// monitorable devices

			if(InterlockedExchangeAdd(&numMonitoredDevices, 0) \
				>= UTDRV_MAX_MONITOR_DEVICES)
			{
				utdrv_dbgPrint(("utdrv_addDeviceToTable:[error] \
					numMonitoredDevices has reached max limit"));
				
				status = STATUS_INSUFFICIENT_RESOURCES;
				break;
			}

			// Get address to monitorTable
			
			monitorTableNode = &globalStorage.monitorTable[numMonitoredDevices];

			// Init Node

			monitorTableNode->count = 1;

			monitorTableNode->driverObject = driverObject;

			monitorTableNode->pipeInfoMonitor = IATPatchInfo->pipeInfoMonitor;

			// Store driverObjectCopy

			monitorTableNode->driverObjectCopy = driverObjectCopy;

			// Increment number of monitored device

			InterlockedIncrement(&globalStorage.numMonitoredDevices);

			// Code added in V2.0.2, Build 39 (Feb 20. 2008)
			// to fix the following bug : 
			// logged requests of previous capture sessions 
			// are displayed in a new capture session

			// Clean capture queue
			// (Done only for the first device object in a capture session)

			if(1 == globalStorage.numMonitoredDevices)
			{
				utdrv_freeAllQueues();
			}

			// Code added in V2.0.2, Build 39 (Feb 20. 2008)
			// for high resolution timestamps for captured requests

			// Initialize captureStartTime 
			// (Done only for the first device object in a capture session)

			if(1 == globalStorage.numMonitoredDevices)
			{
				globalStorage.captureStartTime = KeQueryPerformanceCounter(&perfFreq);
			}
		}
		__finally
		{
			// Release tableLock

			KeReleaseSpinLock(&globalStorage.tableLock, oldIrql);
		}

	}while(FALSE);

	if(!NT_SUCCESS(status) && driverObjectCopy)
	{
		ExFreePool(driverObjectCopy);
	}

	utdrv_dbgPrint(("utdrv_addDeviceToTable:[exit] status = %X\n",
		status));
	
	return status;
}

/*
DESCRIPTION:

  Remove [driverObject, driverObjectCopy]
  from the driver monitor table

ARGUMENTS:

  [IN]  IATPatchInfo		- Points to IATPATCH_INFO structure

  [IN] checkMode				- TRUE means, this function
								  will only check if the 
								  driver still needs to be
								  monitored

  [OUT] stillNeedsToBeMonitored	- TRUE if the device still
								  needs to exist in the table

RETURN:

  NTSTATUS
*/
NTSTATUS
utdrv_deleteDeviceFromTable(
							IN PIATPATCH_INFO IATPatchInfo,
							IN BOOLEAN checkMode,
							OUT BOOLEAN *stillNeedsToBeMonitored
							)
{
	NTSTATUS status = STATUS_SUCCESS;
	KIRQL oldIrql;
	ULONG i;
	PDRIVER_OBJECT driverObject;

	PTABLE_NODE monitorTable = NULL;
	ULONG numMonitoredDevices = 0;

	utdrv_dbgPrint(("utdrv_deleteDeviceFromTable:[enter]"));
	utdrv_dbgPrint(("utdrv_deleteDeviceFromTable:[argument] IATPatchInfo = %X",
		IATPatchInfo));
	utdrv_dbgPrint(("utdrv_deleteDeviceFromTable:[argument] checkMode = %X",
		checkMode));
	utdrv_dbgPrint(("utdrv_deleteDeviceFromTable:[argument] stillNeedsToBeMonitored = %X\n",
		stillNeedsToBeMonitored));

	PAGED_CODE();
	
	ASSERTMSG("IATPatchInfo must not be NULL", IATPatchInfo);
	ASSERTMSG("stillNeedsToBeMonitored must not be NULL", stillNeedsToBeMonitored);
	
	do
	{
		if((NULL == IATPatchInfo) || (NULL == IATPatchInfo->driverObject) || 
			(NULL == stillNeedsToBeMonitored))
		{
			utdrv_dbgPrint(("utdrv_deleteDeviceFromTable:[error] \
				Invalid input parameter"));
			
			status = STATUS_INVALID_PARAMETER;
			break;
		}

		driverObject = IATPatchInfo->driverObject;

		*stillNeedsToBeMonitored = FALSE;

		// Acquire tableLock

		KeAcquireSpinLock(&globalStorage.tableLock, &oldIrql);

		__try
		{
			monitorTable = globalStorage.monitorTable;

			InterlockedExchange(&numMonitoredDevices,
				globalStorage.numMonitoredDevices);

			// Search for the driverObject in the monitorTable

			for(i=0; i < numMonitoredDevices; i++)
			{
				if(monitorTable[i].driverObject == driverObject)
				{
					ASSERT(monitorTable[i].count);

					if(monitorTable[i].count > 1)
					{
						*stillNeedsToBeMonitored = TRUE;
					}

					if(FALSE == checkMode)
					{
						// Decrement count

						monitorTable[i].count--;
					}

					break;
				}
			}

			// Check if a match was found

			if(i >= numMonitoredDevices)
			{
				utdrv_dbgPrint(("utdrv_deleteDeviceFromTable:[error] \
					driverObject not found in monitorTable"));
				
				status = STATUS_UNSUCCESSFUL;
				break;
			}
			
			if((*stillNeedsToBeMonitored) || checkMode)
			{
				break;
			}

			// Free DriverObject

			ASSERTMSG("driverObjectCopy NULL not expected", monitorTable[i].driverObjectCopy);

			if(monitorTable[i].driverObjectCopy)
			{
				ExFreePool(monitorTable[i].driverObjectCopy);
			}

			// Defrag the monitorTable

			for(;i < (numMonitoredDevices-1); i++)
			{
				RtlCopyBytes(&monitorTable[i],
					&monitorTable[i+1],
					sizeof(TABLE_NODE));
			}

			// Decrement the number of monitored devices

			InterlockedDecrement(&globalStorage.numMonitoredDevices);

			// Reset Pipe Info table

			if(IATPatchInfo->pipeInfoMonitor)
			{
				globalStorage.numPipeEntries = 0;
			}
		}
		__finally
		{
			// Release tableLock

			KeReleaseSpinLock(&globalStorage.tableLock, oldIrql);
		}

	}while(FALSE);
	
	utdrv_dbgPrint(("utdrv_deleteDeviceFromTable:[exit] status = %X\n",
		status));
	
	return status;
}

/*
DESCRIPTION:

  Patches the Dispatch Points of the 
  DriverObject of the given DeviceObject

ARGUMENTS:

  [IN][OUT] driverObject - Points to DriverObject

RETURN:

  VOID
*/
VOID
utdrv_patchDriverObject(
						IN PDRIVER_OBJECT driverObject
						)
{
	ULONG i;
	PVOID address;

	utdrv_dbgPrint(("utdrv_patchDriverObject:[enter]"));
	utdrv_dbgPrint(("utdrv_patchDriverObject:[argument] driverObject = %X\n",
		driverObject));
	
	ASSERTMSG("DriverObject must not be NULL", driverObject);

	#ifdef _WIN64
		address = &asmx64_Dispatch_ProxyProlog;
	#else
		address = &Dispatch_ProxyProlog;
	#endif

	for(i = 0; i <= IRP_MJ_MAXIMUM_FUNCTION; i++)
	{
		// Patch address for dispatch routine

		if(driverObject->MajorFunction[i])
		{
			utdrv_writeMemorySafe((PVOID)&driverObject->MajorFunction[i],
				(PVOID)&address,
				sizeof(ULONG_PTR));
		}
	}

	utdrv_dbgPrint(("utdrv_patchDriverObject:[exit]\n"));
}

/*
DESCRIPTION:

  Restores the Dispatch Points of the 
  DriverObject of the given DeviceObject

ARGUMENTS:

  [IN][OUT] driverObject - Points to DriverObject

RETURN:

  VOID
*/
VOID
utdrv_restoreDriverObject(
						IN PDRIVER_OBJECT driverObject
						)
{
	PTABLE_NODE monitorTable = NULL;
	PDRIVER_OBJECT driverObjectCopy = NULL;
	ULONG i = 0;
	ULONG address;
	KIRQL oldIrql;

	utdrv_dbgPrint(("utdrv_restoreDriverObject:[enter]"));
	utdrv_dbgPrint(("utdrv_restoreDriverObject:[argument] driverObject = %X\n",
		driverObject));
	
	ASSERTMSG("DriverObject must not be NULL", driverObject);

	// Acquire tableLock

	KeAcquireSpinLock(&globalStorage.tableLock, &oldIrql);

	__try
	{
		monitorTable = globalStorage.monitorTable;

		// Search among the monitoredDevices list
		// for the given driverObjcet

		for(i = 0; i < globalStorage.numMonitoredDevices; i++)
		{
			// Check for matching driverObject

			if(monitorTable[i].driverObject == driverObject)
			{
				driverObjectCopy = monitorTable[i].driverObjectCopy;
				
				for(i = 0; i <= IRP_MJ_MAXIMUM_FUNCTION; i++)
				{
					// Restore addresses for dispatch routines

					utdrv_writeMemorySafe((PVOID)&driverObject->MajorFunction[i],
						(PVOID)&driverObjectCopy->MajorFunction[i],
						sizeof(ULONG_PTR));
				}
			}
		}
	}
	__finally
	{
		// Release tableLock

		KeReleaseSpinLock(&globalStorage.tableLock, oldIrql);
	}

	utdrv_dbgPrint(("utdrv_restoreDriverObject:[exit]\n"));
}

