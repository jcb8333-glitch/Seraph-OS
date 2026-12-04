#include "os/efi.h"
#include "boot.h"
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

static int usable_mode(const EFI_GRAPHICS_OUTPUT_MODE_INFORMATION* i){
    return i->PixelFormat != PixelBltOnly && i->PixelFormat < PixelFormatMax;
}

static EFI_STATUS gop_start(void){
    EFI_STATUS status = sBS->LocateProtocol(&gop_guid, NULL, (void**)&gop);
    if (EFI_ERROR(status)) return status;

    if (gop->Mode == NULL || gop->Mode->Info == NULL){
        status = gop->SetMode(gop, 0);
    }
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

static EFI_STATUS choose_gop_mode(UINT32* best){
    UINT64 best_px = 0;
    *best = gop->Mode->Mode;

    for (int m = 0; m < gop->Mode->MaxMode; m++){
        EFI_GRAPHICS_OUTPUT_MODE_INFORMATION* info = NULL;
        UINTN size = 0;

        if (EFI_ERRORO(gop->QueryMode(gop, m, &size, &info))) continue;
        UINT64 px = (UINT64)info->HorizontalResolution * info->VerticalResolution;
        if (usable_mode(info) && px > best_px){
            best_px = px;
            *best = m;
        }
        sBS->FreePool(info);
    }
    return best_px ? EFI_SUCCESS : EFI_UNSUPPORTED;
}

EFI_STATUS gop_init(struct boot_param_block* params){
    EFI_STATUS status;
    UINT32 best;
    
    if ((status = gop_start()) != EFI_SUCCESS) return status;
    if ((status = choose_gop_mode(&best)) != EFI_SUCCESS) return status;
    
    if (best != gop->Mode->Mode && EFI_ERROR(status = gop->SetMode(gop, best)))
        return status;

    return EFI_SUCCESS;
}