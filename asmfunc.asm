section .data
; This kernel does not need any static data.

section .text
bits 64
default rel

global distance_asm

distance_asm:
    ; Windows x64 arguments:
    ; ECX = n, RDX = X1, R8 = X2, R9 = Y1
    ; [RSP + 40] = Y2, [RSP + 48] = Z

    test ecx, ecx
    jle .done

    mov r10, [rsp + 40]
    mov r11, [rsp + 48]
    xor eax, eax                  ; i = 0

.loop:
    movsd xmm0, [rdx + rax * 8]   ; X1[i]
    subsd xmm0, [r8 + rax * 8]    ; X1[i] - X2[i]
    mulsd xmm0, xmm0              ; dx * dx

    movsd xmm1, [r9 + rax * 8]    ; Y1[i]
    subsd xmm1, [r10 + rax * 8]   ; Y1[i] - Y2[i]
    mulsd xmm1, xmm1              ; dy * dy

    addsd xmm0, xmm1              ; dx * dx + dy * dy
    sqrtsd xmm0, xmm0             ; Euclidean distance
    movsd [r11 + rax * 8], xmm0   ; Z[i]

    inc eax
    cmp eax, ecx
    jl .loop

.done:
    ret