// USBTraceView.cpp : implementation of the CUSBTraceView class
//

#include "stdafx.h"
#include "USBTrace.h"
#include "Log.h"

#include "MainFrm.h"
#include "Info.h"
#include "Buffer.h"
#include "USBTraceDoc.h"
#include "USBTraceView.h"
#include "DeviceClassManager.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CUSBTraceView

IMPLEMENT_DYNCREATE(CUSBTraceView, CListView)

BEGIN_MESSAGE_MAP(CUSBTraceView, CListView)
	//{{AFX_MSG_MAP(CUSBTraceView)
	ON_WM_DESTROY()
	ON_WM_RBUTTONDOWN()
	ON_COMMAND(ID_RESIZE_COLUMNS, OnResizeColumns)
	ON_COMMAND(ID_EXPORT_DEVINFO, OnExportDevInfo)
	ON_WM_MOUSEMOVE()
	ON_WM_LBUTTONDOWN()
	ON_WM_KEYDOWN()
	ON_NOTIFY_REFLECT(LVN_ITEMCHANGED, OnItemchanged)
	ON_NOTIFY_REFLECT(NM_CUSTOMDRAW, OnCustomDraw)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CUSBTraceView construction/destruction

CUSBTraceView::CUSBTraceView()
{
	m_bInitialUpdate = TRUE;
}

CUSBTraceView::~CUSBTraceView()
{
}

BOOL CUSBTraceView::PreCreateWindow(CREATESTRUCT& cs)
{
	// TODO: Modify the Window class or styles here by modifying
	//  the CREATESTRUCT cs

	cs.style |= LVS_REPORT | LVS_SHOWSELALWAYS | LVS_SINGLESEL;
	
	return CListView::PreCreateWindow(cs);
}

/////////////////////////////////////////////////////////////////////////////
// CUSBTraceView drawing

void CUSBTraceView::OnDraw(CDC* pDC)
{
	CUSBTraceDoc* pDoc = GetDocument();
	ASSERT_VALID(pDoc);
	
	// TODO: add draw code for native data here
}

void CUSBTraceView::OnCustomDraw(NMHDR* pNMHDR, LRESULT* pResult)
{	
	NMLVCUSTOMDRAW* pLVCD = reinterpret_cast<NMLVCUSTOMDRAW*>( pNMHDR );

	// Take the default processing unless we set this to something else below.

	*pResult = CDRF_DODEFAULT;

	// First thing - check the draw stage. If it's the control's prepaint
	// stage, then tell Windows we want messages for every item.
	
	if(CDDS_PREPAINT == pLVCD->nmcd.dwDrawStage)
	{
		*pResult = CDRF_NOTIFYITEMDRAW;
	}
	else if(CDDS_ITEMPREPAINT == pLVCD->nmcd.dwDrawStage)
	{
		// This is the notification message for an item.  We'll request
		// notifications before each subitem's prepaint stage.

		*pResult = CDRF_NOTIFYSUBITEMDRAW;
	}
    else if((CDDS_ITEMPREPAINT | CDDS_SUBITEM) == pLVCD->nmcd.dwDrawStage)
	{
		// This is the prepaint stage for an item. Here's where we set the
		// item's text color. Our return value will tell Windows to draw the
		// item itself, but it will use the new color we set here.

		CMainFrame *pMainFrame = (CMainFrame *)GetParent();
		CListCtrl& listLogData = GetListCtrl();
		
		PLOG_DATA logData = \
			(PLOG_DATA)pMainFrame->GetLogDataAtIndex((int)pLVCD->nmcd.dwItemSpec);


		COLORREF crText, crBgColor;

		crText = RGB(0,0,0);
		crBgColor = RGB(255,255,255);

		// Grayed for IN only 

		if(logData && logData->in)
		{
			crBgColor = RGB(224,223,227); 
		}

		// Start Of Log

		if(!logData)
		{
			crBgColor = RGB(224,223,227);

			crText = RGB(0,0,140);
		}

		// Color for status column

		if(pLVCD->iSubItem == 0)
		{
			if(logData && logData->in)
			{
				if(0 == logData->irp.IoStatus.Status)
				{
					crBgColor = RGB(0, 180, 0);		// SUCCESS
				}
				else if(0x103 == logData->irp.IoStatus.Status)
				{
					crBgColor = RGB(170,174,138);	// PENDING
				}
				else
				{
					crBgColor = RGB(200, 0, 0);		// ERROR
				}
			}
			else
			{
				crBgColor = RGB(170,179,206);
			}
		}

		// Set color for flagged requests

		if(logData && logData->isFlagged)
		{			
			crBgColor = RGB(238, 221, 130);
			
		}

		// Store the color back in the NMLVCUSTOMDRAW struct.

		pLVCD->clrText = crText;
		pLVCD->clrTextBk = crBgColor;

		// Tell Windows to paint the control itself.

		*pResult = CDRF_DODEFAULT;
	}
}

