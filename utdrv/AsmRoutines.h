
#ifndef _ASMROUTINES_H
#define _ASMROUTINES_H

#define DUMMY_ASM_BLOCK() _asm{}

//-------------------------------------------------
// asm64 API (proxy) prolog and epilog interfaces
//-------------------------------------------------

extern void asmx64_CompletionRoutine_ProxyProlog();

extern void asmx64_IoCreateDevice_ProxyEpilog();

extern void asmx64_IoCreateDevice_ProxyProlog();

extern void asmx64_IofCallDriver_ProxyEpilog();

extern void asmx64_IofCallDriver_ProxyProlog();

extern void asmx64_PoCallDriver_ProxyEpilog();

extern void asmx64_PoCallDriver_ProxyProlog();

extern void asmx64_IofCompleteRequest_ProxyProlog();

extern void asmx64_Dispatch_ProxyProlog();

//-------------------------------------------------
// Routines to set function pointers to asm64 code
//-------------------------------------------------

extern void asmx64_SetCRAndDispatchFP(PVOID fp_CR_Prolog, PVOID fp_CR_ExFreePool,
									  PVOID fp_Dispatch_Prolog);

extern void asmx64_SetIoXXFP(PVOID fp_IoCreateDevice_Epilog, 
							 PVOID fp_IofCallDriver_Epilog,
							 PVOID fp_IofCallDriver_Prolog, 
							 PVOID fp_IofCompleteRequest_Prolog);


extern void asmx64_SetOrgIofCallDriverAddress(PVOID fp_orgIofCallDriverAddress);
extern void asmx64_SetOrgPoCallDriverAddress(PVOID fp_orgPoCallDriverAddress);
extern void asmx64_SetOrgIofCompleteRequestAddress(PVOID fp_orgIofCompleteRequestAddress);

extern void asmx64_SetOrgIoCreateDevice(PVOID fp_orgIoCreateDevice);

#endif