/* Switch 2 (kaiHEN): see kaihen_code_switch2.h. */
#include "kaihen_code_switch2.h"

#if defined(__SWITCH2__)
#include <string.h>
#include <switch.h>
#include <kaihen.h>

static int ro(Service *out)
{
    return R_SUCCEEDED(kaihenGetRoSession(out)) ? 1 : 0;
}

int s2_code_available(void)
{
    Service s;
    return ro(&s);
}

uint32_t s2_map_jit_code(uintptr_t dest, void *source, size_t size)
{
    Service s;
    if (!ro(&s)) return MAKERESULT(Module_Libnx, LibnxError_NotFound);
    const struct { u64 pid_placeholder, destination, source, size; } in = {0, dest, (u64)source, size};
    return serviceDispatchIn(&s, KaihenRoCommand_MapJitCode, in, .in_send_pid = true);
}

uint32_t s2_unmap_jit_code(uintptr_t dest, void *source, size_t size)
{
    Service s;
    if (!ro(&s)) return MAKERESULT(Module_Libnx, LibnxError_NotFound);
    const struct { u64 pid_placeholder, destination, source, size; } in = {0, dest, (u64)source, size};
    return serviceDispatchIn(&s, KaihenRoCommand_UnmapJitCode, in, .in_send_pid = true);
}

uint32_t s2_map_jit_alias(uintptr_t dest, size_t size)
{
    Service s;
    if (!ro(&s)) return MAKERESULT(Module_Libnx, LibnxError_NotFound);
    const struct { u64 pid_placeholder, destination, size; } in = {0, dest, size};
    KaihenJitAliasInfo info;
    return serviceDispatchInOut(&s, KaihenRoCommand_MapJitAlias, in, info, .in_send_pid = true);
}

uint32_t s2_publish_jit(uintptr_t dest, size_t range_size, size_t offset, const void *bytes, size_t size)
{
    (void)range_size;
    Service s;
    if (!ro(&s)) return MAKERESULT(Module_Libnx, LibnxError_NotFound);
    const struct { u64 pid_placeholder, destination, offset, size; } in = {0, dest, offset, size};
    return serviceDispatchIn(&s, KaihenRoCommand_PublishJitAlias, in,
                             .buffer_attrs = {SfBufferAttr_HipcMapAlias | SfBufferAttr_In},
                             .buffers = {{bytes, size}},
                             .in_send_pid = true);
}

uint32_t s2_map_jit_image(uintptr_t dest, void *source, size_t size, const s2_image_range *ranges, size_t count)
{
    KaihenJitImageRange r[64];
    if (count > 64) return MAKERESULT(Module_Libnx, LibnxError_BadInput);
    for (size_t i = 0; i < count; i++) {
        r[i].offset = ranges[i].offset;
        r[i].size = ranges[i].size;
        r[i].permission = ranges[i].permission;
        r[i].reserved = 0;
    }
    return kaihenMapJitImage((void *)dest, source, size, r, count);
}

uint32_t s2_write_code(void *target, const void *expected, const void *replacement, size_t size)
{
    if (size == 0 || size > KAIHEN_CODE_WRITE_MAX_RANGE_SIZE / 2) return MAKERESULT(Module_Libnx, LibnxError_BadInput);
    Service s;
    if (!ro(&s)) return MAKERESULT(Module_Libnx, LibnxError_NotFound);
    /* one range must lie in one memory region: split at page boundaries */
    KaihenCodeWrite writes[2];
    u8 payload[2 * 2 * 64];
    if (size > 64) return MAKERESULT(Module_Libnx, LibnxError_BadInput);
    const u64 a = (u64)target;
    const u64 split = ((a & ~0xFFFull) + 0x1000) - a;
    size_t n = 0, p = 0, done = 0;
    while (done < size) {
        const size_t len = n == 0 && split < size ? (size_t)split : size - done;
        writes[n].address = a + done;
        writes[n].size = (u32)len;
        writes[n].flags = KaihenCodeWriteFlag_CheckExpected;
        memcpy(payload + p, (const u8 *)expected + done, len);
        p += len;
        memcpy(payload + p, (const u8 *)replacement + done, len);
        p += len;
        done += len;
        n++;
    }
    u32 written = 0;
    const Result rc = kaihenWriteCode(&s, writes, n, payload, p, &written);
    if (R_SUCCEEDED(rc) && written != n) return MAKERESULT(Module_Libnx, LibnxError_IoError);
    return rc;
}
#endif
