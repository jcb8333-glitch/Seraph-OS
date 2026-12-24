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

struct mem_vector {
    u64 start;
    u64 size;
}

#define MEM_AVOID_MAX
static struct mem_vector mem_avoid[MEM_AVOID_MAX];

static bool mem_is_clear(u64* addr, u64 size){
    for (u32 i = 0; i < mem_avoid_count; i++){
        if (*addr < mem_avoid[i].start + mem_avoid[i].size && mem_avoid[i].start < *addr + size){
            return false
        }
    }
    return true
}

static u32 boot_seed(){

}

static void mem_avoid(u32 in, u32 in_size, u32 out){

}

static u64 find_target_addr(const struct boot_param_block* boot_params, u64 size, u32 seed){

    for (const BootMemoryDesc* d = first)
}

static u64 locate_addr(struct boot_param_block* boot_params, 
            u64 target, 
            u64* addr, 
            void* image, 
            u64 image_size)
{
    EFI_PHYSICAL_ADDRESS phys = target;
}