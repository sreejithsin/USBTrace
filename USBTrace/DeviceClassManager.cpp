/***************************************************************************
*
* Copyright (C) 2004-2012 SysNucleus
*
* NAME:
*	
*	DeviceClassManager.cpp
*
* DESCRIPTION:
*
*	Implementation of the CDeviceClassManager Class 
*	This class manages all device classes under decoding
*	
*
* HISTORY: 
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	May 20, 2007	-	2.0	-	Sreejith	-	Initial Version
*												(Build 31)
*												1.Added MSD decoder
*												2.Removed GetRequestText
*												(Build 32) (Sep 30)
*												1. Added Bluetooth
*	
*	Jan 05, 2008	-	2.0.2-	Sreejith	-	Added Video class decoder
*
*	March 28, 2008	-	2.1.0-	Sreejith	-	Added Vendor Specific decoder
*
*	April 21, 2008	-	2.1.0-	Sreejith	-	Added WUSB HWA decoder												
*
*	July 24, 2008	-	2.1.0-	Sreejith	-	Added Audio class decoder													
*
*	Nov 18, 2008	-	2.1.5-	Dhanya		-	Added GetDeviceClassDetails
*
*	Dec 08, 2008	-	2.2.6-	Dhanya		-	Added Printer Class decoder
*
*	Dec 09, 2008	-	2.2.6-	Sreejith	-	Vendor Specific decoder can
*												handle bulk,interrupt,isoch
*												transfers
*
*   Feb 03, 2008	-	2.2.7-	Dhanya /	-	1. Added CDC class decoder
*								Sreejith		2. Save config desc to device 
*												   class table
*
*	June 01, 2009	-	2.3.9-	Dhanya		-	Added Smart Card Class decoder
*
*	Sep 09, 2009	-	2.4.2-	Dhanya		-	Added Personal Healthcare Class 
*												Decoder
*
*	Jan 3, 2012	-	2.7	-	Sreejith		-	1. Added Test & Measurement Class Decoder
*												2. HID.OpenDevice now uses device serial number
*									
****************************************************************************/

#include "stdafx.h"
#include "USBTrace.h"
#include "DeviceClassManager.h"
#include "InfoGen.h"
#include "..\HIDDecoder\HIDInfoGen.h"
#include "..\MSDDecoder\MSDInfoGen.h"
#include "..\WCDecoder\WCInfoGen.h"
#include "..\SICDecoder\SICInfoGen.h"
#include "..\VidDecoder\VidInfoGen.h"
#include "..\AudDecoder\AudInfoGen.h"
#include "..\PrinterDecoder\PrinterInfoGen.h"
#include "..\CDCDecoder\CDCInfoGen.h"
#include "..\CCIDDecoder\CCIDInfoGen.h"
#include "..\PHDCDecoder\PHDCInfoGen.h"
#include "..\TMCDecoder\TMCInfoGen.h"
#include "wdm.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

// Class codes currently decoded by CDeviceClassManager
// !Note: Add newly added class decoder's value here

UCHAR g_decodedClassCodes[DEVICE_CLASS_COUNT] = {USB_CLASS_HID, USB_CLASS_HUB, \
	USB_CLASS_MSD, USB_CLASS_WC, USB_CLASS_IMG, USB_CLASS_VIDEO, USB_CLASS_VENDOR, \
	USB_CLASS_AUDIO, USB_CLASS_PRINTER, USB_CLASS_CDC, USB_CLASS_CCID, USB_CLASS_PHDC, USB_CLASS_TMC};

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CDeviceClassManager::CDeviceClassManager(): \
m_nDeviceCount(0), m_hInstHidDll(NULL), m_hInstHubDll(NULL),
m_hInstMsdDll(NULL), m_hInstVendorDll(NULL), m_hInstPrinterDll(NULL),
m_hInstCdcDll(NULL), m_hInstCcidDll(NULL), m_hInstPhdcDll(NULL), m_hInstTMCDll(NULL)
{
	LoadClassDecoders();
}

CDeviceClassManager::~CDeviceClassManager()
{
	DeinitClassDecoders();

	UnloadClassDecoders();
}

void CDeviceClassManager::LoadClassDecoders()
{
	m_hInstHidDll = LoadLibrary(IDS_HID_DECODER_DLL);

	m_hInstHubDll = LoadLibrary(IDS_HUB_DECODER_DLL);

	m_hInstMsdDll = LoadLibrary(IDS_MSD_DECODER_DLL);

	m_hInstWcDll = LoadLibrary(IDS_WC_DECODER_DLL);

	m_hInstSicDll = LoadLibrary(IDS_SIC_DECODER_DLL);

	m_hInstVidDll = LoadLibrary(IDS_VID_DECODER_DLL);

	m_hInstVendorDll = LoadLibrary(IDS_VS_DECODER_DLL);

	m_hInstAudDll = LoadLibrary(IDS_AUD_DECODER_DLL);

	m_hInstPrinterDll = LoadLibrary(IDS_PRINTER_DECODER_DLL);

	m_hInstCdcDll = LoadLibrary(IDS_CDC_DECODER_DLL);

	m_hInstCcidDll = LoadLibrary(IDS_CCID_DECODER_DLL);

	m_hInstPhdcDll	= LoadLibrary(IDS_PHDC_DECODER_DLL);

	m_hInstTMCDll = LoadLibrary(IDS_TMC_DECODER_DLL);
}

void CDeviceClassManager::UnloadClassDecoders()
{
	if(m_hInstHidDll)
	{
		FreeLibrary(m_hInstHidDll);
	}

	if(m_hInstHubDll)
	{
		FreeLibrary(m_hInstHubDll);
	}

	if(m_hInstMsdDll)
	{
		FreeLibrary(m_hInstMsdDll);
	}

	if(m_hInstWcDll)
	{
		FreeLibrary(m_hInstWcDll);
	}

	if(m_hInstSicDll)
	{
		FreeLibrary(m_hInstSicDll);
	}

	if(m_hInstVidDll)
	{
		FreeLibrary(m_hInstVidDll);
	}

	if(m_hInstVendorDll)
	{
		FreeLibrary(m_hInstVendorDll);
	}

	if(m_hInstAudDll)
	{
		FreeLibrary(m_hInstAudDll);
	}

	if(m_hInstPrinterDll)
	{
		FreeLibrary(m_hInstPrinterDll);
	}

	if(m_hInstCdcDll)
	{
		FreeLibrary(m_hInstCdcDll);
	}

	if(m_hInstCcidDll)
	{
		FreeLibrary(m_hInstCcidDll);
	}

	if(m_hInstPhdcDll)
	{
		FreeLibrary(m_hInstPhdcDll);
	}

	if(m_hInstTMCDll)
	{
		FreeLibrary(m_hInstTMCDll);
	}
}

