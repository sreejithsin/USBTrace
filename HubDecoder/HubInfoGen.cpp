/***************************************************************************
*
* Copyright (C) 2004-2011 SysNucleus
*
* NAME:
*	
*	HubInfoGen.cpp
*
* DESCRIPTION:
*
*	Implementation of the CHubInfoGen Class 
*
*	Decodes Hub class specific requests
*	
*
* HISTORY: 
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	June 23, 2007	-	1.0	-	Sreejith	-	Initial Version
*
*	Dec 29,	2011	-	1.1	-	Sreejith	-	Updated as per USB 3.0 specification
*
****************************************************************************/

#include "stdafx.h"
#include "HubDecoder.h"
#include "HubInfoGen.h"

#include "..\USBTrace\ntddk.h"
#include "..\USBTrace\wdm.h"
#include "..\utdrv\ioctl.h"
#include "..\USBTrace\inc\usbioctl.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

/*
DESCRIPTION:

  Creates and returns CHubInfoGen Instance

ARGUMENTS:

  None

RETURN:

  CHubInfoGen* , Points to created HubInfoGen instance
*/
HUBINFOGEN_API CHubInfoGen* CreateDecoderInstance()
{
	return new CHubInfoGen;
}


//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CHubInfoGen::CHubInfoGen()
{

}

CHubInfoGen::~CHubInfoGen()
{

}

void CHubInfoGen::Release()
{
	delete this;
}

/*
DESCRIPTION:

  Generate Info Code for Class Specific Data

ARGUMENTS:

  [IN] nStyle			- HTML/TEXT

  [IN] configDesc		- Points to configuration descriptor

  [IN] configDescLen	- Configuration descriptor length

  [OUT] pchInfoBuffer	- Points to Info buffer

  [OUT] pInfoBufferLen	- Points to Info buffer length

RETURN:

  void
*/
BOOL CHubInfoGen::GetDeviceClassDetails(int nStyle, 
										PUSB_CONFIGURATION_DESCRIPTOR configDesc, 
										ULONG configDescLen, 
										PCHAR pchInfoBuffer, 
										PUSHORT pInfoBufferLen)
{
	return FALSE;
}

/*
DESCRIPTION:

  Get request text from request code

ARGUMENTS:

  [IN] byRequestType		- bmRequestType of request

  [IN] byRequest			- bRequest of request

  [IN] wValue				- wValue of request

  [IN] wIndex				- wIndex of request

  [IN] pData				- Points to request data

  [IN] nDataLen				- Request data length

  [OUT] pchReqBuffer		- Request buffer

  [IN][OUT] pReqBufferLen	- Request buffer length	

RETURN:

  BOOL
*/
BOOL CHubInfoGen::GetRequestText(UCHAR byRequestType, UCHAR byRequest,
								 USHORT wValue, USHORT wIndex,
								 PUCHAR pData, ULONG nDataLen,
								 PCHAR pchReqBuffer, PUSHORT pReqBufferLen)
{
	CString strReqText;
	BOOL bRetVal = TRUE;

	switch(byRequest)
	{
	case GET_STATUS:
		{
			strReqText = _T("GetStatus");
			if(160 == byRequestType)
			{
				strReqText = _T("GetHubStatus");
			}
			else if(163 == byRequestType)
			{
				strReqText = _T("GetPortStatus");
			}
		}
		break;

	case CLEAR_FEATURE:
		{
			strReqText = _T("ClearFeature");
			if(32 == byRequestType)
			{
				strReqText = _T("ClearHubFeature");
			}
			else if(35 == byRequestType)
			{
				strReqText = _T("ClearPortFeature");
			}
		}
		break;

	case GET_STATE:
		strReqText = _T("GetState");
		break;

	case SET_FEATURE:
		{
			strReqText = _T("SetFeature");
			if(32 == byRequestType)
			{
				strReqText = _T("SetHubFeature");
			}
			else if(35 == byRequestType)
			{
				strReqText = _T("SetPortFeature");
			}
		}
		break;

	case GET_DESCRIPTOR:
		strReqText = _T("GetHubDescriptor");
		break;

	case SET_DESCRIPTOR:
		strReqText = _T("SetHubDescriptor");
		break;

	case CLEAR_TT_BUFFER:
		strReqText = _T("ClearTTBuffer");
		break;

	case RESET_TT:
		strReqText = _T("ResetTT");
		break;

	case GET_TT_STATE:
		strReqText = _T("GetTTState");
		break;

	case STOP_TT:
		strReqText = _T("StopTT");
		break;

	// USB 3.0 specification update

	case SET_HUB_DEPTH:
		strReqText = _T("SET_HUB_DEPTH");
		break;

	case GET_PORT_ERR_COUNT:
		strReqText = _T("GET_PORT_ERR_COUNT");
		break;

	default:
		bRetVal = FALSE;
		break;
	}

	if(bRetVal)
	{
		// Update Request buffer if sufficient space is available

		if(pchReqBuffer && (*pReqBufferLen > strReqText.GetLength()))
		{
			memcpy(pchReqBuffer, strReqText.GetBuffer(0), strReqText.GetLength()+1);
		}

		// Update Request buffer space requirement (+1 for NULL char)

		*pReqBufferLen = strReqText.GetLength() + 1;
	}

	return bRetVal;
}

