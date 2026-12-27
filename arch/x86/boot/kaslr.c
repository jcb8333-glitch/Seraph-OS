#include "boot.h"
#include <libc/int.h>
#include <stdbool.h>
#include <cpuid.h>

/**
 * Segments of memory are represented by mem_vector with start being the first
 * memory address at that segment and size being the number of bytes of that segment
 * 
 */

#define KASLR_ALIGN     0x200000ULL
#define KASLR_PHYS_MIN  0x1000000ULL
#define KASLR_PHYS_MAX  0x100000000ULL
#define PAGE_SIZE       4096ULL
#define PAGE_RND_UP(x, a)  (((x) + (a) - 1) & ~((a) - 1))
#define MAX_TRIES 128

struct mem_vector {
    u64 start;
    u64 size;
}

#define MEM_AVOID_MAX
static struct mem_vector mem_avoid[MEM_AVOID_MAX];
static u32 avoid_count;

static bool add_avoid(u64 start, u64 size){
    if (size == 0) return true;
    if (avoid_count){
        struct mem_vector* last = &mem_avoid[avoid_count - 1];
        if (last->start + last->size == start){
            last->size += size;
            return true;
        }
    }
    if (avoid_count == MEM_AVOID_MAX) return false;

    mem_avoid[avoid_count].start = start;
    mem_avoid[avoid_count].size = size;
    avoid_count++;
    return true;
}

static void init_mem_avoid(const void* in, u64 in_size, const struct boot_param_block* out){
    avoid_count = 0;

}

static bool mem_is_clear(u64* addr, u64 size){
    for (u32 i = 0; i < mem_avoid_count; i++){
        if (*addr < mem_avoid[i].start + mem_avoid[i].size && mem_avoid[i].start < *addr + size){
            return false
        }
    }
    return true
}

struct efi_rng_protocol;
typedef EFI_STATUS (EFIAPI* efi_get_rng)(
    struct efi_rng_protocol* self, EFI_GUID* algorithm,
    UINTN length, u8* out);

struct efi_rng_protocol {
    void*       GetInfo;
    efi_get_rng GetRNG;
};

static bool rdrand32(u32* out){
    u32 a = 1, b, c = 0, d;
    __asm__ volatile("cpuid" : "+a"(a), "=b"(b), "+c"(c), "=d"(d));
    if (!(c & (1u << 30))) return false;

    for (int i = 0; i < 10; i++){
        u8 ok;
        __asm__ volatile("rdrand %0; setc %1" : "=r"(*out), "=qm"(ok) :: "cc");
        if (ok) return true;
    }
    return false;
}

static u32 get_boot_seed(){
    EFI_GUID rng_guid = {0x3152bca5, 0xeade, 0x433d, {0x86, 0x2e, 0xc0, 0x1c, 0xdc, 0x29, 0x1f, 0x44}};
    struct efi_rng_protocol* rng = NULL;
    u32 seed = 0;

    if (!EFI_ERROR(sBS->LocateProtocol(&rng_guid, NULL, (void**)&rng)) &&
        !EFI_ERROR(rng->GetRNG(rng, NULL, sizeof(seed), (u8*)&seed))) return seed;
    
    if (rdrand32(&seed)) return seed;
}

static const BootMemoryDesc* first_desc(const struct boot_param_block* p){
    return (const BootMemoryDesc*)(uintptr_t)p->memory_list.next;
}

static const BootMemoryDesc* next_desc(const BootMemoryDesc* d){
    return (const BootMemoryDesc*)(uintptr_t)d->link.next;
}

static bool is_end(const struct boot_param_block* p, const BootMemoryDesc* d){
    return (u64)(uintptr_t)d == (u64)(uintptr_t)&p->memory_list;
}

static u64 segment_slots(const BootMemoryDesc* d, u64 size, u64* first){
    if (d->type != BOOT_MEM_FREE) return 0;
    u64 start = d->base_page * PAGE_SIZE;
    u64 end = start + size * PAGE_SIZE;
    if (start < KASLR_PHYS_MIN) start = KASLR_PHYS_MIN;
    if (end > KASLR_PHYS_MAX) end = KASLR_PHYS_MAX;

    start = PAGE_RND_UP(start, KASLR_ALIGN);
    if (start >= end || end - start < size) return 0;

    *first = start;
    return (end - start - size) / KASLR_ALIGN + 1;
}

// Replace with more specialized method rather
static u64 find_random_phys_addr(u64* state){
    u64 z = (*state += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}


static u64 find_target_addr(const struct boot_param_block* boot_params, u64 size, u32 seed){
    u64 total = 0, first, state = seed;


    for (const BootMemoryDesc* d = first_desc(boot_params); !is_end(boot_params, d); d=next_desc(d)){
        total += segment_slots(d, size, first);
    }
    if (total == 0) return 0;

    for (int i = 0; i < MAX_TRIES; i++){
        u64 pick = find_random_phys_addr(&state) % total;
        for (const BootMemoryDesc* d = first_desc(boot_params); d != is_end(boot_params, d); d=next_desc(d)){
            u64 slots = segment_slots(d, size, &first);
            if (pick < slots){
                u64 addr = first + pick * KASLR_ALIGN;
                if (mem_is_clear(&addr, size)) return addr;
                break;
            }
        }
        pick -= slots;
    }
    return 0;
}

static u64 locate_addr(struct boot_param_block* boot_params,
            u64 size, 
            u64 target, 
            u64* addr, 
            void* image, 
            u64 image_size)
{
    EFI_PHYSICAL_ADDRESS phys = target;
    EFI_STATUS status = sBS->AllocatePages(allocateAddress, 
        SrphKernelMemory, 
        PAGE_RND_UP(size, PAGE_SIZE) / PAGE_SIZE, 
        &phys);
        if (EFI_ERROR(status)) return status;

    memset((VOID*)(uintptr_t)phys, 0, size);
    memcpy((VOID*)(uintptr_t)phys, image, image_size);
    boot_params->kernel_phys_addr = phys;
    boot_params->kernel_size = size;
    *addr = phys;
    return EFI_SUCCESS;
}

EFI_STATUS kaslr_load(struct boot_param_block* params, const void* image, u64 image_size, u64 mem_size){
    if (!params || !image || image_size > mem_size || mem_size > KASLR_PHYS_MAX) return EFI_INVALID_PARAMETER;

    EFI_STATUS status;
    u64 num_pages = PAGE_RND_UP(mem_size, KASLR_ALIGN);
    u32 seed = get_boot_seed();

    status = init_mem_avoid(image, image_size, params);

    u64 target = find_target_addr(params, num_pages, seed);
    if (target == 0) return EFI_OUT_OF_RESOURCES;

    u64 addr = 0;
    return locate_addr(params, num_pages, target, &addr, image, image_size);
}   