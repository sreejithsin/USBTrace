// VidInfoGen.h: interface for the CVidInfoGen class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_VIDINFOGEN_H__2CEAF2B0_1D06_4835_BF2B_470ED950647A__INCLUDED_)
#define AFX_VIDINFOGEN_H__2CEAF2B0_1D06_4835_BF2B_470ED950647A__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "..\HIDDecoder\InfoGen.h"
#include "..\USBTrace\DeviceClassManager.h"

#ifdef _VID_INFOGEN_DLL
	#define VIDINFOGEN_API __declspec(dllexport)
#else
	#define VIDINFOGEN_API __declspec(dllimport)
#endif

//////////////////////////////////////////
// Constant definitions
//////////////////////////////////////////

//
// General definitions
//
#define	MAX_IDTABLE_ENTRIES				70
#define VIDEO_PL_HEADER_MINLEN			2

//
// Video Interface SubClass codes
//
#define SC_UNDEFINED					0x00
#define SC_VIDEOCONTROL					0x01
#define SC_VIDEOSTREAMING				0x02
#define SC_VIDEO_INTERFACE_COLLECTION	0x03

//
// Video Class Specific Descriptor Types
//
#define CS_UNDEFINED		0x20
#define CS_DEVICE			0x21
#define CS_CONFIGURATION	0x22
#define CS_STRING			0x23
#define CS_INTERFACE		0x24
#define CS_ENDPOINT			0x25

//
// Video Control (VC) Interface Descriptor SubTypes
//
#define VC_DESCRIPTOR_UNDEFINED 0x00
#define VC_HEADER				0x01
#define VC_INPUT_TERMINAL		0x02
#define VC_OUTPUT_TERMINAL		0x03
#define VC_SELECTOR_UNIT		0x04
#define VC_PROCESSING_UNIT		0x05
#define VC_EXTENSION_UNIT		0x06
#define VC_ENCODING_UNIT		0x07

//
// Video Streaming (VS) Interface Descriptor SubTypes
//
#define VS_UNDEFINED			0x00
#define VS_INPUT_HEADER			0x01
#define VS_OUTPUT_HEADER		0x02
#define VS_STILL_IMAGE_FRAME	0x03
#define VS_FORMAT_UNCOMPRESSED	0x04
#define VS_FRAME_UNCOMPRESSED	0x05
#define VS_FORMAT_MJPEG			0x06
#define VS_FRAME_MJPEG			0x07
// Reserved 0x08
// Reserved 0x09
#define VS_FORMAT_MPEG2TS		0x0A
// Reserved 0x0B
#define VS_FORMAT_DV			0x0C
#define VS_COLORFORMAT			0x0D
// Reserved 0x0E
// Reserved 0x0F
#define VS_FORMAT_FRAME_BASED		0x10
#define VS_FRAME_FRAME_BASED		0x11
#define VS_FORMAT_STREAM_BASED		0x12
#define VS_FORMAT_H264				0x13
#define VS_FRAME_H264				0x14
#define VS_FORMAT_H264_SIMULCAST	0x15
#define VS_FORMAT_VP8				0x16
#define VS_FRAME_VP8				0x17
#define VS_FORMAT_VP8_SIMULCAST		0x18
//
// Video class specific endpoint descriptor types
//
#define EP_UNDEFINED			0x00
#define EP_GENERAL				0x01
#define EP_ENDPOINT				0x02
#define EP_INTERRUPT			0x03

//
// Input Terminal Types
//
#define ITT_VENDOR_SPECIFIC			0x0200 
#define ITT_CAMERA					0x0201 
#define ITT_MEDIA_TRANSPORT_INPUT	0x0202

//
// Class specific request codes
//
#define RC_UNDEFINED	0x00
#define SET_CUR			0x01
#define GET_CUR			0x81
#define GET_MIN			0x82
#define GET_MAX			0x83
#define GET_RES			0x84
#define GET_LEN			0x85
#define GET_INFO		0x86
#define GET_DEF			0x87
#define GET_CUR_ALL		0x91
#define GET_MIN_ALL		0x92
#define GET_MAX_ALL		0x93
#define GET_RES_ALL		0x94
#define GET_DEF_ALL		0x97
//
// Video Control Interface Control Selectors
//
#define VC_CONTROL_UNDEFINED					0x00
#define VC_VIDEO_POWER_MODE_CONTROL				0x01
#define VC_REQUEST_ERROR_CODE_CONTROL			0x02
// Supported only by UVC 1.0
#define VC_REQUEST_INDICATE_HOST_CLOCK_CONTROL	0x03

