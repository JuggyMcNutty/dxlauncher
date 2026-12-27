/* How the system holds the CPU's, the GPU's and the memory's clocks, as
 * Linux's sysfs says it, for the log of a game's start: a game slow on a
 * handheld is often the firmware's power mode for it, which a player's
 * report cannot name (bugs.md LPORT.41). platform/posix/governors.c.
 */
#ifndef DXL_GOVERNORS_H
#define DXL_GOVERNORS_H

#include <stddef.h>

/* One line into buf, from sysfs at root ("/sys" where NULL or ""): the cores
 * online, with those present when some are off; each cpufreq policy by its
 * number, its first core's -- its governor, its clock now, the range the
 * governor may use and the CPU's top; then each devfreq device, the GPU's
 * first -- the same, its top the fastest clock it lists. A firmware's mode
 * may be the governor (dArkOS) or the range alone (muOS holds the GPU's
 * floor at its top). What sysfs does not give is left out, and of more than
 * four policies or four devices the rest are counted. "" where it gives none
 * of it. Returns buf.
 *
 *   cores 0-3; cpu0 ondemand 1008 MHz, 408-1248 of 1296; ff400000.gpu
 *   simple_ondemand 200 MHz, 200-520 of 520; dmc dmc_ondemand 328 MHz,
 *   194-666 of 666
 */
const char *dxl_governors_line(const char *root, char *buf, size_t size);

#endif
