// SPDX-License-Identifier: GPL-2.0-or-later

/*
 * msi-ec.c - Embedded Controller driver for MSI laptops.
 *
 * This driver registers a platform driver at /sys/devices/platform/msi-ec
 * The list of supported attributes is available in the docs/sysfs-platform-msi-ec file
 *
 * In addition to these platform device attributes the driver
 * registers itself in the Linux power_supply subsystem and is
 * available to userspace under /sys/class/power_supply/<power_supply>:
 *
 *   charge_control_start_threshold
 *   charge_control_end_threshold
 *
 * This driver also registers available led class devices for
 * mute, micmute and keyboard_backlight leds
 *
 * This driver might not work on other laptops produced by MSI. Also, and until
 * future enhancements, no DMI data are used to identify your compatibility
 *
 */

#define pr_fmt(fmt) KBUILD_MODNAME ": " fmt

#include "ec_memory_configuration.h"

#include <acpi/battery.h>
#include <linux/acpi.h>
#include <linux/device.h>
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/leds.h>
#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/platform_device.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/string.h>
#include <linux/slab.h>
#include <linux/version.h>
#include <linux/rtc.h>
#include <linux/string_choices.h>

/* Serialize every driver write against read-modify-write sequences. */
static DEFINE_MUTEX(ec_rmw_mutex);

#include "msi-ec-config.h"

static bool conf_loaded = false;
static struct msi_ec_conf conf; // current configuration

static char *firmware = NULL;
module_param(firmware, charp, 0);
MODULE_PARM_DESC(firmware, "Load a configuration for a specified firmware version");

static bool debug = false;
module_param(debug, bool, 0);
MODULE_PARM_DESC(debug, "Load the driver in the debug mode, exporting the debug attributes");

// ============================================================ //
// Helper functions
// ============================================================ //

static bool msi_ec_valid_address(int addr)
{
	return addr >= 0 && addr <= U8_MAX;
}

static int msi_ec_read(int addr, u8 *value)
{
	if (!msi_ec_valid_address(addr))
		return -EOPNOTSUPP;
	return ec_read(addr, value);
}

static int msi_ec_write(int addr, u8 value)
{
	int ret;

	if (!msi_ec_valid_address(addr))
		return -EOPNOTSUPP;
	mutex_lock(&ec_rmw_mutex);
	ret = ec_write(addr, value);
	mutex_unlock(&ec_rmw_mutex);
	return ret;
}

static int ec_read_seq(int addr, u8 *buf, size_t len)
{
	if (!msi_ec_valid_address(addr) || len > (size_t)(U8_MAX + 1 - addr))
		return -EOPNOTSUPP;

	for (size_t i = 0; i < len; i++) {
		int ret = ec_read(addr + i, buf + i);

		if (ret < 0)
			return ret;
	}
	return 0;
}

static int ec_update_bits(int addr, u8 mask, bool set)
{
	int ret;
	u8 stored;

	mutex_lock(&ec_rmw_mutex);
	ret = msi_ec_read(addr, &stored);
	if (!ret)
		ret = ec_write(addr, set ? stored | mask : stored & ~mask);
	mutex_unlock(&ec_rmw_mutex);
	return ret;
}

static int ec_check_by_mask(int addr, u8 mask, bool *output)
{
	int result;
	u8 stored;

	result = msi_ec_read(addr, &stored);
	if (result < 0)
		return result;

	*output = ((stored & mask) == mask);

	return 0;
}

static int ec_set_bit(int addr, u8 bit, bool value)
{
	return ec_update_bits(addr, BIT(bit), value);
}

static int ec_check_bit(int addr, u8 bit, bool *output)
{
	return ec_check_by_mask(addr, BIT(bit), output);
}

static int ec_get_firmware_version(u8 buf[MSI_EC_FW_VERSION_LENGTH + 1])
{
	int result;

	memset(buf, 0, MSI_EC_FW_VERSION_LENGTH + 1);
	result = ec_read_seq(MSI_EC_FW_VERSION_ADDRESS, buf,
			     MSI_EC_FW_VERSION_LENGTH);
	if (result < 0)
		return result;

	return MSI_EC_FW_VERSION_LENGTH + 1;
}

/* Serializes first reads from sysfs; module init runs before publication. */
static DEFINE_MUTEX(fw_info_mutex);
static u8 fw_version_cache[MSI_EC_FW_VERSION_LENGTH + 1];
static struct rtc_time fw_release_date_cache;
static bool fw_version_cached;
static bool fw_release_date_cached;

