/* Windows x64 bridge for the verified route-6 case. GPL-3.0. */
.intel_syntax noprefix
.text
.globl selector_bridge
selector_bridge:
    cmp r15d, -1
    je finish
    cmp r15d, dword ptr [rip + speaker_group_id]
    jne finish
    sub rsp, 0x20
    mov ecx, r15d
    vaddss xmm1, xmm6, xmm6
    mov r8, rdi
    xor r9d, r9d
    call qword ptr [rip + send_fn]
    mov ecx, dword ptr [rip + tv_group_id]
    cmp ecx, -1
    je restore
    /* Keep the fallback to the main output if the audio stream is not ready,
       the controller speaker is disabled, or the user requests duplication. */
    cmp dword ptr [rip + route_on], 0
    je tv_send
    cmp dword ptr [rip + output_mode], 0
    jne tv_send
    lock inc dword ptr [rip + tv_suppressed]
    jmp restore
tv_send:
    lock inc dword ptr [rip + tv_sent]
    vmovaps xmm1, xmm6
    lea r8, [rsp + 0x70]
    mov r9, rdi
    call qword ptr [rip + pan_fn]
restore:
    add rsp, 0x20
finish:
    jmp qword ptr [rip + case_fn]

/* Original instruction followed by guarded parameter routing. Flags preserved. */
.globl radio_bridge
radio_bridge:
    mov word ptr [r12 + 0x382], ax
    pushfq
    lock inc dword ptr [rip + radio_seen]
    cmp dword ptr [rip + police_scanner], 0
    je radio_finish
    cmp dword ptr [rip + route_on], 0
    je radio_finish
    mov byte ptr [r12 + 0x394], 6
    lock inc dword ptr [rip + radio_redirected]
radio_finish:
    popfq
    jmp qword ptr [rip + radio_return]
