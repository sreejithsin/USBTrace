#if !defined(AFX_PERFDLG_H__5465C530_62E7_4B87_B5D2_3A2D12482243__INCLUDED_)
#define AFX_PERFDLG_H__5465C530_62E7_4B87_B5D2_3A2D12482243__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// PerfDlg.h : header file
//

#include <vector>
#include "wdm.h"
#include "..\utdrv\ioctl.h"
#include ".\inc\usbioctl.h"
#include "Graph\2DPushGraph.h"

//---------------------------------
// Definitions
//---------------------------------

#define MIN_MBPS_RATE		4  // Below 4 Mbps, measurement is in Kbps

#define GRAPH_SHIFT_LEN		10 // Shift graph by 10 measurements on left/right

#define GRAPH_RANGE_MULTIPLIER	100 // Graph range multiplier (addition to range multiplier)

#define GRAPH_INTERVAL		10
#define GRAPH_GRID_SIZE		10

#define GRAPH_PEEK_12		12
#define GRAPH_PEEK_480		480

#define IDS_GRAPH_PEEK_12	_T("12 Mbps")
#define IDS_GRAPH_PEEK_480	_T("480 Mbps")

#define GRAPH_LINE_ID_READ	0
#define GRAPH_LINE_ID_WRITE	1

#define GRAPH_COLOR_READ	RGB(0,255,0)
#define GRAPH_COLOR_WRITE	RGB(250, 250, 210)

#define IDS_TAB_STAT	_T("Stats")
#define IDS_TAB_GRAPH	_T("Graph")

#define PERF_LIST_ROW_CONTROL		0
#define PERF_LIST_ROW_BULKORINTRPT	1
#define PERF_LIST_ROW_ISOCH			2
#define PERF_LIST_ROW_SEPERATOR		3
#define PERF_LIST_ROW_TOTAL			4

#define IDS_PERF_LIST_ROW_CONTROL		_T("Control")
#define IDS_PERF_LIST_ROW_BULKORINTRPT	_T("Bulk or Interrupt")
#define IDS_PERF_LIST_ROW_ISOCH			_T("Isochronous")
#define IDS_PERF_LIST_ROW_TOTAL			_T("Total")

#define PERF_LIST_COLUMN_TYPE		0
#define PERF_LIST_COLUMN_TODEV		1
#define PERF_LIST_COLUMN_FRDEV		2
#define PERF_LIST_COLUMN_PASS		3
#define PERF_LIST_COLUMN_FAILED		4
#define PERF_LIST_COLUMN_AVGWRSPD	5
#define PERF_LIST_COLUMN_AVGRDSPD	6
#define PERF_LIST_COLUMN_MAXWRSPD	7
#define PERF_LIST_COLUMN_MAXRDSPD	8

#define IDS_PERF_LIST_COLUMN_TYPE		_T("Type")
#define IDS_PERF_LIST_COLUMN_TODEV		_T("To Device")
#define IDS_PERF_LIST_COLUMN_FRDEV		_T("From Device")
#define IDS_PERF_LIST_COLUMN_PASS		_T("Passed")
#define IDS_PERF_LIST_COLUMN_FAILED		_T("Failed")
#define IDS_PERF_LIST_COLUMN_AVGWRSPD	_T("Avg Write Speed")
#define IDS_PERF_LIST_COLUMN_AVGRDSPD	_T("Avg Read Speed")
#define IDS_PERF_LIST_COLUMN_MAXWRSPD	_T("Max Write Speed")
#define IDS_PERF_LIST_COLUMN_MAXRDSPD	_T("Max Read Speed")

#define MAX_ERROR_TYPES				0xFF

//---------------------------------
// Structure definitions
//---------------------------------

typedef enum _UsbTransferType
{
	UsbXfer_Unknown,
	UsbXfer_Control,
	UsbXfer_BulkOrInterrupt,
	UsbXfer_Isoch
}UsbTransferType;

//---------------------------------
// Performance Stat Counters
//---------------------------------
typedef struct _PERF_STATS
{
	// Read/Write count

	ULONG nWriteToDeviceCount;
	ULONG nReadFromDeviceCount;

	// Passed/Failed count

	ULONG nPassedCount;
	ULONG nFailedCount;

	// Max/Avg Write speed

	long double fMaxWriteSpeed;
	long double fAvgWriteSpeed;

	// Max/Avg Read speed

	long double fMaxReadSpeed;
	long double fAvgReadSpeed;

	// Number of packets which had data 

	ULONG nReadDataPacketCount;
	ULONG nWriteDataPacketCount;

}PERF_STATS, *PPERF_STATS;

