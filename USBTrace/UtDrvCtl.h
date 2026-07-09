#if !defined(AFX_UTDRVCTL_H__3CF792A3_6770_4C35_AA7D_EAB140FB6228__INCLUDED_)
#define AFX_UTDRVCTL_H__3CF792A3_6770_4C35_AA7D_EAB140FB6228__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include <windows.h>
#include <Winsvc.h>

//----------------------------------------------------
// Definitions
//----------------------------------------------------

#define UTDRV_NAME "utdrv.sys"
#define UTDRV_SERVICE_NAME "utdrv"
#define UTDRV_SYMLINK_NAME "\\\\.\\utdrv"

//----------------------------------------------------
// CUtDrvCtl Definition
//----------------------------------------------------

class CUtDrvCtl  
{
public:
	CUtDrvCtl();
	virtual ~CUtDrvCtl();

	BOOL LoadDriver();
	BOOL UnLoadDriver();

	BOOL SendControl(DWORD controlCode, LPVOID inBuffer, DWORD inSize,
		LPVOID outBuffer, DWORD outSize, LPDWORD bytesRet);

private:
	CHAR		m_driverName[MAX_PATH];
	CHAR		m_serviceName[MAX_PATH];
	BOOL		m_driverLoaded;
	SC_HANDLE	m_hService; 
	HANDLE		m_hDriver;

	BOOL	OpenDriverHandle(void);
	BOOL	CloseDriverHandle(void);
};

#endif // !defined(AFX_UTDRVCTL_H__3CF792A3_6770_4C35_AA7D_EAB140FB6228__INCLUDED_)
