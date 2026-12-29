/*
 * Detect memory on boot. Initialize stack and heap.
 */

#include "boot.h"
#include "libc/string.h"

#define PAGE_SIZE      4096ULL
#define MMAP_SLACK     8
UINTN mem_map_key = 0;

static UINT32 convert_type(UINT32 efi_type){
    if (efi_type == (UINT32)SrphKernelMemory) return BOOT_MEM_KERNEL;

    switch (efi_type){
        case SrphKernelMemory:           return  BOOT_MEM_KERNEL;
        case EfiLoaderCode:
        case EfiLoaderData:              return BOOT_MEM_LOADER_DATA;
        case EfiBootServicesCode:
        case EfiBootServicesData:        return BOOT_MEM_BOOT_SERVICES;
        case EfiConventionalMemory:      return BOOT_MEM_FREE;
        case EfiRuntimeServicesCode:
        case EfiRuntimeServicesData:     return BOOT_MEM_FIRMWARE_RUNTIME;
        case EfiACPIReclaimMemory:       return BOOT_MEM_ACPI_RECLAIM;
        case EfiACPIMemoryNVS:           return BOOT_MEM_ACPI_NVS;
        case EfiMemoryMappedIO:
        case EfiMemoryMappedIOPortSpace: return BOOT_MEM_MMIO;
        case EfiUnusableMemory:          return BOOT_MEM_BAD;
        default:                         return BOOT_MEM_RESERVED;
    }
}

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

/**
 * Gets a raw memory map and builds a linked list holding 
 * memory descriptors as data. GetMemoryMap() is called 
 * twice to first get the space needed to store the raw map
 * and second is to get the actual descriptor array.
 * 
 * Linked list is used so addresses can be tracked across non-contiguous memory.
 */
EFI_STATUS detect_memory(struct boot_param_block* params, UINTN* map_key){
    if (params == NULL) return EFI_INVALID_PARAMETER;

    EFI_STATUS status;
    UINTN map_size = 0, desc_size = 0;
    UINT32 desc_ver = 0;
    EFI_MEMORY_DESCRIPTOR* raw_map = NULL;
    BootMemoryDesc* out = NULL;

    status = sBS->GetMemoryMap(&map_size, NULL, map_key, &desc_size, &desc_ver);
    if (status != EFI_BUFFER_TOO_SMALL) return EFI_LOAD_ERROR;
    if (desc_size < sizeof(EFI_MEMORY_DESCRIPTOR)) return EFI_UNSUPPORTED;

    if (desc_size == 0) return EFI_UNSUPPORTED;
    UINTN raw_cap = map_size + desc_size * MMAP_SLACK;
    UINTN block_cap = raw_cap / desc_size;

    status = sBS->AllocatePool(
        EfiLoaderData, 
        raw_cap, 
        (VOID**)&raw_map);
    if (EFI_ERROR(status)) return status;
    status = sBS->AllocatePool(
        EfiLoaderData, 
        block_cap * sizeof(BootMemoryDesc), 
        (VOID**)&out
    );
    if (EFI_ERROR(status)) return status;

    map_size = raw_cap;
    status = sBS->GetMemoryMap(&map_size, raw_map, map_key, &desc_size, &desc_ver);
    if (EFI_ERROR(status)) return status;

    UINTN count = map_size / desc_size;
    if (count > block_cap) return EFI_OUT_OF_RESOURCES;
    if (desc_size == 0) return EFI_NOT_READY;
    
    list_init(&params->memory_list);
    for (UINTN i = 0; i < count; i++){
        EFI_MEMORY_DESCRIPTOR* d =
            (EFI_MEMORY_DESCRIPTOR*)((UINT8*)raw_map + i * desc_size);
        BootMemoryDesc* b = &out[i];

        b->type = convert_type(d->type);
        b->_pad = 0;
        b->base_page = d->physicalStart / PAGE_SIZE;
        b->page_count = d->numPages;
        b->attr = d->attribute;
        list_append(&params->memory_list, &b->link);
    }
    return EFI_SUCCESS;
}