/*
 * Detect memory on boot. Initialize stack and heap.
 */

#include "boot.h"
#include "libc/string.h"

#define PAGE_SIZE      4096ULL
#define MMAP_SLACK     16

/**
 * Gets a raw memory map and builds a linked list holding 
 * memory descriptors as data. GetMemoryMap() is called 
 * twice to first get the space needed to store the raw map
 * and second is to get the actual descriptor array.
 */
EFI_STATUS detect_memory(struct boot_param_block* params){
    EFI_STATUS status;
    UINTN count, raw_cap, block_cap;

    UINTN EfiMemoryMapSize          = 0;
    UINTN EfiDescriptorSize         = 0;
    UINT32 EfiDescriptorV           = 0;
    UINTN EfiMapKey                 = 0;
    EFI_MEMORY_DESCRIPTOR* raw_map  = NULL;

    status = sBS->GetMemoryMap(
        &EfiMemoryMapSize,
        NULL,
        &EfiMapKey,
        &EfiDescriptorSize,
        &EfiDescriptorV
    );
    if (status != EFI_BUFFER_TOO_SMALL) return EFI_LOAD_ERROR;

    status = sBS->AllocatePool(
        EfiLoaderData,
        EfiMemoryMapSize,
        (VOID**)&raw_map
    );

    status = sBS->GetMemoryMap(
        &EfiMemoryMapSize,
        raw_map,
        &EfiMapKey,
        &EfiDescriptorSize,
        &EfiDescriptorV
    );
    if (EFI_ERROR(status)) return status;

    if (params == NULL) return EFI_INVALID_PARAMETER;
    if (EfiDescriptorSize == 0) return EFI_NOT_READY;
    list_init(&params->memory_list);

    raw_cap = EfiMemoryMapSize + EfiDescriptorSize * MMAP_SLACK;
    block_cap = raw_cap / EfiDescriptorSize;

    count = EfiMemoryMapSize / EfiDescriptorSize;
    if (count > block_cap) return EFI_OUT_OF_RESOURCES;

    for (UINTN i = 0; i < count; i++){
        EFI_MEMORY_DESCRIPTOR* d =
            (EFI_MEMORY_DESCRIPTOR*)(raw_map + i * EfiDescriptorSize);
        BootMemoryDesc* b = &raw_map[i];

        b->type = convert_type(d->type);
        b->_pad = 0;
        b->base_page = d->physicalStart / PAGE_SIZE;
        b->page_count = d->numPages;
        b->attr = d->attribute;
        list_append(&params->memory_list, &b->link);
    }

    return EFI_SUCCESS;
}

void mem_free(unsigned long size, unsigned long addr){
    unsigned long nr_pages;
    if (!size) return;

    nr_pages = 0; // TODO: round up(size, alloc align) / page size
    // EFI_FREE_PAGES(addr, nr_pages);
}