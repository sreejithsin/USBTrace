
.data

;----------------------------------------
; Asm to C callback function pointers
;----------------------------------------

CR_Prolog 						dq	0
CR_ExFreePool					dq	0
Dispatch_Prolog					dq	0

IoCreateDevice_Epilog			dq	0
IofCallDriver_Epilog			dq	0
IofCallDriver_Prolog			dq	0
IofCompleteRequest_Prolog		dq	0

orgIoCreateDevice				dq	0
orgIofCallDriverAddress			dq	0
orgPoCallDriverAddress			dq	0
orgIofCompleteRequestAddress	dq	0

.code

;----------------------------------------
; Init function address of CR and Dispatch
;----------------------------------------
asmx64_SetCRAndDispatchFP PROC

	mov CR_Prolog, rcx
	mov CR_ExFreePool, rdx
	mov Dispatch_Prolog, r8
	ret

asmx64_SetCRAndDispatchFP ENDP

;----------------------------------------
; Init function address of Ioxxxx
;----------------------------------------
asmx64_SetIoXXFP PROC

	mov IoCreateDevice_Epilog, rcx
	mov IofCallDriver_Epilog, rdx
	mov IofCallDriver_Prolog, r8
	mov IofCompleteRequest_Prolog, r9
	ret

asmx64_SetIoXXFP ENDP

;----------------------------------------
; Init function address of IofCallDriverAddress
;----------------------------------------
asmx64_SetOrgIofCallDriverAddress PROC

	mov orgIofCallDriverAddress, rcx
	ret

asmx64_SetOrgIofCallDriverAddress ENDP

;----------------------------------------
; Init function address of PoCallDriverAddress
;----------------------------------------
asmx64_SetOrgPoCallDriverAddress PROC

	mov orgPoCallDriverAddress, rcx
	ret

asmx64_SetOrgPoCallDriverAddress ENDP

;----------------------------------------
; Init function address of IofCompleteRequestAddress
;----------------------------------------
asmx64_SetOrgIofCompleteRequestAddress PROC

	mov orgIofCompleteRequestAddress, rcx
	ret

asmx64_SetOrgIofCompleteRequestAddress ENDP

;----------------------------------------
; Init function address of IoCreateDevice
;----------------------------------------
asmx64_SetOrgIoCreateDevice PROC

	mov orgIoCreateDevice, rcx
	ret

asmx64_SetOrgIoCreateDevice ENDP

;----------------------------------------
; Push all general purpose regs and flags
;----------------------------------------
asmx64_PushAllRegFlags MACRO

	push rax
	push rbx
	push rcx
	push rdx
	push rdi
	push rsi
	push rbp
	push r8
	push r9
	push r10
	push r11
	push r12
	push r13
	push r14
	push r15 	; push all GP registers
	
	pushfq		; push RFLAGS register
	
ENDM


;----------------------------------------
; Pop all general purpose regs and flags
;----------------------------------------
asmx64_PopAllRegFlags MACRO

	popfq		; pop RGLAGS register
	
	pop r15		; pop all GP registers
	pop r14
	pop r13
	pop r12
	pop r11
	pop r10
	pop r9
	pop r8
	pop rbp
	pop rsi
	pop rdi
	pop rdx
	pop rcx
	pop rbx
	pop rax
	
ENDM

;----------------------------------------
; Completion Routine Proxy Prolog
;----------------------------------------
asmx64_CompletionRoutine_ProxyProlog PROC

	;-------------------------------------------------------
	; Logging Section
	;-------------------------------------------------------
	
	; Save rbp

	push rbp

	; Make rbp point to current
	; stack pointer

	mov rbp, rsp

	; Save regs and flags
	
	asmx64_PushAllRegFlags		
	
	; Call logging function
	
	sub rsp, 20h
	call CR_Prolog
	add rsp, 20h
	
	; Restore regs and flags

	asmx64_PopAllRegFlags		
	
	; Restore rbp

	pop rbp

	;-------------------------------------------------------
	; This section will restore the original context and
	; make the call to the original CompletionRoutine
	;-------------------------------------------------------
	
	; Save rbp

	push rbp
	
	; Make rbp point to current 
	; stack pointer

	mov rbp, rsp

	; Allocate space for storing
	; CompletionRoutine Address & OrgContext Address

	sub rsp, 10h

	; Save regs & flags

	asmx64_PushAllRegFlags		

	; Point rax to context

	mov rax, r8

	; Point rbx to context->orgCompletionRoutine
	
	mov rbx, [rax+8h]

	; Save CompletionRoutine Address
	; in the next stack location
	; (just like a local variable in
	;  a function)

	mov [rbp-8h], rbx

	; Restore orginal context
	; context = context->orgContext

	mov rbx, [rax+0h]
	mov [rbp-10h], rbx

	; Free new context (allocated from IofCallDriver_Prolog)

	mov rcx, rax
	
	sub rsp, 20h
	call CR_ExFreePool
	add rsp, 20h
	
	; Restore regs & flags

	asmx64_PopAllRegFlags	
	
	; Copy orginal context
	; address to r8
	
	mov r8, [rbp-10h]	
	
	; Copy orginal CompletionRoutine
	; address to rax

	mov rax, [rbp-8h]
	
	; Free space allocated for
	; CompletionRoutine Address & Context Address

	add rsp, 10h
	
	; Restore rbp

	pop rbp

	; Jump to orginal CompletionRoutine

	jmp rax
	
