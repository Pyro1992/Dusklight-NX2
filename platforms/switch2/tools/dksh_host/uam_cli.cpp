// Host stand-in for uam_api.h: the same Vulkan GLSL preparation as the NRO's uam2rt shim
// (extern/aurora/lib/deko/switch2/uam2rt_api.cpp), compiled by devkitPro's uam2 command line tool.
#include "uam_api.h"
#include "vulkan_glsl.hpp"

#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <unistd.h>

namespace uam {
namespace {
const char* glslang() {
    const char* e = getenv("GLSLANG");
    return e && *e ? e : "glslang";  // GLSLANG: a host glslang (16.0.0) binary
}
const char* uam2() {
    const char* e = getenv("UAM2");
    return e && *e ? e : "/opt/devkitpro/tools/bin/uam2";
}
}  // namespace

void init(bool) {}
void shutdown() {}

Result compile(Stage stage, const char* glsl) {
    Result r;
    static const char* const kStage[] = {"vert", "tess_ctrl", "tess_eval", "geom", "frag", "comp"};
    char dir[] = "/tmp/uam2cli.XXXXXX";
    if (!mkdtemp(dir)) {
        r.log = "mkdtemp failed";
        return r;
    }
    const std::string src = std::string(dir) + "/s.glsl", out = std::string(dir) + "/s.dksh",
                      log = std::string(dir) + "/log.txt";
    std::ofstream(src) << swdk_s2::vulkan_glsl(glsl);
    // as the NRO: glslang, Vulkan rules (client Vulkan 100, Vulkan 1.1 / SPIR-V 1.3, locations
    // mapped automatically), then uam2 on the SPIR-V (uam2rt_compile_spirv's compiler)
    const std::string spv = std::string(dir) + "/s.spv";
    const std::string cmd = std::string(glslang()) + " -V --target-env vulkan1.1 --aml -S " + kStage[int(stage)] +
                            " -o " + spv + " " + src + " > " + log + " 2>&1 && " + uam2() + " -s " +
                            kStage[int(stage)] + " -o " + out + " " + spv + " >> " + log + " 2>&1";
    const int rc = std::system(cmd.c_str());
    {
        std::ifstream l(log);
        std::stringstream ss;
        ss << l.rdbuf();
        r.log = ss.str();
    }
    std::ifstream d(out, std::ios::binary);
    if (rc == 0 && d) {
        r.dksh.assign(std::istreambuf_iterator<char>(d), {});
        r.ok = !r.dksh.empty();
    }
    std::remove(src.c_str());
    std::remove(out.c_str());
    std::remove(log.c_str());
    std::remove(spv.c_str());
    rmdir(dir);
    return r;
}
}  // namespace uam