static int cache_firmware_version(void)
{
	int result;

	if (fw_version_cached)
		return 0;

	result = ec_get_firmware_version(fw_version_cache);
	if (result < 0)
		return result;

	fw_version_cached = true;
	return 0;
}

static inline const char *str_left_right(bool v)
{
	return v ? "left" : "right";
}

static int direction_is_left(const char *s, bool *res)
{
	if (!s)
		return -EINVAL;

	switch (s[0]) {
	case 'l':
	case 'L':
		*res = true;
		return 0;
	case 'r':
	case 'R':
		*res = false;
		return 0;
	default:
		break;
	}

	return -EINVAL;
}

// ============================================================ //
// Sysfs power_supply subsystem
// ============================================================ //

static int get_end_threshold(u8 *out)
{
	u8 rdata;
	int result;

	result = msi_ec_read(conf.charge_control_address, &rdata);
	if (result < 0)
		return result;

	rdata &= ~BIT(7); // last 7 bits contain the threshold

	// the thresholds are unknown
	if (rdata == 0)
		return -ENODATA;

	if (rdata < 10 || rdata > 100)
		return -EINVAL;

	*out = rdata;
	return 0;
}

static int set_end_threshold(u8 value)
{
	if (value < 10 || value > 100)
		return -EINVAL;

	return msi_ec_write(conf.charge_control_address, value | BIT(7));
}

static ssize_t
charge_control_start_threshold_show(struct device *device,
				    struct device_attribute *attr, char *buf)
{
	int result;
	u8 threshold;

	result = get_end_threshold(&threshold);

	if (result == -ENODATA)
		return sysfs_emit(buf, "0\n");
	else if (result < 0)
		return result;

	return sysfs_emit(buf, "%u\n", threshold - 10);
}

static ssize_t
charge_control_start_threshold_store(struct device *dev,
				     struct device_attribute *attr,
				     const char *buf, size_t count)
{
	int result;
	u8 threshold;

	result = kstrtou8(buf, 10, &threshold);
	if (result < 0)
		return result;

	/*
	 * The start threshold is modelled as "end threshold - 10", so the
	 * upper bound has to be checked before adding 10: set_end_threshold()
	 * takes a u8, so threshold + 10 is evaluated as an int and truncated
	 * back to u8 - with threshold = 250 the 260 wraps around to 4. That
	 * happens to fall into the rejected range, but by coincidence rather
	 * than by check.
	 */
	if (threshold > 90)
		return -EINVAL;

	result = set_end_threshold(threshold + 10);
	if (result < 0)
		return result;

	return count;
}

static ssize_t charge_control_end_threshold_show(struct device *device,
						 struct device_attribute *attr,
						 char *buf)
{
	int result;
	u8 threshold;

	result = get_end_threshold(&threshold);

	if (result == -ENODATA)
		return sysfs_emit(buf, "0\n");
	else if (result < 0)
		return result;

	return sysfs_emit(buf, "%u\n", threshold);
}

static ssize_t charge_control_end_threshold_store(struct device *dev,
						  struct device_attribute *attr,
						  const char *buf, size_t count)
{
	int result;
	u8 threshold;

	result = kstrtou8(buf, 10, &threshold);
	if (result < 0)
		return result;

	result = set_end_threshold(threshold);
	if (result < 0)
		return result;

	return count;
}

static DEVICE_ATTR_RW(charge_control_start_threshold);
static DEVICE_ATTR_RW(charge_control_end_threshold);

static struct attribute *msi_battery_attrs[] = {
	&dev_attr_charge_control_start_threshold.attr,
	&dev_attr_charge_control_end_threshold.attr,
	NULL
};

ATTRIBUTE_GROUPS(msi_battery);

#if (LINUX_VERSION_CODE >= KERNEL_VERSION(6,2,0))
static int msi_battery_add(struct power_supply *battery,
			   struct acpi_battery_hook *hook)
#else
static int msi_battery_add(struct power_supply *battery)
#endif
{
	return device_add_groups(&battery->dev, msi_battery_groups);
}

#if (LINUX_VERSION_CODE >= KERNEL_VERSION(6,2,0))
static int msi_battery_remove(struct power_supply *battery,
			      struct acpi_battery_hook *hook)
#else
static int msi_battery_remove(struct power_supply *battery)
#endif
{
	device_remove_groups(&battery->dev, msi_battery_groups);
	return 0;
}

static struct acpi_battery_hook battery_hook = {
	.add_battery = msi_battery_add,
	.remove_battery = msi_battery_remove,
	.name = MSI_EC_DRIVER_NAME,
};

static void msi_battery_hook_release(void *data)
{
	battery_hook_unregister(data);
}

