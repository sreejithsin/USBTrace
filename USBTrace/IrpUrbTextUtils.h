
#ifndef _IRPURB_TEXT_UTILS_H_
#define _IRPURB_TEXT_UTILS_H_

#include ".\inc\usbioctl.h"
#include ".\inc\usbuser.h"

PCHAR GetNTStatusString(NTSTATUS Status);

PCHAR GetTypeText(PLOG_DATA logData);

VOID GetRequestText(PLOG_DATA logData, CString& strRequestText);

PCHAR GetIRPRequestText(PLOG_DATA logData);

CString GetControlDescReqText(PLOG_DATA logData);

VOID GetURBRequestText(PLOG_DATA logData, CString& strRequestText);

PCHAR GetURBFunctionText(PLOG_DATA logData);

PCHAR GetIrpMJText(PLOG_DATA logData);

PCHAR GetIrpMNText(PLOG_DATA logData);

PCHAR GetUSBDStatusText(USBD_STATUS status);

PCHAR GetUSBDStatusDesc(USBD_STATUS status);

BOOL GetInternalUsbIoctlText(PLOG_DATA logData, CString& strText);

BOOL GetUserModeUsbIoctlText(PLOG_DATA logData, CString& strText);

VOID GetUsbConnectionStatusText(USB_CONNECTION_STATUS usbConnStatus, CString& strText);

VOID GetDescriptorTypeText(UCHAR usbDescriptorType, CString& strText);

VOID GetRequestCodeText(UCHAR requestCode, CString& strText);

PCHAR GetWDMPowerStateText(WDMUSB_POWER_STATE powerState);

VOID GetClassText(UCHAR classCode, UCHAR subClassCode, UCHAR protocolCode,
				  CString& strClass, CString& strSubClass, CString& strProtocol);

PCHAR WideStrToMultiStr(PWCHAR WideStr);

BOOL GetUsbVIDPID(USHORT vid, USHORT pid, CString& strVendor, CString& strProduct);

PCHAR GetNextLine(PCHAR pIn);

#endif