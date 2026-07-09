// MSDInfoGen.h: interface for the CMSDInfoGen class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_MSDINFOGEN_H__7E5EF9AE_96D2_49A3_BE38_DD8168FA769B__INCLUDED_)
#define AFX_MSDINFOGEN_H__7E5EF9AE_96D2_49A3_BE38_DD8168FA769B__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "..\HIDDecoder\InfoGen.h"
#include "..\USBTrace\DeviceClassManager.h"

#ifdef _MSD_INFOGEN_DLL
	#define MSDINFOGEN_API __declspec(dllexport)
#else
	#define MSDINFOGEN_API __declspec(dllimport)
#endif

/////////////////////////////////
// Mass Storage Sub Class Codes
/////////////////////////////////

#define MSD_SUBCLASS_RBC		0x01	// Reduced Block Command Set
#define MSD_SUBCLASS_MMC2		0x02	// Multimedia Command Set
#define MSD_SUBLCASS_SPC2		0x06	// SCSI Transparent Command Set
#define MSD_SUBCLASS_INVALID	0xFF

/////////////////////////////////
// Mass Storage Protocol Codes
/////////////////////////////////

#define MSD_PROTOCOL_CBI_WITHCCI	0x00	// CBI with Command Completion Interrupt
#define MSD_PROTOCOL_CBI_WITHOUTCCI	0x01	// CBI without Command Completion Interrupt
#define MSD_PROTOCOL_BULKONLY		0x50	// Bulk Only Protocol
#define MSD_PROTOCOL_INVALID		0xFF	

/////////////////////////////////
// Mass Storage Request Codes
/////////////////////////////////

#define MSD_REQUEST_RESET			0xFF
#define MSD_REQUEST_GET_MAX_LUN		0xFE

/////////////////////////////////
// Bulk Only related codes
/////////////////////////////////

#define MSD_BONLY_CBW_SIGNATURE		0x43425355
#define MSD_BONLY_CSW_SIGNATURE		0x53425355

#define MSD_BONLY_CBW_LEN			31
#define MSD_BONLY_CSW_LEN			13

/////////////////////////////////
// SCSI Command Codes
/////////////////////////////////

// SPC-3
#define SCSI_EXTENDED_COPY			0x83
#define SCSI_INQUIRY				0x12
#define SCSI_LOG_SELECT				0x4C
#define SCSI_LOG_SENSE				0x4D
#define SCSI_MODE_SELECT6			0x15
#define SCSI_MODE_SELECT10			0x55
#define SCSI_MODE_SENSE6			0x1A
#define SCSI_MODE_SENSE10			0x5A
#define SCSI_PERSISTENT_RESERVE_IN	0x5E
#define SCSI_PERSISTENT_RESERVE_OUT	0x5F
#define SCSI_PREVENT_ALW_MED_REM	0x1E
#define SCSI_READ_ATTRIBUTE			0x8C
#define SCSI_READ_BUFFER			0x3C
#define SCSI_READ_MEDIA_SERIALNUM	0xAB
#define SCSI_RECEIVE_COPY_RESULTS	0x84
#define SCSI_RECEIVE_DIAG_RESULTS	0x1C
#define SCSI_RELEASE10				0x57
#define SCSI_RELEASE6				0x17
#define SCSI_REPORT_DEVICE_ID		0xA3
#define SCSI_REPORT_LUNS			0xA0
#define SCSI_REQUEST_SENSE			0x03
#define SCSI_RESERVE10				0x56
#define SCSI_RESERVE6				0x16
#define SCSI_SEND_DIAG				0x1D
#define SCSI_SET_DEVICE_ID			0xA4
#define SCSI_TEST_UNIT_READY		0x00
#define SCSI_WRITE_ATTRIBUTE		0x8D
#define SCSI_WRITE_BUFFER			0x3B
#define SCSI_RECEIVE				0x08
#define SCSI_SEND					0x0A

// RBC
#define SCSI_FORMAT_UNIT			0x04
#define SCSI_READ10					0x28
#define SCSI_READ_CAPACITY			0x25
#define SCSI_STARTSTOP_UNIT			0x1B
#define SCSI_SYNC_CACHE				0x35
#define SCSI_WRITE10				0x2A
#define SCSI_VERIFY					0x2F

// SBC
#define SCSI_ERASE10				0x2C
#define SCSI_READ12					0xA8
#define SCSI_SEEK10					0x2B

