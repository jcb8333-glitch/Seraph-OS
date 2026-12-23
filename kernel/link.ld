ENTRY(kernel_main)

KERNEL_VMA = 0xFFFFFFFF80000000;

SECTIONS
{
    . = KERNEL_VMA;
    . = KERNEL_VMA + 1M;
    _kernel;

    .text : AT(ADDR(.text) - KERNEL_VMA)
    .text ALIGN(4K) :
    {
        _code = .;
        *(.text)
        *(.rodata*)
        . = ALIGN(4096);
        *(.text .text.*)
    }

    .data : AT(ADDR(.data) - KERNEL_VMA)
    .rodata ALIGN(4K) :
    {
        _data = .;
        *(.data)
        . = ALIGN(4096);
        *(.rodata .rodata.*)
    }

    .eh_frame : AT(ADDR(.eh_frame) - KERNEL_VMA)
    .data ALIGN(4K) :
    {
        _ehframe = .;
        *(.eh_frame)
        . = ALIGN(4096);
        *(.data .data*)
    }

    .bss : AT(ADDR(.bss) - KERNEL_VMA)
    .bss ALIGN(4K) :
    {
        _bss = .;
        *(.bss)

        *(COMMON)
        . = ALIGN(4096);
        *(.bss .bss.*)
    }

    _end = .;
    . = ALIGN(4K);
    _kernel_end = .;

    /DISCARD/ :
    {
        *(.comment)
        *(.note*)
        *(.eh_frame*)
    }
}