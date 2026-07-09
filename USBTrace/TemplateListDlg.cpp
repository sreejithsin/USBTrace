/***************************************************************************
*
* Copyright (C) 2004-2009 SysNucleus
*
* NAME:
*	
*	TemplateListDlg.cpp
*
* DESCRIPTION:
*
*	Implementation of the CTemplateListDlg Class 
*
*	List templates defined and apply selected template to data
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
#include "USBTrace.h"
#include "HexEdit\XMLParser.h"
#include "HexEdit\hexeditbase.h"
#include "TemplateListDlg.h"


// CTemplateListDlg dialog

IMPLEMENT_DYNAMIC(CTemplateListDlg, CDialog)

CTemplateListDlg::CTemplateListDlg(CWnd* pParent /*=NULL*/)
	: CDialog(CTemplateListDlg::IDD, pParent)
{
	m_bufferLen = 0;
	m_bufferPtr = NULL;
}

CTemplateListDlg::~CTemplateListDlg()
{
}

void CTemplateListDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialog::DoDataExchange(pDX);
	DDX_Control(pDX, IDC_TEMPLATELIST, ctlTemplateCombo);
	DDX_Control(pDX, IDC_LIST_DISPLAY, ctlDisplayList);
}


BEGIN_MESSAGE_MAP(CTemplateListDlg, CDialog)
	ON_CBN_SELCHANGE(IDC_TEMPLATELIST, &CTemplateListDlg::OnCbnSelchangeTemplatelist)
END_MESSAGE_MAP()


// CTemplateListDlg message handlers
BOOL CTemplateListDlg::OnInitDialog() 
{
	CDialog::OnInitDialog();

	ctlTemplateCombo.AddString("Choose Template");

	// Populate combo box with available templates

	for(UINT i = 0; i < m_nNumTemplates; i++)
	{
		ctlTemplateCombo.AddString(m_pTempStruct[i].strStructName);
	}

	ctlTemplateCombo.SetCurSel(0);

	ctlDisplayList.SetExtendedStyle(
		ctlDisplayList.GetExtendedStyle() | LVS_EX_GRIDLINES \
		| LVS_EX_FULLROWSELECT);

	// Inserting columns

	ctlDisplayList.InsertColumn(0, "Field", LVCFMT_LEFT, 100, 0);
	ctlDisplayList.InsertColumn(1, "Value (hex)", LVCFMT_LEFT, 200, 1);

	return TRUE;  
}

void CTemplateListDlg::OnCbnSelchangeTemplatelist()
{
	int nSelectedIndex = 0;

	nSelectedIndex = ctlTemplateCombo.GetCurSel();

	for(int nItem = 0; nItem < ctlDisplayList.GetItemCount();)
	{
		ctlDisplayList.DeleteItem(0);	  
	}

	// 0th position does not contain a valid entry

	ApplyTemplate(nSelectedIndex - 1);
}

BOOL CTemplateListDlg::ApplyTemplate(UINT nTemplateIndex)
{
	USES_CONVERSION;

	BOOL bRetVal = FALSE, bDisplayField = FALSE;
	int nRowIndex = 0;
	ULONG offset, length;
	CString strDisplay, strTemp;

	do
	{
		if(nTemplateIndex >= m_nNumTemplates)
		{
			break;
		}
		else if(m_pTempStruct[nTemplateIndex].nFieldCount == 0)
		{
			break;
		}

		// Inserting each Field

		for(UINT i = 0; i < m_pTempStruct[nTemplateIndex].nFieldCount; i++)
		{	
			bDisplayField = TRUE;

			length = m_pTempStruct[nTemplateIndex].sField[i].length;
			offset = m_pTempStruct[nTemplateIndex].sField[i].offset;

			if((offset + length) > m_bufferLen)
			{
				bDisplayField = FALSE;
				break;
			}

			switch(m_pTempStruct[nTemplateIndex].sField[i].eType)
			{
			case TYPE_CHAR:
				{
					if((offset + 1) > m_bufferLen)
					{
						bDisplayField = FALSE;
						break;
					}

					strTemp.Format("%c", m_bufferPtr[offset]);
					strDisplay.Format(strTemp);
				}
				break;
			case TYPE_BYTE:
				{
					if((offset + 1) > m_bufferLen)
					{
						bDisplayField = FALSE;
						break;
					}

					strTemp.Format("%02X", *((unsigned char*)&m_bufferPtr[offset]));
					strDisplay.Format(strTemp);
				}
				break;
			case TYPE_SHORT:
				{
					if((offset + 2) > m_bufferLen)
					{
						bDisplayField = FALSE;
						break;
					}

					strTemp.Format("%02X", *((unsigned short*)&m_bufferPtr[offset]));
					strDisplay.Format(strTemp);
				}
				break;
			case TYPE_LONG:
				{
					if((offset + 4) > m_bufferLen)
					{
						bDisplayField = FALSE;
						break;
					}

					strTemp.Format("%02X", *((unsigned long*)&m_bufferPtr[offset]));
					strDisplay.Format(strTemp);
				}
				break;
			case TYPE_LONG64:
				{
					if((offset + 8) > m_bufferLen)
					{
						bDisplayField = FALSE;
						break;
					}

					strTemp.Format("%02.I64X", *((__int64 *)&m_bufferPtr[offset]));
					strDisplay.Format(strTemp);
				}
				break;
			case TYPE_VALUE:
				{
					if(length <= 4)
					{
						ULONG nValue = 0;
					
						for(int index = length - 1; index >= 0 ; index--)
						{
							nValue = (nValue << 8) | m_bufferPtr[offset+index];							 
						}

						strTemp.Format("%02X", nValue);
						strDisplay.Format(strTemp);
					}
					else
					{
						strDisplay.Empty();

						for(ULONG index = 0; index < length; index++)
						{
							strTemp.Format("%02X ", m_bufferPtr[offset+index]); 
							strDisplay.Append(strTemp);
						}
					}			
				}
				break;
			case TYPE_STRING:
				{
					CString strTemp((LPCSTR)&m_bufferPtr[offset], length);
					strDisplay.Format(strTemp);	
				}
				break;
			case TYPE_ARRAY:
				{
					strDisplay.Empty();
					for(ULONG index = 0; index < length; index++)
					{
						strTemp.Format("%02X ", m_bufferPtr[offset+index]); 
						strDisplay.Append(strTemp);
					}
				}
				break;
			case TYPE_UNICODE_STRING:
				{
					WCHAR strTemp[MAX_PATH] = {0};

					if(offset + (length * sizeof(WCHAR)) > m_bufferLen)
					{
						bDisplayField = FALSE;
						break;
					}
					
					memcpy_s(strTemp, MAX_PATH, &m_bufferPtr[offset], length * sizeof(WCHAR));
					strDisplay = W2A(strTemp);
				}
				break;
			default:
				{
					strDisplay.Empty();
					for(ULONG index = 0; index < length; index++)
					{
						strTemp.Format("%02X ", m_bufferPtr[offset+index]); 
						strDisplay.Append(strTemp);
					}
				}
				break;				
			}
			
			// Insert field value to list

			if(bDisplayField)
			{
				// Insert field name
				nRowIndex = ctlDisplayList.InsertItem(LVIF_TEXT, ctlDisplayList.GetItemCount(), 
					m_pTempStruct[nTemplateIndex].sField[i].strLabel, 
					0, 0, 0, NULL);		

				// Insert field value 
				ctlDisplayList.SetItem(nRowIndex, 1, LVIF_TEXT, 
						strDisplay, 0, 0, 0, NULL);
			}
		}

	}while(FALSE);

	return bRetVal;
}