/*
DESCRIPTION:

  Get device class information (interface/device, deviceClass)

ARGUMENTS:

  [IN] deviceDesc			- Points to device descriptor

  [IN] configDesc			- Points to configuration descriptor

  [IN] configDescLen		- Configuration descriptor length

  [IN][OUT] devClassInfo	- Points to DEVCLASS_INFO

RETURN:

  BOOL
*/
BOOL CDeviceClassManager::GetDeviceClassInfo(PUSB_DEVICE_DESCRIPTOR deviceDesc,
											 PUSB_CONFIGURATION_DESCRIPTOR configDesc, 
											 ULONG configDescLen,
											 PDEVCLASS_INFO devClassInfo)
{
	BOOL bRetVal = FALSE;
	ULONG_PTR logDataEndAddr = NULL;
	PUSB_COMMON_DESCRIPTOR commonDesc = NULL;
	int i = 0;

	do
	{
		// Check params

		if(NULL == devClassInfo)
		{
			break;
		}

		// Reset device class info

		memset(devClassInfo, 0, sizeof(DEVCLASS_INFO));

		// Check if DeviceClass code is present
		// in the device descriptor

		if(deviceDesc && deviceDesc->bDeviceClass)
		{
			// Code modified on April 20, 2008 in V2.1.0 (Build 43)
			// If device class is not supported (class decoder not present)
			// continue searching the interface list

			devClassInfo->deviceClass = deviceDesc->bDeviceClass;
			devClassInfo->protocol = deviceDesc->bDeviceProtocol;
			devClassInfo->subClass = deviceDesc->bDeviceSubClass;

			if(IsDeviceClassDecoderPresent(devClassInfo))
			{
				bRetVal = TRUE;
				break;
			}
			else
			{
				memset(devClassInfo, 0, sizeof(DEVCLASS_INFO));
			}
		}

		if(!configDesc || (0 == configDescLen))
		{
			break;
		}

		// Get device class info from the configuration descriptor

		commonDesc = (PUSB_COMMON_DESCRIPTOR)configDesc;
	
		logDataEndAddr = (ULONG_PTR)commonDesc + configDescLen;

		// Iterate through the interface descriptors 

		while(
			(((ULONG_PTR)commonDesc + sizeof(USB_COMMON_DESCRIPTOR)) < logDataEndAddr) &&
			(((ULONG_PTR)commonDesc + commonDesc->bLength) <= logDataEndAddr)
			)
		{
			switch(commonDesc->bDescriptorType)
			{

			case USB_INTERFACE_DESCRIPTOR_TYPE:
				{
					PUSB_INTERFACE_DESCRIPTOR interfaceDesc = \
						(PUSB_INTERFACE_DESCRIPTOR)commonDesc;

					// Code modified on April 20, 2008 in V2.1.0 (Build 43)
					// If device class is not supported (class decoder not present)
					// continue searching the interface list

					// Save device class 

					devClassInfo->deviceClass = interfaceDesc->bInterfaceClass;
					devClassInfo->protocol = interfaceDesc->bInterfaceProtocol;
					devClassInfo->subClass = interfaceDesc->bInterfaceSubClass;

					if(IsDeviceClassDecoderPresent(devClassInfo))
					{
						bRetVal = TRUE;
					}
					else
					{
						memset(devClassInfo, 0, sizeof(DEVCLASS_INFO));
					}
				}
				break;
			}

			if(commonDesc->bLength && (!bRetVal))
			{
				// Next Descriptor

				commonDesc = \
					(PUSB_COMMON_DESCRIPTOR)((ULONG_PTR)commonDesc + commonDesc->bLength);
			}
			else
			{
				// Break out
				break;
			}
		}		
	}
	while(FALSE);

	return bRetVal;
}

/*
DESCRIPTION:

  Add a new device for class decoding

ARGUMENTS:

  [IN] deviceObject		- Device object of the device

  [IN] lowerDevObj		- Lower device object of the device

  [IN] usbDeviceInfo	- Points to USBDEVICEINFO structure
						  correspoding to the device
RETURN:

  BOOL, TRUE if added successfuly
*/
BOOL CDeviceClassManager::AddDevice(ULONG_PTR deviceObject, ULONG_PTR lowerDevObj, 
									PUSBDEVICEINFO usbDeviceInfo)
{
	BOOL bRetVal = FALSE;
	PDEVCLASS_TABLE_NODE pDeviceClassNode;

	do
	{
		// Check params

		if(!deviceObject || !usbDeviceInfo || \
			(0 == usbDeviceInfo->devClassInfo.deviceClass))
		{
			break;
		}

		// Is the device already in the table

		if(IsDuplicatesPresent(deviceObject, lowerDevObj))
		{
			bRetVal = TRUE;
			break;
		}

		// Is there space in the table ?

		if(m_nDeviceCount >= MAX_DEVICECLASSES_PER_SESSION)
		{
			break;
		}

		// Check if corresponding device class
		// decoder is present

		bRetVal = IsDeviceClassDecoderPresent(&usbDeviceInfo->devClassInfo);

		if(!bRetVal)
		{
			break;
		}

		// Get the table node to be updated

		pDeviceClassNode = &m_devClassTable[m_nDeviceCount];

		// Fill

		pDeviceClassNode->deviceObject = deviceObject;
		pDeviceClassNode->lowerDeviceObject = lowerDevObj;
		
		memcpy(&pDeviceClassNode->devClassInfo,
			&usbDeviceInfo->devClassInfo,
			sizeof(DEVCLASS_INFO));

		// Added in V2.2.7, Build 57 on Feb 23, 2009
		// Save configuration descriptor in the device class table node

		pDeviceClassNode->configDesc = (PUSB_DESCRIPTOR_REQUEST)\
			malloc(sizeof(USB_DESCRIPTOR_REQUEST) + usbDeviceInfo->configDescLen);

		if(!pDeviceClassNode->configDesc)
		{
			bRetVal = FALSE;
			break;
		}

		memcpy(pDeviceClassNode->configDesc + 1,
			usbDeviceInfo->configDesc + 1,
			usbDeviceInfo->configDescLen);

		pDeviceClassNode->configDescLen = usbDeviceInfo->configDescLen;

		// Initialize class decoder

		bRetVal = InitClassDecoders(pDeviceClassNode, usbDeviceInfo);

		if(!bRetVal)
		{
			free(pDeviceClassNode->configDesc);
			break;
		}

		// Increment device count

		m_nDeviceCount++;
	}
	while(FALSE);

	return bRetVal;
}

/*
DESCRIPTION:

  Get device class table & length.
  Device class table is filled in the UTLOG header.

ARGUMENTS:

  [OUT] pTableLen - Points to table length

RETURN:

  PDEVCLASS_TABLE_NODE, Points to device class table
*/
PDEVCLASS_TABLE_NODE CDeviceClassManager::GetTableBuffer(PULONG pTableLen)
{
	*pTableLen = m_nDeviceCount;

	return m_devClassTable;
}

