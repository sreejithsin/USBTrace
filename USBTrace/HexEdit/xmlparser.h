#if !defined(AFX_XMLPARSER_H__549C8EDC_D64D_49B9_85C8_FA5EF0B4CF4E__INCLUDED_)
#define AFX_XMLPARSER_H__549C8EDC_D64D_49B9_85C8_FA5EF0B4CF4E__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// XmlParser.h : header file
//

#include <afxcoll.h>
#include <atlbase.h>
#include <atlcom.h>
#import "msxml3.dll" named_guids
#define MSXML MSXML2

//---------------------------------
// Constant Definitions
//---------------------------------


#define TYPE_VALUE				0x01
#define TYPE_ARRAY				0x02
#define TYPE_CHAR				0x03
#define TYPE_BYTE				0x04
#define TYPE_SHORT				0x05
#define TYPE_LONG				0x06
#define TYPE_LONG64				0x07
#define TYPE_STRING				0x08
#define TYPE_UNICODE_STRING		0x09

//---------------------------------
// Structure Definitions
//---------------------------------

//
// Represents a field of structure
//
typedef struct _FIELD
{
	BYTE eType;					// TYPE_STRING or TYPE_VALUE
	TCHAR strLabel[MAX_PATH];	// Field name
	ULONG offset;				// Offset from start of struct
	ULONG length;				// Length of the data in the field
}FIELD, *PFIELD;

//
// Records information regarding 
// a structure defined in the template
//
typedef struct _TEMPLATE_STRUCTURE
{
	CString strStructName;
	UINT nFieldCount;
	FIELD sField[MAX_PATH];
}TEMPLATE_STRUCTURE, *PTEMPLATE_STRUCTURE;

//---------------------------------
// Class Definition
//---------------------------------
class CXMLParser
{
public:
	CXMLParser(void);
public:
	~CXMLParser(void);
public:
	BOOL Init(void);
public:
	HANDLE LoadXML(CString strXMLFilePath);
public:
	BOOL ParseXML(HANDLE hFileHandle, PTEMPLATE_STRUCTURE pTempStructList, PUINT pNumTemplates);
	void ReleaseCurrentDocument(void);
protected:
	//  Stored reference to current XML document
	MSXML::IXMLDOMDocumentPtr m_pDOMDoc;
protected:
	BOOL ParseNExtractNodes(MSXML::IXMLDOMNodePtr pNode, BOOL bRecursive, 
		BOOL bValidSyntax, PTEMPLATE_STRUCTURE pTempStruct, PUINT nTemplateCount, PUINT nFieldCount);
private:
	CString GetXMLNodeString(MSXML::IXMLDOMNodePtr pNode);
};

#endif