// MMC-5
#define SCSI_BLANK					0xA1
#define SCSI_CLOSETRACK				0x5B
#define SCSI_GET_CONFIGURATION		0x46
#define SCSI_GET_EVENT_NOTIF		0x4A
#define SCSI_GET_PERF				0xAC
#define SCSI_LOAD_UNLOAD			0xA6
#define SCSI_MECHANISM_STATUS		0xBD
#define SCSI_PAUSE_RESUME			0x4B
#define SCSI_PLAY_AUDIO10			0x45
#define SCSI_PLAY_AUDIO12			0xA5
#define SCSI_PLAY_AUDIO_MSF			0x47
#define SCSI_PLAY_CD				0xBC
#define SCSI_READ_BUFF_CAPACITY		0x5C
#define SCSI_READ_CD				0xBE
#define SCSI_READ_CD_MSF			0xB9
#define SCSI_READ_CAPACITY			0x25
#define SCSI_READ_DISKINFO			0x51
#define SCSI_READ_DVD_STRUCTURE		0xAD
#define SCSI_READ_FORMAT_CAPAC		0x23
#define SCSI_READ_HEADER			0x44
#define SCSI_READ_MASTER_CUE		0x59
#define SCSI_READ_SUB_CHANNEL		0x42
#define SCSI_READ_TOC_PMA_ATIP		0x43
#define SCSI_READ_TRACK_INFORMATION 0x52
#define SCSI_REPAIR_TRACK			0x58
#define SCSI_REPORT_KEY				0xA4
#define SCSI_RESERVE_TRACK			0x53
#define SCSI_SCAN					0xBA
#define SCSI_SEND_CUE_SHEET			0x5D
#define SCSI_SEND_DVD_STRUCTURE		0xBF
#define SCSI_SEND_EVENT				0xA2
#define SCSI_SEND_KEY				0xA3
#define SCSI_SEND_OPC_INFORMATION	0x54
#define SCSI_SET_CD_SPEED			0xBB
#define SCSI_SET_READ_AHEAD			0xA7
#define SCSI_SET_STREAMING			0xB6
#define SCSI_STOP_PLAY_SCAN			0x4E
#define SCSI_SYNCHRONIZE_CACHE		0x35
#define SCSI_WRITE10				0x2A
#define SCSI_WRITE_AND_VERIFY10		0x2E
#define SCSI_WRITE12				0xAA

class CMSDInfoGen : public CClassInfoGen  
{
// Operations
public:
	CMSDInfoGen();

	virtual ~CMSDInfoGen();

	virtual BOOL Init(UCHAR subClassCode, UCHAR protocolCode);

	virtual BOOL GetInfoCode(int nStyle, UCHAR byRequestType, UCHAR byRequest, 
					USHORT wValue, USHORT wIndex, BOOL in, PUCHAR pData, 
					ULONG nDataLen, PCHAR pchInfoBuffer, PUSHORT pInfoBufferLen);

	virtual BOOL GetRequestText(UCHAR byRequestType, UCHAR byRequest,
		USHORT wValue, USHORT wIndex,
		PUCHAR pData, ULONG nDataLen,
		PCHAR pchReqBuffer, PUSHORT pReqBufferLen);

	virtual BOOL GetDeviceClassDetails(int nStyle, 
		PUSB_CONFIGURATION_DESCRIPTOR configDesc, ULONG configDescLen,
		PCHAR pchInfoBuffer, PUSHORT pInfoBufferLen);

	virtual void Release();

// Attributes
private:
	CInfoGen m_infoGen;

	// Whether class decoder is initialized
	BOOL m_bInitialized;

	// SubClass : RBC/MMC2/SP2
	UCHAR m_subClassCode;	

	// Protocol : CBI / Bulk Only
	UCHAR m_protocolCode;	

// Operations
private:
	BOOL GenerateBulkOnlyPacketInfo(PUCHAR pPacket, ULONG nPacketLen, 
		CString& strInfoCode);

	BOOL GenerateSCSICommandInfo(PUCHAR pScsiCmd, ULONG nCmdLen, 
		CString& strInfoCode);

	BOOL GetSCSICommandText(PUCHAR pPacket, ULONG nPacketLen, 
		CString& strReqText);
};

#ifndef _CDI_EXPORTED
#define _CDI_EXPORTED
	extern "C" {

	//------------------------------------
	// API to create MSDInfoGen instance
	//------------------------------------

	MSDINFOGEN_API CMSDInfoGen* CreateDecoderInstance();

	}
#endif

#endif // !defined(AFX_MSDINFOGEN_H__7E5EF9AE_96D2_49A3_BE38_DD8168FA769B__INCLUDED_)