void CUSBTraceView::OnInitialUpdate()
{
	CListView::OnInitialUpdate();

	// TODO: You may populate your ListView with items by directly accessing
	//  its list control through a call to GetListCtrl().

    ASSERT(GetStyle() & LVS_REPORT);

	if(m_bInitialUpdate)
	{
		int nWidth;
 		CListCtrl& listLog = GetListCtrl();
		CWinApp *app;

		// Show grid lines in the log list
		// Highlight entire row on selection

		listLog.SetExtendedStyle(listLog.GetExtendedStyle() | \
			LVS_EX_GRIDLINES | LVS_EX_FULLROWSELECT);

		// Create the CPPToolTip object

		m_tooltip.Create(this);

		m_tooltip.SetDelayTime(PPTOOLTIP_TIME_AUTOPOP, (60*1000));

		m_tooltip.SetTransparency(10);

		m_tooltip.SetMaxTipWidth(600);

		// No tables please

		m_infoGen.m_nStyle = INFOGEN_STYLE_TOOLTIPS;

		// Add columns

		listLog.InsertColumn(LOG_LIST_COLUMN_SEQ, IDS_LOG_LIST_SEQ, LVCFMT_LEFT);
		listLog.InsertColumn(LOG_LIST_COLUMN_TYPE, IDS_LOG_LIST_TYPE, LVCFMT_LEFT);
		listLog.InsertColumn(LOG_LIST_COLUMN_TS, IDS_LOG_LIST_TS, LVCFMT_LEFT);
		listLog.InsertColumn(LOG_LIST_COLUMN_REQUEST, IDS_LOG_LIST_REQUEST, LVCFMT_LEFT);
		listLog.InsertColumn(LOG_LIST_COLUMN_IO, IDS_LOG_LIST_IO, LVCFMT_LEFT);
		listLog.InsertColumn(LOG_LIST_COLUMN_ENDPOINT, IDS_LOG_LIST_ENDPOINT, LVCFMT_LEFT);
		listLog.InsertColumn(LOG_LIST_COLUMN_DO, IDS_LOG_LIST_DO, LVCFMT_LEFT);
		listLog.InsertColumn(LOG_LIST_COLUMN_IRP, IDS_LOG_LIST_IRP, LVCFMT_LEFT);
		listLog.InsertColumn(LOG_LIST_COLUMN_STATUS, IDS_LOG_LIST_STATUS, LVCFMT_LEFT);
		listLog.InsertColumn(LOG_LIST_COLUMN_DATA, IDS_LOG_LIST_DATA, LVCFMT_LEFT);
		listLog.InsertColumn(LOG_LIST_COLUMN_BUFFERLEN, IDS_LOG_LIST_BUFFERLEN, LVCFMT_LEFT);

		// Add Image List
		
		m_ImageList.Create(16, 16, ILC_COLOR16 | ILC_MASK, 0, 0);

		HICON hIcon=AfxGetApp()->LoadIcon(IDI_BLANK);
		m_ImageList.Add(hIcon);

		hIcon=AfxGetApp()->LoadIcon(IDI_COMMENT);
		m_ImageList.Add(hIcon);

		hIcon=AfxGetApp()->LoadIcon(IDI_START);
		m_ImageList.Add(hIcon);

		listLog.SetImageList(&m_ImageList, LVSIL_SMALL);

		app = AfxGetApp();

		if(app)
		{

			nWidth = app->GetProfileInt(IDS_WINDOWSIZE_PROFILE_NAME,
				IDS_LOGVIEW_SEQ_PROFILE_NAME,
				40);
			listLog.SetColumnWidth(LOG_LIST_COLUMN_SEQ, nWidth);

			nWidth = app->GetProfileInt(IDS_WINDOWSIZE_PROFILE_NAME,
				IDS_LOGVIEW_TYPE_PROFILE_NAME,
				45);
			listLog.SetColumnWidth(LOG_LIST_COLUMN_TYPE, nWidth);

			nWidth = app->GetProfileInt(IDS_WINDOWSIZE_PROFILE_NAME,
				IDS_LOGVIEW_TIME_PROFILE_NAME,
				70);
			listLog.SetColumnWidth(LOG_LIST_COLUMN_TS, nWidth);

			nWidth = app->GetProfileInt(IDS_WINDOWSIZE_PROFILE_NAME,
				IDS_LOGVIEW_REQ_PROFILE_NAME,
				160);
			listLog.SetColumnWidth(LOG_LIST_COLUMN_REQUEST, nWidth);

			nWidth = app->GetProfileInt(IDS_WINDOWSIZE_PROFILE_NAME,
				IDS_LOGVIEW_IO_PROFILE_NAME,
				40);
			listLog.SetColumnWidth(LOG_LIST_COLUMN_IO, nWidth);

			nWidth = app->GetProfileInt(IDS_WINDOWSIZE_PROFILE_NAME,
				IDS_LOGVIEW_EP_PROFILE_NAME,
				40);
			listLog.SetColumnWidth(LOG_LIST_COLUMN_ENDPOINT, nWidth);

			nWidth = app->GetProfileInt(IDS_WINDOWSIZE_PROFILE_NAME,
				IDS_LOGVIEW_DO_PROFILE_NAME,
				110);
			listLog.SetColumnWidth(LOG_LIST_COLUMN_DO, nWidth);

			nWidth = app->GetProfileInt(IDS_WINDOWSIZE_PROFILE_NAME,
				IDS_LOGVIEW_IRP_PROFILE_NAME,
				70);
			listLog.SetColumnWidth(LOG_LIST_COLUMN_IRP, nWidth);

			nWidth = app->GetProfileInt(IDS_WINDOWSIZE_PROFILE_NAME,
				IDS_LOGVIEW_STATUS_PROFILE_NAME,
				135);
			listLog.SetColumnWidth(LOG_LIST_COLUMN_STATUS, nWidth);

			nWidth = app->GetProfileInt(IDS_WINDOWSIZE_PROFILE_NAME,
				IDS_LOGVIEW_DATA_PROFILE_NAME,
				135);
			listLog.SetColumnWidth(LOG_LIST_COLUMN_DATA, nWidth);

			nWidth = app->GetProfileInt(IDS_WINDOWSIZE_PROFILE_NAME,
				IDS_LOGVIEW_DATALEN_PROFILE_NAME,
				75);
			listLog.SetColumnWidth(LOG_LIST_COLUMN_BUFFERLEN, nWidth);
		}

		m_bInitialUpdate = FALSE;

		CUSBTraceDoc* pDoc = GetDocument();

		pDoc->DelayedOpenLog();
	}
}