// ============================================================ //
// Sysfs platform device attributes (root)
// ============================================================ //

static ssize_t webcam_common_show(int address, char *buf, bool inverted)
{
	int result;
	bool value;

	result = ec_check_bit(address, conf.webcam.bit, &value);
	if (result < 0)
		return result;

	return sysfs_emit(buf, "%s\n", str_on_off(value ^ inverted));
}

static ssize_t webcam_common_store(int address,
				   const char *buf,
				   size_t count,
				   bool inverted)
{
	int result;
	bool value;

	result = kstrtobool(buf, &value);
	if (result)
		return result;

	result = ec_set_bit(address, conf.webcam.bit, value ^ inverted);
	if (result < 0)
		return result;

	return count;
}

static ssize_t webcam_show(struct device *device,
			   struct device_attribute *attr,
			   char *buf)
{
	return webcam_common_show(conf.webcam.address, buf, false);
}

static ssize_t webcam_store(struct device *dev,
			    struct device_attribute *attr,
			    const char *buf, size_t count)
{
	return webcam_common_store(conf.webcam.address, buf, count, false);
}

static ssize_t webcam_block_show(struct device *device,
				 struct device_attribute *attr,
				 char *buf)
{
	return webcam_common_show(conf.webcam.block_address, buf, true);
}

static ssize_t webcam_block_store(struct device *dev,
				  struct device_attribute *attr,
				  const char *buf, size_t count)
{
	return webcam_common_store(conf.webcam.block_address, buf, count, true);
}

static ssize_t fn_key_show(struct device *device, struct device_attribute *attr,
			   char *buf)
{
	int result;
	bool value;

	result = ec_check_bit(conf.fn_win_swap.address, conf.fn_win_swap.bit, &value);
	if (result < 0)
		return result;

	value ^= conf.fn_win_swap.invert; // invert the direction for some laptops
	value = !value; // fn key position is the opposite of win key

	return sysfs_emit(buf, "%s\n", str_left_right(value));
}

static ssize_t fn_key_store(struct device *dev, struct device_attribute *attr,
			    const char *buf, size_t count)
{
	int result;
	bool value;

	result = direction_is_left(buf, &value);
	if (result < 0)
		return result;

	value ^= conf.fn_win_swap.invert; // invert the direction for some laptops
	value = !value; // fn key position is the opposite of win key

	result = ec_set_bit(conf.fn_win_swap.address, conf.fn_win_swap.bit, value);

	if (result < 0)
		return result;

	return count;
}

static ssize_t win_key_show(struct device *device,
			    struct device_attribute *attr, char *buf)
{
	int result;
	bool value;

	result = ec_check_bit(conf.fn_win_swap.address, conf.fn_win_swap.bit, &value);
	if (result < 0)
		return result;

	value ^= conf.fn_win_swap.invert; // invert the direction for some laptops

	return sysfs_emit(buf, "%s\n", str_left_right(value));
}

static ssize_t win_key_store(struct device *dev, struct device_attribute *attr,
			     const char *buf, size_t count)
{
	int result;
	bool value;

	result = direction_is_left(buf, &value);
	if (result < 0)
		return result;

	value ^= conf.fn_win_swap.invert; // invert the direction for some laptops

	result = ec_set_bit(conf.fn_win_swap.address, conf.fn_win_swap.bit, value);

	if (result < 0)
		return result;

	return count;
}

static ssize_t cooler_boost_show(struct device *device,
				 struct device_attribute *attr, char *buf)
{
	int result;
	bool value;

	result = ec_check_bit(conf.cooler_boost.address, conf.cooler_boost.bit, &value);
	if (result < 0)
		return result;

	return sysfs_emit(buf, "%s\n", str_on_off(value));
}

static ssize_t cooler_boost_store(struct device *dev,
				  struct device_attribute *attr,
				  const char *buf, size_t count)
{
	int result;
	bool value;

	result = kstrtobool(buf, &value);
	if (result)
		return result;

	result = ec_set_bit(conf.cooler_boost.address, conf.cooler_boost.bit, value);
	if (result < 0)
		return result;

	return count;
}

static ssize_t ec_available_modes(const struct msi_ec_mode *mode, char *buf)
{
	int count = 0;

	for (; mode->name; mode++) {
		int ret = sysfs_emit_at(buf, count, "%s\n", mode->name);

		if (ret < 0)
			return ret;
		count += ret;
	}
	return count;
}

