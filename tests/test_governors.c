/* The line of a game's start that names how the system holds its clocks
 * (platform/governors.h), from stand-ins of sysfs: the R36H's own files and
 * values as read on it under dArkOS4Clone (2026-12-26), and what other
 * kernels and firmwares give in their place. */
#include "scratch.h"
#include "platform/governors.h"

static const char *sys;

#define CPU "devices/system/cpu/"
#define POLICY0 CPU "cpufreq/policy0/"
#define GPU "class/devfreq/ff400000.gpu/"
#define DMC "class/devfreq/dmc/"

/* The R36H's (RK3326: four cores under one policy, a Mali-G31 and the
 * memory's controller under devfreq), its governors as a port started from
 * EmulationStation's list has them. */
static void r36h(const char *tag) {
    sys = scratch_dir(tag);
    scratch_write(sys, CPU "online", "0-3\n");
    scratch_write(sys, CPU "present", "0-3\n");
    scratch_write(sys, POLICY0 "scaling_governor", "performance\n");
    scratch_write(sys, POLICY0 "scaling_cur_freq", "1248000\n");
    scratch_write(sys, POLICY0 "scaling_min_freq", "408000\n");
    scratch_write(sys, POLICY0 "scaling_max_freq", "1248000\n");
    scratch_write(sys, POLICY0 "cpuinfo_max_freq", "1296000\n");
    scratch_write(sys, POLICY0 "affected_cpus", "0 1 2 3\n");
    scratch_write(sys, GPU "governor", "performance\n");
    scratch_write(sys, GPU "cur_freq", "520000000\n");
    scratch_write(sys, GPU "min_freq", "200000000\n");
    scratch_write(sys, GPU "max_freq", "520000000\n");
    scratch_write(sys, GPU "available_frequencies", "520000000 480000000 400000000 300000000 200000000\n");
    scratch_write(sys, DMC "governor", "performance\n");
    scratch_write(sys, DMC "cur_freq", "666000000\n");
    scratch_write(sys, DMC "min_freq", "194000000\n");
    scratch_write(sys, DMC "max_freq", "666000000\n");
    scratch_write(sys, DMC "available_frequencies", "194000000 328000000 450000000 666000000\n");
}

static const char *line(void) {
    static char buf[600];
    memset(buf, '#', sizeof buf);
    return dxl_governors_line(sys, buf, sizeof buf);
}

/* A port as dArkOS plays it: every governor performance, each clock at the
 * top of its range; the GPU before the memory. */
static void test_a_port_on_the_r36h(void) {
    r36h("gov-port");
    CHECK_STR(line(), "cores 0-3; cpu0 performance 1248 MHz, 408-1248 of 1296; "
                      "ff400000.gpu performance 520 MHz, 200-520 of 520; dmc performance 666 MHz, 194-666 of 666");
    scratch_remove(sys);
}

/* Cores a firmware's power mode has switched off (spruceOS's menu keeps two
 * of four): those online, of those there. */
static void test_cores_off(void) {
    r36h("gov-cores");
    scratch_write(sys, CPU "online", "0-1\n");
    CHECK_STR(line(), "cores 0-1 of 0-3; cpu0 performance 1248 MHz, 408-1248 of 1296; "
                      "ff400000.gpu performance 520 MHz, 200-520 of 520; dmc performance 666 MHz, 194-666 of 666");
    scratch_remove(sys);
}

/* A kernel with no cpufreq/policy folders: the first core's own folder. */
static void test_first_cores_folder(void) {
    sys = scratch_dir("gov-cpu0");
    scratch_write(sys, CPU "online", "0-3\n");
    scratch_write(sys, CPU "cpu0/cpufreq/scaling_governor", "interactive\n");
    scratch_write(sys, CPU "cpu0/cpufreq/scaling_cur_freq", "1800000\n");
    scratch_write(sys, CPU "cpu0/cpufreq/scaling_min_freq", "480000\n");
    scratch_write(sys, CPU "cpu0/cpufreq/scaling_max_freq", "1800000\n");
    scratch_write(sys, CPU "cpu0/cpufreq/cpuinfo_max_freq", "2000000\n");
    CHECK_STR(line(), "cores 0-3; cpu0 interactive 1800 MHz, 480-1800 of 2000");
    scratch_remove(sys);
}

/* Two clusters and a third (a Snapdragon's), each a policy named by its
 * first core, in the cores' order, not the names': 0, 4, 10. One says its
 * governor alone, one no governor. */