asmx64_CompletionRoutine_ProxyProlog ENDP

;----------------------------------------
; IoCreateDevice Proxy Epilog
;----------------------------------------
asmx64_IoCreateDevice_ProxyEpilog PROC

	mov rbp, rsp

	; Save regs and flags

	asmx64_PushAllRegFlags

	; [ebp+30h] contains address of 'address of device_object'
	; (PDEVICE_OBJECT *)
	;
	; EAX contains the return value 
	; from IoCreateDevice. Push EAX
	; to recieve return status
	; as argument in Epilog
	
	mov rcx, [rbp+30h]
	mov rdx, rax

	sub rsp, 20h
	call IoCreateDevice_Epilog
	add rsp, 20h

	; Restore regs and flags

	asmx64_PopAllRegFlags

	; Clean stack upto RIP

	add rsp, 40h ; (3 Arguments in stack + 4 register params + 1 padding) * 8
				 ; (padding is done for alining rip to 16 byte boundaries)

	; Restore rbp orginally pushed from 
	; IoCreateDevice_ProxyProlog

	pop rbp

	ret
	
asmx64_IoCreateDevice_ProxyEpilog ENDP

;----------------------------------------
; IoCreateDevice Proxy Prolog
;----------------------------------------
asmx64_IoCreateDevice_ProxyProlog PROC

	; save rbp

	push rbp

	; Make rbp point to current 
	; stack pointer

	mov rbp, rsp
	
	; Push arguments in stack again
	; (7 arguments = 38h bytes + 8h bytes padding = 40h bytes)

	mov rax, [rbp+48h] ; 
	push rax
	mov rax, [rbp+40h] ; 
	push rax
	mov rax, [rbp+38h] ; 
	push rax
	mov rax, [rbp+30h] ; 
	push rax
	mov rax, [rbp+28h] ; 
	push rax
	mov rax, [rbp+20h] ; 
	push rax
	mov rax, [rbp+18h] ; 
	push rax
	mov rax, [rbp+10h] ; 
	push rax

	; Make space for register parameters for ProxyEpilog
	
	;sub rsp, 20h

	; Push address of IoCreateDevice_ProxyEpilog 
	; as return RIP. So control transfers to 
	; IoCreateDevice_ProxyEpilog on return from
	; nt!IoCreateDevice

	mov rax, asmx64_IoCreateDevice_ProxyEpilog
	push rax
	
	; Jmp to the real IoCreateDevice

	jmp qword ptr orgIoCreateDevice

asmx64_IoCreateDevice_ProxyProlog ENDP

;----------------------------------------
; IofCallDriver Proxy Epilog
;----------------------------------------
asmx64_IofCallDriver_ProxyEpilog PROC

    push rbp

	mov rbp, rsp

	; Save regs and flags

	asmx64_PushAllRegFlags

	; Setup arguments for IofCallDriver_Epilog
	; [ebp+28h] contains address of IOCALLDRV_INFO
	; eax contains the return NTSTATUS code
	
	mov rcx, [rbp+28h]
	mov rdx, rax
	
	sub rsp, 28h
	call IofCallDriver_Epilog
	add rsp, 28h

	; Restore regs and flags

	asmx64_PopAllRegFlags

	pop rbp

	; Free space allocated for
	; storing IOCALLDRV_INFO address & register parameters

	add rsp, 28h

	ret

asmx64_IofCallDriver_ProxyEpilog ENDP

;----------------------------------------
; IofCallDriver Proxy Prolog
;----------------------------------------
asmx64_IofCallDriver_ProxyProlog PROC

	; Save rbp

	push rbp
	
	; Make rbp point to current 
	; stack pointer

	mov rbp, rsp

	; Allocate space for storing
	; IOCALLDRV_INFO Address

	sub rsp, 8h
	
	; Save regs and flags

	asmx64_PushAllRegFlags		

	sub rsp, 28h
	call IofCallDriver_Prolog
	add rsp, 28h

	; Save IOCALLDRV_INFO Address
	; in the stack location
	; (just like a local variable in
	;  a function)

	mov [rbp-8h], rax
	
	; Restore regs and flags

	asmx64_PopAllRegFlags

	; Copy IOCALLDRV_INFO address
	; address to rax

	mov rax, [rbp-8h]
	
	; Free stack space allocated for
	; storing IOCALLDRV_INFO Address

	add rsp, 8h
	
	; Restore rbp

	pop rbp

	; Push IOCALLDRV_INFO address
	; To be made available  
	; to IofCallDriver_ProxyEpilog

	push rax
	
	; Make space for register(4) parameters in stack
	
	sub rsp, 20h

	; Push address of ProxyEpilog so that
	; IP returns to ProxyEpilog after ret
	; from IofCallDriver

	mov rax, asmx64_IofCallDriver_ProxyEpilog
	push rax
	
	; Jmp to the real IofCallDriver

	jmp qword ptr orgIofCallDriverAddress
	
