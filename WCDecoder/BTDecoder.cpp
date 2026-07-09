/***************************************************************************
*
* Copyright (C) 2004-2008 SysNucleus
*
* NAME:
*	
*	BTDecoder.cpp
*
* DESCRIPTION:
*
*	Implementation of the CBTDecoder Class 
*
*	Decodes Bluetooth class specific requests
*	
*
* HISTORY: 
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	April 11, 2008	-	2.0	-	Sreejith	-	Moved Bluetooth class decoding
*												code to this new class/file
*
****************************************************************************/

#include "stdafx.h"
#include "WCDecoder.h"
#include "BTDecoder.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CBTDecoder::CBTDecoder()
{

}

CBTDecoder::~CBTDecoder()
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
void CBTDecoder::SetStyle(int nStyle)
{
	m_infoGen.m_nStyle = nStyle;
}

/*
DESCRIPTION:

  Generate Bluetooth Request Text

ARGUMENTS:

  [IN] byRequest	- Request Code

  [IN] pData		- Data (packet)

  [IN] nDataLen		- Data length

  [OUT] strReqText	- Request Text

RETURN:

  BOOL
*/
BOOL CBTDecoder::GetBluetoothRequestText(UCHAR byRequest, PUCHAR pData, 
										 ULONG nDataLen, CString& strReqText)
{
	BOOL bRetVal;

	switch(byRequest)
	{
	case PACKET_TYPE_HCI_CMD:
		{
			bRetVal = GenerateHCICmdInfo(pData, nDataLen, TRUE, FALSE, strReqText);
		}
		break;

	case PACKET_TYPE_HCI_EVENT:
		{
			bRetVal = GenerateHCIEventInfo(pData, nDataLen, TRUE, strReqText);
		}
		break;
	
	case PACKET_TYPE_ACL_DATA:
		{
			strReqText = _T("ACL Data");
		}
		break;
	
	case PACKET_TYPE_SCO_DATA:
		{
			strReqText = _T("SCO Data");
		}
		break;

	default:
		bRetVal = FALSE;
	}

	return bRetVal;
}

/*
DESCRIPTION:

  Generate Bluetooth Request Info

ARGUMENTS:

  [IN] byRequest	- Request Code

  [IN] pData		- Data (packet)

  [IN] nDataLen		- Data length

  [OUT] strInfoCode	- Request Info Code

RETURN:

  BOOL
*/
BOOL CBTDecoder::GetBluetoothRequestInfo(UCHAR byRequest, PUCHAR pData, 
										 ULONG nDataLen, CString& strInfoCode)
{
	BOOL bRetVal;

	switch(byRequest)
	{
	case PACKET_TYPE_HCI_CMD:
		{
			bRetVal = GenerateHCICmdInfo(pData, nDataLen, FALSE, FALSE, strInfoCode);
		}
		break;

	case PACKET_TYPE_HCI_EVENT:
		{
			bRetVal = GenerateHCIEventInfo(pData, nDataLen, FALSE, strInfoCode);
		}
		break;
	
	case PACKET_TYPE_ACL_DATA:
		{
			bRetVal = GenerateHCIDataPacketACL(pData, nDataLen, strInfoCode);
		}
		break;
	
	case PACKET_TYPE_SCO_DATA:
		{
			bRetVal = GenerateHCIDataPacketSCO(pData, nDataLen, strInfoCode);
		}
		break;

	default:
		bRetVal = FALSE;
	}

	return bRetVal;
}

