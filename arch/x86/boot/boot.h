/*
 * Header file for handling boot services once called by loader.
 * Specific services are defined in their own file.
 */
#ifndef _BOOT_H
#define _BOOT_H

#define STACK_SIZE 1024
#define BOOT_PARAMS_MAGIC 0x48505253u
#define BOOT_PARAMS_VERSION 1u
#define BOOT_FLAG_ID_MAPPED (1ULL << 0)
#define BOOT_FLAG_FRAMEBUFFER (1ULL << 1)

#include <stddef.h>
#include <os/efi.h>
#include <os/acpi.h>

extern EFI_SYSTEM_TABLE* sST;
extern EFI_BOOT_SERVICES* sBS;

typedef struct {
    UINT64 next;
    UINT64 prev;
} BootList;

static void list_init(BootList* head){
    head->next = head->prev = (UINT64)(uintptr_t)head;
}

static void list_append(BootList* head, BootList* node){
    BootList* tail = (BootList*)(uintptr_t)head->prev;
    node->next = (UINT64)(uintptr_t)head;
    node->prev = (UINT64)(uintptr_t)tail;
    tail->next = (UINT64)(uintptr_t)node;
    head->prev = (UINT64)(uintptr_t)node;
}

typedef enum {
    BOOT_MEM_FREE = 0,
    BOOT_MEM_RESERVED,
    BOOT_MEM_BAD,
    BOOT_MEM_ACPI_RECLAIM,
    BOOT_MEM_ACPI_NVS,
    BOOT_MEM_MMIO,
    BOOT_MEM_FIRMWARE_RUNTIME,
    BOOT_MEM_LOADER_DATA,
    BOOT_MEM_KERNEL,
    BOOT_MEM_MODULE,
    BOOT_MEM_PAGE_TABLES,
    BOOT_MEM_STACK
} BootMemoryType;

typedef struct {
    uint32_t    base;
    uint32_t    limit;
    uint8_t     access;
    uint8_t     flags;
} __attribute__((packed)) gdt_entry;

typedef struct {
    uint64_t    base;
    uint32_t    limit;
    uint8_t     access;
    uint8_t     flags;
} __attribute__((packed)) gdt_tss_entry;

struct gdt {
    gdt_entry       null_seg;
    gdt_entry       k_code_seg;
    gdt_entry       k_data_seg;
    gdt_entry       u_code_seg;
    gdt_entry       u_data_seg;
    gdt_tss_entry   tss;
} __attribute__((packed));
/*
 * This struct is how the data from the memory map is stored in the kernel.
 * BootList is used to form a doubly linked list where the nodes are a block
 * of memory. A memory block's previous and next blocks point to physical
 * addresses.
 */
typedef struct {
    BootList    link;
    UINT32      type;
    UINT32      _pad;
    UINT64      base_page;
    UINT64      page_count;
    UINT64      attr;
} BootMemoryDesc;

typedef struct {
    UINT32 magic;
    UINT32 majorVersion;
    UINT32 minorVersion;
    UINT32 size;
    UINT32 _reserved0;
    UINT64 flags;
} BootHeader;

typedef struct {
    EFI_TABLE_HEADER                Hdr;
    EFI_GET_TIME                    GetTime;
    EFI_SET_TIME                    SetTime;
    EFI_GET_WAKEUP_TIME             GetWakeupTime;
    EFI_SET_WAKEUP_TIME             SetWakeupTime;
    EFI_SET_VIRTUAL_ADDRESS_MAP     SetVirtualAddressMap;
    EFI_CONVERT_POINTER             ConvertPointer;
    EFI_GET_VARIABLE                GetVariable;
    EFI_GET_NEXT_VARIABLE_NAME      GetNextVariableName;
    EFI_SET_VARIABLE                SetVariable;
    EFI_GET_NEXT_HIGH_MONO_COUNT    GetNextHighMonoCount;
    EFI_RESET_SYSTEM                ResetSystem;
    EFI_UPDATE_CAPSULE              UpdateCapsule;
    EFI_QUERY_CAPSULE_CAPABILITIES  QueryCapsuleCapabilities;
    EFI_QUERY_VARIABLE_INFO         QueryVariableInfo;
} RuntimeServiceHandle;

typedef struct {
    srph_xsdp               rsdp;
    UINT64                  efi_sys_table;
    RuntimeServiceHandle    efi_runtime_services;
} FirmwareData;

typedef enum {
    BOOT_FB_NONE = 0,
    BOOT_FB_RGBX8,
    BOOT_FB_BGRX8,
    BOOT_FB_BITMASK
} BootFramebufFormat;

typedef struct {
    UINT64 base;
    UINT64 size;
    UINT32 width, height;
    UINT32 pitch;
    UINT32 bpp;
    UINT8  red_pos, red_size;
    UINT8  green_pos, green_size;
    UINT8  blue_pos, blue_size;
    UINT8  rsvd_pos, rsvd_size;
} BootFramebuffer;

typedef enum {
    GOP_BLACK = 0x00,
    GOP_WHITE = 0xFFFFFF,
    GOP_RED = 0xFF0000,
    GOP_GREEN = 0x00FF00,
    GOP_BLUE = 0x0000FF,
    GOP_YELLOW = 0xFFFF00,
    GOP_CYAN = 0x00FFFF,
    GOP_MAGENTA = 0xFF00FF,
    GOP_DARK_GRAY = 0x404040,
    GOP_LIGHT_GRAY = 0xB8B8B8
} efi_cmdline_color;

/*
 * Data in this struct is filled during boot services
 * and used to prepare for control to be passed to the
 * kernel.
 */
struct boot_param_block {
    BootHeader hdr;

    BootList memory_list;
    BootList module_list;
    UINT64 setup_data;
    UINT64 kernel_phys_addr;
    UINT64 kernel_vert_addr;

    UINT64 kernel_entry;
    UINT64 kernel_size;
    UINT64 pm14_phys;
    UINT64 stack_base;
    UINT64 stack_size;
    UINT64 cmdline;
    UINT32 cmdline_len;
    UINT32 _reserved1;
    FirmwareData firmwInfo;
    UINT64 loader_base;
    UINT64 loader_size;
    BootFramebuffer fb;
}__attribute__((packed));

// gop.c
EFI_STATUS gop_init(struct boot_param_block* params);

// log.c
void gop_test(void);
void init_boot_log(void);
void clear_console(void);
void boot_log(const char* str, EFI_STATUS status);
void boot_console_write(const char* msg);

// memory.c
extern UINTN EfiMapKey;
EFI_STATUS detect_memory(struct boot_param_block* params);

// acpi.c
EFI_STATUS init_acpi(struct boot_param_block* params, EFI_SYSTEM_TABLE* sys_table);

// gdt.c
void encode_gdt(uint8_t* target, struct GDT source);

#endif // _BOOT_H