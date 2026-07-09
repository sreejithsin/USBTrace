/***************************************************************************
*
* Copyright (C) 2004 SysNucleus
*
* NAME:
*	
*	read.c
*
* DESCRIPTION:
*
*	Handles IRP_MJ_CREATE/CLOSE
*
*
* HISTORY: 
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	Sep 12, 2004	-	1.0	-	Sreejith	-	Initial Version
*
****************************************************************************/

#include "precomp.h"

/*
DESCRIPTION:

  Handles IRP_MJ_CREATE

ARGUMENTS:

  [IN] deviceObject - Points to driver object

  [IN] irp		    - Points to IRP

RETURN:

  STATUS_SUCCESS
*/
NTSTATUS
utdrv_create(
			 IN PDEVICE_OBJECT deviceObject,
			 IN PIRP irp
			 )
{
	utdrv_dbgPrint(("utdrv_create:[enter]"));
	utdrv_dbgPrint(("utdrv_create:[argument] deviceObject = %X",
		deviceObject));
	utdrv_dbgPrint(("utdrv_create:[argument] irp = %X\n",
		irp));

	// Complete the IRP with STATUS_SUCCESS

	irp->IoStatus.Status = STATUS_SUCCESS;
	irp->IoStatus.Information = 0;
	IoCompleteRequest(irp, IO_NO_INCREMENT);

	utdrv_dbgPrint(("utdrv_create:[exit] Status = %X\n",
		STATUS_SUCCESS));

	return STATUS_SUCCESS;
}

/*
DESCRIPTION:

  Handles IRP_MJ_CLOSE

ARGUMENTS:

  [IN] deviceObject - Points to driver object

  [IN] irp		    - Points to IRP

RETURN:

  STATUS_SUCCESS
*/
NTSTATUS
utdrv_close(
			 IN PDEVICE_OBJECT deviceObject,
			 IN PIRP irp
			 )
{
	utdrv_dbgPrint(("utdrv_close:[enter]"));
	utdrv_dbgPrint(("utdrv_close:[argument] deviceObject = %X",
		deviceObject));
	utdrv_dbgPrint(("utdrv_close:[argument] irp = %X\n",
		irp));

	// DeInit

	utdrv_deInit();

	// Complete the IRP with STATUS_SUCCESS

	irp->IoStatus.Status = STATUS_SUCCESS;
	irp->IoStatus.Information = 0;
	IoCompleteRequest(irp, IO_NO_INCREMENT);

	utdrv_dbgPrint(("utdrv_close:[exit] Status = %X\n",
		STATUS_SUCCESS));

	return STATUS_SUCCESS;
}
