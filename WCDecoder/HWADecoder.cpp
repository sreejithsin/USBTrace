/***************************************************************************
*
* Copyright (C) 2004-2008 SysNucleus
*
* NAME:
*	
*	HWADecoder.cpp
*
* DESCRIPTION:
*
*	Implementation of the CHWADecoder Class 
*
*	Decodes Wireless USB Host Wire Adapter (HWA) class specific requests
*	
*
* HISTORY: 
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	April 11, 2008	-	2.0	-	Sreejith	-	Initial Version
*
****************************************************************************/

#include "stdafx.h"
#include "WCDecoder.h"
#include "HWADecoder.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CHWADecoder::CHWADecoder()
{

}

CHWADecoder::~CHWADecoder()
{

}

/*
DESCRIPTION:

  Set info generation style

ARGUMENTS:

  [IN] nStyle	- Generation Style (HTML, XML, TEXT etc)

RETURN:

  void
*/
void CHWADecoder::SetStyle(int nStyle)
{
	m_infoGen.m_nStyle = nStyle;
}

/*
DESCRIPTION:

  Generate HWA Request Text

ARGUMENTS:

  [IN] byRequestType	- bmRequestType of request

  [IN] byRequest		- Request Code

  [IN] wValue			- wValue of request

  [IN] wIndex			- wIndex of request

  [IN] pData			- Data (packet)

  [IN] nDataLen			- Data length

  [OUT] strReqText		- Request Text

RETURN:

  BOOL
*/
BOOL CHWADecoder::GetHWARequestText(UCHAR byRequestType, UCHAR byRequest, 
									USHORT wValue, USHORT wIndex,
									PUCHAR pData, ULONG nDataLen, CString& strReqText)
{
	BOOL bRetVal;

	if(0 == byRequest)
	{
		bRetVal = GetHWAGeneralRequestInfo(pData, nDataLen, strReqText, FALSE);
	}
	else
	{
		bRetVal = GetHWAClassRequestInfo(byRequestType, byRequest, wValue, wIndex,
			pData, nDataLen, strReqText, FALSE);
	}

	return bRetVal;
}

/*
DESCRIPTION:

  Generate HWA Request Info

ARGUMENTS:

  [IN] byRequestType	- bmRequestType of request

  [IN] byRequest		- Request Code

  [IN] wValue			- wValue of request

  [IN] wIndex			- wIndex of request

  [IN] pData			- Data (packet)

  [IN] nDataLen			- Data length

  [OUT] strInfoCode		- Request Info Code

RETURN:

  BOOL
*/
BOOL CHWADecoder::GetHWARequestInfo(UCHAR byRequestType, UCHAR byRequest, 
									USHORT wValue, USHORT wIndex, 
									PUCHAR pData, ULONG nDataLen, CString& strInfoCode)
{
	BOOL bRetVal;

	if(0 == byRequest)
	{
		bRetVal = GetHWAGeneralRequestInfo(pData, nDataLen, strInfoCode, TRUE);
	}
	else
	{
		bRetVal = GetHWAClassRequestInfo(byRequestType, byRequest, wValue, wIndex,
			pData, nDataLen, strInfoCode, TRUE);
	}

	return bRetVal;
}

