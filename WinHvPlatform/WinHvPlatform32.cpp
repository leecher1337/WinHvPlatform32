#include "Load64bitDll.h"
#pragma comment(lib, "Load64bitDll.lib")
#define WHV_PARTITION_HANDLE WHV_PARTITION_HANDLE32 /* hack! */
#include <WinHvPlatformDefs.h>
#undef WHV_PARTITION_HANDLE
typedef UINT64 WHV_PARTITION_HANDLE;
#include <WinHvPlatform.h>
#include <stdio.h>

UINT64 pWHvGetCapability;
UINT64 pWHvCreatePartition; //impl
UINT64 pWHvSetupPartition; //impl
UINT64 pWHvDeletePartition;
UINT64 pWHvGetPartitionProperty;
UINT64 pWHvSetPartitionProperty; //impl
UINT64 pWHvMapGpaRange; //impl
UINT64 pWHvUnmapGpaRange; //impl
UINT64 pWHvTranslateGva;
UINT64 pWHvCreateVirtualProcessor; //impl
UINT64 pWHvDeleteVirtualProcessor;
UINT64 pWHvRunVirtualProcessor; //impl
UINT64 pWHvCancelRunVirtualProcessor;
UINT64 pWHvGetVirtualProcessorRegisters; //impl
UINT64 pWHvSetVirtualProcessorRegisters; //impl
UINT64 pWHvGetVirtualProcessorInterruptControllerState;
UINT64 pWHvSetVirtualProcessorInterruptControllerState;
UINT64 pWHvRequestInterrupt;
UINT64 pWHvGetVirtualProcessorXsaveState;
UINT64 pWHvSetVirtualProcessorXsaveState;
UINT64 pWHvQueryGpaRangeDirtyBitmap;
UINT64 pWHvGetPartitionCounters;
UINT64 pWHvGetVirtualProcessorCounters;

EXTERN_C_START

/* Set when load() ran but couldn't resolve everything.  Diagnostic message
 * captured for inspection from a 32-bit caller (see whp32_load_status). */
static UINT64    s_load_hmod = 0;
static int       s_missing_count = 0;
static char      s_load_diag[1024];

/* Append a one-line status to s_load_diag, no overflow. */
static void diag_append(const char *msg)
{
    size_t cur = strlen(s_load_diag);
    if (cur + 1 >= sizeof(s_load_diag)) return;
    size_t room = sizeof(s_load_diag) - 1 - cur;
    size_t n = strlen(msg);
    if (n > room) n = room;
    memcpy(s_load_diag + cur, msg, n);
    s_load_diag[cur + n] = '\0';
}

