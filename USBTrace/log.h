#ifndef _LOG_H_
#define _LOG_H_

#include "wdm.h"
#include "..\utdrv\ioctl.h"
#include "DriverMon.h"
#include "SFHelper.h"
#include "USBTrace.h"
#include "MainFrm.h"

#define MAX_LOGBUFFER_FILE_SIZE_MB	256			// 256MB

#define MAX_CAPTURE_BUFF_SIZE_MB	4500		// 4500MB		

#define LOGBUFFER_FILE_SIZE_ADJUST	0x500000	// 5MB

#define START_OF_LOG				0x1

//-------------------------------
// Log Fields
//-------------------------------

#define LOG_LIST_COLUMN_SEQ			0
#define LOG_LIST_COLUMN_TYPE		1
#define LOG_LIST_COLUMN_TS			2
#define LOG_LIST_COLUMN_REQUEST		3
#define LOG_LIST_COLUMN_IO			4
#define LOG_LIST_COLUMN_ENDPOINT	5
#define LOG_LIST_COLUMN_DO			6
#define LOG_LIST_COLUMN_IRP			7
#define LOG_LIST_COLUMN_STATUS		8
#define LOG_LIST_COLUMN_DATA		9
#define LOG_LIST_COLUMN_BUFFERLEN	10

#define IDS_LOG_LIST_SEQ		"Seq"
#define IDS_LOG_LIST_TYPE		"Type"
#define IDS_LOG_LIST_TS			"Time"
#define IDS_LOG_LIST_REQUEST	"Request"
#define IDS_LOG_LIST_IO			"I/O"
#define IDS_LOG_LIST_ENDPOINT	"EndPoint"
#define IDS_LOG_LIST_DO			"Device Object"
#define IDS_LOG_LIST_IRP		"IRP"
#define IDS_LOG_LIST_STATUS		"Status"
#define IDS_LOG_LIST_BUFFERLEN	"Buffer Size"
#define IDS_LOG_LIST_DATA		"Buffer Snippet"

#define MAX_DATA_SNIP_LEN			30

//-------------------------------
// Custom Messages
//-------------------------------

#define WM_TOGGLE_CAPTURE (WM_APP + 100)

//-------------------------------
// Application logging
//-------------------------------

#define UT_APPLOG_FILENAME "utlog.txt"

#define UTAPP_DBGBUFFER_LEN 1000

//-------------------------------
// Wait Events
//-------------------------------

enum
{
	TERMINATE_EVENT,
	DATAREADY_EVENT,
	DEVARRIVAL_EVENT
};

//-------------------------------
// Log Function Parameter Struct
//-------------------------------

typedef struct _LOG_PARAM
{
	CMainFrame *pMainFrame;
	CListCtrl *pLogList;
	CUtDrvCtl *pUtDrvCtl;
	CDriverMon *pDriverMon;
	CSFHelper *pSFHelper;
	CSFHelper *pSFTrigger;

	BOOL bAutoScroll;

	HANDLE hEvents[3];

}LOG_PARAM, *PLOG_PARAM;

//-------------------------------
// Function prototypes
//-------------------------------

UINT LoggingThread(LPVOID pParam);

BOOL ProcessEvents(PLOG_PARAM logParam, CDriverMon *pDriverMon, CUtDrvCtl *pUtDrvCtl);

BOOL AddLogDataToList(CListCtrl *pListLogData, 
					  PLOG_DATA logData, 
					  ULONG_PTR logDataOffset,
					  PCHAR deviceName, 
					  BOOL bAutoScroll);

VOID DeleteTillThisEntry(CListCtrl *pListLogData, UINT nSeqNum);

PCHAR GetDirection(PLOG_DATA logData);

BOOL ApplyFilter(PLOG_DATA logData, PLOG_PARAM logParam, PCHAR *deviceName);

BOOL FilterLogData(PLOG_DATA logData, 
				   CDriverMon *pDriverMon, 
				   CUSBView *pUSBView,
				   CSFHelper *pSFHelper,
				   PCHAR *deviceName);

void AutoScroll(PLOG_PARAM logParam);

BOOL LogBufferFull(CMainFrame *pMainFrame, ULONG logBufferSize, ULONG logDataSize);

void ProcessContinuousCapturing(CListCtrl *pListLogData, CMainFrame *pMainFrame, 
							   ULONG *pLogBufferSize, ULONG logDataSize);

BOOL CheckTriggerCondition(CSFHelper *pSFTrigger, CMainFrame *pMainFrame,
						   PLOG_DATA logData);

BOOL CheckInLoggedData(PLOG_PARAM logParam, PLOG_DATA logData, ULONG logDataSize, 
					   PULONG pLogBufferSize, PCHAR deviceName);

VOID UpdateNewlyArrivedDevices(CDriverMon *pDriverMon, CUtDrvCtl *pUtDrvCtl);

VOID GetAppLogFileName(PCHAR strAppLogFileName);

VOID CreateAppLogFile();

VOID UT_LOG(PCHAR pchMessage, ...);

VOID CloseAppLogFile();

#endif