/*
DESCRIPTION:

  Generate WUSB Wire Adapter Class Specific Request Info

ARGUMENTS:

  [IN] byRequestType	- bmRequestType of request

  [IN] byRequest		- Request Code

  [IN] wValue			- wValue of request

  [IN] wIndex			- wIndex of request

  [IN] pData			- Data (packet)

  [IN] nDataLen			- Data length

  [OUT] strReqInfo		- Request Info Code

  [IN] bGenFullInfo		- Generate complete info ? 
						  (Else generate only request text)

RETURN:

  BOOL
*/
BOOL CHWADecoder::GetHWAClassRequestInfo(UCHAR byRequestType, UCHAR byRequest,
										 USHORT wValue, USHORT wIndex, 
										 PUCHAR pData, ULONG nDataLen,
										 CString& strReqInfo, BOOL bGenFullInfo)
{
	CString strBuffer;
	BOOL bRetVal = TRUE;

	USHORT reqRecipient = byRequestType & 0x1F;

	switch(byRequest)
	{
	case GET_STATUS:
		{
			if(RCPT_DEVICE == reqRecipient)
			{
				if(!bGenFullInfo)
				{
					strReqInfo = _T("GetWireAdapterStatus");
					break;
				}

				m_infoGen.GenerateHeaderCode(strReqInfo, _T("GET_STATUS (WIRE ADAPTER)"));

				m_infoGen.GenerateTableProlog(strReqInfo, 
					_T("Parameter"), _T("Value"));

				// Interface Number
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("Interface Number"),
					LOBYTE(wIndex));

				// Wire Adapter Status
				if(nDataLen >= 4)
				{
					strBuffer.Format("0x%X", *((PULONG)(&pData[0])));

					if(pData[0] & 0x01)
					{
						strBuffer += _T(" (Controller enabled,");
					}
					else
					{
						strBuffer += _T(" (Controller disabled,");
					}

					if(pData[0] & 0x02)
					{
						strBuffer += _T("Reset:SET)");
					}
					else
					{
						strBuffer += _T("Reset:NOT SET)");
					}

					m_infoGen.GenerateTableEntry(strReqInfo,
						_T("Wire Adapter Status"),
						strBuffer);
				}

				m_infoGen.GenerateTableEpilog(strReqInfo);
			}
			else if(RCPT_RPIPE == reqRecipient)
			{
				if(!bGenFullInfo)
				{
					strReqInfo = _T("GetRPipeStatus");
					break;
				}

				m_infoGen.GenerateHeaderCode(strReqInfo, _T("GET_STATUS (RPIPE)"));

				m_infoGen.GenerateTableProlog(strReqInfo, 
					_T("Parameter"), _T("Value"));

				// RPipe Index
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("RPipe Index"),
					wIndex);

				// RPipe Status
				if(nDataLen >= 1)
				{
					strBuffer.Format("0x%X", pData[0]);

					if(pData[0] & 0x01)
					{
						strBuffer += _T(" (Idle,");
					}
					else
					{
						strBuffer += _T(" (Active,");
					}

					if(pData[0] & 0x02)
					{
						strBuffer += _T("Paused,");
					}
					else
					{
						strBuffer += _T("Not Paused,");
					}

					if(pData[0] & 0x04)
					{
						strBuffer += _T("Configured)");
					}
					else
					{
						strBuffer += _T("UnConfigured)");
					}

					m_infoGen.GenerateTableEntry(strReqInfo,
						_T("RPipe Status"),
						strBuffer);
				}

				m_infoGen.GenerateTableEpilog(strReqInfo);
			}
			else
			{
				bRetVal = FALSE;
			}
		}
		break;

	case CLEAR_FEATURE:
		{
			if(RCPT_DEVICE == reqRecipient)
			{
				if(!bGenFullInfo)
				{
					strReqInfo = _T("ClearWireAdapterFeature");
					break;
				}

				m_infoGen.GenerateHeaderCode(strReqInfo, _T("CLEAR_FEATURE (WIRE ADAPTER)"));

				m_infoGen.GenerateTableProlog(strReqInfo, 
					_T("Parameter"), _T("Value"));

				// Feature Selector
				if(wValue == WIRE_ADAPTER_ENABLE)
				{
					m_infoGen.GenerateTableEntry(strReqInfo,
						_T("Feature Selector"),
						"1 (WIRE_ADAPTER_ENABLE)");
				}
				else
				{
					m_infoGen.GenerateTableEntry(strReqInfo,
						_T("Feature Selector"),
						wValue);
				}

				// Interface Number
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("Interface Number"),
					LOBYTE(wIndex));

				m_infoGen.GenerateTableEpilog(strReqInfo);
			}
			else if(RCPT_RPIPE == reqRecipient)
			{
				if(!bGenFullInfo)
				{
					strReqInfo = _T("ClearRPipeFeature");
					break;
				}

				m_infoGen.GenerateHeaderCode(strReqInfo, _T("CLEAR_FEATURE (RPIPE)"));

				m_infoGen.GenerateTableProlog(strReqInfo, 
					_T("Parameter"), _T("Value"));

				// Feature Selector
				if(wValue == RPIPE_PAUSE)
				{
					m_infoGen.GenerateTableEntry(strReqInfo,
						_T("Feature Selector"),
						"1 (RPIPE_PAUSE)");
				}
				else
				{
					m_infoGen.GenerateTableEntry(strReqInfo,
						_T("Feature Selector"),
						wValue);
				}

				// RPipe Index
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("RPipe Index"),
					wIndex);

				m_infoGen.GenerateTableEpilog(strReqInfo);
			}
			else
			{
				bRetVal = FALSE;
			}
		}
		break;

	case SET_FEATURE:
		{
			if(RCPT_DEVICE == reqRecipient)
			{
				if(!bGenFullInfo)
				{
					strReqInfo = _T("SetWireAdapterFeature");
					break;
				}

				m_infoGen.GenerateHeaderCode(strReqInfo, _T("SET_FEATURE (WIRE ADAPTER)"));

				m_infoGen.GenerateTableProlog(strReqInfo, 
					_T("Parameter"), _T("Value"));

				// Feature Selector
				if(wValue == WIRE_ADAPTER_ENABLE)
				{
					m_infoGen.GenerateTableEntry(strReqInfo,
						_T("Feature Selector"),
						"1 (WIRE_ADAPTER_ENABLE)");
				}
				else if(wValue == WIRE_ADAPTER_RESET)
				{
					m_infoGen.GenerateTableEntry(strReqInfo,
						_T("Feature Selector"),
						"2 (WIRE_ADAPTER_RESET)");
				}
				else
				{
					m_infoGen.GenerateTableEntry(strReqInfo,
						_T("Feature Selector"),
						wValue);
				}

				// Interface Number
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("Interface Number"),
					LOBYTE(wIndex));

				m_infoGen.GenerateTableEpilog(strReqInfo);
			}
			else if(RCPT_RPIPE == reqRecipient)
			{
				if(!bGenFullInfo)
				{
					strReqInfo = _T("SetRPipeFeature");
					break;
				}

				m_infoGen.GenerateHeaderCode(strReqInfo, _T("SET_FEATURE (RPIPE)"));

				m_infoGen.GenerateTableProlog(strReqInfo, 
					_T("Parameter"), _T("Value"));

				// Feature Selector
				if(wValue == RPIPE_PAUSE)
				{
					m_infoGen.GenerateTableEntry(strReqInfo,
						_T("Feature Selector"),
						"1 (RPIPE_PAUSE)");
				}
				else
				{
					m_infoGen.GenerateTableEntry(strReqInfo,
						_T("Feature Selector"),
						wValue);
				}

				// RPipe Index
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("RPipe Index"),
					wIndex);

				m_infoGen.GenerateTableEpilog(strReqInfo);
			}
			else
			{
				bRetVal = FALSE;
			}
		}
		break;

	case GET_DESCRIPTOR:
		{
			if(RCPT_RPIPE == reqRecipient)
			{
				if(!bGenFullInfo)
				{
					strReqInfo = _T("GetRPipeDesc");
					break;
				}

				m_infoGen.GenerateHeaderCode(strReqInfo, _T("GET_DESCRIPTOR (RPIPE)"));

				m_infoGen.GenerateTableProlog(strReqInfo, 
					_T("Parameter"), _T("Value"));

				// RPipe Index
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("RPipe Index"),
					wIndex);

				// RPipe Descriptor 
				{
					strBuffer.Empty();

					bRetVal = GenerateRPipeDescriptor(pData, nDataLen, strBuffer);

					if(bRetVal)
					{
						m_infoGen.GenerateTableSeperator(strReqInfo,
							_T("RPipe Descriptor"));

						strReqInfo += strBuffer;

						m_infoGen.GenerateTableSeperatorEpilog(strReqInfo);
					}
				}

				m_infoGen.GenerateTableEpilog(strReqInfo);
			}
			else
			{
				bRetVal = FALSE;
			}
		}
		break;

	case SET_DESCRIPTOR:
		{
			if(RCPT_RPIPE == reqRecipient)
			{
				if(!bGenFullInfo)
				{
					strReqInfo = _T("SetRPipeDesc");
					break;
				}

				m_infoGen.GenerateHeaderCode(strReqInfo, _T("SET_DESCRIPTOR (RPIPE)"));

				m_infoGen.GenerateTableProlog(strReqInfo, 
					_T("Parameter"), _T("Value"));

				// RPipe Index
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("RPipe Index"),
					wIndex);

				// RPipe Descriptor 
				{
					strBuffer.Empty();

					bRetVal = GenerateRPipeDescriptor(pData, nDataLen, strBuffer);

					if(bRetVal)
					{
						m_infoGen.GenerateTableSeperator(strReqInfo,
							_T("RPipe Descriptor"));

						strReqInfo += strBuffer;

						m_infoGen.GenerateTableSeperatorEpilog(strReqInfo);
					}
				}

				m_infoGen.GenerateTableEpilog(strReqInfo);
			}
			else if(RCPT_INTERFACE == reqRecipient)
			{
				if(KEY_DESCRIPTOR == HIBYTE(wValue))
				{
					if(!bGenFullInfo)
					{
						strReqInfo = _T("SetKeyDescriptor");
						break;
					}

					m_infoGen.GenerateHeaderCode(strReqInfo, _T("SET_DESCRIPTOR (KEY)"));

					m_infoGen.GenerateTableProlog(strReqInfo, 
						_T("Parameter"), _T("Value"));

					// Key Index
					m_infoGen.GenerateTableEntry(strReqInfo,
						_T("Key Index"),
						LOBYTE(wValue));

					// Device Index
					m_infoGen.GenerateTableEntry(strReqInfo,
						_T("Device Index"),
						HIBYTE(wIndex));

					// Interface Number
					m_infoGen.GenerateTableEntry(strReqInfo,
						_T("Interface Number"),
						LOBYTE(wIndex));

					if(nDataLen)
					{
						// Key Descriptor
						m_infoGen.GenerateTableEntry(strReqInfo,
							_T("Key Descriptor"),
							_T("See Data"));
					}

					m_infoGen.GenerateTableEpilog(strReqInfo);
				}
				else
				{
					bRetVal = FALSE;
				}
			}
			else
			{
				bRetVal = FALSE;
			}
		}
		break;

	case ABORT_RPIPE:
		{
			if(!bGenFullInfo)
			{
				strReqInfo = _T("AbortRPipe");
				break;
			}

			m_infoGen.GenerateHeaderCode(strReqInfo, _T("ABORT_RPIPE"));

			m_infoGen.GenerateTableProlog(strReqInfo, 
				_T("Parameter"), _T("Value"));

			// RPipe Index
			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("RPipe Index"),
				wIndex);

			m_infoGen.GenerateTableEpilog(strReqInfo);
		}
		break;

	case RESET_RPIPE:
		{
			if(!bGenFullInfo)
			{
				strReqInfo = _T("ResetRPipe");
				break;
			}

			m_infoGen.GenerateHeaderCode(strReqInfo, _T("RESET_RPIPE"));

			m_infoGen.GenerateTableProlog(strReqInfo, 
				_T("Parameter"), _T("Value"));

			// RPipe Index
			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("RPipe Index"),
				wIndex);

			m_infoGen.GenerateTableEpilog(strReqInfo);
		}
		break;

	default:
		{
			// Generate WUSB HWA Specific Class Request Info

			bRetVal = Generate_HWASpecificInfo(byRequestType, byRequest, 
						wValue, wIndex, pData, nDataLen, strReqInfo, bGenFullInfo);
		}
		break;
	}

	return bRetVal;
}

