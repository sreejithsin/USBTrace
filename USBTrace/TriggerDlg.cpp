/***************************************************************************
*
* Copyright (C) 2004-2006 SysNucleus
*
* NAME:
*	
*	TriggerDlg.cpp
*
* DESCRIPTION:
*
*	Implementation of the CTriggerDlg Class 
*
*	Provides Triggering functionality for USBTrace
*	
*
* HISTORY: 
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	Feb 11, 2006	-	1.3	-	Sreejith	-	Initial Version
*
****************************************************************************/

#include "stdafx.h"
#include "USBTrace.h"
#include "TriggerDlg.h"
#include "MainFrm.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CTriggerDlg dialog


CTriggerDlg::CTriggerDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CTriggerDlg::IDD, pParent)
{
	//{{AFX_DATA_INIT(CTriggerDlg)
	m_bTriggerEnabled = FALSE;
	//}}AFX_DATA_INIT

	// Create an instance of the SFHelper class
	
	m_pSFHelper = new CSFHelper(&m_treeRequest, &m_cbStatus,
		&m_cbDirection, &m_cbData);
}

CTriggerDlg::~CTriggerDlg()
{
	// Delete the instance of SFHelper class

	delete m_pSFHelper;
}

void CTriggerDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CTriggerDlg)
	DDX_Control(pDX, IDC_STATUS_COMBO, m_cbStatus);
	DDX_Control(pDX, IDC_DIR_COMBO, m_cbDirection);
	DDX_Control(pDX, IDC_DATA_COMBO, m_cbData);
	DDX_Control(pDX, IDC_REQUST_TREE, m_treeRequest);
	DDX_Check(pDX, IDC_TRIGGER_CHECK, m_bTriggerEnabled);
	//}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(CTriggerDlg, CDialog)
	//{{AFX_MSG_MAP(CTriggerDlg)
	ON_BN_CLICKED(IDC_APPLY_BUTTON, OnApplyButton)
	ON_NOTIFY(NM_CLICK, IDC_REQUST_TREE, OnClickRequstTree)
	ON_NOTIFY(TVN_KEYDOWN, IDC_REQUST_TREE, OnKeydownRequstTree)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CTriggerDlg message handlers

BOOL CTriggerDlg::OnInitDialog() 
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
	
	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

void CTriggerDlg::OnClickRequstTree(NMHDR* pNMHDR, LRESULT* pResult) 
{
	m_pSFHelper->SetCheckStatus(&m_treeRequest, FALSE);
	
	*pResult = 0;
}

void CTriggerDlg::OnKeydownRequstTree(NMHDR* pNMHDR, LRESULT* pResult) 
{
	TV_KEYDOWN* pTVKeyDown = (TV_KEYDOWN*)pNMHDR;
	
	if(VK_SPACE == pTVKeyDown->wVKey)
	{
		m_pSFHelper->SetCheckStatus(&m_treeRequest, TRUE);
	}

	*pResult = 0;
}

void CTriggerDlg::OnApplyButton() 
{
	CMainFrame *pMainFrame = (CMainFrame *)(::AfxGetMainWnd());

	UpdateData(TRUE);

	m_pSFHelper->m_bApplyTrigger = m_bTriggerEnabled;

	if(m_bTriggerEnabled)
	{
		m_pSFHelper->RefreshSFSettings(
			m_cbData.GetCurSel(),
			m_cbDirection.GetCurSel(),
			m_cbStatus.GetCurSel());

		// Update status indicator

		pMainFrame->m_wndStatusBar.SetPaneText(4, "Trigger : [ON]");
	}
	else
	{
		// Update status indicator

		pMainFrame->m_wndStatusBar.SetPaneText(4, "Trigger : [OFF]");
	}

	ShowWindow(SW_HIDE);
}
