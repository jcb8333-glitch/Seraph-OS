#ifndef _ACPI_H
#define _ACPI_H

#include <stdint.h>
#include "os/types.h"

struct srph_xsdt_header {
    char Signature[4];
    uint32_t Length;
    uint8_t Revision;
    uint8_t Checksum;
    char OEMID[6];
    char OEMTableID[8];
    uint32_t OEMRevision;
    uint32_t CreatorID;
    uint32_t CreatorRevision;
}__attribute__((packed));

struct srph_xsdt {
    struct srph_xsdt_header hdr;
    uint64_t entries[];
}__attribute__((packed));

bool do_checksum(srph_xsdt_header* hdr){
    unsigned char sum = 0;
    for (int i = 0; i < hdr->Length; i++){
        sum += ((char *) hdr)[i];
    }
    return sum == 0;
}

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