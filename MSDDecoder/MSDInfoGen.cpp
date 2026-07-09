/***************************************************************************
*
* Copyright (C) 2004-2014 SysNucleus
*
* NAME:
*	
*	MSDInfoGen.cpp
*
* DESCRIPTION:
*
*	Implementation of the CMSDInfoGen Class 
*
*	Decodes Mass Storage class specific requests
*	
*
* HISTORY: 
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	Aug 25, 2007	-	1.0	-	Sreejith	-	Initial Version
*
*	Sep 25, 2014	-	1.1	-	Sreejith	-	Updated (SPC 3, MMC 5 specifications)
*
****************************************************************************/

#include "stdafx.h"
#include "MSDDecoder.h"
#include "MSDInfoGen.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

/*
DESCRIPTION:

  Creates and returns CMSDInfoGen Instance

ARGUMENTS:

  None

RETURN:

  CMSDInfoGen* , Points to created MSDInfoGen instance
*/
MSDINFOGEN_API CMSDInfoGen* CreateDecoderInstance()
{
	return new CMSDInfoGen;
}

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CMSDInfoGen::CMSDInfoGen(): \
	m_bInitialized(FALSE), m_subClassCode(MSD_SUBCLASS_INVALID), \
	m_protocolCode(MSD_PROTOCOL_INVALID)
{

}

CMSDInfoGen::~CMSDInfoGen()
{

}

void CMSDInfoGen::Release()
{
	delete this;
}

/*
DESCRIPTION:

  Initialize class decoder. Validate subclass/protocol

ARGUMENTS:

  [IN] subClassCode - Sub Class code

  [IN] protocolCode - Protocol code 

RETURN:

  BOOL
*/
BOOL CMSDInfoGen::Init(UCHAR subClassCode, UCHAR protocolCode)
{
	BOOL bRetVal = FALSE;

	if(MSD_PROTOCOL_BULKONLY == protocolCode)
	{
		if((MSD_SUBCLASS_RBC == subClassCode) || \
			(MSD_SUBCLASS_MMC2 == subClassCode) || \
			(MSD_SUBLCASS_SPC2 == subClassCode))
		{
			bRetVal = m_bInitialized = TRUE;

			m_protocolCode = protocolCode;
			m_subClassCode = subClassCode;
		}
	}

	return bRetVal;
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
BOOL CMSDInfoGen::GetDeviceClassDetails(int nStyle, 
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
BOOL CMSDInfoGen::GetRequestText(UCHAR byRequestType, UCHAR byRequest,
								 USHORT wValue, USHORT wIndex,
								 PUCHAR pData, ULONG nDataLen,
								 PCHAR pchReqBuffer, PUSHORT pReqBufferLen)
{
	CString strReqText;
	BOOL bRetVal = TRUE;

	do
	{
		if(!m_bInitialized)
		{
			bRetVal = FALSE;
			break;
		}

		if(0 == byRequest)
		{
			// Generate SCSI Command Text

			bRetVal = GetSCSICommandText(pData, nDataLen, strReqText);
		}
		else
		{
			switch(byRequest)
			{
			case MSD_REQUEST_RESET:
				strReqText = _T("Reset");
				break;

			case MSD_REQUEST_GET_MAX_LUN:
				strReqText = _T("GetMaxLun");
				break;

			default:
				bRetVal = FALSE;
				break;
			}
		}

		if(!bRetVal)
		{
			break;
		}

		// Update Request buffer if sufficient space is available

		if(pchReqBuffer && (*pReqBufferLen > strReqText.GetLength()))
		{
			memcpy(pchReqBuffer, strReqText.GetBuffer(0), strReqText.GetLength()+1);
		}

		// Update Request buffer space requirement (+1 for NULL char)

		*pReqBufferLen = strReqText.GetLength() + 1;

	}while(FALSE);

	return bRetVal;
}

/*
DESCRIPTION:

  Generate Info Code for MSD data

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
BOOL CMSDInfoGen::GetInfoCode(int nStyle, UCHAR byRequestType, UCHAR byRequest, 
							  USHORT wValue, USHORT wIndex, BOOL in,
							  PUCHAR pData, ULONG nDataLen,
							  PCHAR pchInfoBuffer, PUSHORT pInfoBufferLen)
{
	BOOL bRetVal = TRUE;
	CString strInfoCode, strBuffer;

	do
	{
		if(!m_bInitialized)
		{
			bRetVal = FALSE;
			break;
		}

		m_infoGen.m_nStyle = nStyle;

		strInfoCode.Empty();

		if(0 == byRequest)
		{
			// Generate Bulk Only Protocol Info

			bRetVal = GenerateBulkOnlyPacketInfo(pData, nDataLen, strInfoCode);

			break;
		}

		switch(byRequest)
		{
		case MSD_REQUEST_RESET:
			{
				strBuffer = _T("RESET");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);
			}
			break;

		case MSD_REQUEST_GET_MAX_LUN:
			{
				strBuffer = _T("GET_MAX_LUN");

				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);

				if(in && pData && (1 == nDataLen))
				{
					m_infoGen.GenerateTableProlog(strInfoCode, 
						_T("Parameter"), _T("Value"));

					m_infoGen.GenerateTableEntry(strInfoCode, 
						_T("Maximum LUN"), pData[0]);

					m_infoGen.GenerateTableEpilog(strInfoCode);
				}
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

  Generate Info Code for Bulk Only Packets

ARGUMENTS:

  [IN] pPacket		- Packet buffer

  [IN] nPacketLen	- Packet length

  [OUT] strInfoCode	- Info code buffer

RETURN:

  BOOL
*/
BOOL CMSDInfoGen::GenerateBulkOnlyPacketInfo(PUCHAR pPacket, ULONG nPacketLen, 
								CString& strInfoCode)
{
	BOOL bRetVal = TRUE;
	CString strBuffer;

	do
	{
		// Check if decoder is initialized

		if(!m_bInitialized || (nPacketLen < sizeof(ULONG)))
		{
			bRetVal = FALSE;
			break;
		}

		switch((ULONG)*(PULONG(&pPacket[0])))
		{
		case MSD_BONLY_CBW_SIGNATURE:
			{
				if(nPacketLen < MSD_BONLY_CBW_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("Command Block Wrapper");
				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);

				// Decode command block
				{
					GenerateSCSICommandInfo(&pPacket[15], (pPacket[14] & 0x1F),
						strInfoCode);

					m_infoGen.GenerateSpaceCode(strInfoCode);
				}

				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				m_infoGen.GenerateTableSeperator(strInfoCode,
					_T("CBW Fields"));

				// dCBWSignature
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("dCBWSignature"), 
					(ULONG)*(PULONG(&pPacket[0])));

				// dCBWTag
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("dCBWTag"), 
					(ULONG)*(PULONG(&pPacket[4])));

				// dCBWDataTransferLength
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("dCBWDataTransferLength"), 
					(ULONG)*(PULONG(&pPacket[8])));

				// bmCBWFlags
				{
					strBuffer.Format("0x%X", pPacket[12]);

					// Valid only if dCBWDataTransferLength is non-zero
					if(*(PULONG(&pPacket[8])))
					{
						strBuffer += (pPacket[12] & 0x80) ? \
							_T(" (Data IN)") : \
							_T(" (Data OUT)");
					}

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("bmCBWFlags"),
						strBuffer);
				}

				// bCBWLUN
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bCBWLUN"), 
					(pPacket[13] & 0x0F));

				// bCBWCBLength
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("bCBWCBLength"), 
					(pPacket[14] & 0x1F));

				m_infoGen.GenerateTableSeperatorEpilog(strInfoCode);
				m_infoGen.GenerateTableEpilog(strInfoCode);
			}
			break;

		case MSD_BONLY_CSW_SIGNATURE:
			{
				if(nPacketLen < MSD_BONLY_CSW_LEN)
				{
					bRetVal = FALSE;
					break;
				}

				strBuffer = _T("Command Status Wrapper");
				m_infoGen.GenerateHeaderCode(strInfoCode, strBuffer);

				m_infoGen.GenerateTableProlog(strInfoCode, 
					_T("Parameter"), _T("Value"));

				// dCSWSignature
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("dCSWSignature"), 
					(ULONG)*(PULONG(&pPacket[0])));

				// dCSWTag
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("dCSWTag"), 
					(ULONG)*(PULONG(&pPacket[4])));

				// dCSWDataResidue
				m_infoGen.GenerateTableEntry(strInfoCode, 
					_T("dCSWDataResidue"), 
					(ULONG)*(PULONG(&pPacket[8])));

				// bCSWStatus
				{
					switch(pPacket[12])
					{
					case 0x0:
						strBuffer = _T("0 (Command Passed)");
						break;

					case 0x1:
						strBuffer = _T("1 (Command Failed)");
						break;

					case 0x2:
						strBuffer = _T("2 (Phase Error)");
						break;

					default:
						strBuffer.Format("0x%X", pPacket[12]);
						break;
					}

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("bCSWStatus"),
						strBuffer);
				}

				m_infoGen.GenerateTableEpilog(strInfoCode);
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

  Generate Info Code for SCSI Command Blocks

