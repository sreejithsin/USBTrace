// TMCDecoder.h : main header file for the TMCDecoder DLL
//

#pragma once

#ifndef __AFXWIN_H__
	#error "include 'stdafx.h' before including this file for PCH"
#endif

#include "resource.h"		// main symbols


// CTMCDecoderApp
// See TMCDecoder.cpp for the implementation of this class
//

class CTMCDecoderApp : public CWinApp
{
public:
	CTMCDecoderApp();

// Overrides
public:
	virtual BOOL InitInstance();

	DECLARE_MESSAGE_MAP()
};