#define RESOLVE(name)                                                         \
    do {                                                                      \
        p##name = GetProcAddress64(hmod, #name);                              \
        if (!p##name) {                                                       \
            s_missing_count++;                                                \
            diag_append("MISSING: " #name "\n");                              \
        }                                                                     \
    } while (0)

void load()
{
    s_load_diag[0] = '\0';
    s_missing_count = 0;

    auto hmod = LoadLibraryExW64(L"WinHvPlatform.dll", NULL,
                                 LOAD_LIBRARY_SEARCH_SYSTEM32);
    s_load_hmod = hmod;
    if (!hmod) {
        diag_append("LoadLibraryExW64(WinHvPlatform.dll) returned 0.\n"
                    "The 64-bit WinHvPlatform.dll is not present, or "
                    "Load64bitDll.dll's 64-bit-side resolver could not "
                    "find it.  Make sure the optional Windows feature "
                    "\"Windows Hypervisor Platform\" is installed.\n");
        s_missing_count = 99;
        return;
    }

    RESOLVE(WHvGetCapability);
    RESOLVE(WHvCreatePartition);
    RESOLVE(WHvSetupPartition);
    RESOLVE(WHvDeletePartition);
    RESOLVE(WHvGetPartitionProperty);
    RESOLVE(WHvSetPartitionProperty);
    RESOLVE(WHvMapGpaRange);
    RESOLVE(WHvUnmapGpaRange);
    RESOLVE(WHvTranslateGva);
    RESOLVE(WHvCreateVirtualProcessor);
    RESOLVE(WHvDeleteVirtualProcessor);
    RESOLVE(WHvRunVirtualProcessor);
    RESOLVE(WHvCancelRunVirtualProcessor);
    RESOLVE(WHvGetVirtualProcessorRegisters);
    RESOLVE(WHvSetVirtualProcessorRegisters);
    RESOLVE(WHvGetVirtualProcessorInterruptControllerState);
    RESOLVE(WHvSetVirtualProcessorInterruptControllerState);
    RESOLVE(WHvRequestInterrupt);
    RESOLVE(WHvGetVirtualProcessorXsaveState);
    RESOLVE(WHvSetVirtualProcessorXsaveState);
    RESOLVE(WHvQueryGpaRangeDirtyBitmap);
    RESOLVE(WHvGetPartitionCounters);
    RESOLVE(WHvGetVirtualProcessorCounters);
}

/* Exposed so a 32-bit caller can ask "did load() resolve everything?"
 * before going through the gate.  Returns NULL when everything resolved,
 * otherwise a static, null-terminated diagnostic string listing the
 * 64-bit hmod and which exports are 0 (one per line). */
__declspec(dllexport) const char* __cdecl whp32_load_status(void)
{
    static char buf[1280];
    if (s_missing_count == 0 && s_load_hmod != 0) return NULL;
    _snprintf_s(buf, _TRUNCATE,
                "64-bit WinHvPlatform.dll handle: 0x%016I64X\n"
                "Missing exports: %d\n%s",
                s_load_hmod, s_missing_count, s_load_diag);
    return buf;
}

#undef RESOLVE

/* If a 32-bit caller invokes one of our wrappers and the underlying
 * 64-bit pointer didn't resolve, return a recognizable HRESULT rather
 * than far-calling RIP=0 in 64-bit mode.  E_NOTIMPL is the standard
 * "this entry point is not available" reply. */
#define CALL64_OR_NOTIMPL(pfn, ...)                                           \
    ((pfn) ? Call64<HRESULT>((pfn), __VA_ARGS__) : E_NOTIMPL)

BOOL APIENTRY DllMain(HMODULE hModule, DWORD  ul_reason_for_call, LPVOID lpReserved)
{
    switch (ul_reason_for_call)
    {
    case DLL_PROCESS_ATTACH:
        load();
        break;
    case DLL_THREAD_ATTACH:
    case DLL_THREAD_DETACH:
        break;
    case DLL_PROCESS_DETACH:
        break;
    }
    return TRUE;
}

HRESULT WINAPI WHvCreatePartition(
    _Out_ WHV_PARTITION_HANDLE* Partition
)
{
    return CALL64_OR_NOTIMPL(pWHvCreatePartition, Partition);
}

HRESULT WINAPI WHvSetupPartition(WHV_PARTITION_HANDLE Partition)
{
    return CALL64_OR_NOTIMPL(pWHvSetupPartition, Partition);
}

HRESULT WINAPI WHvMapGpaRange(
    _In_ WHV_PARTITION_HANDLE Partition,
    _In_ VOID* SourceAddress,
    _In_ WHV_GUEST_PHYSICAL_ADDRESS GuestAddress,
    _In_ UINT64 SizeInBytes,
    _In_ WHV_MAP_GPA_RANGE_FLAGS Flags
)
{
    return CALL64_OR_NOTIMPL(pWHvMapGpaRange, Partition, SourceAddress, GuestAddress, SizeInBytes, Flags);
}

HRESULT WINAPI WHvUnmapGpaRange(
    _In_ WHV_PARTITION_HANDLE Partition,
    _In_ WHV_GUEST_PHYSICAL_ADDRESS GuestAddress,
    _In_ UINT64 SizeInBytes
)
{
    return CALL64_OR_NOTIMPL(pWHvUnmapGpaRange, Partition, GuestAddress, SizeInBytes);
}
HRESULT
WINAPI
WHvCreateVirtualProcessor(
    _In_ WHV_PARTITION_HANDLE Partition,
    _In_ UINT32 VpIndex,
    _In_ UINT32 Flags
)
{
    return CALL64_OR_NOTIMPL(pWHvCreateVirtualProcessor, Partition, VpIndex, Flags);
}

HRESULT
WINAPI
WHvGetVirtualProcessorRegisters(
    _In_ WHV_PARTITION_HANDLE Partition,
    _In_ UINT32 VpIndex,
    _In_reads_(RegisterCount) const WHV_REGISTER_NAME* RegisterNames,
    _In_ UINT32 RegisterCount,
    _Out_writes_(RegisterCount) WHV_REGISTER_VALUE* RegisterValues
)
{
    return CALL64_OR_NOTIMPL(pWHvGetVirtualProcessorRegisters, Partition, VpIndex, RegisterNames, RegisterCount, RegisterValues);
}

HRESULT
WINAPI
WHvSetVirtualProcessorRegisters(
    _In_ WHV_PARTITION_HANDLE Partition,
    _In_ UINT32 VpIndex,
    _In_reads_(RegisterCount) const WHV_REGISTER_NAME* RegisterNames,
    _In_ UINT32 RegisterCount,
    _In_reads_(RegisterCount) const WHV_REGISTER_VALUE* RegisterValues
)
{
    return CALL64_OR_NOTIMPL(pWHvSetVirtualProcessorRegisters, Partition, VpIndex, RegisterNames, RegisterCount, RegisterValues);
}
HRESULT
WINAPI
WHvSetPartitionProperty(
    _In_ WHV_PARTITION_HANDLE Partition,
    _In_ WHV_PARTITION_PROPERTY_CODE PropertyCode,
    _In_reads_bytes_(PropertyBufferSizeInBytes) const VOID* PropertyBuffer,
    _In_ UINT32 PropertyBufferSizeInBytes
)
{
    return CALL64_OR_NOTIMPL(pWHvSetPartitionProperty, Partition, PropertyCode, PropertyBuffer, PropertyBufferSizeInBytes);
}
HRESULT
WINAPI
WHvRunVirtualProcessor(
    _In_ WHV_PARTITION_HANDLE Partition,
    _In_ UINT32 VpIndex,
    _Out_writes_bytes_(ExitContextSizeInBytes) VOID* ExitContext,
    _In_ UINT32 ExitContextSizeInBytes
)
{
    return CALL64_OR_NOTIMPL(pWHvRunVirtualProcessor, Partition, VpIndex, ExitContext, ExitContextSizeInBytes);
}

HRESULT
WINAPI
WHvCancelRunVirtualProcessor(
    _In_ WHV_PARTITION_HANDLE Partition,
    _In_ UINT32 VpIndex,
    _In_ UINT32 Flags
)
{
    return CALL64_OR_NOTIMPL(pWHvCancelRunVirtualProcessor, Partition, VpIndex, Flags);
}

HRESULT
WINAPI
WHvGetCapability(
    _In_ WHV_CAPABILITY_CODE CapabilityCode,
    _Out_writes_bytes_to_(CapabilityBufferSizeInBytes, *WrittenSizeInBytes) VOID* CapabilityBuffer,
    _In_ UINT32 CapabilityBufferSizeInBytes,
    _Out_opt_ UINT32* WrittenSizeInBytes
)
{
    return CALL64_OR_NOTIMPL(pWHvGetCapability, CapabilityCode, CapabilityBuffer,
                           CapabilityBufferSizeInBytes, WrittenSizeInBytes);
}

HRESULT
WINAPI
WHvDeletePartition(
    _In_ WHV_PARTITION_HANDLE Partition
)
{
    return CALL64_OR_NOTIMPL(pWHvDeletePartition, Partition);
}

HRESULT
WINAPI
WHvDeleteVirtualProcessor(
    _In_ WHV_PARTITION_HANDLE Partition,
    _In_ UINT32 VpIndex
)
{
    return CALL64_OR_NOTIMPL(pWHvDeleteVirtualProcessor, Partition, VpIndex);
}

HRESULT
WINAPI
WHvTranslateGva(
    _In_ WHV_PARTITION_HANDLE Partition,
    _In_ UINT32 VpIndex,
    _In_ WHV_GUEST_VIRTUAL_ADDRESS Gva,
    _In_ WHV_TRANSLATE_GVA_FLAGS TranslateFlags,
    _Out_ WHV_TRANSLATE_GVA_RESULT* TranslationResult,
    _Out_ WHV_GUEST_PHYSICAL_ADDRESS* Gpa
)
{
    return CALL64_OR_NOTIMPL(pWHvTranslateGva, Partition, VpIndex, Gva, TranslateFlags,
                           TranslationResult, Gpa);
}

HRESULT
WINAPI
WHvQueryGpaRangeDirtyBitmap(
    _In_ WHV_PARTITION_HANDLE Partition,
    _In_ WHV_GUEST_PHYSICAL_ADDRESS GuestAddress,
    _In_ UINT64 RangeSizeInBytes,
    _Out_writes_bytes_opt_(BitmapSizeInBytes) UINT64* Bitmap,
    _In_ UINT32 BitmapSizeInBytes
)
{
    return CALL64_OR_NOTIMPL(pWHvQueryGpaRangeDirtyBitmap, Partition, GuestAddress,
                           RangeSizeInBytes, Bitmap, BitmapSizeInBytes);
}

EXTERN_C_END
