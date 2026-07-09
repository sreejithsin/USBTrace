/***************************************************************************
*
* Copyright (C) 2004-2012 SysNucleus
*
* NAME:
*	
*	PerfDlg.cpp
*
* DESCRIPTION:
*
*	Implementation of the CPerfDlg Class 
*
*	Displays USB performance statistics(counters/graphs)
*	
*
* HISTORY: 
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	Feb 26, 2008	-	2.1.0-	Sreejith	-	Initial Version
*
*	Nov 24, 2008	-	2.1.5-	Dhanya		-	Added export(html/txt) feature
*
*	Feb 14, 2011	-	2.6	-	Sreejith	-	1. Added URB_FUNCTION_GET_MS_FEATURE_DESCRIPTOR
*												2. Added Error Statistics
*
*	Jan 3, 2012		-	2.7	-	Sreejith	-	Capture buffer (mem mapped file) has been
*												modified to map sections/views in small chunks
*												to decrease memory requirements. 
*
****************************************************************************/

#include "stdafx.h"
#include "USBTrace.h"
#include "MainFrm.h"
#include "PerfDlg.h"
#include "ErrorStatsDlg.h"

#include "USBTraceDoc.h"
#include "USBTraceView.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CPerfDlg dialog


CPerfDlg::CPerfDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CPerfDlg::IDD, pParent)
{
	//{{AFX_DATA_INIT(CPerfDlg)
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT
}


void CPerfDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CPerfDlg)
	DDX_Control(pDX, IDC_COMBO_READWRITE, m_readWriteCombo);
	DDX_Control(pDX, IDC_PEFF_LIST, m_perfList);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CPerfDlg, CDialog)
	//{{AFX_MSG_MAP(CPerfDlg)
	ON_CBN_EDITCHANGE(IDC_COMBO_READWRITE, OnEditchangeComboReadwrite)
	ON_CBN_SELCHANGE(IDC_COMBO_READWRITE, OnSelchangeComboReadwrite)
	ON_BN_CLICKED(IDC_BUTTON_LEFT, OnButtonLeft)
	ON_BN_CLICKED(IDC_BUTTON_RIGHT, OnButtonRight)
	ON_NOTIFY(NM_RCLICK, IDC_PEFF_LIST, &CPerfDlg::OnNMRclickPeffList)						
	ON_BN_CLICKED(IDEXPORT, &CPerfDlg::OnBnClickedExport)
	ON_COMMAND(ID_EXPORT_PERF_STATS, &CPerfDlg::OnExportPerfStats)
	//}}AFX_MSG_MAP
	ON_BN_CLICKED(ID_ERRORSTATS_BUTTON, &CPerfDlg::OnBnClickedErrorstatsButton)
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CPerfDlg message handlers

