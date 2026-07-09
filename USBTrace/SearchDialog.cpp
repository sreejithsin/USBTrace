/***************************************************************************
*
* Copyright (C) 2004-2008 SysNucleus
*
* NAME:
*	
*	SearchDialog.cpp
*
* DESCRIPTION:
*
*	Implementation of the CSearchDialog Class 
*
*	Provides Search functionality for USBTrace
*	
*
* HISTORY: 
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	Oct 02, 2004	-	1.0	-	Sreejith	-	Initial Version
*
*	July 29, 2007	-	2.0	-	Sreejith	-	Minor fix in Search function
*
*	Dec 28, 2007	-	2.0.2-	Sreejith	-	1.Added Search for status,
*												  direction & data 
*												2.Fixed infinite loop problem
*
*	May 27, 2008	-	2.1.1-	Sreejith	-	Added Ascii/Unicode String Search 
*
****************************************************************************/

#include "stdafx.h"
#include "USBTrace.h"
#include "SearchDialog.h"

#include "MainFrm.h"
#include "USBTraceDoc.h"
#include "USBTraceView.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CSearchDialog dialog


CSearchDialog::CSearchDialog(CWnd* pParent /*=NULL*/)
	: CDialog(CSearchDialog::IDD, pParent)
{
	//{{AFX_DATA_INIT(CSearchDialog)
	m_bWrapCheck = FALSE;
	m_strBufferSearch = _T("");
	m_strBufferStringSearch = _T("");
	m_nSearchType = SearchTypeAscii;
	//}}AFX_DATA_INIT

	// SearchList should be refreshed

	m_bRefreshSearchList = TRUE;

	// Create an instance of the SFHelper class
	
	m_pSFHelper = new CSFHelper(&m_treeRequest, &m_cbStatus,
		&m_cbDirection, &m_cbData);
}

CSearchDialog::~CSearchDialog()
{
	// Delete the instance of SFHelper class

	delete m_pSFHelper;
}

void CSearchDialog::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CSearchDialog)
	DDX_Control(pDX, IDC_STATUS_COMBO, m_cbStatus);
	DDX_Control(pDX, IDC_DIR_COMBO, m_cbDirection);
	DDX_Control(pDX, IDC_DATA_COMBO, m_cbData);
	DDX_Control(pDX, IDC_SEARCH_EDIT, m_editSearchBuffer);
	DDX_Control(pDX, IDC_REQUST_TREE, m_treeRequest);
	DDX_Check(pDX, IDC_WRAP_CHECK, m_bWrapCheck);
	DDX_Text(pDX, IDC_SEARCH_EDIT, m_strBufferSearch);
	DDX_Text(pDX, IDC_SEARCH_ASCII_EDIT, m_strBufferStringSearch);
	DDX_Radio(pDX, IDC_ASCII_RADIO, m_nSearchType);
	//}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(CSearchDialog, CDialog)
	//{{AFX_MSG_MAP(CSearchDialog)
	ON_NOTIFY(NM_SETFOCUS, IDC_REQUST_TREE, OnSetfocusRequestTree)
	ON_BN_CLICKED(IDC_NEXT_BUTTON, OnNextButton)
	ON_BN_CLICKED(IDC_PREV_BUTTON, OnPrevButton)
	ON_NOTIFY(NM_CLICK, IDC_REQUST_TREE, OnClickRequstTree)
	ON_NOTIFY(TVN_KEYDOWN, IDC_REQUST_TREE, OnKeydownRequstTree)
	ON_CBN_SETFOCUS(IDC_DIR_COMBO, OnSetfocusDirCombo)
	ON_WM_LBUTTONDOWN()
	ON_CBN_SETFOCUS(IDC_DATA_COMBO, OnSetfocusDataCombo)
	ON_CBN_SETFOCUS(IDC_STATUS_COMBO, OnSetfocusStatusCombo)
	ON_BN_CLICKED(IDC_ASCII_RADIO, OnSearchTypeString)
	ON_BN_CLICKED(IDC_UNICODE_RADIO, OnSearchTypeString)
	ON_BN_CLICKED(IDC_HEX_RADIO, OnSearchTypeHex)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CSearchDialog message handlers

