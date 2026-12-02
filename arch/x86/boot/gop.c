#include "os/efi.h"
#include <stddef.h>

enum efi_cmdline_opt {
    EFI_CMDLINE_NONE,
    EFI_CMDLINE_MODE_NUM,
    EFI_CMDLINE_RES,
    EFI_CMDLINE_AUTO,
    EFI_CMDLINE_LIST
};

extern EFI_BOOT_SERVICES* sBS;

EFI_GUID gop_guid = EFI_GRAPHICS_OUTPUT_PROTOCOL_GUID;
EFI_GRAPHICS_OUTPUT_PROTOCOL* gop;

static EFI_STATUS locate_gop(void){
    EFI_STATUS status;

    status = sBS->LocateProtocol(&gop_guid, NULL, (void**)&gop);
    return status;
}

static EFI_STATUS get_current_mode(UINT32* nativeMode, UINT32* numModes){
    EFI_STATUS status;
    EFI_GRAPHICS_OUTPUT_MODE_INFORMATION* info = NULL;
    UINTN infoSize = 0;

    status = gop->QueryMode(gop, gop->Mode ? gop->Mode->Mode : 0, &infoSize, &info);
    if (status == EFI_NOT_STARTED){
        status = gop->SetMode(gop, 0);
        if (!EFI_ERROR(status)){
            status = gop->QueryMode(gop, gop->Mode->Mode, &infoSize, &info);
        }
    }

    if (EFI_ERROR(status)) return status;
    *nativeMode = gop->Mode->Mode;
    *numModes = gop->Mode->MaxMode;
    return EFI_SUCCESS;
}

static EFI_STATUS get_modes(UINT32* numModes){
    EFI_STATUS status;
    EFI_GRAPHICS_OUTPUT_MODE_INFORMATION* info = NULL;
    UINTN infoSize = 0;

    for (int i = 0; i < numModes; i++){
        status = gop->QueryMode(gop, i, &infoSize, &info);
        if (EFI_ERROR(status)) return status;
    }
    return EFI_SUCCESS;
}

static EFI_STATUS set_mode(UINT32 mode){
    EFI_STATUS status;

    status = gop->SetMode(gop, mode);
    if (EFI_ERROR(status)){
        return status;
    }
    return EFI_SUCCESS;
}

