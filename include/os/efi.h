#ifndef _EFI_H
#define _EFI_H

#include <stdint.h>

#if defined(__x86_64__) && !defined(_WIN32)
#define EFIAPI __attribute__((ms_abi))
#else
#define EFIAPI
#endif

/* Basic types */
typedef void VOID;
typedef int16_t     INT16;
typedef uintptr_t   UINTN;
typedef uint8_t     UINT8;
typedef uint16_t    UINT16;
typedef uint32_t    UINT32;
typedef uint64_t    UINT64;
typedef uint8_t     BOOLEAN;
typedef uint16_t    CHAR16;
typedef uint64_t    EFI_PHYSICAL_ADDRESS;
typedef uint64_t    EFI_VIRTUAL_ADDRESS;
typedef uint64_t    EFI_STATUS;
typedef void* EFI_HANDLE;

#define EFI_ERR_BIT ((UINTN)1 << 63)

/* Status codes */
#define EFI_SUCCESS 0
#define EFI_LOAD_ERROR          (1 | EFI_ERR_BIT)
#define EFI_INVALID_PARAMETER   (2 | EFI_ERR_BIT)
#define EFI_UNSUPPORTED         (3 | EFI_ERR_BIT)
#define EFI_BAD_BUFFER_SIZE     (4 | EFI_ERR_BIT)
#define EFI_BUFFER_TOO_SMALL    (5 | EFI_ERR_BIT)
#define EFI_NOT_READY           (6 | EFI_ERR_BIT)
#define EFI_DEVICE_ERROR        (7 | EFI_ERR_BIT)
#define EFI_WRITE_PROTECTED     (8 | EFI_ERR_BIT)
#define EFI_OUT_OF_RESOURCES    (9 | EFI_ERR_BIT)
#define EFI_NOT_FOUND           (14 | EFI_ERR_BIT)
#define EFI_ACCESS_DENIED       (15 | EFI_ERR_BIT)
#define EFI_TIMEOUT             (18 | EFI_ERR_BIT)
#define EFI_NOT_STARTED         (19 | EFI_ERR_BIT)
#define EFI_ABORTED             (21 | EFI_ERR_BIT)
#define EFI_SECURITY_VIOLATION  (26 | EFI_ERR_BIT)

#define EFI_ERROR(s) (((EFI_STATUS)(s)) & EFI_ERR_BIT)

/* GUID */
typedef struct {
    UINT32  data1;
    UINT16  data2;
    UINT16  data3;
    UINT8   data4[8];
} EFI_GUID;

#define EFI_ACPI_20_TABLE_GUID \
    {0x8868e871, 0xe4f1, 0x11d3, {0xbc, 0x22, 0x00, 0x80, 0xc7, 0x3c, 0x88, 0x81}}

typedef struct {
    UINT64 signature;
    UINT32 revision;
    UINT32 headerSize;
    UINT32 CRC32;
    UINT32 reserved;
} EFI_TABLE_HEADER;

/* Simple Text Output */
struct EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL;
typedef EFI_STATUS (EFIAPI* EFI_TEXT_RESET)(
    struct EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL* This, 
    BOOLEAN extendedVerification
);
typedef EFI_STATUS (EFIAPI*  EFI_TEXT_STRING)(
    struct EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL* This, 
    CHAR16* String
);
typedef EFI_STATUS (EFIAPI* EFI_TEXT_CLEAR_SCREEN)(
    struct EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL* This
);

typedef struct {
    EFI_TEXT_RESET          reset;
    EFI_TEXT_STRING         outStr;
    VOID*                   testStr;
    VOID*                   queryMode;
    VOID*                   setMode;
    VOID*                   setAttribute;
    EFI_TEXT_CLEAR_SCREEN   clearScreen;
    VOID*                   setCursorPos;
    VOID*                   enableCursor;
    VOID*                   mode;  
} EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL;

/* Graphics Output */
#define EFI_GRAPHICS_OUTPUT_PROTOCOL_GUID \
    {0x9042a9de, 0x23dc, 0x4a38, { 0x96, 0xfb, 0x7a, 0xde, 0xd0, 0x80, 0x51, 0x6a }}

