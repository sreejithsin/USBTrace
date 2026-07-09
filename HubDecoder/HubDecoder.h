// HubDecoder.h : main header file for the HUBDECODER DLL
//

#if !defined(AFX_HUBDECODER_H__965DDC86_A790_4DA3_98C9_0D8876BEAC05__INCLUDED_)
#define AFX_HUBDECODER_H__965DDC86_A790_4DA3_98C9_0D8876BEAC05__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#ifndef __AFXWIN_H__
	#error include 'stdafx.h' before including this file for PCH
#endif

#include "resource.h"		// main symbols

/////////////////////////////////////////////////////////////////////////////
// CHubDecoderApp
// See HubDecoder.cpp for the implementation of this class
//

class CHubDecoderApp : public CWinApp
{
public:
	CHubDecoderApp();

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CHubDecoderApp)
	//}}AFX_VIRTUAL

	//{{AFX_MSG(CHubDecoderApp)
		// NOTE - the ClassWizard will add and remove member functions here.
		//    DO NOT EDIT what you see in these blocks of generated code !
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};


/////////////////////////////////////////////////////////////////////////////

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_HUBDECODER_H__965DDC86_A790_4DA3_98C9_0D8876BEAC05__INCLUDED_)
