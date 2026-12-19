#include "boot.h"
#include "asm/boot_io.h"
#include "libc/string.h"

EFI_SYSTEM_TABLE* sST = NULL;
EFI_BOOT_SERVICES* sBS = NULL;
struct port_io_ops p_io_ops;
struct boot_param_block boot_params __attribute__((aligned(16)));


/**
 * The following is a debug function to halt booting
 */
static void __attribute__((noreturn)) halt_boot(void){
    for (;;){
        __asm__ volatile("cli; hlt");
    }
}

static void init_boot_params(EFI_HANDLE image, EFI_SYSTEM_TABLE* gST){
    
    memset(&boot_params, 0x0, sizeof(boot_params));

    boot_params.hdr.magic = BOOT_PARAMS_MAGIC;
    boot_params.hdr.majorVersion = BOOT_PARAMS_VERSION;
    boot_params.hdr.size = sizeof(boot_params);
    boot_params.hdr.flags = BOOT_FLAG_ID_MAPPED;

    boot_params.memory_list.next = boot_params.memory_list.prev =
        (UINT64)(uintptr_t)&boot_params.memory_list;
    boot_params.module_list.next = boot_params.module_list.prev =
        (UINT64)(uintptr_t)&boot_params.module_list;
    boot_params.firmwInfo.efi_sys_table = (UINT64)(uintptr_t) gST;

    (void)image;
}

/**
 * Exit boot services and pass control to the kernel.
 * Memory detection is done right before exiting boot to build the
 * memory list and limit number of GetMemoryMap calls and list building
 * operations.
 */
static EFI_STATUS exit_boot(EFI_HANDLE handle){
    EFI_STATUS status;

    status = detect_memory(&boot_params);
    boot_log("Detecting memory . . . ", status);
    if (EFI_ERROR(status)) return status;

    for(int n = 0; n < 2; n++){
        status = sBS->ExitBootServices(handle, EfiMapKey);
        if (!EFI_ERROR(status)) return EFI_SUCCESS;
        if (status != EFI_INVALID_PARAMETER) return status;
    }
    return status;
}

void boot_main(EFI_HANDLE handle, EFI_SYSTEM_TABLE* sys_table){
    EFI_STATUS status;
    sST = sys_table;
    sBS = sys_table->bootServices;

    /* Prevent 5 minute firmware reset */
    sBS->SetWatchdogTimer(0, 0, 0, NULL);

    /* Init std io */
    init_default_io_ops();

    /* Get boot header */
    init_boot_params(handle, sys_table);

    /* Init boot grpahics */
    if(gop_init(&boot_params) == EFI_SUCCESS){
        init_boot_log();
        boot_console_write("Boot logging started");

        status = init_acpi(&boot_params, sys_table);
        boot_log("Preparing ACPI",status);
        
        halt_boot();

    } else {
        halt_boot();
    }

    /* Exit boot services */
    status = exit_boot(handle);
}

// TODO: Implement ACPI, RSDP, kernel address randomization