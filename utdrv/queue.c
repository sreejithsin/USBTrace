/***************************************************************************
*
* Copyright (C) 2004-2011 SysNucleus
*
* NAME:
*	
*	queue.c
*
* DESCRIPTION:
*
*	Queue Implementation
*
*
* HISTORY: 
****************************************************************************
*	Date			Version		Author			Changes
****************************************************************************
*
*	Oct 22, 2004	-	1.0	-	Sreejith	-	Initial Version
*
*	Mar 21, 2007	-	2.0	-	Sreejith	-	Modified utdrv_peekQueueDataSize
*												to get data size of n number of
*												packets in the queue
*
*	Dec 15, 2011	-	2.2	-	Sreejith	-	Modified utdrv_peekQueueDataSize to
*												limit peek only by queue size and not
*												by packet count
*
****************************************************************************/

#include "precomp.h"

/*
DESCRIPTION:

  Initializes Queue

ARGUMENTS:

  [IN] queue	- Points to the Queue

RETURN:

  VOID
*/
VOID 
utdrv_initQ(
			IN PQUEUE queue
			)
{
	utdrv_dbgPrint(("utdrv_initQ:[enter]"));
	utdrv_dbgPrint(("utdrv_initQ:[argument] queue = %X\n",
		queue));

	ASSERTMSG("queue cannot be NULL", queue);
	
	queue->head = NULL;
	queue->tail = NULL;
	
	utdrv_dbgPrint(("utdrv_initQ:[exit]\n"));
}

/*
DESCRIPTION:

  Queue Addition

ARGUMENTS:

  [IN] queue	- Points to the Queue

  [IN] data		- Points to the data 

  [IN] len		- Data length

RETURN:

  NTSTATUS code
*/
NTSTATUS
utdrv_pushQ(
			IN PQUEUE queue, 
			IN PVOID data, 
			IN ULONG len
			)
{
	NTSTATUS status = STATUS_SUCCESS;
	Q_NODE *newNode = NULL;
	
	utdrv_dbgPrint(("utdrv_PushQ:[enter]"));
	utdrv_dbgPrint(("utdrv_PushQ:[argument] queue = %X",
		queue));
	utdrv_dbgPrint(("utdrv_PushQ:[argument] data = %X",
		data));
	utdrv_dbgPrint(("utdrv_PushQ:[argument] len = %X\n",
		len));

	ASSERTMSG("queue cannot be NULL", queue);
	ASSERTMSG("data cannot be NULL", data);
	ASSERTMSG("len cannot be zero", len);
	
	do
	{
		// Allocate memory for newNode

		newNode = ExAllocatePoolWithTag(NonPagedPool, 
			sizeof(Q_NODE),
			UTDRV_TAG);

		if(NULL == newNode)
		{
			utdrv_dbgPrint(("utdrv_PushQ:[Error] \
				ExAllocatePoolWithTag(newNode) failed"));

			status = STATUS_INSUFFICIENT_RESOURCES;
			break;
		}

		// Initialize newNode

		newNode->data = data;
		newNode->dataLen = len;
		newNode->next = NULL;

		// Check if the queue is empty

		if(NULL == queue->head)
		{
			// This is the first node
			// of the queue

			queue->head = newNode;
			queue->tail = newNode;
		}
		else
		{

			// Add newNode to the end of
			// the queue

			(queue->tail)->next = newNode;

			queue->tail = newNode;
		}

	}while(FALSE);
	
	utdrv_dbgPrint(("utdrv_PushQ:[exit] status = %X\n",
		status));

	return status;
}

