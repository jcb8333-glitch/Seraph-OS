OUTPUT_FORMAT(elf64-x86-64)
OUTPUT_ARCH(i386:x86-64)
ENTRY(_start)
 
SECTIONS
{
    . = 0;
 
    .text : {
        KEEP(*(.text.entry))
        *(.text .text.*)
    }
    .rodata ALIGN(4K) : { *(.rodata .rodata.*) }
    .data   ALIGN(4K) : { *(.data .data.*) *(.got .got.plt) }
    .rela.dyn         : { *(.rela .rela.*) }
    .bss    ALIGN(16) : {
        *(.bss .bss.*)
        *(COMMON)
        . = ALIGN(16);
    }
    _kernel_end = .;
 
    /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}

ASSERT(SIZEOF(.rela.dyn) == 0, "kernel has absolute relocations")