
#ifndef _NTDEF_H_
#define _NTDEF_H_

//
// Cardinal Data Types [0 - 2**N-2)
//

typedef char CCHAR;          // winnt
typedef short CSHORT;
typedef ULONG CLONG;

typedef CCHAR *PCCHAR;
typedef CSHORT *PCSHORT;
typedef CLONG *PCLONG;

//
// Interrupt Request Level (IRQL)
//

typedef UCHAR KIRQL;
typedef KIRQL *PKIRQL;

//
// NLS basics (Locale and Language Ids)
//

typedef ULONG LCID;         // winnt
typedef PULONG PLCID;       // winnt
typedef USHORT LANGID;      // winnt

//
// This part is not in ddk. This was added to
// replace all pointers with PULONG
//

typedef LONG  NTSTATUS;
typedef ULONG_PTR PDEVICE_OBJECT;
typedef ULONG_PTR PDRIVER_OBJECT;
typedef ULONG_PTR PMDL;
//typedef ULONG ULONG_PTR;
typedef ULONG_PTR PKEVENT;
typedef ULONG_PTR PIO_APC_ROUTINE;
typedef ULONG_PTR PDRIVER_CANCEL;
typedef ULONG_PTR PETHREAD;
typedef ULONG_PTR PFILE_OBJECT;

#endif