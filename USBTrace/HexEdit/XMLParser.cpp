/***************************************************************************
*
* Copyright (C) 2004-2009 SysNucleus
*
* NAME:
*	
*	XMLParser.cpp
*
* DESCRIPTION:
*
*	Implementation of the CXMLParser Class 
*
*	Parse and decode the Template description XML file
*
* HISTORY: 
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	Nov 02, 2009	-	2.4.3-	Dhanya		-	Initial Version
*
****************************************************************************/

#include "stdafx.h"
#include <afxcoll.h>
#include <atlbase.h>
#include <atlcom.h>
#import "msxml3.dll" named_guids
#include "XMLParser.h"

CXMLParser::CXMLParser(void)
{
}

CXMLParser::~CXMLParser(void)
{
}

/*
DESCRIPTION:

 Initializes the Parser

ARGUMENTS:

RETURN:

  BOOL
*/
BOOL CXMLParser::Init(void)
{
	BOOL bRetVal = FALSE;
	
	// DO the initializations here for the parser

	bRetVal = TRUE;

	return bRetVal;
}

/*
DESCRIPTION:

  Loads the given XML file for parsing.

ARGUMENTS:

  [IN] strXMLFilePath	- File to be parsed

RETURN:

  HANDLE to the loaded XML
*/
HANDLE CXMLParser::LoadXML(CString strXMLFilePath)
{
	HANDLE hFileHandle = NULL;
	
	// Releases the current document if any
	ReleaseCurrentDocument();

	try
	{
		MSXML::IXMLDOMDocumentPtr pDOMDoc(__uuidof(MSXML::DOMDocument));
		m_pDOMDoc = pDOMDoc;		
		pDOMDoc->put_async(VARIANT_FALSE);
		
		// Loads the given XML file for parsing

		_bstr_t bstrURL = strXMLFilePath;
		VARIANT_BOOL varResult = pDOMDoc->load(_variant_t(bstrURL));

		if (VARIANT_FALSE == varResult)
		{
			MSXML::IXMLDOMParseErrorPtr pParseError;
			CString strError;
			long dwError;
			_bstr_t bstrReason ;

			// Load failed
			pParseError = pDOMDoc->GetparseError();
			dwError = pParseError->GeterrorCode();
			bstrReason = pParseError->Getreason();	

			AfxMessageBox(_T("Error loading template..Check template syntax"), 0, 0);
		}	
		else
		{
			hFileHandle = (HANDLE) m_pDOMDoc;
		}
	}
	catch(_com_error e)
	{
		TRACE(_T("Caught Exception: OnOpenURL"));
	}
	catch(...)
	{
		TRACE(_T("Caught Exception: OnOpenURL"));
	}

	return hFileHandle;
}

/*
DESCRIPTION:

  Parses the given XML file 

ARGUMENTS:

  [IN] hFile Handle		- Handle to the File 
  
  [OUT] pTempStructList	- Decoded template structure
  
  [OUT] pNumTempStructs	- Number of template structures

RETURN:

  BOOL: TRUE if the file is parsed successfully. FALSE otherwise
*/
BOOL CXMLParser::ParseXML(HANDLE hFileHandle, PTEMPLATE_STRUCTURE pTempStructList, PUINT pNumTempStructs)
{
	BOOL bRetVal = TRUE;
	UINT nFieldCount = 0;

	do
	{
		// Need to populate with children of DOM Documentt to get PIs

		MSXML::IXMLDOMNodeListPtr pChildNodes = m_pDOMDoc->GetchildNodes();
		if (pChildNodes == NULL)
		{
			pNumTempStructs = 0;
			bRetVal = FALSE;
			break;
		}

		*pNumTempStructs = 0;
		bRetVal = ParseNExtractNodes(m_pDOMDoc, TRUE, FALSE, 
			pTempStructList, pNumTempStructs, &nFieldCount);		

	}while(FALSE);

	return bRetVal;
}

/*
DESCRIPTION:

  Releases all the resources used for XML parsing of a document

ARGUMENTS:

RETURN:

VOID
*/
void CXMLParser::ReleaseCurrentDocument(void)
{
	// Release all the resources used for XML parsing of a document
	if (m_pDOMDoc)
	{
		m_pDOMDoc = NULL;		
		
	}	
	return;
}