static void test_clusters(void) {
    sys = scratch_dir("gov-clusters");
    scratch_write(sys, CPU "online", "0-11\n");
    scratch_write(sys, CPU "present", "0-11\n");
    scratch_write(sys, CPU "cpufreq/policy10/scaling_governor", "schedutil\n");
    scratch_write(sys, CPU "cpufreq/policy10/scaling_cur_freq", "2841600\n");
    scratch_write(sys, CPU "cpufreq/policy10/scaling_min_freq", "844800\n");
    scratch_write(sys, CPU "cpufreq/policy10/scaling_max_freq", "2841600\n");
    scratch_write(sys, CPU "cpufreq/policy10/cpuinfo_max_freq", "2841600\n");
    scratch_write(sys, CPU "cpufreq/policy4/scaling_governor", "schedutil\n");
    scratch_write(sys, CPU "cpufreq/policy4/scaling_setspeed", "<unsupported>\n");
    scratch_write(sys, CPU "cpufreq/policy0/scaling_cur_freq", "300000\n");
    scratch_write(sys, CPU "cpufreq/policy0/scaling_min_freq", "<unsupported>\n");
    scratch_write(sys, CPU "cpufreq/policy0/scaling_max_freq", "1804800\n");
    scratch_write(sys, CPU "cpufreq/policy0/cpuinfo_max_freq", "1804800\n");
    scratch_write(sys, CPU "cpufreq/policyX/scaling_governor", "none of ours\n");
    CHECK_STR(line(), "cores 0-11; cpu0 300 MHz of 1805; cpu4 schedutil; cpu10 schedutil 2842 MHz, 845-2842 of 2842");
    scratch_remove(sys);
}

/* A devfreq device whose kernel leaves its limits unset, 0 or the largest
 * number there is: the range its list of clocks gives; with no list, none.
 * One with its range and no clock now. */
static void test_limits_unset(void) {
    sys = scratch_dir("gov-unset");
    scratch_write(sys, "class/devfreq/1800000.gpu/governor", "simple_ondemand\n");
    scratch_write(sys, "class/devfreq/1800000.gpu/cur_freq", "420000000\n");
    scratch_write(sys, "class/devfreq/1800000.gpu/min_freq", "0\n");
    scratch_write(sys, "class/devfreq/1800000.gpu/max_freq", "18446744073709551615\n");
    scratch_write(sys, "class/devfreq/1800000.gpu/available_frequencies", "120000000 240000000 420000000 648000000 \n");
    scratch_write(sys, "class/devfreq/bus/governor", "userspace\n");
    scratch_write(sys, "class/devfreq/bus/cur_freq", "100000000\n");
    scratch_write(sys, "class/devfreq/bus/min_freq", "0\n");
    scratch_write(sys, "class/devfreq/bus/max_freq", "0\n");
    scratch_write(sys, "class/devfreq/ddr/governor", "powersave\n");
    scratch_write(sys, "class/devfreq/ddr/min_freq", "400000000\n");
    scratch_write(sys, "class/devfreq/ddr/max_freq", "800000000\n");
    /* And a clock now that is no clock's: left out as a limit is. */
    scratch_write(sys, "class/devfreq/zram/governor", "userspace\n");
    scratch_write(sys, "class/devfreq/zram/cur_freq", "18446744073709551615\n");
    CHECK_STR(line(), "1800000.gpu simple_ondemand 420 MHz, 120-648 of 648; bus userspace 100 MHz; "
                      "ddr powersave 400-800 MHz; zram userspace");
    scratch_remove(sys);
}

/* The GPU's device by its name, whatever its case, before the others:
 * ARM's mali and a vendor's own beside the .gpu and kgsl of the other tests. */
static void test_gpu_names(void) {
    sys = scratch_dir("gov-gpus");
    scratch_write(sys, "class/devfreq/aaa/governor", "bus_ondemand\n");
    scratch_write(sys, "class/devfreq/soc:GPU0/governor", "performance\n");
    scratch_write(sys, "class/devfreq/13000000.mali/governor", "simple_ondemand\n");
    CHECK_STR(line(), "13000000.mali simple_ondemand; soc:GPU0 performance; aaa bus_ondemand");
    scratch_remove(sys);
}

/* A device's name longer than the 63 letters there is room for is left out,
 * one of 63 said whole. */
static void test_long_names(void) {
    sys = scratch_dir("gov-long");
    char fits[64], too_long[65], rel[160], want[96];
    memset(fits, 'a', 63);
    fits[63] = '\0';
    memset(too_long, 'b', 64);
    too_long[64] = '\0';
    snprintf(rel, sizeof rel, "class/devfreq/%s/governor", fits);
    scratch_write(sys, rel, "performance\n");
    snprintf(rel, sizeof rel, "class/devfreq/%s/governor", too_long);
    scratch_write(sys, rel, "performance\n");
    snprintf(want, sizeof want, "%s performance", fits);
    CHECK_STR(line(), want);
    scratch_remove(sys);
}

