#if !defined(AFX_REGISTRATION_H__BB175762_0062_4D27_8170_6D65340F5649__INCLUDED_)
#define AFX_REGISTRATION_H__BB175762_0062_4D27_8170_6D65340F5649__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// Registration.h : header file
//

#include "SerialNumDlg.h"

#define REG_EVALUATION_PERIOD			15 // Days

#define REASONABLE_LICENSE_FILE_SIZE	(256 * 1024) // 256KB

#define PRODUCT_ID_COUNT				4

#define IDS_REGINFO_PROFILE_NAME _T("RegInfo")
#define IDS_UNAME_PROFILE_NAME _T("UserName")

#define IDS_UTINFO_FILENAME		"utinfo.dat"
#define IDS_UTLICENSE_FILENAME	"utlicense.dat"
#define IDS_LICENSE_SIG			"snlicdat"

//-------------------------------------------
// ** Modify this during every new release **
//-------------------------------------------
#define BUILD_DATE_DAY		9
#define BUILD_DATE_MONTH	10
#define BUILD_DATE_YEAR		2014

/////////////////////////////////////////////////////////////////////////////
// CRegistration dialog

class CRegistration : public CDialog
{
// Construction
public:
	CRegistration(CWnd* pParent = NULL);   // standard constructor

// Dialog Data
	//{{AFX_DATA(CRegistration)
	enum { IDD = IDD_REG_DIALOG };
	CProgressCtrl	m_progressEvalPeriod;
	CString	m_strDaysRemaining;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CRegistration)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CRegistration)
	virtual BOOL OnInitDialog();
	afx_msg void OnEvaluateButton();
	afx_msg void OnRegisterButton();
	afx_msg void OnExitButton();
	afx_msg void OnBuyButton();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()

// Attributes
private:
	CSerialNumDlg m_dlgSerialNum;

// Operations
public:
	BOOL CheckIfRegistered(VOID);

	BOOL ValidateLicenseFile(CString strLicenseFile, PCHAR strRegName = NULL);

	BOOL ValidateDate(PCHAR strDate);

// Operations
private:
	BOOL GenerateHashCode(char *strData, char **strHashCode, DWORD *pHashLen);

	LONG CalculateDaysRemaining(VOID);
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_REGISTRATION_H__BB175762_0062_4D27_8170_6D65340F5649__INCLUDED_)