/*
DESCRIPTION:

  Load the provided device class table.
  Used for initialising DeviceClassManager during utlog file open.
  (Class table is stored in log file header)

ARGUMENTS:

  [IN] pDeviceClassTable -	Points to device class table

  [IN] tableLen			 -	Size of the table

RETURN:

  None
*/
BOOL CDeviceClassManager::LoadTable(PDEVCLASS_TABLE_NODE pDeviceClassTable, 
									ULONG tableLen)
{
	BOOL bRetVal = FALSE;	
	USBDEVICEINFO usbDeviceInfo;

	do
	{
		if(0 == tableLen)
		{
			break;
		}

		// Reset existing table
		
		Reset();

		// Initialize class decoders

		for(ULONG i=0; i < tableLen; i++)
		{
			if(pDeviceClassTable[i].devClassInfo.deviceClass)
			{
				memset(&usbDeviceInfo, 0, sizeof(USBDEVICEINFO));

				memcpy(&usbDeviceInfo.devClassInfo, 
					&pDeviceClassTable[i].devClassInfo,
					sizeof(DEVCLASS_INFO));

				usbDeviceInfo.configDesc = pDeviceClassTable[i].configDesc;
				usbDeviceInfo.configDescLen = pDeviceClassTable[i].configDescLen;

				InitClassDecoders(&pDeviceClassTable[i], &usbDeviceInfo);
			}
			else
			{
				pDeviceClassTable[i].pClassDecoder = NULL;
			}
		}

		// Load table

		memcpy(m_devClassTable, pDeviceClassTable, 
			tableLen * sizeof(DEVCLASS_TABLE_NODE));

		m_nDeviceCount = tableLen;
		bRetVal = TRUE;
	}
	while(FALSE);

	return bRetVal;
}

/*
DESCRIPTION:

  Retrieves the Device class name of a particular class.
  
ARGUMENTS:

  [IN] pDevClassInfo -	Points to PDEVCLASS_INFO

RETURN:

  String Name of the device class
*/
CString CDeviceClassManager::GetDeviceClassString(PDEVCLASS_INFO pDevClassInfo)
{
	CString strDeviceClass;

	strDeviceClass.Empty();
	
	switch(pDevClassInfo->deviceClass)
	{
	case USB_CLASS_HID:						
		strDeviceClass = IDS_CLASS_HID;				
		break;

	case USB_CLASS_HUB:
		strDeviceClass = IDS_CLASS_HUB;
		break;

	case USB_CLASS_MSD:	
		strDeviceClass = IDS_CLASS_MSD;	
		break;

	case USB_CLASS_WC:
		{
			// Bluetooth & Wireles USB HWA are currently 
			// supported among wireless controllers

			if((0x01 == pDevClassInfo->subClass) && \
				(0x01 == pDevClassInfo->protocol))
			{
				strDeviceClass = IDS_CLASS_BT;
			}
			else if((0x02 == pDevClassInfo->subClass) && \
					(0x01 == pDevClassInfo->protocol))
			{
				// Wireless USB Host Wire Adapter (HWA)
				strDeviceClass = IDS_CLASS_HWA;
			}
		}

		break;

	case USB_CLASS_IMG:
		strDeviceClass = IDS_CLASS_IMG;
		break;

	case USB_CLASS_VIDEO:
		strDeviceClass = IDS_CLASS_VIDEO;			
		break;

	case USB_CLASS_AUDIO:
		strDeviceClass = IDS_CLASS_AUDIO;
		break;

	case USB_CLASS_VENDOR:
		strDeviceClass = IDS_CLASS_VENDOR;
		break;

	case USB_CLASS_PRINTER:
		strDeviceClass = IDS_CLASS_PRINTER;
		break;

	case USB_CLASS_CDC:
		strDeviceClass = IDS_CLASS_CDC;
		break;		

	case USB_CLASS_CCID:
		strDeviceClass = IDS_CLASS_CCID;
		break;

	case USB_CLASS_PHDC:
		strDeviceClass = IDS_CLASS_PHDC;
		break;

	case USB_CLASS_TMC:
		{
			if(0x03 == pDevClassInfo->subClass)
			{
				strDeviceClass = IDS_CLASS_TMC;
			}
		}
		break;

	default:
		strDeviceClass.Empty();
		break;
	}

	return strDeviceClass;
}

