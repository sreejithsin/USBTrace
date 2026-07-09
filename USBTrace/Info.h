#if !defined(AFX_INFO_H__5146BB29_D595_4611_866C_8CA6D3E07F68__INCLUDED_)
#define AFX_INFO_H__5146BB29_D595_4611_866C_8CA6D3E07F68__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// Info.h : header file
//

#include "wdm.h"
#include "..\utdrv\ioctl.h"
#include ".\SimpleBrowser\SimpleBrowser.h"
#include "InfoGen.h"

#define INFO_STRING_INFO "Info"
#define INFO_STRING_IRP "IRP"
#define INFO_STRING_STACK "Stack"
#define INFO_STRING_URB "URB"
#define INFO_STRING_CLASS "Class Info"

//--------------------------------
// Definition
//--------------------------------

typedef enum _DISPLY_TYPE
{
	TYPE_INFO,	// Info View
	TYPE_CLASS	// Class View
}DISPLAY_TYPE;

/////////////////////////////////////////////////////////////////////////////
// CInfo dialog

class CInfo : public CDialog
{
// Construction
public:
	CInfo(CWnd* pParent = NULL);   // standard constructor

// Dialog Data
	//{{AFX_DATA(CInfo)
	enum { IDD = IDD_INFO_DIALOG };
	SimpleBrowser m_infoView;
	SimpleBrowser m_classView;
	CTreeCtrl	m_treeURB;
	CTreeCtrl	m_treeStack;
	CTreeCtrl	m_treeIRP;
	CTabCtrl	m_tabInfo;
	//}}AFX_DATA


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CInfo)
	public:
	virtual BOOL PreTranslateMessage(MSG* pMsg);
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Operations
public:
	BOOL DisplayInfo(PLOG_DATA logData);
	BOOL DisplaySysInfo();
	BOOL DisplayUSBTreeInfo(PUSBDEVICEINFO usbDeviceInfo, PCHAR displayName);

// Attributes
private:
	CInfoGen m_infoGen;
	CString m_strInfoCode;
	CImageList m_tabImageList;
	PVOID m_addressLimit;
	BOOL m_bDeviceViewMode;

// Operations
private:
	BOOL PopulateIrpTree(PLOG_DATA logData);
	BOOL PopulateStackTree(PLOG_DATA logData);
	BOOL PopulateUrbTree(PLOG_DATA logData);

	BOOL PopulateUrbHeader(HTREEITEM hParent, struct _URB_HEADER *Hdr);
	BOOL PopulateUrbInterfaceInformation(HTREEITEM hParent, PUSBD_INTERFACE_INFORMATION pInterface);
	BOOL PopulateUrbPipeInformation(HTREEITEM hParent, PUSBD_PIPE_INFORMATION pipeInfo);
	BOOL PopulateUrbHCDArea(HTREEITEM hParent, struct _URB_HCD_AREA *hca);
	BOOL PopulateListEntry(HTREEITEM hParent, PLIST_ENTRY listEntry);
	BOOL PopulateUrbIsoPacket(HTREEITEM hParent, PUSBD_ISO_PACKET_DESCRIPTOR isoPacket);

	BOOL WriteInfo(DISPLAY_TYPE eType, CString strInfoCode);

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CInfo)
	virtual BOOL OnInitDialog();
	afx_msg void OnSelchangeInfoTab(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnSize(UINT nType, int cx, int cy);
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_INFO_H__5146BB29_D595_4611_866C_8CA6D3E07F68__INCLUDED_)
