/***************************************************************************
*
* Copyright (C) 2004-2008 SysNucleus
*
* NAME:
*	
*	FilterDialog.cpp
*
* DESCRIPTION:
*
*	Implementation of the CFilterDialog Class 
*
*	Provides Filtering functionality for USBTrace
*	
*
* HISTORY: 
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	Oct 02, 2004	-	1.0	-	Sreejith	-	Initial Version
*
*	Dec 28, 2007	-	2.0.2-	Sreejith	-	Added Filter for status,
*												direction & data 
*
*	Aug 27, 2008	-	2.1.4-	Sreejith	-	Added endpoint based filtering
*
****************************************************************************/

#include "stdafx.h"
#include "USBTrace.h"
#include "FilterDialog.h"
#include "MainFrm.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CFilterDialog dialog


CFilterDialog::CFilterDialog(CWnd* pParent /*=NULL*/)
	: CDialog(CFilterDialog::IDD, pParent)
{
	//{{AFX_DATA_INIT(CFilterDialog)
	m_bFilter = FALSE;
	//}}AFX_DATA_INIT

	// Create an instance of the SFHelper class
	
	m_pSFHelper = new CSFHelper(&m_treeRequest, &m_cbStatus,
		&m_cbDirection, &m_cbData);
}

CFilterDialog::~CFilterDialog()
{
	// Delete the instance of SFHelper class

	delete m_pSFHelper;
}

void CFilterDialog::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CFilterDialog)
	DDX_Control(pDX, IDC_DATA_COMBO, m_cbData);
	DDX_Control(pDX, IDC_DIR_COMBO, m_cbDirection);
	DDX_Control(pDX, IDC_STATUS_COMBO, m_cbStatus);
	DDX_Control(pDX, IDC_REQUST_TREE, m_treeRequest);
	DDX_Check(pDX, IDC_FILTER_CHECK, m_bFilter);
	DDX_Text(pDX, IDC_ENDPOINT_EDIT, m_strEndpointList);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CFilterDialog, CDialog)
	//{{AFX_MSG_MAP(CFilterDialog)
	ON_BN_CLICKED(IDC_APPLY_BUTTON, OnApplyButton)
	ON_BN_CLICKED(IDC_FILTER_CHECK, OnFilterCheck)
	ON_BN_CLICKED(IDC_APPLY_BUFFER_BUTTON, OnApplyBufferButton)
	ON_NOTIFY(NM_CLICK, IDC_REQUST_TREE, OnClickRequstTree)
	ON_NOTIFY(TVN_KEYDOWN, IDC_REQUST_TREE, OnKeydownRequstTree)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CFilterDialog message handlers

BOOL CFilterDialog::OnInitDialog() 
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

	// Load previously saved configuration

	m_pSFHelper->LoadConfigFromRegistry(IDS_FILTER_PROFILE_NAME);

	// Load 'ApplyFilter' option from the registry

	m_bFilter = AfxGetApp()->GetProfileInt(IDS_FILTER_PROFILE_NAME,
		IDS_APPLYFILTER_PROFILE_NAME,
		0);

	m_pSFHelper->m_bApplyFilter = m_bFilter;

	// Init combos

	m_cbData.SetCurSel(DATA_ALL);
	m_cbDirection.SetCurSel(DIR_ALL);
	m_cbStatus.SetCurSel(STATUS_ALL);

	UpdateData(FALSE);

	// Populate the request tree

	m_pSFHelper->PopulateRequestTree();

	// Update UI

	m_pSFHelper->RefreshAllLists(FALSE);

	// Enable/Disable tree

	OnFilterCheck();
	
	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

void CFilterDialog::OnClickRequstTree(NMHDR* pNMHDR, LRESULT* pResult) 
{
	m_pSFHelper->SetCheckStatus(&m_treeRequest, FALSE);
	
	*pResult = 0;
}

void CFilterDialog::OnKeydownRequstTree(NMHDR* pNMHDR, LRESULT* pResult) 
{
	TV_KEYDOWN* pTVKeyDown = (TV_KEYDOWN*)pNMHDR;
	
	if(VK_SPACE == pTVKeyDown->wVKey)
	{
		m_pSFHelper->SetCheckStatus(&m_treeRequest, TRUE);
	}

	*pResult = 0;
}

void CFilterDialog::OnApplyButton() 
{
	ApplyFilter();

	ShowWindow(SW_HIDE);
}

void CFilterDialog::ApplyFilter()
{
	CMainFrame *pMainFrame = NULL;

	pMainFrame = (CMainFrame *)(::AfxGetMainWnd());

	UpdateData(TRUE);

	m_pSFHelper->m_bApplyFilter = m_bFilter;

	if(m_bFilter)
	{
		m_pSFHelper->RefreshSFSettings(
			m_cbData.GetCurSel(),
			m_cbDirection.GetCurSel(),
			m_cbStatus.GetCurSel());

		if(!m_pSFHelper->SetEndpointData(m_strEndpointList.GetBuffer(MAX_PATH)))
		{
			MessageBox("Invalid endpoint data", "USBTrace", MB_ICONEXCLAMATION);
		}

		// Save filter configuration to registry

		m_pSFHelper->SaveConfigToRegistry(IDS_FILTER_PROFILE_NAME);

		// Update status indicator

		pMainFrame->m_wndStatusBar.SetPaneText(5, "Filter : [ON]");
	}
	else
	{
		// Update status indicator

		pMainFrame->m_wndStatusBar.SetPaneText(5, "Filter : [OFF]");
	}

	// Save 'ApplyFilter' option to registry

	AfxGetApp()->WriteProfileInt(IDS_FILTER_PROFILE_NAME, 
		IDS_APPLYFILTER_PROFILE_NAME,
		m_bFilter);
}

void CFilterDialog::OnFilterCheck() 
{
	UpdateData(TRUE);

	m_treeRequest.EnableWindow(m_bFilter);

	GetDlgItem(IDC_APPLY_BUFFER_BUTTON)->EnableWindow(m_bFilter);
	GetDlgItem(IDC_DATA_COMBO)->EnableWindow(m_bFilter);
	GetDlgItem(IDC_DIR_COMBO)->EnableWindow(m_bFilter);
	GetDlgItem(IDC_STATUS_COMBO)->EnableWindow(m_bFilter);
	GetDlgItem(IDC_ENDPOINT_EDIT)->EnableWindow(m_bFilter);
}

void CFilterDialog::OnApplyBufferButton() 
{
	CMainFrame *pMainFrame = NULL;

	pMainFrame = (CMainFrame *)::AfxGetMainWnd();

	BeginWaitCursor();

	// Update Filter List
	
	ApplyFilter();

	// Apply Filter to current Buffer

	pMainFrame->ApplyFilterToBuffer();

	EndWaitCursor();
}
