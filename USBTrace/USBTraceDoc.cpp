/***************************************************************************
*
* Copyright (C) 2004-2013 SysNucleus
*
* NAME:
*	
*	USBTraceDoc.cpp
*
* DESCRIPTION:
*
*	Implementation of CUSBTraceDoc - Saves/Restores log files
*	
*
* HISTORY: 
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	Sep 30, 2004	-	1.0	-	Sreejith	-	Initial Version
*
*	Nov 12, 2004	-	1.2	-	Sreejith	-	Added progress bar control
*												(in status bar) to show
*												progress of opening and 
*												saving log files.
*
*	Jan 03, 2007	-	1.3.1-	Sreejith	-	Bug Corrected: Crash when
*												memory mapped log file is
*												not created fixed.
*
*	Aug 11, 2007	-	2.0	-	Sreejith	-	Modified utl file format
*												to accomodate device table
*												for device class decoding
*
*	Feb 23, 2009	-	2.2.7 -	Sreejith	-	Log file header modified. Device
*												class table node portion includes 
*												configuration descriptor.
*
*	April 8, 2013	-	2.8	-	Sreejith	-	Eliminated 'Save changes' prompt while
*												loading a new document after clearing log
*
****************************************************************************/

#include "stdafx.h"
#include "USBTrace.h"

#include "USBTraceDoc.h"
#include "MainFrm.h"
#include "USBTraceView.h"
#include "wdm.h"
#include "..\utdrv\ioctl.h"
#include "log.h"
#include "SFHelper.h"
#include "DriverMon.h"

extern CDeviceClassManager g_deviceClassManager;

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

//
// UTLOG file format:
//
//--------------------------------------------------------------------------
// UTLOG_SIGNATURE |  Header length  |  Header Structure  | LogData Array   |
//--------------------------------------------------------------------------
//  6 Bytes        |      ULONG      |  Value(Header Len) |      NA         |
//--------------------------------------------------------------------------- 

extern ULONG logBufferSize;

/////////////////////////////////////////////////////////////////////////////
// CUSBTraceDoc

IMPLEMENT_DYNCREATE(CUSBTraceDoc, CDocument)

BEGIN_MESSAGE_MAP(CUSBTraceDoc, CDocument)
	//{{AFX_MSG_MAP(CUSBTraceDoc)
		// NOTE - the ClassWizard will add and remove mapping macros here.
		//    DO NOT EDIT what you see in these blocks of generated code!
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CUSBTraceDoc construction/destruction

CUSBTraceDoc::CUSBTraceDoc()
{
	m_bLogPresent = FALSE;
}

CUSBTraceDoc::~CUSBTraceDoc()
{
}

BOOL CUSBTraceDoc::OnNewDocument()
{
	if (!CDocument::OnNewDocument())
		return FALSE;

	// TODO: add reinitialization code here
	// (SDI documents will reuse this document)

	return TRUE;
}

BOOL CUSBTraceDoc::SaveModified()
{
	CMainFrame *pMainFrame = NULL;
	CUSBTraceView *pUSBTraceView = NULL;
	int itemCount = 0;

	// Get logging list control

	pMainFrame = (CMainFrame *)::AfxGetMainWnd();
	pUSBTraceView = (CUSBTraceView *)(pMainFrame->GetActiveView());
	CListCtrl& listLog = pUSBTraceView->GetListCtrl();
	itemCount = listLog.GetItemCount();

	if(itemCount != 0)
	{
		return CDocument::SaveModified();
	}

	return TRUE;
}

/////////////////////////////////////////////////////////////////////////////
// CUSBTraceDoc serialization

void CUSBTraceDoc::Serialize(CArchive& ar)
{
	if (ar.IsStoring())
	{
		SaveLog(ar);
	}
	else
	{
		OpenLog(ar);
	}

	UpdateAllViews(NULL);
}

/////////////////////////////////////////////////////////////////////////////
// CUSBTraceDoc diagnostics

#ifdef _DEBUG
void CUSBTraceDoc::AssertValid() const
{
	CDocument::AssertValid();
}

void CUSBTraceDoc::Dump(CDumpContext& dc) const
{
	CDocument::Dump(dc);
}
#endif //_DEBUG

/////////////////////////////////////////////////////////////////////////////
// CUSBTraceDoc commands