asmx64_IofCallDriver_ProxyProlog ENDP

;----------------------------------------
; PoCallDriver Proxy Epilog
;----------------------------------------
asmx64_PoCallDriver_ProxyEpilog PROC

	push rbp

	mov rbp, rsp

	; Save regs and flags

	asmx64_PushAllRegFlags

	; [rbp+28h] contains address of IOCALLDRV_INFO
	; rax contains the return NTSTATUS code

	mov rcx, [rbp+28h]
	mov rdx, rax
	
	sub rsp, 28h
	call IofCallDriver_Epilog
	add rsp, 28h

	; Restore regs and flags

	asmx64_PopAllRegFlags
	
	pop rbp

	; Free space allocated for
	; storing IOCALLDRV_INFO address & register parameters

	add rsp, 28h

	ret

asmx64_PoCallDriver_ProxyEpilog ENDP

;----------------------------------------
; PoCallDriver Proxy Prolog
;----------------------------------------
asmx64_PoCallDriver_ProxyProlog PROC

	; Save rbp

	push rbp
	
	; Make rbp point to current 
	; stack pointer

	mov rbp, rsp

	; Allocate space for storing
	; IOCALLDRV_INFO Address

	sub rsp, 8h
	
	; Save regs and flags
	
	asmx64_PushAllRegFlags

	; Setup arguments 

	sub rsp, 28h
	call IofCallDriver_Prolog
	add rsp, 28h

	; Save IOCALLDRV_INFO Address
	; in the stack location
	; (just like a local variable in
	;  a function)

	mov [rbp-8h], rax
	
	; Restore regs and flags

	asmx64_PopAllRegFlags

	; Copy IOCALLDRV_INFO address
	; address to eax

	mov rax, [rbp-8h]
	
	; Free stack space allocated for
	; storing IOCALLDRV_INFO Address

	add rsp, 8h
	
	; Restore rbp
	
	pop rbp
	
	; Push IOCALLDRV_INFO address
	; To be made available  
	; to IofCallDriver_ProxyEpilog

	push rax
	
	; Make space for register(4) parameters in stack
	
	sub rsp, 20h	

	; Push address of ProxyEpilog so that
	; IP returns to ProxyEpilog after ret
	; from PoCallDriver

	mov rax, asmx64_PoCallDriver_ProxyEpilog
	push rax
	
	; Jmp to the real PoCallDriver

	jmp qword ptr orgPoCallDriverAddress

asmx64_PoCallDriver_ProxyProlog ENDP

;----------------------------------------
; IofCompleteRequest Proxy Prolog
;----------------------------------------
asmx64_IofCompleteRequest_ProxyProlog PROC

	; Save regs and flags
	
	asmx64_PushAllRegFlags

	sub rsp, 28h
	call IofCompleteRequest_Prolog
	add rsp, 28h

	; Restore regs and flags

	asmx64_PopAllRegFlags

	; Jmp to real IofCompleteRequest
	
	jmp qword ptr orgIofCompleteRequestAddress

asmx64_IofCompleteRequest_ProxyProlog ENDP

;----------------------------------------
; Dispatch Proxy Prolog
;----------------------------------------
asmx64_Dispatch_ProxyProlog PROC

	; Save rbp

	push rbp

	; Make rbp point to current
	; stack pointer

	mov rbp, rsp

	; Allocate space for storing
	; orginal DispatchRoutine Address

	sub rsp, 8h
	
	; Save regs and flags
	
	asmx64_PushAllRegFlags

	; Call logging function
	
	sub rsp, 28h
	call Dispatch_Prolog
	add rsp, 28h

	; Save org DispatchRoutine Address
	; in the stack location
	; (just like a local variable in
	;  a function)

	mov [rbp-8h], rax
	
	; Restore regs and flags

	asmx64_PopAllRegFlags

	; Copy orginal DispatchRoutine
	; address to rax

	mov rax, [rbp-8h]
	
	; Free stack space allocated for
	; DispatchRoutine Address

	add rsp, 8h
	
	; Restore rbp

	pop rbp

	; Jump to orginal DispatchRoutine

	jmp rax

asmx64_Dispatch_ProxyProlog ENDP

END