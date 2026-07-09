#ifndef _UTDRV_H
#define _UTDRV_H

//----------------------------------------------------
// Definitions
//----------------------------------------------------

#define UTDRV_TAG 'rDtU'

#define UTDRV_DEVICE_NAME L"\\Device\\utdrv"
#define UTDRV_DOSDEVICE_NAME L"\\DosDevices\\utdrv"

#define IoGetPrevIrpStackLocation( Irp ) (\
    (Irp)->Tail.Overlay.CurrentStackLocation + 1 )

// The maximum size of the chunk which can be
// read in one call to GET_LOGDATA ioctl

#define UTDRV_MAX_LOGDATA_CHUNK_SIZE	(25 * 1024 * 1024)	// 25 MB

// Maximum numbers of USB 3.0 pipes to track
// for PipeHandle to EPAddr translation

#define MAX_PIPE_DATA	100

//----------------------------------------------------
// Support for URBs supported only in Vista
//
// !Note: This must be removed once WinDDK is
// used to compile the system
//----------------------------------------------------

#define URB_FUNCTION_SET_PIPE_IO_POLICY              0x0033
#define URB_FUNCTION_GET_PIPE_IO_POLICY              0x0034

#ifndef URB_FUNCTION_CONTROL_TRANSFER_EX

#define URB_FUNCTION_CONTROL_TRANSFER_EX             0x0032

struct _URB_CONTROL_TRANSFER_EX {
    struct _URB_HEADER Hdr;
    USBD_PIPE_HANDLE PipeHandle;
    ULONG TransferFlags;
    ULONG TransferBufferLength;
    PVOID TransferBuffer;
    PMDL TransferBufferMDL;             // *optional*
    ULONG Timeout;                      // *optional* timeout in milliseconds
                                        // for this request, 0 = no timeout
                                        // if this is a chain of commands
#ifdef WIN64
    ULONG Pad;
#endif
    struct _URB_HCD_AREA hca;           // fields for HCD use
    UCHAR SetupPacket[8];
};

/*
SFIO parameters 
*/

typedef enum _USB_IO_PRIORITY  {

    UsbIoPriorty_Normal = 0,
    UsbIoPriority_High = 8,
    UsbIoPriority_VeryHigh = 16

} USB_IO_PRIORITY  ;

typedef struct _USB_IO_PARAMETERS {

    /* iomap and schedule priority for pipe */
    USB_IO_PRIORITY UsbIoPriority;    
   
    /* max-irp, number of irps that can complete per frame */
    ULONG UsbMaxPendingIrps;

    /* These fields are read-only */
    /* This is the same value returned in the pipe_info structure and is the largest request the 
       controller driver can handle */
    ULONG UsbMaxControllerTransfer;

} USB_IO_PARAMETERS, *PUSB_IO_PARAMETERS;

struct _URB_PIPE_IO_POLICY {
    
    struct _URB_HEADER Hdr;
    /* NULL indicates default pipe */
    USBD_PIPE_HANDLE PipeHandle; 
    USB_IO_PARAMETERS UsbIoParamters;
  
};

#endif

//----------------------------------------------------
// UTDRV Device GUID
// {1685820F-685E-42ad-8B70-AA5072C091F2}
//----------------------------------------------------

DEFINE_GUID(GUID_UTDRV_DEVINTERFACE, \
	0x1685820f, 0x685e, 0x42ad, 0x8b, 0x70, 0xaa, 0x50, 0x72, 0xc0, 0x91, 0xf2);

//----------------------------------------------------
// Table Node
//----------------------------------------------------

typedef struct _TABLE_NODE
{
	// Points to DriverObject

	PDRIVER_OBJECT driverObject;

	// Driver Object: Points to
	// the copy of the original 
	// DriverObject.
	// (DriverPbject before patching)

	PDRIVER_OBJECT driverObjectCopy;

	// Monitor device enumeration for Pipe Information
	// For USB 3.0 endpoint address resolution

	BOOLEAN pipeInfoMonitor;

	// Number of Monitor Requests
	// received for this driver
	// The driver image is restored
	// when count equals zero.

	ULONG count;

}TABLE_NODE, *PTABLE_NODE;