/* Of more than four devices, the GPU's and the first three by name, the rest
 * counted: a Snapdragon lists a dozen buses. */
static void test_many_devices(void) {
    sys = scratch_dir("gov-many");
    static const char *const names[] = { "soc:bus-e", "soc:bus-b", "kgsl-3d0", "soc:bus-a", "soc:bus-d", "soc:bus-c",
                                         ".hidden" };
    for (size_t i = 0; i < sizeof names / sizeof *names; i++) {
        char rel[96];
        snprintf(rel, sizeof rel, "class/devfreq/%s/governor", names[i]);
        scratch_write(sys, rel, i == 2 ? "msm-adreno-tz\n" : "bw_hwmon\n");
    }
    CHECK_STR(line(), "kgsl-3d0 msm-adreno-tz; soc:bus-a bw_hwmon; soc:bus-b bw_hwmon; soc:bus-c bw_hwmon; and 2 more");
    scratch_remove(sys);
}

/* A policy for each core, as a PC's driver gives them: the first four, the
 * rest counted. */
static void test_many_policies(void) {
    sys = scratch_dir("gov-pc");
    for (int i = 0; i < 6; i++) {
        char rel[96];
        snprintf(rel, sizeof rel, CPU "cpufreq/policy%d/scaling_governor", i);
        scratch_write(sys, rel, "powersave\n");
    }
    CHECK_STR(line(), "cpu0 powersave; cpu1 powersave; cpu2 powersave; cpu3 powersave; and 2 more");
    scratch_remove(sys);
}

/* More policies and devices than it keeps the names of (64 and 32): the
 * rest counted all the same. */
static void test_more_than_it_keeps(void) {
    sys = scratch_dir("gov-crowd");
    char rel[96];
    for (int i = 0; i < 70; i++) {
        snprintf(rel, sizeof rel, CPU "cpufreq/policy%d/scaling_governor", i);
        scratch_write(sys, rel, "schedutil\n");
    }
    for (int i = 0; i < 40; i++) {
        snprintf(rel, sizeof rel, "class/devfreq/bus%02d/governor", i);
        scratch_write(sys, rel, "bw_hwmon\n");
    }
    const char *said = line();
    CHECK(strncmp(said, "cpu", 3) == 0 && strstr(said, "; and 66 more; bus") != NULL);
    size_t n = strlen(said);
    CHECK(n > 13 && strcmp(said + n - 13, "; and 36 more") == 0);
    scratch_remove(sys);
}

/* More than four policies and devices that say nothing, their files not
 * ones to read: nothing, not a count of the rest alone. */
static void test_nothing_said_nothing_counted(void) {
    sys = scratch_dir("gov-mute");
    for (int i = 0; i < 6; i++) {
        char rel[96];
        snprintf(rel, sizeof rel, CPU "cpufreq/policy%d/stats", i);
        scratch_write(sys, rel, "none of ours\n");
        snprintf(rel, sizeof rel, "class/devfreq/bus%d/trans_stat", i);
        scratch_write(sys, rel, "none of ours\n");
    }
    CHECK_STR(line(), "");
    scratch_remove(sys);
}

/* No sysfs of the kind (another system's, or a folder that is not there):
 * nothing; and a line longer than its room cut within it. */
static void test_nothing_and_no_room(void) {
    sys = scratch_dir("gov-none");
    CHECK_STR(line(), "");
    char *gone = scratch_path(sys, "not/there");
    char buf[40];
    CHECK_STR(dxl_governors_line(gone, buf, sizeof buf), "");
    free(gone);
    scratch_remove(sys);

    r36h("gov-room");
    char small[32];
    memset(small, '#', sizeof small);
    CHECK(dxl_governors_line(sys, small, 24) == small);
    CHECK_STR(small, "cores 0-3; cpu0 perform");
    CHECK(small[24] == '#' && small[31] == '#');
    CHECK(dxl_governors_line(sys, small, 0) == small);
    CHECK_STR(small, "cores 0-3; cpu0 perform");   /* no room at all: untouched */
    scratch_remove(sys);
}

TEST_MAIN_BEGIN
    RUN(test_a_port_on_the_r36h);
    RUN(test_cores_off);
    RUN(test_first_cores_folder);
    RUN(test_clusters);
    RUN(test_limits_unset);
    RUN(test_gpu_names);
    RUN(test_long_names);
    RUN(test_many_devices);
    RUN(test_many_policies);
    RUN(test_more_than_it_keeps);
    RUN(test_nothing_said_nothing_counted);
    RUN(test_nothing_and_no_room);
TEST_MAIN_END
