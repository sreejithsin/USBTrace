// SerialNumDlg.cpp : implementation file
//

#include "stdafx.h"
#include "USBTrace.h"
#include "SerialNumDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CSerialNumDlg dialog


CSerialNumDlg::CSerialNumDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CSerialNumDlg::IDD, pParent)
{
	//{{AFX_DATA_INIT(CSerialNumDlg)
	//}}AFX_DATA_INIT
}


void CSerialNumDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CSerialNumDlg)
	DDX_Text(pDX, IDC_LICENSE_FILE_EDIT, m_strLicenseFile);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CSerialNumDlg, CDialog)
	//{{AFX_MSG_MAP(CSerialNumDlg)
	ON_BN_CLICKED(ID_REGISTER_BUTTON, OnRegisterButton)
	ON_BN_CLICKED(ID_BROWSE_BUTTON, OnBrowseButton)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CSerialNumDlg message handlers

void CSerialNumDlg::OnBrowseButton()
{
	CFileDialog fileOpenDlg(TRUE, ".dat", NULL, 
		0, 
		"License File(*.dat)|*.dat||");

	if(IDOK == fileOpenDlg.DoModal())
	{
		m_strLicenseFile = fileOpenDlg.GetPathName();
		UpdateData(FALSE);
	}
}

void CSerialNumDlg::OnRegisterButton()
{
	OnOK();
}