struct EFI_GRAPHICS_OUTPUT_PROTOCOL;

typedef struct {
    UINT8 Blue;
    UINT8 Green;
    UINT8 Red;
    UINT8 Reserved;
} EFI_GRAPHICS_OUTPUT_BLT_PIXEL;

typedef enum {
    EfiBltVideoFill,
    EfiBltVideoToBltBuffer,
    EfiBltBufferToVideo,
    EfiBltVideoToVideo,
    EfiGraphicsOutputBltOperationMax
} EFI_GRAPHICS_OUTPUT_BLT_OPERATION;

typedef struct {
    UINT32      RedMask;
    UINT32      GreenMask;
    UINT32      BlueMask;
    UINT32      ReservedMask;
 } EFI_PIXEL_BITMASK;

typedef enum {
    PixelRedGreenBlueReserved8BitPerColor,
    PixelBlueGreenRedReserved8BitPerColor,
    PixelBitMask,
    PixelBltOnly,
    PixelFormatMax
} EFI_GRAPHICS_PIXEL_FORMAT;

typedef struct {
    UINT32                      Version;
    UINT32                      HorizontalResolution;
    UINT32                      VerticalResolution;
    EFI_GRAPHICS_PIXEL_FORMAT   PixelFormat;
    EFI_PIXEL_BITMASK           PixelInformation;
    UINT32                      PixelPerScanLine;
} EFI_GRAPHICS_OUTPUT_MODE_INFORMATION;

typedef struct {
    UINT32                                  MaxMode;
    UINT32                                  Mode;
    EFI_GRAPHICS_OUTPUT_MODE_INFORMATION*   Info;
    UINTN                                   SizeOfInfo;
    EFI_PHYSICAL_ADDRESS                    FrameBufferBase;
    UINTN                                   FrameBufferSize;
} EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE;

typedef EFI_STATUS(EFIAPI* EFI_GRAPHICS_OUTPUT_PROTOCOL_QUERY_MODE)(
    struct EFI_GRAPHICS_OUTPUT_PROTOCOL*               This,
    UINT32                                      ModeNumber,
    UINTN*                                      SizeOfInfo,
    EFI_GRAPHICS_OUTPUT_MODE_INFORMATION**  Info
);

typedef EFI_STATUS (EFIAPI* EFI_GRAPHICS_OUTPUT_PROTOCOL_SET_MODE)(
    struct EFI_GRAPHICS_OUTPUT_PROTOCOL*    This,
    UINT32                                  ModeNumber
);

typedef EFI_STATUS (EFIAPI* EFI_GRAPHICS_OUTPUT_PROTOCOL_BLT)(
    struct EFI_GRAPHICS_OUTPUT_PROTOCOL*    This,
    EFI_GRAPHICS_OUTPUT_BLT_PIXEL*          BltBuffer,
    EFI_GRAPHICS_OUTPUT_BLT_OPERATION       BltOperation,
    UINTN                                   SourceX,
    UINTN                                   SourceY,
    UINTN                                   DestinationX,
    UINTN                                   DestinationY,
    UINTN                                   Width,
    UINTN                                   Height,
    UINTN                                   Delta
);

typedef struct EFI_GRAPHICS_OUTPUT_PROTOCOL{
    EFI_GRAPHICS_OUTPUT_PROTOCOL_QUERY_MODE     QueryMode;
    EFI_GRAPHICS_OUTPUT_PROTOCOL_SET_MODE       SetMode;
    EFI_GRAPHICS_OUTPUT_PROTOCOL_BLT            Blt;
    EFI_GRAPHICS_OUTPUT_PROTOCOL_MODE*          Mode;
} EFI_GRAPHICS_OUTPUT_PROTOCOL;

