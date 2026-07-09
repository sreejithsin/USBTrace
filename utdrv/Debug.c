/***************************************************************************
*
* Copyright (C) 2004 - 2007 SysNucleus
*
* NAME:
*	
*	Debug.c
*
* DESCRIPTION:
*
*	Debug routines
*
*
* HISTORY: 
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	Sep 12, 2004	-	1.0	-	Sreejith	-	Initial Version
*
*	Feb 24, 2007	-	1.3.1	Sreejith	-	Changed utdrv_dbgPrint func
*												name with dbg_msg
*
****************************************************************************/

#include "precomp.h"

/*
DESCRIPTION:

  Routine to print debug messages

ARGUMENTS:

  dbgLevel - Debug level 
  message  - Points to the dbg message string

RETURN:

  VOID
*/
VOID dbg_msg(IN PCHAR message, ...)
{
	if(PASSIVE_LEVEL == KeGetCurrentIrql())
	{

		// TODO: dbg level in global struct
		// and corresponding modification in this 
		// function

		UCHAR buffer[UTDRV_DBGBUFFER_LEN] = {0};
		va_list list;
		LONG argCount;

		va_start(list, message);
		argCount = vsprintf(buffer, message, list);
		va_end(list);

		if(argCount)
		{
			KdPrint(("UtDrv> %s\n", buffer));
		}
	}
}