BOOL CSearchDialog::OnInitDialog() 
{
	CDialog::OnInitDialog();

	//
	// To ensure that the check boxes are
	// correclty checked when the tree is displayed
	//
	// Remove TVS_CHECKBOXES style and explicitly set it
	//

	m_treeRequest.ModifyStyle(TVS_CHECKBOXES, 0);
	m_treeRequest.ModifyStyle(0, TVS_CHECKBOXES);

	// Init combos

	m_cbData.SetCurSel(DATA_ALL);
	m_cbDirection.SetCurSel(DIR_ALL);
	m_cbStatus.SetCurSel(STATUS_ALL);

	// Populate the request tree

	m_pSFHelper->PopulateRequestTree();

	m_lastLogMatchIndex = 0;
	m_lastLogBufferMatchIndex = 0;

	GetDlgItem(IDC_SEARCH_EDIT)->ShowWindow(FALSE);
	
	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

void CSearchDialog::OnOK()
{
	return;
}

void CSearchDialog::OnClickRequstTree(NMHDR* pNMHDR, LRESULT* pResult) 
{
	m_pSFHelper->SetCheckStatus(&m_treeRequest, FALSE);

	*pResult = 0;
}

void CSearchDialog::OnKeydownRequstTree(NMHDR* pNMHDR, LRESULT* pResult) 
{
	TV_KEYDOWN* pTVKeyDown = (TV_KEYDOWN*)pNMHDR;

	if(VK_SPACE == pTVKeyDown->wVKey)
	{
		m_pSFHelper->SetCheckStatus(&m_treeRequest, TRUE);
	}

	*pResult = 0;
}

void CSearchDialog::OnSetfocusDirCombo() 
{
	m_bRefreshSearchList = TRUE;
}

void CSearchDialog::OnSetfocusDataCombo() 
{
	m_bRefreshSearchList = TRUE;
}

void CSearchDialog::OnSetfocusStatusCombo() 
{
	m_bRefreshSearchList = TRUE;
}

void CSearchDialog::OnSetfocusRequestTree(NMHDR* pNMHDR, LRESULT* pResult) 
{
	// Search list needs to be refreshed

	m_bRefreshSearchList = TRUE;

	*pResult = 0;
}

void CSearchDialog::OnNextButton() 
{
	UpdateData(TRUE);

	// Check if search lists needs to 
	// be refreshed

	if(m_bRefreshSearchList)
	{
		m_pSFHelper->RefreshSFSettings(
			m_cbData.GetCurSel(),
			m_cbDirection.GetCurSel(),
			m_cbStatus.GetCurSel());

		m_bRefreshSearchList = FALSE;
	}

	BeginWaitCursor();
	{
		Search(m_bWrapCheck, +1);
	}
	EndWaitCursor();
}

void CSearchDialog::OnPrevButton() 
{
	UpdateData(TRUE);

	// Check if search lists needs to
	// be refreshed

	if(m_bRefreshSearchList)
	{
		m_pSFHelper->RefreshSFSettings(
			m_cbData.GetCurSel(),
			m_cbDirection.GetCurSel(),
			m_cbStatus.GetCurSel());

		m_bRefreshSearchList = FALSE;
	}

	BeginWaitCursor();
	{
		Search(m_bWrapCheck, -1);
	}
	EndWaitCursor();
}

void CSearchDialog::OnSearchTypeString()
{
	GetDlgItem(IDC_SEARCH_EDIT)->ShowWindow(FALSE);
	GetDlgItem(IDC_SEARCH_ASCII_EDIT)->ShowWindow(TRUE);
}

void CSearchDialog::OnSearchTypeHex()
{
	GetDlgItem(IDC_SEARCH_EDIT)->ShowWindow(TRUE);
	GetDlgItem(IDC_SEARCH_ASCII_EDIT)->ShowWindow(FALSE);
}

/*
DESCRIPTION:

  Search log entries. Highlights the match

ARGUMENTS:

  [IN] bWrapSearch	- Whether search is to be wrapped

  [IN] searchDir	- Search direction (+1 or -1)

RETURN:

  VOID
*/
void CSearchDialog::Search(BOOL bWrapSearch, int searchDir)
{
	CMainFrame *pMainFrame = NULL;
	CUSBTraceView *pUSBTraceView = NULL;
	PLOG_DATA logData = NULL;
	
	int startIndex = 0, index = 0;
	int maxIndex = 0;
	POSITION pos;
	BOOL bSearchFailed = FALSE;
	BOOL bBufferSearchPassed = FALSE;
	ULONG matchIndex = 0;

	CHexEditBase *pHexEdit = NULL;

	do
	{
		// Update Search Info (Initialize search keyword array)

		UpdateSearchInfo();

		// Get logging list control

		pMainFrame = (CMainFrame *)::AfxGetMainWnd();

		pUSBTraceView = (CUSBTraceView *)(pMainFrame->GetActiveView());

		CListCtrl& listLog = pUSBTraceView->GetListCtrl();

		// Get HexEditControl

		pHexEdit = (CHexEditBase *)&pMainFrame->m_wndBuffer.m_wndDlg.m_hexBuffer;		

		// Get selected position

		pos = listLog.GetFirstSelectedItemPosition();

		if(NULL != pos)
		{
			// Get first selected position index

			startIndex = listLog.GetNextSelectedItem(pos);
		}

		// Index of the first item to be searched

		index = startIndex;

		if(0 == m_searchKeyLen)
		{
			index += searchDir;
		}

		// Max Index

		maxIndex = listLog.GetItemCount();

		if(maxIndex)
		{
			// Index is zero based
			maxIndex--;
		}
		else
		{
			// No entries in the log
			MessageBox("No items to search", 
				"Search Failed", MB_ICONINFORMATION);
			break;
		}

		// Search

		while(TRUE)
		{
			// Get LOG_DATA

			logData = pMainFrame->GetLogDataAtIndex(index);

			// logData will be NULL only for Start Of Log (SOL)
			// entry.

			if(logData)
			{
				// First check match for selected request types

				if(m_pSFHelper->CheckForMatch(logData))
				{
					bBufferSearchPassed = TRUE;

					// Search buffer if key is provided

					if(m_searchKeyLen)
					{
						// If focus is not on last matched index
						// clear the last buffer hit index 

						if(index != m_lastLogMatchIndex)
						{
							// Code modified on Dec 27, 2007 (V2.0.1, Build 37)
							// to fix the infinite loop (hang) when search prev
							// with wrap was executed

							m_lastLogBufferMatchIndex = 0;

							if((-1 == searchDir) && logData->bufferLen)
							{
								m_lastLogBufferMatchIndex = logData->bufferLen - 1;
							}
						}
						else
						{
							m_lastLogBufferMatchIndex += searchDir;
						}

						bBufferSearchPassed = SearchBuffer(logData, 
							m_lastLogBufferMatchIndex, 
							searchDir,
							&matchIndex);
					}

					if(bBufferSearchPassed)
					{
						// Highlight the match

						listLog.SetItemState(index, LVIS_SELECTED, LVIS_SELECTED);
						listLog.EnsureVisible(index, FALSE);

						if(m_searchKeyLen && pHexEdit)
						{
							// Highlight

							pHexEdit->SetHighlighted(matchIndex, 
								(matchIndex+m_searchKeyLen-1));

							// Regain focus from list view

							SetFocus();

							// Save current buffer search hit location

							m_lastLogBufferMatchIndex = matchIndex;
						}

						// Save current search hit location

						m_lastLogMatchIndex = index;
						break;
					}
				}
			}
	
			// Incrementing index & checking boundary
			// was moved down in V2.0, 29 July, 2007 
			// to fix the infinite loop while wrapping 
			// search from the first row

			// Continue with the next log entry
			index += searchDir;

			// Check boundary conditions
			{
				// Search hit bottom case
				if(index < 0)
				{
					if(bWrapSearch)
					{
						index = maxIndex;
					}
					else
					{
						bSearchFailed = TRUE;
					}
				}

				// Search hit top case
				if(index > maxIndex)
				{
					if(bWrapSearch)
					{
						index = 0;
					}
					else
					{
						bSearchFailed = TRUE;
					}
				}
			}

			// Code modified on Dec 27, 2007 (V2.0.1, Build 37)
			// to fix the infinite loop (hang) when search prev
			// with wrap was executed

			// Check if search wrapped to starting position case

			if(!bSearchFailed && (index == startIndex))
			{
				bSearchFailed = TRUE;
			}

			// Break out if search failed

			if(bSearchFailed)
			{
				MessageBox("Failed to find matching entry", 
					"Search Failed", MB_ICONINFORMATION);

				break;
			}
		}
	}
	while(FALSE);
}

/*
DESCRIPTION:

  Updates search info

ARGUMENTS:

  None

RETURN:

  void
*/
void CSearchDialog::UpdateSearchInfo()
{
	CHAR strSearch[MAX_PATH];
	WCHAR wstrSearch[MAX_PATH];
	size_t len = 0;

	do
	{
		UpdateData(TRUE);

		m_searchKeyLen = 0;

		if(SearchTypeHex == m_nSearchType)
		{
			strcpy_s(strSearch, sizeof(strSearch), m_strBufferSearch);

			len = strlen(strSearch);

			if(0 == len)
			{
				break;
			}

			for(UINT i = 0; i < len; i += 3)
			{
				sscanf_s((strSearch + i), "%x", &m_aSearchKey[m_searchKeyLen]);

				m_searchKeyLen++;
			}
		}
		else if(SearchTypeAscii == m_nSearchType)
		{
			strcpy_s((char *)m_aSearchKey, sizeof(m_aSearchKey), m_strBufferStringSearch);
			m_searchKeyLen = (ULONG)strlen((char *)m_aSearchKey);
		}
		else // SearchTypeUnicode
		{
			// Convert the search string to unicode

			len = MultiByteToWideChar(CP_ACP, 0, m_strBufferStringSearch, 
				-1, (LPWSTR)wstrSearch, _MAX_PATH);

			if(len)
			{
				// Find SearchKeyLength in bytes
				// (len - 1) => remove null character
				
				m_searchKeyLen = (ULONG)((len - 1) * sizeof(WCHAR)); 

				// Fill search key array

				memcpy(m_aSearchKey, wstrSearch, m_searchKeyLen);
			}
		}
	}
	while(FALSE);
}

/*
DESCRIPTION:

  Searches the buffer of LOG_DATA for the search key

ARGUMENTS:

  [IN] logData		- Points to LOG_DATA.

  [IN] matchIndex	- Last matched index in buffer.					  

  [IN] searchDir	- Search direction (+1 or -1)

  [OUT] matchIndex	- Points to the matched index in the buffer.
					  (Valid only if function returns TRUE)

RETURN:

  BOOL
*/
BOOL CSearchDialog::SearchBuffer(PLOG_DATA logData,
								 ULONG lastMatchIndex,
								 int searchDir,
								 PULONG matchIndex)
{
	BOOL retVal = FALSE;
	PVOID bufferPtr = NULL;
	USHORT urbSize = 0;
	ULONG i;
	UINT j;

	do
	{
		if(NULL == logData)
		{
			TRACE("[SearchBuffer]logData is NULL");
			break;
		}
		
		if(logData->urbPresent)
		{
			urbSize = logData->urbHeader.Length;
		}
		else
		{
			urbSize = sizeof(struct _URB_HEADER);
		}

		// SEARCH

		if(logData->bufferLen && logData->displayBuffer)
		{
			bufferPtr = (PVOID)((PUCHAR)&(logData->urbHeader) + urbSize);

			for(i = lastMatchIndex; i < logData->bufferLen; i += searchDir)
			{
				for(j = 0; j < m_searchKeyLen; j++)
				{
					// Out of bounds
					if((i+j) >= logData->bufferLen)
					{
						break;
					}

					// Mismatch
					if(m_aSearchKey[j] != *((PBYTE)bufferPtr + i + j))
					{
						break;
					}
				}

				if(j == m_searchKeyLen)
				{
					// PASS

					*matchIndex = i;
					
					retVal = TRUE;

					break;
				}
			}
		}
	}
	while(FALSE);

	return retVal;
}
