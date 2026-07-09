// USBTraceView.h : interface of the CUSBTraceView class
//
/////////////////////////////////////////////////////////////////////////////

#if !defined(AFX_USBTRACEVIEW_H__C5E4754C_EDE9_4321_BBB3_02F2596AFEF7__INCLUDED_)
#define AFX_USBTRACEVIEW_H__C5E4754C_EDE9_4321_BBB3_02F2596AFEF7__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#define IDS_LOGVIEW_SEQ_PROFILE_NAME _T("SeqLen")
#define IDS_LOGVIEW_TYPE_PROFILE_NAME _T("TypeLen")
#define IDS_LOGVIEW_TIME_PROFILE_NAME _T("TimeLen")
#define IDS_LOGVIEW_REQ_PROFILE_NAME _T("ReqLen")
#define IDS_LOGVIEW_IO_PROFILE_NAME _T("IoLen")
#define IDS_LOGVIEW_EP_PROFILE_NAME _T("EpLen")
#define IDS_LOGVIEW_DO_PROFILE_NAME _T("DoLen")
#define IDS_LOGVIEW_IRP_PROFILE_NAME _T("IrpLen")
#define IDS_LOGVIEW_STATUS_PROFILE_NAME _T("StatusLen")
#define IDS_LOGVIEW_DATALEN_PROFILE_NAME _T("DataSizeLen")
#define IDS_LOGVIEW_DATA_PROFILE_NAME _T("DataLen")

#include "InfoGen.h"
#include ".\CPPToolTip\PPToolTip.h"

class CUSBTraceView : public CListView
{
protected: // create from serialization only
	CUSBTraceView();
	DECLARE_DYNCREATE(CUSBTraceView)

// Attributes
public:

// Operations
public:
	CUSBTraceDoc* GetDocument();

	void AdjustColumnWidth();

	int GetColumnCount();

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CUSBTraceView)
	public:
	virtual void OnDraw(CDC* pDC);  // overridden to draw this view
	virtual BOOL PreCreateWindow(CREATESTRUCT& cs);
	virtual BOOL PreTranslateMessage(MSG* pMsg);
	protected:
	virtual void OnInitialUpdate(); // called first time after construct
	//}}AFX_VIRTUAL

// Implementation
public:
	virtual ~CUSBTraceView();
#ifdef _DEBUG
	virtual void AssertValid() const;
	virtual void Dump(CDumpContext& dc) const;
#endif

// Attributes
private:
	BOOL m_bInitialUpdate;

	CPPToolTip m_tooltip;

	CInfoGen m_infoGen;

	CImageList m_ImageList;

// Methods
private:
	void AddCommentToToolTip(CString strComment , CString & strInfoGen);	

// Generated message map functions
protected:
	//{{AFX_MSG(CUSBTraceView)
	afx_msg void OnDestroy();
	afx_msg void OnRButtonDown(UINT nFlags, CPoint point);
	afx_msg void OnResizeColumns();
	afx_msg void OnExportDevInfo();
	afx_msg void OnMouseMove(UINT nFlags, CPoint point);
	afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
	afx_msg void OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags);
	afx_msg void OnItemchanged(NMHDR* pNMHDR, LRESULT* pResult);
	afx_msg void OnCustomDraw(NMHDR* pNMHDR, LRESULT* pResult);
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

#ifndef _DEBUG  // debug version in USBTraceView.cpp
inline CUSBTraceDoc* CUSBTraceView::GetDocument()
   { return (CUSBTraceDoc*)m_pDocument; }
#endif

/////////////////////////////////////////////////////////////////////////////

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_USBTRACEVIEW_H__C5E4754C_EDE9_4321_BBB3_02F2596AFEF7__INCLUDED_)
