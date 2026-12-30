
_start:
    cli
    cld
    leaq    kstack_top(%rip), %rsp
    xorl    %ebp, %ebp
    call    kernel_main
1:  cli
    hlt
    jmp     1b

    .section .bss
    .balign 16
kstack_bottom:
    .skip   16384
kstack_top:

    .section .note.GNU-stack, "", @progbits