#ifndef _ASM_GDT_H
#define _ASM_GDT_H

#include "libc/int.h"

#define GDT_IDX_NULL    0
#define GDT_IDX_KCODE   1
#define GDT_IDX_KDATA   2
#define GDT_IDX_UDATA   3
#define GDT_IDX_UCODE   4
#define GDT_IDX_TSS     5
#define GDT_ENTRY_COUNT 7

#define GDT_SELECTOR(idx, rpl) ((u16)(((idx) << 3) | (rpl)))
#define GDT_SEL_KCODE   GDT_SELECTOR(GDT_IDX_KCODE, 0)
#define GDT_SEL_KDATA   GDT_SELECTOR(GDT_IDX_KDATA, 0)
#define GDT_SEL_TSS     GDT_SELECTOR(GDT_IDX_TSS, 0)

#define GDT_ACC_PRESENT    0x80
#define GDT_ACC_DPL(n)     ((n) << 5)
#define GDT_ACC_S          0x10
#define GDT_ACC_EXEC       0x08
#define GDT_ACC_RW         0x02
#define GDT_ACC_ACCESSED   0x01
#define GDT_ACC_TSS_AVAIL  0x09

#define GDT_ACC_KCODE (GDT_ACC_PRESENT | GDT_ACC_DPL(0) | GDT_ACC_S | GDT_ACC_EXEC | GDT_ACC_RW | GDT_ACC_ACCESSED)
#define GDT_ACC_KDATA (GDT_ACC_PRESENT | GDT_ACC_DPL(0) | GDT_ACC_S | GDT_ACC_RW | GDT_ACC_ACCESSED)
#define GDT_ACC_UCODE (GDT_ACC_PRESENT | GDT_ACC_DPL(3) | GDT_ACC_S | GDT_ACC_EXEC | GDT_ACC_RW | GDT_ACC_ACCESSED)
#define GDT_ACC_UDATA (GDT_ACC_PRESENT | GDT_ACC_DPL(3) | GDT_ACC_S | GDT_ACC_RW | GDT_ACC_ACCESSED)
#define GDT_ACC_TSS   (GDT_ACC_PRESENT | GDT_ACC_DPL(0) | GDT_ACC_TSS_AVAIL)


#define GDT_FLAG_G  0x8
#define GDT_FLAG_L  0x2
#define GDT_FLAG_DB 0x4

#define GDT_FLAGS_CODE64   (GDT_FLAG_G | GDT_FLAG_L)
#define GDT_FLAGS_DATA     (GDT_FLAG_G | GDT_FLAG_DB)
#define GDT_FLAGS_SYSTEM   0

/*
 * Encoder macro for GDT entries
 */
#define GDT_DESC(base, limit, access, flags)           \
    ( ((u64)(limit)          & 0xFFFFULL)              \
    | (((u64)(base)        & 0xFFFFFFULL)  << 16)      \
    | (((u64)(access)          & 0xFFULL)  << 40)      \
    | ((((u64)(limit) >> 16)    & 0xFULL)  << 48)      \
    | (((u64)(flags)            & 0xFULL)  << 52)      \
    | ((((u64)(base) >> 24)    & 0xFFULL)  << 56) )

struct gdt_table {
    u64 entry[GDT_ENTRY_COUNT];
} __attribute__((aligned(16)));

struct gdt_ptr {
    u16 limit;
    u64 base;
} __attribute__((packed));

struct tss {
    u32 reserved0;
    u64 rsp[3];
    u64 reserved1;
    u64 ist[7];
    u64 reserved2;
    u16 reserved3;
    u16 iomap_base;
} __attribute__((packed));

#define TSS_IST_NMI     1
#define TSS_IST_DF      2
#define TSS_IST_MC      3

void init_gdt(struct gdt_table* gdt);
void set_gdt_tss(struct gdt_table* gdt, const struct tss* tss);

/*
 * Loads GDT to CPU
 */
static inline void load_gdt(const struct gdt_table* gdt){
    struct gdt_ptr p = {
        .limit = (u16)(GDT_ENTRY_COUNT * 8 - 1),
        .base = (u64)(uintn)gdt,
    };

    __asm__ volatile(
        "lgdt %[p]\n\t"
        "pushq %[cs]\n\t"
        "leaq 1f(%%rip), %%rax\n\t"
        "pushq %%rax\n\t"
        "lretq\n"
        "1:\n\t"
        "movw %[ds], %%ds\n\t"
        "movw %[ds], %%es\n\t"
        "movw   %[ds], %%ss\n\t"
        "xorl   %%eax, %%eax\n\t"
        "movw   %%ax, %%fs\n\t"
        "movw   %%ax, %%gs\n\t"
        :
        : [p]  "m"(p),
          [cs] "r"((u64)GDT_SEL_KCODE),
          [ds] "r"((u16)GDT_SEL_KDATA)
        : "rax", "memory"
    );
}

static inline void load_tss(u16 selector){
    __asm__ volatile("ltr %w0" : : "r"(selector) : "memory");
}

static inline void install_gdt(struct gdt_table* gdt, struct tss* tss){
    init_gdt(gdt);
    set_gdt_tss(gdt, tss);
    load_gdt(gdt);
    load_tss(GDT_SEL_TSS);
}

#endif // _ASM_GDT_H