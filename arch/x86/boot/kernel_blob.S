    .section .rdata, "dr"
    .balign 16
    .globl kernel_image_start
    .globl kernel_image_end
kernel_image_start:
    .incbin "kernel.bin"
kernel_image_end: