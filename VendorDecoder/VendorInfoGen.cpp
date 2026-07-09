/***************************************************************************
*
* Copyright (C) 2004-2008 SysNucleus
*
* NAME:
*	
*	VendorInfoGen.cpp
*
* DESCRIPTION:
*
*	Implementation of the CVendorInfoGen Class 
*
*	Decodes Vendor class specific requests
*	
*
* HISTORY: 
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	March 25, 2008	-	1.0	-	Sreejith	-	Initial Version
*
*	July 24, 2008	-	1.0.0.2-Sreejith	-	Minor bug fixes
*
****************************************************************************/

#include "stdafx.h"
#include "VendorDecoder.h"
#include "VendorInfoGen.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

/*
DESCRIPTION:

  Creates and returns CVendorInfoGen Instance

ARGUMENTS:

  None

RETURN:

  CVendorInfoGen* , Points to created VendorInfoGen instance
*/
VENDORINFOGEN_API CVendorInfoGen* CreateDecoderInstance()
{
	return new CVendorInfoGen;
}

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CVendorInfoGen::CVendorInfoGen() : \
	m_bInitialized(FALSE), m_hVendorDll(NULL)
{
	do
	{
		// Load the vendor supplied DLL

		m_hVendorDll = LoadLibrary(VENDOR_DLL_NAME);

		if(NULL == m_hVendorDll)
		{
			break;
		}

		// Get function pointers

		m_fGetReqName = (GETREQNAME)GetProcAddress(m_hVendorDll, FNAME_GETREQNAME);

		if(NULL == m_fGetReqName)
		{
			break;
		}

		m_fGetReqInfo = (GETREQINFO)GetProcAddress(m_hVendorDll, FNAME_GETREQINFO);

		if(NULL == m_fGetReqInfo)
		{
			break;
		}

		// Init completed successfully

		m_bInitialized = TRUE;

	}while(FALSE);

	if(!m_bInitialized)
	{
		if(m_hVendorDll)
		{
			FreeLibrary(m_hVendorDll);
		}
	}
}

CVendorInfoGen::~CVendorInfoGen()
{
	if(m_hVendorDll)
	{
		FreeLibrary(m_hVendorDll);
	}
}

void CVendorInfoGen::Release()
{
	delete this;
}

/*
DESCRIPTION:

  Generate Info Code for Class Specific Data

ARGUMENTS:

  [IN] nStyle			- HTML/TEXT

  [IN] configDesc		- Points to configuration descriptor

  [IN] configDescLen	- Configuration descriptor length

  [OUT] pchInfoBuffer	- Points to Info buffer

  [OUT] pInfoBufferLen	- Points to Info buffer length

RETURN:

  void
*/
BOOL CVendorInfoGen::GetDeviceClassDetails(int nStyle, 
										   PUSB_CONFIGURATION_DESCRIPTOR configDesc, 
										   ULONG configDescLen, 
										   PCHAR pchInfoBuffer, 
										   PUSHORT pInfoBufferLen)
{
	return FALSE;
}

/*
DESCRIPTION:

  Get request text from request code

ARGUMENTS:

  [IN] byRequestType		- bmRequestType of request

  [IN] byRequest			- bRequest of request

  [IN] wValue				- wValue of request

  [IN] wIndex				- wIndex of request

  [IN] pData				- Points to request data

  [IN] nDataLen				- Request data length

  [OUT] pchReqBuffer		- Request buffer

  [IN][OUT] pReqBufferLen	- Request buffer length	

RETURN:

  BOOL
*/
BOOL CVendorInfoGen::GetRequestText(UCHAR byRequestType, UCHAR byRequest,
								    USHORT wValue, USHORT wIndex,
								    PUCHAR pData, ULONG nDataLen,
								    PCHAR pchReqBuffer, PUSHORT pReqBufferLen)
{
	BOOL bRetVal = FALSE;

	if(m_bInitialized)
	{
		memset(pchReqBuffer, 0, *pReqBufferLen);

		bRetVal = m_fGetReqName(byRequestType, byRequest, wValue, wIndex,
			pData, nDataLen, pchReqBuffer, *pReqBufferLen);

		*pReqBufferLen = (USHORT)strlen(pchReqBuffer);
	}

	return bRetVal;
}

