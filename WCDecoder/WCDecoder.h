// WCDecoder.h : main header file for the WCDECODER DLL
//

#if !defined(AFX_WCDECODER_H__CCB7D840_CD29_44CE_8EB6_D4C93554EB4B__INCLUDED_)
#define AFX_WCDECODER_H__CCB7D840_CD29_44CE_8EB6_D4C93554EB4B__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#ifndef __AFXWIN_H__
	#error include 'stdafx.h' before including this file for PCH
#endif

#include "resource.h"		// main symbols

/////////////////////////////////////////////////////////////////////////////
// CWCDecoderApp
// See WCDecoder.cpp for the implementation of this class
//

class CWCDecoderApp : public CWinApp
{
public:
	CWCDecoderApp();

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CWCDecoderApp)
	//}}AFX_VIRTUAL

	//{{AFX_MSG(CWCDecoderApp)
		// NOTE - the ClassWizard will add and remove member functions here.
		//    DO NOT EDIT what you see in these blocks of generated code !
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};


/////////////////////////////////////////////////////////////////////////////

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_WCDECODER_H__CCB7D840_CD29_44CE_8EB6_D4C93554EB4B__INCLUDED_)