/////////////////////////////////////////////////////////////////////////////
// CUSBTraceView diagnostics

#ifdef _DEBUG
void CUSBTraceView::AssertValid() const
{
	CListView::AssertValid();
}

void CUSBTraceView::Dump(CDumpContext& dc) const
{
	CListView::Dump(dc);
}

CUSBTraceDoc* CUSBTraceView::GetDocument() // non-debug version is inline
{
	ASSERT(m_pDocument->IsKindOf(RUNTIME_CLASS(CUSBTraceDoc)));
	return (CUSBTraceDoc*)m_pDocument;
}
#endif //_DEBUG

/////////////////////////////////////////////////////////////////////////////
// CUSBTraceView message handlers

void CUSBTraceView::AdjustColumnWidth()
{
	int nColumnCount = GetColumnCount();
	
	CListCtrl& listLogData = GetListCtrl();

	listLogData.SetRedraw(FALSE);
	
	for (int i = 0; i < nColumnCount; i++)
	{
		listLogData.SetColumnWidth(i, LVSCW_AUTOSIZE);
		int nColumnWidth = listLogData.GetColumnWidth(i);

		listLogData.SetColumnWidth(i, LVSCW_AUTOSIZE_USEHEADER);
		int nHeaderWidth = listLogData.GetColumnWidth(i); 

		listLogData.SetColumnWidth(i, max(nColumnWidth, nHeaderWidth));
	}

	listLogData.SetRedraw(TRUE);
} 

int CUSBTraceView::GetColumnCount()
{
	CListCtrl& listLogData = GetListCtrl();

	CHeaderCtrl* pHeaderCtrl = listLogData.GetHeaderCtrl();
	
	return (pHeaderCtrl->GetItemCount());
}