static ssize_t ec_show_mode(int addr, const struct msi_ec_mode *mode,
			    bool has_unspecified, char *buf)
{
	u8 value;
	int ret = msi_ec_read(addr, &value);

	if (ret < 0)
		return ret;
	if (has_unspecified && value == 0x80)
		return sysfs_emit(buf, "unspecified\n");

	for (; mode->name; mode++) {
		if (value == mode->value)
			return sysfs_emit(buf, "%s\n", mode->name);
	}
	return sysfs_emit(buf, "unknown (%u)\n", value);
}

static ssize_t ec_store_mode(int addr, const struct msi_ec_mode *mode,
			     const char *buf, size_t count)
{
	for (; mode->name; mode++) {
		if (sysfs_streq(mode->name, buf)) {
			int ret = msi_ec_write(addr, mode->value);

			if (ret < 0)
				return ret;
			return count;
		}
	}
	return -EINVAL;
}

static ssize_t available_shift_modes_show(struct device *dev,
					  struct device_attribute *attr, char *buf)
{
	return ec_available_modes(conf.shift_mode.modes, buf);
}

static ssize_t shift_mode_show(struct device *dev, struct device_attribute *attr,
			       char *buf)
{
	return ec_show_mode(conf.shift_mode.address, conf.shift_mode.modes, true, buf);
}

static ssize_t shift_mode_store(struct device *dev, struct device_attribute *attr,
				const char *buf, size_t count)
{
	return ec_store_mode(conf.shift_mode.address, conf.shift_mode.modes, buf, count);
}

static ssize_t super_battery_show(struct device *device,
				  struct device_attribute *attr, char *buf)
{
	int result;
	bool enabled;

	result = ec_check_by_mask(conf.super_battery.address,
				  conf.super_battery.mask,
				  &enabled);
	if (result < 0)
		return result;

	return sysfs_emit(buf, "%s\n", str_on_off(enabled));
}

static ssize_t super_battery_store(struct device *dev,
				   struct device_attribute *attr,
				   const char *buf, size_t count)
{
	int result;
	bool value;

	result = kstrtobool(buf, &value);
	if (result)
		return result;

	result = ec_update_bits(conf.super_battery.address, conf.super_battery.mask, value);

	if (result < 0)
		return result;

	return count;
}

static ssize_t available_fan_modes_show(struct device *dev,
					struct device_attribute *attr, char *buf)
{
	return ec_available_modes(conf.fan_mode.modes, buf);
}

static ssize_t fan_mode_show(struct device *dev, struct device_attribute *attr,
			     char *buf)
{
	return ec_show_mode(conf.fan_mode.address, conf.fan_mode.modes, false, buf);
}

static ssize_t fan_mode_store(struct device *dev, struct device_attribute *attr,
			      const char *buf, size_t count)
{
	return ec_store_mode(conf.fan_mode.address, conf.fan_mode.modes, buf, count);
}

static ssize_t fw_version_show(struct device *device,
			       struct device_attribute *attr, char *buf)
{
	ssize_t result;

	mutex_lock(&fw_info_mutex);
	result = cache_firmware_version();
	if (!result)
		result = sysfs_emit(buf, "%s\n", fw_version_cache);
	mutex_unlock(&fw_info_mutex);

	return result;
}

static ssize_t debug_fw_version_show(struct device *device,
				     struct device_attribute *attr, char *buf)
{
	u8 rdata[MSI_EC_FW_VERSION_LENGTH + 1];
	int result;

	result = ec_get_firmware_version(rdata);
	if (result < 0)
		return result;

	return sysfs_emit(buf, "%s\n", rdata);
}

static int ec_get_firmware_release_date(struct rtc_time *time)
{
	u8 rdate[MSI_EC_FW_DATE_LENGTH + 1];
	u8 rtime[MSI_EC_FW_TIME_LENGTH + 1];
	int result;

	memset(rdate, 0, sizeof(rdate));
	result = ec_read_seq(MSI_EC_FW_DATE_ADDRESS, rdate,
			     MSI_EC_FW_DATE_LENGTH);
	if (result < 0)
		return result;

	result = sscanf(rdate, "%02d%02d%04d", &time->tm_mon, &time->tm_mday, &time->tm_year);
	if (result != 3)
		return -ENODATA;

	/* the number of months since January and number of years since 1900 */
	time->tm_mon -= 1;
	time->tm_year -= 1900;

	memset(rtime, 0, sizeof(rtime));
	result = ec_read_seq(MSI_EC_FW_TIME_ADDRESS, rtime,
			     MSI_EC_FW_TIME_LENGTH);
	if (result < 0)
		return result;

	result = sscanf(rtime, "%02d:%02d:%02d", &time->tm_hour, &time->tm_min, &time->tm_sec);
	if (result != 3)
		return -ENODATA;

	return 0;
}

