#include "boot.h"
#include "boot_io.h"
#include "libc/string.h"

EFI_SYSTEM_TABLE* sST = NULL;
EFI_BOOT_SERVICES* sBS = NULL;
struct port_io_ops p_io_ops;
struct boot_param_block boot_params __attribute__((aligned(16)));

extern const UINT8 kernel_image_start[];
extern const UINT8 kernel_image_end[];

typedef void (__attribute__((sysv_abi)) *kernel_entry_t)(struct boot_param_block*);

/**
 * The following is a debug function to halt booting
 */
static void __attribute__((noreturn)) halt(void){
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

    if (gST->runtimeServices != NULL){
        memcpy(&boot_params.firmwInfo.efi_runtime_services,
            gST->runtimeServices,
            sizeof(RuntimeServiceHandle));
    }

    (void)image;
}

/**
 * Exit boot services and pass control to the kernel.
 * First allocate scratch buffer and get required values for memory map call.
 */
#define MAX_EXIT_ATTEMPTS 4

static EFI_STATUS exit_boot(EFI_HANDLE handle){
    EFI_STATUS status;
    status = sBS->ExitBootServices(handle, mem_map_key);

    for (int i = 0; i < MAX_EXIT_ATTEMPTS; i++){
        status = detect_memory(&boot_params, &mem_map_key);
        if (EFI_ERROR(status)) return status;

        status = sBS->ExitBootServices(handle, mem_map_key);
        if (!EFI_ERROR(status)){
            boot_console_write("Booting...");
            return status;
        }
        if (status != EFI_INVALID_PARAMETER) return status;
        boot_console_write("Exit boot failed, retrying");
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
        boot_log("Preparing ACPI . . . ",status);

        status = detect_memory(&boot_params, &mem_map_key);
        boot_log("Detecting memory . . . ", status);

        UINT64 kernel_len = (UINT64)(kernel_image_end - kernel_image_start);
        status = kaslr_load(&boot_params, kernel_image_start, kernel_len, 0x200000);
        boot_log("Loading kernel . . . ", status);
        if (EFI_ERROR(status)) halt();

    } else {
        halt();
    }

    /* Exit boot services */
    if(EFI_ERROR(exit_boot(handle))) halt();

    boot_params.kernel_entry = boot_params.kernel_phys_addr;
    __asm__ volatile("cli");
    ((kernel_entry_t)(uintptr_t)boot_params.kernel_entry)(&boot_params);
    halt();
}