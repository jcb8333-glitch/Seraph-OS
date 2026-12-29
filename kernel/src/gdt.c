#include <asm/gdt.h>

/*
 * Encode entries for the GDT. Macros are used to evaluate at compile time
 * so build fails on invalid flag or macro to prevent protential errors
 * encoding during boot.
 */
#define KCODE_DESC GDT_DESC(0, 0xFFFFF, GDT_ACC_KCODE, GDT_FLAGS_CODE64)
#define KDATA_DESC GDT_DESC(0, 0xFFFFF, GDT_ACC_KDATA, GDT_FLAGS_DATA)
#define UCODE_DESC GDT_DESC(0, 0xFFFFF, GDT_ACC_UCODE, GDT_FLAGS_CODE64)
#define UDATA_DESC GDT_DESC(0, 0xFFFFF, GDT_ACC_UDATA, GDT_FLAGS_DATA)

_Static_assert(KCODE_DESC == 0x00AF9B000000FFFFULL, "kernel code descriptor");
_Static_assert(KDATA_DESC == 0x00CF93000000FFFFULL, "kernel data descriptor");
_Static_assert(UCODE_DESC == 0x00AFFB000000FFFFULL, "user code descriptor");
_Static_assert(UDATA_DESC == 0x00CFF3000000FFFFULL, "user data descriptor");

_Static_assert(sizeof(struct tss) == 104, "TSS must be 104 bytes");
_Static_assert(sizeof(struct gdt_table) >= GDT_ENTRY_COUNT * 8, "GDT must hold every descriptor");
_Static_assert(sizeof(struct gdt_ptr) == 10, "GDTR operand must be 10 bytes");

void init_gdt(struct gdt_table* gdt){
    gdt->entry[GDT_IDX_NULL] = 0;
    gdt->entry[GDT_IDX_KCODE] = KCODE_DESC;
    gdt->entry[GDT_IDX_KDATA] = KDATA_DESC;
    gdt->entry[GDT_IDX_UDATA] = UDATA_DESC;
    gdt->entry[GDT_IDX_UCODE] = UCODE_DESC;
    gdt->entry[GDT_IDX_TSS]   = 0;
    gdt->entry[GDT_IDX_TSS+1] = 0;
}

void init_tss(struct tss* tss, u64 kstack_top){
    *tss = (struct tss){0};
    tss->rsp[0] = kstack_top;
    tss->iomap_base = (u16)sizeof(*tss);
}

int set_tss_ist(struct tss* tss, unsigned ist_index, u64 stack_top){
    if (ist_index < 1 || ist_index > 7) return -1;
    tss->ist[ist_index-1] = stack_top;
    return 0; 
}

void set_gdt_tss(struct gdt_table* gdt, const struct tss* tss){
    u64 base = (u64)(uintn)tss;
    
    gdt->entry[GDT_IDX_TSS] = GDT_DESC(base, sizeof(*tss)-1, GDT_ACC_TSS, GDT_FLAGS_SYSTEM);
    gdt->entry[GDT_IDX_TSS+1] = base >> 32;
}