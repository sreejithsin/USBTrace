/***************************************************************************
*
* Copyright (C) 2004-2007 SysNucleus
*
* NAME:
*	
*	InfoGen.cpp
*
* DESCRIPTION:
*
*	Implementation of CInfoGen.
*   Generate Display Code for general information to be displayed
*	in the Info View (Browser_Control)
*	
*
* HISTORY: 
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	May 9, 2007	-	1.0	-		Sreejith	-	Initial Version
*
****************************************************************************/

#include "stdafx.h"
#include "InfoGen.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[]=__FILE__;
#define new DEBUG_NEW
#endif

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CInfoGen::CInfoGen()
{
	m_nStyle = INFOGEN_STYLE_HTML;
}


CInfoGen::~CInfoGen()
{
}

/*
DESCRIPTION:

  Generates Display Code to generate header

ARGUMENTS:

  [OUT] strInfoCode - Display Code

  [IN] strHeader	- Header string

RETURN:

  VOID
*/
VOID CInfoGen::GenerateHeaderCode(CString &strInfoCode, CString strHeader)
{

	if(INFOGEN_STYLE_HTML == m_nStyle)
	{

	#ifdef USE_INFOBG
		// Background bitmap
		strInfoCode = _T("\
			<BODY BACKGROUND=\"res://UsbTrace.exe/#2/#151\">");
	#endif

	#ifdef USE_INFOICON
		// Information Icon
		strInfoCode = _T("\
			<IMG SRC=\"res://UsbTrace.exe/#2/#154\">");
	#endif

	#ifdef USE_HEADER_TABLE
		// Header Prolog
		strInfoCode += _T("\
		<CENTER>\
			<TABLE WIDTH=100% BORDER=0 CELLPADDING=10 CELLSPACING=10 STYLE=\"page-break-before: always\">\
				<COL WIDTH=256*>\
				<THEAD>\
					<TR>\
						<TD WIDTH=100% BGCOLOR=\"#99ccff\">\
							<P ALIGN=CENTER><B><FONT COLOR=\"#3366CC\" FACE=\"Arial, sans-serif\"><FONT SIZE=4>");
	#else
		// Header Prolog
		strInfoCode += _T("<P ALIGN=CENTER><B><FONT COLOR=\"#3366CC\" FACE=\"Arial, sans-serif\"><FONT SIZE=4>");
	#endif
						
		// Header Text
		strInfoCode += strHeader;

	#ifdef USE_HEADER_TABLE
		// Header Epilog
		strInfoCode += _T("\
						</FONT></FONT></B><HR></P>\
						</TD>\
					</TR>\
				</THEAD>\
			</TABLE>\
		</CENTER><HR>");
	#else
		// Header Epilog
		strInfoCode += _T("</FONT></FONT></B><HR></P>");
	#endif
	}
	else if(INFOGEN_STYLE_TOOLTIPS == m_nStyle)
	{
		// Header Text

		strInfoCode = _T("<b><font color=\"#900000\">") + strHeader + _T("</font></b><br>");
	}
	else if(INFOGEN_STYLE_XML == m_nStyle)
	{
		strInfoCode = _T("<LogType>") + strHeader + _T("</LogType>");
	}
	else if(INFOGEN_STYLE_TEXT == m_nStyle)
	{
		strInfoCode = strHeader + "\r\n";
	}
}

/*
DESCRIPTION:

  Generates Display Code for Info Table Prolog

ARGUMENTS:

  [OUT] strInfoCode		- Display Code

  [IN]  column1Label	- Label of first column

  [IN]  column2Label	- Label of second column

RETURN:

  VOID
*/
VOID CInfoGen::GenerateTableProlog(CString& strInfoCode, 
								   CString column1Label,
								   CString column2Label)
{
	if(INFOGEN_STYLE_HTML == m_nStyle)
	{
		strInfoCode += _T("\
		<CENTER>\
		<TABLE WIDTH=100% BORDER=1 CELLPADDING=4 CELLSPACING=0 STYLE=\"page-break-before: always\">\
			<COL WIDTH=128*> \
			<COL WIDTH=128*> \
			<THEAD> \
				<TR> \
					<TH WIDTH=50% BGCOLOR=\"#00335C\"> \
						<P><FONT FACE=\"Arial, sans-serif\" color=\"#FFFFFF\"><FONT SIZE=3>");

		// Column 1 Label
		strInfoCode += column1Label;

		strInfoCode += _T("\
						</FONT></FONT></P> \
					</TH> \
					<TH WIDTH=50% BGCOLOR=\"#00335C\"> \
						<P><FONT FACE=\"Arial, sans-serif\" color=\"#FFFFFF\"><FONT SIZE=3>");

		// Column 2 Label
		strInfoCode += column2Label;

		strInfoCode += _T("\
						</FONT></FONT></P> \
					</TH> \
				</TR> \
			</THEAD> \
		<TBODY>");
	}
	else if(INFOGEN_STYLE_TOOLTIPS == m_nStyle)
	{
		strInfoCode += _T("<br>");
	}
	else if(INFOGEN_STYLE_TEXT == m_nStyle)
	{
		strInfoCode += "\r\n";
	}
}

