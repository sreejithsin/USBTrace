#ifndef _IOCTL_H
#define _IOCTL_H

#ifndef CTL_CODE
	#pragma message("CTL_CODE undefined. Include winioctl.h or wdm.h")
#endif

#define MAX_PATH_CUSTOM 256

#define UTDRV_IOCTL_BASE 0x800

//----------------------------------------------------
// Maximum number of USB devices which can be traced
// simultaneously
//----------------------------------------------------

#define UTDRV_MAX_MONITOR_DEVICES 15

//----------------------------------------------------
// Time stamp types
//----------------------------------------------------

#define TS_TYPE_PRECISION	0
#define TS_TYPE_SYSTEM		1

//----------------------------------------------------
// enum LogType
//----------------------------------------------------

typedef enum _LogType
{
	CallDriver,
	CompleteRequest,
	Dispatch,
	CompletionRoutine

}LogType;

//----------------------------------------------------
// IOCTL structure [IN](REGISTER_EVENTS)
//----------------------------------------------------

typedef struct _USBTRACE_EVENTS
{
	// Handle to the event which will
	// be SET when LOG_DATA is available

	HANDLE logDataAvailableEvent;

	// Handle to the event which will 
	// be SET when a new device arrives
	// (When hub driver calls IoCreateDevice)
	// Used only when automatic HotPluggable 
	// logging is enabled

	HANDLE newDeviceArrivalEvent;

}USBTRACE_EVENTS, *PUSBTRACE_EVENTS;

//----------------------------------------------------
// IOCTL structure 
// [IN][OUT](START_MONITOR & STOP_MONITOR)
// [IN](START_MONITOR_FOR_DEVARRIVAL & STOP_MONITOR_FOR_DEVARRIVAL)
//----------------------------------------------------

typedef struct _IATPATCH_INFO
{
	// Pointer to the location of 'address of IofCallDriver'
	// in the module's Import Table

	PVOID IofCallDriver_IATAddress;

	// Pointer to the location of 'address of IofCompleteRequest'
	// in the module's Import Table

	PVOID IofCompleteRequest_IATAddress;

	// Pointer to the location of 'address of PoCallDriver'
	// in the module's Import Table

	PVOID PoCallDriver_IATAddress;

	// Pointer to the location of 'address of IoCreateDevice'
	// in the module's Import Table

	PVOID IoCreateDevice_IATAddress;

	// DEVICE_OBJECT Pointer of the device to
	// be monitored

	PDEVICE_OBJECT deviceObject; 

	// DRIVER_OBJECT Pointer of the driver to
	// be monitored. Filled by utdrv in response
	// to START_MONITOR

	PDRIVER_OBJECT driverObject;

	// Points to driver name

	PCHAR driverName;

	// Added for USB 3.0 endpoint address resolution
	// Monitor only for Pipe Information during
	// device enuemeration. Do not capture and queue requests

	BOOLEAN pipeInfoMonitor;
	
}IATPATCH_INFO, *PIATPATCH_INFO;

//----------------------------------------------------
// IOCTL structure [IN](GET_CHILD_DEVICE_OBJECTS)
//----------------------------------------------------

typedef struct _GET_CHILD_DEVICE_OBJECTS_IN
{
	// Number of DEVICE_OBJECTs 
	// created by the given driver.
	
	ULONG numberOfDeviceObjects;

	// Driver Name 

	CHAR driverName[MAX_PATH_CUSTOM];

}GET_CHILD_DEVICE_OBJECTS_IN, *PGET_CHILD_DEVICE_OBJECTS_IN;

//----------------------------------------------------
// IOCTL structure [IN](GET_DEVICE_STACK)
//----------------------------------------------------

typedef struct _GET_DEVICE_STACK_IN
{
	// Number of DEVICE_OBJECTs in
	// the device stack below the
	// given driver

	ULONG numberOfDeviceObjects;

	// DeviceObject Address

	PVOID deviceObjectAddress;

}GET_DEVICE_STACK_IN, *PGET_DEVICE_STACK_IN;

//----------------------------------------------------------------------------
// Device Object Information
//----------------------------------------------------------------------------

typedef struct _DEVICE_OBJECT_INFO
{
	// Device Name (If exists)

	CHAR deviceName[MAX_PATH_CUSTOM];

	// Service Name of the driver

	CHAR serviceName[MAX_PATH_CUSTOM];

	// Device Object Address

	PVOID deviceObjectAddress;

	// Driver Object Address

	PVOID driverObjectAddress;

}DEVICE_OBJECT_INFO, *PDEVICE_OBJECT_INFO;

//------------------------------------------------------------------------
// IOCTL structure [OUT](GET_CHILD_DEVICE_OBJECTS & GET_DEVICE_STACK)
//------------------------------------------------------------------------

typedef struct _DEVICE_OBJECTS_INFO_OUT
{
	// Number of DEVICE_OBJECTs

	ULONG numberOfDeviceObjects;

	// Variable sized array of DEVICE_OBJECT_INFO
	
	DEVICE_OBJECT_INFO devObjectInfo[1];

}DEVICE_OBJECTS_INFO_OUT, *PDEVICE_OBJECTS_INFO_OUT;

//------------------------------------------------------------------------
// IOCTL structure [IN](GET_LOGDATA_SIZE)
//------------------------------------------------------------------------

