// stdafx.h : include file for standard system include files,
//  or project specific include files that are used frequently, but
//      are changed infrequently
//

#if !defined(AFX_STDAFX_H__8154EA5A_D5DE_4F1E_B18B_9E57D13B36C9__INCLUDED_)
#define AFX_STDAFX_H__8154EA5A_D5DE_4F1E_B18B_9E57D13B36C9__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#ifdef WINVER
	#undef WINVER
#endif
#define WINVER 0x0500

#pragma warning(disable : 4786)

#define VC_EXTRALEAN		// Exclude rarely-used stuff from Windows headers

#include <afxwin.h>         // MFC core and standard components
#include <afxext.h>         // MFC extensions
#include <afxcview.h>
#include <afxdisp.h>        // MFC Automation classes
#include <afxdtctl.h>		// MFC support for Internet Explorer 4 Common Controls
#ifndef _AFX_NO_AFXCMN_SUPPORT
#include <afxcmn.h>			// MFC support for Windows Common Controls
#endif // _AFX_NO_AFXCMN_SUPPORT
#include <afxsock.h>        // MFC Sockets
#include <afxdisp.h>        // Required by afxpriv.h
#include <afxpriv.h>        // to get access to the T2A macro
#include <afxcontrolbars.h> // MFC Feature Pack

#define _SCB_REPLACE_MINIFRAME

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_STDAFX_H__8154EA5A_D5DE_4F1E_B18B_9E57D13B36C9__INCLUDED_)