ARGUMENTS:

  [IN] pScsiCmd		- SCSI command buffer

  [IN] nCmdLen		- Command buffer length

  [OUT] strInfoCode	- Info code buffer

RETURN:

  BOOL
*/
BOOL CMSDInfoGen::GenerateSCSICommandInfo(PUCHAR pScsiCmd, ULONG nCmdLen, 
										  CString& strInfoCode)
{
	BOOL bRetVal = TRUE;
	ULONG nParam;

	do
	{
		// Validate:
		// bCBWCBLength: The only legal values are 
		// 1 through 16 (01h through 10h)

		if(nCmdLen > 0x10)
		{
			bRetVal = FALSE;
			break;
		}

		m_infoGen.GenerateTableProlog(strInfoCode, 
			_T("Parameter"), _T("Value"));

		m_infoGen.GenerateTableSeperator(strInfoCode,
			_T("SCSI Command Block"));

		switch(pScsiCmd[0])
		{
		case SCSI_EXTENDED_COPY:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("EXTENDED COPY (0x83)"));

				nParam = (pScsiCmd[10] << 24) | \
						 (pScsiCmd[11] << 16) | \
						 (pScsiCmd[12] << 8)  | \
						 pScsiCmd[13];

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Parameter List Length"),
					nParam);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[15]);
			}
			break;

		case SCSI_INQUIRY:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("INQUIRY (0x12)"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Enable Vital Product Data"),
					(pScsiCmd[1] & 0x1)?_T("TRUE"):_T("FALSE"));

				// Obsolete
				//m_infoGen.GenerateTableEntry(strInfoCode,
				//	_T("Command Support Data"),
				//	(pScsiCmd[1] & 0x2)?_T("TRUE"):_T("FALSE"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Page or OpCode"),
					pScsiCmd[2]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Allocation Length"),
					pScsiCmd[3] << 8 | pScsiCmd[4]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[5]);
			}
			break;

		case SCSI_LOG_SELECT:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("LOG SELECT (0x4C)"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Save Parameters"),
					(pScsiCmd[1] & 0x1)?_T("TRUE"):_T("FALSE"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Parameter Code Reset"),
					(pScsiCmd[1] & 0x2)?_T("TRUE"):_T("FALSE"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Page Control"),
					pScsiCmd[2] >> 6);

				nParam = (pScsiCmd[7] << 8) | pScsiCmd[8];

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Parameter List Length"),
					nParam);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[9]);
			}
			break;

		case SCSI_LOG_SENSE:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("LOG SENSE (0x4D)"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Save Parameters"),
					(pScsiCmd[1] & 0x1)?_T("TRUE"):_T("FALSE"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Parameter pointer control"),
					(pScsiCmd[1] & 0x2) >> 1);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Page Code"),
					pScsiCmd[2] & 0x3F);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Page Control"),
					pScsiCmd[2] >> 6);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Parameter Pointer"),
					(pScsiCmd[5] << 8) | pScsiCmd[6]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Allocation Length"),
					(pScsiCmd[7] << 8) | pScsiCmd[8]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[9]);
			}
			break;

		case SCSI_MODE_SELECT6:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("MODE SELECT(6) (0x15)"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Save Parameters"),
					(pScsiCmd[1] & 0x1)?_T("TRUE"):_T("FALSE"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Page Format"),
					(pScsiCmd[1] & 0x10) >> 4);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Parameter List Length"),
					pScsiCmd[4]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[5]);
			}
			break;

		case SCSI_MODE_SELECT10:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("MODE SELECT(10) (0x55)"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Save Parameters"),
					(pScsiCmd[1] & 0x1)?_T("TRUE"):_T("FALSE"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Page Format"),
					(pScsiCmd[1] & 0x10) >> 4);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Parameter List Length"),
					(pScsiCmd[7] << 8) | pScsiCmd[8]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[9]);
			}
			break;

		case SCSI_MODE_SENSE6:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("MODE SENSE(6) (0x1A)"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Disable Block Descriptors"),
					(pScsiCmd[1] & 0x8)?_T("TRUE"):_T("FALSE"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Page Code"),
					pScsiCmd[2] & 0x3F);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Page Control"),
					pScsiCmd[2] >> 6);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Allocation Length"),
					pScsiCmd[4]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[5]);
			}
			break;

		case SCSI_MODE_SENSE10:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("MODE SENSE(10) (0x5A)"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Disable Block Descriptors"),
					(pScsiCmd[1] & 0x8)?_T("TRUE"):_T("FALSE"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Long LBA Accepted"),
					(pScsiCmd[1] & 0x10)?_T("TRUE"):_T("FALSE"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Page Code"),
					pScsiCmd[2] & 0x3F);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Page Control"),
					pScsiCmd[2] >> 6);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Allocation Length"),
					(pScsiCmd[7] << 8) | pScsiCmd[8]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[9]);
			}
			break;
			
		case SCSI_PERSISTENT_RESERVE_IN:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("PERSISTENT RESERVE IN (0x5E)"));
				
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Service Action"),
					pScsiCmd[1] & 0x1F);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Allocation Length"),
					(pScsiCmd[7] << 8) | pScsiCmd[8]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[9]);
			}
			break;

		case SCSI_PERSISTENT_RESERVE_OUT:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("PERSISTENT RESERVE OUT (0x5F)"));
				
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Service Action"),
					pScsiCmd[1] & 0x1F);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Type"),
					(pScsiCmd[2] & 0x0F));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Scope"),
					(pScsiCmd[2] & 0xF0) >> 4);


				nParam = (pScsiCmd[5] << 24) | \
						 (pScsiCmd[6] << 16) | \
						 (pScsiCmd[7] << 8)  | \
						 pScsiCmd[8];

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Parameter List Length"),
					nParam);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[9]);
			}
			break;

		case SCSI_PREVENT_ALW_MED_REM:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("PREVENT ALLOW MEDIUM REMOVAL (0x1E)"));
				
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Prevent"),
					pScsiCmd[4] & 0x03);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[5]);
			}
			break;

		case SCSI_READ_ATTRIBUTE:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("READ ATTRIBUTE (0x8C)"));
				
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Service Action"),
					pScsiCmd[1] & 0x1F);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Volume Number"),
					pScsiCmd[5]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Partition Number"),
					pScsiCmd[7]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("First Attribute Identifier"),
					pScsiCmd[8] << 8 | pScsiCmd[9]);

				nParam = (pScsiCmd[10] << 24) | \
						 (pScsiCmd[11] << 16) | \
						 (pScsiCmd[12] << 8) | \
						 pScsiCmd[13];

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Allocation Length"),
					nParam);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[15]);
			}
			break;

		case SCSI_READ_BUFFER:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("READ BUFFER (0x3C)"));
				
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Mode"),
					pScsiCmd[1] & 0x1F);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Buffer ID"),
					pScsiCmd[2]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Buffer Offset"),
					(pScsiCmd[3] << 16) | (pScsiCmd[4] << 8) | pScsiCmd[5]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Allocation Length"),
					(pScsiCmd[6] << 16) | (pScsiCmd[7] << 8) | pScsiCmd[8]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[9]);
			}
			break;

		case SCSI_READ_MEDIA_SERIALNUM:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("READ MEDIA SERIAL NUMBER (0xAB)"));
				
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Service Action"),
					pScsiCmd[1] & 0x1F);

				nParam = (pScsiCmd[6] << 24) | \
						 (pScsiCmd[7] << 16) | \
						 (pScsiCmd[8] << 8) | \
						 pScsiCmd[9];

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Allocation Length"),
					nParam);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[11]);			}
			break;

		case SCSI_RECEIVE_COPY_RESULTS:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("RECEIVE COPY RESULTS (0x84)"));
				
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Service Action"),
					pScsiCmd[1] & 0x1F);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("List Identifier"),
					pScsiCmd[2]);

				nParam = (pScsiCmd[10] << 24) | \
						 (pScsiCmd[11] << 16) | \
						 (pScsiCmd[12] << 8) | \
						 pScsiCmd[13];

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Allocation Length"),
					nParam);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[15]);
			}
			break;

		case SCSI_RECEIVE_DIAG_RESULTS:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("RECEIVE DIAGNOSTIC RESULTS (0x1C)"));
				
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Page Code Valid"),
					(pScsiCmd[1] & 0x01)?_T("TRUE"):_T("FALSE"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Page Code"),
					pScsiCmd[2]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Allocation Length"),
					(pScsiCmd[3] << 8) | pScsiCmd[4]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[5]);
			}
			break;

		case SCSI_RELEASE10:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("RELEASE(10) (0x57)"));
				
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Obsolete"),
					(pScsiCmd[1] & 0x01)?_T("TRUE"):_T("FALSE"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("LoginID"),
					(pScsiCmd[1] & 0x02) >> 1);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("3rd Party"),
					(pScsiCmd[1] & 0x10)?_T("TRUE"):_T("FALSE"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Obsolete"),
					pScsiCmd[2]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Third-Party Device ID"),
					pScsiCmd[3]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Parameter List Length"),
					(pScsiCmd[7] << 8) | pScsiCmd[8]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[9]);
			}
			break;

		case SCSI_RELEASE6:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("RELEASE(6) (0x17)"));
				
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Obsolete"),
					(pScsiCmd[1] & 0x01)?_T("TRUE"):_T("FALSE"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Obsolete Method"),
					(pScsiCmd[1] & 0x1E) >> 1);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Obsolete"),
					pScsiCmd[2]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[5]);
			}
			break;

		//case SCSI_SEND_KEY: (For MMC)
		case SCSI_REPORT_DEVICE_ID: //(For SPC)
			{
				if(MSD_SUBCLASS_MMC2 == m_protocolCode)
				{
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Operation Code"),
						_T("SEND KEY (0xA3)"));

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Parameter List Length"),
						(pScsiCmd[8] << 8) | pScsiCmd[9]);

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("KEY Format"),
						pScsiCmd[10] & 0x3F);

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("AGID"),
						(pScsiCmd[10] & 0xC0) >> 6);

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Control"),
						pScsiCmd[11]);
				}
				else
				{
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Operation Code"),
						_T("REPORT (0xA3)"));
					
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Service Action"),
						pScsiCmd[1] & 0x1F);

					nParam = (pScsiCmd[6] << 24) | \
							 (pScsiCmd[7] << 16) | \
							 (pScsiCmd[8] << 8)  | \
							 pScsiCmd[9];

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Allocation Length"),
						nParam);

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Control"),
						pScsiCmd[11]);
				}
			}
			break;

		case SCSI_REPORT_LUNS:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("REPORT LUNS (0xA0)"));
				
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Select Report"),
					pScsiCmd[2]);

				nParam = (pScsiCmd[6] << 24) | \
						 (pScsiCmd[7] << 16) | \
						 (pScsiCmd[8] << 8)  | \
						 pScsiCmd[9];

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Allocation Length"),
					nParam);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[11]);
			}
			break;

		case SCSI_REQUEST_SENSE:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("REQUEST SENSE (0x03)"));
				
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Allocation Length"),
					pScsiCmd[4]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[5]);
			}
			break;
		
		case SCSI_RESERVE10:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("RESERVE(10) (0x56)"));
				
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Obsolete"),
					(pScsiCmd[1] & 0x01)?_T("TRUE"):_T("FALSE"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("LoginID"),
					(pScsiCmd[1] & 0x02) >> 1);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("3rd Party"),
					(pScsiCmd[1] & 0x10)?_T("TRUE"):_T("FALSE"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Obsolete"),
					pScsiCmd[2]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Third-Party Device ID"),
					pScsiCmd[3]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Parameter List Length"),
					(pScsiCmd[7] << 8) | pScsiCmd[8]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[9]);
			}
			break;

		case SCSI_RESERVE6:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("RESERVE(6) (0x16)"));
				
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[5]);
			}
			break;

		case SCSI_SEND_DIAG:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("SEND DIAGNOSTIC (0x1D)"));
				
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("UNITOFFL"),
					pScsiCmd[1] & 0x01);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("DEVOFFL"),
					(pScsiCmd[1] & 0x02) >> 1);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("SELFTEST"),
					(pScsiCmd[1] & 0x04) >> 2);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Page Format"),
					(pScsiCmd[1] & 0x10) >> 4);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Self Test Code"),
					pScsiCmd[1] >> 5);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Parameter List Length"),
					(pScsiCmd[3] << 8) | pScsiCmd[4]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[5]);
			}
			break;

		//case SCSI_REPORT_KEY: (For MMC)
		case SCSI_SET_DEVICE_ID: // (For SPC)
			{
				if(MSD_SUBCLASS_MMC2 == m_protocolCode)
				{
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Operation Code"),
						_T("REPORT KEY (0xA4)"));

					nParam = (pScsiCmd[2] << 24) | \
							 (pScsiCmd[3] << 16) | \
							 (pScsiCmd[4] << 8)  | \
							 pScsiCmd[5];

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Reserved/Logical Block Address"),
						nParam);

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Allocation Length"),
						(pScsiCmd[8] << 8) | pScsiCmd[9]);

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("KEY Format"),
						pScsiCmd[10] & 0x3F);

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("AGID"),
						(pScsiCmd[10] & 0xC0) >> 6);

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Control"),
						pScsiCmd[11]);
				}
				else
				{
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Operation Code"),
						_T("SET (0xA4)"));
					
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Service Action"),
						pScsiCmd[1] & 0x1F);

					nParam = (pScsiCmd[6] << 24) | \
							 (pScsiCmd[7] << 16) | \
							 (pScsiCmd[8] << 8)  | \
							 pScsiCmd[9];

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Parameter List Length"),
						nParam);

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Control"),
						pScsiCmd[11]);
				}
			}
			break;

		case SCSI_TEST_UNIT_READY:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("TEST UNIT READY (0x0)"));
				
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[5]);
			}
			break;

		case SCSI_WRITE_ATTRIBUTE:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("READ ATTRIBUTE (0x8D)"));
				
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Volume Number"),
					pScsiCmd[5]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Partition Number"),
					pScsiCmd[7]);

				nParam = (pScsiCmd[10] << 24) | \
						 (pScsiCmd[11] << 16) | \
						 (pScsiCmd[12] << 8) | \
						 pScsiCmd[13];

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Parameter List Length"),
					nParam);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[15]);
			}
			break;

		case SCSI_WRITE_BUFFER:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("WRITE BUFFER (0x3B)"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Mode"),
					pScsiCmd[1] & 0x0F);
				
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Buffer ID"),
					pScsiCmd[2]);
				
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Buffer Offset"),
					(pScsiCmd[3] << 16) | (pScsiCmd[4] << 8) | pScsiCmd[5]);
				
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Parameter List Length"),
					(pScsiCmd[6] << 16) | (pScsiCmd[7] << 8) | pScsiCmd[8]);
				
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[9]);
			}
			break;

		case SCSI_RECEIVE:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("RECEIVE (0x08)"));
				
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Transfer Length"),
					(pScsiCmd[2] << 16) | (pScsiCmd[3] << 8) | pScsiCmd[4]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[5]);
			}
			break;

		case SCSI_SEND:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("SEND (0x0A)"));
				
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("AER"),
					pScsiCmd[1] & 0x01);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Transfer Length"),
					(pScsiCmd[2] << 16) | (pScsiCmd[3] << 8) | pScsiCmd[4]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[5]);
			}
			break;

		case SCSI_FORMAT_UNIT:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("FORMAT UNIT (0x04)"));

				if(MSD_SUBCLASS_MMC2 == m_subClassCode)
				{
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Format Code"),
						pScsiCmd[1] & 0x07);

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("CmpList"),
						(pScsiCmd[1] & 0x08) >> 3);

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("FmtData"),
						(pScsiCmd[1] & 0x10) >> 4);

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Interleave Value"),
						(pScsiCmd[3] <<  8) | pScsiCmd[4]);
				}
				
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[5]);
			}
			break;

		case SCSI_READ10:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("READ(10) (0x28)"));

				if(MSD_SUBCLASS_MMC2 == m_subClassCode)
				{
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Force Unit Access"),
						(pScsiCmd[1] & 0x08) >> 3);

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Disable Page Out"),
						(pScsiCmd[1] & 0x10) >> 4);

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("RDPROTECT"),
						(pScsiCmd[1] & 0xE0) >> 5);
				}

				nParam = (pScsiCmd[2] << 24) | \
						 (pScsiCmd[3] << 16) | \
						 (pScsiCmd[4] << 8)  | \
						 pScsiCmd[5];

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Logical Block Address"),
					nParam);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Transfer Length"),
					(pScsiCmd[7] << 8) | pScsiCmd[8]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[9]);
			}
			break;

		case SCSI_READ_CAPACITY:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("READ CAPACITY (0x25)"));

				if(MSD_SUBCLASS_MMC2 == m_subClassCode)
				{
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("RELADR"),
						pScsiCmd[1] & 0x01);

					nParam = (pScsiCmd[2] << 24) | \
							 (pScsiCmd[3] << 16) | \
							 (pScsiCmd[4] << 8)  | \
							 pScsiCmd[5];

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Logical Block Address"),
						nParam);

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("PMI"),
						pScsiCmd[8] & 0x01);				
				}
				
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[9]);
			}
			break;

		case SCSI_STARTSTOP_UNIT:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("START STOP UNIT (0x1B)"));
				
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("IMMED"),
					pScsiCmd[1] & 0x01);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("START"),
					pScsiCmd[4] & 0x01);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("LOEJ"),
					(pScsiCmd[4] & 0x02) >> 1);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Power Conditions"),
					(pScsiCmd[4] & 0xF0) >> 4);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[5]);
			}
			break;

		case SCSI_SYNC_CACHE:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("SYNCHRONIZE CACHE (0x35)"));

				if(MSD_SUBCLASS_MMC2 == m_protocolCode)
				{
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("RELADR"),
						pScsiCmd[1] & 0x01);
			
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("IMMED"),
						(pScsiCmd[1] & 0x02) >> 1);
			
					nParam = (pScsiCmd[2] << 24) | \
							 (pScsiCmd[3] << 16) | \
							 (pScsiCmd[4] << 8)  | \
							 pScsiCmd[5];

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Logical Block Address"),
						nParam);

					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("Number of Blocks"),
						(pScsiCmd[7] << 8) | pScsiCmd[8]);
				}
				
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[9]);
			}
			break;

		case SCSI_WRITE10:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("WRITE(10) (0x2A)"));
				
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Force Unit Access"),
					(pScsiCmd[1] & 0x08) >> 3);

				if(MSD_SUBCLASS_MMC2 == m_protocolCode)
				{
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("RELADR"),
						pScsiCmd[1] & 0x01);
			
					m_infoGen.GenerateTableEntry(strInfoCode,
						_T("DPO"),
						(pScsiCmd[1] & 0x10) >> 4);
				}

				nParam = (pScsiCmd[2] << 24) | \
						 (pScsiCmd[3] << 16) | \
						 (pScsiCmd[4] << 8)  | \
						 pScsiCmd[5];

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Logical Block Address"),
					nParam);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Transfer Length"),
					(pScsiCmd[7] << 8) | pScsiCmd[8]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[9]);
			}
			break;

		case SCSI_VERIFY:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("VERIFY (0x2F)"));
				
				nParam = (pScsiCmd[2] << 24) | \
						 (pScsiCmd[3] << 16) | \
						 (pScsiCmd[4] << 8)  | \
						 pScsiCmd[5];

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Logical Block Address"),
					nParam);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Verification Length"),
					(pScsiCmd[7] << 8) | pScsiCmd[8]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[9]);
			}
			break;

		case SCSI_ERASE10:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("ERASE(10) (0x2C)"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("RELADR"),
					pScsiCmd[1] & 0x01);
		
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("ERA"),
					(pScsiCmd[1] & 0x04) >> 2);
		
				nParam = (pScsiCmd[2] << 24) | \
						 (pScsiCmd[3] << 16) | \
						 (pScsiCmd[4] << 8)  | \
						 pScsiCmd[5];

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Logical Block Address"),
					nParam);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Transfer Length"),
					(pScsiCmd[7] << 8) | pScsiCmd[8]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[9]);
			}
			break;

		case SCSI_READ12:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("READ(12) (0xA8)"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Force Unit Access"),
					(pScsiCmd[1] & 0x08) >> 3);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Disable Page Out"),
					(pScsiCmd[1] & 0x10) >> 4);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("RDPROTECT"),
					(pScsiCmd[1] & 0xE0) >> 5);

				nParam = (pScsiCmd[2] << 24) | \
						 (pScsiCmd[3] << 16) | \
						 (pScsiCmd[4] << 8)  | \
						 pScsiCmd[5];

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Logical Block Address"),
					nParam);

				nParam = (pScsiCmd[6] << 24) | \
						 (pScsiCmd[7] << 16) | \
						 (pScsiCmd[8] << 8)  | \
						 pScsiCmd[9];

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Transfer Length"),
					nParam);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[11]);
			}
			break;

		case SCSI_SEEK10:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("SEEK(10) (0x2B)"));

				nParam = (pScsiCmd[2] << 24) | \
						 (pScsiCmd[3] << 16) | \
						 (pScsiCmd[4] << 8)  | \
						 pScsiCmd[5];

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Logical Block Address"),
					nParam);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[9]);
			}
			break;

		case SCSI_BLANK:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("BLANK (0xA1)"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Blanking Type"),
					pScsiCmd[1] & 0x07);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("IMMED"),
					(pScsiCmd[1] & 0x10) >> 4);

				nParam = (pScsiCmd[2] << 24) | \
						 (pScsiCmd[3] << 16) | \
						 (pScsiCmd[4] << 8)  | \
						 pScsiCmd[5];

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Start Address/Track Number"),
					nParam);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[11]);
			}
			break;

		case SCSI_CLOSETRACK:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("CLOSE TRACK/SESSION (0x5B)"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("IMMED"),
					pScsiCmd[1] & 0x01);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Track"),
					pScsiCmd[2] & 0x01);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Session"),
					(pScsiCmd[2] & 0x02) >> 1);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Track Number"),
					(pScsiCmd[4] << 8) | pScsiCmd[5]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[9]);
			}
			break;

		case SCSI_GET_CONFIGURATION:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("GET CONFIGURATION (0x46)"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Requested Type"),
					pScsiCmd[1] & 0x03);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Starting Feature Number"),
					(pScsiCmd[2] << 8) | pScsiCmd[3]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Allocation Length"),
					(pScsiCmd[7] << 8) | pScsiCmd[8]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[9]);
			}
			break;

		case SCSI_GET_EVENT_NOTIF:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("GET EVENT/STATUS NOTIFICATION (0x4A)"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("IMMED"),
					pScsiCmd[1] & 0x01);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Notification Class Request"),
					pScsiCmd[4]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Allocation Length"),
					(pScsiCmd[7] << 8) | pScsiCmd[8]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[9]);
			}
			break;

		case SCSI_GET_PERF:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("GET PERFORMANCE (0xAC)"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Except"),
					pScsiCmd[1] & 0x03);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Write"),
					(pScsiCmd[1] & 0x04) >> 2);
				
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Tolerance"),
					(pScsiCmd[1] & 0x18) >> 3);
				

				nParam = (pScsiCmd[2] << 24) | \
						 (pScsiCmd[3] << 16) | \
						 (pScsiCmd[4] << 8)  | \
						 pScsiCmd[5];

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Starting LBA"),
					nParam);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Maximum Number of Descriptors"),
					(pScsiCmd[8] << 8) | pScsiCmd[9]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[11]);
			}
			break;

		case SCSI_LOAD_UNLOAD:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("LOAD/UNLOAD MEDIUM (0xA6)"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("IMMED"),
					pScsiCmd[1] & 0x01);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Start"),
					pScsiCmd[4] & 0x01);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("LoUnlo"),
					(pScsiCmd[4] & 0x02) >> 1);
				
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("SLOT"),
					pScsiCmd[8]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[11]);
			}
			break;

		case SCSI_MECHANISM_STATUS:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("MECHANISM STATUS (0xBD)"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Allocation Length"),
					(pScsiCmd[8] << 8) | pScsiCmd[9]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[11]);
			}
			break;
		
		case SCSI_PAUSE_RESUME:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("PAUSE/RESUME (0x4B)"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Resume"),
					pScsiCmd[8] & 0x01);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[9]);
			}
			break;

		case SCSI_PLAY_AUDIO10:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("PLAY AUDIO(10) (0x45)"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("RELADR"),
					pScsiCmd[1] & 0x01);

				nParam = (pScsiCmd[2] << 24) | \
						 (pScsiCmd[3] << 16) | \
						 (pScsiCmd[4] << 8)  | \
						 pScsiCmd[5];

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Starting Logical Block Address"),
					nParam);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Play Length"),
					(pScsiCmd[7] << 8) | pScsiCmd[8]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[9]);
			}
			break;
					
		case SCSI_PLAY_AUDIO12:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("PLAY AUDIO(12) (0xA5)"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("RELADR"),
					pScsiCmd[1] & 0x01);

				nParam = (pScsiCmd[2] << 24) | \
						 (pScsiCmd[3] << 16) | \
						 (pScsiCmd[4] << 8)  | \
						 pScsiCmd[5];

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Starting Logical Block Address"),
					nParam);

				nParam = (pScsiCmd[6] << 24) | \
						 (pScsiCmd[7] << 16) | \
						 (pScsiCmd[8] << 8)  | \
						 pScsiCmd[9];

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Play Length"),
					nParam);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[11]);
			}
			break;
					
		case SCSI_PLAY_AUDIO_MSF:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("PLAY AUDIO MSF (0x47)"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Starting M Field"),
					pScsiCmd[3]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Starting S Field"),
					pScsiCmd[4]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Starting F Field"),
					pScsiCmd[5]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Ending M Field"),
					pScsiCmd[6]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Ending S Field"),
					pScsiCmd[7]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Ending F Field"),
					pScsiCmd[8]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[9]);
			}
			break;
					
		case SCSI_PLAY_CD:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("PLAY CD (0xBC)"));
			}
			break;
			
		case SCSI_READ_BUFF_CAPACITY:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("READ BUFFER CAPACITY (0x5C)"));
			}
			break;
			
		case SCSI_READ_CD:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("READ CD (0xBE)"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("RELADR"),
					pScsiCmd[1] & 0x01);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Expected Sector Type"),
					(pScsiCmd[1] & 0x1C) >> 2);

				nParam = (pScsiCmd[2] << 24) | \
						 (pScsiCmd[3] << 16) | \
						 (pScsiCmd[4] << 8)  | \
						 pScsiCmd[5];

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Starting Logical Block Address"),
					nParam);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Transfer Length"),
					(pScsiCmd[6] << 16) | (pScsiCmd[7] << 8) | pScsiCmd[8]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Error Field"),
					(pScsiCmd[9] & 0x06) >> 1);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("EDC & ECC"),
					(pScsiCmd[9] & 0x08) >> 3);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("User Data"),
					(pScsiCmd[9] & 0x10) >> 4);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Header Codes"),
					(pScsiCmd[9] & 0x60) >> 5);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("SYNC"),
					(pScsiCmd[9] & 0x80) >> 7);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Sub-channel Selection Bits"),
					pScsiCmd[10] & 0x07);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[11]);
			}
			break;
		
		case SCSI_READ_CD_MSF:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("READ CD MSF (0xB9)"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Sector Type"),
					(pScsiCmd[1] & 0x1C) >> 2);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Starting M Field"),
					pScsiCmd[3]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Starting S Field"),
					pScsiCmd[4]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Starting F Field"),
					pScsiCmd[5]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Ending M Field"),
					pScsiCmd[6]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Ending S Field"),
					pScsiCmd[7]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Ending F Field"),
					pScsiCmd[8]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Error Field"),
					(pScsiCmd[9] & 0x06) >> 1);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("EDC & ECC"),
					(pScsiCmd[9] & 0x08) >> 3);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("User Data"),
					(pScsiCmd[9] & 0x10) >> 4);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Header Codes"),
					(pScsiCmd[9] & 0x60) >> 5);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("SYNC"),
					(pScsiCmd[9] & 0x80) >> 7);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Sub-channel Selection Bits"),
					pScsiCmd[10] & 0x07);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[11]);
			}
			break;
				
		case SCSI_READ_DISKINFO:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("READ DISC INFORMATION (0x51)"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Allocation Length"),
					(pScsiCmd[7] << 8) | pScsiCmd[8]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[9]);
			}
			break;
				
		case SCSI_READ_DVD_STRUCTURE:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("READ DVD STRUCTURE (0xAD)"));

				nParam = (pScsiCmd[2] << 24) | \
						 (pScsiCmd[3] << 16) | \
						 (pScsiCmd[4] << 8)  | \
						 pScsiCmd[5];

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Address"),
					nParam);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Layer Number"),
					pScsiCmd[6]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Format"),
					pScsiCmd[7]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Allocation Length"),
					(pScsiCmd[8] << 8) | pScsiCmd[9]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("AGID"),
					(pScsiCmd[10] & 0xC0) >> 6);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[11]);
			}
			break;
				
		case SCSI_READ_FORMAT_CAPAC:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("READ FORMAT CAPACITIES (0x23)"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Allocation Length"),
					(pScsiCmd[7] << 8) | pScsiCmd[8]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[9]);
			}
			break;
		
		case SCSI_READ_HEADER:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("READ HEADER (0x44)"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("MSF"),
					(pScsiCmd[1] & 0x02) >> 1);

				nParam = (pScsiCmd[2] << 24) | \
						 (pScsiCmd[3] << 16) | \
						 (pScsiCmd[4] << 8)  | \
						 pScsiCmd[5];

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Logical Block Address"),
					nParam);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Allocation Length"),
					(pScsiCmd[7] << 8) | pScsiCmd[8]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[9]);
			}
			break;
							
		case SCSI_READ_MASTER_CUE:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("READ MASTER CUE (0x59)"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Sheet Number"),
					pScsiCmd[4]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Allocation Length"),
					(pScsiCmd[6] << 16) | (pScsiCmd[7] << 8) | pScsiCmd[8]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[9]);
			}
			break;
					
		case SCSI_READ_SUB_CHANNEL:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("READ SUB-CHANNEL (0x42)"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("MSF"),
					(pScsiCmd[1] & 0x02) >> 1);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("SUBQ"),
					(pScsiCmd[2] & 0x40) >> 6);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Sub-channel Parameter List"),
					pScsiCmd[3]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Track Number"),
					pScsiCmd[6]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Allocation Length"),
					(pScsiCmd[7] << 8) | pScsiCmd[8]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[9]);
			}
			break;

		case SCSI_READ_TOC_PMA_ATIP:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("READ TOC/PMA/ATIP (0x43)"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("MSF"),
					(pScsiCmd[1] & 0x02) >> 1);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Format"),
					pScsiCmd[2] & 0x0F);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Track/Session Number"),
					pScsiCmd[6]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Allocation Length"),
					(pScsiCmd[7] << 8) | pScsiCmd[8]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[9]);
			}
			break;

		case SCSI_READ_TRACK_INFORMATION:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("READ TRACK INFORMATION (0x52)"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Address/Number Type"),
					pScsiCmd[1] & 0x03);

				nParam = (pScsiCmd[2] << 24) | \
						 (pScsiCmd[3] << 16) | \
						 (pScsiCmd[4] << 8)  | \
						 pScsiCmd[5];

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("LBA/Track/Session Number"),
					nParam);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Allocation Length"),
					(pScsiCmd[7] << 8) | pScsiCmd[8]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[9]);
			}
			break;
					
		case SCSI_REPAIR_TRACK:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("REPAIR TRACK (0x58)"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Track Number"),
					(pScsiCmd[4] << 8) | pScsiCmd[5]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[9]);
			}
			break;

	
		case SCSI_RESERVE_TRACK:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("RESERVE TRACK (0x53)"));

				nParam = (pScsiCmd[5] << 24) | \
						 (pScsiCmd[6] << 16) | \
						 (pScsiCmd[7] << 8)  | \
						 pScsiCmd[8];

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Reservation Size"),
					nParam);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[9]);
			}
			break;
			
		case SCSI_SCAN:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("SCAN (0xBA)"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("RELADR"),
					pScsiCmd[1] & 0x01);
		
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Direct"),
					(pScsiCmd[1] & 0x10) >> 4);
		
				nParam = (pScsiCmd[2] << 24) | \
						 (pScsiCmd[3] << 16) | \
						 (pScsiCmd[4] << 8)  | \
						 pScsiCmd[5];

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Scan Starting Address Field"),
					nParam);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Type"),
					(pScsiCmd[9] & 0xC0) >> 6);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[11]);
			}
			break;

		case SCSI_SEND_CUE_SHEET:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("SEND CUE SHEET (0x5D)"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Cue Sheet Size"),
					(pScsiCmd[6] << 16) | (pScsiCmd[7] << 8) | pScsiCmd[8]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[9]);
			}
			break;

		case SCSI_SEND_DVD_STRUCTURE:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("SEND DVD STRUCTURE (0xBF)"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Format"),
					pScsiCmd[7]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Structure Data Length"),
					(pScsiCmd[8] << 8) | pScsiCmd[9]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[11]);
			}
			break;

		case SCSI_SEND_EVENT:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("SEND EVENT (0xA2)"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("IMMED"),
					pScsiCmd[1] & 0x01);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Parameter List Length"),
					(pScsiCmd[8] << 8) | pScsiCmd[9]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[11]);
			}
			break;

		case SCSI_SEND_OPC_INFORMATION:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("SEND OPC INFORMATION (0x54)"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("DoOpc"),
					pScsiCmd[1] & 0x01);
				
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Parameter List Length"),
					(pScsiCmd[7] << 8) | pScsiCmd[8]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[9]);
			}
			break;

		case SCSI_SET_CD_SPEED:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("SET CD SPEED (0xBB)"));
			}
			break;

		case SCSI_SET_READ_AHEAD:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("SET READ AHEAD (0xA7)"));

				nParam = (pScsiCmd[2] << 24) | \
						 (pScsiCmd[3] << 16) | \
						 (pScsiCmd[4] << 8)  | \
						 pScsiCmd[5];

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Trigger Logical Block Address"),
					nParam);

				nParam = (pScsiCmd[6] << 24) | \
						 (pScsiCmd[7] << 16) | \
						 (pScsiCmd[8] << 8)  | \
						 pScsiCmd[9];

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Read Ahead Logical Block Address"),
					nParam);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[11]);
			}
			break;
		
		case SCSI_SET_STREAMING:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("SET STREAMING (0xB6)"));
	
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Parameter List Length"),
					(pScsiCmd[9] << 8) | pScsiCmd[10]);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[11]);
			}
			break;

		case SCSI_STOP_PLAY_SCAN:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("STOP PLAY/SCAN (0x4E)"));
	
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[9]);
			}
			break;

	
	case SCSI_WRITE_AND_VERIFY10:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("WRITE AND VERIFY(10) (0x2E)"));

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("RELADR"),
					pScsiCmd[1] & 0x01);
		
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("BytChk(0)"),
					(pScsiCmd[1] & 0x02) >> 1);
		
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("DPO(0)"),
					(pScsiCmd[1] & 0x10) >> 4);
		
				nParam = (pScsiCmd[2] << 24) | \
						 (pScsiCmd[3] << 16) | \
						 (pScsiCmd[4] << 8)  | \
						 pScsiCmd[5];

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Logical Block Address"),
					nParam);

				nParam = (pScsiCmd[6] << 24) | \
						 (pScsiCmd[7] << 16) | \
						 (pScsiCmd[8] << 8)  | \
						 pScsiCmd[9];

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Transfer Length"),
					nParam);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[11]);
			}
			break;

	case SCSI_WRITE12:
			{
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Operation Code"),
					_T("WRITE(12) (0xAA)"));
				
				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Force Unit Access"),
					(pScsiCmd[1] & 0x08) >> 3);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("TSR"),
					(pScsiCmd[1] & 0x02) >> 1);

				nParam = (pScsiCmd[2] << 24) | \
							(pScsiCmd[3] << 16) | \
							(pScsiCmd[4] << 8)  | \
							pScsiCmd[5];

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Logical Block Address"),
					nParam);

				nParam = (pScsiCmd[6] << 24) | \
							(pScsiCmd[7] << 16) | \
							(pScsiCmd[8] << 8)  | \
							pScsiCmd[9];

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Transfer Length"),
					nParam);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Streaming"),
					(pScsiCmd[10] & 0x80) >> 7);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("VNR"),
					(pScsiCmd[10] & 0x40) >> 6);

				m_infoGen.GenerateTableEntry(strInfoCode,
					_T("Control"),
					pScsiCmd[11]);		
			}
			break;
	
	default:
			bRetVal = FALSE;
			break;
		}

		m_infoGen.GenerateTableSeperatorEpilog(strInfoCode);
		m_infoGen.GenerateTableEpilog(strInfoCode);

	}while(FALSE);

	return bRetVal;
}

