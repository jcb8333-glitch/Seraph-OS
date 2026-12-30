#include <asm/gdt.h>
#include <os/font.h>
#include "../../arch/x86/boot/boot.h"

#define TEXT_SCALE 4u

static struct gdt_table bsp_gdt;
static struct tss       bsp_tss;
static u8 bsp_df_stack[4096];


static void __attribute__((noreturn)) halt(void){
    for (;;){
        __asm__ volatile("cli; hlt");
    }
}

__attribute__((noreturn)) void kernel_main(struct boot_param_block* params){
    if (!params || params->hdr.magic != BOOT_PARAMS_MAGIC ||
        params->hdr.majorVersion != BOOT_PARAMS_VERSION ||
        params->hdr.size != sizeof(*params) ||
        !(params->hdr.flags & BOOT_FLAG_FRAMEBUFFER))
        halt();
 
    // Add kernel stuff here

    halt();
}