/**
 * EFI helper definitions
 */

#ifndef _EFI_LIB_H
#define _EFI_LIB_H

int efi_guid_eq(const EFI_GUID* a, const EFI_GUID* b){
    for (int i = 0; i < 8; i++){
        if (a->data4[i] != b->data4[i]){
            return 0;
        }
    }
    return (a->data1 == b->data1) && (a->data2 == b->data2) && (a->data3 == b->data3);
}

#endif // _EFI_LIB_H