/*
DESCRIPTION:

  Generate Info Code for Hub data

ARGUMENTS:

  [IN] nStyle		- HTML/TEXT

  [IN] byRequestType- bmRequestType of request

  [IN] byRequest	- bRequest of request

  [IN] wValue		- wValue of request

  [IN] wIndex		- wIndex of request

  [IN] in			- Incoming or not

  [IN] pData		- Points to request data

  [IN] nDataLen		- Request data length

  [OUT] pchInfoBuffer	- Points to Info buffer

  [OUT] pInfoBufferLen	- Points to Info buffer length

RETURN:

  void
*/
BOOL CHubInfoGen::GetInfoCode(int nStyle, UCHAR byRequestType, UCHAR byRequest, 
							  USHORT wValue, USHORT wIndex, BOOL in,
							  PUCHAR pData, ULONG nDataLen,
							  PCHAR pchInfoBuffer, PUSHORT pInfoBufferLen)
{
	BOOL bRetVal = TRUE;
	CString strInfoCode, strBuffer;
	BOOL isHub = FALSE;
	USHORT wStatus=0, wChange=0;

	do
	{
		m_infoGen.m_nStyle = nStyle;

		strInfoCode.Empty();

		switch(byRequest)
		{
		case GET_STATUS:
			{
				if(160 == byRequestType)
				{
					strBuffer = _T("GET_STATUS (HUB)");
					isHub = TRUE;
				}
				else if(163 == byRequestType)
				{
					strBuffer = _T("GET_STATUS (PORT)");
				}
				else
				{
					bRetVal = FALSE;
					break;
				}

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);

				if(!in || !pData || (nDataLen != 4))
				{
					break;
				}
				
				m_infoGen.GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));


				wStatus = *((PUSHORT)pData);
				wChange = *((PUSHORT)pData+1);

				if(isHub)
				{
					// Local power supply
					strBuffer = (wStatus & 0x1) ? _T("Lost (Inactive)") : _T("Good");
					m_infoGen.GenerateTableEntry(strInfoCode, _T("Local Power Source"),
						strBuffer);

					// Over-current
					strBuffer = (wStatus & 0x2) ? _T("Hub Over-current exists") : \
						_T("No over-current");
					m_infoGen.GenerateTableEntry(strInfoCode, _T("Over-current"),
						strBuffer);

					// Local power status change
					strBuffer = (wChange & 0x1) ? _T("Changed") : _T("No Change");
					m_infoGen.GenerateTableEntry(strInfoCode, _T("Local Power Status Change"),
						strBuffer);

					// Over-current
					strBuffer = (wChange & 0x2) ? _T("Changed") : \
						_T("No Change");
					m_infoGen.GenerateTableEntry(strInfoCode, _T("Over-current Change"),
						strBuffer);
				}
				else
				{
					// Port
					m_infoGen.GenerateTableEntry(strInfoCode, _T("Port"), wIndex);

					// Current Connect Status
					strBuffer = (wStatus & 0x1) ? _T("Device Present") : _T("No Device");
					m_infoGen.GenerateTableEntry(strInfoCode, _T("Connect Status"),
						strBuffer);

					// Port Enabled?
					strBuffer = (wStatus & 0x2) ? _T("Yes") : _T("No");
					m_infoGen.GenerateTableEntry(strInfoCode, _T("Port Enabled"),
						strBuffer);

					// Port Suspended?
					strBuffer = (wStatus & 0x4) ? _T("Yes (or Resuming)") : _T("No");
					m_infoGen.GenerateTableEntry(strInfoCode, _T("Port Suspended"),
						strBuffer);

					// Over-current
					strBuffer = (wStatus & 0x8) ? _T("Yes") : _T("No");
					m_infoGen.GenerateTableEntry(strInfoCode, _T("Over-current"),
						strBuffer);
					
					// Reset Signalling?
					strBuffer = (wStatus & 0x10) ? _T("Asserted") : _T("Not Asserted");
					m_infoGen.GenerateTableEntry(strInfoCode, _T("Reset signaling"),
						strBuffer);

					// Port Power
					strBuffer = (wStatus & 0x100) ? _T("ON") : _T("OFF");
					m_infoGen.GenerateTableEntry(strInfoCode, _T("Port Power"),
						strBuffer);

					// Low Speed Device Attached
					strBuffer = (wStatus & 0x200) ? _T("Yes") : _T("No/High-Speed/Full-Speed");
					m_infoGen.GenerateTableEntry(strInfoCode, _T("Low-Speed Device Attached"),
						strBuffer);

					// High Speed Device Attached
					strBuffer = (wStatus & 0x400) ? _T("Yes") : _T("No/Full-Speed");
					m_infoGen.GenerateTableEntry(strInfoCode, _T("High-Speed Device Attached"),
						strBuffer);

					// Port Test Mode
					strBuffer = (wStatus & 0x800) ? _T("Yes") : _T("No");
					m_infoGen.GenerateTableEntry(strInfoCode, _T("Port Test Mode"),
						strBuffer);

					// Port Indicator Control
					strBuffer = (wStatus & 0x1000) ? _T("Software controlled color") : _T("Default colors");
					m_infoGen.GenerateTableEntry(strInfoCode, _T("Port Indicator Control"),
						strBuffer);
				}

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case CLEAR_FEATURE:
			{
				if(32 == byRequestType)
				{
					strBuffer = _T("CLEAR_FEATURE (HUB)");
					isHub = TRUE;
				}
				else if(35 == byRequestType)
				{
					strBuffer = _T("CLEAR_FEATURE (PORT)");
				}

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				m_infoGen.GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));

				if(isHub)
				{
					// Feature Selector
					GetHubFeature(wValue, strBuffer);
					m_infoGen.GenerateTableEntry(strInfoCode, _T("Feature Selector"),
						strBuffer);
				}
				else
				{
					// Feature Selector
					GetPortFeature(wValue, strBuffer);
					m_infoGen.GenerateTableEntry(strInfoCode, _T("Feature Selector"),
						strBuffer);

					// Port
					m_infoGen.GenerateTableEntry(strInfoCode, _T("Port"),
						wIndex & 0xFF);

					// Selector
					m_infoGen.GenerateTableEntry(strInfoCode, _T("Selector"),
						(wIndex & 0xFF00) >> 8);
				}

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case GET_STATE:
			{
				m_infoGen.GenerateHeaderCode(strInfoCode, _T("GET_STATE"));
			}
			break;

		case SET_FEATURE:
			{
				if(32 == byRequestType)
				{
					strBuffer = _T("SET_FEATURE (HUB)");
				}
				else if(35 == byRequestType)
				{
					strBuffer = _T("SET_FEATURE (PORT)");
				}
				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				m_infoGen.GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));

				if(isHub)
				{
					// Feature Selector
					GetHubFeature(wValue, strBuffer);
					m_infoGen.GenerateTableEntry(strInfoCode, _T("Feature Selector"),
						strBuffer);
				}
				else
				{
					// Feature Selector
					GetPortFeature(wValue, strBuffer);
					m_infoGen.GenerateTableEntry(strInfoCode, _T("Feature Selector"),
						strBuffer);

					// Port
					m_infoGen.GenerateTableEntry(strInfoCode, _T("Port"),
						wIndex & 0xFF);

					// Selector
					m_infoGen.GenerateTableEntry(strInfoCode, _T("Selector"),
						(wIndex & 0xFF00) >> 8);
				}

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case GET_DESCRIPTOR:
			{
				m_infoGen.GenerateHeaderCode(strInfoCode, _T("GET_DESCRIPTOR"));
				m_infoGen.GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));

				// Descriptor Type
				m_infoGen.GenerateTableEntry(strInfoCode, _T("Descriptor Type"),
					HIBYTE(wValue));

				// Descriptor Index
				m_infoGen.GenerateTableEntry(strInfoCode, _T("Descriptor Index"),
					LOBYTE(wValue));

				if(in && pData && nDataLen >= sizeof(USB_HUB_DESCRIPTOR))
				{
					// Generate Hub descriptor
					GenerateHubDescriptor(strInfoCode, pData);
				}

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case SET_DESCRIPTOR:
				m_infoGen.GenerateHeaderCode(strInfoCode, _T("SET_DESCRIPTOR"));
				m_infoGen.GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));

				// Descriptor Type
				m_infoGen.GenerateTableEntry(strInfoCode, _T("Descriptor Type"),
					HIBYTE(wValue));

				// Descriptor Index
				m_infoGen.GenerateTableEntry(strInfoCode, _T("Descriptor Index"),
					LOBYTE(wValue));

				if(!in && pData && nDataLen >= sizeof(USB_HUB_DESCRIPTOR))
				{
					// Generate Hub descriptor
					GenerateHubDescriptor(strInfoCode, pData);
				}

				m_infoGen.GenerateTableEpilog(strInfoCode);
			break;

		case CLEAR_TT_BUFFER:
			{
				m_infoGen.GenerateHeaderCode(strInfoCode, _T("CLEAR_TT_BUFFER"));
				m_infoGen.GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));

				// Endpoint Number
				m_infoGen.GenerateTableEntry(strInfoCode, _T("Endpoint Number"),
					wValue & 0xF);

				// Device Address
				m_infoGen.GenerateTableEntry(strInfoCode, _T("Device Address"),
					(wValue & 0x7F0) >> 4);

				// Endpoint Type
				m_infoGen.GenerateTableEntry(strInfoCode, _T("Endpoint Type"),
					(wValue & 0x1800) >> 11);

				// Direction
				strBuffer = (wValue & 0x8000) ? _T("IN") : _T("OUT");
				m_infoGen.GenerateTableEntry(strInfoCode, _T("Direction"),
					strBuffer);

				// TT_port
				m_infoGen.GenerateTableEntry(strInfoCode, _T("TT_port"),
					wIndex);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case RESET_TT:
			{
				m_infoGen.GenerateHeaderCode(strInfoCode, _T("RESET_TT"));
				m_infoGen.GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));

				// TT_port
				m_infoGen.GenerateTableEntry(strInfoCode, _T("TT_port"),
					wIndex);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case GET_TT_STATE:
			{
				m_infoGen.GenerateHeaderCode(strInfoCode, _T("GET_TT_STATE"));
				m_infoGen.GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));

				// TT_Flags
				m_infoGen.GenerateTableEntry(strInfoCode, _T("TT_Flags"),
					wValue);

				// TT_port
				m_infoGen.GenerateTableEntry(strInfoCode, _T("TT_port"),
					wIndex);

				// TT State
				m_infoGen.GenerateTableEntry(strInfoCode, _T("TT State"),
					_T("See Data Buffer"));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case STOP_TT:
			{
				m_infoGen.GenerateHeaderCode(strInfoCode, _T("STOP_TT"));
				m_infoGen.GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));

				// TT_port
				m_infoGen.GenerateTableEntry(strInfoCode, _T("TT_port"),
					wIndex);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case SET_HUB_DEPTH:
			{
				m_infoGen.GenerateHeaderCode(strInfoCode, _T("SET_HUB_DEPTH"));
				m_infoGen.GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));

				// Hub Depth
				m_infoGen.GenerateTableEntry(strInfoCode, _T("Hub Depth"),
					wValue);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case GET_PORT_ERR_COUNT:
			{
				m_infoGen.GenerateHeaderCode(strInfoCode, _T("GET_PORT_ERR_COUNT"));
				m_infoGen.GenerateTableProlog(strInfoCode, _T("Parameter"), _T("Value"));

				// Port
				m_infoGen.GenerateTableEntry(strInfoCode, _T("Port"),
					wIndex);

				if(in && pData && (nDataLen >= 2))
				{
					// Link Error Count
					m_infoGen.GenerateTableEntry(strInfoCode, _T("Link Error Count"),
						*((USHORT *)pData));
				}

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		default:
			bRetVal = FALSE;
		}
	}
	while(FALSE);

	if(bRetVal)
	{
		// Update InfoCode buffer if sufficient space is available

		if(pchInfoBuffer && (*pInfoBufferLen > strInfoCode.GetLength()))
		{
			memcpy(pchInfoBuffer, strInfoCode.GetBuffer(0), strInfoCode.GetLength()+1);
		}

		// Update InfoCode space requirement (+1 for NULL char)

		*pInfoBufferLen = strInfoCode.GetLength() + 1;
	}

	return bRetVal;
}