/*
DESCRIPTION:

  Process GET_DEVICE_DESC, GET_CONFIG_DESC for
  newly arrived devices, & add device to table

ARGUMENTS:

  [IN] logData	-	Points to LOG_DATA

RETURN:

  None
*/
void CDeviceClassManager::ProcessRequest(PLOG_DATA logData)
{
	PURB urb = NULL;
	USHORT urbSize = 0;
	USBDEVICEINFO usbDeviceInfo;
	PVOID usbDescriptor = NULL;
	DEVCLASS_INFO devClassInfo = {0};

	do
	{
		memset(&usbDeviceInfo, 0, sizeof(USBDEVICEINFO));

		// Check params
		// 1. logData must not be NULL
		// 2. Must be URB
		// 3. Must be an IN request

		if(!logData || !logData->urbPresent || !logData->in)
		{
			break;
		}

		urb = (PURB)(&(logData->urbHeader));
		urbSize = logData->urbHeader.Length;
		usbDescriptor = (PVOID)((PUCHAR)&(logData->urbHeader) + urbSize);

		switch(logData->urbHeader.Function)
		{
			//
			// For adding newly arrived devices to
			// DeviceClassManager 
			//

		case URB_FUNCTION_GET_DESCRIPTOR_FROM_DEVICE:
		case URB_FUNCTION_GET_DESCRIPTOR_FROM_ENDPOINT:
		case URB_FUNCTION_GET_DESCRIPTOR_FROM_INTERFACE:
			{
				struct _URB_CONTROL_DESCRIPTOR_REQUEST *urbControlDescriptorRequest = \
					&(urb->UrbControlDescriptorRequest);

				if(USB_DEVICE_DESCRIPTOR_TYPE == \
					urbControlDescriptorRequest->DescriptorType)
				{
					// Case : Device Descriptor

					// Check data boundary
					if(((ULONG_PTR)logData + logData->logDataSize) < 
						((ULONG_PTR)usbDescriptor + sizeof(USB_DEVICE_DESCRIPTOR)))
					{
						break;
					}

					GetDeviceClassInfo((PUSB_DEVICE_DESCRIPTOR)usbDescriptor,
						NULL, 
						0, 
						&devClassInfo);
				}
				else if(USB_CONFIGURATION_DESCRIPTOR_TYPE == \
					urbControlDescriptorRequest->DescriptorType)
				{
					// Case : Configuration Descriptor

					// Check data boundary
					if(((ULONG_PTR)logData + logData->logDataSize) < 
						((ULONG_PTR)usbDescriptor + sizeof(USB_CONFIGURATION_DESCRIPTOR)))
					{
						break;
					}

					GetDeviceClassInfo(NULL, 
						(PUSB_CONFIGURATION_DESCRIPTOR)usbDescriptor,
						logData->bufferLen,
						&devClassInfo);

					usbDeviceInfo.configDesc = (PUSB_DESCRIPTOR_REQUEST)\
						malloc(sizeof(USB_DESCRIPTOR_REQUEST) + logData->bufferLen);

					if(usbDeviceInfo.configDesc)
					{
						memcpy((usbDeviceInfo.configDesc + 1), usbDescriptor, 
							logData->bufferLen);

						usbDeviceInfo.configDescLen = logData->bufferLen;
					}
				}
			}
			break;

			// GET_DESCRIPTOR (IN) usually comes as a 
			// control transfer or as a control_transfer_ex (Vista)

		case URB_FUNCTION_CONTROL_TRANSFER:
		case URB_FUNCTION_CONTROL_TRANSFER_EX:
			{
				struct _URB_CONTROL_TRANSFER *urbControlTransfer = NULL;
				struct _URB_CONTROL_TRANSFER_EX *urbControlTransferEx = NULL;
				PUCHAR request;
				PUSHORT value;
				UCHAR descType;

				if(URB_FUNCTION_CONTROL_TRANSFER == logData->urbHeader.Function)
				{
					urbControlTransfer = &(urb->UrbControlTransfer);

					request = &urbControlTransfer->SetupPacket[1];
					value = (PUSHORT)&urbControlTransfer->SetupPacket[2];
					descType = ((*value & 0xFF00) >> 8);
				}
				else
				{
					urbControlTransferEx = (struct _URB_CONTROL_TRANSFER_EX *)urb;

					request = &urbControlTransferEx->SetupPacket[1];
					value = (PUSHORT)&urbControlTransferEx->SetupPacket[2];
					descType = ((*value & 0xFF00) >> 8);
				}

				if(GET_DESCRIPTOR != *request)
				{
					break;
				}

				if(USB_DEVICE_DESCRIPTOR_TYPE== descType)
				{
					// Case : Device Descriptor

					// Check data boundary
					if(((ULONG_PTR)logData + logData->logDataSize) < 
						((ULONG_PTR)usbDescriptor + sizeof(USB_DEVICE_DESCRIPTOR)))
					{
						break;
					}

					GetDeviceClassInfo((PUSB_DEVICE_DESCRIPTOR)usbDescriptor,
						NULL, 
						0, 
						&devClassInfo);
				}
				else if(USB_CONFIGURATION_DESCRIPTOR_TYPE == descType)
				{
					// Case : Configuration Descriptor

					// Check data boundary
					if(((ULONG_PTR)logData + logData->logDataSize) < 
						((ULONG_PTR)usbDescriptor + sizeof(USB_CONFIGURATION_DESCRIPTOR)))
					{
						break;
					}

					GetDeviceClassInfo(NULL, 
						(PUSB_CONFIGURATION_DESCRIPTOR)usbDescriptor,
						logData->bufferLen,
						&devClassInfo);

					usbDeviceInfo.configDesc = (PUSB_DESCRIPTOR_REQUEST)\
						malloc(sizeof(USB_DESCRIPTOR_REQUEST) + logData->bufferLen);

					if(usbDeviceInfo.configDesc)
					{
						memcpy((usbDeviceInfo.configDesc + 1), usbDescriptor, 
							logData->bufferLen);

						usbDeviceInfo.configDescLen = logData->bufferLen;
					}
				}
			}
			break;
		}

		if(devClassInfo.deviceClass)
		{
			memcpy(&usbDeviceInfo.devClassInfo, &devClassInfo, sizeof(DEVCLASS_INFO));

			AddDevice(logData->deviceObject, 
				logData->lowerDeviceObject, 
				&usbDeviceInfo);
		}

	}while(FALSE);

	if(usbDeviceInfo.configDesc)
	{
		free(usbDeviceInfo.configDesc);
	}
}

/*
DESCRIPTION:

  Check for duplicates in the device table

ARGUMENTS:

  [IN] deviceObject	-	Device object address of the device

  [IN] lowerDevObj	-	Lower device object address of the devie

RETURN:

  BOOL, TRUE if duplicate found
*/
BOOL CDeviceClassManager::IsDuplicatesPresent(ULONG_PTR deviceObject, 
											  ULONG_PTR lowerDevObj)
{
	BOOL bRetVal = FALSE;
	PDEVCLASS_TABLE_NODE pDeviceClassNode;

	for(int i=0; i < m_nDeviceCount; i++)
	{
		pDeviceClassNode = &m_devClassTable[i];

		if((deviceObject == pDeviceClassNode->deviceObject) && \
			(lowerDevObj == pDeviceClassNode->lowerDeviceObject))
		{
			// Duplicate found
			bRetVal = TRUE;
		}
	}

	return bRetVal;
}

