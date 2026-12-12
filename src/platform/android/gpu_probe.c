/* Android's GPU probe: POSIX's own probes of Vulkan and EGL
 * (platform/posix/gpu_probe.c), run in this process, not in children of a
 * fork -- a forked child that loads a driver aborts there ("libbinder
 * ProcessState can not be used after fork"). This process is already a
 * probe's alone: dxl-cli --probe, run by the launcher in the app's ":game"
 * process (platform/android/process.c), so a driver that crashes takes it,
 * not the launcher.
 */
#define DXL_GPU_PROBE_IN_PROCESS 1
#include "../posix/gpu_probe.c"