//
// Camera Control Selectors
//
#define CT_CONTROL_UNDEFINED				0x00
#define CT_SCANNING_MODE_CONTROL			0x01
#define CT_AE_MODE_CONTROL					0x02
#define CT_AE_PRIORITY_CONTROL				0x03
#define CT_EXPOSURE_TIME_ABSOLUTE_CONTROL	0x04
#define CT_EXPOSURE_TIME_RELATIVE_CONTROL	0x05
#define CT_FOCUS_ABSOLUTE_CONTROL			0x06
#define CT_FOCUS_RELATIVE_CONTROL			0x07
#define CT_FOCUS_AUTO_CONTROL				0x08
#define CT_IRIS_ABSOLUTE_CONTROL			0x09
#define CT_IRIS_RELATIVE_CONTROL			0x0A
#define CT_ZOOM_ABSOLUTE_CONTROL			0x0B
#define CT_ZOOM_RELATIVE_CONTROL			0x0C
#define CT_PANTILT_ABSOLUTE_CONTROL			0x0D
#define CT_PANTILT_RELATIVE_CONTROL			0x0E
#define CT_ROLL_ABSOLUTE_CONTROL			0x0F
#define CT_ROLL_RELATIVE_CONTROL			0x10
#define CT_PRIVACY_CONTROL					0x11
#define CT_FOCUS_SIMPLE_CONTROL				0x12
#define CT_WINDOW_CONTROL					0x13
#define CT_REGION_OF_INTEREST_CONTROL		0x14

//
// Selector Control Selectors
//
#define SU_CONTROL_UNDEFINED				0x00
#define SU_INPUT_SELECT_CONTROL				0x01

// 
// Processing unit Control Selectors
//
#define PU_CONTROL_UNDEFINED						0x00
#define PU_BACKLIGHT_COMPENSATION_CONTROL			0x01
#define PU_BRIGHTNESS_CONTROL						0x02
#define PU_CONTRAST_CONTROL							0x03
#define PU_GAIN_CONTROL								0x04
#define PU_POWER_LINE_FREQUENCY_CONTROL				0x05
#define PU_HUE_CONTROL								0x06
#define PU_SATURATION_CONTROL						0x07
#define PU_SHARPNESS_CONTROL						0x08
#define PU_GAMMA_CONTROL							0x09
#define PU_WHITE_BALANCE_TEMPERATURE_CONTROL		0x0A
#define PU_WHITE_BALANCE_TEMPERATURE_AUTO_CONTROL	0x0B
#define PU_WHITE_BALANCE_COMPONENT_CONTROL			0x0C
#define PU_WHITE_BALANCE_COMPONENT_AUTO_CONTROL		0x0D
#define PU_DIGITAL_MULTIPLIER_CONTROL				0x0E
#define PU_DIGITAL_MULTIPLIER_LIMIT_CONTROL			0x0F
#define PU_HUE_AUTO_CONTROL							0x10
#define PU_ANALOG_VIDEO_STANDARD_CONTROL			0x11
#define PU_ANALOG_LOCK_STATUS_CONTROL				0x12
#define PU_CONTRAST_AUTO_CONTROL					0x13

//
// Encoding Unit Control Selectors
//
#define EU_CONTROL_UNDEFINED			0x00
#define EU_SELECT_LAYER_CONTROL			0x01
#define EU_PROFILE_TOOLSET_CONTROL		0x02
#define EU_VIDEO_RESOLUTION_CONTROL		0x03
#define EU_MIN_FRAME_INTERVAL_CONTROL	0x04
#define EU_SLICE_MODE_CONTROL			0x05
#define EU_RATE_CONTROL_MODE_CONTROL	0x06
#define EU_AVERAGE_BITRATE_CONTROL		0x07
#define EU_CPB_SIZE_CONTROL				0x08
#define EU_PEAK_BIT_RATE_CONTROL		0x09
#define EU_QUANTIZATION_PARAMS_CONTROL	0x0A
#define EU_SYNC_REF_FRAME_CONTROL		0x0B
#define EU_LTR_BUFFER_CONTROL			0x0C
#define EU_LTR_PICTURE_CONTROL			0x0D
#define EU_LTR_VALIDATION_CONTROL		0x0E
#define EU_LEVEL_IDC_LIMIT_CONTROL		0x0F
#define EU_SEI_PAYLOADTYPE_CONTROL		0x10
#define EU_QP_RANGE_CONTROL				0x11
#define EU_PRIORITY_CONTROL				0x12
#define EU_START_OR_STOP_LAYER_CONTROL	0x13
#define EU_ERROR_RESILIENCY_CONTROL		0x14