/*
DESCRIPTION:

  Generate Info Code for HCI Command Packets

ARGUMENTS:

  [IN] pPacket		- Packet buffer

  [IN] nPacketLen	- Packet length

  [IN] bCmdTxtOnly	- Returns opcode text only

  [IN] bCmdRsp		- Generates code for command response

  [OUT] strInfoCode	- Info code buffer

RETURN:

  BOOL
*/
BOOL CBTDecoder::GenerateHCICmdInfo(PUCHAR pPacket, ULONG nPacketLen, 
									BOOL bCmdTxtOnly, BOOL bCmdRsp, CString& strInfoCode)
{
	BOOL bRetVal = TRUE;
	CString strBuffer;

	do
	{
		// Check if packet length is valid
		// Note: OpCode is 2 bytes long

		if(nPacketLen < 2)
		{
			bRetVal = FALSE;
			break;
		}

		strBuffer.Empty();

		switch((USHORT)*(PUSHORT(&pPacket[0])))
		{
			// Link Control Commands

		case HCI_CMD_INQUIRY:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Inquiry");
					break;
				}

				if(bCmdRsp)
				{
					break;
				}

				if(nPacketLen < HCI_CMD_INQUIRY_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Inquiry");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// LAP
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("LAP"),
					(pPacket[3] | (pPacket[4] << 8) | (pPacket[5] << 16)));

				// Inquiry_Length
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Inquiry_Length"),
					pPacket[6]);

				// Num_Responses
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Inquiry_Length"),
					pPacket[7]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_INQUIRY_CANCEL:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Inquiry_Cancel");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}

				if(nPacketLen < HCI_CMD_NO_PARAM_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Inquiry_Cancel");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);		
			}
			break;

		case HCI_CMD_PERIODIC_INQUIRY:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Periodic_Inquiry");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}

				if(nPacketLen < HCI_CMD_PERIODIC_INQUIRY_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Periodic_Inquiry_Mode");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Max_Period_Length
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Max_Period_Length"),
					*((PUSHORT)&pPacket[3]));

				// Min_Period_Length
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Min_Period_Length"),
					*((PUSHORT)&pPacket[5]));

				// LAP
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("LAP"),
					(pPacket[7] | (pPacket[8] << 8) | (pPacket[9] << 16)));

				// Inquiry_Length
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Inquiry_Length"),
					pPacket[10]);

				// Num_Responses
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Inquiry_Length"),
					pPacket[11]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_EXIT_PERIODIC_INQUIRY:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Exit_Periodic_Inquiry");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}

				if(nPacketLen < HCI_CMD_NO_PARAM_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Exit_Periodic_Inquiry_Mode");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);		
			}
			break;

		case HCI_CMD_CREATE_CON:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Create_Connection");
					break;
				}

				if(bCmdRsp)
				{
					break;
				}
				
				if(nPacketLen < HCI_CMD_CREATE_CON_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Create_Connection");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// BD_ADDR
				GenerateCommonBlock(BT_BDADDR, &pPacket[3], strInfoCode);

				// Packet_Type
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Packet_Type"),
					*((PUSHORT)&pPacket[9]));

				// Page_Scan_Repetition_Mode
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Page_Scan_Repetition_Mode"),
					pPacket[11]);

				// Page_Scan_Mode
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Page_Scan_Mode"),
					pPacket[12]);

				// Clock_Offset
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Clock_Offset"),
					*((PUSHORT)&pPacket[13]));

				// Allow_Role_Switch
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Allow_Role_Switch"),
					pPacket[15]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_DISCONNECT:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Disconnect");
					break;
				}

				if(bCmdRsp)
				{
					break;
				}

				if(nPacketLen < HCI_CMD_DISCONNECT_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Disconnect");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				// Reason
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Reason"),
					pPacket[5]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_ADD_SCO_CON:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Add_SCO_Connection");
					break;
				}

				if(bCmdRsp)
				{
					break;
				}

				if(nPacketLen < HCI_CMD_ADD_SCO_CON_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Add_SCO_Connection");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				// Packet_Type
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Packet_Type"),
					*((PUSHORT)&pPacket[5]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_CREATE_CON_CANCEL:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Periodic_Inquiry");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 9)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// BD_ADDR
					GenerateCommonBlock(BT_BDADDR, &pPacket[3], strInfoCode);

					break;
				}
				
				if(nPacketLen < HCI_CMD_CREATE_CON_CANCEL_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Create_Connection_Cancel");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// BD_ADDR
				GenerateCommonBlock(BT_BDADDR, &pPacket[3], strInfoCode);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_ACCEPT_CON:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Accept_Connection_Request");
					break;
				}

				if(bCmdRsp)
				{
					break;
				}

				if(nPacketLen < HCI_CMD_ACCEPT_CON_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Accept_Connection_Request");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// BD_ADDR
				GenerateCommonBlock(BT_BDADDR, &pPacket[3], strInfoCode);

				// Role
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Role"),
					pPacket[9] ? _T("0x1 (Slave)") : _T("0x0 (Master)"));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_REJECT_CON:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Reject_Connection_Request");
					break;
				}

				if(bCmdRsp)
				{
					break;
				}

				if(nPacketLen < HCI_CMD_REJECT_CON_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Reject_Connection_Request");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// BD_ADDR
				GenerateCommonBlock(BT_BDADDR, &pPacket[3], strInfoCode);

				// Reason
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Reason"),
					pPacket[9]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_LINK_KEY_REP:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("LinkKey_Req_Reply");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 9)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// BD_ADDR
					GenerateCommonBlock(BT_BDADDR, &pPacket[3], strInfoCode);

					break;
				}

				if(nPacketLen < HCI_CMD_LINK_KEY_REP_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Link_Key_Request_Reply");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// BD_ADDR
				GenerateCommonBlock(BT_BDADDR, &pPacket[3], strInfoCode);

				// Link_Key
				{
					strBuffer.Format("%X %X %X %X %X %X %X %X %X %X %X %X %X %X %X %X",
						pPacket[9], pPacket[10], pPacket[11], pPacket[12], pPacket[13], 
						pPacket[14], pPacket[15], pPacket[16], pPacket[17], pPacket[18], 
						pPacket[19], pPacket[20], pPacket[21], pPacket[22], 
						pPacket[23], pPacket[24]);

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Link_Key"),
						strBuffer);
				}

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_LINK_KEY_NEG_REP:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("LinkKey_Req_Negative_Reply");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 9)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// BD_ADDR
					GenerateCommonBlock(BT_BDADDR, &pPacket[3], strInfoCode);

					break;
				}

				if(nPacketLen < HCI_CMD_LINK_KEY_NEG_REP_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Link_Key_Request_Negative_Reply");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// BD_ADDR
				GenerateCommonBlock(BT_BDADDR, &pPacket[3], strInfoCode);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_PIN_CODE_REP:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("PIN_Code_Req_Reply");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 9)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// BD_ADDR
					GenerateCommonBlock(BT_BDADDR, &pPacket[3], strInfoCode);

					break;
				}

				if(nPacketLen < HCI_CMD_PIN_CODE_REP_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : PIN_Code_Request_Reply");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// BD_ADDR
				GenerateCommonBlock(BT_BDADDR, &pPacket[3], strInfoCode);

				// PIN_Code_Length
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("PIN_Code_Length"),
					pPacket[9]);

				// PIN_Code
				{
					strBuffer.Format("%X %X %X %X %X %X %X %X %X %X %X %X %X %X %X %X",
						pPacket[10], pPacket[11], pPacket[12], pPacket[13], 
						pPacket[14], pPacket[15], pPacket[16], pPacket[17], pPacket[18], 
						pPacket[19], pPacket[20], pPacket[21], pPacket[22], 
						pPacket[23], pPacket[24], pPacket[25]);

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("PIN_Code"),
						strBuffer);
				}

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_PIN_CODE_NEG_REP:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("PIN_Code_Req_Negative_Reply");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 9)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// BD_ADDR
					GenerateCommonBlock(BT_BDADDR, &pPacket[3], strInfoCode);

					break;
				}

				if(nPacketLen < HCI_CMD_PIN_CODE_NEG_REP_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : PIN_Code_Request_Negative_Reply");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// BD_ADDR
				GenerateCommonBlock(BT_BDADDR, &pPacket[3], strInfoCode);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_CHANGE_CON_PACKET_TYPE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Change_Connection_Packet_Type");
					break;
				}

				if(bCmdRsp)
				{
					break;
				}

				if(nPacketLen < HCI_CMD_CHANGE_CONPCKT_TYPE_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Change_Connection_Packet_Type");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				// Packet_Type
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Packet_Type"),
					*((PUSHORT)&pPacket[5]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_AUTH_REQ:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Authentication_Requested");
					break;
				}

				if(bCmdRsp)
				{
					break;
				}

				if(nPacketLen < HCI_CMD_AUTH_REQ_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Authentication_Requested");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_SET_CON_ENCRYPTION:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Set_Connection_Encryption");
					break;
				}

				if(bCmdRsp)
				{
					break;
				}

				if(nPacketLen < HCI_CMD_SET_CON_ENCRYPTION_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Set_Connection_Encryption");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				// Encryption_Enable
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Encryption_Enable"),
					pPacket[5]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_CHANGE_CON_LINK_KEY:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Change_Connection_Link_Key");
					break;
				}

				if(bCmdRsp)
				{
					break;
				}

				if(nPacketLen < HCI_CMD_CHANGE_CON_LINK_KEY_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Change_Connection_Link_Key");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_MASTER_LINK_KEY:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Master_Link_Key");
					break;
				}

				if(bCmdRsp)
				{
					break;
				}

				if(nPacketLen < HCI_CMD_MASTER_LINK_KEY_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Master_Link_Key");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Key_Flag
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Key_Flag"),
					pPacket[3]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_REMOTE_NAME_REQ:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Remote_Name_Req");
					break;
				}

				if(bCmdRsp)
				{
					break;
				}

				if(nPacketLen < HCI_CMD_REMOTE_NAME_REQ_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Remote_Name_Request");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// BD_ADDR
				GenerateCommonBlock(BT_BDADDR, &pPacket[3], strInfoCode);

				// Page_Scan_Repetition_Mode
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Page_Scan_Repetition_Mode"),
					pPacket[9]);

				// Page_Scan_Mode
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Page_Scan_Mode"),
					pPacket[10]);

				// Clock_Offset
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Clock_Offset"),
					*((PUSHORT)&pPacket[11]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_REMOTE_NAME_REQ_CANCEL:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Remote_Name_Req_Cancel");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 9)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// BD_ADDR
					GenerateCommonBlock(BT_BDADDR, &pPacket[3], strInfoCode);

					break;
				}

				if(nPacketLen < HCI_CMD_RMT_NAMEREQ_CANCEL_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Remote_Name_Request_Cancel");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// BD_ADDR
				GenerateCommonBlock(BT_BDADDR, &pPacket[3], strInfoCode);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_READ_REMOTE_FEATURES:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Remote_Supported_Features");
					break;
				}

				if(bCmdRsp)
				{
					break;
				}

				if(nPacketLen < HCI_CMD_READ_REMOTE_FEAT_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Remote_Supported_Features");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_READ_REMOTE_EXT_FEAT:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Remote_Extended_Features");
					break;
				}

				if(bCmdRsp)
				{
					break;
				}

				if(nPacketLen < HCI_CMD_READ_REMOTE_EXTFEAT_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Remote_Extended_Features");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				// Page
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Page"),
					pPacket[5]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_READ_REMOTE_VER_INFO:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Remote_Ver_Info");
					break;
				}

				if(bCmdRsp)
				{
					break;
				}

				if(nPacketLen < HCI_CMD_READ_REMT_VER_INFO_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Remote_Version_Information");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_READ_CLOCK_OFFSET:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Clock_Offset");
					break;
				}

				if(bCmdRsp)
				{
					break;
				}

				if(nPacketLen < HCI_CMD_READ_CLOCK_OFFSET_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Clock_Offset");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_READ_LMP_HANDLE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_LMP_Handle");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 6)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Connection_Handle
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Connection_Handle"),
						*((PUSHORT)&pPacket[3]));

					// LMP_Handle
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("LMP_Handle"),
						pPacket[5]);

					break;
				}

				if(nPacketLen < HCI_CMD_READ_LMP_HANDLE_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_LMP_Handle");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_SETUP_SCO_CON:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Setup_SCO_Connection");
					break;
				}

				if(bCmdRsp)
				{
					break;
				}

				if(nPacketLen < HCI_CMD_SETUP_SCO_CON_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Setup_SCO_Connection");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				// Transmit_Bandwidth
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Transmit_Bandwidth"),
					*((PULONG)&pPacket[5]));

				// Receive_Bandwidth
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Receive_Bandwidth"),
					*((PULONG)&pPacket[9]));

				// Maximum_Latency
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Maximum_Latency"),
					*((PUSHORT)&pPacket[13]));

				// Voice_Setting
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Voice_Setting"),
					*((PUSHORT)&pPacket[15]));

				// Retransmission_Effort
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Retransmission_Effort"),
					pPacket[17]);

				// Packet_Types
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Packet_Types"),
					*((PUSHORT)&pPacket[18]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_ACCEPT_SCO_CON_REQ:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Accept_SCO_Connection_Req");
					break;
				}

				if(bCmdRsp)
				{
					break;
				}

				if(nPacketLen < HCI_CMD_ACCEPT_SCO_CON_REQ_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Accept_SCO_Connection_Req");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// BD_ADDR
				GenerateCommonBlock(BT_BDADDR, &pPacket[3], strInfoCode);

				// Transmit_Bandwidth
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Transmit_Bandwidth"),
					*((PULONG)&pPacket[9]));

				// Receive_Bandwidth
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Receive_Bandwidth"),
					*((PULONG)&pPacket[13]));

				// Maximum_Latency
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Maximum_Latency"),
					*((PUSHORT)&pPacket[17]));

				// Voice_Setting
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Voice_Setting"),
					*((PUSHORT)&pPacket[19]));

				// Retransmission_Effort
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Retransmission_Effort"),
					pPacket[21]);

				// Packet_Types
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Packet_Types"),
					*((PUSHORT)&pPacket[22]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_REJECT_SCO_CON_REQ:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Reject_SCO_Connection_Req");
					break;
				}

				if(bCmdRsp)
				{
					break;
				}

				if(nPacketLen < HCI_CMD_REJECT_SCO_CON_REQ_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Reject_SCO_Connection_Req");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// BD_ADDR
				GenerateCommonBlock(BT_BDADDR, &pPacket[3], strInfoCode);

				// Reason
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Reason"),
					pPacket[9]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

			// Core Spec 4.0 Update (May 2011)

		case HCI_CMD_IO_CAPABREQ_REPLY:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("IO_Capability_Request_Reply");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 9)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// BD_ADDR
					GenerateCommonBlock(BT_BDADDR, &pPacket[3], strInfoCode);

					break;
				}

				if(nPacketLen < 12)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : IO_Capability_Request_Reply");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// BD_ADDR
				GenerateCommonBlock(BT_BDADDR, &pPacket[3], strInfoCode);

				// IO_Capability
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("IO_Capability"),
					pPacket[9]);

				// OOB_Data_Present
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("OOB_Data_Present"),
					pPacket[10]);

				// Authentication_Requirements
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Authentication_Requirements"),
					pPacket[11]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_USER_CONFREQ_REPLY:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("User_Confirmation_Request_Reply");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 9)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// BD_ADDR
					GenerateCommonBlock(BT_BDADDR, &pPacket[3], strInfoCode);

					break;
				}

				if(nPacketLen < 9)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : User_Confirmation_Request_Reply");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// BD_ADDR
				GenerateCommonBlock(BT_BDADDR, &pPacket[3], strInfoCode);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_USER_CONFREQ_NEG_REPLY:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("User_Confirmation_Request_Negative_Reply");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 9)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// BD_ADDR
					GenerateCommonBlock(BT_BDADDR, &pPacket[3], strInfoCode);

					break;
				}

				if(nPacketLen < 9)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : User_Confirmation_Request_Negative_Reply");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// BD_ADDR
				GenerateCommonBlock(BT_BDADDR, &pPacket[3], strInfoCode);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_USER_PASSKEY_REQ_REPLY:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("User_Passkey_Request_Reply");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 9)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// BD_ADDR
					GenerateCommonBlock(BT_BDADDR, &pPacket[3], strInfoCode);

					break;
				}

				if(nPacketLen < 13)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : User_Passkey_Request_Reply");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// BD_ADDR
				GenerateCommonBlock(BT_BDADDR, &pPacket[3], strInfoCode);

				// Numeric_Value
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Numeric_Value"),
					*((PULONG)(&pPacket[9])));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_USER_PKEY_REQNEG_REPLY:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("User_Passkey_Request_Negative_Reply");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 9)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// BD_ADDR
					GenerateCommonBlock(BT_BDADDR, &pPacket[3], strInfoCode);

					break;
				}

				if(nPacketLen < 9)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : User_Passkey_Request_Negative_Reply");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// BD_ADDR
				GenerateCommonBlock(BT_BDADDR, &pPacket[3], strInfoCode);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_REMOTE_OOB_REQ_REPLY:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Remote_OOB_Data_Request_Reply");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 9)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// BD_ADDR
					GenerateCommonBlock(BT_BDADDR, &pPacket[3], strInfoCode);

					break;
				}

				if(nPacketLen < 41)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Remote_OOB_Data_Request_Reply");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// BD_ADDR
				GenerateCommonBlock(BT_BDADDR, &pPacket[3], strInfoCode);

				// C
				GenerateCommonBlock(BLOCK_DATA, &pPacket[9], strInfoCode, 16, _T("C"));

				// R
				GenerateCommonBlock(BLOCK_DATA, &pPacket[25], strInfoCode, 16, _T("R"));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_REMOTE_OOB_REQNEG_REPLY:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Remote_OOB_Data_Request_Negative_Reply");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 9)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// BD_ADDR
					GenerateCommonBlock(BT_BDADDR, &pPacket[3], strInfoCode);

					break;
				}

				if(nPacketLen < 9)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Remote_OOB_Data_Request_Negative_Reply");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// BD_ADDR
				GenerateCommonBlock(BT_BDADDR, &pPacket[3], strInfoCode);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_IOCAPAB_REQNEG_REPLY:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("IO_Capability_Request_Negative_Reply");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 9)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// BD_ADDR
					GenerateCommonBlock(BT_BDADDR, &pPacket[3], strInfoCode);

					break;
				}

				if(nPacketLen < 10)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : IO_Capability_Request_Negative_Reply");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// BD_ADDR
				GenerateCommonBlock(BT_BDADDR, &pPacket[3], strInfoCode);

				// Reason
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Reason"),
					pPacket[9]);				

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_CREATE_PHY_LINK:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Create_Physical_Link");
					break;
				}

				if(bCmdRsp)
				{
					break;
				}

				if(nPacketLen < 6)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Create_Physical_Link");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Physical_Link_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Physical_Link_Handle"),
					pPacket[3]);				

				// Dedicated_AMP_Key_Length
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Dedicated_AMP_Key_Length"),
					pPacket[4]);				

				// Dedicated_AMP_Key_Type
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Dedicated_AMP_Key_Type"),
					pPacket[5]);			

				// Dedicated_AMP_Key
				{
					ULONG keyLen = pPacket[4];

					if(nPacketLen < (6 + keyLen))
					{
						m_infoGen.GenerateTableEpilog(strInfoCode);
						break;
					}

					GenerateCommonBlock(BLOCK_DATA, &pPacket[6], strInfoCode, 
						keyLen, _T("Dedicated_AMP_Key"));
				}

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_ACCEPT_PHY_LINK:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Accept_Physical_Link");
					break;
				}

				if(bCmdRsp)
				{
					break;
				}

				if(nPacketLen < 6)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Accept_Physical_Link");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Physical_Link_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Physical_Link_Handle"),
					pPacket[3]);				

				// Dedicated_AMP_Key_Length
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Dedicated_AMP_Key_Length"),
					pPacket[4]);				

				// Dedicated_AMP_Key_Type
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Dedicated_AMP_Key_Type"),
					pPacket[5]);			

				// Dedicated_AMP_Key
				{
					ULONG keyLen = pPacket[4];

					if(nPacketLen < (6 + keyLen))
					{
						m_infoGen.GenerateTableEpilog(strInfoCode);
						break;
					}

					GenerateCommonBlock(BLOCK_DATA, &pPacket[6], strInfoCode, 
						keyLen, _T("Dedicated_AMP_Key"));
				}

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_DISCONNECT_PHY_LINK:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Disconnect_Physical_Link");
					break;
				}

				if(bCmdRsp)
				{
					break;
				}

				if(nPacketLen < 5)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Disconnect_Physical_Link");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Physical_Link_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Physical_Link_Handle"),
					pPacket[3]);				

				// Reason
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Reason"),
					pPacket[4]);				

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_CREATE_LOGIC_LINK:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Create_Logical_Link");
					break;
				}

				if(bCmdRsp)
				{
					break;
				}

				if(nPacketLen < 36)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Create_Logical_Link");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Physical_Link_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Physical_Link_Handle"),
					pPacket[3]);				

				// Tx_Flow_Spec
				GenerateCommonBlock(BLOCK_DATA, &pPacket[4], 
					strInfoCode, 16, _T("Tx_Flow_Spec"));

				// Rx_Flow_Spec
				GenerateCommonBlock(BLOCK_DATA, &pPacket[20], 
					strInfoCode, 16, _T("Rx_Flow_Spec"));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_ACCEPT_LOGIC_LINK:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Accept_Logical_Link");
					break;
				}

				if(bCmdRsp)
				{
					break;
				}

				if(nPacketLen < 36)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Accept_Logical_Link");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Physical_Link_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Physical_Link_Handle"),
					pPacket[3]);				

				// Tx_Flow_Spec
				GenerateCommonBlock(BLOCK_DATA, &pPacket[4], 
					strInfoCode, 16, _T("Tx_Flow_Spec"));

				// Rx_Flow_Spec
				GenerateCommonBlock(BLOCK_DATA, &pPacket[20], 
					strInfoCode, 16, _T("Rx_Flow_Spec"));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_DISCONNECT_LOGIC_LINK:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Disconnect_Logical_Link");
					break;
				}

				if(bCmdRsp)
				{
					break;
				}

				if(nPacketLen < 5)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Disconnect_Logical_Link");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Logical_Link_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Logical_Link_Handle"),
					*((PUSHORT)(&pPacket[3])));				

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_LOGICAL_LINK_CANCEL:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Logical_Link_Cancel");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 5)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Physical_Link_Handle
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Physical_Link_Handle"),
						pPacket[3]);

					// Tx_Flow_Spec_ID
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Tx_Flow_Spec_ID"),
						pPacket[4]);

					break;
				}

				if(nPacketLen < 5)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Logical_Link_Cancel");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Physical_Link_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Physical_Link_Handle"),
					pPacket[3]);				

				// Tx_Flow_Spec_ID
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Tx_Flow_Spec_ID"),
					pPacket[4]);				

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_FLOW_SPEC_MODIFY:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Flow_Spec_Modify");
					break;
				}

				if(bCmdRsp)
				{
					break;
				}

				if(nPacketLen < 37)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Flow_Spec_Modify");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Handle"),
					*((PUSHORT)(&pPacket[3])));	

				// Tx_Flow_Spec
				GenerateCommonBlock(BLOCK_DATA, &pPacket[5], 
					strInfoCode, 16, _T("Tx_Flow_Spec"));

				// Rx_Flow_Spec
				GenerateCommonBlock(BLOCK_DATA, &pPacket[21], 
					strInfoCode, 16, _T("Rx_Flow_Spec"));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

			// Link Policy Commands

		case HCI_CMD_HOLD_MODE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Hold_Mode");
					break;
				}

				if(bCmdRsp)
				{
					break;
				}

				if(nPacketLen < HCI_CMD_HOLD_MODE_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Hold_Mode");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				// Hold_Mode_Max_Interval
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Hold_Mode_Max_Interval"),
					*((PUSHORT)&pPacket[5]));

				// Hold_Mode_Min_Interval
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Hold_Mode_Min_Interval"),
					*((PUSHORT)&pPacket[7]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_SNIFF_MODE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Sniff_Mode");
					break;
				}

				if(bCmdRsp)
				{
					break;
				}

				if(nPacketLen < HCI_CMD_SNIFF_MODE_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Sniff_Mode");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				// Sniff_Max_Interval
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Sniff_Max_Interval"),
					*((PUSHORT)&pPacket[5]));

				// Sniff_Min_Interval
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Sniff_Min_Interval"),
					*((PUSHORT)&pPacket[7]));

				// Sniff_Attempt
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Sniff_Attempt"),
					*((PUSHORT)&pPacket[9]));

				// Sniff_Timeout
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Sniff_Timeout"),
					*((PUSHORT)&pPacket[11]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_EXIT_SNIFF_MODE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Exit_Sniff_Mode");
					break;
				}

				if(bCmdRsp)
				{
					break;
				}

				if(nPacketLen < HCI_CMD_EXIT_SNIFF_MODE_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Exit_Sniff_Mode");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_PARK_MODE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Park_Mode");
					break;
				}

				if(bCmdRsp)
				{
					break;
				}

				if(nPacketLen < HCI_CMD_PARK_MODE_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Park_Mode");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				// Beacon_Max_Interval
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Beacon_Max_Interval"),
					*((PUSHORT)&pPacket[3]));

				// Beacon_Min_Interval
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Beacon_Min_Interval"),
					*((PUSHORT)&pPacket[3]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_EXIT_PARK_MODE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Exit_Park_Mode");
					break;
				}

				if(bCmdRsp)
				{
					break;
				}

				if(nPacketLen < HCI_CMD_EXIT_PARK_MODE_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Exit_Park_Mode");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_QOS_SETUP:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("QoS_Setup");
					break;
				}

				if(bCmdRsp)
				{
					break;
				}

				if(nPacketLen < HCI_CMD_QOS_SETUP_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : QoS_Setup");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				// Flags
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Flags"),
					pPacket[5]);

				// Service_Type
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Service_Type"),
					pPacket[6]);

				// Token_Rate
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Token_Rate"),
					*((PULONG)&pPacket[7]));

				// Peak_Bandwidth
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Peak_Bandwidth"),
					*((PULONG)&pPacket[11]));

				// Latency
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Latency"),
					*((PULONG)&pPacket[15]));

				// Delay_Variation
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Delay_Variation"),
					*((PULONG)&pPacket[19]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_ROLE_DISCOVERY:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Role_Discovery");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 6)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Connection_Handle
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Connection_Handle"),
						*((PUSHORT)&pPacket[3]));

					// Role
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Role"),
						pPacket[5]);

					break;
				}
				
				if(nPacketLen < HCI_CMD_ROLE_DISCOVERY_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Role_Discovery");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_SWITCH_ROLE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Switch_Role");
					break;
				}

				if(bCmdRsp)
				{
					break;
				}

				if(nPacketLen < HCI_CMD_SWITCH_ROLE_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Switch_Role");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// BD_ADDR
				GenerateCommonBlock(BT_BDADDR, &pPacket[3], strInfoCode);

				// Role
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Role"),
					pPacket[9]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_READ_LINK_POLICY_SETTGS:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Link_Policy_Settings");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 7)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Connection_Handle
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Connection_Handle"),
						*((PUSHORT)&pPacket[3]));

					// Link_Policy_Settings
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Link_Policy_Settings"),
						*((PUSHORT)&pPacket[5]));

					break;
				}
				
				if(nPacketLen < HCI_CMD_READ_LINK_POLSET_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Link_Policy_Settings");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_WRITE_LINKPOLICY_SETTGS:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Write_Link_Policy_Settings");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 5)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Connection_Handle
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Connection_Handle"),
						*((PUSHORT)&pPacket[3]));

					break;
				}
				
				if(nPacketLen < HCI_CMD_WRITE_LNKPOLSET_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Write_Link_Policy_Settings");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				// Link_Policy_Settings
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Link_Policy_Settings"),
					*((PUSHORT)&pPacket[5]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_READ_DEF_LNK_POLSET:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Default_Link_Policy_Settings");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 5)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Link_Policy_Settings
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Link_Policy_Settings"),
						*((PUSHORT)&pPacket[3]));

					break;
				}
				
				if(nPacketLen < HCI_CMD_READ_DEF_LNK_POLSET_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Default_Link_Policy_Settings");
			}
			break;

		case HCI_CMD_WRITE_DEF_LNKPOLSET:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Write_Default_Link_Policy_Settings");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}
				
				if(nPacketLen < HCI_CMD_WRITE_DEF_LNKPOLSET_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Write_Default_Link_Policy_Settings");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Settings
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Settings"),
					*((PUSHORT)&pPacket[3]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_FLOW_SPECIFICATION:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Flow_Specification");
					break;
				}

				if(bCmdRsp)
				{
					break;
				}

				if(nPacketLen < HCI_CMD_FLOW_SPECIFICATION_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Flow_Specification");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				// Flags
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Flags"),
					pPacket[5]);

				// Flow_Direction
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Flow_Direction"),
					pPacket[6]);

				// Service_Type
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Service_Type"),
					pPacket[7]);

				// Token_Rate
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Token_Rate"),
					*((PULONG)&pPacket[8]));

				// Token_Bucket
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Token_Bucket"),
					*((PULONG)&pPacket[12]));

				// Peak_Bandwidth
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Peak_Bandwidth"),
					*((PULONG)&pPacket[16]));

				// Latency
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Latency"),
					*((PULONG)&pPacket[20]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_SNIFF_SUBRATING:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Sniff_Subrating");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 5)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Connection_Handle
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Connection_Handle"),
						*((PUSHORT)&pPacket[3]));

					break;
				}

				if(nPacketLen < 11)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Sniff_Subrating");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				// Maximum_Latency
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Maximum_Latency"),
					*((PUSHORT)&pPacket[5]));

				// Minimum_Remote_Timeout
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Minimum_Remote_Timeout"),
					*((PUSHORT)&pPacket[7]));

				// Minimum_Local_Timeout
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Minimum_Local_Timeout"),
					*((PUSHORT)&pPacket[9]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

			// Controller & Baseband Commands

		case HCI_CMD_SET_EVENT_MASK:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Set_Event_Mask");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}

				if(nPacketLen < HCI_CMD_SET_EVENT_MASK_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Set_Event_Mask");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Event_Mask
				{
					strBuffer.Format("%X:%X:%X:%X:%X:%X", 
						pPacket[3], pPacket[4], pPacket[5], 
						pPacket[6], pPacket[7], pPacket[8],
						pPacket[9], pPacket[10]);

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Event_Mask"), strBuffer);
				}

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_RESET:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Reset");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}

				if(nPacketLen < HCI_CMD_RESET_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Reset");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);				
			}
			break;

		case HCI_CMD_SET_EVENT_FILTER:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Set_Event_Filter");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}

				if(nPacketLen < HCI_CMD_SET_EVENT_FILTER_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Set_Event_Filter");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Filter_Type
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Filter_Type"),
					pPacket[3]);

				// Filter_Condition_Type
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Filter_Condition_Type"),
					pPacket[4]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_FLUSH:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Flush");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 5)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Connection_Handle
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Connection_Handle"),
						*((PUSHORT)&pPacket[3]));

					break;
				}
				
				if(nPacketLen < HCI_CMD_FLUSH_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Flush");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_READ_PIN_TYPE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_PIN_Type");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 4)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// PIN_Type
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("PIN_Type"),
						pPacket[3]);

					break;
				}
				
				if(nPacketLen < HCI_CMD_READ_PIN_TYPE_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_PIN_Type");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);				
			}
			break;

		case HCI_CMD_WRITE_PIN_TYPE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Write_PIN_Type");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}
				
				if(nPacketLen < HCI_CMD_WRITE_PIN_TYPE_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Write_PIN_Type");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// PIN_Type
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("PIN_Type"),
					pPacket[3]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_CREATE_NEW_UNIT_KEY:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Create_New_Unit_Key");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}
				if(nPacketLen < HCI_CMD_CREATE_NEW_UNIT_KEY_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Create_New_Unit_Key");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);				
			}
			break;

		case HCI_CMD_READ_STORED_LINK_KEY:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Stored_Link_Key");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 7)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Max_Num_Keys
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Max_Num_Keys"),
						*((PUSHORT)&pPacket[3]));
					
					// Num_Keys_Read
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Num_Keys_Read"),
						*((PUSHORT)&pPacket[5]));
					
					break;
				}
				
				if(nPacketLen < HCI_CMD_READ_STORED_LNK_KEY_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Stored_Link_Key");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// BD_ADDR
				GenerateCommonBlock(BT_BDADDR, &pPacket[3], strInfoCode);

				// Read_All_Flag
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Read_All_Flag"),
					pPacket[9]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_WRITE_STORED_LINK_KEY:
			{
				unsigned int nNumKeys, i, j;

				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Write_Stored_Link_Key");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 4)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Num_Keys_Written
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Num_Keys_Written"),
						pPacket[3]);
					
					break;
				}
				
				if(nPacketLen < HCI_CMD_WRITE_STR_LNKKEY_MINLEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Write_Stored_Link_Key");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Num_Keys_To_Write

				nNumKeys = pPacket[3];
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Num_Keys_To_Write"),
					nNumKeys);

				if(nPacketLen < (HCI_CMD_WRITE_STR_LNKKEY_MINLEN + (nNumKeys * 22)))
				{
					// Do not generate BDADDR/Link_Key pair
					nNumKeys = 0;
				}

				for(i=0; i < nNumKeys; i++)
				{
					j = HCI_CMD_WRITE_STR_LNKKEY_MINLEN + (i * 22);

					// BD_ADDR
					GenerateCommonBlock(BT_BDADDR, &pPacket[j], strInfoCode);

					// Link_Key
					{
						strBuffer.Format("%X %X %X %X %X %X %X %X %X %X %X %X %X %X %X %X",
							pPacket[j+6], pPacket[j+7], pPacket[j+8], pPacket[j+9], 
							pPacket[j+10], pPacket[j+11], pPacket[j+12], pPacket[j+13], 
							pPacket[j+14], pPacket[j+15], pPacket[j+16], pPacket[j+17], 
							pPacket[j+18], pPacket[j+19], pPacket[j+20], pPacket[j+21]);

						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("Link_Key"),
							strBuffer);
					}
				}

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_DELETE_STORED_LINK_KEY:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Delete_Stored_Link_Key");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 5)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Num_Keys_Deleted
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Num_Keys_Deleted"),
						*((PUSHORT)&pPacket[3]));
					
					break;
				}
				
				if(nPacketLen < HCI_CMD_DELETE_STR_LNKKEY_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Delete_Stored_Link_Key");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// BD_ADDR
				GenerateCommonBlock(BT_BDADDR, &pPacket[3], strInfoCode);

				// Delete_All_Flag
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Delete_All_Flag"),
					pPacket[9]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_WRITE_LOCAL_NAME:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Change_Local_Name");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}
				
				if(nPacketLen < HCI_CMD_WRITE_LOCAL_NAME_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Change_Local_Name");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Name

				strBuffer = (PUCHAR)&pPacket[3];

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Name"),
					strBuffer);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_READ_LOCAL_NAME:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Local_Name");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 251)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Name

					strBuffer = (PUCHAR)&pPacket[3];

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Name"),
						strBuffer);

					break;
				}

				if(nPacketLen < HCI_CMD_READ_LOCAL_NAME)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Local_Name");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);		
			}
			break;

		case HCI_CMD_READ_CON_ACCEPT_TIMEOUT:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Connection_Accept_Timeout");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 5)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Conn_Accept_Timeout
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Conn_Accept_Timeout"),
						*((PUSHORT)&pPacket[3]));

					break;
				}

				if(nPacketLen < HCI_CMD_READ_CON_ACCT_TOUT_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Connection_Accept_Timeout");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);		
			}
			break;

		case HCI_CMD_WRITE_CON_ACCEPT_TOUT:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Write_Connection_Accept_Timeout");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}
				
				if(nPacketLen < HCI_CMD_WRITE_CON_ACC_TOUT_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Write_Connection_Accept_Timeout");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Conn_Accept_Timeout
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Conn_Accept_Timeout"),
					*((PUSHORT)&pPacket[3]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_READ_PAGE_TIMEOUT:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Page_Timeout");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 5)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Page_Timeout
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Page_Timeout"),
						*((PUSHORT)&pPacket[3]));

					break;
				}
				
				if(nPacketLen < HCI_CMD_READ_PAGE_TIMEOUT_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Page_Timeout");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);		
			}
			break;

		case HCI_CMD_WRITE_PAGE_TIMEOUT:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Write_Page_Timeout");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}
				
				if(nPacketLen < HCI_CMD_WRITE_PAGE_TIMEOUT_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Write_Page_Timeout");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Page_Timeout
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Page_Timeout"),
					*((PUSHORT)&pPacket[3]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_READ_SCAN_ENABLE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Scan_Enable");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 4)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Scan_Enable
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Scan_Enable"),
						pPacket[3]);

					break;
				}
				
				if(nPacketLen < HCI_CMD_READ_SCAN_ENABLE_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Scan_Enable");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);		
			}
			break;

		case HCI_CMD_WRITE_SCAN_ENABLE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Write_Scan_Enable");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}
				
				if(nPacketLen < HCI_CMD_WRITE_SCAN_ENABLE_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Write_Scan_Enable");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Scan_Enable
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Scan_Enable"),
					pPacket[3]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_READ_PAGE_SCAN_ACTIVITY:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Page_Scan_Activity");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 7)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Page_Scan_Interval
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Page_Scan_Interval"),
						*((PUSHORT)&pPacket[3]));

					// Page_Scan_Window
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Page_Scan_Window"),
						*((PUSHORT)&pPacket[5]));

					break;
				}
				
				if(nPacketLen < HCI_CMD_READ_PAGE_SCAN_ACT_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Page_Scan_Activity");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);		
			}
			break;

		case HCI_CMD_WRITE_PAGE_SCAN_ACTIVTY:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Write_Page_Scan_Activity");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}
				
				if(nPacketLen < HCI_CMD_WRITE_PAGE_SCAN_ACT_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Write_Page_Scan_Activity");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Page_Scan_Interval
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Page_Scan_Interval"),
					*((PUSHORT)&pPacket[3]));

				// Page_Scan_Window
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Page_Scan_Window"),
					*((PUSHORT)&pPacket[5]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_READ_INQRY_SCAN_ACTIVTY:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Inquiry_Scan_Activity");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 7)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Inquiry_Scan_Interval
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Inquiry_Scan_Interval"),
						*((PUSHORT)&pPacket[3]));

					// Inquiry_Scan_Window
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Inquiry_Scan_Window"),
						*((PUSHORT)&pPacket[5]));

					break;
				}
				
				if(nPacketLen < HCI_CMD_READ_INQY_SCAN_ACT_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Inquiry_Scan_Activity");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);		
			}
			break;

		case HCI_CMD_WRITE_INQ_SCAN_ACTIVTY:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Write_Inquiry_Scan_Activity");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}
				
				if(nPacketLen < HCI_CMD_WRITE_INQ_SCAN_ACTY_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Write_Inquiry_Scan_Activity");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Inquiry_Scan_Interval
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Inquiry_Scan_Interval"),
					*((PUSHORT)&pPacket[3]));

				// Inquiry_Scan_Window
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Inquiry_Scan_Window"),
					*((PUSHORT)&pPacket[5]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_READ_AUTH_ENABLE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Authentication_Enable");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 4)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Authentication_Enable
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Authentication_Enable"),
						pPacket[3]);

					break;
				}
				
				if(nPacketLen < HCI_CMD_READ_AUTH_ENABLE_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Authentication_Enable");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);		
			}
			break;

		case HCI_CMD_WRITE_AUTH_ENABLE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Write_Authentication_Enable");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}
				
				if(nPacketLen < HCI_CMD_WRITE_AUTH_ENABLE_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Write_Authentication_Enable");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Authentication_Enable
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Authentication_Enable"),
					pPacket[3]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_READ_ENCRYPTION_MODE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Encryption_Mode");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 4)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Encryption_Mode
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Encryption_Mode"),
						pPacket[3]);

					break;
				}
				
				if(nPacketLen < HCI_CMD_READ_ENCRYPTIN_MODE_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Encryption_Mode");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);		
			}
			break;

		case HCI_CMD_WRITE_ENCRYPTION_MODE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Write_Encryption_Mode");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}
				
				if(nPacketLen < HCI_CMD_WRITE_ENCRYPT_MODE_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Write_Encryption_Mode");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Encryption_Mode
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Encryption_Mode"),
					pPacket[3]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_READ_UNIT_CLASS:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Class_of_Device");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 6)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Class_of_Device
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Class_of_Device"),
						pPacket[3] | (pPacket[4] << 8) | (pPacket[5] << 16));

					break;
				}
				
				if(nPacketLen < HCI_CMD_READ_UNIT_CLASS_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Class_of_Device");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);		
			}
			break;
		
		case HCI_CMD_WRITE_UNIT_CLASS:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Write_Class_of_Device");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}
				
				if(nPacketLen < HCI_CMD_WRITE_UNIT_CLASS_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Write_Class_of_Device");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Class_of_Device
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Class_of_Device"),
					pPacket[3] | (pPacket[4] << 8) | (pPacket[5] << 16));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_READ_VOICE_SETTING:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Voice_Setting");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 5)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Voice_Setting
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Voice_Setting"),
						*((PUSHORT)&pPacket[3]));
					
					break;
				}
				
				if(nPacketLen < HCI_CMD_READ_VOICE_SETTING_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Voice_Setting");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);		
			}
			break;
		
		case HCI_CMD_WRITE_VOICE_SETTING:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Write_Voice_Setting");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}
				
				if(nPacketLen < HCI_CMD_WRITE_VOICE_SETTING_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Write_Voice_Setting");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Voice_Setting
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Voice_Setting"),
					*((PUSHORT)&pPacket[3]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_READ_AUTO_FLUSH_TIMEOUT:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Automatic_Flush_Timeout");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 7)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Connection_Handle
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Connection_Handle"),
						*((PUSHORT)&pPacket[3]));
					
					// Flush_Timeout
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Flush_Timeout"),
						*((PUSHORT)&pPacket[5]));
					
					break;
				}
				
				if(nPacketLen < HCI_CMD_READ_AUTO_FLUSH_TO_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Automatic_Flush_Timeout");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_WRITE_AUTO_FLUSH_TIMEOT:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Write_Automatic_Flush_Timeout");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 5)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Connection_Handle
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Connection_Handle"),
						*((PUSHORT)&pPacket[3]));
					
					break;
				}
				
				if(nPacketLen < HCI_CMD_WRITE_AUTO_FLUSH_TO_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Write_Automatic_Flush_Timeout");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				// Flush_Timeout
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Flush_Timeout"),
					*((PUSHORT)&pPacket[5]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_READ_NUM_BRDCST_RETRANS:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Num_Broadcast_Retrans");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 4)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Num_Broadcast_Retran
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Num_Broadcast_Retran"),
						pPacket[3]);

					break;
				}
				
				if(nPacketLen < HCI_CMD_READ_NUM_BR_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Num_Broadcast_Retransmissions");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);		
			}
			break;
		
		case HCI_CMD_WRITE_NUM_BR:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Write_Num_Broadcast_Retrans");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}
				
				if(nPacketLen < HCI_CMD_WRITE_NUM_BR_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Write_Num_Broadcast_Retransmissions");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Num_Broadcast_Retran
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Num_Broadcast_Retran"),
					pPacket[3]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;
		
		case HCI_CMD_READ_HOLD_MODE_ACTIVITY:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Hold_Mode_Activity");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 4)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Hold_Mode_Activity
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Hold_Mode_Activity"),
						pPacket[3]);

					break;
				}
				
				if(nPacketLen < HCI_CMD_READ_HOLD_MODE_ACT_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Hold_Mode_Activity");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);		
			}
			break;
		
		case HCI_CMD_WRITE_HOLD_MODE_ACTIVTY:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Write_Hold_Mode_Activity");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}
				
				if(nPacketLen < HCI_CMD_WRITE_HOLD_MODE_ACT_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Write_Hold_Mode_Activity");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Hold_Mode_Activity
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Hold_Mode_Activity"),
					pPacket[3]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;
		
		case HCI_CMD_READ_XMIT_LEVEL:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Transmit_Power_Level");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 6)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Connection_Handle
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Connection_Handle"),
						*((PUSHORT)&pPacket[3]));

					// Transmit_Power_Level
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Transmit_Power_Level"),
						pPacket[5]);

					break;
				}
				
				if(nPacketLen < HCI_CMD_READ_XMIT_LEVEL_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Transmit_Power_Level");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				// Type
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Type"),
					pPacket[5]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_READ_SCO_FLOW_CONTROL:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_SCO_Flow_Control_Enable");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 4)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Flow_Control_Enable
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Flow_Control_Enable"),
						pPacket[3]);

					break;
				}
				
				if(nPacketLen < HCI_CMD_READ_SCO_FLOW_CNTRL_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_SCO_Flow_Control_Enable");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);		
			}
			break;
		
		case HCI_CMD_WRITE_SCO_FLOW_CONTROL:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Write_SCO_Flow_Control_Enable");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}
				
				if(nPacketLen < HCI_CMD_WRITE_SCO_FLOW_CTRL_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Write_SCO_Flow_Control_Enable");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// SCO_Flow_Control_Enable
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("SCO_Flow_Control_Enable"),
					pPacket[3]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;
		
		case HCI_CMD_HC2H_FLOW_CONTROL:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Set_HostController_To_Host_Flow_Control");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}
				
				if(nPacketLen < HCI_CMD_HC2H_FLOW_CONTROL_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Set_Host_Controller_To_Host_Flow_Control");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Flow_Control_Enable
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Flow_Control_Enable"),
					pPacket[3]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;
		
		case HCI_CMD_HOST_BUFFER_SIZE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Host_Buffer_Size");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}
				
				if(nPacketLen < HCI_CMD_HOST_BUFFER_SIZE_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Host_Buffer_Size");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Host_ACL_Data_Packet_Length
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Host_ACL_Data_Packet_Length"),
					*((PUSHORT)&pPacket[3]));

				// Host_SCO_Data_Packet_Length:
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Host_SCO_Data_Packet_Length"),
					pPacket[5]);

				// Host_Total_Num_ACL_Data_Packets
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Host_Total_Num_ACL_Data_Packets"),
					*((PUSHORT)&pPacket[6]));

				// Host_Total_Num_SCO_Data_Packets::
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Host_Total_Num_SCO_Data_Packets"),
					*((PUSHORT)&pPacket[8]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;
		
		case HCI_CMD_HOST_NUM_COMPL_PKTS:
			{
				unsigned int nNumHandles, i, j;


				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Host_Number_Of_Completed_Packets");
					break;
				}

				if(bCmdRsp)
				{
					break;
				}
				
				if(nPacketLen < HCI_CMD_HOST_NUM_COMPL_MIN_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Host_Number_Of_Completed_Packets");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Number_Of_Handles

				nNumHandles = pPacket[3];
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Number_Of_Handles"),
					nNumHandles);

				if(nPacketLen < (HCI_CMD_HOST_NUM_COMPL_MIN_LEN + (nNumHandles * 4)))
				{
					// Do not generate ConnHandle/PacketCount pair
					nNumHandles = 0;
				}

				for(i=0; i < nNumHandles; i++)
				{
					j = HCI_CMD_HOST_NUM_COMPL_MIN_LEN + (i * 4);

					// Connection_Handle
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Connection_Handle"),
						*((PUSHORT)&pPacket[j]));

					// Host_Num_Of_Completed_Packets
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Host_Num_Of_Completed_Packets"),
						*((PUSHORT)&pPacket[j+2]));
				}

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_READ_LINK_SUPVIS_TOUT:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Link_Supervision_Timeout");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 7)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Connection_Handle
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Connection_Handle"),
						*((PUSHORT)&pPacket[3]));

					// Link_Supervision_Timeout
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Link_Supervision_Timeout"),
						*((PUSHORT)&pPacket[5]));

					break;
				}

				if(nPacketLen < HCI_CMD_READ_LINK_SUPVIS_TO_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Link_Supervision_Timeout");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_WRITE_LINK_SV_TO:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Write_Link_Supervision_Timeout");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 5)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Connection_Handle
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Connection_Handle"),
						*((PUSHORT)&pPacket[3]));

					break;
				}
				
				if(nPacketLen < HCI_CMD_WRITE_LINK_SV_TO_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Write_Link_Supervision_Timeout");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				// Link_Supervision_Timeout
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Link_Supervision_Timeout"),
					*((PUSHORT)&pPacket[5]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_READ_NUM_SUPPORTED_IAC:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Number_Of_Supported_IAC");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 4)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Num_Support_IAC
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Num_Support_IAC"),
						pPacket[2]);

					break;
				}
				
				if(nPacketLen < HCI_CMD_READ_NUM_SUPP_IAC_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Number_Of_Supported_IAC");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);		
			}
			break;
		
		case HCI_CMD_READ_IAC_LAP:
			{
				unsigned int nNumIAC, i, j;

				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Current_IAC_LAP");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 4)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Num_Current_IAC

					nNumIAC = pPacket[3];
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Num_Current_IAC"),
						nNumIAC);

					if(nPacketLen < (4 + (nNumIAC * 3)))
					{
						// Do not generate ConnHandle/PacketCount pair
						nNumIAC = 0;
					}

					for(i=0; i < nNumIAC; i++)
					{
						j = 4 + (i * 3);

						// IAC_LAP
						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("IAC_LAP"),
							pPacket[j] | (pPacket[j+1] << 8) | (pPacket[j+2] << 16));
					}

					break;
				}
				
				if(nPacketLen < HCI_CMD_READ_IAC_LAP_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Current_IAC_LAP");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);		
			}
			break;
		
		case HCI_CMD_WRITE_IAC_LAP:
			{
				unsigned int nNumIAC, i, j;

				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Write_Current_IAC_LAP");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}
				
				if(nPacketLen < HCI_CMD_WRITE_IAC_LAP_MIN_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Write_Current_IAC_LAP");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Num_Current_IAC

				nNumIAC = pPacket[3];
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Num_Current_IAC"),
					nNumIAC);

				if(nPacketLen < (HCI_CMD_WRITE_IAC_LAP_MIN_LEN + (nNumIAC * 3)))
				{
					// Do not generate ConnHandle/PacketCount pair
					nNumIAC = 0;
				}

				for(i=0; i < nNumIAC; i++)
				{
					j = HCI_CMD_WRITE_IAC_LAP_MIN_LEN + (i * 3);

					// IAC_LAP
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("IAC_LAP"),
						pPacket[j] | (pPacket[j+1] << 8) | (pPacket[j+2] << 16));
				}

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;
		
		case HCI_CMD_READ_PAGE_SCAN_PERIOD:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Page_Scan_Period_Mode");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 4)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Page_Scan_Period_Mode
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Page_Scan_Period_Mode"),
						pPacket[3]);

					break;
				}
				
				if(nPacketLen < HCI_CMD_READ_PAGE_SCAN_PER_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Page_Scan_Period_Mode");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);		
			}
			break;
		
		case HCI_CMD_WRITE_PAGE_SCAN_PERIOD:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Write_Page_Scan_Period_Mode");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}
				
				if(nPacketLen < HCI_CMD_WRITE_PAGE_SCAN_PER_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Write_Page_Scan_Period_Mode");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Page_Scan_Period_Mode
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Page_Scan_Period_Mode"),
					pPacket[3]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;
		
		case HCI_CMD_READ_PAGE_SCAN:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Page_Scan_Mode");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 4)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Page_Scan_Mode
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Page_Scan_Mode"),
						pPacket[3]);

					break;
				}
				
				if(nPacketLen < HCI_CMD_READ_PAGE_SCAN_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Page_Scan_Mode");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);		
			}
			break;
		
		case HCI_CMD_WRITE_PAGE_SCAN:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Write_Page_Scan_Mode");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}
				
				if(nPacketLen < HCI_CMD_WRITE_PAGE_SCAN_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Write_Page_Scan_Mode");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Page_Scan_Mode
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Page_Scan_Mode"),
					pPacket[3]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;
		
		case HCI_CMD_SET_AFH_CLASSIFICATION:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Set_AFH_Classification");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}

				if(nPacketLen < HCI_CMD_SET_AFH_CLASSIFIC_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Set_AFH_Classification");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// classification
				{
					strBuffer.Format("%X %X %X %X %X %X %X %X %X %X",
						pPacket[3], pPacket[4], pPacket[5], pPacket[6], 
						pPacket[7], pPacket[8], pPacket[9], pPacket[10], 
						pPacket[11], pPacket[12]);

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("classification"),
						strBuffer);
				}

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;
		
		case HCI_CMD_READ_INQUIRY_SCAN_TYPE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Inquiry_Scan_Type");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 4)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Scan_Type
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Scan_Type"),
						pPacket[3]);

					break;
				}

				if(nPacketLen < HCI_CMD_READ_INQUIRY_ST_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Inquiry_Scan_Type");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);		
			}
			break;
		
		case HCI_CMD_WRITE_INQUIRY_SCAN_TYPE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Write_Inquiry_Scan_Type");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}

				if(nPacketLen < HCI_CMD_WRITE_INQUIRY_ST_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Write_Inquiry_Scan_Type");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Inquiry_Scan_Type
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Inquiry_Scan_Type"),
					pPacket[3]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;
		
		case HCI_CMD_READ_INQUIRY_MODE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Inquiry_Mode");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 4)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Inquiry_Mode
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Inquiry_Mode"),
						pPacket[3]);

					break;
				}

				if(nPacketLen < HCI_CMD_READ_INQUIRY_MODE_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Inquiry_Mode");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);		
			}
			break;
		
		case HCI_CMD_WRITE_INQUIRY_MODE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Write_Inquiry_Mode");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}

				if(nPacketLen < HCI_CMD_WRITE_INQUIRY_MODE_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Write_Inquiry_Mode");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Inquiry_Mode
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Inquiry_Mode"),
					pPacket[3]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;
		
		case HCI_CMD_READ_PAGE_SCAN_TYPE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Page_Scan_Type");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 4)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Scan_Type
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Scan_Type"),
						pPacket[3]);

					break;
				}
				
				if(nPacketLen < HCI_CMD_READ_PAGE_SCAN_TYPE_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Page_Scan_Type");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);		
			}
			break;
		
		case HCI_CMD_WRITE_PAGE_SCAN_TYPE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Write_Page_Scan_Type");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}

				if(nPacketLen < HCI_CMD_WRITE_PAGE_ST_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Write_Page_Scan_Type");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Page_Scan_Type
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Page_Scan_Type"),
					pPacket[3]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;
		
		case HCI_CMD_READ_AFH_ASSESSMENT:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_AFH_Assessment");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 4)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Assessment_Mode
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Assessment_Mode"),
						pPacket[3]);

					break;
				}
				
				if(nPacketLen < HCI_CMD_READ_AFH_ASSESSMENT_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_AFH_Assessment");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);		
			}
			break;

		case HCI_CMD_WRITE_AFH_ASSESSMENT:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Write_AFH_Assessment");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}

				if(nPacketLen < HCI_CMD_WRITE_AFH_ASSESSMNT_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Write_AFH_Assessment");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Assessment_Mode
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Assessment_Mode"),
					pPacket[3]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

			// Core Spec 4.0 Update (May 2011)

		case HCI_CMD_READ_EXT_INQUIRY_RESP:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Extended_Inquiry_Response");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 4)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// FEC_Required
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("FEC_Required"),
						pPacket[3]);

					break;
				}

				if(nPacketLen < 3)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Extended_Inquiry_Response");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);				
			}
			break;		
		
		case HCI_CMD_WRITE_EXT_INQUIRY_RESP:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Write_Extended_Inquiry_Response");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}

				if(nPacketLen < 4)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Write_Extended_Inquiry_Response");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);				
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// FEC_Required
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("FEC_Required"),
					pPacket[3]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;		
		
		case HCI_CMD_REFRESH_ENC_KEY:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Refresh_Encryption_Key");
					break;
				}

				if(bCmdRsp)
				{
					break;
				}

				if(nPacketLen < 5)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Refresh_Encryption_Key");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);				
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;	

		case HCI_CMD_READ_SIMPLE_PAIR_MODE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Simple_Pairing_Mode");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 4)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Simple_Pairing_Mode
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Simple_Pairing_Mode"),
						pPacket[3]);

					break;
				}

				if(nPacketLen < 3)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Simple_Pairing_Mode");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);								
			}
			break;	

		case HCI_CMD_WRITE_SIMPLE_PAIR_MODE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Write_Simple_Pairing_Mode");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}

				if(nPacketLen < 4)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Write_Simple_Pairing_Mode");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);				
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Simple_Pairing_Mode
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Simple_Pairing_Mode"),
					pPacket[3]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;		

		case HCI_CMD_READ_LOCAL_OOB_DATA:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Local_OOB_Data");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 35)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// C
					GenerateCommonBlock(BLOCK_DATA, &pPacket[3],
						strInfoCode, 16, _T("C"));

					// R
					GenerateCommonBlock(BLOCK_DATA, &pPacket[19],
						strInfoCode, 16, _T("R"));

					break;
				}

				if(nPacketLen < 3)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Local_OOB_Data");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);								
			}
			break;	

		case HCI_CMD_READ_INQRSP_TPOW_LEVEL:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Inquiry_Response_Transmit_Power_Level");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 4)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// TX Power
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("TX Power"),
						pPacket[3]);

					break;
				}

				if(nPacketLen < 3)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Inquiry_Response_Transmit_Power_Level");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);								
			}
			break;	

		case HCI_CMD_WRITE_INQRSP_TPOW_LEVEL:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Write_Inquiry_Transmit_Power_Level");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}

				if(nPacketLen < 4)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Write_Inquiry_Transmit_Power_Level");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);				
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// TX Power
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("TX Power"),
					pPacket[3]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;	

		case HCI_CMD_SEND_KEYPRESS_NOTIFIC:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Send_Keypress_Notification");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 9)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// BD_ADDR
					GenerateCommonBlock(BT_BDADDR, &pPacket[3], strInfoCode);

					break;
				}
				
				if(nPacketLen < 10)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Send_Keypress_Notification");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// BD_ADDR
				GenerateCommonBlock(BT_BDADDR, &pPacket[3], strInfoCode);

				// Notification_Type
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Notification_Type"),
					pPacket[9]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_READ_DEF_ERRDATA_REP:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Default_Erroneous_Data_Reporting");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 4)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Erroneous_Data_Reporting
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Erroneous_Data_Reporting"),
						pPacket[3]);

					break;
				}

				if(nPacketLen < 3)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Default_Erroneous_Data_Reporting");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);								
			}
			break;	

		case HCI_CMD_WRITE_DEF_ERRDATA_REP:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Write_Default_Erroneous_Data_Reporting");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}

				if(nPacketLen < 4)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Write_Default_Erroneous_Data_Reporting");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);				
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Erroneous_Data_Reporting
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Erroneous_Data_Reporting"),
					pPacket[3]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;	

		case HCI_CMD_ENHANCED_FLUSH:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Enhanced_Flush");
					break;
				}

				if(bCmdRsp)
				{
					break;
				}

				if(nPacketLen < 6)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Enhanced_Flush");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);				
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Handle"),
					*((PUSHORT)&pPacket[3]));

				// Packet_Type
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Packet_Type"),
					pPacket[5]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;	

		case HCI_CMD_READ_LOG_ACCP_TIMEOUT:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Logical_Link_Accept_Timeout");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 5)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Logical_Link_Accept_Timeout
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Logical_Link_Accept_Timeout"),
					*((PUSHORT)&pPacket[3]));

					break;
				}

				if(nPacketLen < 3)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Logical_Link_Accept_Timeout");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);								
			}
			break;	

		case HCI_CMD_WRITE_LOG_ACCP_TIMEOUT:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Write_Logical_Link_Accept_Timeout");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}

				if(nPacketLen < 5)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Write_Logical_Link_Accept_Timeout");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);								
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Logical_Link_Accept_Timeout
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Logical_Link_Accept_Timeout"),
					*((PUSHORT)&pPacket[3]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;	

		case HCI_CMD_SETEVNT_MSK_PAGE2:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Set_Event_Mask_Page_2");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}

				if(nPacketLen < 11)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Set_Event_Mask_Page_2");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);								
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Event_Mask_Page_2
				GenerateCommonBlock(BLOCK_DATA, &pPacket[3], 
					strInfoCode, 8, _T("Event_Mask_Page_2"));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;	

		case HCI_CMD_READ_LOCATION_DATA:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Location_Data");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 7)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Location_Domain_Aware
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Location_Domain_Aware"),
						pPacket[3]);

					// Location_Domain
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Location_Domain"),
						pPacket[4]);

					// Location_Domain Options
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Location_Domain Options"),
						pPacket[5]);

					// Location_Options
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Location_Options"),
						pPacket[6]);

					break;
				}

				if(nPacketLen < 3)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Location_Data");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);								
			}
			break;	

		case HCI_CMD_WRITE_LOCATION_DATA:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Write_Location_Data");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}

				if(nPacketLen < 7)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Write_Location_Data");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);								
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Location_Domain_Aware
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Location_Domain_Aware"),
					pPacket[3]);

				// Location_Domain
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Location_Domain"),
					pPacket[4]);

				// Location_Domain Options
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Location_Domain Options"),
					pPacket[5]);

				// Location_Options
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Location_Options"),
					pPacket[6]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;	

		case HCI_CMD_READ_FLOW_CONTROL_MODE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Flow_Control_Mode");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 4)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Flow_Control_Mode
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Flow_Control_Mode"),
						pPacket[3]);

					break;
				}

				if(nPacketLen < 3)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Flow_Control_Mode");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);												
			}
			break;	

		case HCI_CMD_WRITE_FLOW_CONTROL_MODE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Write_Flow_Control_Mode");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}

				if(nPacketLen < 4)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Write_Flow_Control_Mode");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);								
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Flow_Control_Mode
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Flow_Control_Mode"),
					pPacket[3]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;	

		case HCI_CMD_READ_ENH_XMIT_POWLVL:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Enhance_Transmit_Power_Level");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 8)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Connection_Handle
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Connection_Handle"),
						*((PUSHORT)&pPacket[3]));

					// Transmit_Power_Level_GFSK
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Transmit_Power_Level_GFSK"),
						pPacket[5]);

					// Transmit_Power_Level_DQPSK
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Transmit_Power_Level_DQPSK"),
						pPacket[6]);

					// Transmit_Power_Level_8DPSK
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Transmit_Power_Level_8DPSK"),
						pPacket[7]);

					break;
				}

				if(nPacketLen < 6)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Enhance_Transmit_Power_Level");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);								
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				// Type
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Type"),
					pPacket[5]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;	

		case HCI_CMD_READ_BSTEFF_FLSH_TO:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Best_Effort_Flush_Timeout");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 7)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Best_Effort_Flush_Timeout
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Best_Effort_Flush_Timeout"),
						*((PULONG)&pPacket[3]));

					break;
				}

				if(nPacketLen < 5)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Best_Effort_Flush_Timeout");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);								
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Logical_Link_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Logical_Link_Handle"),
					*((PUSHORT)&pPacket[3]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;	

		case HCI_CMD_WRITE_BSTEFF_FLSH_TO:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Write_Best_Effort_Flush_Timeout");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}

				if(nPacketLen < 9)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Write_Best_Effort_Flush_Timeout");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);								
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Logical_Link_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Logical_Link_Handle"),
					*((PUSHORT)&pPacket[3]));

				// Best_Effort_Flush_Timeout
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Best_Effort_Flush_Timeout"),
					*((PULONG)&pPacket[5]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;	

		case HCI_CMD_SHORT_RANGE_MODE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Short_Range_Mode");
					break;
				}

				if(bCmdRsp)
				{
					break;
				}

				if(nPacketLen < 5)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Short_Range_Mode");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);								
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Physical_Link_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Physical_Link_Handle"),
					pPacket[3]);

				// Short_Range_Mode
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Short_Range_Mode"),
					pPacket[4]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;	

		case HCI_CMD_READ_LE_HOST_SUPPORT:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_LE_Host_Support");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 5)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// LE_Supported_Host
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("LE_Supported_Host"),
						pPacket[3]);

					// Simultaneous_LE_Host
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Simultaneous_LE_Host"),
						pPacket[4]);

					break;
				}

				if(nPacketLen < 3)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_LE_Host_Support");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);												
			}
			break;	

		case HCI_CMD_WRITE_LE_HOST_SUPPORT:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Write_LE_Host_Support");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}

				if(nPacketLen < 5)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Write_LE_Host_Support");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);								
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// LE_Supported_Host
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("LE_Supported_Host"),
					pPacket[3]);

				// Simultaneous_LE_Host
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Simultaneous_LE_Host"),
					pPacket[4]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;	

			// Informational Parameters

		case HCI_CMD_READ_LOCAL_VER:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Local_Version_Info");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 11)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// HCI_Version
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("HCI_Version"),
						pPacket[3]);

					// HCI_Revision
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("HCI_Revision"),
						*((PUSHORT)&pPacket[4]));

					// LMP_Version
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("LMP_Version"),
						pPacket[6]);

					// Manufacturer_Name
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Manufacturer_Name"),
						*((PUSHORT)&pPacket[7]));

					// LMP_Subversion
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("LMP_Subversion"),
						*((PUSHORT)&pPacket[9]));

					break;
				}

				if(nPacketLen < HCI_CMD_READ_LOCAL_VER_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Local_Version_Information");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);		
			}
			break;
		
		case HCI_CMD_READ_LOCAL_COMMANDS:
			{
				CString strTemp;

				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Local_Supported_Commands");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 67)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Commands
					{
						for(int i=0; i < 64; i++)
						{
							strTemp.Format("%X ", pPacket[3+i]);

							strBuffer += strTemp;
						}

						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("Supported Commands"),
							strBuffer);
					}

					break;
				}

				if(nPacketLen < HCI_CMD_READ_LOCAL_COMMANDS_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Local_Supported_Commands");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);		
			}
			break;
		
		case HCI_CMD_READ_LOCAL_FEATURES:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Local_Supported_Features");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 11)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);


					// LMP_Features
					{
						strBuffer.Format("%X %X %X %X %X %X %X %X",
							pPacket[3], pPacket[4], pPacket[5], pPacket[6], 
							pPacket[7], pPacket[8], pPacket[9], pPacket[10]);

						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("LMP_Features"),
							strBuffer);
					}

					break;
				}

				if(nPacketLen < HCI_CMD_READ_LOCAL_FEATURES_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Local_Supported_Features");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);		
			}
			break;
		
		case HCI_CMD_READ_LOCAL_EXT_FEATURES:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Local_Extended_Features");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 5)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Page_Number
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Page_Number"),
						pPacket[3]);

					// Max_Page
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Max_Page"),
						pPacket[4]);

					break;
				}

				if(nPacketLen < HCI_CMD_READ_LOCAL_EXT_FT_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Local_Extended_Features");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Page_Number
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Page_Number"),
					pPacket[3]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;
		
		case HCI_CMD_READ_BUFFER_SIZE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Buffer_Size");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 10)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Max_ACL_Packet_Size
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Max_ACL_Packet_Size"),
						*((PUSHORT)&pPacket[3]));

					// MAX_SCO_Packet_Size
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("MAX_SCO_Packet_Size"),
						pPacket[5]);

					// Max_ACL_Packets
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Max_ACL_Packets"),
						*((PUSHORT)&pPacket[6]));

					// Max_SCO_Packets
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Max_SCO_Packets"),
						*((PUSHORT)&pPacket[8]));

					break;
				}

				if(nPacketLen < HCI_CMD_READ_BUFFER_SIZE_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Buffer_Size");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);		
			}
			break;
		
		case HCI_CMD_READ_COUNTRY_CODE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Country_Code");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 4)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Country_Code
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Country_Code"),
						pPacket[3]);

					break;
				}

				if(nPacketLen < HCI_CMD_READ_COUNTRY_CODE_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Country_Code");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);		
			}
			break;
		
		case HCI_CMD_READ_BDADDR:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_BD_ADDR");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 9)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// BD_ADDR
					GenerateCommonBlock(BT_BDADDR, &pPacket[3], strInfoCode);

					break;
				}

				if(nPacketLen < HCI_CMD_READ_BDADDR_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_BD_ADDR");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);		
			}
			break;

			// Core Spec 4.0 Update (May 2011)

		case HCI_CMD_REDA_DATABLOCK_SIZE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Data_Block_Size");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 9)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Max_ACL_Data_Packet_Length
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Max_ACL_Data_Packet_Length"),
						*((PUSHORT)&pPacket[3]));

					// Data_Block_Length
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Data_Block_Length"),
						*((PUSHORT)&pPacket[5]));

					// Total_Num_Data_Blocks
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Total_Num_Data_Blocks"),
						*((PUSHORT)&pPacket[7]));

					break;
				}

				if(nPacketLen < 3)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Data_Block_Size");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);				
			}
			break;

			// Status Parameters
		
		case HCI_CMD_READ_FAILED_CONTCT_CNTR:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Failed_Contact_Counter");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 7)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Connection_Handle
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Connection_Handle"),
						*((PUSHORT)&pPacket[3]));

					// Counter
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Counter"),
						*((PUSHORT)&pPacket[5]));

					break;
				}

				if(nPacketLen < HCI_CMD_READ_FAILED_CTC_CTR_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Failed_Contact_Counter");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;
		
		case HCI_CMD_RESET_FAILED_CTACT_CNTR:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Reset_Failed_Contact_Counter");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 5)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Connection_Handle
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Connection_Handle"),
						*((PUSHORT)&pPacket[3]));

					break;
				}
				
				if(nPacketLen < HCI_CMD_RESET_FAILED_CT_CRR_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Reset_Failed_Contact_Counter");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;
		
		case HCI_CMD_READ_LINK_QUALITY:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Get_Link_Quality");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 6)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Connection_Handle
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Connection_Handle"),
						*((PUSHORT)&pPacket[3]));

					// Quality
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Quality"),
						pPacket[5]);

					break;
				}
				
				if(nPacketLen < HCI_CMD_READ_LINK_QUALITY_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Get_Link_Quality");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;
		
		case HCI_CMD_READ_RSSI:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_RSSI");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 6)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Connection_Handle
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Connection_Handle"),
						*((PUSHORT)&pPacket[3]));

					// rssi
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("rssi"),
						pPacket[5]);

					break;
				}
				
				if(nPacketLen < HCI_CMD_READ_RSSI_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_RSSI");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;
		
		case HCI_CMD_READ_AFH_CHANNEL_MAP:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_AFH_Channel_Map");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 6)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Connection_Handle
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Connection_Handle"),
						*((PUSHORT)&pPacket[3]));

					// AFH Mode
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("AFH Mode"),
						pPacket[5]);

					break;
				}
				
				if(nPacketLen < HCI_CMD_READ_AFH_CHANNL_MAP_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_AFH_Channel_Map");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;
		
		case HCI_CMD_READ_CLOCK:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Clock");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 11)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Connection_Handle
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Connection_Handle"),
						*((PUSHORT)&pPacket[3]));

					// Clock
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Clock"),
						*((PULONG)&pPacket[5]));

					// Accuracy
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Accuracy"),
						*((PUSHORT)&pPacket[9]));

					break;
				}
				
				if(nPacketLen < HCI_CMD_READ_CLOCK_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Clock");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				// Clock
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Clock"),
					pPacket[5]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

			// Core Spec 4.0 Update (May 2011)

		case HCI_CMD_READ_ENC_KEYSIZE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Encryption_Key_Size");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 6)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Connection_Handle
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Connection_Handle"),
						*((PUSHORT)&pPacket[3]));

					// Key_Size
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Key_Size"),
						pPacket[5]);

					break;
				}
				
				if(nPacketLen < 5)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Encryption_Key_Size");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;			
		
		case HCI_CMD_READ_LOCAL_AMP_INFO:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Local_AMP_Info");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 33)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// AMP_Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("AMP_Status"),
						pPacket[3]);

					// Total_Bandwidth
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Total_Bandwidth"),
						*((PULONG)&pPacket[4]));

					// Max_Guaranteed_Bandwidth
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Max_Guaranteed_Bandwidth"),
						*((PULONG)&pPacket[8]));

					// Min_Latency
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Min_Latency"),
						*((PULONG)&pPacket[12]));

					// Max_PDU_Size
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Max_PDU_Size"),
						*((PULONG)&pPacket[16]));

					// Controller_Type
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Controller_Type"),
						pPacket[20]);

					// PAL_Capabilities
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("PAL_Capabilities"),
						*((PUSHORT)&pPacket[21]));

					// Max_AMP_ASSOC_Length
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Max_AMP_ASSOC_Length"),
						*((PUSHORT)&pPacket[23]));

					// Max_Flush_Timeout
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Max_Flush_Timeout"),
						*((PULONG)&pPacket[25]));

					// Best_Effort_Flush_Timeout
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Best_Effort_Flush_Timeout"),
						*((PULONG)&pPacket[29]));

					break;
				}
				
				if(nPacketLen < 3)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Local_AMP_Info");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
			}
			break;	

		case HCI_CMD_READ_LOCAL_AMP_ASSOC:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Local_AMP_ASSOC");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 6)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Physical_Link_Handle
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Physical_Link_Handle"),
						pPacket[3]);

					// AMP_ASSOC_Remaining_Length
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("AMP_ASSOC_Remaining_Length"),
						*((PUSHORT)&pPacket[4]));

					break;
				}
				
				if(nPacketLen < 8)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Local_AMP_ASSOC");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Physical_Link_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Physical_Link_Handle"),
					pPacket[3]);

				// Length_So_Far
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Length_So_Far"),
					*((PUSHORT)&pPacket[4]));

				// AMP_ASSOC_Length
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("AMP_ASSOC_Length"),
					*((PUSHORT)&pPacket[6]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;	

		case HCI_CMD_WRITE_REM_AMP_ASSOC:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Write_Remote_AMP_ASSOC");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 4)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Physical_Link_Handle
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Physical_Link_Handle"),
						pPacket[3]);

					break;
				}
				
				if(nPacketLen < 8)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Write_Remote_AMP_ASSOC");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Physical_Link_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Physical_Link_Handle"),
					pPacket[3]);

				// Length_So_Far
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Length_So_Far"),
					*((PUSHORT)&pPacket[4]));

				// AMP_ASSOC_Remaining_Length
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("AMP_ASSOC_Remaining_Length"),
					*((PUSHORT)&pPacket[6]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;	

			// Testing Commands

		case HCI_CMD_READ_LOOPBACK_MODE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Loopback_Mode");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 4)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Loopback_Mode
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Loopback_Mode"),
						pPacket[3]);

					break;
				}
				
				if(nPacketLen < HCI_CMD_READ_LOOPBACK_MODE_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Read_Loopback_Mode");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);		
			}
			break;
		
		case HCI_CMD_WRITE_LOOPBACK_MODE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Write_Loopback_Mode");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}
				
				if(nPacketLen < HCI_CMD_WRITE_LOOPBACK_MODE_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Write_Loopback_Mode");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Loopback_Mode
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Loopback_Mode"),
					pPacket[3]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_ENABLE_UNIT_UNDER_TEST:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Enable_Device_Under_Test_Mode");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}
				
				if(nPacketLen < HCI_CMD_ENABLE_UNIT_UNDTEST_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Enable_Device_Under_Test_Mode");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);		
			}
			break;

			// Core Spec 4.0 Update (May 2011)
		
		case HCI_CMD_WRITE_SMPAIR_DEBUG_MODE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Write_Simple_Pairing_Debug_Mode");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}
				
				if(nPacketLen < 4)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Write_Simple_Pairing_Debug_Mode");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Simple_Pairing_Debug_Mode
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Simple_Pairing_Debug_Mode"),
					pPacket[3]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_ENABLE_AMP_RECEIVER_REP:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Enable_AMP_Receiver_Reports");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}
				
				if(nPacketLen < 5)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : Enable_AMP_Receiver_Reports");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Enable
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Enable"),
					pPacket[3]);

				// Interval
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Interval"),
					pPacket[4]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_CMD_AMP_TEST_END:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("AMP_Test_End");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}
				
				if(nPacketLen < 3)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : AMP_Test_End");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);				
			}
			break;

		case HCI_CMD_AMP_TEST:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("AMP_Test");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}
				
				if(nPacketLen < 4)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : AMP_Test");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Test_Parameters
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Test_Parameters"),
					pPacket[3]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

			// LE Controller Commands (Core Spec 4.0 Update)

		case HCI_LE_CMD_SET_EVENT_MASK:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("LE_Set_Event_Mask");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}
				
				if(nPacketLen < 11)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : LE_Set_Event_Mask");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// LE_Event_Mask
				GenerateCommonBlock(BLOCK_DATA, &pPacket[3],
					strInfoCode, 8, _T("LE_Event_Mask"));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_LE_CMD_READ_BUFF_SIZE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("LE_Read_Buffer_Size");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 6)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// HC_LE_Data_Packet_Length
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("HC_LE_Data_Packet_Length"),
					*((PUSHORT)&pPacket[3]));

					// HC_Total_Num_LE_Data_Packets
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("HC_Total_Num_LE_Data_Packets"),
						pPacket[5]);

					break;
				}
				
				if(nPacketLen < 3)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : LE_Read_Buffer_Size");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);				
			}
			break;

		case HCI_LE_CMD_READ_LOC_SUP_FEAT:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("LE_Read_Local_Supported_Features");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 11)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// LE_Features
					GenerateCommonBlock(BLOCK_DATA, &pPacket[3],
						strInfoCode, 8, _T("LE_Features"));

					break;
				}
				
				if(nPacketLen < 3)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : LE_Read_Local_Supported_Features");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);				
			}
			break;

		case HCI_LE_CMD_SET_RANDOM_ACCESS:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("LE_Set_Random_Address");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}
				
				if(nPacketLen < 9)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : LE_Set_Random_Address");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Random_Addess
				GenerateCommonBlock(BT_BDADDR, &pPacket[3], strInfoCode);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_LE_CMD_SET_ADVT_PARAMS:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("LE_Set_Advertising_Parameters");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}
				
				if(nPacketLen < 18)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : LE_Set_Advertising_Parameters");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Advertising_Interval_Min
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Advertising_Interval_Min"),
					*((PUSHORT)&pPacket[3]));

				// Advertising_Interval_Max
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Advertising_Interval_Max"),
					*((PUSHORT)&pPacket[5]));

				// Advertising_Type
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Advertising_Type"),
					pPacket[7]);

				// Own_Address_Type
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Own_Address_Type"),
					pPacket[8]);

				// Direct_Address_Type
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Direct_Address_Type"),
					pPacket[9]);

				// Direct_Address
				GenerateCommonBlock(BT_BDADDR, &pPacket[10], strInfoCode);

				// Advertising_Channel_Map
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Advertising_Channel_Map"),
					pPacket[16]);

				// Advertising_Filter_Policy
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Advertising_Filter_Policy"),
					pPacket[17]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_LE_CMD_READ_ADV_TX_POW:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("LE_Read_Advertising_Channel_Tx_Power");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 4)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Transmit_Power_Level
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Transmit_Power_Level"),
						pPacket[3]);

					break;
				}
				
				if(nPacketLen < 3)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : LE_Read_Advertising_Channel_Tx_Power");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);				
			}
			break;

		case HCI_LE_CMD_SET_ADV_DATA:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("LE_Set_Advertising_Data");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}
				
				if(nPacketLen < 35)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : LE_Set_Advertising_Data");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Advertising_Data_Length
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Advertising_Data_Length"),
					pPacket[3]);

				// Advertising_Data
				GenerateCommonBlock(BLOCK_DATA, &pPacket[4],
					strInfoCode, 31, _T("Advertising_Data"));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_LE_CMD_SET_SCANRESP_DATA:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("LE_Set_Scan_Response_Data");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}
				
				if(nPacketLen < 35)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : LE_Set_Scan_Response_Data");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Scan_Response_Data_Length
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Scan_Response_Data_Length"),
					pPacket[3]);

				// Scan_Response_Data
				GenerateCommonBlock(BLOCK_DATA, &pPacket[4],
					strInfoCode, 31, _T("Scan_Response_Data"));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_LE_CMD_SET_ADVT_ENABLE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("LE_Set_Advertise_Enable");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}
				
				if(nPacketLen < 4)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : LE_Set_Advertise_Enable");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Advertising_Enable
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Advertising_Enable"),
					pPacket[3]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_LE_CMD_SET_SCAN_PARAMS:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("LE_Set_Scan_Parameters");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}
				
				if(nPacketLen < 10)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : LE_Set_Scan_Parameters");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// LE_Scan_Type
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("LE_Scan_Type"),
					pPacket[3]);

				// LE_Scan_Interval
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("LE_Scan_Interval"),
					*((PUSHORT)&pPacket[4]));

				// LE_Scan_Window
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("LE_Scan_Window"),
					*((PUSHORT)&pPacket[6]));

				// Own_Address_Type
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Own_Address_Type"),
					pPacket[8]);

				// Scanning_Filter_Policy
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Scanning_Filter_Policy"),
					pPacket[9]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_LE_CMD_SET_SCAN_ENABLE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("LE_Set_Scan_Enable");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}
				
				if(nPacketLen < 5)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : LE_Set_Scan_Enable");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// LE_Scan_Enable
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("LE_Scan_Enable"),
					pPacket[3]);

				// Filter_Duplicates
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Filter_Duplicates"),
					pPacket[4]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_LE_CMD_CREATE_CONNECT:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("LE_Create_Connection");
					break;
				}

				if(bCmdRsp)
				{
					break;
				}
				
				if(nPacketLen < 28)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : LE_Create_Connection");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// LE_Scan_Interval
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("LE_Scan_Interval"),
					*((PUSHORT)&pPacket[3]));

				// LE_Scan_Window
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("LE_Scan_Window"),
					*((PUSHORT)&pPacket[5]));

				// Initiator_Filter_Policy
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Initiator_Filter_Policy"),
					pPacket[7]);

				// Peer_Address_Type
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Peer_Address_Type"),
					pPacket[8]);

				/// Peer_Address
				GenerateCommonBlock(BT_BDADDR, &pPacket[9], strInfoCode);

				// Own_Address_Type
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Own_Address_Type"),
					pPacket[15]);

				// Conn_Interval_Min
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Conn_Interval_Min"),
					*((PUSHORT)&pPacket[16]));

				// Conn_Interval_Max
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Conn_Interval_Max"),
					*((PUSHORT)&pPacket[18]));

				// Conn_Latency
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Conn_Latency"),
					*((PUSHORT)&pPacket[20]));

				// Supervision_Timeout
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Supervision_Timeout"),
					*((PUSHORT)&pPacket[22]));

				// Minimum_CE_Length
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Minimum_CE_Length"),
					*((PUSHORT)&pPacket[24]));

				// Maximum_CE_Length
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Maximum_CE_Length"),
					*((PUSHORT)&pPacket[26]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_LE_CMD_CREATE_CONN_CANCEL:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("LE_Create_Connection_Cancel");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}
				
				if(nPacketLen < 3)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : LE_Create_Connection_Cancel");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);				
			}
			break;

		case HCI_LE_CMD_READ_WHITEL_SIZE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("LE_Read_White_List_Size");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 4)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// White_List_Size
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("White_List_Size"),
						pPacket[3]);

					break;
				}
				
				if(nPacketLen < 3)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : LE_Read_White_List_Size");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);				
			}
			break;

		case HCI_LE_CMD_CLEAR_WHITEL_SIZE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("LE_Clear_White_List");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}
				
				if(nPacketLen < 3)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : LE_Clear_White_List");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);				
			}
			break;

		case HCI_LE_CMD_ADD_DEV_TO_WL:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("LE_Add_Device_To_White_List");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}
				
				if(nPacketLen < 10)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : LE_Add_Device_To_White_List");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Address_Type:
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Address_Type"),
					pPacket[3]);

				// Address
				GenerateCommonBlock(BT_BDADDR, &pPacket[4], strInfoCode);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_LE_CMD_REM_DEV_FROM_WL:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("LE_Remove_Device_From_White_List");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}
				
				if(nPacketLen < 10)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : LE_Remove_Device_From_White_List");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Address_Type:
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Address_Type"),
					pPacket[3]);

				// Address
				GenerateCommonBlock(BT_BDADDR, &pPacket[4], strInfoCode);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_LE_CMD_CONN_UPDATE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("LE_Connection_Update");
					break;
				}

				if(bCmdRsp)
				{
					break;
				}
				
				if(nPacketLen < 17)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : LE_Connection_Update");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				// Conn_Interval_Min
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Conn_Interval_Min"),
					*((PUSHORT)&pPacket[5]));

				// Conn_Interval_Max
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Conn_Interval_Max"),
					*((PUSHORT)&pPacket[7]));

				// Conn_Latency
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Conn_Latency"),
					*((PUSHORT)&pPacket[9]));

				// Supervision_Timeout
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Supervision_Timeout"),
					*((PUSHORT)&pPacket[11]));

				// Minimum_CE_Length
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Minimum_CE_Length"),
					*((PUSHORT)&pPacket[13]));

				// Maximum_CE_Length
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Maximum_CE_Length"),
					*((PUSHORT)&pPacket[15]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_LE_CMD_SET_HCHAN_CLASS:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("LE_Set_Host_Channel_Classification");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}
				
				if(nPacketLen < 8)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : LE_Set_Host_Channel_Classification");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// LE_Channel_Map
				GenerateCommonBlock(BLOCK_DATA, &pPacket[3], strInfoCode,
					5, _T("LE_Channel_Map"));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_LE_CMD_READ_CHAN_MAP:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("LE_Read_Channel_Map");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 10)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Connection_Handle
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Connection_Handle"),
						*((PUSHORT)&pPacket[3]));

					// LE_Channel_Map
					GenerateCommonBlock(BLOCK_DATA, &pPacket[5], strInfoCode,
						5, _T("LE_Channel_Map"));

					break;
				}
				
				if(nPacketLen < 5)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : LE_Read_Channel_Map");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_LE_CMD_READ_REMUSED_FEAT:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("LE_Read_Remote_Used_Features");
					break;
				}

				if(bCmdRsp)
				{
					break;
				}
				
				if(nPacketLen < 5)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : LE_Read_Remote_Used_Features");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_LE_CMD_ENCRYPT:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("LE_Encrypt");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 19)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Encrypted_Data
					GenerateCommonBlock(BLOCK_DATA, &pPacket[3], strInfoCode,
						16, _T("Encrypted_Data"));

					break;
				}
				
				if(nPacketLen < 35)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : LE_Encrypt");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Key
				GenerateCommonBlock(BLOCK_DATA, &pPacket[3], strInfoCode,
					16, _T("Key"));

				// Plaintext_Data
				GenerateCommonBlock(BLOCK_DATA, &pPacket[19], strInfoCode,
					16, _T("Plaintext_Data"));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_LE_CMD_RAND:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("LE_Rand");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 11)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Random_Number
					GenerateCommonBlock(BLOCK_DATA, &pPacket[3], strInfoCode,
						8, _T("Random_Number"));

					break;
				}
				
				if(nPacketLen < 3)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : LE_Rand");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);				
			}
			break;

		case HCI_LE_CMD_START_ENC:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("LE_Start_Encryption");
					break;
				}

				if(bCmdRsp)
				{
					break;
				}
				
				if(nPacketLen < 31)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : LE_Start_Encryption");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				// Random_Number
				GenerateCommonBlock(BLOCK_DATA, &pPacket[5], strInfoCode,
					8, _T("Random_Number"));

				// Encrypted_Diversifier
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Encrypted_Diversifier"),
					*((PUSHORT)&pPacket[13]));

				// Long_Term_Key
				GenerateCommonBlock(BLOCK_DATA, &pPacket[15], strInfoCode,
					16, _T("Long_Term_Key"));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_LE_CMD_LONGT_KEY_REQ_REP:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("LE_Long_Term_Key_Request_Reply");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 5)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Connection_Handle
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Connection_Handle"),
						*((PUSHORT)&pPacket[3]));

					break;
				}
				
				if(nPacketLen < 21)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : LE_Long_Term_Key_Request_Reply");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);				

				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				// Long_Term_Key
				GenerateCommonBlock(BLOCK_DATA, &pPacket[5], strInfoCode,
					16, _T("Long_Term_Key"));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_LE_CMD_LONGT_KEY_REQ_NREP:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("LE_Long_Term_Key_Request_Negative_Reply");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 5)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Connection_Handle
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Connection_Handle"),
						*((PUSHORT)&pPacket[3]));

					break;
				}
				
				if(nPacketLen < 5)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : LE_Long_Term_Key_Request_Negative_Reply");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);				

				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_LE_CMD_READ_SUPP_STATES:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("LE_Read_Supported_States");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 11)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// LE_States
					GenerateCommonBlock(BLOCK_DATA, &pPacket[3], strInfoCode,
						8, _T("LE_States"));

					break;
				}
				
				if(nPacketLen < 3)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : LE_Read_Supported_States");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);				
			}
			break;

		case HCI_LE_CMD_RX_TEST:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("LE_Receiver_Test");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}
				
				if(nPacketLen < 4)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : LE_Receiver_Test");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);				

				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// RX_Frequency
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("RX_Frequency"),
					pPacket[3]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_LE_CMD_TX_TEST:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("LE_Transmitter_Test");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 3)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					break;
				}
				
				if(nPacketLen < 6)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : LE_Transmitter_Test");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);				

				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// TX_Frequency
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("TX_Frequency"),
					pPacket[3]);

				// Length_Of_Test_Data
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Length_Of_Test_Data"),
					pPacket[4]);

				// Packet_Payload
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Packet_Payload"),
					pPacket[5]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_LE_CMD_TEST_END:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("LE_Test_End");
					break;
				}

				if(bCmdRsp)
				{
					if(nPacketLen < 5)
					{
						bRetVal = FALSE;
						break;
					}

					// Status
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Status"),
						pPacket[2]);

					// Number_Of_Packets
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Number_Of_Packets"),
						*((PUSHORT)&pPacket[3]));

					break;
				}
				
				if(nPacketLen < 3)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Command : LE_Test_End");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);				
			}
			break;

		default:
			bRetVal = FALSE;
			break;
		}

	}while(FALSE);

	return bRetVal;
}

