// PrinterDecoder.h : main header file for the PrinterDecoder DLL
//


#if !defined(AFX_PRINTERDECODER_H__965DDC86_A790_4DA3_98C9_0D8876BEAC05__INCLUDED_)
#define AFX_PRINTERDECODER_H__965DDC86_A790_4DA3_98C9_0D8876BEAC05__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#ifndef __AFXWIN_H__
	#error include 'stdafx.h' before including this file for PCH
#endif

#include "resource.h"		// main symbols


// CPrinterDecoderApp
// See PrinterDecoder.cpp for the implementation of this class
//

class CPrinterDecoderApp : public CWinApp
{
public:
	CPrinterDecoderApp();

// Overrides
public:
	virtual BOOL InitInstance();

	DECLARE_MESSAGE_MAP()
};

/////////////////////////////////////////////////////////////////////////////

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_PRINTERDECODER_H__965DDC86_A790_4DA3_98C9_0D8876BEAC05__INCLUDED_)
