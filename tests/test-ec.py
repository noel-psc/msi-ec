#!/usr/bin/env python3
"""Exercise the driver callbacks with an in-memory ACPI EC, without root."""

import os
from pathlib import Path
import re
import shlex
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "msi-ec.c").read_text()
HEADER = (ROOT / "ec_memory_configuration.h").read_text()
CONFIG = (ROOT / "msi-ec-config.h").read_text()


def function(name):
    return re.search(rf"^static [^\n]*\b{name}\([^;]*?\n\{{.*?^\}}", SOURCE, re.M | re.S)[0]


prelude = r"""
#include <assert.h>
#include <errno.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#define __init
#define __initconst
#define __initdata
#define pr_err(...) ((void)0)
#define U8_MAX UINT8_MAX
#define BIT(n) (1U << (n))
#define DEFINE_MUTEX(name) pthread_mutex_t name = PTHREAD_MUTEX_INITIALIZER
#define mutex_lock(lock) assert(!pthread_mutex_lock(lock))
#define mutex_unlock(lock) assert(!pthread_mutex_unlock(lock))
typedef uint8_t u8;
"""

adapter = r"""
struct device;
struct device_attribute;
struct rtc_time { int tm_mon, tm_mday, tm_year, tm_hour, tm_min, tm_sec; };
static DEFINE_MUTEX(ec_rmw_mutex);
static bool debug, conf_loaded;
static char *firmware;
static struct msi_ec_conf conf;
static u8 registers[256];
static unsigned reads[256], writes[256];
static int read_error = -1, write_error = -1;

static int ec_read(u8 addr, u8 *value)
{
    reads[addr]++;
    if (addr == read_error)
        return -EIO;
    *value = registers[addr];
    return 0;
}

static int ec_write(u8 addr, u8 value)
{
    /* Check that both the direct and read-modify-write paths own the lock. */
    assert(pthread_mutex_trylock(&ec_rmw_mutex) == EBUSY);
    writes[addr]++;
    if (addr == write_error)
        return -EIO;
    registers[addr] = value;
    return 0;
}

static int sysfs_emit(char *buf, const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    int ret;
    if (!strcmp(fmt, "%ptR\n")) {
        const struct rtc_time *t = va_arg(args, struct rtc_time *);
        ret = snprintf(buf, 4096, "%04d-%02d-%02dT%02d:%02d:%02d\n",
                       t->tm_year + 1900, t->tm_mon + 1, t->tm_mday,
                       t->tm_hour, t->tm_min, t->tm_sec);
    } else {
        ret = vsnprintf(buf, 4096, fmt, args);
    }
    va_end(args);
    return ret;
}

static int sysfs_emit_at(char *buf, int offset, const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    int ret = vsnprintf(buf + offset, 4096 - offset, fmt, args);
    va_end(args);
    return ret;
}

static bool sysfs_streq(const char *name, const char *user)
{
    size_t n = strlen(name);
    return !strncmp(name, user, n) && (!user[n] || !strcmp(user + n, "\n"));
}

static int match_string(const char **names, size_t len, const char *name)
{
    for (size_t i = 0; i < len && names[i]; i++) {
        if (!strcmp(names[i], name))
            return i;
    }
    return -EINVAL;
}
"""

