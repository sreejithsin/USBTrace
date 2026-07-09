// MSDDecoder.h : main header file for the MSDDECODER DLL
//

#if !defined(AFX_MSDDECODER_H__6FE201CD_8073_4A29_B0BC_BFB5807A8567__INCLUDED_)
#define AFX_MSDDECODER_H__6FE201CD_8073_4A29_B0BC_BFB5807A8567__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#ifndef __AFXWIN_H__
	#error include 'stdafx.h' before including this file for PCH
#endif

#include "resource.h"		// main symbols

/////////////////////////////////////////////////////////////////////////////
// CMSDDecoderApp
// See MSDDecoder.cpp for the implementation of this class
//

class CMSDDecoderApp : public CWinApp
{
public:
	CMSDDecoderApp();

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CMSDDecoderApp)
	//}}AFX_VIRTUAL

	//{{AFX_MSG(CMSDDecoderApp)
		// NOTE - the ClassWizard will add and remove member functions here.
		//    DO NOT EDIT what you see in these blocks of generated code !
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};


/////////////////////////////////////////////////////////////////////////////

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_MSDDECODER_H__6FE201CD_8073_4A29_B0BC_BFB5807A8567__INCLUDED_)