static ssize_t fw_release_date_show(struct device *device,
				    struct device_attribute *attr, char *buf)
{
	ssize_t result = 0;

	mutex_lock(&fw_info_mutex);
	if (!fw_release_date_cached) {
		result = ec_get_firmware_release_date(&fw_release_date_cache);
		if (!result)
			fw_release_date_cached = true;
	}
	if (!result)
		result = sysfs_emit(buf, "%ptR\n", &fw_release_date_cache);
	mutex_unlock(&fw_info_mutex);

	return result;
}

static DEVICE_ATTR_RW(webcam);
static DEVICE_ATTR_RW(webcam_block);
static DEVICE_ATTR_RW(fn_key);
static DEVICE_ATTR_RW(win_key);
static DEVICE_ATTR_RW(cooler_boost);
static DEVICE_ATTR_RO(available_shift_modes);
static DEVICE_ATTR_RW(shift_mode);
static DEVICE_ATTR_RW(super_battery);
static DEVICE_ATTR_RO(available_fan_modes);
static DEVICE_ATTR_RW(fan_mode);
static DEVICE_ATTR_RO(fw_version);
static DEVICE_ATTR_RO(fw_release_date);

static struct attribute *msi_root_attrs[] = {
	&dev_attr_webcam.attr,
	&dev_attr_webcam_block.attr,
	&dev_attr_fn_key.attr,
	&dev_attr_win_key.attr,
	&dev_attr_cooler_boost.attr,
	&dev_attr_available_shift_modes.attr,
	&dev_attr_shift_mode.attr,
	&dev_attr_super_battery.attr,
	&dev_attr_available_fan_modes.attr,
	&dev_attr_fan_mode.attr,
	&dev_attr_fw_version.attr,
	&dev_attr_fw_release_date.attr,
	NULL
};

// ============================================================ //
// Sysfs platform device attributes (cpu)
// ============================================================ //

static ssize_t cpu_realtime_temperature_show(struct device *device,
					     struct device_attribute *attr,
					     char *buf)
{
	u8 rdata;
	int result;

	result = msi_ec_read(conf.cpu.rt_temp_address, &rdata);
	if (result < 0)
		return result;

	return sysfs_emit(buf, "%i\n", rdata);
}

static ssize_t cpu_realtime_fan_speed_show(struct device *device,
					   struct device_attribute *attr,
					   char *buf)
{
	u8 rdata;
	int result;

	result = msi_ec_read(conf.cpu.rt_fan_speed_address, &rdata);
	if (result < 0)
		return result;

	return sysfs_emit(buf, "%i\n", rdata);
}

static struct device_attribute dev_attr_cpu_realtime_temperature = {
	.attr = {
		.name = "realtime_temperature",
		.mode = 0444,
	},
	.show = cpu_realtime_temperature_show,
};

static struct device_attribute dev_attr_cpu_realtime_fan_speed = {
	.attr = {
		.name = "realtime_fan_speed",
		.mode = 0444,
	},
	.show = cpu_realtime_fan_speed_show,
};

static struct attribute *msi_cpu_attrs[] = {
	&dev_attr_cpu_realtime_temperature.attr,
	&dev_attr_cpu_realtime_fan_speed.attr,
	NULL
};

// ============================================================ //
// Sysfs platform device attributes (gpu)
// ============================================================ //

static ssize_t gpu_realtime_temperature_show(struct device *device,
					     struct device_attribute *attr,
					     char *buf)
{
	u8 rdata;
	int result;

	result = msi_ec_read(conf.gpu.rt_temp_address, &rdata);
	if (result < 0)
		return result;

	return sysfs_emit(buf, "%i\n", rdata);
}

static ssize_t gpu_realtime_fan_speed_show(struct device *device,
					   struct device_attribute *attr,
					   char *buf)
{
	u8 rdata;
	int result;

	result = msi_ec_read(conf.gpu.rt_fan_speed_address, &rdata);
	if (result < 0)
		return result;

	return sysfs_emit(buf, "%i\n", rdata);
}

static struct device_attribute dev_attr_gpu_realtime_temperature = {
	.attr = {
		.name = "realtime_temperature",
		.mode = 0444,
	},
	.show = gpu_realtime_temperature_show,
};

static struct device_attribute dev_attr_gpu_realtime_fan_speed = {
	.attr = {
		.name = "realtime_fan_speed",
		.mode = 0444,
	},
	.show = gpu_realtime_fan_speed_show,
};