/*
DESCRIPTION:

  Queue Deletion

ARGUMENTS:

  [IN] queue	- Points to the Queue

  [OUT] data	- Points to the address of data 

  [OUT] len		- Points to data length

RETURN:

  NTSTATUS
*/
NTSTATUS
utdrv_popQ(
		   IN PQUEUE queue,
		   OUT PVOID *data,
		   OUT PULONG len
		   )
{
	NTSTATUS status = STATUS_SUCCESS;
	PQ_NODE temp = NULL;

	utdrv_dbgPrint(("utdrv_PopQ:[enter]"));
	utdrv_dbgPrint(("utdrv_PopQ:[argument] queue = %X",
		queue));
	utdrv_dbgPrint(("utdrv_PopQ:[argument] data = %X",
		data));
	utdrv_dbgPrint(("utdrv_PopQ:[argument] len = %X\n",
		len));

	ASSERTMSG("queue cannot be NULL", queue);

	do
	{
		if(NULL == queue->head)
		{
			utdrv_dbgPrint(("utdrv_PopQ:[Error] \
				Queue empty"));

			*data = NULL;
			*len = -1;
			
			status = STATUS_UNSUCCESSFUL;
			break;
		}

		// Get data

		temp = queue->head;

		*data = temp->data;
		*len = temp->dataLen;

		// Advance queue head

		queue->head = (queue->head)->next;

		// If queue empty

		if(NULL == queue->head)
		{
			queue->tail = NULL;
		}

		// Free queue node

		ExFreePool(temp);

	}while(FALSE);
	
	utdrv_dbgPrint(("utdrv_PopQ:[exit] status = %X\n",
		status));
	
	return status;
}


/*
DESCRIPTION:

  Checks if queue is empty

ARGUMENTS:

  [IN] queue	- Points to the Queue

RETURN:

  BOOLEAN
*/
BOOLEAN
utdrv_isQueueEmpty(
				   IN PQUEUE queue
				   )
{
	BOOLEAN retVal;

	utdrv_dbgPrint(("utdrv_isQueueEmpty:[enter]"));
	utdrv_dbgPrint(("utdrv_isQueueEmpty:[argument] queue = %X\n",
		queue));
	
	retVal = (queue->head)? FALSE:TRUE;
	
	utdrv_dbgPrint(("utdrv_isQueueEmpty:[exit] retVal = %X\n",
		retVal));

	return retVal;
}

/*
DESCRIPTION:

  Get size of available data in the queue 
  (Note: less than UTDRV_MAX_LOGDATA_CHUNK 
  packets are considered)

ARGUMENTS:

  [IN] queue			- Points to the Queue

  [IN][OUT] numPackets	- Points to number of packets

NOTE:

  If numPackets eq 0:
  Function will return the size of the available data 
  in the queue. numPackets is updated to available
  packet count.

  If numPackets ne 0:
  Function will return the size of data contained in
  <numPackets> packets. numPackets not updated.
  Used for validating buffer size for a given number of
  packets

RETURN:

  [OUT] dataLen
*/
ULONG
utdrv_peekQueueDataSize(
				   IN PQUEUE queue,
				   IN OUT PUSHORT numPackets
				  )
{
	ULONG dataLen = 0;
	PQ_NODE qNode = queue->head;
	USHORT i = 0, packetLimit = *numPackets;

	utdrv_dbgPrint(("utdrv_peekDataSize:[enter]"));
	utdrv_dbgPrint(("utdrv_peekDataSize:[argument] queue = %X\n",
		queue));

	while(qNode)
	{
		// Add packet length
		dataLen += qNode->dataLen;
		
		// Inc packet count
		i++;

		// Check packet limit
		if((packetLimit != 0) && (i >= packetLimit))
		{
			// This condition is checked when this function
			// is called from GET_LOG_DATA IOCTL. To get the
			// data size corresponding to given number of packets
			break;
		}

		// Check data limit
		if(dataLen > UTDRV_MAX_LOGDATA_CHUNK_SIZE)
		{
			break;
		}

		// Advance
		qNode = qNode->next;
	}

	if(0 == *numPackets)
	{
		*numPackets = i;
	}

	utdrv_dbgPrint(("utdrv_peekDataSize:[exit] dataLen = %X\n",
		dataLen));

	return dataLen;
}
