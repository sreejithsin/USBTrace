// CDCDecoder.h : main header file for the CDCDecoder DLL
//

#pragma once

#ifndef __AFXWIN_H__
	#error "include 'stdafx.h' before including this file for PCH"
#endif

#include "resource.h"		// main symbols


// CCDCDecoderApp
// See CDCDecoder.cpp for the implementation of this class
//

class CCDCDecoderApp : public CWinApp
{
public:
	CCDCDecoderApp();

// Overrides
public:
	virtual BOOL InitInstance();

	DECLARE_MESSAGE_MAP()
};
