
#ifndef _QUEUE_H_
#define _QUEUE_H_

//--------------------------
// Queue node
//--------------------------

typedef struct _Q_NODE
{
	// Data

	PVOID data;
	ULONG dataLen;

	// Points to next
	// node in queue
	
	struct _Q_NODE *next;

}Q_NODE, *PQ_NODE;

//--------------------------
// Queue struct
//--------------------------

typedef struct _QUEUE
{
	// Points to the 
	// first node in 
	// the queue

	PQ_NODE head;

	// Points to the 
	// last node in
	// the queue

	PQ_NODE tail;

}QUEUE, *PQUEUE;

//-------------------------
// Queue operations
//-------------------------

VOID 
utdrv_initQ(
			IN PQUEUE queue
			);

NTSTATUS
utdrv_pushQ(
			IN PQUEUE queue, 
			IN PVOID data, 
			IN ULONG len
			);

NTSTATUS
utdrv_popQ(
		   IN PQUEUE queue,
		   OUT PVOID data,
		   OUT PULONG len
		   );

BOOLEAN
utdrv_isQueueEmpty(
				   IN PQUEUE queue
				   );

ULONG
utdrv_peekQueueDataSize(
						IN PQUEUE queue,
						IN OUT PUSHORT numPackets
						);

#endif