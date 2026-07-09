// HWADecoder.h: interface for the CHWADecoder class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_HWADECODER_H__A5D22D4A_FECB_4795_8394_27A7DE46743D__INCLUDED_)
#define AFX_HWADECODER_H__A5D22D4A_FECB_4795_8394_27A7DE46743D__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "..\HIDDecoder\InfoGen.h"

///////////////////////////////////
// General Definition
///////////////////////////////////

#define RPIPE_DESC_LEN	0x1C

///////////////////////////////////
// Recipient Encoding Extension
///////////////////////////////////

#define RCPT_DEVICE		0
#define RCPT_INTERFACE	1
#define RCPT_ENDPOINT	2
#define RCPT_OTHER		3
#define RCPT_PORT		4
#define RCPT_RPIPE		5

///////////////////////////////////
// Wire Adapter Class Request Codes
///////////////////////////////////

#define GET_STATUS		0
#define CLEAR_FEATURE	1
// 2 - Reserved
#define SET_FEATURE		3
// 4-5 - Reserved
#define GET_DESCRIPTOR	6
#define SET_DESCRIPTOR	7
// 8-13 - Reserved
#define ABORT_RPIPE		14
#define RESET_RPIPE		15

///////////////////////////////////
// Wire Adapter Class Feature Selector
///////////////////////////////////

// Target:Device
#define WIRE_ADAPTER_ENABLE		1
#define WIRE_ADAPTER_RESET		2

// Target:RPipe
#define RPIPE_PAUSE				1

////////////////////////////////////////
// Wireless USB Class Request Codes
// (Only those referenced in code)
////////////////////////////////////////

#define SET_ENCRYPTION	13
#define GET_ENCRYPTION	14

////////////////////////////////////////
// Wireless USB Std Extension Desc Type
// (Only those referenced in code)
////////////////////////////////////////

#define KEY_DESCRIPTOR	13

////////////////////////////////////////
// Host Wire Adapter Class Request Codes
////////////////////////////////////////

#define ADD_MMC_IE			20
#define REMOVE_MMC_IE		21
#define SET_NUM_DNTS		22
#define SET_CLUSTER_ID		23
#define SET_DEVICE_INFO		24
#define GET_TIME			25
#define SET_STREAM_IDX		26
#define SET_WUSB_MAS		27
#define WUSB_CH_STOP		28

///////////////////////////////////
// WUSB Channel Time Type
///////////////////////////////////

#define TIME_ADJ	0
#define TIME_BPST	1
#define TIME_WUSB	2

///////////////////////////////////
// Wire Adapter / Host Wire Adapter 
// Request/Notification Types 
///////////////////////////////////

#define REQUEST_TYPE_CONTROL			0x80
#define REQUEST_TYPE_BULK_OR_INTERRUPT	0x81
#define REQUEST_TYPE_ISOCHRONOUS		0x82
#define RESULT_TYPE_TRANSFER			0x83
#define REQUEST_TYPE_ABORT				0x84
#define NOTIFY_TYPE_TRANSFER			0x93
#define NOTIFY_TYPE_BPST_ADJ			0x94
#define NOTIFY_TYPE_DN_RECEIVED			0x95
#define ISO_PACKET_INFORMATION_TYPE		0xA0
#define ISO_PACKET_STATUS_TYPE			0xA1

#define REQUEST_TYPE_CONTROL_LEN		0x18
#define REQUEST_TYPE_BULKORINT_LEN		0x10
#define REQUEST_TYPE_ISOCHRONOUS_LEN	0x14
#define RESULT_TYPE_TRANSFER_LEN		0x10
#define REQUEST_TYPE_ABORT_LEN			0x08
#define NOTIFY_TYPE_TRANSFER_LEN		0x04
#define NOTIFY_TYPE_BPST_ADJ_LEN		0x03
#define NOTIFY_TYPE_DN_RECEIVED_LEN		0x03
#define ISO_PACKET_INFORMATION_TYPE_LEN	0x02
#define ISO_PACKET_STATUS_TYPE_LEN		0x03

///////////////////////////////////
// CHWADecoder class definition
///////////////////////////////////

class CHWADecoder  
{
public:
	CHWADecoder();
	virtual ~CHWADecoder();

// Attributes
private:
	CInfoGen m_infoGen;

// Operations
public:

	void SetStyle(int nStyle);

	BOOL GetHWARequestText(UCHAR byRequestType, UCHAR byRequest, USHORT wValue, 
		USHORT wIndex, PUCHAR pData, ULONG nDataLen, CString& strReqText);

	BOOL GetHWARequestInfo(UCHAR byRequestType, UCHAR byRequest, USHORT wValue,
		 USHORT wIndex, PUCHAR pData, ULONG nDataLen, CString& strInfoCode);

	BOOL GetHWAClassRequestInfo(UCHAR byRequestType, UCHAR byRequest,
								USHORT wValue, USHORT wIndex, 
								PUCHAR pData, ULONG nDataLen,
								CString& strReqInfo, BOOL bGenFullInfo);

	BOOL Generate_HWASpecificInfo(UCHAR byRequestType, UCHAR byRequest,
								  USHORT wValue, USHORT wIndex, 
								  PUCHAR pData, ULONG nDataLen,
								  CString& strReqInfo, BOOL bGenFullInfo);

	BOOL GetHWAGeneralRequestInfo(PUCHAR pData, ULONG nDataLen,
								  CString& strReqInfo, BOOL bGenFullInfo);

	BOOL GenerateRPipeDescriptor(PUCHAR pData, ULONG nDataLen,
								 CString& strDescInfo);
};

#endif // !defined(AFX_HWADECODER_H__A5D22D4A_FECB_4795_8394_27A7DE46743D__INCLUDED_)
