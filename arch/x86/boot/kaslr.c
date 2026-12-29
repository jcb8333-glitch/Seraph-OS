#include "boot.h"
#include <libc/int.h>
#include <libc/string.h>
#include <stdbool.h>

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
};

struct slot_area {
    u64 addr;
    u64 num;
};

#define MAX_SLOT_AREA 100
static struct slot_area slot_areas[MAX_SLOT_AREA];
u64 slot_count;
u64 slot_max;

#define MEM_AVOID_MAX
static struct mem_vector mem_avoid[MEM_AVOID_MAX];
static u32 avoid_count;

static bool find_first_overlap(u64 start, u64 end, struct mem_vector* hit){
    bool found = false;

    for (u32 i = 0; i < avoid_count; i++){
        const struct mem_vector* v = &mem_avoid[i];
        if (v->size == 0 || v->start >= end || v->start + v->size <= start){
            continue;
        }
        if (!found || v->start < hit->start){
            *hit = *v;
            found = true;
        }
    }
    return found;
}

static void init_mem_avoid(const void* in, u64 in_size, const struct boot_param_block* out){
    avoid_count = 0;

}

struct efi_rng_protocol;
typedef EFI_STATUS (EFIAPI* efi_get_rng)(
    struct efi_rng_protocol* self, EFI_GUID* algorithm, UINTN length, u8* out);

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

static u64 rdtsc(void){
    u32 lo, hi;
    __asm__ volatile("rdtsc" : "=a"(lo), "=d"(hi));
    return ((u64)hi << 32) | lo;
}

static u32 get_boot_entropy(){
    EFI_GUID rng_guid = {0x3152bca5, 0xeade, 0x433d, {0x86, 0x2e, 0xc0, 0x1c, 0xdc, 0x29, 0x1f, 0x44}};
    struct efi_rng_protocol* rng = NULL;
    u64 entropy = 0, raw = 0;
    bool strong = false;
    u32 hw;

    if (!EFI_ERROR(sBS->LocateProtocol(&rng_guid, NULL, (void**)&rng)) &&
        !EFI_ERROR(rng->GetRNG(rng, NULL, sizeof(raw), (u8*)&raw))){
            entropy ^= raw;
            strong = true;
        }
    if (rdrand32(&hw)){ entropy ^= (u64)raw; strong = true; }
    if (rdrand32(&hw)){ entropy ^= (u64)raw << 32; strong = true; }

    return entropy ^ rdtsc();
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

static u64 rotate_xor(u64 hash, u64 n){
    return ((hash >> 7) | (hash << 57)) ^ n;
}

static u64 mix_entropy(const struct boot_param_block* params, u64 entropy){
    for (const BootMemoryDesc* d = first_desc(params); !is_end(params, d); d = next_desc(d)){
        entropy = rotate_xor(entropy, d->base_page);
        entropy = rotate_xor(entropy, d->page_count);
    }

    unsigned __int128 prod = (unsigned __int128)entropy * 0x5d6008cbf3848dd3ULL;
    return (u64)prod + (u64)(prod >> 64);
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

static void store_slot_area(u64 start, u64 end, u64 size){
    if (start >= end || end - start < size) return;
    if (slot_count == MAX_SLOT_AREA) return;
 
    u64 num = (end - start - size) / KASLR_ALIGN + 1;
    slot_areas[slot_count].addr = start;
    slot_areas[slot_count].num  = num;
    slot_count++;
    slot_max += num;
}

static void process_mem_regions(u64 start, u64 end, u64 size){
    if (start < KASLR_PHYS_MIN) start = KASLR_PHYS_MIN;
    if (end > KASLR_PHYS_MAX) end = KASLR_PHYS_MAX;
    start = PAGE_RND_UP(start, KASLR_ALIGN);

    while (start < end){
        struct mem_vector hit;
        if (!find_first_overlap(start, end, &hit)){
            store_slot_area(start, end, size);
            return;
        }
        if (hit.start > start){
            store_slot_area(start, hit.start, size);
        }
        start = PAGE_RND_UP(hit.start + hit.size, KASLR_ALIGN);
    }
}

static u64 fetch_slots_from_random(u64 rand){
    if (slot_max == 0) return 0;

    u64 slot = rand % slot_max;
    for (u32 i = 0; i < slot_count; i++){
        if (slot < slot_areas[i].num)
            return slot_areas[i].addr + slot * KASLR_ALIGN;
        slot -= slot_areas[i].num;
    }
    return 0;
}

static u64 find_random_phys_addr(const struct boot_param_block* params, u64 size, u64 entropy){
    slot_count = 0;
    slot_max = 0;

    for (const BootMemoryDesc* d = first_desc(params); !is_end(params, d); d = next_desc(d)){
        if (d->type != BOOT_MEM_FREE) continue;
        u64 start = d->base_page * PAGE_SIZE;
        process_mem_regions(start, start + d->page_count * PAGE_SIZE, size);
    }
    return fetch_slots_from_random(mix_entropy(params, entropy));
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

EFI_STATUS kaslr_load(struct boot_param_block* params, const void* image, UINT64 image_size, UINT64 mem_size){
    if (!params || !image || image_size > mem_size || mem_size > KASLR_PHYS_MAX) 
        return EFI_INVALID_PARAMETER;

    u64 num_pages = PAGE_RND_UP(mem_size, KASLR_ALIGN);
    u64 entropy = get_boot_entropy();

    u64 target = find_random_phys_addr(params, num_pages, entropy);
    if (target == 0) return EFI_OUT_OF_RESOURCES;

    u64 addr = 0;
    return locate_addr(params, num_pages, target, &addr, image, image_size);
}   