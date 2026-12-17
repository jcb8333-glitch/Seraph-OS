#include "os/acpi.h"
#include "os/efi.h"
#include "os/efilib.h"
#include "boot.h"
#include <stddef.h>
#include "libc/string.h"


// Temporary helper to validate checksum
// Move to separate file for similar helpers later
static uint8_t tmp_sum(const uint8_t* buf, uint8_t len){
    uint8_t sum = 0;
    for (int i = 0; i < len; i++){
        sum += buf[i];
    }
    return sum;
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
int valid_rsdp(void* ptr){
    const uint8_t* bytes = (const uint8_t*) ptr;
    const srph_xsdp* xsdp = (const srph_xsdp*) ptr;

    if (memcmp(ptr, (void*)"RSD PTR ", 8) != 0) return 0;

    if (tmp_sum(bytes, sizeof(*xsdp)) != 0) return 0;

    if (xsdp->Revision >= 2){
        if (xsdp->Length < sizeof(*xsdp)) return 0;
        if (tmp_sum(bytes, sizeof(*xsdp)) != 0) return 0;
    }
    return 1;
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
