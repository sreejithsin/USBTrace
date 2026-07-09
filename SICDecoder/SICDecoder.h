// SICDecoder.h : main header file for the SICDECODER DLL
//

#if !defined(AFX_SICDECODER_H__E5489391_33FE_4CA2_9700_1C3FF921DB1B__INCLUDED_)
#define AFX_SICDECODER_H__E5489391_33FE_4CA2_9700_1C3FF921DB1B__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#ifndef __AFXWIN_H__
	#error include 'stdafx.h' before including this file for PCH
#endif

#include "resource.h"		// main symbols

/////////////////////////////////////////////////////////////////////////////
// CSICDecoderApp
// See SICDecoder.cpp for the implementation of this class
//

class CSICDecoderApp : public CWinApp
{
public:
	CSICDecoderApp();

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CSICDecoderApp)
	//}}AFX_VIRTUAL

	//{{AFX_MSG(CSICDecoderApp)
		// NOTE - the ClassWizard will add and remove member functions here.
		//    DO NOT EDIT what you see in these blocks of generated code !
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};


/////////////////////////////////////////////////////////////////////////////

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_SICDECODER_H__E5489391_33FE_4CA2_9700_1C3FF921DB1B__INCLUDED_)