static struct attribute *msi_gpu_attrs[] = {
	&dev_attr_gpu_realtime_temperature.attr,
	&dev_attr_gpu_realtime_fan_speed.attr,
	NULL
};

// ============================================================ //
// Sysfs platform device attributes (debug)
// ============================================================ //

// Prints an EC memory dump in form of a table
static ssize_t ec_dump_show(struct device *device,
			    struct device_attribute *attr,
			    char *buf)
{
	int count = 0;
	char ascii_row[16]; // not null-terminated

	// print header
	count += sysfs_emit(
		buf,
		"|      | _0 _1 _2 _3 _4 _5 _6 _7 _8 _9 _a _b _c _d _e _f\n"
		"|------+------------------------------------------------\n");

	// print dump
	for (u8 i = 0x0; i <= 0xf; i++) {
		u8 addr_base = i * 16;

		count += sysfs_emit_at(buf, count, "| %#x_ |", i);
		for (u8 j = 0x0; j <= 0xf; j++) {
			u8 rdata;
			int result = msi_ec_read(addr_base + j, &rdata);
			if (result < 0)
				return result;

			count += sysfs_emit_at(buf, count, " %02x", rdata);
			ascii_row[j] = isascii(rdata) && isgraph(rdata) ? rdata : '.';
		}

		count += sysfs_emit_at(buf, count, "  |%.16s|\n", ascii_row);
	}

	return count;
}

// stores a value in the specified EC memory address. Format: "xx=xx", xx - hex u8
static ssize_t ec_set_store(struct device *dev, struct device_attribute *attr,
			    const char *buf, size_t count)
{
	if (count > 6) // "xx=xx\n" - 6 chars
		return -EINVAL;

	int result;

	char addr_s[3], val_s[3];
	result = sscanf(buf, "%2s=%2s", addr_s, val_s);
	if (result != 2)
		return -EINVAL;

	u8 addr, val;

	// convert addr
	result = kstrtou8(addr_s, 16, &addr);
	if (result < 0)
		return result;

	// convert val
	result = kstrtou8(val_s, 16, &val);
	if (result < 0)
		return result;

	// write val to EC[addr]
	result = msi_ec_write(addr, val);
	if (result < 0)
		return result;

	return count;
}

/*
 * ec_get: store the address first, then read the value. MAY BE UNSAFE - it
 * can read any EC address. The sysfs store and show are two separate calls,
 * so this interface is inherently unsuitable for concurrent use: two
 * processes overwrite each other's address. Use ec_dump for a full readout.
 */
static u8 ec_get_addr;

// ec_get. reads and stores the specified EC memory address. Format: "xx", xx - hex u8
static ssize_t ec_get_store(struct device *dev, struct device_attribute *attr,
			    const char *buf, size_t count)
{
	if (count > 3) // "xx\n" - 3 chars
		return -EINVAL;

	int result;
	char addr_s[3];

	result = sscanf(buf, "%2s", addr_s);
	if (result != 1)
		return -EINVAL;

	u8 addr;
	result = kstrtou8(addr_s, 16, &addr);
	if (result < 0)
		return result;
	WRITE_ONCE(ec_get_addr, addr);

	return count;
}

// ec_get. prints value of previously stored EC memory address
static ssize_t ec_get_show(struct device *device,
			   struct device_attribute *attr,
			   char *buf)
{
	u8 rdata;
	int result;

	result = msi_ec_read(READ_ONCE(ec_get_addr), &rdata);
	if (result < 0)
		return result;

	return sysfs_emit(buf, "%02x\n", rdata);
}

static DEVICE_ATTR_RO(ec_dump);
static DEVICE_ATTR_WO(ec_set);
static DEVICE_ATTR_RW(ec_get);

static struct device_attribute dev_attr_debug_fw_version = {
	.attr = {
		.name = "fw_version",
		.mode = 0444,
	},
	.show = debug_fw_version_show,
};

static struct attribute *msi_debug_attrs[] = {
	&dev_attr_debug_fw_version.attr,
	&dev_attr_ec_dump.attr,
	&dev_attr_ec_set.attr,
	&dev_attr_ec_get.attr,
	NULL
};

// ============================================================ //
// Sysfs leds subsystem
// ============================================================ //

static int micmute_led_sysfs_set(struct led_classdev *led_cdev,
				 enum led_brightness brightness)
{
	int result;

	result = ec_set_bit(conf.leds.micmute_led_address, conf.leds.bit, brightness);

	if (result < 0)
		return result;

	return 0;
}

static int mute_led_sysfs_set(struct led_classdev *led_cdev,
			      enum led_brightness brightness)
{
	int result;