/*
DESCRIPTION:

  Generate Hub Desc Table

ARGUMENTS:

  [IN] strInfoCode	- Add Table to this string code

  [OUT] pData		- Points to Hub Descriptor

RETURN:

  void
*/
void CHubInfoGen::GenerateHubDescriptor(CString& strInfoCode, PVOID pData)
{
	CString buffer;
	PUSB_HUB_DESCRIPTOR hubDescriptor = (PUSB_HUB_DESCRIPTOR)pData;

	do
	{
		m_infoGen.GenerateTableSeperator(strInfoCode, _T("Hub Descriptor"));

		m_infoGen.GenerateTableEntry(strInfoCode,
			_T("bDescriptorLength"),
			(ULONG)hubDescriptor->bDescriptorLength);

		m_infoGen.GenerateTableEntry(strInfoCode,
			_T("bDescriptorType"),
			(ULONG)hubDescriptor->bDescriptorType);

		m_infoGen.GenerateTableEntry(strInfoCode,
			_T("bNumberOfPorts"),
			(ULONG)hubDescriptor->bNumberOfPorts);

		m_infoGen.GenerateTableEntry(strInfoCode,
			_T("wHubCharacteristics"),
			(ULONG)hubDescriptor->wHubCharacteristics);

		// Hub Characteristics Explained
		{
			USHORT hubChar = hubDescriptor->wHubCharacteristics;

			switch (hubChar & 0x0003)
			{
			case 0x0000:
				buffer = _T("Ganged");
				break;
			case 0x0001:
				buffer = _T("Individual");
				break;
			case 0x0002:
			case 0x0003:
				buffer = _T("None");
				break;
			default:
				buffer = _T("-");
				break;
			}

			m_infoGen.GenerateTableEntry(strInfoCode,
				_T("Power switching"),
				buffer);

			switch (hubChar & 0x0004)
			{
			case 0x0000:
				buffer = _T("No");
				break;
			case 0x0004:
				buffer = _T("Yes");
				break;
			default:
				buffer = _T("-");
				break;
			}

			m_infoGen.GenerateTableEntry(strInfoCode,
				_T("Compound device"),
				buffer);

			switch (hubChar & 0x0018)
			{
			case 0x0000:
				buffer = _T("Global");
				break;
			case 0x0008:
				buffer = _T("Individual");
				break;
			case 0x0010:
			case 0x0018:
				buffer = _T("None (Bus Power Only)");
				break;
			default:
				buffer = _T("-");
				break;
			}

			m_infoGen.GenerateTableEntry(strInfoCode,
				_T("Over-current Protection"),
				buffer);
		}

		m_infoGen.GenerateTableEntry(strInfoCode,
			_T("bPowerOnToPowerGood"),
			(ULONG)hubDescriptor->bPowerOnToPowerGood);

		m_infoGen.GenerateTableEntry(strInfoCode,
			_T("bHubControlCurrent"),
			(ULONG)hubDescriptor->bHubControlCurrent);

		// USB 3.0 specification update

		if((12 == hubDescriptor->bDescriptorLength) &&
			(USB_30_HUB_DESCRIPTOR_TYPE == hubDescriptor->bDescriptorType))
		{
			// Super Speed Hub Descriptor

			m_infoGen.GenerateTableEntry(strInfoCode,
				_T("bHubHdrDecLat"),
				*((PUCHAR)((PUCHAR)hubDescriptor + 7)));

			m_infoGen.GenerateTableEntry(strInfoCode,
				_T("wHubDelay"),
				*((PUSHORT)((PUCHAR)hubDescriptor + 8)));

			m_infoGen.GenerateTableEntry(strInfoCode,
				_T("DeviceRemovable"),
				*((PUSHORT)((PUCHAR)hubDescriptor + 10)));
		}

		m_infoGen.GenerateTableSeperatorEpilog(strInfoCode);
	}
	while(FALSE);
}

