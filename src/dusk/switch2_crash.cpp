// switch2: a crash report for CPU exceptions (data abort, instruction abort, ...), which otherwise end the game with
// nothing in the log. libounce's crt0 calls __libnx_exception_handler on its own stack; this writes
// sdmc:/switch/dusklight/cache/logs/crash-<tick>.txt through the SD card's FsFileSystem directly (no newlib FILE, no
// malloc: the crashed thread may hold their locks), then the process ends (svcBreak, as without a handler).
//
// Every code address is written with the memory region it is in (svcQueryMemory): base, offset, permission. The
// game NRO's code region and each native mod's mapping ("mapped at 0x..." in the log) can then be matched to their
// ELF symbols on the PC.
#if defined(__SWITCH2__)
#include <switch.h>

#include <cstdarg>
#include <cstdio>
#include <algorithm>
#include <cstring>

extern "C" {
// The default exception stack is 0x400 bytes: too small for snprintf and the FS calls.
alignas(16) u8 __nx_exception_stack[0x10000];
u64 __nx_exception_stack_size = sizeof(__nx_exception_stack);
}

namespace {

char g_text[16384];
size_t g_used = 0;

void put(const char* format, ...) {
    if (g_used >= sizeof g_text) return;
    va_list args;
    va_start(args, format);
    const int n = vsnprintf(g_text + g_used, sizeof g_text - g_used, format, args);
    va_end(args);
    if (n > 0) g_used = std::min(sizeof g_text - 1, g_used + size_t(n));
}

void put_addr(const char* what, u64 addr) {
    MemoryInfo info{};
    u32 page = 0;
    if (addr != 0 && R_SUCCEEDED(svcQueryMemory(&info, &page, addr)) && info.type != MemType_Unmapped) {
        put("%-6s 0x%016llx  region 0x%llx +0x%llx (type 0x%x perm %c%c%c)\n", what, (unsigned long long)addr,
            (unsigned long long)info.addr, (unsigned long long)(addr - info.addr), info.type & 0xff,
            (info.perm & Perm_R) ? 'r' : '-', (info.perm & Perm_W) ? 'w' : '-', (info.perm & Perm_X) ? 'x' : '-');
    } else {
        put("%-6s 0x%016llx\n", what, (unsigned long long)addr);
    }
}

bool readable(u64 addr, u64 bytes) {
    MemoryInfo info{};
    u32 page = 0;
    if (addr == 0 || (addr & 7) != 0 || R_FAILED(svcQueryMemory(&info, &page, addr))) return false;
    return (info.perm & Perm_R) && addr + bytes <= info.addr + info.size;
}

void write_report() {
    FsFileSystem* sd = fsdevGetDeviceFileSystem("sdmc");
    if (sd == nullptr) return;
    char path[96];
    snprintf(path, sizeof path, "/switch/dusklight/cache/logs/crash-%llu.txt", (unsigned long long)armGetSystemTick());
    fsFsCreateFile(sd, path, 0, 0);
    FsFile file;
    if (R_FAILED(fsFsOpenFile(sd, path, FsOpenMode_Write | FsOpenMode_Append, &file))) return;
    fsFileWrite(&file, 0, g_text, g_used, FsWriteOption_Flush);
    fsFileClose(&file);
}

}  // namespace

extern "C" void __libnx_exception_handler(ThreadExceptionDump* ctx) {
    const char* kind = "unknown";
    switch (ctx->error_desc) {
    case ThreadExceptionDesc_InstructionAbort: kind = "instruction abort"; break;
    case ThreadExceptionDesc_MisalignedPC: kind = "misaligned PC"; break;
    case ThreadExceptionDesc_MisalignedSP: kind = "misaligned SP"; break;
    case ThreadExceptionDesc_SError: kind = "SError"; break;
    case ThreadExceptionDesc_BadSVC: kind = "bad SVC"; break;
    case ThreadExceptionDesc_Trap: kind = "trap (data abort / undefined instruction)"; break;
    case ThreadExceptionDesc_Other: kind = "other"; break;
    default: break;
    }
    put("Dusklight Switch 2 crash report\n");
    put("exception 0x%x (%s), esr 0x%08x, far 0x%016llx, pstate 0x%08x\n", ctx->error_desc, kind, ctx->esr,
        (unsigned long long)ctx->far.x, ctx->pstate);
    put_addr("pc", ctx->pc.x);
    put_addr("lr", ctx->lr.x);
    put_addr("sp", ctx->sp.x);
    put_addr("fp", ctx->fp.x);
    put_addr("far", ctx->far.x);
    for (int i = 0; i < 29; i++) {
        put("x%-2d 0x%016llx%s", i, (unsigned long long)ctx->cpu_gprs[i].x, (i % 3 == 2) ? "\n" : "  ");
    }
    put("\nframes (frame-pointer chain):\n");
    u64 fp = ctx->fp.x;
    for (int depth = 0; depth < 48 && readable(fp, 16); depth++) {
        const u64* frame = reinterpret_cast<const u64*>(fp);
        char name[16];
        snprintf(name, sizeof name, "#%d", depth);
        put_addr(name, frame[1]);
        if (frame[0] <= fp) break;
        fp = frame[0];
    }
    write_report();
}
#endif