BOOL CPerfDlg::OnInitDialog() 
{
	CDialog::OnInitDialog();

	BeginWaitCursor();

	// Initialize Graph Control

	m_perfGraph.CreateFromStatic(IDC_PERF_GRAPH, this);

	// TODO: Range should be selectable (12Mbps / 480Mbps)

	m_perfGraph.SetPeekRange(0, GRAPH_PEEK_12);
	m_perfGraph.SetLabelForMin("0");
	m_perfGraph.SetLabelForMax(IDS_GRAPH_PEEK_12);

	m_nRangeMultiplier = 1;			// Range in Mbps, no multiplication
	m_nCurrentGraphStartIndex = 0;	// Start from beginning

	m_perfGraph.ShowGrid();
	m_perfGraph.ShowLabels();

	m_perfGraph.SetInterval(GRAPH_INTERVAL);
	m_perfGraph.SetGridSize(GRAPH_GRID_SIZE);

	m_perfGraph.RedrawWindow();

	// Initialize list control

	// Show grid lines in the log list
	// Highlight entire row on selection

	m_perfList.SetExtendedStyle(m_perfList.GetExtendedStyle() | \
		LVS_EX_GRIDLINES | LVS_EX_FULLROWSELECT);

	m_perfList.InsertColumn(PERF_LIST_COLUMN_TYPE, IDS_PERF_LIST_COLUMN_TYPE, LVCFMT_LEFT);
	m_perfList.InsertColumn(PERF_LIST_COLUMN_TODEV, IDS_PERF_LIST_COLUMN_TODEV, LVCFMT_LEFT);
	m_perfList.InsertColumn(PERF_LIST_COLUMN_FRDEV, IDS_PERF_LIST_COLUMN_FRDEV, LVCFMT_LEFT);
	m_perfList.InsertColumn(PERF_LIST_COLUMN_PASS, IDS_PERF_LIST_COLUMN_PASS, LVCFMT_LEFT);
	m_perfList.InsertColumn(PERF_LIST_COLUMN_FAILED, IDS_PERF_LIST_COLUMN_FAILED, LVCFMT_LEFT);
	m_perfList.InsertColumn(PERF_LIST_COLUMN_AVGWRSPD, IDS_PERF_LIST_COLUMN_AVGWRSPD, LVCFMT_LEFT);
	m_perfList.InsertColumn(PERF_LIST_COLUMN_AVGRDSPD, IDS_PERF_LIST_COLUMN_AVGRDSPD, LVCFMT_LEFT);
	m_perfList.InsertColumn(PERF_LIST_COLUMN_MAXWRSPD, IDS_PERF_LIST_COLUMN_MAXWRSPD, LVCFMT_LEFT);
	m_perfList.InsertColumn(PERF_LIST_COLUMN_MAXRDSPD, IDS_PERF_LIST_COLUMN_MAXRDSPD, LVCFMT_LEFT);
	
	m_perfList.SetColumnWidth(PERF_LIST_COLUMN_TYPE, 80);
	m_perfList.SetColumnWidth(PERF_LIST_COLUMN_TODEV, 150);
	m_perfList.SetColumnWidth(PERF_LIST_COLUMN_FRDEV, 150);
	m_perfList.SetColumnWidth(PERF_LIST_COLUMN_PASS, 50);
	m_perfList.SetColumnWidth(PERF_LIST_COLUMN_FAILED, 50);
	m_perfList.SetColumnWidth(PERF_LIST_COLUMN_AVGWRSPD, 100);
	m_perfList.SetColumnWidth(PERF_LIST_COLUMN_AVGRDSPD, 100);
	m_perfList.SetColumnWidth(PERF_LIST_COLUMN_MAXWRSPD, 100);
	m_perfList.SetColumnWidth(PERF_LIST_COLUMN_MAXRDSPD, 100);

	// Check preconditions 

	if(ValidateState())
	{
		// Load stats

		ResetAllCounters();

		ParseLogAndLoadStats();

		// Load stats to UI

		UpdateStatList();

		// Load Graph - Read Data Rate by default

		m_readWriteCombo.SetCurSel(GRAPH_LINE_ID_READ);

		UpdateGraph(GRAPH_LINE_ID_READ, m_nCurrentGraphStartIndex);

		EndWaitCursor();
	}

	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

void CPerfDlg::OnSelchangeComboReadwrite() 
{
	UpdateData(TRUE);
	m_nCurrentGraphStartIndex = 0;
	UpdateGraph(m_readWriteCombo.GetCurSel(), m_nCurrentGraphStartIndex);
}

void CPerfDlg::OnEditchangeComboReadwrite() 
{
	UpdateData(TRUE);
	m_nCurrentGraphStartIndex = 0;
	UpdateGraph(m_readWriteCombo.GetCurSel(), m_nCurrentGraphStartIndex);
}

void CPerfDlg::OnButtonRight() 
{
	m_nCurrentGraphStartIndex += GRAPH_SHIFT_LEN;

	UpdateGraph(m_readWriteCombo.GetCurSel(), m_nCurrentGraphStartIndex);
}

void CPerfDlg::OnButtonLeft() 
{
	if(m_nCurrentGraphStartIndex >= GRAPH_SHIFT_LEN)
	{
		m_nCurrentGraphStartIndex -= GRAPH_SHIFT_LEN;
	}

	UpdateGraph(m_readWriteCombo.GetCurSel(), m_nCurrentGraphStartIndex);
}

/*
DESCRIPTION:

  Validate current application state so that
  generated perf stats will be meaningful

ARGUMENTS:

  None

RETURN:

  BOOL
*/
BOOL CPerfDlg::ValidateState()
{
	BOOL bRetVal = TRUE;

	CMainFrame *pMainFrame = (CMainFrame *)::AfxGetMainWnd();
	CUSBTraceView *pUSBTraceView = (CUSBTraceView *)(pMainFrame->GetActiveView());
	CListCtrl& listLog = pUSBTraceView->GetListCtrl();

	do
	{
		// Check if log is empty

		if(0 == listLog.GetItemCount())
		{
			MessageBox("Capture log is empty!\n"
				"Take Performance Stats Window after completing a capture session.",
				"USBTrace",
				MB_ICONINFORMATION);
			break;
		}

		// Check if filters are enabled

		if(pMainFrame->m_dlgFilter.m_bFilter)
		{
			MessageBox("Filters are enabled!\n"
				"Performance values displayed might be incorrect",
				"USBTrace",
				MB_ICONINFORMATION);
			break;
		}

		// Check if capture entire device stack is enabled

		if(pMainFrame->m_bCaptureEntireDeviceStack)
		{
			MessageBox("Capture Entire Device Stack option is enabled!\n"
				"Performance values displayed might be incorrect",
				"USBTrace",
				MB_ICONINFORMATION);
			break;
		}

		// Check if continous capturing is enabled

		if(pMainFrame->m_bCaptureNonStop)
		{
			MessageBox("Continuous Capturing is enabled!\n"
				"Performance values displayed might be incorrect",
				"USBTrace",
				MB_ICONINFORMATION);
			break;
		}

		// Check if more than one device is selected for capturing

		if(pMainFrame->m_driverMon.m_nNumMonitoredDrivers > 1)
		{
			MessageBox("More than 1 device had been selected for capture!\n"
				"Performance values displayed might be incorrect",
				"USBTrace",
				MB_ICONINFORMATION);
			break;
		}

		// Check time stamp type

		if(pMainFrame->m_uchTimeStampType != TS_TYPE_PRECISION)
		{
			MessageBox("Performance values could not be calculated !\n"
				"Please select 'Precision' Time Stamp Type from Capture Menu before starting Capture operation",
				"USBTrace",
				MB_ICONINFORMATION);
			bRetVal = FALSE;
			break;
		}

	}while(FALSE);

	return bRetVal;
}

/*
DESCRIPTION:

  Update graph with read/write xfer rate plots

ARGUMENTS:

  [IN] nGraph		-	GRAPH_LINE_ID_READ/GRAPH_LINE_ID_WRITE

  [IN] nStartIndex	-	Index of starting packet

RETURN:

  None
*/
void CPerfDlg::UpdateGraph(int nGraph, ULONG nStartIndex)
{
	ULONG i;

	ResetGraph(nGraph);

	if(GRAPH_LINE_ID_READ == nGraph)
	{
		// Read rate plot
	
		for(i=nStartIndex; i < m_perfGraphPointRead.size(); i++)
		{
			m_perfGraph.Push(
				(int)(m_perfGraphPointRead[i].nPerfValueY * m_nRangeMultiplier), 
				GRAPH_LINE_ID_READ);
		}
	}
	else
	{
		// Write rate plot

		for(i=nStartIndex; i < m_perfGraphPointWrite.size(); i++)
		{
			m_perfGraph.Push(
				(int)(m_perfGraphPointWrite[i].nPerfValueY * m_nRangeMultiplier), 
				GRAPH_LINE_ID_WRITE);
		}
	}

	m_perfGraph.Update();
}

/*
DESCRIPTION:

  Reset Graph line

ARGUMENTS:

  None

RETURN:

  None
*/
void CPerfDlg::ResetGraph(int nGraph)
{
	int nMaxRange;
	CString strMaxRange, strMidRange;

	m_perfGraph.RemoveLine(GRAPH_LINE_ID_READ);
	m_perfGraph.RemoveLine(GRAPH_LINE_ID_WRITE);
	
	m_perfGraph.AddLine(nGraph, \
		(GRAPH_LINE_ID_READ == nGraph) ? GRAPH_COLOR_READ : GRAPH_COLOR_WRITE);

	// Auto range (Max Range = Double the maximum speed)
	// If MaxSpeed < 2 Mbps enable Kbps ranging

	if(GRAPH_LINE_ID_READ == nGraph)
	{
		m_nRangeMultiplier = (m_perfTotalData.fMaxReadSpeed < MIN_MBPS_RATE) ? \
			1024 * GRAPH_RANGE_MULTIPLIER : 1;

		nMaxRange = (int)(m_perfTotalData.fMaxReadSpeed * m_nRangeMultiplier * 2 + 2);
	}
	else
	{
		m_nRangeMultiplier = (m_perfTotalData.fMaxWriteSpeed < MIN_MBPS_RATE) ? \
			1024  * GRAPH_RANGE_MULTIPLIER : 1;

		nMaxRange = (int)(m_perfTotalData.fMaxWriteSpeed * m_nRangeMultiplier * 2 + 2);
	}

	m_perfGraph.SetPeekRange(0, nMaxRange);
	
	if(m_nRangeMultiplier > 1)
	{
		strMaxRange.Format("%d Kb/s", nMaxRange/GRAPH_RANGE_MULTIPLIER);
		strMidRange.Format("%d Kb/s", nMaxRange/(2*GRAPH_RANGE_MULTIPLIER));
	}
	else
	{
		strMaxRange.Format("%d Mb/s", nMaxRange);
		strMidRange.Format("%d Mb/s", nMaxRange/2);
	}

	m_perfGraph.SetLabelForMid(strMidRange);
	m_perfGraph.SetLabelForMax(strMaxRange);
}

/*
DESCRIPTION:

  Update stat list's row

ARGUMENTS:

  [IN] nRow		-	Row number

  [IN] strName	-	Row name

RETURN:

  None
*/
void CPerfDlg::UpdateStatRow(int nRow, CString strName,
							 PERF_STATS& perfStatPacket, PERF_STATS& perfStatData)
{
	CString strBuffer;

	m_perfList.InsertItem(nRow, strName);
	{
		strBuffer.Format("%ld packets,%ld bytes", 
			perfStatPacket.nWriteToDeviceCount, perfStatData.nWriteToDeviceCount);
		m_perfList.SetItemText(nRow, PERF_LIST_COLUMN_TODEV, strBuffer);

		strBuffer.Format("%ld packets,%ld bytes", 
			perfStatPacket.nReadFromDeviceCount, perfStatData.nReadFromDeviceCount);
		m_perfList.SetItemText(nRow, PERF_LIST_COLUMN_FRDEV, strBuffer);

		strBuffer.Format("%ld", perfStatPacket.nPassedCount);
		m_perfList.SetItemText(nRow, PERF_LIST_COLUMN_PASS, strBuffer);

		strBuffer.Format("%ld", perfStatPacket.nFailedCount);
		m_perfList.SetItemText(nRow, PERF_LIST_COLUMN_FAILED, strBuffer);

		if(perfStatData.fAvgWriteSpeed >= 1)
		{
			strBuffer.Format("%.3f Mbps", perfStatData.fAvgWriteSpeed);
			m_perfList.SetItemText(nRow, PERF_LIST_COLUMN_AVGWRSPD, strBuffer);
		}
		else
		{
			strBuffer.Format("%.3f Kbps", perfStatData.fAvgWriteSpeed * 1024);
			m_perfList.SetItemText(nRow, PERF_LIST_COLUMN_AVGWRSPD, strBuffer);
		}

		if(perfStatData.fAvgReadSpeed >= 1)
		{
			strBuffer.Format("%.3f Mbps", perfStatData.fAvgReadSpeed);
		}
		else
		{
			strBuffer.Format("%.3f Kbps", perfStatData.fAvgReadSpeed * 1024);
		}
		
		m_perfList.SetItemText(nRow, PERF_LIST_COLUMN_AVGRDSPD, strBuffer);

		if(perfStatData.fMaxWriteSpeed >= 1)
		{
			strBuffer.Format("%.3f Mbps", perfStatData.fMaxWriteSpeed);
		}
		else
		{
			strBuffer.Format("%.3f Kbps", perfStatData.fMaxWriteSpeed * 1024);
		}

		m_perfList.SetItemText(nRow, PERF_LIST_COLUMN_MAXWRSPD, strBuffer);

		if(perfStatData.fMaxReadSpeed >= 1)
		{
			strBuffer.Format("%.3f Mbps", perfStatData.fMaxReadSpeed);
		}
		else
		{
			strBuffer.Format("%.3f Kbps", perfStatData.fMaxReadSpeed * 1024);
		}

		m_perfList.SetItemText(nRow, PERF_LIST_COLUMN_MAXRDSPD, strBuffer);
	}
}

/*
DESCRIPTION:

  Load stats to list control

ARGUMENTS:

  None

RETURN:

  None
*/
void CPerfDlg::UpdateStatList()
{
	CString strBuffer;

	// Control

	UpdateStatRow(PERF_LIST_ROW_CONTROL, IDS_PERF_LIST_ROW_CONTROL,
		m_perfControlPackets, m_perfControlData);

	// Bulk or Interrupt

	UpdateStatRow(PERF_LIST_ROW_BULKORINTRPT, IDS_PERF_LIST_ROW_BULKORINTRPT,
		m_perfBulkorInterruptPackets, m_perfBulkorInterruptData);

	// Isoch

	UpdateStatRow(PERF_LIST_ROW_ISOCH, IDS_PERF_LIST_ROW_ISOCH,
		m_perfIsochPackets, m_perfIsochData);

	// Seperator

	m_perfList.InsertItem(PERF_LIST_ROW_SEPERATOR, "--");
	{
		m_perfList.SetItemText(PERF_LIST_ROW_SEPERATOR, PERF_LIST_COLUMN_TODEV, "--");
		m_perfList.SetItemText(PERF_LIST_ROW_SEPERATOR, PERF_LIST_COLUMN_FRDEV, "--");
		m_perfList.SetItemText(PERF_LIST_ROW_SEPERATOR, PERF_LIST_COLUMN_PASS, "--");
		m_perfList.SetItemText(PERF_LIST_ROW_SEPERATOR, PERF_LIST_COLUMN_FAILED, "--");
		m_perfList.SetItemText(PERF_LIST_ROW_SEPERATOR, PERF_LIST_COLUMN_AVGWRSPD, "--");
		m_perfList.SetItemText(PERF_LIST_ROW_SEPERATOR, PERF_LIST_COLUMN_AVGRDSPD, "--");
		m_perfList.SetItemText(PERF_LIST_ROW_SEPERATOR, PERF_LIST_COLUMN_MAXWRSPD, "--");
		m_perfList.SetItemText(PERF_LIST_ROW_SEPERATOR, PERF_LIST_COLUMN_MAXRDSPD, "--");
	}

	// Total

	UpdateStatRow(PERF_LIST_ROW_TOTAL, IDS_PERF_LIST_ROW_TOTAL,
		m_perfTotalPackets, m_perfTotalData);

	// Highlight the 'Total' row

	m_perfList.SetItemState(PERF_LIST_ROW_TOTAL, LVIS_SELECTED, LVIS_SELECTED);
	m_perfList.SetFocus();
}

/*
DESCRIPTION:

  Reset all performance counters/graph points

ARGUMENTS:

  None

RETURN:

  None
*/
void CPerfDlg::ResetAllCounters()
{
	// Zero all counters

	memset(&m_perfBulkorInterruptData, 0, sizeof(PERF_STATS));
	memset(&m_perfControlData, 0, sizeof(PERF_STATS));
	memset(&m_perfIsochData, 0, sizeof(PERF_STATS));
	memset(&m_perfTotalData, 0, sizeof(PERF_STATS));

	memset(&m_perfBulkorInterruptPackets, 0, sizeof(PERF_STATS));
	memset(&m_perfControlPackets, 0, sizeof(PERF_STATS));
	memset(&m_perfIsochPackets, 0, sizeof(PERF_STATS));
	memset(&m_perfTotalPackets, 0, sizeof(PERF_STATS));

	// Remove all graph points

	m_perfGraphPointRead.clear();
	m_perfGraphPointWrite.clear();

	// Reset Error Stats

	m_nErrorCount = 0;
	memset(m_aErrorStat, sizeof(m_aErrorStat), 0);
}

/*
DESCRIPTION:

  Parse the captured data to extract statistics

ARGUMENTS:

  None

RETURN:

  None
*/
BOOL CPerfDlg::ParseLogAndLoadStats()
{
	BOOL bRetVal = TRUE;
	CMainFrame *pMainFrame = NULL;
	CUSBTraceView *pUSBTraceView = NULL;
	USHORT i, nItemCount;

	PLOG_DATA logData, logDataSample = NULL;
	PURB urb = NULL;
	USHORT urbSize = 0;
	UsbTransferType usbXferType;
	BOOL bDirIN, bRepeatingRequest;
	long double XferRate;
	ULONG nDataLen;

	// Get logging list control

	pMainFrame = (CMainFrame *)::AfxGetMainWnd();

	pUSBTraceView = (CUSBTraceView *)(pMainFrame->GetActiveView());

	CListCtrl& listLog = pUSBTraceView->GetListCtrl();

	do
	{
		// Reset existing data 

		ResetAllCounters();

		// Get captured request count

		nItemCount = listLog.GetItemCount();

		if(0 == nItemCount)
		{
			bRetVal = TRUE;
			break;
		}

		// Initialize progress bar

		pMainFrame->m_wndStatusBar.EnablePaneProgressBar(0, nItemCount);

		// Parse the captured data

		for(i=0; i < nItemCount; i++)
		{
			// Update progress

			pMainFrame->m_wndStatusBar.SetPaneProgress(0, i);

			// Get logData

			logData = pMainFrame->GetLogDataAtIndex(i);

			if(!logData)
			{
				// Possibly a 'Start of Log' entry
				// Reset all counters
				// !Note: Performance stats of the last
				// capture session will only be displayed

				ResetAllCounters();

				continue;
			}

			// Inspect logData and update counters

			// Ignore non USB requests
			
			if(!logData->urbPresent)
			{
				continue;
			}

			// Ignore OUT requests and pending requests

			if(!logData->in || (STATUS_PENDING == logData->irp.IoStatus.Status))
			{
				continue;
			}

			// Added in V2.7, Jan 16, 2012
			//
			// Create logData Copy. 
			// Reason: GetLogDataAtIndex will be called now from
			// CheckIfRepeatingRequest & UpdateDataXferSpeed methods
			// which may result in remapping of the capture buffer read view,
			// thereby rendering the original logData invalid.

			// FREE
			if(logDataSample)
			{
				free(logDataSample);
				logDataSample = NULL;
			}

			// ALLOCATE
			logDataSample = (PLOG_DATA)malloc(logData->logDataSize);

			if(!logDataSample)
			{
				ResetAllCounters();
				continue;
			}

			// COPY
			memcpy(logDataSample, logData, logData->logDataSize);

			// Filter out repeating requests (IoComplete & IoCallDriver_Epilog)
			// Compare with just previous request / Or with last checked in request
			// Ignore if same 

			bRepeatingRequest = CheckIfRepeatingRequest(logDataSample, pMainFrame, i);

			if(bRepeatingRequest)
			{
				continue;
			}

			// Update perf stats
			
			urb = (PURB)(&(logDataSample->urbHeader));
			urbSize = logDataSample->urbHeader.Length;
			
			// Get Xfer Type and Data Direction
			
			nDataLen = 0;
			usbXferType = GetUsbTransferType(logDataSample, bDirIN, nDataLen);

			// Update data speed & graph points

			XferRate = 0;
			UpdateDataXferSpeed(logDataSample, pMainFrame, i, bDirIN, nDataLen, &XferRate);

			switch(usbXferType)
			{
			case UsbXfer_Unknown:
				{
					ASSERT(FALSE);
				}
				break;

			case UsbXfer_Control:
				{
					UpdatePerfCounters(urb, bDirIN, logDataSample, XferRate, nDataLen,
						&m_perfControlData, &m_perfControlPackets);
				}
				break;

			case UsbXfer_BulkOrInterrupt:
				{
					UpdatePerfCounters(urb, bDirIN, logDataSample, XferRate, nDataLen,
						&m_perfBulkorInterruptData, &m_perfBulkorInterruptPackets);
				}
				break;

			case UsbXfer_Isoch:
				{
					UpdatePerfCounters(urb, bDirIN, logDataSample, XferRate, nDataLen,
						&m_perfIsochData, &m_perfIsochPackets);
				}
				break;
			}

			// Update total stats

			if(UsbXfer_Unknown != usbXferType)
			{
				UpdatePerfCounters(urb, bDirIN, logDataSample, XferRate, nDataLen,
					&m_perfTotalData, &m_perfTotalPackets);
			}

			// Update error stats

			if(USBD_STATUS_SUCCESS != urb->UrbHeader.Status)
			{
				UpdateErrorStats(urb->UrbHeader.Status);
			}
		}

		// Update average read/write xfer speeds

		if(m_perfControlData.fAvgReadSpeed > 0)
		m_perfControlData.fAvgReadSpeed /= m_perfControlData.nReadDataPacketCount;

		if(m_perfControlData.fAvgWriteSpeed > 0)
		m_perfControlData.fAvgWriteSpeed /= m_perfControlData.nWriteDataPacketCount;

		if(m_perfBulkorInterruptData.fAvgReadSpeed > 0)
		m_perfBulkorInterruptData.fAvgReadSpeed /= m_perfBulkorInterruptData.nReadDataPacketCount;

		if(m_perfBulkorInterruptData.fAvgWriteSpeed > 0)
		m_perfBulkorInterruptData.fAvgWriteSpeed /= m_perfBulkorInterruptData.nWriteDataPacketCount;

		if(m_perfIsochData.fAvgReadSpeed > 0)
		m_perfIsochData.fAvgReadSpeed /= m_perfIsochData.nReadDataPacketCount;

		if(m_perfIsochData.fAvgWriteSpeed > 0)
		m_perfIsochData.fAvgWriteSpeed /= m_perfIsochData.nWriteDataPacketCount;

		if(m_perfTotalData.fAvgReadSpeed > 0)
		m_perfTotalData.fAvgReadSpeed /= m_perfTotalData.nReadDataPacketCount;

		if(m_perfTotalData.fAvgWriteSpeed > 0)
		m_perfTotalData.fAvgWriteSpeed /= m_perfTotalData.nWriteDataPacketCount;

	}while(FALSE);

	if(logDataSample)
	{
		free(logDataSample);
	}

	pMainFrame->m_wndStatusBar.EnablePaneProgressBar(0, -1);

	return bRetVal;
}

/*
DESCRIPTION:

  Calculate the data Xfer speed for given request

ARGUMENTS:

  [IN] logData		-	Points to LOG_DATA

  [IN] pMainFrame	-	Points to MainFrame

  [IN] nLogIndex	-	Current log index	

  [IN] bDirIN		-	TRUE = READ, FALSE = WRITE

  [OUT] pXferRate	-	Points to XferRate

RETURN:

  BOOL
*/
BOOL CPerfDlg::UpdateDataXferSpeed(PLOG_DATA logData, CMainFrame *pMainFrame, 
								   USHORT nLogIndex, BOOL bDirIN, 
								   ULONG nDataLen, long double *pXferRate)
{
	BOOL bRetVal = FALSE;
	PLOG_DATA prevLogData = NULL;
	LARGE_INTEGER outTime, inTime, elapsedTime;
	long double XferRate;
	PERF_POINT perfPoint;

	// The given request (logData) is an incomming request.
	// Parse previous requests to find the corresponding outgoing pair,
	// to calculate the read/write data speed.

	for(int i = nLogIndex-1; i >= 0; i--)
	{
		if(0 == nLogIndex)
		{
			break;
		}

		prevLogData = pMainFrame->GetLogDataAtIndex(i);

		if(NULL == prevLogData)
		{
			continue;
		}

		// If prev's direction is OUT  &&
		// IRP pointer is same as current

		if((prevLogData->in == FALSE) && (prevLogData->irpPtr == logData->irpPtr))
		{
			// 1. Calculate time taken for request to complete

			outTime.QuadPart = prevLogData->timeStamp.mSecond + \
				(prevLogData->timeStamp.second * 1000000);

			inTime.QuadPart =  logData->timeStamp.mSecond + \
				(logData->timeStamp.second * 1000000);

			elapsedTime.QuadPart = inTime.QuadPart - outTime.QuadPart;

			// 3. Calculate data xfer rate ~ Mbits/s 

			XferRate = ((float)nDataLen * 1000000 * 8) / ((float)elapsedTime.QuadPart * 1024 * 1024);

			perfPoint.nValueX = logData->timeStamp.second + \
				logData->timeStamp.mSecond/1000000;

			perfPoint.nPerfValueY = XferRate;

			// 4. Update counter and graph

			if(bDirIN)
			{
				m_perfGraphPointRead.push_back(perfPoint);		
			}
			else
			{
				m_perfGraphPointWrite.push_back(perfPoint);

			}

			*pXferRate = XferRate;

			bRetVal = TRUE;
			break;
		}
	}

	return bRetVal;
}

/*
DESCRIPTION:

  Check if this is a request repeated (IoCall Epilog vs Compl Routine)

ARGUMENTS:

  [IN] logData		-	Points to LOG_DATA

  [IN] pMainFrame	-	Points to MainFrame

  [IN] nLogIndex	-	Current log index	

RETURN:

  BOOL, TRUE = repeating request
*/
BOOL CPerfDlg::CheckIfRepeatingRequest(PLOG_DATA logData, CMainFrame *pMainFrame, 
									   USHORT nLogIndex)
{
	BOOL bIsRepeating = FALSE;
	PLOG_DATA prevLogData = NULL;

	// Parse previous requests 

	do
	{
		if(0 == nLogIndex)
		{
			break;
		}

		prevLogData = pMainFrame->GetLogDataAtIndex(nLogIndex-1);

		if(NULL == prevLogData)
		{
			// This is the beginning region of capture
			// The outgoing pair of this incomming request
			// was not captured. Hence ignore this packet
			
			bIsRepeating = TRUE;
			break;
		}

		// If prev's direction and IRP same as current

		if(prevLogData->in && (prevLogData->irpPtr == logData->irpPtr))
		{
			// If prev's status same as current

			if(prevLogData->irp.IoStatus.Status == logData->irp.IoStatus.Status)
			{
				bIsRepeating = TRUE;
			}

			// TODO_IF_REQUIRED : Compare data buffer / URB
		}

	}while(FALSE);

	return bIsRepeating;
}

/*
DESCRIPTION:

  Update performance counters (To reduce code redundancy)

ARGUMENTS:

  [IN] urb		-	Points to Urb

  [IN] bDirIN	-	Direction of request (TRUE = IN, else OUT)

  [IN] logData	-	Points to LOG_DATA

  [IN] XferRate			-	Data transfer rate

  [IN] nDataLen			-	Length of transfer data

  [IN] pPertStatData	-	Perf Stat of Data

  [IN] pPerfStatPacket	-	Perf Stat of Packets

RETURN:

  None 
*/
void CPerfDlg::UpdatePerfCounters(PURB urb, BOOL bDirIN, PLOG_DATA logData, 
								  long double XferRate, ULONG nDataLen,
								  PPERF_STATS pPerfStatData, PPERF_STATS pPerfStatPacket)
{
	if(bDirIN)
	{
		pPerfStatPacket->nReadFromDeviceCount++;
		pPerfStatData->nReadFromDeviceCount += nDataLen;

		// Data Rate

		// Max
		if(XferRate > pPerfStatData->fMaxReadSpeed)
		{
			pPerfStatData->fMaxReadSpeed = XferRate;
		}

		// Avg
		if(XferRate > 0)
		{
			pPerfStatData->fAvgReadSpeed += XferRate;
			pPerfStatData->nReadDataPacketCount++;
		}
	}
	else
	{
		pPerfStatPacket->nWriteToDeviceCount++;
		pPerfStatData->nWriteToDeviceCount += nDataLen;

		// Data Rate

		// Max
		if(XferRate > pPerfStatData->fMaxWriteSpeed)
		{
			pPerfStatData->fMaxWriteSpeed = XferRate;
		}

		// Avg
		if(XferRate > 0)
		{
			pPerfStatData->fAvgWriteSpeed += XferRate;
			pPerfStatData->nWriteDataPacketCount++;
		}
	}

	if(USBD_STATUS_SUCCESS == urb->UrbHeader.Status)
	{
		pPerfStatPacket->nPassedCount++;
	}
	else
	{
		pPerfStatPacket->nFailedCount++;
	}
}

/*
DESCRIPTION:

  Update error statistics

ARGUMENTS:

  [IN] status	-	USBD Status

RETURN:

  None
*/
void CPerfDlg::UpdateErrorStats(USBD_STATUS status)
{
	int i=0;

	// Check if error has already been logged

	for(i=0; i < m_nErrorCount; i++)
	{
		if(m_aErrorStat[i].ulErrorStatus == status)
		{
			m_aErrorStat[i].nCount++;
			break;
		}
	}

	// New error code ?

	if((i == m_nErrorCount) && (i < MAX_ERROR_TYPES))
	{
		m_aErrorStat[i].ulErrorStatus = status;
		m_aErrorStat[i].nCount = 1;

		m_nErrorCount++;
	}
}

/*
DESCRIPTION:

  Get USB Transfer Type from request

ARGUMENTS:

  [IN] logData		-	Points to LOG_DATA

  [OUT] bDirIN		-	Direction of request (TRUE = IN, else OUT)

  [OUT] nDataLen	-	Length of the data transferred

RETURN:

  UsbTransferType 
*/
UsbTransferType CPerfDlg::GetUsbTransferType(PLOG_DATA logData, BOOL& bDirIN,
											 ULONG& nDataLen)
{
	UsbTransferType usbXferType = UsbXfer_Unknown;
	PURB urb = (PURB)(&(logData->urbHeader));

	nDataLen = 0;

	switch(logData->urbHeader.Function)
	{

	// Control
	
	case URB_FUNCTION_SELECT_CONFIGURATION:
	case URB_FUNCTION_RESET_PIPE:
	case URB_FUNCTION_ABORT_PIPE:
#ifdef _XP_DDK
	case URB_FUNCTION_SYNC_RESET_PIPE:
	case URB_FUNCTION_SYNC_CLEAR_STALL:
#endif				
	case URB_FUNCTION_SELECT_INTERFACE:
	case URB_FUNCTION_TAKE_FRAME_LENGTH_CONTROL:
	case URB_FUNCTION_RELEASE_FRAME_LENGTH_CONTROL:
	case URB_FUNCTION_SET_FRAME_LENGTH:
	case URB_FUNCTION_SET_FEATURE_TO_DEVICE:
	case URB_FUNCTION_SET_FEATURE_TO_INTERFACE:
	case URB_FUNCTION_SET_FEATURE_TO_ENDPOINT:
	case URB_FUNCTION_SET_FEATURE_TO_OTHER:
	case URB_FUNCTION_CLEAR_FEATURE_TO_DEVICE:
	case URB_FUNCTION_CLEAR_FEATURE_TO_INTERFACE:
	case URB_FUNCTION_CLEAR_FEATURE_TO_ENDPOINT:
	case URB_FUNCTION_CLEAR_FEATURE_TO_OTHER:
	case URB_FUNCTION_SET_PIPE_IO_POLICY:
		{
			usbXferType = UsbXfer_Control;
			bDirIN = FALSE;
		}
		break;

	case URB_FUNCTION_SET_DESCRIPTOR_TO_DEVICE:
	case URB_FUNCTION_SET_DESCRIPTOR_TO_ENDPOINT:
	case URB_FUNCTION_SET_DESCRIPTOR_TO_INTERFACE:		
		{
			struct _URB_CONTROL_DESCRIPTOR_REQUEST *descriptorReq = \
				&(urb->UrbControlDescriptorRequest);

			usbXferType = UsbXfer_Control;
			bDirIN = FALSE;
			nDataLen = descriptorReq->TransferBufferLength;
		}
		break;

	case URB_FUNCTION_GET_DESCRIPTOR_FROM_DEVICE:
	case URB_FUNCTION_GET_DESCRIPTOR_FROM_ENDPOINT:
	case URB_FUNCTION_GET_DESCRIPTOR_FROM_INTERFACE:
		{
			struct _URB_CONTROL_DESCRIPTOR_REQUEST *descriptorReq = \
				&(urb->UrbControlDescriptorRequest);

			usbXferType = UsbXfer_Control;
			bDirIN = TRUE;
			nDataLen = descriptorReq->TransferBufferLength;
		}
		break;

	case URB_FUNCTION_GET_STATUS_FROM_DEVICE:
	case URB_FUNCTION_GET_STATUS_FROM_INTERFACE:
	case URB_FUNCTION_GET_STATUS_FROM_ENDPOINT:
	case URB_FUNCTION_GET_STATUS_FROM_OTHER:
		{
			struct _URB_CONTROL_GET_STATUS_REQUEST *statusReq = \
				&(urb->UrbControlGetStatusRequest);

			usbXferType = UsbXfer_Control;
			bDirIN = TRUE;
			nDataLen = statusReq->TransferBufferLength;
		}
		break;

	case URB_FUNCTION_GET_INTERFACE:
		{
			struct _URB_CONTROL_GET_INTERFACE_REQUEST *interfaceReq = \
				&(urb->UrbControlGetInterfaceRequest);

			usbXferType = UsbXfer_Control;
			bDirIN = TRUE;
			nDataLen = interfaceReq->TransferBufferLength;
		}
		break;

	case URB_FUNCTION_GET_CONFIGURATION:
		{
			struct _URB_CONTROL_GET_CONFIGURATION_REQUEST *configReq = \
				&(urb->UrbControlGetConfigurationRequest);

			usbXferType = UsbXfer_Control;
			bDirIN = TRUE;
			nDataLen = configReq->TransferBufferLength;
		}
		break;

	case URB_FUNCTION_GET_MS_FEATURE_DESCRIPTOR:
		{
			struct _URB_OS_FEATURE_DESCRIPTOR_REQUEST  *osFeatureReq = \
				&(urb->UrbOSFeatureDescriptorRequest);

			usbXferType = UsbXfer_Control;
			bDirIN = TRUE;
			nDataLen = osFeatureReq->TransferBufferLength;
		}
		break;

	case URB_FUNCTION_GET_FRAME_LENGTH:
	case URB_FUNCTION_GET_CURRENT_FRAME_NUMBER:
	case URB_FUNCTION_GET_PIPE_IO_POLICY:
		{
			usbXferType = UsbXfer_Control;
			bDirIN = TRUE;
		}
		break;

		
	case URB_FUNCTION_VENDOR_DEVICE:
	case URB_FUNCTION_VENDOR_INTERFACE:
	case URB_FUNCTION_VENDOR_ENDPOINT:
	case URB_FUNCTION_VENDOR_OTHER:
	case URB_FUNCTION_CLASS_DEVICE:
	case URB_FUNCTION_CLASS_INTERFACE:
	case URB_FUNCTION_CLASS_ENDPOINT:
	case URB_FUNCTION_CLASS_OTHER:
		{
			struct _URB_CONTROL_VENDOR_OR_CLASS_REQUEST *classOrVendorReq = \
				&(urb->UrbControlVendorClassRequest);

			bDirIN = \
				(BOOLEAN)(classOrVendorReq->TransferFlags & USBD_TRANSFER_DIRECTION_IN);

			usbXferType = UsbXfer_Control;
			
			nDataLen = classOrVendorReq->TransferBufferLength;
		}
		break;

	case URB_FUNCTION_CONTROL_TRANSFER:	
		{
			struct _URB_CONTROL_TRANSFER *controlTransfer = \
				&(urb->UrbControlTransfer);

			bDirIN = \
				(BOOLEAN)(controlTransfer->TransferFlags & USBD_TRANSFER_DIRECTION_IN);

			usbXferType = UsbXfer_Control;

			nDataLen = controlTransfer->TransferBufferLength;
		}
		break;

	case URB_FUNCTION_CONTROL_TRANSFER_EX:
		{
			struct _URB_CONTROL_TRANSFER_EX *controlTransferEx = \
				(struct _URB_CONTROL_TRANSFER_EX *)urb;

			bDirIN  = \
				(BOOLEAN)(controlTransferEx->TransferFlags & USBD_TRANSFER_DIRECTION_IN);

			usbXferType = UsbXfer_Control;

			nDataLen = controlTransferEx->TransferBufferLength;
		}
		break;

	// BulkOrInterrupt

	case URB_FUNCTION_BULK_OR_INTERRUPT_TRANSFER:
		{
			struct _URB_BULK_OR_INTERRUPT_TRANSFER *bulkOrInterruptTransfer = \
				&(urb->UrbBulkOrInterruptTransfer);

			bDirIN = \
				(BOOLEAN)(bulkOrInterruptTransfer->TransferFlags & USBD_TRANSFER_DIRECTION_IN);

			usbXferType = UsbXfer_BulkOrInterrupt;

			nDataLen = bulkOrInterruptTransfer->TransferBufferLength;
		}
		break;

	// Isochronous
	
	case URB_FUNCTION_ISOCH_TRANSFER:
		{
			struct _URB_ISOCH_TRANSFER *isochTransfer = \
				isochTransfer = &(urb->UrbIsochronousTransfer);

			bDirIN = \
				(BOOLEAN)(isochTransfer->TransferFlags & USBD_TRANSFER_DIRECTION_IN);

			usbXferType = UsbXfer_Isoch;

			nDataLen = isochTransfer->TransferBufferLength;
		}
		break;

	default:
		break;
	}

	return usbXferType;
}

/*
DESCRIPTION:

  Handle right click on PerfDlg stat list

ARGUMENTS:

  [IN] pNMHDR		-	Points to NMHDR

  [OUT] pResult		-	Result of the operation

RETURN:

  void
*/
void CPerfDlg::OnNMRclickPeffList(NMHDR *pNMHDR, LRESULT *pResult)
{
	CMenu menu, *subMenu;
	CPoint Pt;

	::GetCursorPos(&Pt);
	ScreenToClient(&Pt);

	menu.LoadMenu(IDR_PERF_STATUS);
	subMenu = menu.GetSubMenu(0);

	ClientToScreen(&Pt);

	subMenu->TrackPopupMenu(TPM_LEFTALIGN|TPM_RIGHTBUTTON,
		Pt.x, Pt.y, this, NULL); 
	
	*pResult = 0;
}

/*
DESCRIPTION:

  Handle Export button click

ARGUMENTS:

  None

RETURN:

  void
*/
void CPerfDlg::OnBnClickedExport()
{
	CString strFileName;	
	HANDLE hFileExport;
	CFile *pFileExport = NULL;	
	BOOL retVal = FALSE;

	CFileDialog fileOpenDlg(FALSE, 
		".html", 
		NULL, 
		OFN_OVERWRITEPROMPT, 
		"HTML (*.html)|*.html|Text (*.txt)|*.txt||");

	do
	{
		// Get export file name

		if(IDOK != fileOpenDlg.DoModal())
		{
			break;
		}

		strFileName = fileOpenDlg.GetPathName();

		// Create export file

		hFileExport = CreateFile(strFileName,
			GENERIC_WRITE, 
			0,
			NULL, 
			CREATE_ALWAYS,
			FILE_ATTRIBUTE_NORMAL,
			NULL);

		if(INVALID_HANDLE_VALUE != hFileExport)
		{
			pFileExport = new CFile(hFileExport);
		}
		else
		{
			MessageBox("Error creating export file !",
				"USBTrace", 
				MB_OK | MB_ICONEXCLAMATION);

			pFileExport = NULL;
			break;
		} 

		//Get Data
		{
			CString strInfoCode, strExt;

			strExt = strFileName.Mid(strFileName.ReverseFind('.'));
			strExt.MakeLower();

			if(strExt == ".html")
			{							
				retVal = GenerateHTMLPerfStatus(strInfoCode);
			}
			else if(strExt == ".txt")
			{
				retVal = GenerateTextPerfStatus(strInfoCode);								
			}

			if(retVal)
			{
				// Export to file
				pFileExport->Write(strInfoCode, strInfoCode.GetLength());
			}
		}

	}while(FALSE);

	// Close file

	if(pFileExport) 
	{
		pFileExport->Close();
		delete pFileExport;
	}
}

/*
DESCRIPTION:

  Generates Performance Stat HTML Export

ARGUMENTS:

  [OUT] strInfoCode		- HTML code

RETURN:

  BOOL
*/
BOOL CPerfDlg::GenerateHTMLPerfStatus(CString &strInfoCode)
{
	int iItem = -1, iSubItem = 9;
	BOOL retVal = FALSE;

	do
	{
		// Write html header

		strInfoCode += "<font color=\"grey\"><i>HTML Performance Stat File Generated By USBTrace</i></font><BR><BR>";
		strInfoCode += "<TABLE border=\"1\">";

		strInfoCode += "<TR><TD>"IDS_PERF_LIST_COLUMN_TYPE"</TD><TD>"
						IDS_PERF_LIST_COLUMN_TODEV"</TD><TD>"
						IDS_PERF_LIST_COLUMN_FRDEV"</TD>";
		
		strInfoCode += "<TD>"IDS_PERF_LIST_COLUMN_PASS"</TD><TD>"
			IDS_PERF_LIST_COLUMN_FAILED"</TD><TD>"
			IDS_PERF_LIST_COLUMN_AVGWRSPD"</TD><TD>"
			IDS_PERF_LIST_COLUMN_AVGRDSPD"</TD><TD>"
			IDS_PERF_LIST_COLUMN_MAXWRSPD"</TD><TD>"
			IDS_PERF_LIST_COLUMN_MAXRDSPD"</TD></TR>";

		// Export items

		while((iItem = m_perfList.GetNextItem(iItem, LVNI_ALL)) != -1)
		{	
			strInfoCode += "<TR>";

			// Get/Export sub items
			for(int i = 0; i < iSubItem; i++)
			{
				strInfoCode += "<TD>" + m_perfList.GetItemText(iItem, i) + "</TD>";							
			}

			strInfoCode += "</TR>";		
		}

		strInfoCode += "</TABLE>";
		retVal = TRUE;

	}while(FALSE);

	return retVal;
}

/*
DESCRIPTION:

  Generates Performance Stat report in TEXT format

ARGUMENTS:

  [OUT] strInfoCode	- TEXT code

RETURN:

  BOOL
*/
BOOL CPerfDlg::GenerateTextPerfStatus(CString &strInfoCode)
{
	int iItem = -1, iSubItem = 9;
	BOOL retVal = FALSE;
	CString strHeadings[] = {IDS_PERF_LIST_COLUMN_TYPE, IDS_PERF_LIST_COLUMN_TODEV, \
							IDS_PERF_LIST_COLUMN_FRDEV, IDS_PERF_LIST_COLUMN_PASS, \
							IDS_PERF_LIST_COLUMN_FAILED, IDS_PERF_LIST_COLUMN_AVGWRSPD, \
							IDS_PERF_LIST_COLUMN_AVGRDSPD, IDS_PERF_LIST_COLUMN_MAXWRSPD, \
							IDS_PERF_LIST_COLUMN_MAXRDSPD};
	
	do
	{
		// Generate header
		strInfoCode.Empty();
		strInfoCode += "\t\tPerformance Stat File Generated By USBTrace\r\n";		
		strInfoCode += "\t\t==============================================\r\n\r\n";
		
		// Export items
		while((iItem = m_perfList.GetNextItem(iItem, LVNI_ALL)) != -1 )
		{	
			CString strItemText = m_perfList.GetItemText(iItem, 0);
			if(strItemText == "--")
			{
				continue;
			}

			// Get/Export sub items
			for(int i = 0; i < iSubItem; i++)
			{
				strInfoCode += strHeadings[i] + ": ";
				strInfoCode += m_perfList.GetItemText(iItem, i) + "\r\n";											
			}
			strInfoCode += "----------------------------------------------\r\n";		
		}

		retVal = TRUE;

	}while(FALSE);

	return retVal;
}

/*
DESCRIPTION:

  Handles 'Export' menu click

ARGUMENTS:

  None

RETURN:

  void
*/
void CPerfDlg::OnExportPerfStats()
{
	OnBnClickedExport();
}

/*
DESCRIPTION:

  Display Error Statistics Dialog

ARGUMENTS:

  None

RETURN:

  void
*/
void CPerfDlg::OnBnClickedErrorstatsButton()
{
	CErrorStatsDlg dlgErrorStats;

	dlgErrorStats.m_pErrorStats = m_aErrorStat;
	dlgErrorStats.m_nErrorCount = m_nErrorCount;

	dlgErrorStats.DoModal();
}