/*
DESCRIPTION:

  Generate Info Code for HCI Event Packets

ARGUMENTS:

  [IN] pPacket		- Packet buffer

  [IN] nPacketLen	- Packet length

  [IN] bCmdTxtOnly	- Event text only ? or complete info

  [OUT] strInfoCode	- Info code buffer

RETURN:

  BOOL
*/
BOOL CBTDecoder::GenerateHCIEventInfo(PUCHAR pPacket, ULONG nPacketLen, 
									  BOOL bCmdTxtOnly, CString& strInfoCode)
{
	BOOL bRetVal = TRUE;
	CString strBuffer;

	do
	{
		// Check if packet length is valid
		// Note:
		// HCI min event packet len = EventCode(1) + ParamTotalLen(1)

		if(nPacketLen < 2)
		{
			bRetVal = FALSE;
			break;
		}

		switch(pPacket[0])
		{
		case HCI_EVENT_INQUIRY_COMPL:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Inquiry_Complete");
					break;
				}

				if(nPacketLen < HCI_EVENT_INQUIRY_COMPL_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Inquiry_Complete");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Status
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Status"),
					pPacket[2]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_INQUIRY_RESULT:
			{
				unsigned int i, j, nNumResponse;

				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Inquiry_Result");
					break;
				}

				if(nPacketLen < HCI_EVENT_INQUIRY_RESULT_MINLEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Inquiry_Result");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Num_Responses

				nNumResponse = pPacket[2];

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Num_Responses"),
					nNumResponse);

				if(nPacketLen < (HCI_EVENT_INQUIRY_RESULT_MINLEN + (nNumResponse * 13)))
				{
					// Do not generate HCI Inquiry Response
					nNumResponse = 0;
				}

				for(i=0; i < nNumResponse; i++)
				{
					j = HCI_EVENT_INQUIRY_RESULT_MINLEN + (i * 13);

					// BD_ADDR
					GenerateCommonBlock(BT_BDADDR, &pPacket[j], strInfoCode);

					// Page_Scan_Repetition_Mode
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Page_Scan_Repetition_Mode"),
						pPacket[j+6]);

					// Page_Scan_Period_Mode
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Page_Scan_Period_Mode"),
						pPacket[j+7]);

					// Class_of_Device
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Class_of_Device"),
						pPacket[j+8] | (pPacket[j+9] << 8) | (pPacket[j+10] << 16));

					// Clock_Offset
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Clock_Offset"),
						*((PUSHORT)&pPacket[j+11]));
				}

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_CON_COMPL:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Connection_Complete");
					break;
				}

				if(nPacketLen < HCI_EVENT_CON_COMPL_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Connection_Complete");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Status
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Status"),
					pPacket[2]);

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				// BD_ADDR
				GenerateCommonBlock(BT_BDADDR, &pPacket[5], strInfoCode);

				// Link_Type
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Link_Type"),
					pPacket[11]);

				// Encryption_Mode
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Encryption_Mode"),
					pPacket[12]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_CON_REQ:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Connection_Request");
					break;
				}

				if(nPacketLen < HCI_EVENT_CON_REQ_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Connection_Request");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// BD_ADDR
				GenerateCommonBlock(BT_BDADDR, &pPacket[2], strInfoCode);

				// Class_of_Device
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Class_of_Device"),
					pPacket[8] | (pPacket[9] << 8) | (pPacket[10] << 16));

				// Link_Type
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Link_Type"),
					pPacket[11]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_DISCON_COMPL:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Disconnection_Complete");
					break;
				}

				if(nPacketLen < HCI_EVENT_DISCON_COMPL_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Disconnection_Complete");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Status
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Status"),
					pPacket[2]);

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				// Reason
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Reason"),
					pPacket[5]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_AUTH_COMPL:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Authentication_Complete");
					break;
				}

				if(nPacketLen < HCI_EVENT_AUTH_COMPL_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Authentication_Complete");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Status
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Status"),
					pPacket[2]);

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_REMOTE_NAME_REQ_COMPL:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Remote_Name_Request_Complete");
					break;
				}

				if(nPacketLen < HCI_EVENT_REMOTE_NREQ_COMPL_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Remote_Name_Request_Complete");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Status
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Status"),
					pPacket[2]);

				// BD_ADDR
				GenerateCommonBlock(BT_BDADDR, &pPacket[3], strInfoCode);

				// Remote_Name
				{
					strBuffer = (PUCHAR)(&pPacket[9]);

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Remote_Name"),
						strBuffer);
				}

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_ENCRYPTION_CHANGE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Encryption_Change");
					break;
				}

				if(nPacketLen < HCI_EVENT_ENCRYPTION_CHANGE_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Encryption_Change");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Status
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Status"),
					pPacket[2]);

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				// Encryption_Enable
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Encryption_Enable"),
					pPacket[5]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_CHANGE_CON_LKEY_COMPL:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Change_Connection_Link_Key_Complete");
					break;
				}

				if(nPacketLen < HCI_EVENT_CHANGE_CLKEYCOMPL_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Change_Connection_Link_Key_Complete");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Status
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Status"),
					pPacket[2]);

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_MASTER_LINK_KEY_COMPL:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Master_Link_Key_Complete");
					break;
				}

				if(nPacketLen < HCI_EVENT_MASTER_LINK_KC_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Master_Link_Key_Complete");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Status
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Status"),
					pPacket[2]);

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				// Key_Flag
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Key_Flag"),
					pPacket[5]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_READ_REM_FEAT_COMPL:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Remote_Supported_Features_Complete");
					break;
				}

				if(nPacketLen < HCI_EVENT_READ_REMFEA_COMPL_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Read_Remote_Supported_Features_Complete");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Status
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Status"),
					pPacket[2]);

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				// LMP_Features
				{
					strBuffer.Format("%X %X %X %X %X %X %X %X",
						pPacket[5], pPacket[6], pPacket[7], pPacket[8], 
						pPacket[9], pPacket[10], pPacket[11], pPacket[12]);

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("LMP_Features"),
						strBuffer);
				}

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_READ_REMVER_NFO_COMPL:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Remote_Version_Information_Complete");
					break;
				}

				if(nPacketLen < HCI_EVENT_READ_RVER_NFO_CPL_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Read_Remote_Version_Information_Complete");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Status
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Status"),
					pPacket[2]);

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				// LMP_Version
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("LMP_Version"),
					pPacket[5]);

				// Manufacturer_Name
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Manufacturer_Name"),
					*((PUSHORT)&pPacket[6]));

				// LMP_Subversion
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("LMP_Subversion"),
					*((PUSHORT)&pPacket[8]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_QOS_SETUP_COMPL:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("QoS_Setup_Complete");
					break;
				}

				if(nPacketLen < HCI_EVENT_QOS_SETUP_COMPL_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : QoS_Setup_Complete");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Status
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Status"),
					pPacket[2]);

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				// Flags
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Flags"),
					pPacket[5]);

				// Service_Type
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Service_Type"),
					pPacket[6]);

				// Token_Rate
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Token_Rate"),
					*((PULONG)&pPacket[7]));

				// Peak_Bandwidth
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Peak_Bandwidth"),
					*((PULONG)&pPacket[11]));

				// Latency
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Latency"),
					*((PULONG)&pPacket[15]));

				// Delay_Variation
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Delay_Variation"),
					*((PULONG)&pPacket[19]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_COMMAND_COMPL:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Command_Complete");
					break;
				}

				if(nPacketLen < HCI_EVENT_COMMAND_COMPL_MIN_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Command_Complete");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);

				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Num_HCI_Command_Packets
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Num_HCI_Command_Packets"),
					pPacket[2]);

				// Opcode
				{
					GenerateHCICmdInfo(&pPacket[3], (nPacketLen-3),
						TRUE, TRUE, strBuffer);

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("OpCode"),
						strBuffer);
				}

				// Return Parameters

				GenerateHCICmdInfo(&pPacket[3], (nPacketLen-3),
					FALSE, TRUE, strInfoCode);

				m_infoGen.GenerateTableEpilog(strInfoCode);			
			}
			break;

		case HCI_EVENT_COMMAND_STATUS:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Command_Status");
					break;
				}

				if(nPacketLen < HCI_EVENT_COMMAND_STATUS_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Command_Status");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Status
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Status"),
					pPacket[2]);

				// Num_Command_Packets
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Num_Command_Packets"),
					pPacket[3]);

				// Command_Opcode
				{
					GenerateHCICmdInfo(&pPacket[4], (nPacketLen-4),
						TRUE, TRUE, strBuffer);

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Command_Opcode"),
						strBuffer);
				}

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_HARDWARE_ERROR:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Hardware_Error");
					break;
				}

				if(nPacketLen < HCI_EVENT_HARDWARE_ERROR_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Hardware_Error");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Hardware_Code
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Hardware_Code"),
					pPacket[2]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_FLUSH_OCCUR:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Flush_Occurred");
					break;
				}

				if(nPacketLen < HCI_EVENT_FLUSH_OCCUR_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Flush_Occurred");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[2]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_ROLE_CHANGE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Role_Change");
					break;
				}

				if(nPacketLen < HCI_EVENT_ROLE_CHANGE_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Role_Change");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Status
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Status"),
					pPacket[2]);

				// BD_ADDR
				GenerateCommonBlock(BT_BDADDR, &pPacket[3], strInfoCode);

				// New_Role
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("New_Role"),
					pPacket[9]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_NUM_COMPL_PKTS:
			{
				unsigned int i, j, nNumHandles;

				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Number_Of_Completed_Packets");
					break;
				}

				if(nPacketLen < HCI_EVENT_NUM_COMPLPKTS_MIN_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Number_Of_Completed_Packets");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Number_of_Handles

				nNumHandles = pPacket[2];

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Number_of_Handles"),
					nNumHandles);

				if(nPacketLen < (HCI_EVENT_NUM_COMPLPKTS_MIN_LEN + (nNumHandles * 4)))
				{
					// Do not generate Compl Packet Info
					nNumHandles = 0;
				}

				for(i=0; i < nNumHandles; i++)
				{
					j = HCI_EVENT_NUM_COMPLPKTS_MIN_LEN + (i * 4);

					// Connection_Handle
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Connection_Handle"),
						*((PUSHORT)&pPacket[j]));

					// Num_Of_Completed_Packets
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Num_Completed_Packets"),
						*((PUSHORT)&pPacket[j+2]));
				}

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_MODE_CHANGE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Mode_Change");
					break;
				}

				if(nPacketLen < HCI_EVENT_MODE_CHANGE_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Mode_Change");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Status
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Status"),
					pPacket[2]);

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				// Current_Mode
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Current_Mode"),
					pPacket[5]);

				// Interval
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Interval"),
					*((PUSHORT)&pPacket[6]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_RETURN_LINK_KEYS:
			{
				unsigned int i, j, nNumKeys;

				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Return_Link_Keys");
					break;
				}

				if(nPacketLen < HCI_EVENT_RETURN_LINK_KEYS_MLEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Return_Link_Keys");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Number_of_Handles

				nNumKeys = pPacket[2];

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Num_Keys"),
					nNumKeys);

				if(nPacketLen < (HCI_EVENT_RETURN_LINK_KEYS_MLEN + (nNumKeys * 22)))
				{
					// Do not generate Compl Packet Info
					nNumKeys = 0;
				}

				for(i=0; i < nNumKeys; i++)
				{
					j = HCI_EVENT_RETURN_LINK_KEYS_MLEN + (i * 22);

					// BD_ADDR
					GenerateCommonBlock(BT_BDADDR, &pPacket[j], strInfoCode);

					// Link_Key
					{
						strBuffer.Format("%X %X %X %X %X %X %X %X %X %X %X %X %X %X %X %X",
							pPacket[j+6], pPacket[j+7], pPacket[j+8], pPacket[j+9], 
							pPacket[j+10], pPacket[j+11], pPacket[j+12], pPacket[j+13], 
							pPacket[j+14], pPacket[j+15], pPacket[j+16], pPacket[j+17], 
							pPacket[j+18], pPacket[j+19], pPacket[j+20], pPacket[j+21]);

						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("Link_Key"),
							strBuffer);
					}
				}

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_PIN_CODE_REQ:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("PIN_Code_Request");
					break;
				}

				if(nPacketLen < HCI_EVENT_PIN_CODE_REQ_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : PIN_Code_Request");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// BD_ADDR
				GenerateCommonBlock(BT_BDADDR, &pPacket[2], strInfoCode);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_LINK_KEY_REQ:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Link_Key_Request");
					break;
				}

				if(nPacketLen < HCI_EVENT_LINK_KEY_REQ_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Link_Key_Request");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// BD_ADDR
				GenerateCommonBlock(BT_BDADDR, &pPacket[2], strInfoCode);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_LINK_KEY_NOTIFICATION:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Link_Key_Notification");
					break;
				}

				if(nPacketLen < HCI_EVENT_LINK_KEY_NOTIF_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Link_Key_Notification");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// BD_ADDR
				GenerateCommonBlock(BT_BDADDR, &pPacket[2], strInfoCode);

				// Link_Key
				{
					strBuffer.Format("%X %X %X %X %X %X %X %X %X %X %X %X %X %X %X %X",
						pPacket[8], pPacket[9], pPacket[10], pPacket[11], pPacket[12], 
						pPacket[13], pPacket[14], pPacket[15], pPacket[16], pPacket[17],  
						pPacket[18], pPacket[19], pPacket[20], pPacket[21], pPacket[22], 						
						pPacket[23]);

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Link_Key"),
						strBuffer);
				}

				// Key_Type
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Key_Type"),
					pPacket[24]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_LOOPBACK_COMMAND:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Loopback_Command");
					break;
				}

				strBuffer = _T("HCI Event : Loopback_Command");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
			}
			break;

		case HCI_EVENT_DATA_BUFFER_OVERFLOW:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Data_Buffer_Overflow");
					break;
				}

				if(nPacketLen < HCI_EVENT_DATA_BUFFER_OF_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Data_Buffer_Overflow");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Link_Type
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Link_Type"),
					pPacket[2]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_MAX_SLOT_CHANGE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Max_Slots_Change");
					break;
				}

				if(nPacketLen < HCI_EVENT_MAX_SLOT_CHANGE_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Max_Slots_Change");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[2]));

				// LMP_Max_Slots
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("LMP_Max_Slots"),
					pPacket[4]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_READ_CLK_OFFSET_COMPL:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Clock_Offset_Complete");
					break;
				}

				if(nPacketLen < HCI_EVENT_READ_CLK_OS_COMPL_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Read_Clock_Offset_Complete");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Status
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Status"),
					pPacket[2]);

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				// Clock_Offset
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Clock_Offset"),
					*((PUSHORT)&pPacket[5]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_CON_PKT_TYPE_CHANGED:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Connection_Packet_Type_Changed");
					break;
				}

				if(nPacketLen < HCI_EVENT_CON_PKT_TC_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Connection_Packet_Type_Changed");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Status
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Status"),
					pPacket[2]);

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				// Packet_Type
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Packet_Type"),
					*((PUSHORT)&pPacket[5]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_QOS_VIOLATION:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("QoS_Violation");
					break;
				}

				if(nPacketLen < HCI_EVENT_QOS_VIOLATION_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : QoS_Violation");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[2]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_PAGE_SCAN_MODE_CHANGE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Page_Scan_Mode_Change");
					break;
				}

				if(nPacketLen < HCI_EVENT_PAGE_SCAN_MC_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Page_Scan_Mode_Change");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// BD_ADDR
				GenerateCommonBlock(BT_BDADDR, &pPacket[2], strInfoCode);

				// Page_Scan_Mode
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Page_Scan_Mode"),
					pPacket[8]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_PAGE_SCAN_REP_MCHNGE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Page_Scan_Repetition_Mode_Change");
					break;
				}

				if(nPacketLen < HCI_EVENT_PAGE_SCAN_REP_MC_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Page_Scan_Repetition_Mode_Change");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// BD_ADDR
				GenerateCommonBlock(BT_BDADDR, &pPacket[2], strInfoCode);

				// Page_Scan_Repetition_Mode
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Page_Scan_Repetition_Mode"),
					pPacket[8]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_FLOW_SPEC_COMPL:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Event_Flow_Specification_Complete");
					break;
				}

				if(nPacketLen < HCI_EVENT_FLOW_SPEC_COMPL_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Event_Flow_Specification_Complete");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Status
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Status"),
					pPacket[2]);

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				// Flags
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Flags"),
					pPacket[5]);

				// Direction
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Direction"),
					pPacket[6]);

				// Type
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Type"),
					pPacket[7]);

				// Token_Rate
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Token_Rate"),
					*((PULONG)&pPacket[8]));

				// Bucket_Size
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Bucket_Size"),
					*((PULONG)&pPacket[12]));

				// Peak_Bandwidth
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Peak_Bandwidth"),
					*((PULONG)&pPacket[16]));

				// Latency
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Latency"),
					*((PULONG)&pPacket[20]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_RSSI_RESULT:
			{
				unsigned int i, j, nNumResponses;

				if(bCmdTxtOnly)
				{
					strInfoCode = _T("RSSI_Result");
					break;
				}

				if(nPacketLen < HCI_EVENT_RSSI_RESULT_MIN_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : RSSI_Result");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Number_of_Responses

				nNumResponses = pPacket[2];

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Number_of_Responses"),
					nNumResponses);

				if(nPacketLen < (HCI_EVENT_RSSI_RESULT_MIN_LEN + (nNumResponses * 14)))
				{
					// Do not response Info
					nNumResponses = 0;
				}

				for(i=0; i < nNumResponses; i++)
				{
					j = HCI_EVENT_RSSI_RESULT_MIN_LEN + (i * 14);

					// BD_ADDR
					GenerateCommonBlock(BT_BDADDR, &pPacket[j], strInfoCode);

					// Page_Scan_Rep_Mode
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Page_Scan_Rep_Mode"),
						pPacket[j+6]);

					// Unit_Class
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Unit_Class"),
						pPacket[j+8] | (pPacket[j+9] << 8) | (pPacket[j+10] << 16));

					// Clock_Offset
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Clock_Offset"),
						*((PUSHORT)&pPacket[j+11]));
					
					// RSSI
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("RSSI"),
						pPacket[j+13]);
				}

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_READ_REM_EXTD_FEAT:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Read_Remote_Extended_Features");
					break;
				}

				if(nPacketLen < HCI_EVENT_READ_REM_EXTFEAT_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Read_Remote_Extended_Features");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Status
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Status"),
					pPacket[2]);

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				// Page_Number
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Page_Number"),
					pPacket[5]);

				// Max_Page_Number
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Max_Page_Number"),
					pPacket[6]);

				// LMP_Features
				{
					strBuffer.Format("%X %X %X %X %X %X %X %X",
						pPacket[7], pPacket[8], pPacket[9], pPacket[10], 
						pPacket[11], pPacket[12], pPacket[13], pPacket[14]);

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("LMP_Features"),
						strBuffer);
				}

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_SCO_CON_COMPL:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("SCO_Connection_Complete");
					break;
				}

				if(nPacketLen < HCI_EVENT_SCO_CON_COMPL_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : SCO_Connection_Complete");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Status
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Status"),
					pPacket[2]);

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				// BD_ADDR
				GenerateCommonBlock(BT_BDADDR, &pPacket[5], strInfoCode);


				// Link_Type
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Link_Type"),
					pPacket[11]);

				// Transmit_Interval
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Transmit_Interval"),
					pPacket[12]);

				// Retransmit_Window
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Retransmit_Window"),
					pPacket[13]);

				// RX_Packet_Len
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("RX_Packet_Len"),
					*((PUSHORT)&pPacket[14]));

				// TX_Packet_Len
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("TX_Packet_Len"),
					*((PUSHORT)&pPacket[16]));

				// Air_Mode
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Air_Mode"),
					pPacket[18]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_SCO_CON_CHANGED:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("SCO_Connection_Changed");
					break;
				}

				if(nPacketLen < HCI_EVENT_SCO_CON_CHANGED_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : SCO_Connection_Changed");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Status
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Status"),
					pPacket[2]);

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				// Transmit_Interval
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Transmit_Interval"),
					pPacket[5]);

				// Retransmit_Window
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Retransmit_Window"),
					pPacket[6]);

				// RX_Packet_Len
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("RX_Packet_Len"),
					*((PUSHORT)&pPacket[7]));

				// TX_Packet_Len
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("TX_Packet_Len"),
					*((PUSHORT)&pPacket[9]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

			// Core Spec 4.0 Update (May 2011)

		case HCI_EVENT_SNIFF_SUBRATING:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Sniff Subrating");
					break;
				}

				if(nPacketLen < 13)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Sniff Subrating");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Status
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Status"),
					pPacket[2]);

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				// Maximum_Transmit_Latency
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Maximum_Transmit_Latency"),
					*((PUSHORT)&pPacket[5]));

				// Maximum_Receive_Latency
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Maximum_Receive_Latency"),
					*((PUSHORT)&pPacket[7]));

				// Minimum_Remote_Timeout
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Minimum_Remote_Timeout"),
					*((PUSHORT)&pPacket[9]));

				// Minimum_Local_Timeout
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Minimum_Local_Timeout"),
					*((PUSHORT)&pPacket[11]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_EXT_INQ_RESULT:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Extended Inquiry Result");
					break;
				}

				if(nPacketLen < 257)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Extended Inquiry Result");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Num_Responses
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Num_Responses"),
					pPacket[2]);

				// BD_ADDR
				GenerateCommonBlock(BT_BDADDR, &pPacket[3], strInfoCode);

				// Page_Scan_Repetition_Mode
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Page_Scan_Repetition_Mode"),
					pPacket[9]);

				// Class_of_Device
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Class_of_Device"),
					pPacket[11] | (pPacket[12] << 8) | (pPacket[13] << 16));

				// Clock_Offset
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Clock_Offset"),
					*((PUSHORT)&pPacket[14]));

				// RSSI
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("RSSI"),
					pPacket[16]);

				// Extended_Inquiry_Response
				GenerateCommonBlock(BLOCK_DATA, &pPacket[17], strInfoCode,
					240, _T("Extended_Inquiry_Response"));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_ENC_KREF_COMP:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Encryption Key Refresh Complete");
					break;
				}

				if(nPacketLen < 5)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Encryption Key Refresh Complete");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Status
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Status"),
					pPacket[2]);

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[3]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_IO_CAPAB_REQ:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("IO Capability Request");
					break;
				}

				if(nPacketLen < 8)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : IO Capability Request");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// BD_ADDR
				GenerateCommonBlock(BT_BDADDR, &pPacket[2], strInfoCode);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_CAPAB_RESP:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("IO Capability Response");
					break;
				}

				if(nPacketLen < 11)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : IO Capability Response");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// BD_ADDR
				GenerateCommonBlock(BT_BDADDR, &pPacket[2], strInfoCode);

				// IO_Capability
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("IO_Capability"),
					pPacket[8]);

				// OOB_Data_Present
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("OOB_Data_Present"),
					pPacket[9]);

				// Authentication_Requirements
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Authentication_Requirements"),
					pPacket[10]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_USER_CONF_REQ:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("User Confirmation Request");
					break;
				}

				if(nPacketLen < 12)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : User Confirmation Request");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// BD_ADDR
				GenerateCommonBlock(BT_BDADDR, &pPacket[2], strInfoCode);

				// Numeric_Value
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Numeric_Value"),
					*((PULONG)&pPacket[8]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_USER_PKEY_REQ:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("User Passkey Request");
					break;
				}

				if(nPacketLen < 8)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : User Passkey Request");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// BD_ADDR
				GenerateCommonBlock(BT_BDADDR, &pPacket[2], strInfoCode);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_REM_OOB_DATA_REQ:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Remote OOB Data Request");
					break;
				}

				if(nPacketLen < 8)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Remote OOB Data Request");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// BD_ADDR
				GenerateCommonBlock(BT_BDADDR, &pPacket[2], strInfoCode);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_SIMPLE_PAIRING_COMP:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Simple Pairing Complete");
					break;
				}

				if(nPacketLen < 9)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Simple Pairing Complete");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Status
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Status"),
					pPacket[2]);

				// BD_ADDR
				GenerateCommonBlock(BT_BDADDR, &pPacket[3], strInfoCode);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_LKNSUP_TO_CHANGED:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Link Supervision Timeout Changed");
					break;
				}

				if(nPacketLen < 6)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Link Supervision Timeout Changed");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Connection_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Connection_Handle"),
					*((PUSHORT)&pPacket[2]));

				// Link_Supervision_Timeout
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Link_Supervision_Timeout"),
					*((PUSHORT)&pPacket[4]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_ENH_FLUSH_COMP:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Enhanced Flush Complete");
					break;
				}

				if(nPacketLen < 4)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Enhanced Flush Complete");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Handle"),
					*((PUSHORT)&pPacket[2]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_USR_PKEY_NOT_EVENT:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("User Passkey Notification");
					break;
				}

				if(nPacketLen < 12)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : User Passkey Notification");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// BD_ADDR
				GenerateCommonBlock(BT_BDADDR, &pPacket[2], strInfoCode);

				// Passkey
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Passkey"),
					*((PULONG)&pPacket[8]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_KPRESS_NOTIFICATION:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Keypress Notification");
					break;
				}

				if(nPacketLen < 9)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Keypress Notification");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// BD_ADDR
				GenerateCommonBlock(BT_BDADDR, &pPacket[2], strInfoCode);

				// Notification_Type
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Notification_Type"),
					pPacket[8]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_RHOST_SUP_FEAT_NOT:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Remote Host Supported Features Notification");
					break;
				}

				if(nPacketLen < 16)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Remote Host Supported Features Notification");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// BD_ADDR
				GenerateCommonBlock(BT_BDADDR, &pPacket[2], strInfoCode);
				
				// Host_Supported_Features
				GenerateCommonBlock(BLOCK_DATA, &pPacket[8], strInfoCode,
					8, _T("Host_Supported_Features"));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_PHY_LINK_COMP:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Physical Link Complete");
					break;
				}

				if(nPacketLen < 4)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Physical Link Complete");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Status
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Status"),
					pPacket[2]);

				// Physical_Link_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Physical_Link_Handle"),
					pPacket[3]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_CHN_SELECTED:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Channel Selected");
					break;
				}

				if(nPacketLen < 3)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Channel Selected");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Physical_Link_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Physical_Link_Handle"),
					pPacket[2]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_DISC_PHY_LNK_COMP:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Disconnection Physical Link Complete");
					break;
				}

				if(nPacketLen < 5)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Disconnection Physical Link Complete");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Status
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Status"),
					pPacket[2]);

				// Physical_Link_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Physical_Link_Handle"),
					pPacket[3]);

				// Reason
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Reason"),
					pPacket[4]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_PHYLNK_LOSS_EWARN:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Physical Link Loss Early Warning");
					break;
				}

				if(nPacketLen < 4)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Physical Link Loss Early Warning");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Physical_Link_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Physical_Link_Handle"),
					pPacket[2]);

				// Link_Loss_Reason
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Link_Loss_Reason"),
					pPacket[3]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_PHYLINK_RECOVERY:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Physical Link Recovery");
					break;
				}

				if(nPacketLen < 3)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Physical Link Recovery");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Physical_Link_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Physical_Link_Handle"),
					pPacket[2]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_LOG_LINK_COMP:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Logical Link Complete");
					break;
				}

				if(nPacketLen < 7)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Logical Link Complete");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Status
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Status"),
					pPacket[2]);

				// Logical_Link_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Logical_Link_Handle"),
					*((PUSHORT)&pPacket[3]));

				// Physical_Link_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Physical_Link_Handle"),
					pPacket[5]);

				// TX_Flow_Spec_ID
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("TX_Flow_Spec_ID"),
					pPacket[6]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_DISC_LOG_LINK_COMP:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Disconnection Logical Link Complete");
					break;
				}

				if(nPacketLen < 6)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Disconnection Logical Link Complete");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Status
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Status"),
					pPacket[2]);

				// Logical_Link_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Logical_Link_Handle"),
					*((PUSHORT)&pPacket[3]));

				// Reason
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Reason"),
					pPacket[5]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_FLOW_SPEC_MOD_COMP:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Flow Spec Modify Complete");
					break;
				}

				if(nPacketLen < 5)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Flow Spec Modify Complete");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Status
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Status"),
					pPacket[2]);

				// Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Handle"),
					*((PUSHORT)&pPacket[3]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_NUM_COMP_DATA_BLOCK:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Number Of Completed Data Blocks");
					break;
				}

				if(nPacketLen < 5)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Number Of Completed Data Blocks");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Total_Num_Data_Blocks
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Total_Num_Data_Blocks"),
					*((PUSHORT)&pPacket[2]));

				// Number_of_Handles
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Number_of_Handles"),
					pPacket[4]);

				ULONG nHandles = pPacket[4];

				// Handle

				if(nPacketLen < (5 + nHandles*6))
				{
					nHandles = 0;
					break;
				}

				for(ULONG i=0; i < nHandles; i++)
				{
					ULONG j = 5 + i*6;

					// Handle			
					strBuffer.Format("Handle[%d]", i);
					m_infoGen.GenerateTableEntry(strInfoCode,
						strBuffer,
						*((PUSHORT)&pPacket[j]));

					// Num_Of_Completed_Packets					
					strBuffer.Format("Num_Of_Completed_Packets[%d]", i);
					m_infoGen.GenerateTableEntry(strInfoCode,
						strBuffer,
						*((PUSHORT)&pPacket[j+2]));

					// Num_Of_Completed_Blocks
					strBuffer.Format("Num_Of_Completed_Blocks[%d]", i);
					m_infoGen.GenerateTableEntry(strInfoCode,
						strBuffer,
						*((PUSHORT)&pPacket[j+4]));
				}

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_SHRRNG_MODE_CHG_COMP:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("Short_Range_Mode_Change_Complete");
					break;
				}

				if(nPacketLen < 5)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : Short_Range_Mode_Change_Complete");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Status
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Status"),
					pPacket[2]);

				// Physical_Link_Handle
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Physical_Link_Handle"),
					pPacket[3]);

				// Short_Range_Mode_State
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Short_Range_Mode_State"),
					pPacket[4]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_AMP_STATUS_CHANGE:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("AMP_Status_Change");
					break;
				}

				if(nPacketLen < 4)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : AMP_Status_Change");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Status
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Status"),
					pPacket[2]);

				// AMP_Status
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("AMP_Status"),
					pPacket[3]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_AMP_START_TEST:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("AMP Start Test");
					break;
				}

				if(nPacketLen < 4)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : AMP Start Test");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Status
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Status"),
					pPacket[2]);

				// Test Scenario
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Test Scenario"),
					pPacket[3]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_AMP_END_TEST:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("AMP Test End");
					break;
				}

				if(nPacketLen < 4)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : AMP Test End");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Status
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Status"),
					pPacket[2]);

				// Test Scenario
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Test Scenario"),
					pPacket[3]);

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case HCI_EVENT_AMP_RECVR_REPORT:
			{
				if(bCmdTxtOnly)
				{
					strInfoCode = _T("AMP Receiver Report");
					break;
				}

				if(nPacketLen < 20)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("HCI Event : AMP Receiver Report");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// Controller_Type
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Controller_Type"),
					pPacket[2]);

				// Reason
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Reason"),
					pPacket[3]);

				// Event_type
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Event_type"),
					*((PULONG)&pPacket[4]));

				// Number_Of_Frames
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Number_Of_Frames"),
					*((PUSHORT)&pPacket[8]));

				// Number_Of_Error_Frames:
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Number_Of_Error_Frames"),
					*((PUSHORT)&pPacket[10]));

				// Number_Of_Bits
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Number_Of_Bits"),
					*((PULONG)&pPacket[12]));

				// Number_Of_Error_Bits
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Number_Of_Error_Bits"),
					*((PULONG)&pPacket[16]));

				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

			// LE Meta Event

		case HCI_EVENT_LE:
			{
				if(nPacketLen < 3)
				{
					break;
				}

				switch(pPacket[2])
				{
				case HCI_EVENT_LE_CONN_COMP:
					{
						if(bCmdTxtOnly)
						{
							strInfoCode = _T("LE Connection Complete");
							break;
						}

						if(nPacketLen < 21)
						{
							bRetVal = FALSE;
							break;
						}

						strBuffer = _T("HCI Event : LE Connection Complete");

						m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
						m_infoGen.GenerateTableProlog(strInfoCode, 
							_T("Parameter"), _T("Value"));

						// Subevent_Code
						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("Subevent_Code"),
							pPacket[2]);

						// Status
						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("Status"),
							pPacket[3]);

						// Connection_Handle
						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("Connection_Handle"),
							*((PUSHORT)&pPacket[4]));

						// Role
						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("Role"),
							pPacket[6]);

						// Peer_Address_Type
						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("Peer_Address_Type"),
							pPacket[7]);

						// Peer_Address
						GenerateCommonBlock(BT_BDADDR, &pPacket[8], strInfoCode);

						// Conn_Interval
						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("Conn_Interval"),
							*((PUSHORT)&pPacket[14]));

						// Conn_Latency
						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("Conn_Latency"),
							*((PUSHORT)&pPacket[16]));

						// Supervision_Timeout
						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("Supervision_Timeout"),
							*((PUSHORT)&pPacket[18]));

						// Master_Clock_Accuracy
						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("Master_Clock_Accuracy"),
							pPacket[20]);

						m_infoGen.GenerateTableEpilog(strInfoCode);
					}
					break;

				case HCI_EVENT_LE_ADV_REP_EVENT:
					{
						if(bCmdTxtOnly)
						{
							strInfoCode = _T("LE Advertising Report");
							break;
						}

						if(nPacketLen < 4)
						{
							bRetVal = FALSE;
							break;
						}

						strBuffer = _T("HCI Event : LE Advertising Report");

						m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
						m_infoGen.GenerateTableProlog(strInfoCode, 
							_T("Parameter"), _T("Value"));

						// Subevent_Code
						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("Subevent_Code"),
							pPacket[2]);

						// Num_Reports
						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("Num_Reports"),
							pPacket[3]);

						ULONG nReports = pPacket[3], nDataLen;
						for(ULONG i=0, j=4; i < nReports; i++)
						{
							if(nPacketLen  < (j + 9))
							{
								bRetVal = false;
								break;
							}

							strBuffer.Format("Event_Type[%d]", i);
							m_infoGen.GenerateTableEntry(strInfoCode,
								strBuffer,
								pPacket[j]);

							strBuffer.Format("Address_Type[%d]", i);
							m_infoGen.GenerateTableEntry(strInfoCode,
								strBuffer,
								pPacket[j+1]);

							GenerateCommonBlock(BT_BDADDR, &pPacket[j+2], strInfoCode);

							strBuffer.Format("Length_Data[%d]", i);
							m_infoGen.GenerateTableEntry(strInfoCode,
								strBuffer,
								pPacket[j+8]);

							nDataLen = pPacket[j + 8];
							j = j + 9;

							if(nPacketLen < (j + nDataLen + 1))
							{
								bRetVal = false;
								break;
							}

							strBuffer.Format("Data[%d]", i);
							GenerateCommonBlock(BLOCK_DATA, &pPacket[j], strInfoCode,
								nDataLen, strBuffer);

							strBuffer.Format("RSSI[%d]", i);
							m_infoGen.GenerateTableEntry(strInfoCode,
								strBuffer,
								pPacket[j+nDataLen]);

							j = j + nDataLen + 1;
						}

						m_infoGen.GenerateTableEpilog(strInfoCode);
					}
					break;				

				case HCI_EVENT_LE_CONN_UPDATE_COMP:
					{
						if(bCmdTxtOnly)
						{
							strInfoCode = _T("LE Connection Update Complete");
							break;
						}

						if(nPacketLen < 12)
						{
							bRetVal = FALSE;
							break;
						}

						strBuffer = _T("HCI Event : LE Connection Update Complete");

						m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
						m_infoGen.GenerateTableProlog(strInfoCode, 
							_T("Parameter"), _T("Value"));

						// Subevent_Code
						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("Subevent_Code"),
							pPacket[2]);

						// Status
						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("Status"),
							pPacket[3]);

						// Connection_Handle
						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("Connection_Handle"),
							*((PUSHORT)&pPacket[4]));

						// Conn_Interval
						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("Conn_Interval"),
							*((PUSHORT)&pPacket[6]));

						// Conn_Latency
						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("Conn_Latency"),
							*((PUSHORT)&pPacket[8]));

						// Supervision_Timeout
						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("Supervision_Timeout"),
							*((PUSHORT)&pPacket[10]));

						m_infoGen.GenerateTableEpilog(strInfoCode);
					}
					break;

				case HCI_EVENT_LE_READ_RUF_COMP:
					{
						if(bCmdTxtOnly)
						{
							strInfoCode = _T("LE Read Remote Used Features Complete");
							break;
						}

						if(nPacketLen < 14)
						{
							bRetVal = FALSE;
							break;
						}

						strBuffer = _T("HCI Event : LE Read Remote Used Features Complete");

						m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
						m_infoGen.GenerateTableProlog(strInfoCode, 
							_T("Parameter"), _T("Value"));

						// Subevent_Code
						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("Subevent_Code"),
							pPacket[2]);

						// Status
						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("Status"),
							pPacket[3]);

						// Connection_Handle
						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("Connection_Handle"),
							*((PUSHORT)&pPacket[4]));

						// LE_Features
						GenerateCommonBlock(BLOCK_DATA, &pPacket[6], strInfoCode,
							8, _T("LE_Features"));

						m_infoGen.GenerateTableEpilog(strInfoCode);
					}
					break;

				case HCI_EVENT_LE_LTK_REQ:
					{
						if(bCmdTxtOnly)
						{
							strInfoCode = _T("LE Long Term Key Request");
							break;
						}

						if(nPacketLen < 15)
						{
							bRetVal = FALSE;
							break;
						}

						strBuffer = _T("HCI Event : LE Long Term Key Request");

						m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
				
						m_infoGen.GenerateTableProlog(strInfoCode, 
							_T("Parameter"), _T("Value"));

						// Subevent_Code
						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("Subevent_Code"),
							pPacket[2]);

						// Connection_Handle
						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("Connection_Handle"),
							*((PUSHORT)&pPacket[3]));

						// Random_Number
						GenerateCommonBlock(BLOCK_DATA, &pPacket[5], strInfoCode,
							8, _T("Random_Number"));

						// Encrypted_Diversifier
						m_infoGen.GenerateTableEntry(strInfoCode,
							_T("Encrypted_Diversifier"),
							*((PUSHORT)&pPacket[13]));

						m_infoGen.GenerateTableEpilog(strInfoCode);
					}
					break;

				default:
					break;
				}
			}
			break;

		default:
			bRetVal = FALSE;
			break;
		}

	}while(FALSE);

	return bRetVal;
}