/*
DESCRIPTION:

  Get Hub Feature string from value

ARGUMENTS:

  [IN] wValue		- wValue of request

  [OUT] strFeature	- Feature string

RETURN:

  void
*/
void CHubInfoGen::GetHubFeature(USHORT wValue, CString& strFeature)
{
	switch(wValue)
	{
	case C_HUB_LOCAL_POWER:
		strFeature = _T("C_HUB_LOCAL_POWER");
		break;

	case C_HUB_OVER_CURRENT:
		strFeature = _T("C_HUB_OVER_CURRENT");
		break;

	default:
		strFeature.Format("0x%X", wValue);
	}
}

/*
DESCRIPTION:

  Get Port Feature string from value

ARGUMENTS:

  [IN] wValue		- wValue of request

  [OUT] strFeature	- Feature string

RETURN:

  void
*/
void CHubInfoGen::GetPortFeature(USHORT wValue, CString& strFeature)
{
	switch(wValue)
	{
	case PORT_CONNECTION:
		strFeature = _T("PORT_CONNECTION");
		break;

	case PORT_ENABLE:
		strFeature = _T("PORT_ENABLE");
		break;

	case PORT_SUSPEND:
		strFeature = _T("PORT_SUSPEND");
		break;

	case PORT_OVER_CURRENT:
		strFeature = _T("PORT_OVER_CURRENT");
		break;

	case PORT_RESET:
		strFeature = _T("PORT_RESET");
		break;

	case PORT_LINK_STATE:
		strFeature = _T("PORT_LINK_STATE");
		break;

	case PORT_POWER:
		strFeature = _T("PORT_POWER");
		break;

	case PORT_LOW_SPEED:
		strFeature = _T("PORT_LOW_SPEED");
		break;

	case C_PORT_CONNECTION:
		strFeature = _T("C_PORT_CONNECTION");
		break;

	case C_PORT_ENABLE:
		strFeature = _T("C_PORT_ENABLE");
		break;

	case C_PORT_SUSPEND:
		strFeature = _T("C_PORT_SUSPEND");
		break;

	case C_PORT_OVER_CURRENT:
		strFeature = _T("C_PORT_OVER_CURRENT");
		break;

	case C_PORT_RESET:
		strFeature = _T("C_PORT_RESET");
		break;

	case PORT_TEST:
		strFeature = _T("PORT_TEST");
		break;

	case PORT_INDICATOR:
		strFeature = _T("PORT_INDICATOR");
		break;

	// USB 3.0 specification update

	case PORT_U1_TIMEOUT:
		strFeature = _T("PORT_U1_TIMEOUT");
		break;
	
	case PORT_U2_TIMEOUT:
		strFeature = _T("PORT_U2_TIMEOUT");
		break;
	
	case C_PORT_LINK_STATE:
		strFeature = _T("C_PORT_LINK_STATE");
		break;
	
	case C_PORT_CONFIG_ERROR:
		strFeature = _T("C_PORT_CONFIG_ERROR");
		break;
	
	case PORT_REMOTE_WAKE_MASK:
		strFeature = _T("PORT_REMOTE_WAKE_MASK");
		break;
	
	case BH_PORT_RESET:
		strFeature = _T("BH_PORT_RESET");
		break;
	
	case C_BH_PORT_RESET:
		strFeature = _T("C_BH_PORT_RESET");
		break;
	
	case FORCE_LINKPM_ACCEPT:
		strFeature = _T("FORCE_LINKPM_ACCEPT");
		break;

	default:
		strFeature.Format("0x%X", wValue);
	}
}