// CCIDDecoder.h : main header file for the CCIDDecoder DLL
//

#pragma once

#ifndef __AFXWIN_H__
	#error "include 'stdafx.h' before including this file for PCH"
#endif

#include "resource.h"		// main symbols


// CCCIDDecoderApp
// See CCIDDecoder.cpp for the implementation of this class
//

class CCCIDDecoderApp : public CWinApp
{
public:
	CCCIDDecoderApp();

// Overrides
public:
	virtual BOOL InitInstance();

	DECLARE_MESSAGE_MAP()
};
