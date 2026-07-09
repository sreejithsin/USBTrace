// VendorDecoder.h : main header file for the VENDORDECODER DLL
//

#if !defined(AFX_VENDORDECODER_H__F0E50FB5_18F0_460C_B8E8_7FCC32023EF9__INCLUDED_)
#define AFX_VENDORDECODER_H__F0E50FB5_18F0_460C_B8E8_7FCC32023EF9__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#ifndef __AFXWIN_H__
	#error include 'stdafx.h' before including this file for PCH
#endif

#include "resource.h"		// main symbols

/////////////////////////////////////////////////////////////////////////////
// CVendorDecoderApp
// See VendorDecoder.cpp for the implementation of this class
//

class CVendorDecoderApp : public CWinApp
{
public:
	CVendorDecoderApp();

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CVendorDecoderApp)
	//}}AFX_VIRTUAL

	//{{AFX_MSG(CVendorDecoderApp)
		// NOTE - the ClassWizard will add and remove member functions here.
		//    DO NOT EDIT what you see in these blocks of generated code !
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};


/////////////////////////////////////////////////////////////////////////////

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_VENDORDECODER_H__F0E50FB5_18F0_460C_B8E8_7FCC32023EF9__INCLUDED_)