/*
DESCRIPTION:

  Initialize class decoder
  1. Create instance
  2. Store it
  3. Call any init specific routines

ARGUMENTS:

  [IN] pDeviceClassNode	-	Points to DEVCLASS_TABLE_NODE

  [IN] pUsbDeviceInfo	-	Points to USBDEVICEINFO

RETURN:

  BOOL, TRUE on success
*/
BOOL CDeviceClassManager::InitClassDecoders(PDEVCLASS_TABLE_NODE pDeviceClassNode,
										   PUSBDEVICEINFO pUsbDeviceInfo)
{
	BOOL bRetVal = TRUE;

	do
	{
		// Create class decoder instance

		pDeviceClassNode->pClassDecoder = CreateClassDecoderInstance(
			pUsbDeviceInfo->devClassInfo.deviceClass);

		if(!pDeviceClassNode->pClassDecoder)
		{
			bRetVal = FALSE;
			break;
		}

		// Call any class specific init methods

		switch(pUsbDeviceInfo->devClassInfo.deviceClass)
		{
		case USB_CLASS_HID:
			{
				CHIDInfoGen *pHidInfoGen = (CHIDInfoGen *)pDeviceClassNode->pClassDecoder;
				PUSB_DEVICE_DESCRIPTOR pUsbDeviceDesc;

				if(!pUsbDeviceInfo->connectionInfo)
				{
					break;
				}

				pUsbDeviceDesc = &pUsbDeviceInfo->connectionInfo->DeviceDescriptor;

				// Get device serial number string
				CString strSerial;
				CInfoGen infoGen;

				infoGen.GetDeviceSerialNumber(pUsbDeviceInfo, strSerial);

				// Open device
				//
				// Note: If OpenDevice fails, reports will
				// not be decoded. All other decoding 
				// functionalities will continue

				// Code updated in V2.7, Jan 2012 to include the
				// device serial number while opening the device

				if(!pHidInfoGen->OpenDevice(pUsbDeviceDesc->idVendor,
					pUsbDeviceDesc->idProduct, strSerial.GetBuffer()))
				{
					// Failed. Try without serial number.
					pHidInfoGen->OpenDevice(pUsbDeviceDesc->idVendor,
									pUsbDeviceDesc->idProduct, NULL);
				}
			}
			break;

		case USB_CLASS_MSD:
			{
				CMSDInfoGen *pMsdInfoGen = (CMSDInfoGen *)pDeviceClassNode->pClassDecoder;;

				pMsdInfoGen->Init(pUsbDeviceInfo->devClassInfo.subClass,
					pUsbDeviceInfo->devClassInfo.protocol);
			}
			break;

		case USB_CLASS_WC:
			{
				CWCInfoGen *pWcInfoGen = (CWCInfoGen *)pDeviceClassNode->pClassDecoder;

				pWcInfoGen->Init(pUsbDeviceInfo->devClassInfo.subClass,
					pUsbDeviceInfo->devClassInfo.protocol);
			}
			break;

		case USB_CLASS_IMG:
			{
				CSICInfoGen *pSicInfoGen = (CSICInfoGen *)pDeviceClassNode->pClassDecoder;

				pSicInfoGen->Init(pUsbDeviceInfo->devClassInfo.subClass,
					pUsbDeviceInfo->devClassInfo.protocol);
			}
			break;

		case USB_CLASS_VIDEO:
			{
				CVidInfoGen *pVidInfoGen = (CVidInfoGen *)pDeviceClassNode->pClassDecoder;

				pVidInfoGen->Init(
					(PUSB_CONFIGURATION_DESCRIPTOR)(pUsbDeviceInfo->configDesc + 1), 
					pUsbDeviceInfo->configDescLen,
					pUsbDeviceInfo->devClassInfo.subClass, 
					pUsbDeviceInfo->devClassInfo.protocol);
			}
			break;

		case USB_CLASS_AUDIO:
			{
				CAudInfoGen *pAudInfoGen = (CAudInfoGen *)pDeviceClassNode->pClassDecoder;

				pAudInfoGen->Init(
					(PUSB_CONFIGURATION_DESCRIPTOR)(pUsbDeviceInfo->configDesc + 1), 
					pUsbDeviceInfo->configDescLen,
					pUsbDeviceInfo->devClassInfo.subClass, 
					pUsbDeviceInfo->devClassInfo.protocol);
			}
			break;
			
		case USB_CLASS_CDC:
			{
				CCDCInfoGen *pCDCInfoGen = (CCDCInfoGen *)pDeviceClassNode->pClassDecoder;

				pCDCInfoGen->Init(
					(PUSB_CONFIGURATION_DESCRIPTOR)(pUsbDeviceInfo->configDesc + 1), 
					pUsbDeviceInfo->configDescLen,
					pUsbDeviceInfo->devClassInfo.subClass, 
					pUsbDeviceInfo->devClassInfo.protocol);
			}
			break;

		case USB_CLASS_CCID:
			{
				CCCIDInfoGen *pCCIDInfoGen = (CCCIDInfoGen *)pDeviceClassNode->pClassDecoder;

				pCCIDInfoGen->Init(
					(PUSB_CONFIGURATION_DESCRIPTOR)(pUsbDeviceInfo->configDesc + 1), 
					pUsbDeviceInfo->configDescLen,
					pUsbDeviceInfo->devClassInfo.subClass, 
					pUsbDeviceInfo->devClassInfo.protocol);
			}
			break;

		case USB_CLASS_TMC:
			{
				CTMCInfoGen *pTMCInfoGen = (CTMCInfoGen *)pDeviceClassNode->pClassDecoder;

				pTMCInfoGen->Init(
					(PUSB_CONFIGURATION_DESCRIPTOR)(pUsbDeviceInfo->configDesc + 1), 
					pUsbDeviceInfo->configDescLen,
					pUsbDeviceInfo->devClassInfo.subClass, 
					pUsbDeviceInfo->devClassInfo.protocol);
			}
			break;
		}

	}while(FALSE);

	return bRetVal;
}

/*
DESCRIPTION:

  De-Init class decoder

ARGUMENTS:

  None

RETURN:

  void
*/
void CDeviceClassManager::DeinitClassDecoders()
{
	PDEVCLASS_TABLE_NODE pDeviceClassNode;

	for(int i=0; i < m_nDeviceCount; i++)
	{
		// Get the table node to be updated

		pDeviceClassNode = &m_devClassTable[i];

		// Continue if deviceClass is invalid

		if(0 == pDeviceClassNode->devClassInfo.deviceClass)
		{
			continue;
		}

		if(pDeviceClassNode->configDesc)
		{
			free(pDeviceClassNode->configDesc);
			pDeviceClassNode->configDesc = NULL;
		}

		// Continue if ClassDecoder is not alive

		if(NULL == pDeviceClassNode->pClassDecoder)
		{
			continue;
		}

		// Deinit

		// Class-Specific
		switch(pDeviceClassNode->devClassInfo.deviceClass)
		{
		case USB_CLASS_HID:
			{
				CHIDInfoGen *pHidInfoGen = \
					(CHIDInfoGen *)pDeviceClassNode->pClassDecoder;

				pHidInfoGen->CloseDevice();
			}
			break;
		}

		// General
		pDeviceClassNode->pClassDecoder->Release();
		pDeviceClassNode->pClassDecoder = NULL;
	}
}

/*
DESCRIPTION:

  Creates and return instance of class decoder

ARGUMENTS:

  [IN] deviceClass	- Device Class

RETURN:

  CClassInfoGen*, Points to Class Decoder instance
*/
CClassInfoGen* CDeviceClassManager::CreateClassDecoderInstance(UCHAR deviceClass)
{
	CClassInfoGen *pClassDecoder = NULL;
	DECODERCREATOR CreateDecoderAddr = NULL;	
	HINSTANCE hDecoderDllInst = NULL;

	do
	{
		// Get corresponding ClassDecoder DLL instance

		switch(deviceClass)
		{
		case USB_CLASS_HID:
			hDecoderDllInst = m_hInstHidDll;
			break;

		case USB_CLASS_HUB:
			hDecoderDllInst = m_hInstHubDll;
			break;

		case USB_CLASS_MSD:
			hDecoderDllInst = m_hInstMsdDll;
			break;

		case USB_CLASS_WC:
			hDecoderDllInst = m_hInstWcDll;
			break;

		case USB_CLASS_IMG:
			hDecoderDllInst = m_hInstSicDll;
			break;

		case USB_CLASS_VIDEO:
			hDecoderDllInst = m_hInstVidDll;
			break;

		case USB_CLASS_VENDOR:
			hDecoderDllInst = m_hInstVendorDll;
			break;

		case USB_CLASS_AUDIO:
			hDecoderDllInst = m_hInstAudDll;
			break;

		case USB_CLASS_PRINTER:
			hDecoderDllInst = m_hInstPrinterDll;
			break;

		case USB_CLASS_CDC:
			hDecoderDllInst = m_hInstCdcDll;
			break;

		case USB_CLASS_CCID:
			hDecoderDllInst	= m_hInstCcidDll;
			break;
			
		case USB_CLASS_PHDC:
			hDecoderDllInst = m_hInstPhdcDll;
			break;

		case USB_CLASS_TMC:
			hDecoderDllInst = m_hInstTMCDll;
			break;
		}

		// Break if not found

		if(NULL == hDecoderDllInst)
		{
			break;
		}

		// Get CreateDecoderInstance function address

		CreateDecoderAddr = (DECODERCREATOR)
			GetProcAddress(hDecoderDllInst, "CreateDecoderInstance"); 

		// If the function address is valid, call the function &
		// Create instance of decoding class

		if(CreateDecoderAddr) 
		{
			// Create ClassDecoder (C<class>InfoGen) instance

			pClassDecoder = (CClassInfoGen*)(CreateDecoderAddr)(); 
		}
		
	}while(FALSE);

	return pClassDecoder;
}