	result = ec_set_bit(conf.leds.mute_led_address, conf.leds.bit, brightness);

	if (result < 0)
		return result;

	return 0;
}

static enum led_brightness kbd_bl_sysfs_get(struct led_classdev *led_cdev)
{
	u8 rdata;
	int result = msi_ec_read(conf.kbd_bl.bl_state_address, &rdata);
	if (result < 0)
		return 0;
	return rdata & MSI_EC_KBD_BL_STATE_MASK;
}

static int kbd_bl_sysfs_set(struct led_classdev *led_cdev,
			    enum led_brightness brightness)
{
	// By default, on an unregister event,
	// kernel triggers the setter with 0 brightness.
	if (led_cdev->flags & LED_UNREGISTERING)
		return 0;

	u8 wdata;
	if (brightness < 0 || brightness > 3)
		return -EINVAL;
	wdata = conf.kbd_bl.state_base_value | brightness;
	return msi_ec_write(conf.kbd_bl.bl_state_address, wdata);
}

static struct led_classdev micmute_led_cdev = {
	.name = "platform::micmute",
	.max_brightness = 1,
	.brightness_set_blocking = &micmute_led_sysfs_set,
	.default_trigger = "audio-micmute",
};

static struct led_classdev mute_led_cdev = {
	.name = "platform::mute",
	.max_brightness = 1,
	.brightness_set_blocking = &mute_led_sysfs_set,
	.default_trigger = "audio-mute",
};

static struct led_classdev msiacpi_led_kbdlight = {
	.name = "msiacpi::kbd_backlight",
	.max_brightness = 3,
	.flags = LED_BRIGHT_HW_CHANGED,
	.brightness_set_blocking = &kbd_bl_sysfs_set,
	.brightness_get = &kbd_bl_sysfs_get,
};

// ============================================================ //
// Sysfs platform driver
// ============================================================ //

static umode_t msi_ec_is_visible(struct kobject *kobj,
				 struct attribute *attr,
				 int idx)
{
	int address;

	if (!conf_loaded)
		return 0;

	/* root group */
	if (attr == &dev_attr_webcam.attr)
		address = conf.webcam.address;

	else if (attr == &dev_attr_webcam_block.attr)
		address = conf.webcam.block_address;

	else if (attr == &dev_attr_fn_key.attr ||
		 attr == &dev_attr_win_key.attr)
		address = conf.fn_win_swap.address;

	else if (attr == &dev_attr_cooler_boost.attr)
		address = conf.cooler_boost.address;

	else if (attr == &dev_attr_available_shift_modes.attr ||
		 attr == &dev_attr_shift_mode.attr)
		address = conf.shift_mode.address;

	else if (attr == &dev_attr_super_battery.attr)
		address = conf.super_battery.address;

	else if (attr == &dev_attr_available_fan_modes.attr ||
		 attr == &dev_attr_fan_mode.attr)
		address = conf.fan_mode.address;

	/* cpu group */
	else if (attr == &dev_attr_cpu_realtime_temperature.attr)
		address = conf.cpu.rt_temp_address;

	else if (attr == &dev_attr_cpu_realtime_fan_speed.attr)
		address = conf.cpu.rt_fan_speed_address;

	/* gpu group */
	else if (attr == &dev_attr_gpu_realtime_temperature.attr)
		address = conf.gpu.rt_temp_address;

	else if (attr == &dev_attr_gpu_realtime_fan_speed.attr)
		address = conf.gpu.rt_fan_speed_address;

/* Firmware metadata does not depend on a model register address. */
	else if (attr == &dev_attr_fw_version.attr ||
		 attr == &dev_attr_fw_release_date.attr)
		return attr->mode;

	else
		return 0;

	return msi_ec_valid_address(address) ? attr->mode : 0;
}

static struct attribute_group msi_root_group = {
	.is_visible = msi_ec_is_visible,
	.attrs = msi_root_attrs,
};

static struct attribute_group msi_cpu_group = {
	.name = "cpu",
	.is_visible = msi_ec_is_visible,
	.attrs = msi_cpu_attrs,
};
static struct attribute_group msi_gpu_group = {
	.name = "gpu",
	.is_visible = msi_ec_is_visible,
	.attrs = msi_gpu_attrs,
};

static const struct attribute_group msi_debug_group = {
	.name = "debug",
	.attrs = msi_debug_attrs,
};

/* the debug group is created separately if needed */
static const struct attribute_group *msi_platform_groups[] = {
	&msi_root_group,
	&msi_cpu_group,
	&msi_gpu_group,
	NULL
};