void CUSBTraceView::OnDestroy() 
{
	CWinApp *app;
	CMainFrame *pMainFrame = (CMainFrame *)GetParent();
	CListCtrl& listLogData = GetListCtrl();

	// Free all log data comments
	
	list<PVOID>::iterator iter;
	for(iter=pMainFrame->listComment.begin();
		iter != pMainFrame->listComment.end(); iter++)
	{
		free(*iter);
	}
	pMainFrame->listComment.clear();


	CListView::OnDestroy();

	// Save log view column widths

	app = AfxGetApp();

	if(app)
	{
		app->WriteProfileInt(IDS_WINDOWSIZE_PROFILE_NAME, 
			IDS_LOGVIEW_SEQ_PROFILE_NAME,
			listLogData.GetColumnWidth(LOG_LIST_COLUMN_SEQ));

		app->WriteProfileInt(IDS_WINDOWSIZE_PROFILE_NAME, 
			IDS_LOGVIEW_TYPE_PROFILE_NAME,
			listLogData.GetColumnWidth(LOG_LIST_COLUMN_TYPE));

		app->WriteProfileInt(IDS_WINDOWSIZE_PROFILE_NAME, 
			IDS_LOGVIEW_TIME_PROFILE_NAME,
			listLogData.GetColumnWidth(LOG_LIST_COLUMN_TS));

		app->WriteProfileInt(IDS_WINDOWSIZE_PROFILE_NAME, 
			IDS_LOGVIEW_REQ_PROFILE_NAME,
			listLogData.GetColumnWidth(LOG_LIST_COLUMN_REQUEST));

		app->WriteProfileInt(IDS_WINDOWSIZE_PROFILE_NAME, 
			IDS_LOGVIEW_IO_PROFILE_NAME,
			listLogData.GetColumnWidth(LOG_LIST_COLUMN_IO));

		app->WriteProfileInt(IDS_WINDOWSIZE_PROFILE_NAME, 
			IDS_LOGVIEW_EP_PROFILE_NAME,
			listLogData.GetColumnWidth(LOG_LIST_COLUMN_ENDPOINT));

		app->WriteProfileInt(IDS_WINDOWSIZE_PROFILE_NAME, 
			IDS_LOGVIEW_DO_PROFILE_NAME,
			listLogData.GetColumnWidth(LOG_LIST_COLUMN_DO));

		app->WriteProfileInt(IDS_WINDOWSIZE_PROFILE_NAME, 
			IDS_LOGVIEW_IRP_PROFILE_NAME,
			listLogData.GetColumnWidth(LOG_LIST_COLUMN_IRP));

		app->WriteProfileInt(IDS_WINDOWSIZE_PROFILE_NAME, 
			IDS_LOGVIEW_STATUS_PROFILE_NAME,
			listLogData.GetColumnWidth(LOG_LIST_COLUMN_STATUS));

		app->WriteProfileInt(IDS_WINDOWSIZE_PROFILE_NAME, 
			IDS_LOGVIEW_DATA_PROFILE_NAME,
			listLogData.GetColumnWidth(LOG_LIST_COLUMN_DATA));

		app->WriteProfileInt(IDS_WINDOWSIZE_PROFILE_NAME, 
			IDS_LOGVIEW_DATALEN_PROFILE_NAME,
			listLogData.GetColumnWidth(LOG_LIST_COLUMN_BUFFERLEN));
	}
}