//----------------------------------------------------
// Info of IoCallDriver params
//
// Allocated during IofCallDriver_Prolog and used in
// IofCallDriver_Epilog
//----------------------------------------------------

typedef struct _IOCALLDRV_INFO
{
	// IRP pointer of IoCallDriver

	PIRP irpPtr;

	// IRP param of IoCallDriver

	IRP irp;

	// nextStack->DeviceObject
	
	PDEVICE_OBJECT lowerDeviceObject;

	// currStack->DeviceObject

	PDEVICE_OBJECT currDeviceObject;

	// Next IRP stack location

	IO_STACK_LOCATION stack;

}IOCALLDRV_INFO, *PIOCALLDRV_INFO;

//----------------------------------------------------
// New Contex
//
// This context structure is used to replace
// the context in the iostacklocation when
// IoCallDriver is called. This is done to
// store the orginal address of the completion
// routine (if any) in this structure
//----------------------------------------------------

typedef struct _NEW_CONTEXT
{
	// Pointer to the original context

	PVOID orgContext;

	// Address of the orginal completionRoutine

	PIO_COMPLETION_ROUTINE orgCompletionRoutine;

	// Address of the device object to
	// which the IRP was sent using IoCallDriver
	// This is used for logging if the
	// stack->DeviceObject is NULL

	PDEVICE_OBJECT deviceObject;

	// Address of the lower DO of the 
	// DO which made the IoCallDriver call

	PDEVICE_OBJECT lowerDeviceObject;

	// IRP Stack Location

	IO_STACK_LOCATION stack;

	// Orginal IRP Stack Pointer

	PIO_STACK_LOCATION stackPtr;

}NEW_CONTEXT, *PNEW_CONTEXT;

//--------------------------------------------------------------------
// Pipe Information Table (For USB 3.0 endpoint address resolution)
//--------------------------------------------------------------------

typedef struct _PIPE_DATA 
{
	USBD_PIPE_HANDLE pipeHandle;
	UCHAR epAddress;

}PIPE_DATA, *PPIPE_DATA;

//----------------------------------------------------
// Global structure
//----------------------------------------------------

typedef struct _GLOBAL_STORAGE
{
	// Points to the device object

	PDEVICE_OBJECT deviceObject;

	// Symbolic link name
	
	UNICODE_STRING dosDeviceName;

	// Orginal IAT address for IofCallDriver

	PVOID orgIofCallDriverAddress;
	
	// Orginal IAT address for IofCompleteRequest

	PVOID orgIofCompleteRequestAddress;

	// Orginal IAT address for PoCallDriver

	PVOID orgPoCallDriverAddress;

	// Orginal IAT address of IoCreateDevice

	PVOID orgIoCreateDeviceAddress;

	// Number of devices under _monitor_

	ULONG numMonitoredDevices;

	// Monitor driver info table

	TABLE_NODE monitorTable[UTDRV_MAX_MONITOR_DEVICES];
	
	// SpinLock to synchronize access to monitorTable

	KSPIN_LOCK tableLock;

	// Log Queue

	QUEUE logQueue;

	// Log Queue Lock

	KSPIN_LOCK logQueueLock;

	// Queue of newly arrived device objects
	// (Used if logging HotPluggable devices is enabled)

	QUEUE newDeviceQueue;

	// New device Queue Lock

	KSPIN_LOCK newDeviceQueueLock;

	// Event which is signalled
	// when logged data is
	// available

	PKEVENT logDataAvailableEvent;

	// Event which is signalled
	// when a new device is
	// arrived

	PKEVENT newDeviceArrivalEvent;

	// Capture start time for timestamp

	LARGE_INTEGER captureStartTime;

	// Time stamp type
	UCHAR tsType;

	// Pipe data store count
	USHORT numPipeEntries;

	// USB 3.0 Pipe Information
	PIPE_DATA pipeData[MAX_PIPE_DATA];

}GLOBAL_STORAGE, *PGLOBAL_STORAGE;