/*
DESCRIPTION:

  A recursively called function to Parse XML and extract fields 

ARGUMENTS:

 [IN] pNode				-	Node to be traversed
 [IN] bRecursive		-	Whether the call is a recursive one
 [IN] bValidSyntax		-	Whether the syntax is valid or not
 [OUT] pTempStruct		-	Template structure
 [OUT] nTemplateCount	-	Template's structure count
 [IN/OUT] nFieldCount	-	Number of fields in a structure

RETURN:

VOID
*/
BOOL CXMLParser::ParseNExtractNodes(MSXML::IXMLDOMNodePtr pNode, BOOL bRecurse, 
									BOOL bValidSyntax, PTEMPLATE_STRUCTURE pTempStruct, 
									PUINT nTemplateCount, PUINT nFieldCount)
{
	USES_CONVERSION;

	CString strNodeText;
	BOOL bIsStructName = FALSE, bField = FALSE;		

	if(NULL == pNode)
	{	
		return FALSE;
	}

	try
	{
		// Extract Node type
		MSXML::DOMNodeType nodeType;
		pNode->get_nodeType(&nodeType);
		
		// Get corresponding string name of the type
		strNodeText = GetXMLNodeString(pNode);
		
		if(!strNodeText.CompareNoCase(_T("struct")))
		{		
			*nFieldCount = 0;
			bIsStructName = TRUE;
			bValidSyntax = TRUE;
			*nTemplateCount = *nTemplateCount + 1;					
		}
		else if((!strNodeText.CompareNoCase(_T("field"))) && bValidSyntax)
		{
			bField = TRUE;
			*nFieldCount = *nFieldCount + 1;	
			pTempStruct[*nTemplateCount-1].nFieldCount = *nFieldCount;
			memset(&pTempStruct[*nTemplateCount-1].sField[*nFieldCount - 1], 0, sizeof(FIELD));
		}
		
		// Add item's attributes
		MSXML::IXMLDOMNamedNodeMapPtr pAttrMap = pNode->Getattributes();
		if (pAttrMap != NULL)
		{	
			MSXML::IXMLDOMAttributePtr pAttribute;
			while(pAttribute = pAttrMap->nextNode())
			{
				// Get Attribute Name
				strNodeText = GetXMLNodeString(pAttribute);

				if(bIsStructName)
				{	
					if(!_tcsicmp(W2T(pAttribute->GetnodeName()), _T("name")))
					{
						pTempStruct[*nTemplateCount-1].strStructName = W2T(_bstr_t(pAttribute->GetnodeValue()));
						bIsStructName = FALSE;							
					}
				}
				else if(bField && bValidSyntax)
				{
					if(!_tcsicmp(W2T(pAttribute->GetnodeName()), _T("label")))
					{
						_tcscpy_s(pTempStruct[*nTemplateCount-1].sField[*nFieldCount-1].strLabel, 
							MAX_PATH, W2T(_bstr_t(pAttribute->GetnodeValue())));						
					}
					else if(!_tcsicmp(W2T(pAttribute->GetnodeName()), _T("type")))
					{
						if(!_tcsicmp(W2T(_bstr_t(pAttribute->GetnodeValue())), _T("string")))
						{
							pTempStruct[*nTemplateCount-1].sField[*nFieldCount-1].eType = TYPE_STRING;
						}
						else if(!_tcsicmp(W2T(_bstr_t(pAttribute->GetnodeValue())), _T("value")))
						{
							pTempStruct[*nTemplateCount-1].sField[*nFieldCount-1].eType = TYPE_VALUE;
						}
						else if(!_tcsicmp(W2T(_bstr_t(pAttribute->GetnodeValue())), _T("array")))
						{
							pTempStruct[*nTemplateCount-1].sField[*nFieldCount-1].eType = TYPE_ARRAY;
						}	
						else if(!_tcsicmp(W2T(_bstr_t(pAttribute->GetnodeValue())), _T("char")))
						{
							pTempStruct[*nTemplateCount-1].sField[*nFieldCount-1].eType = TYPE_CHAR;
						}
						else if(!_tcsicmp(W2T(_bstr_t(pAttribute->GetnodeValue())), _T("byte")))
						{
							pTempStruct[*nTemplateCount-1].sField[*nFieldCount-1].eType = TYPE_BYTE;
						}
						else if(!_tcsicmp(W2T(_bstr_t(pAttribute->GetnodeValue())), _T("short")))
						{
							pTempStruct[*nTemplateCount-1].sField[*nFieldCount-1].eType = TYPE_SHORT;
						}
						else if(!_tcsicmp(W2T(_bstr_t(pAttribute->GetnodeValue())), _T("long")))
						{
							pTempStruct[*nTemplateCount-1].sField[*nFieldCount-1].eType = TYPE_LONG;
						}
						else if(!_tcsicmp(W2T(_bstr_t(pAttribute->GetnodeValue())), _T("long64")))
						{
							pTempStruct[*nTemplateCount-1].sField[*nFieldCount-1].eType = TYPE_LONG64;
						}
						else if(!_tcsicmp(W2T(_bstr_t(pAttribute->GetnodeValue())), _T("ustring")))
						{
							pTempStruct[*nTemplateCount-1].sField[*nFieldCount-1].eType = TYPE_UNICODE_STRING;
						}
						else
						{
							pTempStruct[*nTemplateCount-1].sField[*nFieldCount-1].eType = TYPE_VALUE;
						}
					}									
				}
			}
			bField = FALSE;			
		}

		// Name of the structure is not provided

		if(bIsStructName)
		{
			bValidSyntax = FALSE;
			*nTemplateCount = *nTemplateCount - 1;
		}
		
		// Type Text means the text field outside the <> brackets

		if(nodeType == NODE_TEXT && bValidSyntax)
		{
			CString tmpStr;
			int curPos = 0;
						
			tmpStr = strNodeText.Tokenize(_T("= "), curPos);
			
			// Parse the text field and store offset and length			
			while(tmpStr != _T(""))
			{
				if(!tmpStr.CompareNoCase(_T("offset")))
				{
					tmpStr = strNodeText.Tokenize(_T("= "), curPos);					
					pTempStruct[*nTemplateCount-1].sField[*nFieldCount-1].offset = atoi(CT2CA(tmpStr));					
				}
				else if(!tmpStr.CompareNoCase(_T("length")))
				{
					tmpStr = strNodeText.Tokenize(_T("= "), curPos);
					pTempStruct[*nTemplateCount-1].sField[*nFieldCount-1].length = atoi(CT2CA(tmpStr));
				}
				tmpStr = strNodeText.Tokenize(_T("= "), curPos);				
			}
		}
		// Recurse Children
		if (bRecurse)
		{
			MSXML::IXMLDOMNodeListPtr pNodeList = pNode->GetchildNodes();
			if (pNodeList != NULL)
			{
				MSXML::IXMLDOMNodePtr pChild;
				while(pChild = pNodeList->nextNode())
				{
					ParseNExtractNodes(pChild, TRUE, bValidSyntax, pTempStruct, nTemplateCount, nFieldCount);
				}
			}
		}		
	}
	catch(_com_error e)
	{
		TRACE(_T("Caught Exception: FillXMLTree"));		
	}
	catch(...)
	{
		TRACE(_T("Caught Exception: FillXMLTree"));
	}

	return TRUE;
}

