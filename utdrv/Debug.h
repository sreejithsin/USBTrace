#ifndef _DEBUG_H
#define _DEBUG_H

// Comment this flag to disable debug messages

//#define UTDRV_DEBUG_ENABLE

#define UTDRV_DBGBUFFER_LEN 1000

#ifdef UTDRV_DEBUG_ENABLE
	#define utdrv_dbgPrint(msg)	dbg_msg msg
#else
	#define utdrv_dbgPrint(msg)
#endif


VOID dbg_msg(IN PCHAR message, ...);

#endif