/*
DESCRIPTION:

  Generates Display Code for Info Table Entry

ARGUMENTS:

  [OUT] strInfoCode		- Display Code

  [IN]  column1Label	- Label of first column

  [IN]  column2Label	- Label of second column

RETURN:

  VOID
*/
VOID CInfoGen::GenerateTableEntry(CString& strInfoCode, 
								  CString column1Label,
								  CString column2Label)
{
	if(INFOGEN_STYLE_HTML == m_nStyle)
	{
		strInfoCode += _T("\
		<TR> \
			<TD WIDTH=50% BGCOLOR=\"#D3E5FA\"> \
				<P ALIGN=CENTER><FONT FACE=\"Arial, sans-serif\"><FONT SIZE=3><B>");

		// Column 1 Label
		strInfoCode += column1Label;

		strInfoCode += _T("\
				</B></FONT></FONT></P> \
			</TD> \
			<TD WIDTH=50% BGCOLOR=\"#D3E5FA\"> \
				<P ALIGN=CENTER><FONT FACE=\"Arial, sans-serif\"><FONT SIZE=3>");

		// Column 2 Label
		strInfoCode += column2Label;

		strInfoCode += _T("\
				</FONT></FONT></P> \
			</TD> \
		</TR>");
	}
	else if(INFOGEN_STYLE_TOOLTIPS == m_nStyle)
	{
		// Column 1 Label
		strInfoCode += _T("<b><font color=\"#000090\">") + column1Label + _T(" : </font>");

		// Column 2 Label
		strInfoCode += column2Label + _T("</b><br>");
	}
	else if(INFOGEN_STYLE_XML == m_nStyle)
	{
		strInfoCode += _T("<Param><Name>") + column1Label + _T("</Name>");
		strInfoCode += _T("<Value>") + column2Label + _T("</Value></Param>");
	}
	else if(INFOGEN_STYLE_TEXT == m_nStyle)
	{
		strInfoCode += column1Label + ": " + column2Label + "\r\n";
	}
}

/*
DESCRIPTION:

  Generates Display Code for Info Table Entry

ARGUMENTS:

  [OUT] strInfoCode		- Display Code

  [IN]  column1Label	- Label of first column

  [IN]  column2Value	- Value of the second column

RETURN:

  VOID
*/
VOID CInfoGen::GenerateTableEntry(CString& strInfoCode, 
								  CString column1Label,
								  ULONG column2Value)
{
	CString column2Label;

	column2Label.Format("0x%X", column2Value);

	GenerateTableEntry(strInfoCode, column1Label, column2Label);
}

/*
DESCRIPTION:

  Generates Display Code for Info Table Seperator

ARGUMENTS:

  [OUT] strInfoCode - Display Code

  [IN]  sepLabel	- Seperator label

RETURN:

  VOID
*/
VOID CInfoGen::GenerateTableSeperator(CString& strInfoCode, CString sepLabel)
{
	if(INFOGEN_STYLE_HTML == m_nStyle)
	{
		strInfoCode += _T("\
		<TR> \
			<TD COLSPAN=2 WIDTH=100% BGCOLOR=\"#00335C\"> \
				<P ALIGN=CENTER><B><FONT FACE=\"Arial, sans-serif\" color=\"#FFFFFF\"><FONT SIZE=3>");

		// Seperator Label
		strInfoCode += sepLabel;

		strInfoCode += _T("\
				</FONT></FONT></B></P> \
			</TD> \
		</TR>");
	}
	else if(INFOGEN_STYLE_TOOLTIPS == m_nStyle)
	{
		// Seperator Label

		strInfoCode += _T("<br><b><font color=\"#900000\">") + sepLabel + _T("</font></b><br>");
	}
	else if(INFOGEN_STYLE_XML == m_nStyle)
	{
		strInfoCode += _T("<Group Type=\"") + sepLabel + _T("\">");
	}
	else if(INFOGEN_STYLE_TEXT == m_nStyle)
	{
		strInfoCode += "\r\n" + sepLabel + "\r\n";
	}
}

/*
DESCRIPTION:

  Generates Display Code for Info Table Seperator Epilog

ARGUMENTS:

  [OUT] strInfoCode - Display Code

RETURN:

  VOID
*/
VOID CInfoGen::GenerateTableSeperatorEpilog(CString& strInfoCode)
{
	if(INFOGEN_STYLE_XML == m_nStyle)
	{
		strInfoCode += _T("</Group>");
	}
}

/*
DESCRIPTION:

  Generates Display Code for Info Table Epilog

ARGUMENTS:

  [OUT] strInfoCode - Display Code

RETURN:

  VOID
*/
VOID CInfoGen::GenerateTableEpilog(CString& strInfoCode)
{
	if(INFOGEN_STYLE_HTML == m_nStyle)
	{
		strInfoCode += _T("\
				</TBODY> \
			</TABLE>\
		</CENTER>");
	}
	else if(INFOGEN_STYLE_TEXT == m_nStyle)
	{
		strInfoCode += "\r\n";
	}
}

/*
DESCRIPTION:

  Generates space for seperation between tables

ARGUMENTS:

  [OUT] strInfoCode - Display Code

RETURN:

  VOID
*/
VOID CInfoGen::GenerateSpaceCode(CString& strInfoCode)
{
	if(INFOGEN_STYLE_HTML == m_nStyle)
	{
		strInfoCode += _T("<P><BR></P>");
	}
	else if(INFOGEN_STYLE_TEXT == m_nStyle)
	{
		strInfoCode += "\r\n";
	}
}