/*
DESCRIPTION:

  Generate SCSI Command Text

ARGUMENTS:

  [IN] pPacket		- Packet buffer

  [IN] nPacketLen	- Packet length

  [OUT] strReqText	- Request Text

RETURN:

  BOOL
*/
BOOL CMSDInfoGen::GetSCSICommandText(PUCHAR pPacket, ULONG nPacketLen, 
									 CString& strReqText)
{
	BOOL bRetVal = TRUE;

	do
	{
		// CSW

		if(MSD_BONLY_CSW_SIGNATURE == (ULONG)*(PULONG(&pPacket[0])))
		{
			if(nPacketLen < MSD_BONLY_CSW_LEN)
			{
				bRetVal = FALSE;
				break;
			}

			switch(pPacket[12])
			{
			case 0x0:
				strReqText = _T("Cmd:Passed");
				break;

			case 0x1:
				strReqText = _T("Cmd:Failed");
				break;

			case 0x2:
				strReqText = _T("Error");
				break;

			default:
				bRetVal = FALSE;
				break;
			}

			break;
		}

		// CBW

		// Validate : Check CBW signature

		if((nPacketLen < MSD_BONLY_CBW_LEN) || \
			MSD_BONLY_CBW_SIGNATURE != (ULONG)*(PULONG(&pPacket[0])))
		{
			bRetVal = FALSE;
			break;
		}
		
		// Decode SCSI Command Type

		switch(pPacket[15])
		{
		case SCSI_EXTENDED_COPY:
			strReqText = _T("ExtendedCopy");
			break;

		case SCSI_INQUIRY:
			strReqText = _T("Inquiry");
			break;

		case SCSI_LOG_SELECT:
			strReqText = _T("LogSelect");
			break;

		case SCSI_LOG_SENSE:
			strReqText = _T("LogSense");
			break;

		case SCSI_MODE_SELECT6:
			strReqText = _T("ModeSelect6");
			break;

		case SCSI_MODE_SELECT10:
			strReqText = _T("ModeSelect10");
			break;

		case SCSI_MODE_SENSE6:
			strReqText = _T("ModeSense6");
			break;

		case SCSI_MODE_SENSE10:
			strReqText = _T("ModeSense10");
			break;
			
		case SCSI_PERSISTENT_RESERVE_IN:
			strReqText = _T("PersistentReserveIn");
			break;

		case SCSI_PERSISTENT_RESERVE_OUT:
			strReqText = _T("PersistentReserveOut");
			break;

		case SCSI_PREVENT_ALW_MED_REM:
			strReqText = _T("PreventAllowMediumRemoval");
			break;

		case SCSI_READ_ATTRIBUTE:
			strReqText = _T("ReadAttribute");
			break;

		case SCSI_READ_BUFFER:
			strReqText = _T("ReadBuffer");
			break;

		case SCSI_READ_MEDIA_SERIALNUM:
			strReqText = _T("ReadMediaSerialNum");
			break;

		case SCSI_RECEIVE_COPY_RESULTS:
			strReqText = _T("RcvCopyResults");
			break;

		case SCSI_RECEIVE_DIAG_RESULTS:
			strReqText = _T("RcvDiagResults");
			break;

		case SCSI_RELEASE10:
			strReqText = _T("Release10");
			break;

		case SCSI_RELEASE6:
			strReqText = _T("Release6");
			break;

		//case SCSI_SEND_KEY: (For MMC)
		case SCSI_REPORT_DEVICE_ID: //(For SPC)
			{
				if(MSD_SUBCLASS_MMC2 == m_protocolCode)
				{
					strReqText = _T("SendKey");
				}
				else
				{
					strReqText = _T("Report");
				}
			}
			break;

		case SCSI_REPORT_LUNS:
			strReqText = _T("ReportLuns");
			break;

		case SCSI_REQUEST_SENSE:
			strReqText = _T("RequestSense");
			break;
		
		case SCSI_RESERVE10:
			strReqText = _T("Reserve10");
			break;

		case SCSI_RESERVE6:
			strReqText = _T("Reserve6");
			break;

		case SCSI_SEND_DIAG:
			strReqText = _T("SendDiag");
			break;

		//case SCSI_REPORT_KEY: (For MMC)
		case SCSI_SET_DEVICE_ID: // (For SPC)
			{
				if(MSD_SUBCLASS_MMC2 == m_protocolCode)
				{
					strReqText = _T("ReportKey");
				}
				else
				{
					strReqText = _T("SET");
				}
			}
			break;

		case SCSI_TEST_UNIT_READY:
			strReqText = _T("TestUnitReady");
			break;

		case SCSI_WRITE_ATTRIBUTE:
			strReqText = _T("WriteAttribute");
			break;

		case SCSI_WRITE_BUFFER:
			strReqText = _T("WriteBuffer");
			break;

		case SCSI_RECEIVE:
			strReqText = _T("Receive");
			break;

		case SCSI_SEND:
			strReqText = _T("Send");
			break;

		case SCSI_FORMAT_UNIT:
			strReqText = _T("FormatUnit");
			break;

		case SCSI_READ10:
			strReqText = _T("Read10");
			break;

		case SCSI_READ_CAPACITY:
			strReqText = _T("ReadCapacity");
			break;

		case SCSI_STARTSTOP_UNIT:
			strReqText = _T("StartStopUnit");
			break;

		case SCSI_SYNC_CACHE:
			strReqText = _T("SyncCache");
			break;

		case SCSI_WRITE10:
			strReqText = _T("Write10");
			break;

		case SCSI_VERIFY:
			strReqText = _T("Verify");
			break;

		case SCSI_ERASE10:
			strReqText = _T("Erase10");
			break;

		case SCSI_READ12:
			strReqText = _T("Read12");
			break;

		case SCSI_SEEK10:
			strReqText = _T("Seek10");
			break;

		case SCSI_BLANK:
			strReqText = _T("Blank");
			break;

		case SCSI_CLOSETRACK:
			strReqText = _T("CloseTrack");
			break;

		case SCSI_GET_CONFIGURATION:
			strReqText = _T("GetConfiguration");
			break;

		case SCSI_GET_EVENT_NOTIF:
			strReqText = _T("GetEventStatusNotification");
			break;

		case SCSI_GET_PERF:
			strReqText = _T("GetPerformance");
			break;

		case SCSI_LOAD_UNLOAD:
			strReqText = _T("LoadUnload");
			break;

		case SCSI_MECHANISM_STATUS:
			strReqText = _T("MechanismStatus");
			break;
		
		case SCSI_PAUSE_RESUME:
			strReqText = _T("PauseResume");
			break;

		case SCSI_PLAY_AUDIO10:
			strReqText = _T("PlayAudio10");
			break;
					
		case SCSI_PLAY_AUDIO12:
			strReqText = _T("PlayAudio12");
			break;
					
		case SCSI_PLAY_AUDIO_MSF:
			strReqText = _T("PlayAudioMSF");
			break;
					
		case SCSI_PLAY_CD:
			strReqText = _T("PlayCD");
			break;
			
		case SCSI_READ_BUFF_CAPACITY:
			strReqText = _T("ReadBufferCapacity");
			break;
			
		case SCSI_READ_CD:
			strReqText = _T("ReadCD");
			break;
		
		case SCSI_READ_CD_MSF:
			strReqText = _T("ReadCDMSF");
			break;
				
		case SCSI_READ_DISKINFO:
			strReqText = _T("ReadDiskInfo");
			break;
				
		case SCSI_READ_DVD_STRUCTURE:
			strReqText = _T("ReadDVDStructure");
			break;
				
		case SCSI_READ_FORMAT_CAPAC:
			strReqText = _T("ReadFormatCapacities");
			break;
		
		case SCSI_READ_HEADER:
			strReqText = _T("ReadHeader");
			break;
							
		case SCSI_READ_MASTER_CUE:
			strReqText = _T("ReadMasterCue");
			break;
					
		case SCSI_READ_SUB_CHANNEL:
			strReqText = _T("ReadSubChannel");
			break;

		case SCSI_READ_TOC_PMA_ATIP:
			strReqText = _T("ReadTOC_PMA_ATIP");
			break;

		case SCSI_READ_TRACK_INFORMATION:
			strReqText = _T("ReadTrackInfo");
			break;
					
		case SCSI_REPAIR_TRACK:
			strReqText = _T("RepairTrack");
			break;

		case SCSI_RESERVE_TRACK:
			strReqText = _T("ReserveTrack");
			break;
			
		case SCSI_SCAN:
			strReqText = _T("Scan");
			break;

		case SCSI_SEND_CUE_SHEET:
			strReqText = _T("SendCueSheet");
			break;

		case SCSI_SEND_DVD_STRUCTURE:
			strReqText = _T("SendDVDStructure");
			break;

		case SCSI_SEND_EVENT:
			strReqText = _T("SendEvent");
			break;

		case SCSI_SEND_OPC_INFORMATION:
			strReqText = _T("SendOPCInfo");
			break;

		case SCSI_SET_CD_SPEED:
			strReqText = _T("SetCDSpeed");
			break;

		case SCSI_SET_READ_AHEAD:
			strReqText = _T("SetReadAhead");
			break;
		
		case SCSI_SET_STREAMING:
			strReqText = _T("SetStreaming");
			break;

		case SCSI_STOP_PLAY_SCAN:
			strReqText = _T("StopPlayScan");
			break;

		case SCSI_WRITE_AND_VERIFY10:
			strReqText = _T("Write&Verify10");
			break;

		case SCSI_WRITE12:
			strReqText = _T("Write12");
			break;

		default:
			bRetVal = FALSE;
			break;
		}

	}while(FALSE);

	return bRetVal;
}
