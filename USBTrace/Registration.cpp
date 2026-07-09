/***************************************************************************
*
* Copyright (C) 2004-2011 SysNucleus
*
* NAME:
*	
*	Registration.cpp
*
* DESCRIPTION:
*
*	Implementation of the CRegistration Class 
*
*	Provides registration and shareware protection functionality
*	
*
* HISTORY: 
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	Oct 02, 2004	-	1.0	-	Sreejith	-	Initial Version
*
*	July 14, 2007	-	2.0	-	Sreejith	-	Changed RegKey generation
*												by avoiding build number from
*												calculation
*
*	May 26, 2008	-	2.1.1-	Sreejith	-	Changed license key to 
*												license file, MD5 hash based
*												keying, strong password &
*												automatic license delivery
*
*	Aug 10, 2009	-	2.4	-	Sreejith	-	Validate product key from license file
*
****************************************************************************/

#include "stdafx.h"
#include "USBTrace.h"
#include "Registration.h"
#include "Wincrypt.h"
#include "log.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

extern BOOL bTrialVersion;

UCHAR g_strStrongPwdHash[MAX_PATH] = {0};

CHAR *g_strProductId[PRODUCT_ID_COUNT] = {"", "", "", ""};

/////////////////////////////////////////////////////////////////////////////
// CRegistration dialog


CRegistration::CRegistration(CWnd* pParent /*=NULL*/)
	: CDialog(CRegistration::IDD, pParent)
{
	//{{AFX_DATA_INIT(CRegistration)
	m_strDaysRemaining = _T("");
	//}}AFX_DATA_INIT
}


void CRegistration::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CRegistration)
	DDX_Control(pDX, IDC_EVAL_PROGRESS, m_progressEvalPeriod);
	DDX_Text(pDX, IDC_DAYSREM_STATIC, m_strDaysRemaining);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CRegistration, CDialog)
	//{{AFX_MSG_MAP(CRegistration)
	ON_BN_CLICKED(IDC_EVALUATE_BUTTON, OnEvaluateButton)
	ON_BN_CLICKED(IDC_REGISTER_BUTTON, OnRegisterButton)
	ON_BN_CLICKED(IDC_EXIT_BUTTON, OnExitButton)
	ON_BN_CLICKED(IDC_BUY_BUTTON, OnBuyButton)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CRegistration message handlers

BOOL CRegistration::OnInitDialog() 
{
	LONG daysRemaining;

	CDialog::OnInitDialog();

	m_progressEvalPeriod.SetRange32(0, REG_EVALUATION_PERIOD);

	daysRemaining = CalculateDaysRemaining();

	m_progressEvalPeriod.SetPos(daysRemaining);

	m_strDaysRemaining.Format("%d", daysRemaining);

	if(0 == daysRemaining)
	{
		GetDlgItem(IDC_EVALUATE_BUTTON)->EnableWindow(FALSE);
	}

	UpdateData(FALSE);

	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

void CRegistration::OnEvaluateButton() 
{
	OnOK();
}

void CRegistration::OnRegisterButton() 
{
	if(IDOK == m_dlgSerialNum.DoModal())
	{
		bTrialVersion = FALSE;
		OnOK();
	}
}

void CRegistration::OnExitButton() 
{
	OnCancel();
}

/*
DESCRIPTION:

	Generate hash code

ARGUMENTS:

  [IN] strData		-	Data to hash

  [OUT] strHashCode	-	Hash Code

  [OUT] phHashLen	-	Length of the returned hash code

RETURN:

  BOOL
*/
BOOL CRegistration::GenerateHashCode(char *strData, char **strHashCode,
									 DWORD *pHashLen)
{
	return TRUE;
}

/*
DESCRIPTION:

	Validate purchase date / release date

ARGUMENTS:

  [IN] strDate - Purchase date string ("dd/mm/yy")

RETURN:

  BOOL
*/
BOOL CRegistration::ValidateDate(PCHAR strDate)
{
	return TRUE;
}


/*
DESCRIPTION:

	Validate the license file

ARGUMENTS:

  [IN] strLicenseFile	-	License file name

  [OUT] strRegName		-	Points to registration name on
							successful validation
RETURN:

  BOOL
*/
BOOL CRegistration::ValidateLicenseFile(CString strLicenseFile, PCHAR strRegName)
{
	return TRUE;
}

/*
DESCRIPTION:

  Check whether this version is registered

ARGUMENTS:

  None

RETURN:

  BOOL
*/
BOOL CRegistration::CheckIfRegistered(VOID)
{
	return TRUE;
}

/*
DESCRIPTION:

  Calculate the number of days remaining for the 
  evaluation version to expire

ARGUMENTS:

  None

RETURN:

  LONG - Number of days remaining
*/
LONG CRegistration::CalculateDaysRemaining(VOID)
{
	return REG_EVALUATION_PERIOD;
}

void CRegistration::OnBuyButton()
{
}