typedef struct _GET_LOGDATA_SIZE_IN
{
	// Size of logData packets (accumulated)

	ULONG dataLen;

	// Number of LOG_DATA packets

	USHORT numPackets;
}
GET_LOGDATA_SIZE_IN, *PGET_LOGDATA_SIZE_IN;

//----------------------------------------------------
// Log structure
//----------------------------------------------------

#ifdef _WIN64
	#pragma pack(8)
#else
	#pragma pack(1)
#endif
typedef struct _LOG_DATA
{
	// Size of the logData

	ULONG logDataSize;
	
	// IN or OUT

	BOOLEAN in;

	// Current thread Id.
	// This is used to filter out
	// any IRP sent by the USBTrace application

	ULONG threadId;

	// Time Stamp

	struct _TIME_STAMP
	{
		USHORT hour;
		USHORT minute;
		ULONG  second;
		ULONG  mSecond;

	}timeStamp;

	// Points to DeviceObject
	
	PDEVICE_OBJECT deviceObject;

	// Points to lower DeviceObject

	PDEVICE_OBJECT lowerDeviceObject;

	// Points to IRP

	PIRP irpPtr;

	// IRP Copy

	IRP irp;

	// Flag whether the 
	// buffer is to be displayed

	BOOLEAN displayBuffer;

	// Buffer Length

	ULONG bufferLen;

	// Stack Copy

	IO_STACK_LOCATION stack;

	// Is URB

	BOOLEAN urbPresent;

	// Endpoint address
	// Valid only if urbPresent

	UCHAR endPointAddresss;

	// Comment added for request

	PUCHAR pComment;

	// Is request flagged

	BOOLEAN isFlagged;

	// URB Header

	struct _URB_HEADER urbHeader;

	//
	// Variable Length Part:
	// urbHeader is followed by
	// serialized urb contents 
	// and IRP/URB buffer
	//

}LOG_DATA, *PLOG_DATA;
#pragma pack()

//----------------------------------------------------
// IOCTL definitions
//----------------------------------------------------

#define IOCTL_UTDRV_START_MONITOR \
	CTL_CODE(FILE_DEVICE_UNKNOWN, \
		 UTDRV_IOCTL_BASE + 1, \
		 METHOD_BUFFERED, \
		 FILE_ANY_ACCESS)

#define IOCTL_UTDRV_STOP_MONITOR \
	CTL_CODE(FILE_DEVICE_UNKNOWN, \
		 UTDRV_IOCTL_BASE + 2, \
		 METHOD_BUFFERED, \
		 FILE_ANY_ACCESS)

#define IOCTL_UTDRV_GET_LOGDATA_SIZE \
	CTL_CODE(FILE_DEVICE_UNKNOWN, \
		 UTDRV_IOCTL_BASE + 3, \
		 METHOD_BUFFERED, \
		 FILE_ANY_ACCESS)

#define IOCTL_UTDRV_GET_LOGDATA \
	CTL_CODE(FILE_DEVICE_UNKNOWN, \
		 UTDRV_IOCTL_BASE + 4, \
		 METHOD_OUT_DIRECT, \
		 FILE_ANY_ACCESS)

#define IOCTL_UTDRV_REGISTER_EVENTS \
	CTL_CODE(FILE_DEVICE_UNKNOWN, \
		 UTDRV_IOCTL_BASE + 5, \
		 METHOD_BUFFERED, \
		 FILE_ANY_ACCESS)

#define IOCTL_UTDRV_GET_CHILD_DEVICE_OBJECTS \
	CTL_CODE(FILE_DEVICE_UNKNOWN, \
		 UTDRV_IOCTL_BASE + 6, \
		 METHOD_BUFFERED, \
		 FILE_ANY_ACCESS)

#define IOCTL_UTDRV_GET_DEVICE_STACK \
	CTL_CODE(FILE_DEVICE_UNKNOWN, \
		 UTDRV_IOCTL_BASE + 7, \
		 METHOD_BUFFERED, \
		 FILE_ANY_ACCESS)

#define IOCTL_UTDRV_START_MONITOR_FOR_DEVARRIVAL \
	CTL_CODE(FILE_DEVICE_UNKNOWN, \
		 UTDRV_IOCTL_BASE + 8, \
		 METHOD_BUFFERED, \
		 FILE_ANY_ACCESS)

#define IOCTL_UTDRV_STOP_MONITOR_FOR_DEVARRIVAL \
	CTL_CODE(FILE_DEVICE_UNKNOWN, \
		 UTDRV_IOCTL_BASE + 9, \
		 METHOD_BUFFERED, \
		 FILE_ANY_ACCESS)

#define IOCTL_UTDRV_GET_NEW_DEVOBJECT \
	CTL_CODE(FILE_DEVICE_UNKNOWN, \
		 UTDRV_IOCTL_BASE + 10, \
		 METHOD_BUFFERED, \
		 FILE_ANY_ACCESS)

#define IOCTL_UTDRV_SET_TS_TYPE \
	CTL_CODE(FILE_DEVICE_UNKNOWN, \
		 UTDRV_IOCTL_BASE + 11, \
		 METHOD_BUFFERED, \
		 FILE_ANY_ACCESS)

#define IOCTL_UTDRV_RESET_DEVICE \
	CTL_CODE(FILE_DEVICE_UNKNOWN, \
		 UTDRV_IOCTL_BASE + 12, \
		 METHOD_BUFFERED, \
		 FILE_ANY_ACCESS)
#endif