/*
DESCRIPTION:

  Reset DeviceClassManager

ARGUMENTS:

  None

RETURN:

  void
*/
void CDeviceClassManager::Reset()
{
	DeinitClassDecoders();

	m_nDeviceCount = 0;
}

/*
DESCRIPTION:

  Checks if class decoder for given device's type is present

ARGUMENTS:

  [IN] usbDeviceInfo	- Points to USBDEVICEINFO structure
						  correspoding to the device
RETURN:

  BOOL, TRUE if present
*/
BOOL CDeviceClassManager::IsDeviceClassDecoderPresent(PDEVCLASS_INFO devClassInfo)
{
	BOOL bClassDecoderPresent = FALSE;
	UCHAR deviceClass = 0; 

	do
	{
		deviceClass = devClassInfo->deviceClass;

		if(0 == deviceClass)
		{
			// Device does not belong to 
			// a valid class
			break;
		}

		// Match deviceClass against all class decoders present

		for(int j=0; j < DEVICE_CLASS_COUNT; j++)
		{
			if(g_decodedClassCodes[j] == deviceClass)
			{
				// Code added on April 20, 2008 in V2.1.0 (Build 43)
				// Try initialising (check) the device class decoder instance

				CClassInfoGen *pClassDecoder = CreateClassDecoderInstance(deviceClass);
				
				if(!pClassDecoder)
				{
					break;
				}

				pClassDecoder->Release();

				// In case of Wireless Controllers class, make sure that
				// the device class is either Bluetooth or WUSB HWA

				if(USB_CLASS_WC == deviceClass)
				{
					if(((0x01 == devClassInfo->subClass) && \
						(0x01 == devClassInfo->protocol))
									||	\
						((0x02 == devClassInfo->subClass) && \
						(0x01 == devClassInfo->protocol)))
					{
						// Bluetooth or Wireless USB HWA
					}
					else
					{
						break;
					}
				}

				// In case of Test & Measurement class devices make sure that
				// the subclass code is correct

				if(USB_CLASS_TMC == deviceClass)
				{
					if(0x03 == devClassInfo->subClass)
					{
						// TMC class decoder
					}
					else
					{
						break;
					}
				}

				bClassDecoderPresent = TRUE;
				break;
			}
		}

	}while(FALSE);

	return bClassDecoderPresent;
}

