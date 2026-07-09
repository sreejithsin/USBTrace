// InfoGen.h: interface for the CInfoGen class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_INFOGEN_H__09CE62C4_23C6_4281_BAE7_8AAE9C430173__INCLUDED_)
#define AFX_INFOGEN_H__09CE62C4_23C6_4281_BAE7_8AAE9C430173__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "ntddk.h"
#include "wdm.h"
#include "..\utdrv\ioctl.h"
#include ".\inc\usbioctl.h"
#include ".\inc\usbuser.h"
#include "winioctl.h"
#include "usbview.h"

#define INFOGEN_STYLE_HTML		0
#define INFOGEN_STYLE_XML		1
#define INFOGEN_STYLE_TEXT		2
#define INFOGEN_STYLE_TOOLTIPS	3

class CInfoGen  
{

// Construction/Destruction
public:
	CInfoGen();
	virtual ~CInfoGen();

// Attributes
public:
	int m_nStyle;

private:
	PVOID m_addressLimit;

// Operations
public:

	BOOL GetSysInfoCode(CString& strInfoCode);

	BOOL GetInfoCode(PLOG_DATA logData, CString& strInfoCode);

	VOID AddBufferCode(PLOG_DATA logData, CString& strInfoCode);
	
	BOOL GetUSBTreeInfoCode(PCHAR headerStr,
							PUSBDEVICEINFO usbDeviceInfo,
							CString& strInfoCode);

	BOOL GetDriverTreeInfoCode(PCHAR headerStr, 
							   PUSBDEVICEINFO usbDeviceInfo, 
							   CString& strInfoCode);

	VOID GenerateHeaderCode(CString &strInfoCode, CString strHeader);

	VOID GetDeviceSerialNumber(PUSBDEVICEINFO usbDeviceInfo, CString &strSerial);

// Operations
private:
	VOID GetHeaderString(PLOG_DATA logData, CString& strHeader);
	
	VOID GenerateIrpTableCode(PLOG_DATA logData, CString& strInfoCode);

	VOID GenerateEndpointAddress(UCHAR endPointAddress, CString& strInfoCode);
	
	VOID GenerateGeneralInfoCode(PLOG_DATA logData, CString& strInfoCode);
	
	VOID GenerateUrbTableCode(PLOG_DATA logData, CString& strInfoCode);
	
	BOOL GenerateInternalUsbIoctlCode(PLOG_DATA logData, CString& strInfoCode);
	
	BOOL GenerateUsermodeUsbIoctlCode(PLOG_DATA logData, CString& strInfoCode);

	VOID GenerateSpaceCode(CString& strInfoCode);

	VOID GenerateTableProlog(CString& strInfoCode, 
						     CString column1Label,
							 CString column2Label);
	
	VOID GenerateTableEntry(CString& strInfoCode, 
							CString column1Label,
							CString column2Label);
	
	VOID GenerateTableEntry(CString& strInfoCode, 
							CString column1Label,
							ULONG_PTR column2Value);

	VOID GenerateTableSeperator(CString& strInfoCode, CString sepLabel);
	
	VOID GenerateTableSeperatorEpilog(CString& strInfoCode);

	VOID GenerateTableEpilog(CString& strInfoCode);

	VOID Generate_SelectInterface(PLOG_DATA logData, CString& strInfoCode);
	
	VOID Generate_InterfaceInformation(PUSBD_INTERFACE_INFORMATION interfaceInfo,
									   CString& strInfoCode);
	
	VOID Generate_PipeInformation(PUSBD_PIPE_INFORMATION pipeInfo, 
								  CString& strInfoCode);
	
	VOID Generate_SelectConfiguration(PLOG_DATA logData, CString& strInfoCode);

	VOID Generate_ConfigurationDescriptor(PUSB_CONFIGURATION_DESCRIPTOR usbConfigurationDescriptor, ULONG bufferLen, PSTRING_DESCRIPTOR_NODE stringDesc, CString& strInfoCode);

	VOID Generate_ControlTransfer(PLOG_DATA logData, CString& strInfoCode);

	VOID Generate_ControlTransferEx(PLOG_DATA logData, CString& strInfoCode);

	VOID Generate_PipeIoPolicy(PLOG_DATA logData, CString& strInfoCode);

	VOID Generate_BulkOrInterruptTransfer(PLOG_DATA logData, CString& strInfoCode);

	VOID Generate_IsochTransfer(PLOG_DATA logData, CString& strInfoCode);

	VOID Generate_ControlDescriptorRequest(PLOG_DATA logData, CString& strInfoCode);

	VOID Generate_DescriptorInfo(UCHAR descriptorType, PLOG_DATA logData, 
		CString &strInfoCode);

	VOID Generate_GetStatusRequest(PLOG_DATA logData, CString& strInfoCode);

	VOID Generate_ControlClassOrVendorRequest(PLOG_DATA logData, CString& strInfoCode);

	VOID Generate_SetupPacket(PLOG_DATA logData, PUCHAR requestType, PUCHAR request,
		PUSHORT value, PUSHORT index, PUSHORT length, CString& strInfoCode);

