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