/* memory codes */
typedef enum {
    EfiReservedMemoryType,
    EfiLoaderCode,
    EfiLoaderData,
    EfiBootServicesCode,
    EfiBootServicesData,
    EfiRuntimeServicesCode,
    EfiRuntimeServicesData,
    EfiConventionalMemory,
    EfiUnusableMemory,
    EfiACPIReclaimMemory,
    EfiACPIMemoryNVS,
    EfiMemoryMappedIO,
    EfiMemoryMappedIOPortSpace,
    EfiPalCode,
    EfiPersistentMemory,
    EfiUnacceptedMemoryType,
    EfiMaxMemory,
} EFI_MEMORY_TYPE;

#define SrphKernelMemory ((EFI_MEMORY_TYPE)0x80000001)

typedef enum {
    allocateAnyPages,
    allocateMaxAddress,
    allocateAddress,
    maxAllocateType
} EFI_ALLOCATE_TYPE;

typedef struct {
    UINT32                  type;
    UINT32                  pad;
    EFI_PHYSICAL_ADDRESS    physicalStart;
    EFI_VIRTUAL_ADDRESS     virtualStart;
    UINT64                  numPages;
    UINT64                  attribute;
} EFI_MEMORY_DESCRIPTOR;

/* Boot Services */
typedef EFI_STATUS (EFIAPI* EFI_ALLOCATE_PAGES)(
    EFI_ALLOCATE_TYPE type, 
    EFI_MEMORY_TYPE memoryType,
    UINTN pages,
    EFI_PHYSICAL_ADDRESS* memory
);
typedef EFI_STATUS (EFIAPI* EFI_FREE_PAGES)(
    EFI_PHYSICAL_ADDRESS memory, 
    UINTN pages
);
typedef EFI_STATUS (EFIAPI* EFI_GET_MEMORY_MAP)(
    UINTN* memMapSize, 
    EFI_MEMORY_DESCRIPTOR* memMap, 
    UINTN* mapKey, 
    UINTN* descSize, 
    UINT32* descVer
);
typedef EFI_STATUS (EFIAPI* EFI_ALLOCATE_POOL)(
    EFI_MEMORY_TYPE poolType, 
    UINTN size, 
    VOID** buffer
);
typedef EFI_STATUS (EFIAPI* EFI_FREE_POOL)(
    VOID* buffer
);
typedef EFI_STATUS(EFIAPI* EFI_EXIT_BOOT_SERVICES)(
    EFI_HANDLE imageHandle, 
    UINTN mapKey
);
typedef EFI_STATUS(EFIAPI* EFI_SET_WATCHDOG_TIMER)(
    UINTN timeout, 
    UINT64 watchdogCode, 
    UINTN dataSize, 
    CHAR16* watchdogData
);
typedef EFI_STATUS (EFIAPI* EFI_LOCATE_PROTOCOL)(
    EFI_GUID* protocol, 
    VOID* registration, 
    VOID** interface
);
typedef EFI_STATUS (EFIAPI* EFI_HANDLE_PROTOCOL)(
    EFI_HANDLE handle, 
    EFI_GUID* protocol, 
    VOID** interface
);

