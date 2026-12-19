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

struct gdt_table {
    u64 entry[GDT_ENTRY_COUNT];
} __attribute__((aligned(16)));

struct gdt_ptr {
    u16 limit;
    u64 base;
} __attribute__((packed));

struct tss64 {
    u32 reserved0;
    u64 rsp[3];
    u64 reserved1;
    u64 ist[7];
    u64 reserved2;
    u16 reserved3;
    u16 iomap_base;
} __attribute__((packed));

#endif // _ASM_GDT_H