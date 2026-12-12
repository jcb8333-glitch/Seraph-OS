#ifndef _ACPI_H
#define _ACPI_H

#include <stdint.h>
#include "os/types.h"

struct srph_xsdp {
    char Signature[8];
    uint8_t Checksum;
    char OEMID[6];
    uint8_t Revision;
    uint32_t RsdtAddress;
    uint32_t Length;
    uint64_t XsdtAddress;
    uint8_t ExtendedChecksum;
    uint8_t reserved[3];
}__attribute__((packed));

#endif // _ACPI_H