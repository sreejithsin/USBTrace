#ifndef _PRECOMP_H
#define _PRECOMP_H

//
// Conditional compilation flag for NT DDK and XP DDK
//
// _XP_DDK must be defined for compiling with XP DDK
// _XP_DDK must not be defined for compiling with NT DDK
//

#define _XP_DDK 

#include <wdm.h>
#include <stdio.h>
#include <stdarg.h>
#include <initguid.h>

#ifdef _XP_DDK
	#include <usb.h>
#endif

#ifndef _XP_DDK
	#include <usbdi.h>
#endif

#include <usbioctl.h>

#include "queue.h"
#include "ioctl.h"
#include "UtDrv.h"
#include "Debug.h"

#ifdef _WIN64
	#include "AsmRoutines.h"
#endif

#endif