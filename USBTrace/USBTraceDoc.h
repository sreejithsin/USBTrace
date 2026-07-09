// USBTraceDoc.h : interface of the CUSBTraceDoc class
//
/////////////////////////////////////////////////////////////////////////////

#if !defined(AFX_USBTRACEDOC_H__4763EA57_5C38_485C_A693_DE5AA2FF53DB__INCLUDED_)
#define AFX_USBTRACEDOC_H__4763EA57_5C38_485C_A693_DE5AA2FF53DB__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#include "DeviceClassManager.h"

#define UTLOG_SIGNATURE			"UTLOG5"
#define UTLOG_SIGNATURE_LEN		6

class CUSBTraceDoc : public CDocument
{
protected: // create from serialization only
	CUSBTraceDoc();
	DECLARE_DYNCREATE(CUSBTraceDoc)

// Attributes
private:
	CString m_strLogFileName;
	BOOLEAN m_bLogPresent;

// Operations
public:
	void DelayedOpenLog();

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CUSBTraceDoc)
	public:
	virtual BOOL OnNewDocument();
	virtual BOOL SaveModified();
	virtual void Serialize(CArchive& ar);
	//}}AFX_VIRTUAL

// Implementation
public:
	virtual ~CUSBTraceDoc();
#ifdef _DEBUG
	virtual void AssertValid() const;
	virtual void Dump(CDumpContext& dc) const;
#endif

// Operations
private:
	void SaveLog(CArchive& ar);
	void WriteSerializedDeviceClassTable(CArchive &ar, 
		PDEVCLASS_TABLE_NODE pTable, ULONG tableLen);

	void OpenLog(CArchive& ar);
	BOOL ReadDeviceClassTable(CArchive &ar, UINT *readBytes);

	void SerializeAddData(CArchive& ar, PLOG_DATA logData);
	UINT ReadAddData(CArchive& ar, PLOG_DATA logData);

protected:

// Generated message map functions
protected:
	//{{AFX_MSG(CUSBTraceDoc)
		// NOTE - the ClassWizard will add and remove member functions here.
		//    DO NOT EDIT what you see in these blocks of generated code !
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

/////////////////////////////////////////////////////////////////////////////

//{{AFX_INSERT_LOCATION}}
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_USBTRACEDOC_H__4763EA57_5C38_485C_A693_DE5AA2FF53DB__INCLUDED_)