checks = r"""
#define SHOW(which) which##_show(NULL, NULL, buf)
#define STORE(which, value) which##_store(NULL, NULL, value, strlen(value))

static void check_ec_access(void)
{
    u8 bytes[256] = {0};
    assert(msi_ec_read(-1, bytes) == -EOPNOTSUPP);
    assert(msi_ec_write(MSI_EC_ADDR_UNSUPP, 0xff) == -EOPNOTSUPP);
    assert(ec_update_bits(MSI_EC_ADDR_UNSUPP, 1, true) == -EOPNOTSUPP);
    assert(ec_read_seq(0xff, bytes, 2) == -EOPNOTSUPP);
    assert(!reads[0xff] && !reads[1] && !writes[1]);
    assert(!ec_read_seq(0, bytes, sizeof(bytes)) && reads[0xff] == 1);

    registers[0x98] = 0x23;
    read_error = 0x98;
    assert(ec_update_bits(0x98, 0x80, true) == -EIO && !writes[0x98]);
    read_error = -1;
    assert(!ec_update_bits(0x98, 0x80, true) && registers[0x98] == 0xa3);
    assert(!ec_update_bits(0x98, 0x03, false) && registers[0x98] == 0xa0);
    write_error = 0x98;
    assert(ec_update_bits(0x98, 0x80, false) == -EIO && registers[0x98] == 0xa0);
    write_error = -1;
}

static void *set_test_bit(void *data)
{
    const unsigned *bit = data;
    assert(!ec_set_bit(0x98, *bit, true));
    return NULL;
}

static void check_concurrent_updates(void)
{
    pthread_t workers[2];
    unsigned bits[] = {0, 1};

    for (unsigned i = 0; i < 2; i++)
        assert(!pthread_create(&workers[i], NULL, set_test_bit, &bits[i]));
    for (unsigned i = 0; i < 2; i++)
        assert(!pthread_join(workers[i], NULL));
    assert(registers[0x98] == 0xa3);
}

static void check_fan_contract(void)
{
    char buf[4096];
    firmware = "15PLIMS1.107";
    assert(load_configuration() == -EOPNOTSUPP && !conf_loaded);
    firmware = NULL;
    memcpy(registers + MSI_EC_FW_VERSION_ADDRESS, "15PLIMS1.106", MSI_EC_FW_VERSION_LENGTH);
    assert(!load_configuration() && conf_loaded);
    unsigned first = reads[MSI_EC_FW_VERSION_ADDRESS];
    assert(SHOW(fw_version) == 13 && !strcmp(buf, "15PLIMS1.106\n"));
    assert(reads[MSI_EC_FW_VERSION_ADDRESS] == first);
    assert(SHOW(debug_fw_version) == 13 && reads[MSI_EC_FW_VERSION_ADDRESS] == first + 1);

    assert(SHOW(available_shift_modes) > 0 && !strcmp(buf, "turbo\nsport\neco\ncomfort\n"));
    assert(SHOW(available_fan_modes) > 0 && !strcmp(buf, "auto\nsilent\nadvanced\n"));
    const char *modes[] = { "eco", "comfort", "sport", "turbo" };
    const u8 raw[] = { 0xc2, 0xc1, 0xc4, 0xc5 };
    for (size_t i = 0; i < sizeof(raw); i++) {
        assert(STORE(shift_mode, modes[i]) == (ssize_t)strlen(modes[i]));
        assert(registers[0xd2] == raw[i]);
        assert(SHOW(shift_mode) > 0);
        buf[strcspn(buf, "\n")] = '\0';
        assert(!strcmp(buf, modes[i]));
    }
    assert(!writes[0xd3]);
    assert(STORE(shift_mode, "not-a-mode") == -EINVAL && writes[0xd2] == 4);
    write_error = 0xd2;
    assert(STORE(shift_mode, "eco") == -EIO && registers[0xd2] == 0xc5);
    write_error = -1;
    assert(STORE(fan_mode, "auto\n") == 5 && registers[0xd4] == 0x0d);
    assert(SHOW(fan_mode) == 5 && !strcmp(buf, "auto\n"));
    registers[0xd2] = registers[0xd4] = 0x80;
    assert(SHOW(shift_mode) > 0 && !strcmp(buf, "unspecified\n"));
    assert(SHOW(fan_mode) > 0 && !strcmp(buf, "unknown (128)\n"));
    assert(!ec_set_bit(conf.cooler_boost.address, conf.cooler_boost.bit, false));
    assert(registers[0x98] == 0x23);
    bool on;
    assert(!ec_check_bit(conf.cooler_boost.address, conf.cooler_boost.bit, &on) && !on);
    registers[0x68] = 43;
    assert(SHOW(cpu_realtime_temperature) == 3 && !strcmp(buf, "43\n"));
    registers[0x68] = 55;
    assert(SHOW(cpu_realtime_temperature) == 3 && !strcmp(buf, "55\n"));
    registers[0x80] = 49;
    assert(SHOW(gpu_realtime_temperature) == 3 && !strcmp(buf, "49\n"));
    registers[0x80] = 51;
    assert(SHOW(gpu_realtime_temperature) == 3 && !strcmp(buf, "51\n"));
}

static void check_firmware_date(void)
{
    char buf[4096];
    const u8 date = MSI_EC_FW_DATE_ADDRESS;
    const u8 time = MSI_EC_FW_TIME_ADDRESS;

    assert(SHOW(fw_release_date) == -ENODATA);
    memcpy(registers + date, "12232025", MSI_EC_FW_DATE_LENGTH);
    memcpy(registers + time, "18:19:20", MSI_EC_FW_TIME_LENGTH);
    read_error = time + 1;
    assert(SHOW(fw_release_date) == -EIO);
    read_error = -1;
    assert(SHOW(fw_release_date) == 20 && !strcmp(buf, "2025-12-23T18:19:20\n"));
    read_error = date;
    const unsigned count = reads[date];
    assert(SHOW(fw_release_date) == 20 && reads[date] == count);
    read_error = -1;
}

int main(void)
{
    check_ec_access();
    check_concurrent_updates();
    check_fan_contract();
    check_firmware_date();
    puts("EC address boundaries, write errors, mode ABI, firmware cache and live temperatures passed");
}
"""

cache = SOURCE[SOURCE.index("/* Serializes first reads"):SOURCE.index("static inline const char *str_left_right")]
head_functions = (
    "msi_ec_valid_address", "msi_ec_read", "msi_ec_write", "ec_read_seq",
    "ec_update_bits", "ec_check_by_mask", "ec_set_bit", "ec_check_bit",
    "ec_get_firmware_version",
)
callbacks = (
    "load_configuration", "fw_version_show", "debug_fw_version_show",
    "ec_get_firmware_release_date", "fw_release_date_show",
    "ec_available_modes", "ec_show_mode", "ec_store_mode", "available_shift_modes_show",
    "shift_mode_show", "shift_mode_store", "available_fan_modes_show", "fan_mode_show",
    "fan_mode_store", "cpu_realtime_temperature_show", "gpu_realtime_temperature_show",
)
with tempfile.TemporaryDirectory(prefix="msi-ec-check-") as temporary:
    c_file = Path(temporary) / "test.c"
    executable = c_file.with_suffix("")
    c_file.write_text("\n".join((
        prelude, HEADER.replace("#include <linux/types.h>", ""), CONFIG, adapter,
        *(function(name) for name in head_functions), cache,
        *(function(name) for name in callbacks), checks,
    )))
    compiler = shlex.split(os.environ.get("CC", "cc"))
    subprocess.run([*compiler, "-std=gnu11", "-O2", "-Wall", "-Wextra", "-Werror",
                    "-Wno-unused-parameter", "-Wno-pointer-sign", "-pthread",
                    str(c_file), "-o", str(executable)], check=True)
    subprocess.run([str(executable)], cwd=temporary, check=True)
