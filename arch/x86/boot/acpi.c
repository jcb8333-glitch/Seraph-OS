#include "os/acpi.h"
#include "os/efi.h"
#include "os/efilib.h"
#include <stddef.h>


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

    for (int i = 0; i < sys_table->numTableEntries; i++){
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
int valid_xsdp(void* ptr){
    const uint8_t* bytes = (const uint8_t*) ptr;
    const struct srph_xsdp* a = (const struct srph_xsdp*) ptr;

    if (a->Revision >= 2){
        if (a->Length < sizeof(*a)) return 0;
        if (tmp_sum(bytes, sizeof(*a)) != 0){
            return 0;
        }
    }

    if (tmp_sum(bytes, sizeof(*a)) != 0){
        return 0;
    }
    return 1;
}

