/***************************************************************************
*
* Copyright (C) 2004-2013 SysNucleus
*
* NAME:
*	
*	ExportDlg.cpp
*
* DESCRIPTION:
*
*	Implementation of the CExportDlg Class 
*
*	Exports log as HTML/XML/TEXT
*	
*
* HISTORY: 
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	Jan 28, 2006	-	1.3	-	Sreejith	-	Initial Version
*
*	Oct 13, 2007	-	2.0.1-	Sreejith	-	Added device class info in
*												exported file
*
*	Feb 19, 2008	-	2.1.0-	Sreejith	-	Added export to CSV file option
*
*	Dec 7, 2011		-	2.7.0-	Sreejith	-	1. Fixed issue while exporting large logged data
*												to HTML/CSV files. 'Out of Memory' error.
*
*												2. Added option to cancel Export operation
*
*	March 20, 2013	-	2.8	-	Sreejith	-	1. Removed space for empty data in CSV export
*												2. Export performance (speed) improvement
*												3. Fixed exception while cancelling export
*												4. Added HTML / XML headers
*												5. HTML Export format made W3C compliant
*
****************************************************************************/

#include "stdafx.h"
#include "USBTrace.h"
#include "MainFrm.h"
#include "ExportDlg.h"

#include "USBTraceDoc.h"
#include "USBTraceView.h"
#include "InfoGen.h"
#include "DeviceClassManager.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

//---------------------
// External variables
//---------------------

extern CDeviceClassManager g_deviceClassManager;
extern CString g_strHexHash[];

//---------------------
// Globals
//---------------------

struct EXPORT_PARAMS
{
	CExportDlg *exportDlg;
	CString fileName;
	UINT nSeqStart;
	UINT nSeqEnd;
	UINT nBaseSeq;
	CMainFrame *pMainFrame;
	CProgressCtrl *progressCtrl;
	BOOL bCancel;
}g_exportParams;

/////////////////////////////////////////////////////////////////////////////
// CExportDlg dialog


CExportDlg::CExportDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CExportDlg::IDD, pParent)
{
	//{{AFX_DATA_INIT(CExportDlg)
	m_strFileName = _T("");
	m_nUISeqEnd = 0;
	m_nUISeqStart = 0;
	m_nBaseSeq = 0;
	//}}AFX_DATA_INIT
}

void CExportDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CExportDlg)
	DDX_Control(pDX, IDC_EXPORT_PROGRESS, m_progressExport);
	DDX_Text(pDX, IDC_FILENAME_EDIT, m_strFileName);
	DDX_Text(pDX, IDC_ENDNO_EDIT, m_nUISeqEnd);
	DDX_Text(pDX, IDC_STARTNO_EDIT, m_nUISeqStart);
	//}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(CExportDlg, CDialog)
	//{{AFX_MSG_MAP(CExportDlg)
	ON_BN_CLICKED(IDC_BROWSE_BUTTON, OnBrowseButton)
	ON_BN_CLICKED(IDC_EXPORT_BUTTON, OnExportButton)
	//}}AFX_MSG_MAP
	ON_WM_CLOSE()
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CExportDlg message handlers