/*
DESCRIPTION:

  Gets class specific info code  OR request text

  GET_REQUEST_TEXT : Request text (Eg: "ModeSense6") displayed in
					 Log list view's request column.

  GET_REQUEST_INFO_CODE : HTML code to be diplayed in Info View

ARGUMENTS:

  [IN] code				- GET_REQUEST_TEXT / GET_REQUEST_INFO_CODE

  [IN] style			- HTML/TEXT

  [IN] logData			- Point to LOG_DATA

  [OUT] strInfoCode		- Generated info code

  [OUT] strDeviceClass	- Device class name	

RETURN:

  BOOL, TRUE if present
*/
BOOL CDeviceClassManager::GetRequestInfo(UCHAR code, int style, PLOG_DATA logData, 
										 CString& strInfoCode, CString& strDeviceClass)
{
	BOOL bRetVal = FALSE;
	CClassInfoGen *pClassDecoder = NULL;
	PDEVCLASS_INFO pDevClassInfo = NULL;
	UCHAR request=0, requestType=0;
	USHORT value=0, index=0;
	PUCHAR buffer = NULL;
	ULONG bufferLen = 0;

	do
	{
		// Added on Nov 07, 2008 in V2.1.5, Build 52
		// Check if logData contains a valid Urb

		if(!logData || !logData->urbPresent)
		{
			break;
		}

		// Get class decoder for this device

		pClassDecoder = GetClassDecoderInstance(logData->deviceObject, 
			logData->lowerDeviceObject, &pDevClassInfo);			
				
		if(!pClassDecoder || !pDevClassInfo)
		{
			break;
		}

		// Get data

		buffer = (PUCHAR)((PUCHAR)&(logData->urbHeader) + logData->urbHeader.Length);
		bufferLen = logData->bufferLen;

		// Get control request details

		bRetVal = GetControlReqDetails(logData, requestType, request, value, index);

		// Class specific processing
		switch(pDevClassInfo->deviceClass)
		{
		case USB_CLASS_HID:
			{
				if(!bRetVal && \
					(logData->urbHeader.Function == URB_FUNCTION_BULK_OR_INTERRUPT_TRANSFER))
				{
					bRetVal = TRUE;
				}

				strDeviceClass = IDS_CLASS_HID;
				break;
			}
			break;

		case USB_CLASS_HUB:
			{
				strDeviceClass = IDS_CLASS_HUB;
			}
			break;

		case USB_CLASS_MSD:
			{
				if(!bRetVal && \
					(logData->urbHeader.Function == URB_FUNCTION_BULK_OR_INTERRUPT_TRANSFER))
				{
					bRetVal = TRUE;
				}

				strDeviceClass = IDS_CLASS_MSD;
			}
			break;

		case USB_CLASS_WC:
			{
				// Bluetooth & Wireles USB HWA are currently 
				// supported among wireless controllers

				if((0x01 == pDevClassInfo->subClass) && \
					(0x01 == pDevClassInfo->protocol))
				{
					// Bluetooth Controller

					bRetVal = TRUE;

					// Find request type based on endpoint address
					// Ref: Bluetooth Specification #HCI USB Transport Layer

					switch(logData->endPointAddresss)
					{
					case 0x0:
						request = PACKET_TYPE_HCI_CMD;
						break;

					case 0x81:
						request = PACKET_TYPE_HCI_EVENT;
						break;

					case 0x82:
					case 0x02:
						request = PACKET_TYPE_ACL_DATA;
						break;

					case 0x83:
					case 0x03:
						request = PACKET_TYPE_SCO_DATA;
						break;

					default:
						bRetVal = FALSE;
						break;
					}

					strDeviceClass = IDS_CLASS_BT;
				}
				else if((0x02 == pDevClassInfo->subClass) && \
						(0x01 == pDevClassInfo->protocol))
				{
					// Wireless USB Host Wire Adapter (HWA)

					bRetVal = TRUE;

					strDeviceClass = IDS_CLASS_HWA;
				}
				else
				{
					bRetVal = FALSE;
				}
			}
			break;

		case USB_CLASS_IMG:
			{
				if(!bRetVal && \
					(logData->urbHeader.Function == URB_FUNCTION_BULK_OR_INTERRUPT_TRANSFER))
				{
					bRetVal = TRUE;
				}

				strDeviceClass = IDS_CLASS_IMG;
			}
			break;

		case USB_CLASS_VIDEO:
			{
				if(!bRetVal && \
					((logData->urbHeader.Function == URB_FUNCTION_BULK_OR_INTERRUPT_TRANSFER) || \
					 (logData->urbHeader.Function == URB_FUNCTION_ISOCH_TRANSFER)))
				{
					bRetVal = TRUE;
				}

				strDeviceClass = IDS_CLASS_VIDEO;
			}
			break;

		case USB_CLASS_AUDIO:
			{
				strDeviceClass = IDS_CLASS_AUDIO;
			}
			break;

		case USB_CLASS_VENDOR:
			{
				// Added in V2.2.6, Build 55 on Dec 9, 2008
				// Vendor Class decoder must be able to decode
				// Bulk,Interrupt,Isoch transfers in addition to Control
				// transfers. requestType filed is used to identify whether
				// Bulk-Interrupt or Isoch. value field provides the
				// endpoint address
				{
					if(!bRetVal && \
						(logData->urbHeader.Function == URB_FUNCTION_BULK_OR_INTERRUPT_TRANSFER))
					{
						requestType = TRANSFER_TYPE_BULKORINTERRUPT;
						value = logData->endPointAddresss;
						bRetVal = TRUE;
					}

					if(!bRetVal && \
						(logData->urbHeader.Function == URB_FUNCTION_ISOCH_TRANSFER))
					{
						requestType = TRANSFER_TYPE_ISOCH;
						value = logData->endPointAddresss;
						bRetVal = TRUE;
					}
				}

				strDeviceClass = IDS_CLASS_VENDOR;
			}
			break;

		case USB_CLASS_PRINTER:
			{
				// TODO: Handle Bulk Endpoint Packets
				// Currently handles only Control Packets

				strDeviceClass = IDS_CLASS_PRINTER;
			}
			break;

		case USB_CLASS_CDC:
			{				
				if(!bRetVal && \
					(logData->urbHeader.Function == URB_FUNCTION_BULK_OR_INTERRUPT_TRANSFER)
					 )
				{
					requestType = TRANSFER_TYPE_BULKORINTERRUPT;
					value = logData->endPointAddresss;
					bRetVal = TRUE;
				}

				strDeviceClass = IDS_CLASS_CDC;
			}
			break;

		case USB_CLASS_CCID:
			{
				if(!bRetVal && \
					(logData->urbHeader.Function == URB_FUNCTION_BULK_OR_INTERRUPT_TRANSFER))
				{
					requestType = TRANSFER_TYPE_BULKORINTERRUPT;
					value = logData->endPointAddresss;
					bRetVal = TRUE;
				}

				strDeviceClass = IDS_CLASS_CCID;
			}
			break;

		case USB_CLASS_PHDC:
			{
				if(!bRetVal && \
					(logData->urbHeader.Function == URB_FUNCTION_BULK_OR_INTERRUPT_TRANSFER))
				{
					requestType = TRANSFER_TYPE_BULKORINTERRUPT;
					value = logData->endPointAddresss;
					bRetVal = TRUE;
				}

				strDeviceClass = IDS_CLASS_PHDC;
			}
			break;

		case USB_CLASS_TMC:
			{
				if(0x03 == pDevClassInfo->subClass)
				{
					if(!bRetVal && \
						(logData->urbHeader.Function == URB_FUNCTION_BULK_OR_INTERRUPT_TRANSFER))
					{
						requestType = TRANSFER_TYPE_BULKORINTERRUPT;
						value = logData->endPointAddresss;
						bRetVal = TRUE;
					}

					strDeviceClass = IDS_CLASS_TMC;
				}
				else
				{
					bRetVal = FALSE;
				}
			}
			break;

		default:
			bRetVal = FALSE;
			break;
		}

		if(!bRetVal)
		{
			break;
		}

		if(GET_REQUEST_INFO_CODE == code)
		{
			PCHAR infoCodeBuffer = NULL;
			USHORT infoCodeBufferLen = 0;

			// Get InfoCode buffer length

			bRetVal = pClassDecoder->GetInfoCode(style, requestType, request, value, index, 
				logData->in, buffer, bufferLen, NULL, &infoCodeBufferLen);

			if(!bRetVal || !infoCodeBufferLen)
			{
				bRetVal = FALSE;
				break;
			}

			// Allocate

			infoCodeBuffer = (PCHAR)malloc(infoCodeBufferLen);

			if(!infoCodeBuffer)
			{
				bRetVal = FALSE;
				break;
			}

			memset(infoCodeBuffer, 0, infoCodeBufferLen);

			// Get InfoCode

			bRetVal = pClassDecoder->GetInfoCode(style, requestType, request, value, index,
				logData->in, buffer, bufferLen, infoCodeBuffer, &infoCodeBufferLen);

			strInfoCode = infoCodeBuffer;

			// Free

			free(infoCodeBuffer);
		}
		else if(GET_REQUEST_TEXT == code)
		{
			CHAR reqText[MAX_PATH];
			USHORT reqTextLen = MAX_PATH;

			// Get control request text

			bRetVal = pClassDecoder->GetRequestText(requestType, request,
				value, index, buffer, bufferLen, reqText, &reqTextLen);

			if(bRetVal)
			{
				strInfoCode = reqText;
			}
		}
	}
	while(FALSE);

	return bRetVal;
}