/*
DESCRIPTION:

  Serialize and write device class table
  to log header

ARGUMENTS:

  [IN] ar		- CArchive object
  [IN] pTable	- Device Class Table
  [IN] tableLen	- Device Class Table length

RETURN:

  void
*/
void CUSBTraceDoc::WriteSerializedDeviceClassTable(CArchive &ar,
												   PDEVCLASS_TABLE_NODE pTable,
												   ULONG tableLen)
{
	// Write number of table entries

	ar.Write(&tableLen, sizeof(tableLen));

	for(ULONG i=0; i < tableLen; i++)
	{
		// DevClass Table Node
		ar.Write(&pTable[i], sizeof(DEVCLASS_TABLE_NODE));

		// Config Desc
		ar.Write(pTable[i].configDesc + 1, pTable[i].configDescLen);
	}
}

/*
DESCRIPTION:

  Read and load device class table

ARGUMENTS:

  [IN] ar			- CArchive object
  [OUT] readBytes	- Read bytes for dev class table

RETURN:

  BOOL
*/
BOOL CUSBTraceDoc::ReadDeviceClassTable(CArchive &ar, UINT *readBytes)
{
	BOOL bRetVal = TRUE;
	ULONG tableLen;
	UINT retBytes;
	PDEVCLASS_TABLE_NODE pTable = NULL;	

	do
	{
		*readBytes = 0;

		// Read table length

		retBytes = ar.Read(&tableLen, sizeof(ULONG));
		if(retBytes != sizeof(ULONG))
		{
			bRetVal = FALSE;
			break;
		}

		*readBytes += retBytes;

		// Allocate table

		pTable = (PDEVCLASS_TABLE_NODE)\
			malloc(tableLen * sizeof(DEVCLASS_TABLE_NODE));
		if(!pTable)
		{
			bRetVal = FALSE;
			break;
		}

		// Read table

		for(ULONG i=0; i < tableLen; i++)
		{
			retBytes = ar.Read(&pTable[i], sizeof(DEVCLASS_TABLE_NODE));
			if(retBytes != sizeof(DEVCLASS_TABLE_NODE))
			{
				bRetVal = FALSE;
				break;
			}

			*readBytes += retBytes;

			// Allocate config desc buffer

			pTable[i].configDesc = (PUSB_DESCRIPTOR_REQUEST) \
				malloc(sizeof(USB_DESCRIPTOR_REQUEST) + pTable[i].configDescLen);
			if(!pTable[i].configDesc)
			{
				bRetVal = FALSE;
				break;
			}

			// Copy config desc

			retBytes = ar.Read(pTable[i].configDesc + 1, pTable[i].configDescLen);
			if(retBytes != pTable[i].configDescLen)
			{
				bRetVal = FALSE;
				break;
			}

			*readBytes += retBytes;
		}

		// Load device class table

		g_deviceClassManager.LoadTable(pTable, tableLen);
	}
	while(FALSE);

	if(pTable)
	{
		free(pTable);
	}

	return bRetVal;
}

/*
DESCRIPTION:

  Saves log to file

ARGUMENTS:

  [IN] ar	- CArchive object

RETURN:

  void
*/
void CUSBTraceDoc::SaveLog(CArchive& ar)
{
	CMainFrame *pMainFrame = NULL;
	CUSBTraceView *pUSBTraceView = NULL;
	PLOG_DATA logData = NULL;

	int itemCount = 0;

	// Device Class table details

	PDEVCLASS_TABLE_NODE pTable = NULL;
	ULONG tableLen = 0;

	do
	{
		// Get logging list control

		pMainFrame = (CMainFrame *)::AfxGetMainWnd();

		pUSBTraceView = (CUSBTraceView *)(pMainFrame->GetActiveView());

		CListCtrl& listLog = pUSBTraceView->GetListCtrl();

		itemCount = listLog.GetItemCount();

		// Add signature

		ar.Write(UTLOG_SIGNATURE, UTLOG_SIGNATURE_LEN);

		// Get device class table

		pTable = g_deviceClassManager.GetTableBuffer(&tableLen);

		// Write serialized device class manager table

		WriteSerializedDeviceClassTable(ar, pTable, tableLen);

		// Initialize progress bar

		pMainFrame->m_wndStatusBar.EnablePaneProgressBar(0, itemCount);

		for(int i = 0; i < itemCount; i++)
		{
			// Get LOG_DATA

			logData = pMainFrame->GetLogDataAtIndex(i);

			// Serialize

			if(logData)
			{
				ar.Write((PVOID)logData, logData->logDataSize);
				
				// Serialize additional data in LOG_DATA

				SerializeAddData(ar, logData);									
			}

			// Update progress

			pMainFrame->m_wndStatusBar.SetPaneProgress(0, i);
		}

		pMainFrame->m_wndStatusBar.EnablePaneProgressBar(0, -1);
	}
	while(FALSE);
}

