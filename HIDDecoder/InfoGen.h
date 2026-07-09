// InfoGen.h: interface for the CInfoGen class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_INFOGEN_H__09CE62C4_23C6_4281_BAE7_8AAE9C430173__INCLUDED_)
#define AFX_INFOGEN_H__09CE62C4_23C6_4281_BAE7_8AAE9C430173__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000

#define INFOGEN_STYLE_HTML		0
#define INFOGEN_STYLE_XML		1
#define INFOGEN_STYLE_TEXT		2
#define INFOGEN_STYLE_TOOLTIPS	3

class CInfoGen  
{

// Construction/Destruction
public:
	CInfoGen();
	virtual ~CInfoGen();

// Attributes
public:
	int m_nStyle;

// Operations
public:

	VOID GenerateHeaderCode(CString &strInfoCode, CString strHeader);

	VOID GenerateSpaceCode(CString& strInfoCode);

	VOID GenerateTableProlog(CString& strInfoCode, 
						     CString column1Label,
							 CString column2Label);
	
	VOID GenerateTableEntry(CString& strInfoCode, 
							CString column1Label,
							CString column2Label);
	
	VOID GenerateTableEntry(CString& strInfoCode, 
							CString column1Label,
							ULONG column2Value);

	VOID GenerateTableSeperator(CString& strInfoCode, CString sepLabel);
	
	VOID GenerateTableSeperatorEpilog(CString& strInfoCode);

	VOID GenerateTableEpilog(CString& strInfoCode);
};

#endif // !defined(AFX_INFOGEN_H__09CE62C4_23C6_4281_BAE7_8AAE9C430173__INCLUDED_)
