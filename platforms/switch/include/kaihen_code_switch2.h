/* Switch 2 (kaiHEN): the code-memory operations the mod system needs, through RO's private
 * commands on the ldr:ro session that hbloader gives the NRO (kaihen.h). On the Switch 2 the
 * process cannot map code memory itself (svcCreateCodeMemory, svcMapProcessCodeMemory,
 * svcSetProcessMemoryPermission); RO does it for it. */
#ifndef ALEKS2_KAIHEN_CODE_SWITCH2_H
#define ALEKS2_KAIHEN_CODE_SWITCH2_H
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Whether RO answers kaiHEN's commands (the NRO was started by kaiHEN's hbloader). */
int s2_code_available(void);
/* KaihenRoCommand_MapJitCode / UnmapJitCode: `source` (page-aligned heap) mapped R-X at `dest`. */
uint32_t s2_map_jit_code(uintptr_t dest, void *source, size_t size);
uint32_t s2_unmap_jit_code(uintptr_t dest, void *source, size_t size);
/* KaihenRoCommand_MapJitAlias: RO keeps a writable alias of the R-X range at `dest`. */
uint32_t s2_map_jit_alias(uintptr_t dest, size_t size);
/* KaihenRoCommand_PublishJitAlias: `size` bytes copied to dest + offset through RO's alias,
 * data cache cleaned there. Invalidate the instruction cache of the range afterwards. */
uint32_t s2_publish_jit(uintptr_t dest, size_t range_size, size_t offset, const void *bytes, size_t size);
/* KaihenRoCommand_MapJitImage: an image with per-page permissions (R, RW or RX). */
typedef struct {
    uint64_t offset;
    uint64_t size;
    uint32_t permission; /* Perm_R, Perm_Rw, Perm_Rx */
} s2_image_range;
uint32_t s2_map_jit_image(uintptr_t dest, void *source, size_t size, const s2_image_range *ranges, size_t count);
/* KaihenRoCommand_WriteCode: `replacement` written over the process's own code at `target`,
 * only if the bytes there are `expected`. */
uint32_t s2_write_code(void *target, const void *expected, const void *replacement, size_t size);

#ifdef __cplusplus
}
#endif
#endif