/*
DESCRIPTION:

  Opens log. Delayed during program startup.
  If USBTrace is launched by user clicking a 
  saved log (utl) file, the file is loaded into
  gui using this function. 

  logData cannot be loaded to the list ctrl during
  application startup.

ARGUMENTS:
  None

RETURN:
  void
*/
void CUSBTraceDoc::DelayedOpenLog()
{
	CFile logFile;
	CString strTitle;

	if(m_bLogPresent)
	{
		// Open the log file

		if(logFile.Open(m_strLogFileName, CFile::modeRead))
		{
			// Create CArchive object

			CArchive ar(&logFile, CArchive::load);
			
			// Load log to view

			OpenLog(ar);
	
			// Manually update the document title

			strTitle = logFile.GetFileName();
			strTitle = strTitle.Left(strTitle.ReverseFind('.'));
			SetTitle(strTitle);

			// Close

			ar.Close();
			logFile.Close();
		}

		m_bLogPresent = FALSE;
	}
}

/*
DESCRIPTION:

  Opens log from file

ARGUMENTS:

  [IN] ar	- CArchive object

RETURN:

  void
*/
void CUSBTraceDoc::OpenLog(CArchive& ar)
{
	CMainFrame *pMainFrame = NULL;
	CUSBTraceView *pUSBTraceView = NULL;
	int itemCount = 0;
	
	CHAR signature[UTLOG_SIGNATURE_LEN] = {0};
	PLOG_DATA logData = NULL;
	ULONG logDataSize = 0;
	ULONGLONG fileReadSize = 0, fileSize = 0;
	UINT retBytes = 0;

	CDriverMon *pDriverMon = NULL;
	CSFHelper *pSFHelper = NULL;

	ULONG headerLen = 0;
	PDEVCLASS_TABLE_NODE pDevClassTable = NULL;

	do
	{
		// Get logging list control

		pMainFrame = (CMainFrame *)::AfxGetMainWnd();

		pUSBTraceView = (CUSBTraceView *)(pMainFrame->GetActiveView());

		// Check if this is app startup time.

		if(NULL == pUSBTraceView)
		{
			// View is not yet active. So, save the file name.
			// View is updated later via DelayedOpenLog function.

			m_strLogFileName = ar.GetFile()->GetFilePath();

			m_bLogPresent = TRUE;
			break;
		}

		// Check added on Jan 3, 2007 in V1.3.1 Build 22
		// Check if memory mapped log buffer file has
		// been opened successfully.

		if(NULL == pMainFrame->m_pLogBufferMapFileBase)
		{
			break;
		}

		CListCtrl& listLog = pUSBTraceView->GetListCtrl();

		pDriverMon = &pMainFrame->m_driverMon;
		pSFHelper = pMainFrame->m_dlgFilter.m_pSFHelper;

		// Clear existing log data being displayed

		pMainFrame->OnClear();

		// Initialize progress bar

		fileSize = (ar.GetFile())->GetLength();
		pMainFrame->m_wndStatusBar.EnablePaneProgressBar(0, 100);
		
		// Check signature

		retBytes = ar.Read(signature, UTLOG_SIGNATURE_LEN);

		if((retBytes < UTLOG_SIGNATURE_LEN) || 
			(0 != memcmp(signature, UTLOG_SIGNATURE, UTLOG_SIGNATURE_LEN)))
		{
			MessageBox(NULL, "Invalid USBTrace log file\n\n"
				"The log file which you are trying to open is corrupt,\n"
				"or is not compatible with this version of USBTrace.",
				"USBTrace", MB_ICONEXCLAMATION);
			break;
		}

		fileReadSize += retBytes;

		// Read & load device class table

		if(FALSE == ReadDeviceClassTable(ar, &retBytes))
		{
			break;
		}

		fileReadSize += retBytes;

		// Parse and populate list view control

		while(TRUE)
		{
			// Check added on March 28, 2008 in V2.1.0 Build 42

			if((logBufferSize + sizeof(ULONG)) >= pMainFrame->m_maxLogBufferSize)
			{
				MessageBox(NULL, "Due to internal capture buffer size limitation,\n"
					"the log file could not be completely loaded.\n", 
					"USBTrace", 
					MB_ICONINFORMATION);

				break;
			}

			// Get log data size

			retBytes = ar.Read(&logDataSize, sizeof(ULONG));

			if((retBytes < sizeof(ULONG)) || (0 == logDataSize))
			{
				break;
			}

			// Code moved up on March 28, 2008 in V2.1.0 Build 42
			//
			// Check added on Aug 23, 2007 in v2.0.0.30
			// Check log buffer size constraint

			if((logBufferSize + logDataSize) >= pMainFrame->m_maxLogBufferSize)
			{
				MessageBox(NULL, "Due to internal capture buffer size limitation,\n"
					"the log file could not be completely loaded.\n", 
					"USBTrace", 
					MB_ICONINFORMATION);

				break;
			}

			logData = (PLOG_DATA)pMainFrame->GetMappedAddress((ULONG_PTR)pMainFrame->m_pLogBufferCurrent);

			// Read LOG_DATA

			retBytes = ar.Read((PVOID)((ULONG_PTR)logData + sizeof(ULONG)), 
				(logDataSize - sizeof(ULONG)));

			if(retBytes < (logDataSize - sizeof(ULONG)))
			{
				// An incomplete LOG_DATA was encountered
				break;
			}

			fileReadSize += logDataSize;

			// Fill logDataSize member
			
			logData->logDataSize = logDataSize;

			// Read additional data from CArchive to LOG_DATA

			retBytes = ReadAddData(ar, logData);

			fileReadSize += retBytes;

			// Add to list view

			if(AddLogDataToList(&listLog, logData, (ULONG_PTR)pMainFrame->m_pLogBufferCurrent, NULL, FALSE))
			{
				pMainFrame->m_pLogBufferCurrent = \
					(PBYTE)pMainFrame->m_pLogBufferCurrent + logDataSize;

				logBufferSize += logDataSize;
			}
			else
			{
				break;
			}

			// Update progress

			pMainFrame->m_wndStatusBar.SetPaneProgress(0, (LONG)((fileReadSize*100)/fileSize));

			//---------------------------------------------------------
			// TODO:
			// Filter Pending
			//---------------------------------------------------------
			// Filter and add LOG_DATA
			//
			//if(TRUE == FilterLogData(logData , pDriverMon, pSFHelper))
			//{
			//	// Display LOG_DATA
			//
			//	AddLogDataToList(&listLog, logData);
			//}
			//---------------------------------------------------------
		}
	}
	while(FALSE);

	pMainFrame->m_wndStatusBar.EnablePaneProgressBar(0, -1);
}