	VOID Generate_ControlGetInterfaceRequest(PLOG_DATA logData, CString& strInfoCode);

	VOID Generate_ControlGetConfigurationRequest(PLOG_DATA logData, CString& strInfoCode);

	VOID Generate_ControlGetOSFeatureDescRequest(PLOG_DATA logData, CString& strInfoCode);

	VOID Generate_DeviceDescriptor(PUSB_DEVICE_DESCRIPTOR usbDeviceDescriptor, PSTRING_DESCRIPTOR_NODE stringDesc, CString& strInfoCode);
	
	VOID Generate_GrandUnifiedDescriptor(PUSB_CONFIGURATION_DESCRIPTOR usbConfigurationDescriptor, ULONG bufferLen, PSTRING_DESCRIPTOR_NODE stringDesc, CString& strInfoCode);
	
	VOID Generate_StringDescriptor(PLOG_DATA logData, CString& strInfoCode);
	
	VOID Generate_InterfaceDescriptor(PUSB_INTERFACE_DESCRIPTOR usbInterfaceDescriptor, PSTRING_DESCRIPTOR_NODE stringDesc, CString& strInfoCode);
	
	VOID Generate_EndpointDescriptor(PUSB_ENDPOINT_DESCRIPTOR usbEndpointDescriptor, CString& strInfoCode);

	VOID Generate_DeviceQualifierDescriptor(PUSB_DEVICE_QUALIFIER_DESCRIPTOR usbDeviceQualifierDescriptor, CString& strInfoCode);

	VOID Generate_InterfaceAssociationDescriptor(
										  PUSB_INTERFACE_ASSOCIATION_DESCRIPTOR usbInterfaceAssociationDescriptor,
										  CString& strInfoCode);

	VOID Generate_DeviceDetailData(PUSBDEVICEINFO usbDeviceInfo, CString& strInfoCode);

	VOID Generate_HubInformation(PUSB_HUB_INFORMATION hubInfo, CString& strInfoCode);

	VOID Generate_NodeInformation(PUSB_NODE_INFORMATION usbNodeInfo, CString& strInfoCode);

	VOID Generate_NodeConnectionInformation(PUSB_NODE_CONNECTION_INFORMATION usbNodeConnInfo, ULONG usbNodeConnInfoSize, CString& strInfoCode);

	VOID Generate_NodeConnectionInformationEx(PUSB_NODE_CONNECTION_INFORMATION_EX usbNodeConnInfoEx, ULONG usbNodeConnInfoSize, PSTRING_DESCRIPTOR_NODE stringDesc, CString& strInfoCode);

	VOID Generate_DescriptorRequest(PLOG_DATA logData, PUSB_DESCRIPTOR_REQUEST usbDescriptorRequest, CString& strInfoCode);

	VOID Generate_HCDStatInfo1(PHCD_STAT_INFORMATION_1 hcdStatInfo1, CString& strInfoCode);

	VOID Generate_HCDStatInfo2(PHCD_STAT_INFORMATION_2 hcdStatInfo2, CString& strInfoCode);

	VOID Generate_HCDStatCounters(PHCD_STAT_COUNTERS hcdStatCounters, CString& strInfoCode);

	VOID Generate_HCDIsoStatCounters(PHCD_ISO_STAT_COUNTERS hcdIsoStatCounters, CString& strInfoCode);

	VOID Generate_UserRequest(PVOID usbRequest, CString& strInfoCode, ULONG nDataLen);

	VOID Generate_SuperspeedEndpointCompanionDescriptor(
		PUSB_SUPERSPEED_ENDPOINT_COMPANION_DESCRIPTOR usbSuperSpeedCompaniorDescriptor, UCHAR endpointType,
		CString& strInfoCode);
	
	VOID Generate_BOSDescriptor(PUSB_BOS_DESCRIPTOR usbBosDescriptor, CString& strInfoCode);

	VOID Generate_DeviceCapabilityDescriptor( 
		PUSB_DEVICE_CAPABILITY_DESCRIPTOR usbDeviceCapDescriptor, CString& strInfoCode);

	VOID Generate_USB20ExtensionDescriptor(PUSB20_EXTENSION_DESCRIPTOR usb20ExtensionDescriptor, 
		CString& strInfoCode);
	
	VOID Generate_SuperSpeedDevCapDescriptor(
		PSUPERSPEED_DEVICE_CAPABILITIES_DESCRIPTOR superSpeedUsbDevCapDescriptor, CString& strInfoCode);

	VOID Generate_ContainerIdDescriptor(PCONTAINER_ID_DESCRIPTOR containerIdDescriptor, CString& strInfoCode);

	VOID GetStringDescriptorText(PSTRING_DESCRIPTOR_NODE stringDesc, UCHAR index, CString& stringDescText);
};

#endif // !defined(AFX_INFOGEN_H__09CE62C4_23C6_4281_BAE7_8AAE9C430173__INCLUDED_)