typedef struct {
    EFI_TABLE_HEADER Header;
    // Task priority
    VOID* RaiseTPL;
    VOID* RestoreTPL;
    // Memory
    EFI_ALLOCATE_PAGES AllocatePages;
    EFI_FREE_PAGES FreePages;
    EFI_GET_MEMORY_MAP GetMemoryMap;
    EFI_ALLOCATE_POOL AllocatePool;
    EFI_FREE_POOL FreePool;
    // Events
    VOID* CreateEvent;
    VOID* SetTimer;
    VOID* WaitForEvent;
    VOID* SignalEvent;
    VOID* CloseEvent;
    VOID* CheckEvent;
    // Protocol Handlers
    VOID* InstallProtocolInterface;
    VOID* ReinstallProtocolInterface;
    VOID* UninstallProtocolInterface;
    EFI_HANDLE_PROTOCOL HandleProtocol;
    VOID* Reserved;
    VOID* RegisterProtocolNotify;
    VOID* Locatehandle;
    VOID* LocateDevicePath;
    VOID* InstallConfigurationTable;
    // Image Services
    VOID* LoadImage;
    VOID* StartImage;
    VOID* Exit;
    VOID* UnloadImage;
    EFI_EXIT_BOOT_SERVICES ExitBootServices;
    // misc
    VOID* GetNextMonotonicCount;
    VOID* Stall;
    EFI_SET_WATCHDOG_TIMER SetWatchdogTimer;
    // Driver Support
    VOID* ConnectController;
    VOID* DisconnectController;
    // Open/Close Protocol
    VOID* OpenProtocol;
    VOID* CloseProtocol;
    VOID* OpenProtocolInformation;
    // Library
    VOID* ProtocolsPerHandle;
    VOID* LocateHandleBuffer;
    EFI_LOCATE_PROTOCOL LocateProtocol;
    VOID* InstallMultipleProtocolInterfaces;
    VOID* UninstallMultipleProtocolInterfaces;
    // CRC / Memory Utils
    VOID* CalculatorCrc32;
    VOID* CopyMem;
    VOID* SetMem;
    VOID* CreateEventEx;
} EFI_BOOT_SERVICES;

typedef struct {
    EFI_GUID    vendorGUID;
    VOID*       vendorTable;
} EFI_CONFIG_TABLE;

/* Runtime Services*/
typedef struct {
    UINT16  Year;
    UINT8   Month;
    UINT8   Day;
    UINT8   Hour;
    UINT8   Minute;
    UINT8   Second;
    UINT8   Pad1;
    UINT32  Nanosecond;
    INT16   TimeZone;
    UINT8   Daylight;
    UINT8   Pad2;
} EFI_TIME;

typedef struct {
    UINT32  Resolution;
    UINT32  Accuracy;
    BOOLEAN SetsToZero;
} EFI_TIME_CAPABILITIES;

typedef enum {
    EfiResetCold,
    EfiRestWarm,
    EfiResetShutdown,
    EfiResetPlatformSpecific
} EFI_RESET_TYPE;

typedef struct {
    EFI_GUID    CapsuleGuid;
    UINT32      HeaderSize;
    UINT32      Flags;
    UINT32      CapsuleImageSize;
} EFI_CAPSULE_HEADER;

typedef EFI_STATUS (EFIAPI* EFI_GET_TIME)(
    EFI_TIME*               Time,
    EFI_TIME_CAPABILITIES*  Capabilities
);
typedef EFI_STATUS (EFIAPI* EFI_SET_TIME)(
    EFI_TIME* Time
);
typedef EFI_STATUS (EFIAPI* EFI_GET_WAKEUP_TIME)(
    BOOLEAN*    Enabled,
    BOOLEAN*    Pending,
    EFI_TIME*   Time
);
typedef EFI_STATUS (EFIAPI* EFI_SET_WAKEUP_TIME)(
    BOOLEAN     Enable,
    EFI_TIME*   Time
);
typedef EFI_STATUS (EFIAPI* EFI_SET_VIRTUAL_ADDRESS_MAP)(
    UINTN                   MemoryMapSize,
    UINTN                   DescriptorSize,
    UINT32                  DescriptroVersion,
    EFI_MEMORY_DESCRIPTOR*  VirtualMap
);
typedef EFI_STATUS (EFIAPI* EFI_CONVERT_POINTER)(
    UINTN   DebugDisposition,
    VOID**  Address
);
typedef EFI_STATUS (EFIAPI* EFI_GET_VARIABLE)(
    CHAR16*     VariableName,
    EFI_GUID*   VendorGuid,
    UINT32*     Attributes,
    UINTN*      DataSize,
    VOID*       Data
);
typedef EFI_STATUS (EFIAPI* EFI_SET_VARIABLE)(
    CHAR16*     VariableName,
    EFI_GUID*   VendorGuid,
    UINT32      Attribute,
    UINTN       DataSize,
    VOID*       Data
);
typedef EFI_STATUS (EFIAPI* EFI_GET_NEXT_VARIABLE_NAME)(
    UINTN*      VariableNameSize,
    CHAR16*     VariableName,
    EFI_GUID*   VendorGuid
);
typedef EFI_STATUS (EFIAPI* EFI_GET_NEXT_HIGH_MONO_COUNT)(
    UINT32* HighCount
);
typedef EFI_STATUS (EFIAPI* EFI_RESET_SYSTEM)(
    EFI_RESET_TYPE  ResetType,
    EFI_STATUS      ResetStatus,
    UINTN           DataSize,
    VOID*           ResetData
);
typedef EFI_STATUS (EFIAPI* EFI_QUERY_VARIABLE_INFO)(
    UINT32  Attributes,
    UINT64* MaximumVariableStorageSize,
    UINT64* RemainingVariableStorageSize,
    UINT64* MaximumVariableSize
);
typedef EFI_STATUS (EFIAPI* EFI_UPDATE_CAPSULE)(
    EFI_CAPSULE_HEADER** CapsuleHeaderArray,
    UINTN CapsuleCount,
    EFI_PHYSICAL_ADDRESS ScatterGatherList
);
typedef EFI_STATUS (EFIAPI* EFI_QUERY_CAPSULE_CAPABILITIES)(
    EFI_CAPSULE_HEADER**    CapsuleHeaderArray,
    UINTN                   CapsuleCount,
    UINT64*                 MaximumCapsuleSize,
    EFI_RESET_TYPE*         ResetType 
);

