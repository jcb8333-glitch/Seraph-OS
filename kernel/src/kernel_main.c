#include <asm/gdt.h>

static struct gdt_table bsp_gdt;
static struct tss       bsp_tss;
static u8 bsp_df_stack[4096];

void __attribute__((noreturn)) kernel_main(struct boot_param_block* params){
   
}