//----------------------------------------------------
// Function prototypes
//----------------------------------------------------

NTSTATUS 
DriverEntry(
			IN PDRIVER_OBJECT driverObject,
			IN PUNICODE_STRING registryPath
			);

VOID
utdrv_deInit();

VOID
utdrv_freeAllQueues();

VOID
utdrv_unload(
			 IN PDRIVER_OBJECT driverObject
			 );

NTSTATUS
utdrv_createDevice(
				IN PDRIVER_OBJECT driverObject
				);

NTSTATUS
utdrv_create(
			 IN PDEVICE_OBJECT deviceObject,
			 IN PIRP irp
			 );

NTSTATUS
utdrv_close(
			 IN PDEVICE_OBJECT deviceObject,
			 IN PIRP irp
			 );

NTSTATUS
utdrv_dispatchControl(
					  IN PDEVICE_OBJECT deviceObject,
					  IN PIRP irp
					  );

NTSTATUS
utdrv_addDeviceToTable(
					   IN PIATPATCH_INFO IATPatchInfo,
					   OUT BOOLEAN *alreadyUnderMonitor
					   );

NTSTATUS
utdrv_deleteDeviceFromTable(
							IN PIATPATCH_INFO IATPatchInfo,
							IN BOOLEAN checkMode,
							OUT BOOLEAN *stillNeedsToBeMonitored
							);

NTSTATUS
utdrv_getTargetDevicePdo(
						 IN PDEVICE_OBJECT fdo,
						 OUT PDEVICE_OBJECT *pdo
						 );

NTSTATUS
utdrv_getLowerDeviceObject(
						   IN PDEVICE_OBJECT fdo,
						   OUT PDEVICE_OBJECT *lowerDeviceObject
						   );

NTSTATUS
utdrv_getDeviceObject(
					  IN PCHAR symbolicLinkName,
					  OUT PDEVICE_OBJECT *deviceObject
					  );
NTSTATUS
utdrv_getDeviceObjectMethod2(
							 IN PCHAR symbolicLinkName,
							 IN PCHAR parentSymbolicLinkName,
							 OUT PDEVICE_OBJECT *deviceObject
							 );

NTSTATUS
utdrv_getObjectName(
					IN PVOID object,
					OUT PANSI_STRING objectName
					);

NTSTATUS
utdrv_doesDOMatch(
				  IN PDEVICE_OBJECT deviceObject,
				  IN PCHAR deviceName
				  );

NTSTATUS
utdrv_getChildDeviceObjectsInfo(
								IN PGET_CHILD_DEVICE_OBJECTS_IN inGetChildDeviceObjects,
								OUT PDEVICE_OBJECTS_INFO_OUT outDeviceObjectsInfo
								);

NTSTATUS
utdrv_getDeviceStackInfo(
						 IN PGET_DEVICE_STACK_IN inGetDeviceStack,
						 OUT PDEVICE_OBJECTS_INFO_OUT outDeviceObjectsInfo
						 );

NTSTATUS 
utdrv_resetDevice(
				IN PDEVICE_OBJECT pdo
				);

NTSTATUS 
utdrv_checkPipeInfo(
					IN PIRP irp,
					IN PURB urb
					);

VOID
utdrv_sniffPipeInfo(
					IN PIRP irp, 
					IN PURB urb
					);

NTSTATUS
utdrv_fillDeviceObjectInfo(
						   IN PDEVICE_OBJECT deviceObject,
						   IN PDRIVER_OBJECT driverObject,
						   OUT PDEVICE_OBJECT_INFO deviceObjectInfo
						   );

UCHAR
utdrv_getEndPointAddress(
						 IN USBD_PIPE_HANDLE pipeHandle
						 );

VOID
utdrv_patchDriverObject(
						IN PDRIVER_OBJECT driverObject
						);

VOID
utdrv_restoreDriverObject(
						IN PDRIVER_OBJECT driverObject
						);

