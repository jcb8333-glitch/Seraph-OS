#include "boot.h"
#include <libc/int.h>
#include <stdbool.h>
#include <cpuid.h>

/**
 * Segments of memory are represented by mem_vector with start being the first
 * memory address at that segment and size being the number of bytes of that segment
 * 
 */

#define KASLR_ALIGN 0x200000ULL
#define PAGE_SIZE 4096ULL
#define PAGE_RND_UP(x, a)  (((x) + (a) - 1) & ~((a) - 1))

struct mem_vector {
    u64 start;
    u64 size;
}

#define MEM_AVOID_MAX
static struct mem_vector mem_avoid[MEM_AVOID_MAX];

static void init_mem_avoid(const void* in, u64 in_size, const struct boot_param_block* out){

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

static u64 find_target_addr(const struct boot_param_block* boot_params, u64 size, u32 seed){

    for (const BootMemoryDesc* d = first)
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