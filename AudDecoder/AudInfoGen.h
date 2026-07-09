// AudInfoGen.h: interface for the CAudInfoGen class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_AUDINFOGEN_H__2CEAF2B0_1D06_4835_BF2B_470ED950647A__INCLUDED_)
#define AFX_AUDINFOGEN_H__2CEAF2B0_1D06_4835_BF2B_470ED950647A__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "..\HIDDecoder\InfoGen.h"
#include "..\USBTrace\DeviceClassManager.h"

#ifdef _AUD_INFOGEN_DLL
	#define AUDINFOGEN_API __declspec(dllexport)
#else
	#define AUDINFOGEN_API __declspec(dllimport)
#endif

//////////////////////////////////////////
// Constant definitions
//////////////////////////////////////////

//
// General definitions
//
#define	MAX_IDTABLE_ENTRIES				30

//
// Interface subclass codes
//
#define SUBCLASS_UNDEFINED	0x00
#define AUDIOCONTROL		0x01
#define AUDIOSTREAMING		0x02
#define MIDISTREAMING		0x03

// 
// Audio class specific descriptor types
//
#define CS_UNDEFINED		0x20
#define CS_DEVICE			0x21
#define CS_CONFIGURATION	0x22
#define CS_STRING			0x23
#define CS_INTERFACE		0x24
#define CS_ENDPOINT			0x25

//
// Audio Control (AC) interface desc subtypes
//
#define AC_DESCRIPTOR_UNDEFINED 0x00
#define HEADER					0x01
#define INPUT_TERMINAL			0x02
#define OUTPUT_TERMINAL			0x03
#define MIXER_UNIT				0x04
#define SELECTOR_UNIT			0x05
#define FEATURE_UNIT			0x06
#define PROCESSING_UNIT			0x07
#define EXTENSION_UNIT			0x08

//
// Audio Streaming (AS) interface desc subtypes
//
#define AS_DESCRIPTOR_UNDEFINED 0x00
#define AS_GENERAL				0x01
#define FORMAT_TYPE				0x02
#define FORMAT_SPECIFIC			0x03

//
// Audio class specific request codes
//
#define REQUEST_CODE_UNDEFINED	0x00
#define SET_CUR					0x01
#define GET_CUR					0x81
#define SET_MIN					0x02
#define GET_MIN					0x82
#define SET_MAX					0x03
#define GET_MAX					0x83
#define SET_RES					0x04
#define GET_RES					0x84
#define SET_MEM					0x05
#define GET_MEM					0x85
#define GET_STAT				0xFF

//
// Class specific endpoint types
//
#define DESCRIPTOR_UNDEFINED	0x00
#define EP_GENERAL				0x01

//
// Terminal control selectors
//
#define TE_CONTROL_UNDEFINED	0x00
#define COPY_PROTECT_CONTROL	0x01

//
// Feature unit control selectors
//
#define FU_CONTROL_UNDEFINED		0x00
#define MUTE_CONTROL				0x01
#define VOLUME_CONTROL				0x02
#define BASS_CONTROL				0x03
#define MID_CONTROL					0x04
#define TREBLE_CONTROL				0x05
#define GRAPHIC_EQUALIZER_CONTROL	0x06
#define AUTOMATIC_GAIN_CONTROL		0x07
#define DELAY_CONTROL				0x08
#define BASS_BOOST_CONTROL			0x09
#define LOUDNESS_CONTROL			0x0A

//
// Processing unit process types
//
#define PROCESS_UNDEFINED			0x00
#define UP_DOWNMIX_PROCESS			0x01
#define DOLBY_PROLOGIC_PROCESS		0x02
#define TD_STEREO_EXTENDER_PROCESS	0x03
#define REVERBERATION_PROCESS		0x04
#define CHORUS_PROCESS				0x05
#define DYN_RANGE_COMP_PROCESS		0x06

//
// Processing unit control selectors
//

// Up-down mix processing
#define UD_CONTROL_UNDEFINED	0x00
#define UD_ENABLE_CONTROL		0x01
#define UD_MODE_SELECT_CONTROL	0x02

// Dobly prologic
#define TD_CONTROL_UNDEFINED	0x00
#define TD_ENABLE_CONTROL		0x01
#define SPACIOUSNESS_CONTROL	0x03

// Reverberation processing
#define RV_CONTROL_UNDEFINED		0x00
#define RV_ENABLE_CONTROL			0x01
#define REVERB_LEVEL_CONTROL		0x02
#define REVERB_TIME_CONTROL			0x03
#define REVERB_FEEDBACK_CONTROL		0x04

// Chorus processing
#define CH_CONTROL_UNDEFINED	0x00
#define CH_ENABLE_CONTROL		0x01
#define CHORUS_LEVEL_CONTROL	0x02
#define CHORUS_RATE_CONTROL		0x03
#define CHORUS_DEPTH_CONTROL	0x04

// Dynamic range compressor processing
#define DR_CONTROL_UNDEFINED		0x00
#define DR_ENABLE_CONTROL			0x01
#define COMPRESSION_RATE_CONTROL	0x02
#define MAXAMPL_CONTROL				0x03
#define THRESHOLD_CONTROL			0x04
#define ATTACK_TIME					0x05
#define RELEASE_TIME				0x06

//
// Extension unit control selectors
//
#define XU_CONTROL_UNDEFINED	0x00
#define XU_ENABLE_CONTROL		0x01

//
// Endpoint control selectors
//
#define EP_CONTROL_UNDEFINED	0x00
#define SAMPLING_FREQ_CONTROL	0x01
#define PITCH_CONTROL			0x02

//////////////////////////////////////////
// Structure definitions
//////////////////////////////////////////

