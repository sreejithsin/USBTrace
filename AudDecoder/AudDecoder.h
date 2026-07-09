// AudDecoder.h : main header file for the AudDecoder DLL
//

#pragma once

#ifndef __AFXWIN_H__
	#error "include 'stdafx.h' before including this file for PCH"
#endif

#include "resource.h"		// main symbols


// CAudDecoderApp
// See AudDecoder.cpp for the implementation of this class
//

class CAudDecoderApp : public CWinApp
{
public:
	CAudDecoderApp();

// Overrides
public:
	virtual BOOL InitInstance();

	DECLARE_MESSAGE_MAP()
};
