/**
 * EFI helper definitions
 */

#ifndef _EFI_LIB_H
#define _EFI_LIB_H

#include <libc/int.h>

typedef struct {
    struct {
        u8 ei_mag0;
        u8 ei_mag1;
        u8 ei_mag2;
        u8 ei_mag3;
        u8 ei_class;
        u8 ei_data;
        u8 ei_version;
        u8 ei_osabi;
        u8 ei_abiversion;
        u8 ei_pad[7];
    } e_ident;

    u16 e_type;
    u16 e_machine;
    u32 e_version;
    u64 e_entry;
    u64 e_phoff;
    u64 e_shoff;
    u32 e_flags;
    u16 e_ehsize;
    u16 e_phentsize;
    u16 e_phnum;
    u16 e_shentsize;
    u16 e_shnum;
    u16 e_shstrndx;
} ELF_Header_64;


int efi_guid_eq(const EFI_GUID* a, const EFI_GUID* b){
    for (int i = 0; i < 8; i++){
        if (a->data4[i] != b->data4[i]){
            return 0;
        }
    }
    return (a->data1 == b->data1) && (a->data2 == b->data2) && (a->data3 == b->data3);
}

#endif // _EFI_LIB_H