//
// Audio class specific interface descriptor
//
typedef struct _AUDIO_IF_COMMON_DESC
{
	UCHAR bLength;
	UCHAR bDescriptorType;
	UCHAR bDescriptorSubType;
	//
	// Rest of descriptor
	//
}AUDIO_IF_COMMON_DESC, *PAUDIO_IF_COMMON_DESC;

//
// Audio class specific Audio control (AC) 
// common interface descriptor
//
typedef struct _AUDIOCONTROL_IF_COMMON_DESC
{
	UCHAR bLength;
	UCHAR bDescriptorType;
	UCHAR bDescriptorSubType;
	UCHAR bEntityId;
	//
	// Rest of descriptor
	//
}AUDIOCONTROL_IF_COMMON_DESC, *PAUDIOCONTROL_IF_COMMON_DESC;

//
// Audio Control Processing Unit descriptor
// common part
//
typedef struct _AUDIOCONTROL_PROCUNIT_COMMON_DESC
{
	UCHAR bLength;
	UCHAR bDescriptorType;
	UCHAR bDescriptorSubType;
	UCHAR bEntityId;
	USHORT wProcessType;
	//
	// Rest of descriptor
	//
}AUDIOCONTROL_PROCUNIT_COMMON_DESC, *PAUDIOCONTROL_PROCUNIT_COMMON_DESC;

//
// Interface/Entity ID table node
// 
typedef struct _ID_AUD_TABLE_NODE
{
	// Interface Number 
	UCHAR bInterfaceNumber;

	// Interface SubClass (Control/Streaming)
	UCHAR bInterfaceSubClass;

	// Entity Type
	USHORT entityType;

	// Entity ID
	UCHAR entityID;

	// Process Type (For Processing Unit)
	USHORT processType;

}ID_AUD_TABLE_NODE, *PID_AUD_TABLE_NODE;

//
// Enum for GetControlSelInfo
// 
enum GetAudCSOpType
{
	AUD_CS_GET_TEXT,
	AUD_CS_GET_PACKET_INFO
};

//
// Enum for request types
//
enum RequestType
{
	RTYPE_INTERFACE,
	RTYPE_ENDPOINT
};

//
// CAudInfoGen Class Definition
// 
class CAudInfoGen : public CClassInfoGen    
{
// Operations
public:
	CAudInfoGen();

	virtual ~CAudInfoGen();

	virtual BOOL Init(PUSB_CONFIGURATION_DESCRIPTOR configDesc, ULONG configDescLen, 
		UCHAR subClassCode, UCHAR protocolCode);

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

	// Number of entries in the if/id table

	int m_nNumIdTableEntries;

	// Table containing interface/id relation 
	// information

	ID_AUD_TABLE_NODE m_idTable[MAX_IDTABLE_ENTRIES];

// Operations
private:

	UCHAR GetIfSubClassName(UCHAR interfaceNumber);
	
	USHORT GetEntityType(UCHAR interfaceNumber, UCHAR entityID, PUSHORT pProcessType=NULL);

	VOID GetEntityName(USHORT entityType, CString &strEntityName);

	BOOL GetRequestNameAndType(UCHAR byRequestType, UCHAR byRequest, 
						RequestType &rType, CString& strReqName);

	BOOL GetControlSelInfo(GetAudCSOpType opType, RequestType rType,
						USHORT wValue, USHORT wIndex, 
						PUCHAR pData, ULONG nDataLen,
						CString& strReqInfo);

	BOOL GetTerminalCSInfo(GetAudCSOpType opType, UCHAR controlSelector,
					  PUCHAR pData, ULONG nDataLen,
					  CString& strReqInfo);

	BOOL GetMixerCSInfo(GetAudCSOpType opType, USHORT wValue,
						UCHAR controlSelector,
						PUCHAR pData, ULONG nDataLen,
						CString& strReqInfo);

	BOOL GetSelectorCSInfo(GetAudCSOpType opType, UCHAR controlSelector,
						PUCHAR pData, ULONG nDataLen,
						CString& strReqInfo);

	BOOL GetFeatureUnitCSInfo(GetAudCSOpType opType, USHORT wValue,
						UCHAR controlSelector,
						PUCHAR pData, ULONG nDataLen,
						CString& strReqInfo);

	BOOL GetProcUnitCSInfo(GetAudCSOpType opType, USHORT processType,
						UCHAR controlSelector,
						PUCHAR pData, ULONG nDataLen,
						CString& strReqInfo);

	BOOL GetExtUnitCSInfo(GetAudCSOpType opType, UCHAR controlSelector,
					   PUCHAR pData, ULONG nDataLen,
					   CString& strReqInfo);

	BOOL GetStreamingEndpointCSInfo(GetAudCSOpType opType, 
								 UCHAR controlSelector,
								 PUCHAR pData, ULONG nDataLen,
								 CString& strReqInfo);

	BOOL GetAudioControlIfCode(PUCHAR pData, ULONG nDataLen, CString &strInfoCode);

	BOOL GetAudioStreamingIfCode(PUCHAR pData, ULONG nDataLen, CString &strInfoCode);

	BOOL GetAudioEndpointCode(PUCHAR pData, ULONG nDataLen, CString &strInfoCode);
};

#ifndef _CDI_EXPORTED
#define _CDI_EXPORTED
	extern "C" {

	//------------------------------------
	// API to create AudInfoGen instance
	//------------------------------------

	AUDINFOGEN_API CAudInfoGen* CreateDecoderInstance();

	}
#endif

#endif // !defined(AFX_AUDINFOGEN_H__2CEAF2B0_1D06_4835_BF2B_470ED950647A__INCLUDED_)