/*
DESCRIPTION:

  Serialize additional data in LOG_DATA to CArchive

ARGUMENTS:

  [IN] ar	- CArchive object

  [IN] logData - LOG_DATA object

RETURN:

  void
*/
void CUSBTraceDoc::SerializeAddData(CArchive& ar, PLOG_DATA logData)
{
	// Serialize Comment

	if(logData->pComment)
	{
		ULONG lSize = (ULONG)strlen((const char*)logData->pComment) + 1;	
		ar.Write(&(lSize), sizeof(ULONG));
		ar.Write(logData->pComment, lSize);
	}	
}

/*
DESCRIPTION:

  Reads additional data from CArchive to LOG_DATA object

ARGUMENTS:

  [IN] ar		- CArchive object

  [IN] logData	- points to LOG_DATA

RETURN:

  Read Byte Count
*/
UINT CUSBTraceDoc::ReadAddData(CArchive& ar, PLOG_DATA logData)
{
	ULONG dataLength = 0;
	UINT retBytes = 0, readBytes = 0;
	CMainFrame *pMainFrame = (CMainFrame *)::AfxGetMainWnd();

	// Read Comment

	if(logData->pComment != NULL)
	{
		retBytes = ar.Read((PVOID)&dataLength, sizeof(ULONG));
		readBytes += retBytes;

		logData->pComment = (PUCHAR)malloc(dataLength);

		if(logData->pComment)
		{
			retBytes = ar.Read(logData->pComment, dataLength);
			readBytes += retBytes;

			pMainFrame->listComment.push_back((PVOID)logData->pComment);
		}
	}

	return readBytes;
}