/*
DESCRIPTION:

  Generate Info Code for Vendor specific data

ARGUMENTS:

  [IN] nStyle		- HTML/TEXT

  [IN] byRequestType- bmRequestType of request

  [IN] byRequest	- bRequest of request

  [IN] wValue		- wValue of request

  [IN] wIndex		- wIndex of request

  [IN] in			- Incoming or not

  [IN] pData		- Points to request data

  [IN] nDataLen		- Request data length

  [OUT] pchInfoBuffer	- Points to Info buffer

  [OUT] pInfoBufferLen	- Points to Info buffer length

RETURN:

  void
*/
BOOL CVendorInfoGen::GetInfoCode(int nStyle, UCHAR byRequestType, UCHAR byRequest, 
							  USHORT wValue, USHORT wIndex, BOOL in,
							  PUCHAR pData, ULONG nDataLen,
							  PCHAR pchInfoBuffer, PUSHORT pInfoBufferLen)
{
	BOOL bRetVal = TRUE;
	CString strInfoCode;
	
	PCHAR pchInfoParams = NULL;
	USHORT infoParamLen = 0;

	do
	{
		if(!m_bInitialized)
		{
			bRetVal = FALSE;
			break;
		}

		m_infoGen.m_nStyle = nStyle;

		strInfoCode.Empty();

		// Allocate InfoParams 

		pchInfoParams = (PCHAR)malloc(INFO_PARAM_BASE_LEN);

		if(NULL == pchInfoParams)
		{
			bRetVal = FALSE;
			break;
		}

		memset(pchInfoParams, 0, INFO_PARAM_BASE_LEN);

		// Try getting InfoParams buffer 

		bRetVal = m_fGetReqInfo(byRequestType, byRequest, wValue, wIndex,
			in, pData, nDataLen, pchInfoParams, &infoParamLen);

		if(!bRetVal && (INFO_PARAM_BASE_LEN == infoParamLen))
		{
			// GetReqInfo Failed; infoParamLen was sufficient
			break;
		}
		else if(!bRetVal && (INFO_PARAM_BASE_LEN != infoParamLen))
		{
			// GetReqInfo Failed; infoParamLen was insufficient

			// Re-Allocate InfoParams 

			free(pchInfoParams);

			pchInfoParams = (PCHAR)malloc(infoParamLen);

			if(NULL == pchInfoParams)
			{
				bRetVal = FALSE;
				break;
			}

			memset(pchInfoParams, 0, infoParamLen);

			// Get InfoParams (with newly allocated pchInfoParams)

			bRetVal = m_fGetReqInfo(byRequestType, byRequest, wValue, wIndex,
				in, pData, nDataLen, pchInfoParams, &infoParamLen);

			if(!bRetVal)
			{
				break;
			}
		}

		// Parse InfoParams and load to strInfoCode

		bRetVal = ParseParamsToTable(pchInfoParams, infoParamLen, strInfoCode);

		// Free InfoParams

		free(pchInfoParams);
	}
	while(FALSE);

	if(bRetVal)
	{
		// Update InfoCode buffer if sufficient space is available

		if(pchInfoBuffer && (*pInfoBufferLen > strInfoCode.GetLength()))
		{
			memcpy(pchInfoBuffer, strInfoCode.GetBuffer(0), strInfoCode.GetLength()+1);
		}

		// Update InfoCode space requirement (+1 for NULL char)

		*pInfoBufferLen = strInfoCode.GetLength() + 1;
	}

	return bRetVal;
}

/*
DESCRIPTION:

  Parse InfoParams string and load to table structure

ARGUMENTS:

  [OUT] pchInfoParams	- Points to InfoParams buffer

  [OUT] infoParamLen	- InfoParams buffer length

  [IN] strInfoCode		- Refers to table structure code 

RETURN:

  BOOL
*/
BOOL CVendorInfoGen::ParseParamsToTable(PCHAR pchInfoParams, USHORT infoParamLen,
										CString& strInfoCode)
{
	BOOL bRetVal = TRUE;
	CHAR seperators[] = ";=";
	PCHAR pchNextToken;
	PCHAR pchToken, pchParam, pchValue;

	do
	{
		/////////////////////////////////////////////////
		// pchInfoParams Format:
		/////////////////////////////////////////////////
		//
		// "$Header;$Param1=$Value;$Param2=$Value2....

		// First token will be header

		pchToken = strtok_s(pchInfoParams, seperators, &pchNextToken);

		if(pchToken)
		{
			m_infoGen.GenerateHeaderCode(strInfoCode, pchToken);
		}
		else
		{
			bRetVal = FALSE;
			break;
		}

		m_infoGen.GenerateTableProlog(strInfoCode, 
			_T("Parameter"), _T("Value"));
	
		do
		{
			// Get param string

			pchParam = strtok_s(NULL, seperators, &pchNextToken);

			if(!pchParam)
			{
				break;
			}

			// Get value string

			pchValue = strtok_s(NULL, seperators, &pchNextToken);

			if(!pchValue)
			{
				break;
			}

			// Add table entry

			m_infoGen.GenerateTableEntry(strInfoCode, pchParam, pchValue);
		}
		while(TRUE);

		m_infoGen.GenerateTableEpilog(strInfoCode);

	}
	while(FALSE);

	return bRetVal;
}