//---------------------------------
// Performance graph cordinate
//---------------------------------
typedef struct _PERF_POINT
{
	// X axis value of graph (Packet count or Time)

	long double nValueX;

	// Performance value (Read or Write bps)

	long double nPerfValueY;

}PERF_POINT, *PPERF_POINT;

//---------------------------------
// Error statistics
//---------------------------------
typedef struct _ERROR_STAT
{
	// USBD Error Code

	USBD_STATUS ulErrorStatus;
	
	// Error Count

	ULONG nCount;

}ERROR_STAT, *PERROR_STAT;

/////////////////////////////////////////////////////////////////////////////
// CPerfDlg dialog

class CPerfDlg : public CDialog
{
// Construction
public:
	CPerfDlg(CWnd* pParent = NULL);   // standard constructor

// Dialog Data
	//{{AFX_DATA(CPerfDlg)
	enum { IDD = IDD_PERF_DIALOG };
	CComboBox	m_readWriteCombo;
	CListCtrl		m_perfList;
	C2DPushGraph	m_perfGraph;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CPerfDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Attributes
private:
	
	// Total stats
	
	PERF_STATS m_perfTotalData;
	PERF_STATS m_perfTotalPackets;

	// BulkorInterrupt packet stats
	
	PERF_STATS m_perfBulkorInterruptData;
	PERF_STATS m_perfBulkorInterruptPackets;

	// Control packet stats
	
	PERF_STATS m_perfControlData;
	PERF_STATS m_perfControlPackets;

	// Isochronous packet stats

	PERF_STATS m_perfIsochData;
	PERF_STATS m_perfIsochPackets;

	std::vector<PERF_POINT> m_perfGraphPointRead;
	std::vector<PERF_POINT> m_perfGraphPointWrite;

	// Calibration done in Kbps : Range Multiplier

	int m_nRangeMultiplier;

	// Current graph start index

	int m_nCurrentGraphStartIndex;

	// Error statistics

	int m_nErrorCount;
	ERROR_STAT m_aErrorStat[MAX_ERROR_TYPES];

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CPerfDlg)
	virtual BOOL OnInitDialog();
	afx_msg void OnEditchangeComboReadwrite();
	afx_msg void OnSelchangeComboReadwrite();
	afx_msg void OnButtonLeft();
	afx_msg void OnButtonRight();
	afx_msg void OnNMRclickPeffList(NMHDR *pNMHDR, LRESULT *pResult);		
	afx_msg void OnBnClickedExport();
	afx_msg void OnExportPerfStats();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()

// Methods
private:

	BOOL ValidateState();

	void UpdateStatRow(int nRow, CString strName,
				 PERF_STATS& perfStatPacket, PERF_STATS& perfStatData);
							 
	void UpdateStatList();

	void UpdateGraph(int nGraph, ULONG nStartIndex);

	void ResetGraph(int nGraph);

	void ResetAllCounters();

	BOOL ParseLogAndLoadStats();

	UsbTransferType GetUsbTransferType(PLOG_DATA logData, BOOL& bDirIN, ULONG& nDataLen);

	BOOL UpdateDataXferSpeed(PLOG_DATA logData, CMainFrame *pMainFrame, 
						   USHORT nLogIndex, BOOL bDirIN, 
						   ULONG nDataLen, long double *pXferRate);

	void UpdatePerfCounters(PURB urb, BOOL bDirIN, PLOG_DATA logData, long double XferRate,
						  ULONG nDataLen, PPERF_STATS pPerfStatData, PPERF_STATS pPerfStatPacket);

	BOOL CheckIfRepeatingRequest(PLOG_DATA logData, CMainFrame *pMainFrame, USHORT nLogIndex);

	BOOL GenerateHTMLPerfStatus(CString &strInfoCode);

	BOOL GenerateTextPerfStatus(CString &strInfoCode);	

	void UpdateErrorStats(USBD_STATUS status);
public:
	afx_msg void OnBnClickedErrorstatsButton();
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_PERFDLG_H__5465C530_62E7_4B87_B5D2_3A2D12482243__INCLUDED_)