void CUSBTraceView::OnRButtonDown(UINT nFlags, CPoint point) 
{
	CMenu menu, *subMenu;
	BOOLEAN isSelected = FALSE, isLogDataPresent = FALSE;
	int index = 0;
	PLOG_DATA logData;	
	POSITION selPosition;
	CListCtrl& listLogData = GetListCtrl();
	CMainFrame *pMainFrame = (CMainFrame *)GetParent();

	CListView::OnRButtonDown(nFlags, point);

	// Get menu

	menu.LoadMenu(IDR_VIEW_MENU);
	subMenu = menu.GetSubMenu(0);

	selPosition = listLogData.GetFirstSelectedItemPosition();	

	if(selPosition)
	{
		isSelected = TRUE;

		// Get selected item

		index = listLogData.GetNextSelectedItem(selPosition);
		logData = pMainFrame->GetLogDataAtIndex(index);
		
		if(logData)
		{
			isLogDataPresent = TRUE;

			if(logData->pComment)
			{
				subMenu->DeleteMenu(ID__ADDCOMMENT, MF_BYCOMMAND);
			}
			else
			{
				subMenu->DeleteMenu(ID__REMOVECOMMENT, MF_BYCOMMAND);
				subMenu->DeleteMenu(ID_EDITCOMMENT, MF_BYCOMMAND);
			}			
		}
	}
	
	if(!isLogDataPresent)
	{
		subMenu->DeleteMenu(ID__BOOKMARK, MF_BYCOMMAND);		
		subMenu->DeleteMenu(1, MF_BYPOSITION); // Remove separator
		subMenu->DeleteMenu(ID__REMOVECOMMENT, MF_BYCOMMAND);
		subMenu->DeleteMenu(ID__ADDCOMMENT, MF_BYCOMMAND);
		subMenu->DeleteMenu(ID_EDITCOMMENT, MF_BYCOMMAND);
	}

	if(!isSelected)
	{
		subMenu->DeleteMenu(ID_SET_TIMEZERO, MF_BYCOMMAND);
		subMenu->DeleteMenu(1, MF_BYPOSITION); // Remove separator
	}

	// Display menu

	ClientToScreen(&point);

	if(AfxGetMainWnd()->IsKindOf(RUNTIME_CLASS(CFrameWndEx)))
	{
		CMFCPopupMenu *pMenuPopup = new CMFCPopupMenu;

		if(pMenuPopup->Create(this, point.x, point.y, (HMENU)subMenu->m_hMenu, FALSE, FALSE))
		{
			((CFrameWndEx *)AfxGetMainWnd())->OnShowPopupMenu(pMenuPopup);
			UpdateDialogControls(this, FALSE);
		}
	}
}

void CUSBTraceView::OnResizeColumns()
{
	AdjustColumnWidth();
}

void CUSBTraceView::OnExportDevInfo()
{
	CString strFileName;
	CInfoGen infoGen;
	HANDLE hFileExport;
	CFile *pFileExport = NULL;
	CString strInfoCode, strExt, strDisplayName;
	CTreeCtrl *pUSBTree = NULL;
	CUSBView *pUSBView = NULL;
	HTREEITEM usbTreeItem;
	PUSBDEVICEINFO usbDeviceInfo = NULL;
	BOOL retVal;
	CHAR displayName[MAX_PATH];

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
			FILE_FLAG_WRITE_THROUGH,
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

		// Get USBDEVICEINFO

		pUSBView = &((CMainFrame *)GetParent())->m_wndUSBView.m_wndDlg;

		switch(pUSBView->m_tabUSBView.GetCurSel())
		{
		case 0:
			pUSBTree = &pUSBView->m_treeUSBView;
			break;

		case 1:
			pUSBTree = &pUSBView->m_treeDriverView;
			break;
		}

		usbTreeItem = pUSBTree->GetSelectedItem();

		usbDeviceInfo = (PUSBDEVICEINFO)pUSBTree->GetItemData(usbTreeItem);

		if(NULL == usbDeviceInfo)
		{
			MessageBox("Failed to export device information !", 
				"USBTrace", 
				MB_OK | MB_ICONEXCLAMATION);
			break;
		}

		strDisplayName = pUSBTree->GetItemText(usbTreeItem);

		strcpy_s(displayName, sizeof(displayName), strDisplayName);

		// Set style (HTML/XML/TEXT)

		infoGen.m_nStyle = INFOGEN_STYLE_TEXT;

		strExt = strFileName.Mid(strFileName.ReverseFind('.'));
		strExt.MakeLower();

		if(strExt == ".html")
		{
			infoGen.m_nStyle = INFOGEN_STYLE_HTML;
		}
		else if(strExt == ".xml")
		{
			infoGen.m_nStyle = INFOGEN_STYLE_XML;

			strInfoCode = _T("<UTLOG>");
			pFileExport->Write(strInfoCode, strInfoCode.GetLength());
		}
		else if(strExt == ".txt")
		{
			infoGen.m_nStyle = INFOGEN_STYLE_TEXT;
		}

		// Generate strInfoCode

		if((usbDeviceInfo->devType == UsbDeviceObject) || \
		   (usbDeviceInfo->devType == UsbDriver))
		{
			retVal = infoGen.GetDriverTreeInfoCode(displayName,
				usbDeviceInfo, strInfoCode);
		}
		else
		{
			retVal = infoGen.GetUSBTreeInfoCode(displayName, 
				usbDeviceInfo, strInfoCode);

			//
			// Fill class specific details, if present
			//
			{
				CString strDeviceClass, strDevClassInfo;
				CDeviceClassManager deviceClassManager;
			
				if(deviceClassManager.GetDeviceClassDetails(infoGen.m_nStyle, 
					usbDeviceInfo, strDevClassInfo, strDeviceClass))
				{
					strInfoCode += strDevClassInfo;
				}
			}
		}

		if(retVal)
		{
			// Export to file
			pFileExport->Write(strInfoCode, strInfoCode.GetLength());
		}

		if(INFOGEN_STYLE_XML == infoGen.m_nStyle)
		{
			strInfoCode = _T("</UTLOG>");
			pFileExport->Write(strInfoCode, strInfoCode.GetLength());
		}
	}
	while(FALSE);

	// Close file

	if(pFileExport) 
	{
		pFileExport->Close();

		delete pFileExport;
	}
}