static int __init msi_platform_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;
	bool charge_control_supported;
	int ret;

	if (debug) {
		ret = devm_device_add_group(dev, &msi_debug_group);
		if (ret)
			return dev_err_probe(dev, ret, "Failed to add debug attributes\n");
	}

	if (!conf_loaded)
		return 0;

	if (conf.charge_control_address != MSI_EC_ADDR_UNSUPP) {
		/* Battery thresholds are supported only when bit 7 is set. */
		ret = ec_check_bit(conf.charge_control_address, 7,
				   &charge_control_supported);
		if (ret)
			return dev_err_probe(dev, ret, "Failed to read battery capabilities\n");

		if (charge_control_supported) {
			battery_hook_register(&battery_hook);
			ret = devm_add_action_or_reset(dev, msi_battery_hook_release,
						       &battery_hook);
			if (ret)
				return dev_err_probe(dev, ret, "Failed to manage battery hook\n");
		}
	}

	if (conf.leds.micmute_led_address != MSI_EC_ADDR_UNSUPP) {
		ret = devm_led_classdev_register(dev, &micmute_led_cdev);
		if (ret)
			return dev_err_probe(dev, ret, "Failed to register microphone mute LED\n");
	}

	if (conf.leds.mute_led_address != MSI_EC_ADDR_UNSUPP) {
		ret = devm_led_classdev_register(dev, &mute_led_cdev);
		if (ret)
			return dev_err_probe(dev, ret, "Failed to register speaker mute LED\n");
	}

	if (conf.kbd_bl.bl_state_address != MSI_EC_ADDR_UNSUPP) {
		ret = devm_led_classdev_register(dev, &msiacpi_led_kbdlight);
		if (ret)
			return dev_err_probe(dev, ret, "Failed to register keyboard backlight\n");
	}

	return 0;
}

static struct platform_device *msi_platform_device;

static struct platform_driver msi_platform_driver = {
	.driver = {
		.name = MSI_EC_DRIVER_NAME,
		.dev_groups = msi_platform_groups,
	},
};

// ============================================================ //
// Module load/unload
// ============================================================ //

// must be called before msi_platform_probe()
static int __init load_configuration(void)
{
	int result;

	const char *ver;

	if (firmware) {
		// use fw version passed as a parameter
		ver = firmware;
	} else {
		result = cache_firmware_version();
		if (result < 0)
			return result;

		ver = (const char *)fw_version_cache;
	}

	/* Upstream tables omit the last two firmware revision characters. */
	char ver_truncated[MSI_EC_FW_VERSION_LENGTH - 1];
	snprintf(ver_truncated, sizeof(ver_truncated), "%.*s",
		 (int)sizeof(ver_truncated) - 1, ver);

	bool banned = match_string(BANNED_FW, -1, ver) >= 0;
	if (!banned) {
		for (int i = 0; CONFIGURATIONS[i]; i++) {
			struct msi_ec_conf *entry = CONFIGURATIONS[i];

			/* Full entries, such as Crosshair, require an exact match. */
			if (match_string(entry->allowed_fw, -1, ver_truncated) < 0 &&
			    match_string(entry->allowed_fw, -1, ver) < 0)
				continue;

			conf = *entry;
			conf.allowed_fw = NULL;
			conf_loaded = true;
			return 0;
		}
	}

	// debug mode works regardless of whether the firmware is supported
	if (debug)
		return 0;

	if (!banned)
		pr_err("Your firmware version is not supported!\n");
	else
		pr_err("Your firmware version is blacklisted!\n");
	return -EOPNOTSUPP;
}

static int __init msi_ec_init(void)
{
	int result;

	result = load_configuration();
	if (result < 0)
		return result;

	msi_platform_device = platform_create_bundle(&msi_platform_driver,
						     msi_platform_probe,
						     NULL, 0, NULL, 0);
	return PTR_ERR_OR_ZERO(msi_platform_device);
}

static void __exit msi_ec_exit(void)
{
	platform_device_unregister(msi_platform_device);
	platform_driver_unregister(&msi_platform_driver);
}

MODULE_LICENSE("GPL");
MODULE_AUTHOR("Jose Angel Pastrana <japp0005@red.ujaen.es>");
MODULE_AUTHOR("Aakash Singh <mail@singhaakash.dev>");
MODULE_AUTHOR("Nikita Kravets <teackot@gmail.com>");
MODULE_DESCRIPTION("MSI Embedded Controller");
MODULE_VERSION(MSI_EC_VERSION);

module_init(msi_ec_init);
module_exit(msi_ec_exit);
