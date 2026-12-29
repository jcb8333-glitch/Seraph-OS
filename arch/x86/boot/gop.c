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

/**
 * Checks for continguous memory for a channel.
 * returns false when a hole is found in the buffer.
 */
static int mask_to_channel(UINT32 mask, UINT8* pos, UINT8* size){
    if (mask == 0){*pos = 0; *size = 0; return 1;}
    UINT32 px = (UINT32)__builtin_ctz(mask);
    UINT32 run = mask >> px;
    if (run & (run + 1)) return 0;
    *pos = (UINT8)px;
    *size = (UINT8)__builtin_popcount(run);
    return 1;
}

static EFI_STATUS gop_start(void){
    EFI_STATUS status = sBS->LocateProtocol(&gop_guid, NULL, (void**)&gop);
    if (EFI_ERROR(status)) return status;

    if (gop->Mode == NULL || gop->Mode->Info == NULL){
        status = gop->SetMode(gop, 0);
    }
    return status;
}

// The following are unused for the time
/*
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

    for (uint32_t i = 0; i < *numModes; i++){
        status = gop->QueryMode(gop, i, &infoSize, &info);
        if (EFI_ERROR(status)) return status;
    }
    return EFI_SUCCESS;
}
*/

static EFI_STATUS choose_gop_mode(UINT32* best){
    UINT64 best_px = 0;
    *best = gop->Mode->Mode;

    for (UINT32 m = 0; m < gop->Mode->MaxMode; m++){
        EFI_GRAPHICS_OUTPUT_MODE_INFORMATION* info = NULL;
        UINTN size = 0;

        if (EFI_ERROR(gop->QueryMode(gop, m, &size, &info))) continue;
        UINT64 px = (UINT64)info->HorizontalResolution * info->VerticalResolution;
        if (usable_mode(info) && px > best_px){
            best_px = px;
            *best = m;
        }
        sBS->FreePool(info);
    }
    return best_px ? EFI_SUCCESS : EFI_UNSUPPORTED;
}

static EFI_STATUS gop_fill_fb(BootFramebuffer* fb){
    const EFI_GRAPHICS_OUTPUT_MODE_INFORMATION* inf = gop->Mode->Info;

    switch (inf->PixelFormat){
        case PixelRedGreenBlueReserved8BitPerColor:
            fb->red_pos = 0;
            fb->green_pos = 8;
            fb->blue_pos = 16;
            fb->rsvd_pos = 24;
            fb->red_size =
            fb->green_size =
            fb->blue_size =
            fb->rsvd_size = 8;
            break;
        case PixelBlueGreenRedReserved8BitPerColor:
            fb->red_pos = 16;
            fb->green_pos = 8;
            fb->blue_pos = 0;
            fb->rsvd_pos = 24;
            fb->red_size =
            fb->green_size =
            fb->blue_size =
            fb->rsvd_size = 8;
            break;
        case PixelBitMask:
            if (!mask_to_channel(inf->PixelInformation.RedMask, &fb->red_pos, &fb->red_size) ||
                !mask_to_channel(inf->PixelInformation.BlueMask, &fb->blue_pos, &fb->blue_size) ||
                !mask_to_channel(inf->PixelInformation.GreenMask, &fb->green_pos, &fb->green_size) ||
                !mask_to_channel(inf->PixelInformation.ReservedMask, &fb->rsvd_pos, &fb->rsvd_size))
                    return EFI_UNSUPPORTED;
        default:
            return EFI_UNSUPPORTED;

        UINT32 end = 0;
        UINT32 e[4] = {fb->red_pos + fb->red_size,
                       fb->blue_pos + fb->blue_size,
                       fb->green_pos + fb->green_size,
                       fb->rsvd_pos + fb->rsvd_size
        };
        for (int i = 0; i < 4; i++) if (e[i] > end) end = e[i];

        fb->base = gop->Mode->FrameBufferBase;
        fb->pitch = inf->PixelPerScanLine * 4;
        fb->size = gop->Mode->FrameBufferSize;
        fb->width = inf->HorizontalResolution;
        fb->height = inf->VerticalResolution;
        fb->bpp = (end+7) & ~7u;
        return EFI_SUCCESS;
    }
}

EFI_STATUS gop_init(struct boot_param_block* params){
    EFI_STATUS status;
    UINT32 best;
    
    if ((status = gop_start()) != EFI_SUCCESS) return status;
    if ((status = choose_gop_mode(&best)) != EFI_SUCCESS) return status;

    if (best != gop->Mode->Mode && EFI_ERROR(status = gop->SetMode(gop, best)))
        return status;

    status = gop_fill_fb(&params->fb);
    if (!EFI_ERROR(status)) params->hdr.flags |= BOOT_FLAG_FRAMEBUFFER;
    return EFI_SUCCESS;
}