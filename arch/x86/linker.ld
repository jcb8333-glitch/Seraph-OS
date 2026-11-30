OUTPUT_FORMAT(efi64-x86-64)
OUTPUT_ARCH(i386:x86-64)
ENTRY(efi64_entry)

SECTIONS
{
    . = 0x100000;

    .text ALIGN(0x1000) :
    {
        KEEP(*(.boot))
        *(.text)
        *(.text.*)
    }

    .rodata ALIGN(0x1000) :
    {
        *(.rodata)
        *(.rodata.*)
    }

    .data ALIGN(0x1000) :
    {
        *(.data)
        *(.data.*)
    }

    .bss ALIGN(0x1000) :
    {
        *(COMMON)
        *(.bss)
        *(.bss.*)
    }

    . = ALIGN(0x1000);
    _kernel_end = .;

    /DISCARD/ :
    {
        *(.comment)
        *(.note*)
        *(.eh_frame*)
    }
}