/*
DESCRIPTION:

  Generate Info Code for common command blocks

ARGUMENTS:

  [IN] usBlockType	- Block Type

  [IN] pPacket		- Points to packet

  [OUT] strInfoCode	- Info code buffer

RETURN:

  BOOL
*/
VOID CBTDecoder::GenerateCommonBlock(USHORT usBlockType, PUCHAR pPacket, 
									 CString& strInfoCode, ULONG nDataLen, CString strDataName)
{
	CString strBuffer = "";
	CString strTemp;

	switch(usBlockType)
	{
	case BT_BDADDR:
		{
			strBuffer.Format("%X:%X:%X:%X:%X:%X", 
				pPacket[5], pPacket[4], pPacket[3], 
				pPacket[2], pPacket[1], pPacket[0]);

			m_infoGen.GenerateTableEntry(strInfoCode,
				_T("BD_ADDR"), strBuffer);
		}
		break;

	case BLOCK_DATA:
		{
			for(ULONG i=0; i < nDataLen; i++)
			{
				strTemp.Format("%X ", pPacket[i]);
				strBuffer += strTemp;
			}

			m_infoGen.GenerateTableEntry(strInfoCode,
				strDataName, strBuffer);
		}
		break;
	}
}

/*
DESCRIPTION:

  Generate Info Code for HCI ACL Data Packet

ARGUMENTS:

  [IN] pPacket		- Packet buffer

  [IN] nPacketLen	- Packet length

  [OUT] strInfoCode	- Info code buffer

RETURN:

  BOOL
*/
BOOL CBTDecoder::GenerateHCIDataPacketACL(PUCHAR pPacket, ULONG nPacketLen, 
										  CString& strInfoCode)
{
	BOOL bRetVal = TRUE;
	USHORT usConnHandle = 0;

	do
	{
		if(nPacketLen < HCI_ACL_DATA_HEADER_LEN)
		{
			bRetVal = FALSE;
			break;
		}

		m_infoGen.GenerateHeaderCode(strInfoCode, _T("HCI Data : ACL"));
		
		m_infoGen.GenerateTableProlog(strInfoCode, 
			_T("Parameter"), _T("Value"));

		usConnHandle = pPacket[0] | ((pPacket[1] >> 4) << 8);

		// Connection_Handle
		m_infoGen.GenerateTableEntry(strInfoCode,
			_T("Connection_Handle"),
			usConnHandle);

		// Packet_Boundary_Flag
		m_infoGen.GenerateTableEntry(strInfoCode,
			_T("Packet_Boundary_Flag"),
			(pPacket[1] >> 2) & 0x03);

		// Broadcast_Flag
		m_infoGen.GenerateTableEntry(strInfoCode,
			_T("Broadcast_Flag"),
			pPacket[1] & 0x03);

		// Data Length
		m_infoGen.GenerateTableEntry(strInfoCode,
			_T("Data Length"),
			*((PUSHORT)&pPacket[2]));

		m_infoGen.GenerateTableEpilog(strInfoCode);

	}while(FALSE);

	return bRetVal;
}