BOOL CExportDlg::OnInitDialog() 
{
	char strDefaultFileName[MAX_PATH];
	CMainFrame *pMainFrame = NULL;
	CUSBTraceView *pUSBTraceView = NULL;
	CString strBaseSeq;

	CDialog::OnInitDialog();

	// Initialize default values

	GetCurrentDirectory(MAX_PATH, strDefaultFileName);
	m_strFileName = strDefaultFileName;
	m_strFileName += _T("\\UTLog.html");

	// Get logging list control

	pMainFrame = (CMainFrame *)::AfxGetMainWnd();
	pUSBTraceView = (CUSBTraceView *)(pMainFrame->GetActiveView());
	CListCtrl& listLog = pUSBTraceView->GetListCtrl();

	if(listLog.GetItemCount())
	{
		// Find the sequence number of the first request in 
		// the list

		strBaseSeq = listLog.GetItemText(0, 0);
		sscanf_s(strBaseSeq, "%d", &m_nBaseSeq);

		// Set start seq to sequence number of request #0

		m_nUISeqStart = m_nBaseSeq;

		// Set end seq number

		m_nUISeqEnd = m_nBaseSeq + listLog.GetItemCount() - 1;
	}

	UpdateData(FALSE);

	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

void CExportDlg::OnBrowseButton() 
{
	UpdateData(TRUE);

	CFileDialog fileOpenDlg(FALSE, ".html", NULL, OFN_OVERWRITEPROMPT, "HTML Log (*.html)|*.html|XML Log (*.xml)|*.xml|CSV Log (*.csv)|*.csv|Text Log (*.txt)|*.txt||");

	if(IDOK == fileOpenDlg.DoModal())
	{
		m_strFileName = fileOpenDlg.GetPathName();
		UpdateData(FALSE);
	}
}


/*
DESCRIPTION:

  Generates sequence prolog

ARGUMENTS:

  [IN] strInfoCode	- HTML/XML/TEXT code

  [IN] nStyle		- HTML, XML or TEXT

  [IN] nRequest		- Sequence Number

  [IN] bIn			- Direction (IN if TRUE, else OUT)

RETURN:

  VOID
*/
void GenerateSequenceProlog(CString &strInfoCode, int nStyle, 
										int nRequest, BOOL bIn)
{
	CString strDir = (bIn) ? "[IN]" : "[OUT]";

	switch(nStyle)
	{
	case INFOGEN_STYLE_HTML:
		strInfoCode.Format("<a name=\"Request%d\"></a><HR><B>Request # %d %s </B><HR>", 
			nRequest, nRequest, strDir);
		break;

	case INFOGEN_STYLE_XML:
		strInfoCode.Format("<Request Number = \"%d\" Dir = \"%s\">", 
			nRequest, strDir);
		break;

	case INFOGEN_STYLE_TEXT:
		strInfoCode.Format("--------- Request # %d ----%s----\r\n\r\n", 
			nRequest, strDir);
		break;
	}
}

/*
DESCRIPTION:

  Generates sequence epilog

ARGUMENTS:

  [IN] strInfoCode	- HTML/XML/TEXT code

  [IN] nStyle		- HTML, XML or TEXT

RETURN:

  VOID
*/
void GenerateSequenceEpilog(CString &strInfoCode, int nStyle)
{
	switch(nStyle)
	{
	case INFOGEN_STYLE_HTML:
		strInfoCode = "";
		break;
	case INFOGEN_STYLE_XML:
		strInfoCode.Format("</Request>");
		break;
	case INFOGEN_STYLE_TEXT:
		strInfoCode = "";
		break;
	}
}

/*
DESCRIPTION:

  Write the index table for CSV log file 

ARGUMENTS:

  [IN]	pExportFile	- Points to export file pointer

  [IN]	pMainFrame	- Points to MainFrame

RETURN:

  VOID
*/
void GenerateCSVLogFile(CFile* pFileExport, CMainFrame* pMainFrame)
{
	CString strBuffer, strDataBytes;
	PLOG_DATA logData;

	CUSBTraceView *pUSBTraceView = (CUSBTraceView *)pMainFrame->GetActiveView();
	CListCtrl& listLog = pUSBTraceView->GetListCtrl();

	strBuffer.Empty();
	strBuffer += "Seq,Type,Time,Request,I/O,EP,DO,IRP,Status,Data,Data Len\r\n";
	pFileExport->Write(strBuffer, strBuffer.GetLength());
	
	for(UINT i = g_exportParams.nSeqStart; i <= g_exportParams.nSeqEnd; i++)
	{
		if(g_exportParams.bCancel)
		{
			break;
		}

		logData = (PLOG_DATA)pMainFrame->GetLogDataAtIndex(i);

		strBuffer.Format("%d,", i + g_exportParams.nBaseSeq);

		strBuffer += listLog.GetItemText(i, 1) + ",";  
		strBuffer += listLog.GetItemText(i, 2) + ",";
		strBuffer += listLog.GetItemText(i, 3) + ",";
		strBuffer += listLog.GetItemText(i, 4) + ",";
		strBuffer += listLog.GetItemText(i, 5) + ",";
		strBuffer += listLog.GetItemText(i, 6) + ",";
		strBuffer += listLog.GetItemText(i, 7) + ",";
		strBuffer += listLog.GetItemText(i, 8) + ",";

		// Data Snippet
		{
			strDataBytes = "";

			if(logData && logData->displayBuffer)
			{
				PVOID bufferPtr;
				USHORT urbSize = 0;

				strDataBytes.Empty();

				urbSize = (logData->urbPresent) ? logData->urbHeader.Length : \
												sizeof(struct _URB_HEADER);

				bufferPtr = (PVOID)((PUCHAR)&(logData->urbHeader) + urbSize);

				for(UINT j=0; j < logData->bufferLen; j++)
				{
					strDataBytes += g_strHexHash[((PUCHAR)bufferPtr)[j]] + ' ';
				}
			}
			
			strBuffer += strDataBytes + ",";
		}

		strBuffer += listLog.GetItemText(i, 10) + "\r\n";

		pFileExport->Write(strBuffer, strBuffer.GetLength());
		strBuffer.Empty();
		strBuffer.FreeExtra();

		g_exportParams.progressCtrl->StepIt();
	}
}

/*
DESCRIPTION:

  Generates the index table for HTML export pages

ARGUMENTS:

  [IN]	pFileExport	- Points to export file pointer

  [IN]	pMainFrame	- Points to MainFrame

RETURN:

  VOID
*/
void GenerateHTMLLogIndex(CFile* pFileExport, CMainFrame* pMainFrame)
{
	CString strBuffer, strHTMLIndex;
	PLOG_DATA logData;

	CUSBTraceView *pUSBTraceView = (CUSBTraceView *)pMainFrame->GetActiveView();
	CListCtrl& listLog = pUSBTraceView->GetListCtrl();

	strHTMLIndex.Empty();
	strBuffer.Empty();

	strBuffer += "<!DOCTYPE HTML PUBLIC \"-//W3C//DTD HTML 4.01 Transitional//EN\" \"http://www.w3.org/TR/html4/loose.dtd\">"
		"<html><head>"
		"<meta http-equiv=\"Content-Type\" content=\"text/html; charset=UTF-8\">"		
		"<title>SysNucleus USBTrace USB Capture Log File</title></head><body>";
	strBuffer += "<font color=\"grey\"><i>HTML Log File Generated By USBTrace</i></font><BR><BR>";
	strBuffer += "<TABLE border=\"1\">";
	strBuffer += "<TR><TH>Seq<TH>Type<TH>Time<TH>Request<TH>I/O<TH>EP<TH>DO<TH>IRP<TH>Status<TH>Data Len";
	strHTMLIndex += strBuffer;
	strBuffer.Empty();

	for(UINT i = g_exportParams.nSeqStart; i <= g_exportParams.nSeqEnd; i++)
	{
		if(g_exportParams.bCancel)
		{
			break;
		}

		logData = (PLOG_DATA)pMainFrame->GetLogDataAtIndex(i);

		if(logData)
		{
			strBuffer.Format("<TR><TD><a href=\"#Request%d\">#%d</a>", 
				(i + g_exportParams.nBaseSeq), (i + g_exportParams.nBaseSeq));
		}
		else
		{
			// Start Of Log Entry
			strBuffer.Format("<TR><TD>#%d", i);
		}

		strBuffer += "<TD>" + listLog.GetItemText(i, 1);  
		strBuffer += "<TD>" + listLog.GetItemText(i, 2);
		strBuffer += "<TD>" + listLog.GetItemText(i, 3);

		if(logData)
		{
			strBuffer += "<TD>" + listLog.GetItemText(i, 4);
			strBuffer += "<TD>" + listLog.GetItemText(i, 5);
			strBuffer += "<TD>" + listLog.GetItemText(i, 6);
			strBuffer += "<TD>" + listLog.GetItemText(i, 7);
			strBuffer += "<TD>" + listLog.GetItemText(i, 8);
			// Column 9, Buffer Snippet is not included
			strBuffer += "<TD>" + listLog.GetItemText(i, 10);
			strBuffer += "<BR>";
		}
		else
		{
			// Start Of Log Entry
			strBuffer += "<TD>-<TD>-<TD>-<TD>-<TD>-<TD>-<BR>";
		}

		strHTMLIndex += strBuffer;
		strBuffer.Empty();
		strBuffer.FreeExtra();
	}

	strHTMLIndex += "</TABLE>";
	pFileExport->Write(strHTMLIndex, strHTMLIndex.GetLength());
}

UINT ExportThread(LPVOID pParam)
{
	HANDLE hFileExport;
	CFile *pFileExport = NULL;
	CInfoGen infoGen;
	PLOG_DATA logData = NULL;
	CString strInfoCode, strExt, strBuffer, strLogDataInfo;

	do
	{
		// Create export file

		hFileExport = CreateFile(g_exportParams.fileName,
			GENERIC_WRITE, 
			0,
			NULL, 
			CREATE_ALWAYS,
			FILE_FLAG_WRITE_THROUGH,
			NULL);

		if(INVALID_HANDLE_VALUE != hFileExport)
		{
			pFileExport = new CFile(hFileExport);
		}
		else
		{
			MessageBox(NULL, "Cannot create the specified file !", "USBTrace", MB_ICONINFORMATION);
			pFileExport = NULL;
			break;
		}

		// Init progress bar

		g_exportParams.progressCtrl->SetRange32(0, 0);
		g_exportParams.progressCtrl->OffsetPos(0);

		g_exportParams.progressCtrl->SetRange32(0, (g_exportParams.nSeqEnd - g_exportParams.nSeqStart + 1));
		g_exportParams.progressCtrl->OffsetPos(0);
		g_exportParams.progressCtrl->SetStep(1);

		infoGen.m_nStyle = INFOGEN_STYLE_TEXT;

		strExt = g_exportParams.fileName.Mid(g_exportParams.fileName.ReverseFind('.'));
		strExt.MakeLower();

		if(strExt == ".html")
		{
			infoGen.m_nStyle = INFOGEN_STYLE_HTML;
			GenerateHTMLLogIndex(pFileExport, g_exportParams.pMainFrame);
		}
		else if(strExt == ".xml")
		{
			infoGen.m_nStyle = INFOGEN_STYLE_XML;

			strInfoCode = _T("<?xml version=\"1.0\"?><UTLOG>");
			pFileExport->Write(strInfoCode, strInfoCode.GetLength());
		}
		else if(strExt == ".txt")
		{
			infoGen.m_nStyle = INFOGEN_STYLE_TEXT;

			strInfoCode = _T("[ TXT Log File Generated By USBTrace ]\r\n\r\n");
			pFileExport->Write(strInfoCode, strInfoCode.GetLength());
		}
		else if(strExt == ".csv")
		{
			GenerateCSVLogFile(pFileExport, g_exportParams.pMainFrame);
			
			// No need for details(additional info) for CSV file
			// Break out!
			goto _CloseFile;
		}

		// Write data to export file

		for(UINT i = g_exportParams.nSeqStart; i <= g_exportParams.nSeqEnd; i++)
		{
			if(g_exportParams.bCancel)
			{
				break;
			}

			logData = (PLOG_DATA)g_exportParams.pMainFrame->GetLogDataAtIndex(i);

			if(logData)
			{
				strLogDataInfo.Empty();
				strInfoCode.Empty();
				strInfoCode.FreeExtra();

				if(infoGen.GetInfoCode(logData, strInfoCode))
				{
					// Add data buffer 
					infoGen.AddBufferCode(logData, strInfoCode);

					// Prolog
					GenerateSequenceProlog(strBuffer, infoGen.m_nStyle, (i + g_exportParams.nBaseSeq), logData->in);
					strLogDataInfo += strBuffer;

					// Request Log
					strLogDataInfo += strInfoCode;

					// Added in V2.0.1 Build 33 on Oct 13, 2007
					// Generate Class Info and add to export log

					if(g_deviceClassManager.GetRequestInfo(GET_REQUEST_INFO_CODE,
						infoGen.m_nStyle, logData, strInfoCode, strBuffer))
					{
						strLogDataInfo += strInfoCode;
					}

					// Epilog
					GenerateSequenceEpilog(strBuffer, infoGen.m_nStyle);
					strLogDataInfo += strBuffer;

					// Write to file
					pFileExport->Write(strLogDataInfo, strLogDataInfo.GetLength());
				}
			}

			g_exportParams.progressCtrl->StepIt();
		}

		if(INFOGEN_STYLE_XML == infoGen.m_nStyle)
		{
			strInfoCode = _T("</UTLOG>");
			pFileExport->Write(strInfoCode, strInfoCode.GetLength());
		}
		else if(INFOGEN_STYLE_HTML == infoGen.m_nStyle)
		{
			strInfoCode = _T("</body></html>");
			pFileExport->Write(strInfoCode, strInfoCode.GetLength());
		}

_CloseFile:
		if(!g_exportParams.bCancel)
		{
			MessageBox(NULL, "Log exported to file successfully !", "USBTrace", MB_ICONINFORMATION);
		}

	}while(false);

	// Close file

	if(pFileExport) 
	{
		pFileExport->Close();
		delete pFileExport;

		// If the export operation has been cancelled 
		// delete the file
		if(g_exportParams.bCancel)
		{
			try
			{
				CFile::Remove(g_exportParams.fileName);
			}
			catch(CFileException *pEx)
			{
				// Ignore
				pEx->Delete();
			}
		}
	}
	g_exportParams.progressCtrl->SetRange32(0, 0);
	g_exportParams.progressCtrl->OffsetPos(0);

	g_exportParams.exportDlg->OnFinishExport();

	return 0;
}

void CExportDlg::OnExportButton() 
{
	CMainFrame *pMainFrame = NULL;
	CUSBTraceView *pUSBTraceView = NULL;
	CString strButtonText;
	UINT nItemCount;

	do
	{
		// Get button text
		GetDlgItem(IDC_EXPORT_BUTTON)->GetWindowText(strButtonText);

		if(strButtonText == "Export")
		{
			// Disable all controls

			GetDlgItem(IDC_BROWSE_BUTTON)->EnableWindow(FALSE);
			GetDlgItem(IDC_FILENAME_EDIT)->EnableWindow(FALSE);
			GetDlgItem(IDC_STARTNO_EDIT)->EnableWindow(FALSE);
			GetDlgItem(IDC_ENDNO_EDIT)->EnableWindow(FALSE);

			// Get logging list control

			pMainFrame = (CMainFrame *)::AfxGetMainWnd();

			pUSBTraceView = (CUSBTraceView *)(pMainFrame->GetActiveView());

			CListCtrl& listLog = pUSBTraceView->GetListCtrl();

			// Validate inputs

			UpdateData(TRUE);

			if(0 == (nItemCount = listLog.GetItemCount()))
			{
				MessageBox("Empty Log !", "USBTrace", MB_ICONINFORMATION);
				break;
			}

			if(m_nUISeqEnd < m_nUISeqStart)
			{
				MessageBox("Start sequence number greater than end sequence number !", 
					"USBTrace", MB_ICONINFORMATION);
				break;
			}

			// Validate lower boundary
		
			if((m_nUISeqStart < m_nBaseSeq) || (m_nUISeqEnd < m_nBaseSeq))
			{
				MessageBox("Invalid start or end sequence number !", "USBTrace", MB_ICONINFORMATION);
				break;
			}

			// Find the relative sequence numbers
			// (offset from the base/first request)

			m_nSeqStart = m_nUISeqStart - m_nBaseSeq;
			m_nSeqEnd = m_nUISeqEnd - m_nBaseSeq;

			// Validate upper boundary

			if((m_nSeqStart >= nItemCount) || (m_nSeqEnd >= nItemCount))
			{
				MessageBox("Invalid start or end sequence number !", "USBTrace", MB_ICONINFORMATION);
				break;
			}

			// Initalize export params

			g_exportParams.exportDlg = this;
			g_exportParams.fileName = m_strFileName;
			g_exportParams.nSeqStart = m_nSeqStart;
			g_exportParams.nSeqEnd = m_nSeqEnd;
			g_exportParams.nBaseSeq = m_nBaseSeq;
			g_exportParams.pMainFrame = pMainFrame;
			g_exportParams.progressCtrl = &m_progressExport;
			g_exportParams.bCancel = FALSE;

			// Export Button now becomes Cancel Button
			GetDlgItem(IDC_EXPORT_BUTTON)->SetWindowText("Cancel");

			// Change window title
			SetWindowText("Export Utility (Exporting, Please wait..)");

			// Start the Export thread
			AfxBeginThread((AFX_THREADPROC)ExportThread, NULL);
		}
		else
		{
			g_exportParams.bCancel = TRUE;
			OnFinishExport();
		}

	}while(FALSE);
}

void CExportDlg::OnFinishExport()
{
	if(::IsWindow(m_hWnd))
	{
		GetDlgItem(IDC_EXPORT_BUTTON)->SetWindowText("Export");
		SetWindowText("Export Utility");

		// Enable all controls
		GetDlgItem(IDC_BROWSE_BUTTON)->EnableWindow(TRUE);
		GetDlgItem(IDC_FILENAME_EDIT)->EnableWindow(TRUE);
		GetDlgItem(IDC_STARTNO_EDIT)->EnableWindow(TRUE);
		GetDlgItem(IDC_ENDNO_EDIT)->EnableWindow(TRUE);
	}
}


void CExportDlg::OnClose()
{
	g_exportParams.bCancel = TRUE;
	CDialog::OnClose();
}
