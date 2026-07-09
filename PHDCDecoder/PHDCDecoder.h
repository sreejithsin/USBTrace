// PHDCDecoder.h : main header file for the PHDCDecoder DLL
//

#pragma once

#ifndef __AFXWIN_H__
	#error "include 'stdafx.h' before including this file for PCH"
#endif

#include "resource.h"		// main symbols


// CPHDCDecoderApp
// See PHDCDecoder.cpp for the implementation of this class
//

class CPHDCDecoderApp : public CWinApp
{
public:
	CPHDCDecoderApp();

// Overrides
public:
	virtual BOOL InitInstance();

	DECLARE_MESSAGE_MAP()
};
