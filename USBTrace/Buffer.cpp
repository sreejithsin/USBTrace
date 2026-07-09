/***************************************************************************
*
* Copyright (C) 2004-2011 SysNucleus
*
* NAME:
*	
*	Buffer.cpp
*
* DESCRIPTION:
*
*	Implementation of CBuffer.Extract and display IRP/URB data buffer
*	
*
* HISTORY: 
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	Sep 30, 2004	-	1.0	-	Sreejith	-	Initial Version
*
****************************************************************************/

#include "stdafx.h"
#include "USBTrace.h"
#include "Buffer.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

/////////////////////////////////////////////////////////////////////////////
// CBuffer dialog


CBuffer::CBuffer(CWnd* pParent /*=NULL*/)
	: CDialog(CBuffer::IDD, pParent)
{
	//{{AFX_DATA_INIT(CBuffer)
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT
}


void CBuffer::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CBuffer)
	DDX_Control(pDX, IDC_BUFFER_EDIT, m_hexBuffer);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CBuffer, CDialog)
	//{{AFX_MSG_MAP(CBuffer)
	ON_WM_SIZE()
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CBuffer message handlers

BOOL CBuffer::OnInitDialog() 
{
	CDialog::OnInitDialog();
	
	// TODO: Add extra initialization here
	
	// Initialize HexEdit Control

	m_hexBuffer.SetShowAddress(TRUE);

	m_hexBuffer.SetAddressSize(HEXEDIT_ADDRESS_SIZE);

	m_hexBuffer.SetShowAscii(TRUE);

	m_hexBuffer.SetBytesPerRow(HEXEDIT_BYTES_PER_ROW, TRUE, TRUE);

	m_hexBuffer.SetReadonly(TRUE);

	return TRUE;  // return TRUE unless you set the focus to a control
	              // EXCEPTION: OCX Property Pages should return FALSE
}

void CBuffer::OnSize(UINT nType, int cx, int cy)
{
	CDialog::OnSize(nType, cx, cy);

	// Resize controls to fit the available dialog size

	if(m_hexBuffer.GetSafeHwnd())
	{
		CRect rectView;
		GetClientRect(&rectView);

		m_hexBuffer.MoveWindow(rectView.TopLeft().x, rectView.TopLeft().y + 1,
			rectView.Width(), rectView.Height());		
	}
}

/*
DESCRIPTION:

  Displays IRP/URB Buffer

ARGUMENTS:

  [IN] logData	- Points to LOG_DATA

RETURN:

  BOOL
*/
BOOL CBuffer::DisplayBuffer(PLOG_DATA logData)
{
	PVOID bufferPtr = NULL;
	USHORT urbSize = 0;

	_ASSERT(logData);

	do
	{
		if(NULL == logData)
		{
			TRACE("[DisplayBuffer]logData is NULL");
			break;
		}
		
		if(logData->urbPresent)
		{
			urbSize = logData->urbHeader.Length;
		}
		else
		{
			urbSize = sizeof(struct _URB_HEADER);
		}

		if(logData->bufferLen && logData->displayBuffer)
		{
			bufferPtr = (PVOID)((PUCHAR)&(logData->urbHeader) + urbSize);

			// Display data in HexEdit 

			m_hexBuffer.SetData((const UCHAR *)bufferPtr, logData->bufferLen);
		}
		else
		{
			// Clear HedEdit on no data

			m_hexBuffer.SetData(NULL, 0);
		}

	}while(FALSE);

	return TRUE;
}