/*
DESCRIPTION:

  Generate HWA Class Specific Request Info

ARGUMENTS:

  [IN] byRequestType	- bmRequestType of request

  [IN] byRequest		- Request Code

  [IN] wValue			- wValue of request

  [IN] wIndex			- wIndex of request

  [IN] pData			- Data (packet)

  [IN] nDataLen			- Data length

  [OUT] strReqInfo		- Request Info Code

  [IN] bGenFullInfo		- Generate complete info ? 
						  (Else generate only request text)

RETURN:

  BOOL
*/
BOOL CHWADecoder::Generate_HWASpecificInfo(UCHAR byRequestType, UCHAR byRequest,
										   USHORT wValue, USHORT wIndex, 
										   PUCHAR pData, ULONG nDataLen,
										   CString& strReqInfo, BOOL bGenFullInfo)
{
	BOOL bRetVal = TRUE;
	CString strBuffer;

	switch(byRequest)
	{
	case ADD_MMC_IE:
		{
			if(!bGenFullInfo)
			{
				strReqInfo = _T("AddMMCIE");
				break;
			}

			m_infoGen.GenerateHeaderCode(strReqInfo, _T("ADD_MMC_IE"));

			m_infoGen.GenerateTableProlog(strReqInfo, 
				_T("Parameter"), _T("Value"));

			// Interval
			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("Interval (ms)"),
				HIBYTE(wValue));

			// Repeat Count
			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("Repeat Count"),
				LOBYTE(wValue));

			// IE Handle
			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("IE Handle"),
				HIBYTE(wIndex));

			// Interface Number
			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("Interface Number"),
				LOBYTE(wIndex));

			m_infoGen.GenerateTableEpilog(strReqInfo);
		}
		break;

	case REMOVE_MMC_IE:
		{
			if(!bGenFullInfo)
			{
				strReqInfo = _T("RemMMCIE");
				break;
			}

			m_infoGen.GenerateHeaderCode(strReqInfo, _T("REMOVE_MMC_IE"));

			m_infoGen.GenerateTableProlog(strReqInfo, 
				_T("Parameter"), _T("Value"));

			// IE Handle
			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("IE Handle"),
				HIBYTE(wIndex));

			// Interface Number
			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("Interface Number"),
				LOBYTE(wIndex));

			m_infoGen.GenerateTableEpilog(strReqInfo);
		}
		break;

	case SET_ENCRYPTION:
		{
			if(!bGenFullInfo)
			{
				strReqInfo = _T("SetEncryption");
				break;
			}

			m_infoGen.GenerateHeaderCode(strReqInfo, _T("SET_ENCRYPTION"));

			m_infoGen.GenerateTableProlog(strReqInfo, 
				_T("Parameter"), _T("Value"));

			// Encryption Value
			{
				switch(wValue)
				{
				case 0:
					{
						strBuffer = _T("0 (UNSECURE)");
					}
					break;

				case 1:
					{
						strBuffer = _T("1 (WIRED)");
					}
					break;

				case 2:
					{
						strBuffer = _T("2 (CCM_1)");
					}
					break;

				case 3:
					{
						strBuffer = _T("3 (RSA_1)");
					}
					break;

				default:
					{
						strBuffer.Format("0x%X", wValue);
					}
					break;
				}

				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("Encryption Value"),
					strBuffer);
			}

			// Device Index
			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("Device Index"),
				HIBYTE(wIndex));

			// Interface Number
			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("Interface Number"),
				LOBYTE(wIndex));

			m_infoGen.GenerateTableEpilog(strReqInfo);
		}
		break;

	case SET_NUM_DNTS:
		{
			if(!bGenFullInfo)
			{
				strReqInfo = _T("SetNumDNTS");
				break;
			}

			m_infoGen.GenerateHeaderCode(strReqInfo, _T("SET_NUM_DNTS"));

			m_infoGen.GenerateTableProlog(strReqInfo, 
				_T("Parameter"), _T("Value"));

			// Interval
			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("Interval"),
				HIBYTE(wValue));

			// Number of DNTS Slots
			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("Number of DNTS Slots"),
				LOBYTE(wValue));

			// Interface Number
			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("Interface Number"),
				LOBYTE(wIndex));

			m_infoGen.GenerateTableEpilog(strReqInfo);
		}
		break;

	case SET_CLUSTER_ID:
		{
			if(!bGenFullInfo)
			{
				strReqInfo = _T("SetClusterID");
				break;
			}

			m_infoGen.GenerateHeaderCode(strReqInfo, _T("SET_CLUSTER_ID"));

			m_infoGen.GenerateTableProlog(strReqInfo, 
				_T("Parameter"), _T("Value"));

			// Cluster ID
			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("Cluster ID"),
				wValue);

			// Interface Number
			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("Interface Number"),
				LOBYTE(wIndex));

			m_infoGen.GenerateTableEpilog(strReqInfo);
		}
		break;

	case SET_DEVICE_INFO:
		{
			if(!bGenFullInfo)
			{
				strReqInfo = _T("SetDeviceInfo");
				break;
			}

			m_infoGen.GenerateHeaderCode(strReqInfo, _T("SET_DEVICE_INFO"));

			m_infoGen.GenerateTableProlog(strReqInfo, 
				_T("Parameter"), _T("Value"));

			// Device Index
			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("Device Index"),
				HIBYTE(wIndex));

			// Interface Number
			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("Interface Number"),
				LOBYTE(wIndex));

			if(nDataLen >= 36)
			{
				m_infoGen.GenerateTableSeperator(strReqInfo, _T("Device Information"));

				// bmDeviceAvailabilityInfo
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("bmDeviceAvailabilityInfo"),
					_T("See first 32 bytes of buffer"));

				// bDeviceAddress
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("bDeviceAddress"),
					pData[32]);

				// wPHYRates
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("wPHYRates"),
					*((PUSHORT)(&pData[33])));

				// bmDeviceAttribute
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("bmDeviceAttribute"),
					pData[35]);

				m_infoGen.GenerateTableSeperatorEpilog(strReqInfo);
			}

			m_infoGen.GenerateTableEpilog(strReqInfo);
		}
		break;

	case GET_TIME:
		{
			if(wValue == TIME_ADJ)
			{
				if(!bGenFullInfo)
				{
					strReqInfo = _T("GetBPSTAdj");
					break;
				}

				m_infoGen.GenerateHeaderCode(strReqInfo, _T("GET_TIME (TIME_ADJ)"));

				m_infoGen.GenerateTableProlog(strReqInfo, 
					_T("Parameter"), _T("Value"));

				// Interface Number
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("Interface Number"),
					LOBYTE(wIndex));

				if(nDataLen >= 1)
				{
					// Adjustment Value
					m_infoGen.GenerateTableEntry(strReqInfo,
						_T("Adjustment Value"),
						pData[0]);
				}

				m_infoGen.GenerateTableEpilog(strReqInfo);
			}
			else if(wValue == TIME_BPST)
			{
				if(!bGenFullInfo)
				{
					strReqInfo = _T("GetBPSTTime");
					break;
				}

				m_infoGen.GenerateHeaderCode(strReqInfo, _T("GET_TIME (TIME_BPST)"));

				m_infoGen.GenerateTableProlog(strReqInfo, 
					_T("Parameter"), _T("Value"));

				// Interface Number
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("Interface Number"),
					LOBYTE(wIndex));

				if(nDataLen >= 3)
				{
					// WUSB Channel Time
					m_infoGen.GenerateTableEntry(strReqInfo,
						_T("WUSB Channel Time"),
						pData[0] | (pData[1] << 8) | (pData[2] << 16));
				}

				m_infoGen.GenerateTableEpilog(strReqInfo);
			}
			else if(wValue == TIME_WUSB)
			{
				if(!bGenFullInfo)
				{
					strReqInfo = _T("GetWUSBTime");
					break;
				}

				m_infoGen.GenerateHeaderCode(strReqInfo, _T("GET_TIME (TIME_WUSB)"));

				m_infoGen.GenerateTableProlog(strReqInfo, 
					_T("Parameter"), _T("Value"));

				// Interface Number
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("Interface Number"),
					LOBYTE(wIndex));

				if(nDataLen >= 3)
				{
					// WUSB Channel Time
					m_infoGen.GenerateTableEntry(strReqInfo,
						_T("WUSB Channel Time"),
						pData[0] | (pData[1] << 8) | (pData[2] << 16));
				}

				m_infoGen.GenerateTableEpilog(strReqInfo);
			}
			else
			{
				bRetVal = FALSE;
			}
		}
		break;

	case SET_STREAM_IDX:
		{
			if(!bGenFullInfo)
			{
				strReqInfo = _T("SetStreamIDX");
				break;
			}

			m_infoGen.GenerateHeaderCode(strReqInfo, _T("SET_STREAM_INDEX"));

			m_infoGen.GenerateTableProlog(strReqInfo, 
				_T("Parameter"), _T("Value"));

			// Stream Index
			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("Stream Index"),
				wValue);

			// Interface Number
			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("Interface Number"),
				LOBYTE(wIndex));

			m_infoGen.GenerateTableEpilog(strReqInfo);
		}
		break;

	case SET_WUSB_MAS:
		{
			if(!bGenFullInfo)
			{
				strReqInfo = _T("SetWUSBMAS");
				break;
			}

			m_infoGen.GenerateHeaderCode(strReqInfo, _T("SET_WUSB_MAS"));

			m_infoGen.GenerateTableProlog(strReqInfo, 
				_T("Parameter"), _T("Value"));

			// Interface Number
			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("Interface Number"),
				LOBYTE(wIndex));

			m_infoGen.GenerateTableEpilog(strReqInfo);
		}
		break;

	case WUSB_CH_STOP:
		{
			if(!bGenFullInfo)
			{
				strReqInfo = _T("WUSBChannelStop");
				break;
			}

			m_infoGen.GenerateHeaderCode(strReqInfo, _T("WUSB_CHANNEL_STOP"));

			m_infoGen.GenerateTableProlog(strReqInfo, 
				_T("Parameter"), _T("Value"));

			// WUSB Channel Time Offset
			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("Channel Time Offset"),
				wValue);

			// Interface Number
			m_infoGen.GenerateTableEntry(strReqInfo,
				_T("Interface Number"),
				LOBYTE(wIndex));

			m_infoGen.GenerateTableEpilog(strReqInfo);
		}
		break;

	default:
		bRetVal = FALSE;
		break;
	}

	return bRetVal;
}