/*
DESCRIPTION:

  Generate Info Code for HCI SCO Data Packet

ARGUMENTS:

  [IN] pPacket		- Packet buffer

  [IN] nPacketLen	- Packet length

  [OUT] strInfoCode	- Info code buffer

RETURN:

  BOOL
*/
BOOL CBTDecoder::GenerateHCIDataPacketSCO(PUCHAR pPacket, ULONG nPacketLen, 
										  CString& strInfoCode)
{
	BOOL bRetVal = TRUE;
	USHORT usConnHandle = 0;

	do
	{
		if(nPacketLen < HCI_SCO_DATA_HEADER_LEN)
		{
			bRetVal = FALSE;
			break;
		}

		m_infoGen.GenerateHeaderCode(strInfoCode, _T("HCI Data : SCO"));
		
		m_infoGen.GenerateTableProlog(strInfoCode, 
			_T("Parameter"), _T("Value"));

		usConnHandle = pPacket[0] | ((pPacket[1] >> 4) << 8);

		// Connection_Handle
		m_infoGen.GenerateTableEntry(strInfoCode,
			_T("Connection_Handle"),
			usConnHandle);

		// Data Length
		m_infoGen.GenerateTableEntry(strInfoCode,
			_T("Data Length"),
			pPacket[2]);

		m_infoGen.GenerateTableEpilog(strInfoCode);

	}while(FALSE);

	return bRetVal;
}