/*
DESCRIPTION:

  Get String value of the Node

ARGUMENTS:

 [IN] pNode			-	Node to be traversed 

RETURN:

CString 
*/
CString CXMLParser::GetXMLNodeString(MSXML::IXMLDOMNodePtr pNode)
{
USES_CONVERSION;
	CString strNodeText;

	MSXML::DOMNodeType nodeType;
	pNode->get_nodeType(&nodeType);

	try
	{
		switch(nodeType)
		{
		case MSXML::NODE_INVALID:
			strNodeText = _T("---");
			break;

		case MSXML::NODE_ELEMENT:
			strNodeText = W2T(pNode->GetnodeName());			
			break;

		case MSXML::NODE_ATTRIBUTE:
			strNodeText.Format(_T("%s = %s"), W2T(pNode->GetnodeName()), W2T(_bstr_t(pNode->GetnodeValue())));			
			break;

		case MSXML::NODE_TEXT:
			strNodeText = W2T(_bstr_t(pNode->GetnodeValue()));
			break;

		case MSXML::NODE_CDATA_SECTION:
			strNodeText = W2T(_bstr_t(pNode->GetnodeValue()));
			break;

		case MSXML::NODE_ENTITY_REFERENCE:
			strNodeText = W2T(pNode->GetnodeName());
			break;

		case MSXML::NODE_ENTITY:
			strNodeText = W2T(pNode->GetnodeName());
			break;

		case MSXML::NODE_PROCESSING_INSTRUCTION:
			strNodeText.Format(_T("%s %s"), W2T(pNode->GetnodeName()), W2T(_bstr_t(pNode->GetnodeValue())));
			break;

		case MSXML::NODE_COMMENT:
			strNodeText = W2T(_bstr_t(pNode->GetnodeValue()));
			break;

		case MSXML::NODE_DOCUMENT:
			strNodeText = _T("Root Document Node");
			break;
		
		case MSXML::NODE_DOCUMENT_TYPE:
			strNodeText = W2T(_bstr_t(pNode->GetnodeName()));
			break;

		case MSXML::NODE_DOCUMENT_FRAGMENT:
			strNodeText = _T("Root Node of Document Fragment");
			break;

		case MSXML::NODE_NOTATION:
			strNodeText = W2T(_bstr_t(pNode->GetnodeName()));
			break;
		
		default:
			ASSERT(_T("Invalid NODE TYPE!\n"));
		}
	}
	catch(...)
	{
		strNodeText = _T("<ERROR!!>");
	}

	return strNodeText;
}