BOOL CUSBTraceView::PreTranslateMessage(MSG* pMsg) 
{
	m_tooltip.RelayEvent(pMsg); 
	
	return CListView::PreTranslateMessage(pMsg);
}

void CUSBTraceView::OnMouseMove(UINT nFlags, CPoint point) 
{
	CListCtrl& listLog = GetListCtrl();
	CMainFrame *pMainFrame = (CMainFrame *)GetParent();
	BOOL retVal = FALSE;
	CRect rect;
	int nItem;

	do
	{
		// Remove all previously installed tools

		m_tooltip.RemoveAllTools();

		// If tooltips are enabled

		if(FALSE == pMainFrame->m_bToolTips)
		{
			break;
		}

		// Get the current active item

		nItem = listLog.HitTest(point, &nFlags);
		
		// Install tooltip if item is valid

		if(nItem >= 0)
		{
			CString strInfoCode;

			// Get logData

			PLOG_DATA logData = pMainFrame->GetLogDataAtIndex(nItem);

			if(logData)
			{
				// Get html code displaying info

				retVal = m_infoGen.GetInfoCode(logData, strInfoCode);

				if(retVal)
				{
					// Add data buffer

					m_infoGen.AddBufferCode(logData, strInfoCode);					
				}

				if(logData->pComment != NULL)
				{					
					if(nFlags == LVHT_ONITEMICON)
					{	
						strInfoCode.Empty();					
					}
					else
					{
						strInfoCode += _T("\r\n<b><font color=\"#000090\" size=14><br>Comment</font><font color=\"#900090\">");
						strInfoCode += _T("<font color=\"#900000\"><br>-----------</font><font color=\"#900000\">\r\n\r\n");
					}

					AddCommentToToolTip((CString)logData->pComment, strInfoCode);
					retVal = TRUE;	
				}				
			}

			if(retVal)
			{
				// Install tooltip
				
				listLog.GetSubItemRect(nItem, 0, LVIR_BOUNDS, rect);

				m_tooltip.AddTool(&listLog, strInfoCode, rect);
			}
		}
	}
	while(FALSE);
	
	// TODO: Add your message handler code here and/or call default
	
	CListView::OnMouseMove(nFlags, point);
}

// All the handlers below update the GUI on log request
// selection change.

void CUSBTraceView::OnLButtonDown(UINT nFlags, CPoint point) 
{
	CListView::OnLButtonDown(nFlags, point);

	CMainFrame *pMainFrame = (CMainFrame *)GetParent();
	
	if(pMainFrame->m_bMonitorActive)
	{
		// Display Info

		pMainFrame->DisplayInfo();
	}
}

void CUSBTraceView::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags) 
{
	CListView::OnKeyDown(nChar, nRepCnt, nFlags);

	CMainFrame *pMainFrame = (CMainFrame *)GetParent();

	if(pMainFrame->m_bMonitorActive)
	{
		// Display Info

		pMainFrame->DisplayInfo();
	}
}

void CUSBTraceView::OnItemchanged(NMHDR* pNMHDR, LRESULT* pResult) 
{
	NM_LISTVIEW* pNMListView = (NM_LISTVIEW*)pNMHDR;

	CMainFrame *pMainFrame = (CMainFrame *)GetParent();

	if(!pMainFrame->m_bMonitorActive)
	{
		// Display Info

		pMainFrame->DisplayInfo();
	}

	*pResult = 0;
}

void CUSBTraceView::AddCommentToToolTip(CString strComment, CString & strInfoCode)
{
	strInfoCode += strComment;
	
	strInfoCode += _T("</font></b><font color=\"#000090\"></font><br><br>");
}