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

static EFI_STATUS get_current_mode(void){
    EFI_STATUS status;
    EFI_GRAPHICS_OUTPUT_PROTOCOL_INFORMATION* info;
    UINTN infoSize, numModes, nativeMode;

    status = gop->QueryMode(gop, 
        gop->Mode==NULL?0:gop->Mode->Mode, 
        &infoSize, info
    );
    if (status == EFI_NOT_STARTED) status = gop->SetMode(gop, 0);
    if (EFI_ERROR(status)){
        return status;
    } else {
        nativeMode = gop->Mode->Mode;
        numModes = gop->Mode->MaxMode;
    }
    return EFI_SUCCESS;
}



