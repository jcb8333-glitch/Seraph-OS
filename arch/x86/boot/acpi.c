#include "os/acpi.h"
#include "os/efi.h"
#include "os/efilib.h"
#include "boot.h"
#include <stddef.h>
#include <stdbool.h>
#include "libc/string.h"


static bool checksum_valid(const UINT8* bytes, size_t len) {
    UINT8 sum = 0;
    for (size_t i = 0; i < len; i++) {
        sum += bytes[i];
    }
    return sum == 0;
}

// Finds RSDP 2.0 from UEFI firmware. Uses 1.0 as fallback
void* find_rsdp(EFI_SYSTEM_TABLE* sys_table){
    void* fallb = NULL;
    EFI_CONFIG_TABLE* entry = NULL;

    for (UINTN i = 0; i < sys_table->numTableEntries; i++){
        entry = &sys_table->configTable[i];
        if (efi_guid_eq(&entry->vendorGUID, &acpi_20_guid)){
            return entry->vendorTable;
        }
        if (efi_guid_eq(&entry->vendorGUID, &acpi_10_guid)){
            fallb = entry->vendorTable;
        }
    }
    return fallb;
}

// Validate XSDP checksum
bool valid_rsdp(void* ptr){
    const UINT8* bytes = (const UINT8*) ptr;
    const srph_rsdp* rsdp = (const srph_rsdp*) ptr;

    if (memcmp(ptr, (void*)"RSD PTR ", 8) != 0) return false;

    if (!checksum_valid(bytes, sizeof(srph_rsdp))) return false;
    if (rsdp->Revision >= 2) {
        const srph_xsdp* xsdp = (const srph_xsdp*)rsdp;
        if (xsdp->Length < sizeof(srph_xsdp)) {
            return false;
        }
        if (!checksum_valid(bytes, xsdp->Length)) {
            return false;
        }
    }
    
    return true;
}

EFI_STATUS init_acpi(struct boot_param_block* params, EFI_SYSTEM_TABLE* sys_table){
    void* rsdp = find_rsdp(sys_table);
    if (rsdp == NULL || !valid_rsdp(rsdp)) return EFI_NOT_FOUND;

    if (((const srph_rsdp*)rsdp)->Revision >= 2){
        params->firmwInfo.rsdp = *(srph_xsdp*)rsdp;
    } else {
        memcpy(&params->firmwInfo.rsdp, rsdp, sizeof(srph_rsdp));
    }
    return EFI_SUCCESS;
}