//
// Video Streaming Control selectors
//
#define VS_CONTROL_UNDEFINED						0x00
#define VS_PROBE_CONTROL							0x01
#define VS_COMMIT_CONTROL							0x02
#define VS_STILL_PROBE_CONTROL						0x03
#define VS_STILL_COMMIT_CONTROL						0x04
#define VS_STILL_IMAGE_TRIGGER_CONTROL				0x05
#define VS_STREAM_ERROR_CODE_CONTROL				0x06
#define VS_GENERATE_KEY_FRAME_CONTROL				0x07
#define VS_UPDATE_FRAME_SEGMENT_CONTROL				0x08
#define VS_SYNCH_DELAY_CONTROL						0x09

//////////////////////////////////////////
// Structure definitions
//////////////////////////////////////////

//
// Video class specific interface descriptor
//
typedef struct _VIDEO_IF_COMMON_DESC
{
	UCHAR bLength;
	UCHAR bDescriptorType;
	UCHAR bDescriptorSubType;
	//
	// Rest of descriptor
	//
}VIDEO_IF_COMMON_DESC, *PVIDEO_IF_COMMON_DESC;

//
// Video class specific 
// control (VC) interface descriptor
//
typedef struct _VIDEO_VC_IF_COMMON_DESC
{
	UCHAR bLength;
	UCHAR bDescriptorType;
	UCHAR bDescriptorSubType;
	UCHAR bEntityId;
	//
	// Rest of descriptor
	//
}VIDEO_VC_IF_COMMON_DESC, *PVIDEO_VC_IF_COMMON_DESC;

//
// Interface/Entity ID table node
// 
typedef struct _ID_TABLE_NODE
{
	// Interface Number 
	UCHAR bInterfaceNumber;

	// Interface SubClass (Control/Streaming)
	UCHAR bInterfaceSubClass;

	// Entity Type
	USHORT entityType;

	// Entity ID
	UCHAR entityID;

}ID_TABLE_NODE, *PID_TABLE_NODE;

//
// Enum for GetControlSelInfo
// 
enum GetCSOpType
{
	CS_GET_TEXT,
	CS_GET_PACKET_INFO
};

//
// CVidInfoGen Class Definition
// 
class CVidInfoGen : public CClassInfoGen    
{
// Operations
public:
	CVidInfoGen();

	virtual ~CVidInfoGen();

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

	ID_TABLE_NODE m_idTable[MAX_IDTABLE_ENTRIES];

// Operations
private:

	UCHAR GetIfSubClassName(UCHAR interfaceNumber);
	
	USHORT GetEntityType(UCHAR interfaceNumber, UCHAR entityID);

	BOOL GetRequestName(UCHAR byRequest, CString& strReqName);

	BOOL GetVideoPayLoadInfo(PUCHAR pData, ULONG nDataLen, CString &strInfoCode);

	BOOL GetControlSelInfo(GetCSOpType opType, 
						USHORT wValue, USHORT wIndex, 
						PUCHAR pData, ULONG nDataLen,
						CString& strReqInfo);

	BOOL GetInterfaceCSInfo(GetCSOpType opType, UCHAR controlSelector,
					PUCHAR pData, ULONG nDataLen,
					CString& strReqInfo);

	BOOL GetCameraCSInfo(GetCSOpType opType, UCHAR controlSelector,
					PUCHAR pData, ULONG nDataLen,
					CString& strReqInfo);

	BOOL GetSelectorCSInfo(GetCSOpType opType, UCHAR controlSelector,
					PUCHAR pData, ULONG nDataLen,
					CString& strReqInfo);

	BOOL GetProcessingCSInfo(GetCSOpType opType, UCHAR controlSelector,
					PUCHAR pData, ULONG nDataLen,
					CString& strReqInfo);

	BOOL GetExtensionCSInfo(GetCSOpType opType, UCHAR controlSelector,
					PUCHAR pData, ULONG nDataLen,
					CString& strReqInfo);

	BOOL GetEncodingCSInfo(GetCSOpType opType, UCHAR controlSelector,
					PUCHAR pData, ULONG nDataLen,
					CString& strReqInfo);

	BOOL GetStreamingCSInfo(GetCSOpType opType, UCHAR controlSelector,
					PUCHAR pData, ULONG nDataLen,
					CString& strReqInfo);

	BOOL GetVideoControlIfCode(PUCHAR pData, ULONG nDataLen, CString &strInfoCode);

	BOOL GetVideoStreamingIfCode(PUCHAR pData, ULONG nDataLen, CString &strInfoCode);

	BOOL GetVideoEndpointCode(PUCHAR pData, ULONG nDataLen, CString &strInfoCode);
};

#ifndef _CDI_EXPORTED
#define _CDI_EXPORTED
	extern "C" {

	//------------------------------------
	// API to create VidInfoGen instance
	//------------------------------------

	VIDINFOGEN_API CVidInfoGen* CreateDecoderInstance();

	}
#endif

#endif // !defined(AFX_VIDINFOGEN_H__2CEAF2B0_1D06_4835_BF2B_470ED950647A__INCLUDED_)