/*
DESCRIPTION:

  Generate RPIPE Descriptor Info

ARGUMENTS:

  [IN] pData			- Data (packet)

  [IN] nDataLen			- Data length

  [OUT] strDescInfo		- Descriptor Info Code

RETURN:

  BOOL
*/
BOOL CHWADecoder::GenerateRPipeDescriptor(PUCHAR pData, ULONG nDataLen,
										  CString& strDescInfo)
{
	BOOL bRetVal = TRUE;
	CString strBuffer;

	do
	{
		if(nDataLen < RPIPE_DESC_LEN)
		{
			bRetVal = FALSE;
			break;
		}

		m_infoGen.GenerateTableEntry(strDescInfo, 
			_T("bLength"),
			pData[0]);

		m_infoGen.GenerateTableEntry(strDescInfo, 
			_T("bDescriptorType"),
			pData[1]);

		m_infoGen.GenerateTableEntry(strDescInfo, 
			_T("wRPipeIndex"),
			*((PUSHORT)(&pData[2])));

		m_infoGen.GenerateTableEntry(strDescInfo, 
			_T("wRequests"),
			*((PUSHORT)(&pData[4])));

		m_infoGen.GenerateTableEntry(strDescInfo, 
			_T("wBlocks"),
			*((PUSHORT)(&pData[6])));

		m_infoGen.GenerateTableEntry(strDescInfo, 
			_T("wMaxPacketSize"),
			*((PUSHORT)(&pData[8])));

		m_infoGen.GenerateTableEntry(strDescInfo, 
			_T("bHSHubAddress"),
			pData[10]);

		m_infoGen.GenerateTableEntry(strDescInfo, 
			_T("bHSHubPort"),
			pData[11]);

		m_infoGen.GenerateTableEntry(strDescInfo, 
			_T("bSpeed"),
			pData[12]);

		m_infoGen.GenerateTableEntry(strDescInfo, 
			_T("bDeviceAddress"),
			pData[13]);

		m_infoGen.GenerateTableEntry(strDescInfo, 
			_T("bEndpointAddress"),
			pData[14]);

		m_infoGen.GenerateTableEntry(strDescInfo, 
			_T("bDataSequence"),
			pData[15]);

		m_infoGen.GenerateTableEntry(strDescInfo, 
			_T("dwCurrentWindow"),
			*((PULONG)(&pData[16])));

		m_infoGen.GenerateTableEntry(strDescInfo, 
			_T("bMaxDataSequence"),
			pData[20]);

		m_infoGen.GenerateTableEntry(strDescInfo, 
			_T("bInterval"),
			pData[21]);

		m_infoGen.GenerateTableEntry(strDescInfo, 
			_T("bOverTheAirInterval"),
			pData[22]);

		m_infoGen.GenerateTableEntry(strDescInfo, 
			_T("bmAttribute"),
			pData[23]);

		switch(pData[23] & 0x3)
		{
		case 0:
			strBuffer = _T("Control");
			break;

		case 1:
			strBuffer = _T("Isochronous");
			break;

		case 2:
			strBuffer = _T("Bulk");
			break;

		case 3:
			strBuffer = _T("Interrupt");
			break;
		}

		m_infoGen.GenerateTableEntry(strDescInfo,
			_T("Transfer Type"),
			strBuffer);

	}while(FALSE);

	return bRetVal;
}