VOID
utdrv_createLogData(
					IN PDEVICE_OBJECT deviceObject,
					IN PDEVICE_OBJECT lowerDeviceObject,
					IN PIRP irpPtr,
					IN PIRP irp,
					IN PIO_STACK_LOCATION stack,
					IN BOOLEAN in,
					OUT PLOG_DATA *logData
					);

VOID
utdrv_timeStamp(
				IN PLOG_DATA logData
				);

NTSTATUS
utdrv_addLogDataToQueue(
						IN PLOG_DATA logData
						);

NTSTATUS
utdrv_getLogDataFromQueue(
						  IN PVOID data,
						  IN USHORT numPackets
						  );

ULONG 
utdrv_serializeIrpData(
					   IN PIRP irp,
					   IN PIO_STACK_LOCATION stack,
					   OUT PVOID dest,
					   IN BOOLEAN in,
					   OUT BOOLEAN *displayBuffer);

ULONG 
utdrv_serializeUrbData(
					   IN PURB urb,
					   OUT PVOID pData,
					   IN BOOLEAN in,
					   OUT BOOLEAN *displayBuffer,
					   OUT PUCHAR endPointAddress
					   );

ULONG
utdrv_serializeUsbInternalIoctl(
								IN PIRP irp,
								IN PIO_STACK_LOCATION stack,
								OUT PVOID dest,
							    IN BOOLEAN in,
								OUT BOOLEAN *displayBuffer);

VOID
utdrv_copyTransferBuffer(
						 IN PVOID dest,
						 IN ULONG *dataSize,
						 IN PVOID transferBuffer,
						 IN PMDL transferBufferMDL,
						 IN ULONG size
						 );

NTSTATUS 
utdrv_writeMemorySafe(char *dest, char *source, UCHAR length);

void __stdcall IoCreateDevice_Epilog(
									IN PDEVICE_OBJECT *deviceObject,
									IN NTSTATUS status
									);

PVOID __stdcall IofCallDriver_Prolog(
									 IN PDEVICE_OBJECT deviceObject,
									 IN PIRP irp
									 );

void __stdcall IofCallDriver_Epilog(
									IN PIOCALLDRV_INFO ioCallDrvInfo,
									IN NTSTATUS status
									);

void __stdcall IofCompleteRequest_Prolog(
										 IN PIRP irp,
										 IN ULONG priorityBoost
										 );

void __stdcall CompletionRoutine_Prolog(
										IN PDEVICE_OBJECT deviceObject,
										IN PIRP irp,
										IN PVOID context
										);

void __stdcall CompletionRoutine_ExFreePool(
											IN PVOID newContext
											);

PVOID __stdcall Dispatch_Prolog(
								IN PDEVICE_OBJECT deviceObject,
								IN PIRP irp
								);

//-----------------------------------------------------------
// ObQueryNameString (Undocumented Function)
//-----------------------------------------------------------

NTKERNELAPI
NTSTATUS
ObQueryNameString(                                              
    IN PVOID Object,      
    OUT POBJECT_NAME_INFORMATION ObjectNameInfo,                
    IN ULONG Length,                                            
    OUT PULONG ReturnLength                                     
    );

//-----------------------------------------------------------
// ObReferenceObjectByName (Undocumented Function)
//-----------------------------------------------------------

extern POBJECT_TYPE *IoDeviceObjectType;
extern POBJECT_TYPE *IoDriverObjectType;
extern POBJECT_TYPE *IoAdapterObjectType;

extern NTSYSAPI NTSTATUS NTAPI ObReferenceObjectByName(
IN PUNICODE_STRING ObjectPath,
IN ULONG Attributes,
IN PACCESS_STATE PassedAccessState OPTIONAL,
IN ACCESS_MASK DesiredAccess OPTIONAL,
IN POBJECT_TYPE ObjectType,
IN KPROCESSOR_MODE AccessMode,
IN OUT PVOID ParseContext OPTIONAL,
OUT PVOID *ObjectPtr
); 

NTSYSAPI
ULONG
NTAPI PsGetCurrentThreadId(); 

extern BOOLEAN MmIsAddressValid(
  __in  PVOID VirtualAddress
);

#endif