/*
DESCRIPTION:

  Gets class specific Details (class specific descriptors,..)    

ARGUMENTS:

  [IN] style						- HTML/TEXT

  [IN] pUsbDeviceInfo				- Point to PUSBDEVICEINFO

  [OUT] strInfoCode					- Generated info code

  [OUT] strDeviceClass				- Device class name	

RETURN:

  BOOL, TRUE if present
*/
BOOL CDeviceClassManager::GetDeviceClassDetails(int style, 
												PUSBDEVICEINFO pUsbDeviceInfo, 
												CString& strInfoCode, 
												CString& strDeviceClass)
{
	BOOL bRetVal = FALSE;		
	PDEVCLASS_TABLE_NODE pDeviceClassTableNode = NULL;
	PCHAR infoCodeBuffer = NULL;
	USHORT infoCodeBufferLen = 0;

	do
	{
		if(!pUsbDeviceInfo)
		{
			break;
		}

		// Get class decoder instance for this device

		// Note:-
		// It is assumed that GetDeviceClassDetails method will
		// be called upon a CDeviceClassManager instance which is
		// locally defined (automatic, in stack); hence m_devClassTable
		// will be empty and will not contact any other device's information
		
		pDeviceClassTableNode = &m_devClassTable[0];

		if(!InitClassDecoders(pDeviceClassTableNode, pUsbDeviceInfo))
		{
			break;
		}

		if(!pDeviceClassTableNode->pClassDecoder)
		{
			break;
		}

		// Class specific processing

		strDeviceClass = GetDeviceClassString(&(pUsbDeviceInfo->devClassInfo));
		if(strDeviceClass.IsEmpty())
		{
			break;
		}

		// Get DeviceClass details buffer length

		bRetVal = pDeviceClassTableNode->pClassDecoder->GetDeviceClassDetails(style,
						(PUSB_CONFIGURATION_DESCRIPTOR)(pUsbDeviceInfo->configDesc+1), 
						pUsbDeviceInfo->configDescLen, NULL, &infoCodeBufferLen);

		if(!bRetVal || !infoCodeBufferLen)
		{
			bRetVal = FALSE;
			break;
		}

		infoCodeBuffer = (PCHAR)malloc(sizeof(CHAR)*infoCodeBufferLen);
		if(infoCodeBuffer == NULL)
		{
			break;
		}
		memset(infoCodeBuffer, 0, infoCodeBufferLen);
		
		// Get DeviceClass details buffer

		bRetVal = pDeviceClassTableNode->pClassDecoder->GetDeviceClassDetails(style, 
			(PUSB_CONFIGURATION_DESCRIPTOR)(pUsbDeviceInfo->configDesc+1), 
			pUsbDeviceInfo->configDescLen, infoCodeBuffer, &infoCodeBufferLen);

		if(!bRetVal || !infoCodeBufferLen)
		{
			bRetVal = FALSE;
			break;
		}

		strInfoCode = infoCodeBuffer;
				
	}while(FALSE);

	if(infoCodeBuffer)
	{
		free(infoCodeBuffer);		
		infoCodeBuffer = NULL;
	}

	if(pDeviceClassTableNode->pClassDecoder)
	{
		pDeviceClassTableNode->pClassDecoder->Release();
		pDeviceClassTableNode->pClassDecoder = NULL;
	}

	return bRetVal;
}

/*
DESCRIPTION:

  Gets class decoder for the given request

ARGUMENTS:

  [IN] logData		- Point to LOG_DATA

  [IN] requestType	- Request Type

  [OUT] request		- Request

  [OUT] value		- Value

  [OUT] index		- Index

RETURN:

  PVOID, Points to ClassDecoder
*/
BOOL CDeviceClassManager::GetControlReqDetails(PLOG_DATA logData, 
											   UCHAR& requestType, UCHAR& request, 
											   USHORT& value, USHORT& index)
{
	BOOL bRetVal = FALSE;
	PURB urb = NULL;

	do
	{
		urb = (PURB)(&logData->urbHeader);

		switch(logData->urbHeader.Function)
		{
		case URB_FUNCTION_CONTROL_TRANSFER:
		case URB_FUNCTION_CONTROL_TRANSFER_EX:
			{
				PUCHAR SetupPacket = NULL;

				if(logData->urbHeader.Function == URB_FUNCTION_CONTROL_TRANSFER)
				{
					struct _URB_CONTROL_TRANSFER *urbControlTransfer = \
						(struct _URB_CONTROL_TRANSFER *)(&urb->UrbControlTransfer);

					SetupPacket = &urbControlTransfer->SetupPacket[0];
				}
				else
				{
					struct _URB_CONTROL_TRANSFER_EX *urbControlTransferEx = \
						(struct _URB_CONTROL_TRANSFER_EX *)urb;

					SetupPacket = &urbControlTransferEx->SetupPacket[0];
				}

				UCHAR reqType = SetupPacket[0];

				// if(class specfict request)
				if(((reqType & 0x60) >> 5) == 1)
				{
					requestType = SetupPacket[0];
					request = SetupPacket[1];

					value = *((PUSHORT)(&SetupPacket[2]));
					index = *((PUSHORT)(&SetupPacket[4]));

					bRetVal = TRUE;
				}
			}
			break;

		case URB_FUNCTION_CLASS_DEVICE:
		case URB_FUNCTION_CLASS_INTERFACE:
		case URB_FUNCTION_CLASS_ENDPOINT:
		case URB_FUNCTION_CLASS_OTHER:
			{
				struct _URB_CONTROL_VENDOR_OR_CLASS_REQUEST \
					*urbControlClassOrVendorRequest = \
					&(urb->UrbControlVendorClassRequest);

				requestType = urbControlClassOrVendorRequest->RequestTypeReservedBits;
				request = urbControlClassOrVendorRequest->Request;
				value = urbControlClassOrVendorRequest->Value;
				index = urbControlClassOrVendorRequest->Index;

				bRetVal = TRUE;
			}
			break;
		}

	}while(FALSE);

	return bRetVal;
}

/*
DESCRIPTION:

  Gets class decoder instance for the given device

ARGUMENTS:

  [IN] deviceObject			- Point to DeviceObject

  [IN] lowerDeviceObject	- Points to lower DeviceObject	

  [OUT] pDevClassInfo		- Points to DEVCLASS_INFO

RETURN:

  CClassInfoGen*, Points to ClassDecoder
*/
CClassInfoGen* CDeviceClassManager::GetClassDecoderInstance(
												PDEVICE_OBJECT deviceObject,
												PDEVICE_OBJECT lowerDeviceObject,
												PDEVCLASS_INFO *pDevClassInfo)
{
	CClassInfoGen *pClassDecoder = NULL;
	PDEVCLASS_TABLE_NODE pDeviceClassNode;
	BOOL bDevObjFound = FALSE;

	do
	{
		if(deviceObject == NULL || lowerDeviceObject == NULL)
		{
			break;
		}

		// Search if the device exists in the
		// decoded device's table

		for(int i=0; i < m_nDeviceCount; i++)
		{
			pDeviceClassNode = &m_devClassTable[i];

			if((deviceObject == pDeviceClassNode->deviceObject) || \
				(deviceObject == pDeviceClassNode->lowerDeviceObject))
			{
				bDevObjFound = TRUE;
				break;
			}

			if((lowerDeviceObject == pDeviceClassNode->deviceObject) || \
				(lowerDeviceObject == pDeviceClassNode->lowerDeviceObject))
			{
				bDevObjFound = TRUE;
				break;
			}
		}

		if(bDevObjFound)
		{
			// Output

			*pDevClassInfo = &pDeviceClassNode->devClassInfo;
			pClassDecoder = pDeviceClassNode->pClassDecoder;
			break;
		}

	}while(FALSE);

	return pClassDecoder;
}