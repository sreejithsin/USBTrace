// VidDecoder.h : main header file for the VIDDECODER DLL
//

#if !defined(AFX_VIDDECODER_H__DCD4E504_3B6B_4F18_94D0_1D66C791CD72__INCLUDED_)
#define AFX_VIDDECODER_H__DCD4E504_3B6B_4F18_94D0_1D66C791CD72__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#ifndef __AFXWIN_H__
	#error include 'stdafx.h' before including this file for PCH
#endif

#include "resource.h"		// main symbols

/////////////////////////////////////////////////////////////////////////////
// CVidDecoderApp
// See VidDecoder.cpp for the implementation of this class
//

class CVidDecoderApp : public CWinApp
{
public:
	CVidDecoderApp();

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CVidDecoderApp)
	//}}AFX_VIRTUAL

	//{{AFX_MSG(CVidDecoderApp)
		// NOTE - the ClassWizard will add and remove member functions here.
		//    DO NOT EDIT what you see in these blocks of generated code !
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};


/////////////////////////////////////////////////////////////////////////////

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_VIDDECODER_H__DCD4E504_3B6B_4F18_94D0_1D66C791CD72__INCLUDED_)