/*
DESCRIPTION:

  Generate HWA Request Info (Notification Information, Transfer Requests..)

ARGUMENTS:

  [IN] pData			- Data (packet)

  [IN] nDataLen			- Data length

  [OUT] strReqInfo		- Request Info Code

  [IN] bGenFullInfo		- Generate complete info ? 
						  (Else generate only request text)
RETURN:

  BOOL
*/
BOOL CHWADecoder::GetHWAGeneralRequestInfo(PUCHAR pData, ULONG nDataLen,
										   CString& strReqInfo, BOOL bGenFullInfo)
{
	BOOL bRetVal = TRUE;
	CString strBuffer;
	unsigned int i;

	do
	{
		if(nDataLen < 2)
		{
			bRetVal = FALSE;
			break;
		}

		switch(pData[1])
		{
		case REQUEST_TYPE_CONTROL:
			{
				if(nDataLen < REQUEST_TYPE_CONTROL_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				if(!bGenFullInfo)
				{
					strReqInfo = _T("ControlTransfer");
					break;
				}

				m_infoGen.GenerateHeaderCode(strReqInfo, _T("Control Transfer Request"));

				m_infoGen.GenerateTableProlog(strReqInfo, 
					_T("Parameter"), _T("Value"));

				// bLength
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("bLength"),
					pData[0]);

				// bRequestType
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("bRequestType"),
					_T("0x80 (REQUEST_TYPE_CONTROL)"));

				// wRPipe
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("wRPipe"),
					*((PUSHORT)(&pData[2])));

				// dwTransferID
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("dwTransferID"),
					*((PULONG)(&pData[4])));

				// dwTransferLength
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("dwTransferLength"),
					*((PULONG)(&pData[8])));

				// bTransferSegment
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("bTransferSegment"),
					pData[12]);

				// bmAttribute
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("bmAttribute"),
					pData[13]);

				// baSetupData
				{
					CString strData;
					strBuffer.Empty();

					for(i=0; i < 8; i++)
					{
						strData.Format("0x%X ", pData[16 + i]);
						strBuffer += strData;
					}

					m_infoGen.GenerateTableEntry(strReqInfo,
						_T("baSetupData"),
						strBuffer);
				}

				m_infoGen.GenerateTableEpilog(strReqInfo);
			}
			break;

		case REQUEST_TYPE_BULK_OR_INTERRUPT:
			{
				if(nDataLen < REQUEST_TYPE_BULKORINT_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				if(!bGenFullInfo)
				{
					strReqInfo = _T("BulkorIntTransfer");
					break;
				}

				m_infoGen.GenerateHeaderCode(strReqInfo, _T("Bulk or Interrupt Transfer"));

				m_infoGen.GenerateTableProlog(strReqInfo, 
					_T("Parameter"), _T("Value"));

				// bLength
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("bLength"),
					pData[0]);

				// bRequestType
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("bRequestType"),
					_T("0x81 (REQUEST_TYPE_BULK_OR_INTERRUPT)"));

				// wRPipe
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("wRPipe"),
					*((PUSHORT)(&pData[2])));

				// dwTransferID
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("dwTransferID"),
					*((PULONG)(&pData[4])));

				// dwTransferLength
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("dwTransferLength"),
					*((PULONG)(&pData[8])));

				// bTransferSegment
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("bTransferSegment"),
					pData[12]);

				m_infoGen.GenerateTableEpilog(strReqInfo);
			}
			break;

		case NOTIFY_TYPE_TRANSFER:
			{
				if(nDataLen < NOTIFY_TYPE_TRANSFER_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				if(!bGenFullInfo)
				{
					strReqInfo = _T("TransferComplete");
					break;
				}

				m_infoGen.GenerateHeaderCode(strReqInfo, _T("Transfer Complete Notification"));

				m_infoGen.GenerateTableProlog(strReqInfo, 
					_T("Parameter"), _T("Value"));

				// bLength
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("bLength"),
					pData[0]);

				// bNotifyType
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("bNotifyType"),
					_T("0x93 (NOTIFY_TYPE_TRANSFER)"));

				// bEndpoint
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("bEndpoint"),
					pData[2]);

				m_infoGen.GenerateTableEpilog(strReqInfo);
			}
			break;

		case RESULT_TYPE_TRANSFER:
			{
				if(nDataLen < RESULT_TYPE_TRANSFER_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				if(!bGenFullInfo)
				{
					strReqInfo = _T("TransferResult");
					break;
				}

				m_infoGen.GenerateHeaderCode(strReqInfo, _T("Transfer Result"));

				m_infoGen.GenerateTableProlog(strReqInfo, 
					_T("Parameter"), _T("Value"));

				// bLength
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("bLength"),
					pData[0]);

				// bResultType
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("bResultType"),
					_T("0x83 (RESULT_TYPE_TRANSFER)"));

				// dwTransferID
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("dwTransferID"),
					*((PULONG)(&pData[2])));

				// dwTransferLength
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("dwTransferLength"),
					*((PULONG)(&pData[6])));

				// bTransferSegment
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("bTransferSegment"),
					pData[10]);

				// bTransferStatus
				{
					strBuffer.Format("0x%X ", pData[11]);

					if(pData[11] & 0x40)
					{
						strBuffer += _T(",Warning ");
					}

					if(pData[11] & 0x80)
					{
						strBuffer += _T(",Error ");
					}

					switch(pData[11] & 0x3F)
					{
					case 0:
						strBuffer += _T(",TRANSFER_STATUS_SUCCESS");							
						break;

					case 1:
						strBuffer += _T(",TRANSFER_STATUS_HALTED");
						break;

					case 2:
						strBuffer += _T(",TRANSFER_STATUS_DATA_BUFFER_ERROR");
						break;

					case 3:
						strBuffer += _T(",TRANSFER_STATUS_BABBLE");
						break;

					case 5:
						strBuffer += _T(",TRANSFER_STATUS_NOT_FOUND");
						break;

					case 6:
						strBuffer += _T(",TRANSFER_STATUS_INSUFFICIENT_RESOURCE");
						break;

					case 7:
						strBuffer += _T(",TRANSFER_STATUS_TRANSACTION_ERROR");
						break;

					case 8:
						strBuffer += _T(",TRANSFER_STATUS_ABORTED");
						break;

					case 9:
						strBuffer += _T(",TRANSFER_STATUS_RPIPE_NOT_READY");
						break;

					case 10:
						strBuffer += _T(",INVALID_REQUEST_FORMAT");
						break;

					case 11:
						strBuffer += _T(",UNEXPECTED_SEGMENT_NUMBER");
						break;

					case 12:
						strBuffer += _T(",TRANSFER_STATUS_RPIPE_TYPE_MISMATCH");
						break;
					}

					m_infoGen.GenerateTableEntry(strReqInfo,
						_T("bTransferStatus"),
						strBuffer);
				}

				// dwNumOfPackets
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("dwNumOfPackets"),
					*((PULONG)(&pData[12])));

				m_infoGen.GenerateTableEpilog(strReqInfo);
			}
			break;

		case REQUEST_TYPE_ABORT:
			{
				if(nDataLen < REQUEST_TYPE_ABORT_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				if(!bGenFullInfo)
				{
					strReqInfo = _T("AbortTransfer");
					break;
				}

				m_infoGen.GenerateHeaderCode(strReqInfo, _T("Abort Transfer"));

				m_infoGen.GenerateTableProlog(strReqInfo, 
					_T("Parameter"), _T("Value"));

				// bLength
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("bLength"),
					pData[0]);

				// bRequestType
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("bRequestType"),
					_T("0x84 (REQUEST_TYPE_ABORT)"));

				// wRPipe
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("wRPipe"),
					*((PUSHORT)(&pData[2])));

				// dwTransferID
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("dwTransferID"),
					*((PULONG)(&pData[4])));

				m_infoGen.GenerateTableEpilog(strReqInfo);			
			}
			break;

		case NOTIFY_TYPE_BPST_ADJ:
			{
				if(nDataLen < NOTIFY_TYPE_BPST_ADJ_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				if(!bGenFullInfo)
				{
					strReqInfo = _T("BPSTAdjChange");
					break;
				}

				m_infoGen.GenerateHeaderCode(strReqInfo, _T("BPST Adjustment Change"));

				m_infoGen.GenerateTableProlog(strReqInfo, 
					_T("Parameter"), _T("Value"));

				// bLength
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("bLength"),
					pData[0]);

				// bNotifyType
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("bNotifyType"),
					_T("0x94 (NOTIFY_TYPE_BPST_ADJ)"));

				// bAdjustment
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("bAdjustment"),
					pData[2]);

				m_infoGen.GenerateTableEpilog(strReqInfo);			
			}
			break;

		case NOTIFY_TYPE_DN_RECEIVED:
			{
				if(nDataLen < NOTIFY_TYPE_DN_RECEIVED_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				if(!bGenFullInfo)
				{
					strReqInfo = _T("DNReceived");
					break;
				}

				m_infoGen.GenerateHeaderCode(strReqInfo, _T("DN Received Notification"));

				m_infoGen.GenerateTableProlog(strReqInfo, 
					_T("Parameter"), _T("Value"));

				// bLength
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("bLength"),
					pData[0]);

				// bNotifyType
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("bNotifyType"),
					_T("0x95 (NOTIFY_TYPE_DN_RECEIVED)"));

				// bmAttributes
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("bmAttributes"),
					pData[2]);

				m_infoGen.GenerateTableEpilog(strReqInfo);			
			}
			break;

		case REQUEST_TYPE_ISOCHRONOUS:
			{
				if(nDataLen < REQUEST_TYPE_ISOCHRONOUS_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				if(!bGenFullInfo)
				{
					strReqInfo = _T("IsochTransfer");
					break;
				}

				m_infoGen.GenerateHeaderCode(strReqInfo, _T("Isochronous Transfer"));

				m_infoGen.GenerateTableProlog(strReqInfo, 
					_T("Parameter"), _T("Value"));

				// bLength
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("bLength"),
					pData[0]);

				// bRequestType
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("bRequestType"),
					_T("0x82 (REQUEST_TYPE_ISOCHRONOUS)"));

				// wRPipe
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("wRPipe"),
					*((PUSHORT)(&pData[2])));

				// dwTransferID
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("dwTransferID"),
					*((PULONG)(&pData[4])));

				// dwTransferLength
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("dwTransferLength"),
					*((PULONG)(&pData[8])));

				// bTransferSegment
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("bTransferSegment"),
					pData[12]);

				// wPresentationTime
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("wPresentationTime"),
					*((PUSHORT)(&pData[14])));

				// dwNumOfPackets
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("dwNumOfPackets"),
					*((PULONG)(&pData[16])));

				m_infoGen.GenerateTableEpilog(strReqInfo);			
			}
			break;

		default:
			bRetVal = FALSE;
			break;
		}

		if(bRetVal)
		{
			break;
		}

		if(nDataLen < 3)
		{
			bRetVal = FALSE;
			break;
		}

		switch(pData[2])
		{
		case ISO_PACKET_INFORMATION_TYPE:
			{
				if(nDataLen < ISO_PACKET_INFORMATION_TYPE_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				if(!bGenFullInfo)
				{
					strReqInfo = _T("IsochPacketInfo");
					break;
				}

				m_infoGen.GenerateHeaderCode(strReqInfo, _T("Isochronous Packet Information"));

				m_infoGen.GenerateTableProlog(strReqInfo, 
					_T("Parameter"), _T("Value"));

				// wLength
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("wLength"),
					*((PUSHORT)(&pData[0])));

				// bPacketType
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("bPacketType"),
					_T("0xA0 (ISO_PACKET_INFORMATION_TYPE)"));

				m_infoGen.GenerateTableEpilog(strReqInfo);			
			}
			break;

		case ISO_PACKET_STATUS_TYPE:
			{
				USHORT wLength;

				if(nDataLen < ISO_PACKET_STATUS_TYPE_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				if(!bGenFullInfo)
				{
					strReqInfo = _T("IsochPacketStatus");
					break;
				}

				m_infoGen.GenerateHeaderCode(strReqInfo, _T("Isochronous Packet Status"));

				m_infoGen.GenerateTableProlog(strReqInfo, 
					_T("Parameter"), _T("Value"));

				// wLength
				{
					wLength = *((PUSHORT)(&pData[0]));

					m_infoGen.GenerateTableEntry(strReqInfo,
						_T("wLength"),
						wLength);
				}

				// bPacketType
				m_infoGen.GenerateTableEntry(strReqInfo,
					_T("bPacketType"),
					_T("0xA1 (ISO_PACKET_STATUS_TYPE)"));

				// PacketStatus
				{
					for(i=0; i < (wLength-4)/(2*sizeof(USHORT)); i++)
					{
						int packetStatusIndex;

						strBuffer.Format("Packet #%d", i);
						m_infoGen.GenerateTableSeperator(strReqInfo,
							strBuffer);

						packetStatusIndex = 4 + i*2*sizeof(USHORT);

						// wPacketLength
						m_infoGen.GenerateTableEntry(strReqInfo,
							_T("wPacketLength"),
							pData[packetStatusIndex] | (pData[packetStatusIndex+1] << 8)),

						// wPacketStatus
						m_infoGen.GenerateTableEntry(strReqInfo,
							_T("wPacketStatus"),
							pData[packetStatusIndex+2] | (pData[packetStatusIndex+3] << 8)),

						m_infoGen.GenerateTableSeperatorEpilog(strReqInfo);
					}
				}

				m_infoGen.GenerateTableEpilog(strReqInfo);			
			}
			break;

		default:
			bRetVal = FALSE;
			break;
		}


	}while(FALSE);

	return bRetVal;
}