typedef struct {
    EFI_TABLE_HEADER                Hdr;
    EFI_GET_TIME                    GetTime;
    EFI_SET_TIME                    SetTime;
    EFI_GET_WAKEUP_TIME             GetWakeupTime;
    EFI_SET_WAKEUP_TIME             SetWakeupTime;
    EFI_SET_VIRTUAL_ADDRESS_MAP     SetVirtualAddressMap;
    EFI_CONVERT_POINTER             ConvertPointer;
    EFI_GET_VARIABLE                GetVariable;
    EFI_GET_NEXT_VARIABLE_NAME      GetNextVariableName;
    EFI_SET_VARIABLE                SetVariable;
    EFI_GET_NEXT_HIGH_MONO_COUNT    GetNextHighMonoCount;
    EFI_RESET_SYSTEM                ResetSystem;
    EFI_UPDATE_CAPSULE              UpdateCapsule;
    EFI_QUERY_CAPSULE_CAPABILITIES  QueryCapsuleCapabilities;
    EFI_QUERY_VARIABLE_INFO         QueryVariableInfo;
} EFI_RUNTIME_SERVICES;

typedef struct {
    EFI_TABLE_HEADER    header;
    CHAR16*             firmwareVendor;
    UINT32              firmwareRevision;
    EFI_HANDLE          consoleInHandle;
    VOID*               conIn;
    EFI_HANDLE          consoleOutHandle;
    EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL* conOut;
    EFI_HANDLE          stdErrHandle;
    EFI_SIMPLE_TEXT_OUTPUT_PROTOCOL* stdErr;
    EFI_RUNTIME_SERVICES* runtimeServices;
    EFI_BOOT_SERVICES*  bootServices;
    UINTN               numTableEntries;
    EFI_CONFIG_TABLE*   configTable;
} EFI_SYSTEM_TABLE;

/* RSDP and ACPI */
static const EFI_GUID acpi_20_guid = {
    0x8868e871, 0xe4f1, 0x11d3, {0xbc, 0x22, 0x00, 0x80, 0xc7, 0x3c, 0x88, 0x81}
};
static const EFI_GUID acpi_10_guid = {
    0xeb9d2d30, 0x2d88, 0x11d3, {0x9a, 0x16, 0x00, 0x90, 0x27, 0x3f, 0xc1, 0x4d}
};

/* Entry point signature */
typedef EFI_STATUS (EFIAPI* EFI_IMAGE_ENTRY_POINT)(
    EFI_HANDLE imageHandle, 
    EFI_SYSTEM_TABLE* systemTable
);

#endif // _EFI_H