// SPDX-License-Identifier: GPL-2.0-or-later
#ifndef MSI_EC_CONFIG_H
#define MSI_EC_CONFIG_H

/* Firmware layouts consumed by load_configuration() during module init. */

#define SM_ECO_NAME		"eco"
#define SM_COMFORT_NAME		"comfort"
#define SM_SPORT_NAME		"sport"
#define SM_TURBO_NAME		"turbo"

#define FM_AUTO_NAME		"auto"
#define FM_SILENT_NAME		"silent"
#define FM_BASIC_NAME		"basic"
#define FM_ADVANCED_NAME	"advanced"

/* Shared register layouts; keep per-firmware exceptions in the configurations. */
#define WEBCAM_STANDARD \
	{ .address = 0x2e, .block_address = 0x2f, .bit = 1 }
#define FN_WIN_SWAP(_addr, _invert) \
	{ .address = (_addr), .bit = 4, .invert = (_invert) }
#define COOLER_BOOST_STANDARD { .address = 0x98, .bit = 7 }
#define CPU_STANDARD { .rt_temp_address = 0x68, .rt_fan_speed_address = 0x71 }
#define GPU_STANDARD { .rt_temp_address = 0x80, .rt_fan_speed_address = 0x89 }
#define GPU_UNSUPPORTED \
	{ .rt_temp_address = MSI_EC_ADDR_UNSUPP, .rt_fan_speed_address = MSI_EC_ADDR_UNSUPP }
#define LEDS_G1 { .micmute_led_address = 0x2b, .mute_led_address = 0x2c, .bit = 2 }
#define LEDS_G2 { .micmute_led_address = 0x2c, .mute_led_address = 0x2d, .bit = 1 }
#define LEDS_UNSUPPORTED(_bit) \
	{ .micmute_led_address = MSI_EC_ADDR_UNSUPP, .mute_led_address = MSI_EC_ADDR_UNSUPP, \
	  .bit = (_bit) }
#define KBD_BACKLIGHT(_mode_addr, _state_addr) \
	{ .bl_mode_address = (_mode_addr), .bl_modes = { 0x00, 0x08 }, .max_mode = 1, \
	  .bl_state_address = (_state_addr), .state_base_value = 0x80, .max_state = 3 }

#define SHIFT_MODES_TURBO_SPORT \
	{ { SM_TURBO_NAME, 0xc4 }, { SM_ECO_NAME, 0xc2 }, { SM_COMFORT_NAME, 0xc1 }, \
	  { SM_SPORT_NAME, 0xc0 }, MSI_EC_MODE_NULL }
#define SHIFT_MODES_TURBO \
	{ { SM_TURBO_NAME, 0xc4 }, { SM_ECO_NAME, 0xc2 }, { SM_COMFORT_NAME, 0xc1 }, MSI_EC_MODE_NULL }
#define SHIFT_MODES_SPORT \
	{ { SM_ECO_NAME, 0xc2 }, { SM_COMFORT_NAME, 0xc1 }, { SM_SPORT_NAME, 0xc0 }, MSI_EC_MODE_NULL }

#define FAN_MODES_SILENT_BASIC \
	{ { FM_AUTO_NAME, 0x0d }, { FM_SILENT_NAME, 0x1d }, { FM_BASIC_NAME, 0x4d }, \
	  { FM_ADVANCED_NAME, 0x8d }, MSI_EC_MODE_NULL }
#define FAN_MODES_SILENT \
	{ { FM_AUTO_NAME, 0x0d }, { FM_SILENT_NAME, 0x1d }, { FM_ADVANCED_NAME, 0x8d }, MSI_EC_MODE_NULL }
#define FAN_MODES_BASIC \
	{ { FM_AUTO_NAME, 0x0d }, { FM_BASIC_NAME, 0x4d }, { FM_ADVANCED_NAME, 0x8d }, MSI_EC_MODE_NULL }

/* Full firmware versions excluded from prefix matching. */
static const char *BANNED_FW[] __initconst = {
	NULL
};

/* **************** Gen 1 - WMI1 **************** */

static const char *ALLOWED_FW_G1_0[] __initconst = {
	"14C1EMS1.0", // Prestige 14 A10SC
	"14C1EMS1.1",
	"16S3EMS1.1", // Prestige 15 A10SC
	NULL
};

static struct msi_ec_conf CONF_G1_0 __initdata = {
	.allowed_fw = ALLOWED_FW_G1_0, // legacy fw_0
	.charge_control_address = 0xef,
	.webcam = WEBCAM_STANDARD,
	.fn_win_swap = FN_WIN_SWAP(0xbf, false),
	.cooler_boost = COOLER_BOOST_STANDARD,
	.shift_mode = { .address = 0xf2, .modes = SHIFT_MODES_TURBO_SPORT },
	.super_battery = { .address = MSI_EC_ADDR_UNKNOWN }, // 0xd5 needs testing
	.fan_mode = { .address = 0xf4, .modes = FAN_MODES_SILENT_BASIC },
	.cpu = CPU_STANDARD,
	.gpu = GPU_STANDARD,
	.leds = LEDS_G1,
	.kbd_bl = KBD_BACKLIGHT(0x2c, 0xf3),
};

static const char *ALLOWED_FW_G1_1[] __initconst = {
	"16U7EMS1.1", // GP65 / GL65 Leopard 10S
	"16U7EMS1.5", // GL65 Leopard 9SD
	"17E7EMS1.1", // GL75 Leopard 10SDR / 10SFR / 10SEK
	"17E8EMS1.1", // GL75 Leopard 10SCXR
	"17F2EMS1.1", // GF75 Thin 9SC
	"17F3EMS1.1", // GF75 Thin 9S(D/E)
	"17F3EMS2.1", // GF75 Thin 10SER
	"17F4EMS1.1", // GF75 Thin 10SCSR
	"17F4EMS2.1", // GF75 Thin 9SCSR
	"17F5EMS1.1", // GF75 Thin 10UEK
	"17F6EMS1.1", // GF75 Thin 10UC / 10UD / 10SC
	NULL
};

static struct msi_ec_conf CONF_G1_1 __initdata = {
	.allowed_fw = ALLOWED_FW_G1_1, // legacy fw_1
	.charge_control_address = 0xef,
	.webcam = WEBCAM_STANDARD,
	.fn_win_swap = FN_WIN_SWAP(0xbf, false),
	.cooler_boost = COOLER_BOOST_STANDARD,
	.shift_mode = { .address = 0xf2, .modes = SHIFT_MODES_TURBO_SPORT },
	.super_battery = { .address = MSI_EC_ADDR_UNKNOWN },
	.fan_mode = { .address = 0xf4, .modes = FAN_MODES_BASIC },
	.cpu = CPU_STANDARD,
	.gpu = GPU_STANDARD,
	.leds = LEDS_UNSUPPORTED(2),
	.kbd_bl = KBD_BACKLIGHT(0x2c, 0xf3),
};

static const char *ALLOWED_FW_G1_2[] __initconst = {
	"158LEMS1.1", // Alpha 15 B5EE / B5EEK
	"15CKEMS1.1", // Delta 15 A5EFK
	"17LLEMS1.1", // Alpha 17 B5EEK
	NULL
};

static struct msi_ec_conf CONF_G1_2 __initdata = {
	.allowed_fw = ALLOWED_FW_G1_2, // legacy fw_5
	.charge_control_address = 0xef,
	.webcam = WEBCAM_STANDARD,
	.fn_win_swap = FN_WIN_SWAP(0xbf, true),
	.cooler_boost = COOLER_BOOST_STANDARD,
	.shift_mode = { .address = 0xf2, .modes = SHIFT_MODES_TURBO },
	.super_battery = { .address = MSI_EC_ADDR_UNKNOWN, .mask = 0x0f }, // known. 0xd5.
	.fan_mode = { .address = 0xf4, .modes = FAN_MODES_SILENT },
	.cpu = CPU_STANDARD,
	.gpu = GPU_STANDARD,
	.leds = LEDS_G1,
	.kbd_bl = KBD_BACKLIGHT(MSI_EC_ADDR_UNSUPP, MSI_EC_ADDR_UNSUPP), // RGB
};

static const char *ALLOWED_FW_G1_3[] __initconst = {
	"1541EMS1.1", // GE66 Raider 10SF
	"1542EMS1.1", // GP66 Leopard 10UG / 10UE / 10UH
	"16Q2EMS1.1", // GS65 Stealth Thin 8RE / 8RF
	"16Q2EMS1.T",
	"16Q3EMS1.1", // P65 Creator 8RE - single color kb bl, but 00 val
	"16Q4EMS1.1", // GS65 Stealth 8S / 9S(D/F)
	"16V1EMS1.1", // GS66 Stealth 10SE / 10SFS / 10SGS
	"16V3EMS1.1", // GS66 Stealth 10UE
	"17K2EMS1.1", // GE76 Raider 10UG
	NULL
};

static struct msi_ec_conf CONF_G1_3 __initdata = {
	.allowed_fw = ALLOWED_FW_G1_3, // legacy fw_6
	.charge_control_address = 0xef,
	.webcam = WEBCAM_STANDARD,
	.fn_win_swap = FN_WIN_SWAP(0xbf, true),
	.cooler_boost = COOLER_BOOST_STANDARD,
	.shift_mode = { .address = 0xf2, .modes = SHIFT_MODES_TURBO_SPORT },
	.super_battery = { .address = MSI_EC_ADDR_UNKNOWN, .mask = 0x0f },
	.fan_mode = { .address = 0xf4, .modes = FAN_MODES_SILENT },
	.cpu = CPU_STANDARD,
	.gpu = GPU_STANDARD,
	.leds = LEDS_UNSUPPORTED(2),
	.kbd_bl = KBD_BACKLIGHT(MSI_EC_ADDR_UNSUPP, MSI_EC_ADDR_UNSUPP), // RGB
};

static const char *ALLOWED_FW_G1_4[] __initconst = {
	"16JFEMS1.1", // GV62 8RD
	"17FKEMS1.1", // Bravo 17 A4DDR / A4DDK
	NULL
};

static struct msi_ec_conf CONF_G1_4 __initdata = {
	.allowed_fw = ALLOWED_FW_G1_4, // legacy fw_7
	.charge_control_address = 0xef,
	.webcam = WEBCAM_STANDARD,
	.fn_win_swap = FN_WIN_SWAP(0xbf, false),
	.cooler_boost = COOLER_BOOST_STANDARD,
	.shift_mode = { .address = 0xf2, .modes = SHIFT_MODES_TURBO_SPORT },
	.super_battery = { .address = MSI_EC_ADDR_UNKNOWN, .mask = 0x0f }, // 0xd5 but has its own set of modes
	.fan_mode = { .address = 0xf4, .modes = FAN_MODES_SILENT },
	.cpu = CPU_STANDARD,
	.gpu = GPU_STANDARD,
	.leds = {
		.micmute_led_address = MSI_EC_ADDR_UNSUPP,
		.mute_led_address    = 0x2c,
		.bit                 = 2,
	},
	.kbd_bl = KBD_BACKLIGHT(MSI_EC_ADDR_UNKNOWN, 0xf3),
};

static const char *ALLOWED_FW_G1_5[] __initconst = {
	"14JKEMS1.1", // Modern 14 C5M
	"14JKEMS1.3", // Modern 14 C7M
	"14JKEMS1.5",
	"14JKEMS1.6",
	"1551EMS1.1", // Modern 15 A10M
	NULL
};

static struct msi_ec_conf CONF_G1_5 __initdata = {
	.allowed_fw = ALLOWED_FW_G1_5, // legacy fw_9
	.charge_control_address = 0xef,
	.webcam = WEBCAM_STANDARD,
	.fn_win_swap = FN_WIN_SWAP(0xbf, false),
	.cooler_boost = COOLER_BOOST_STANDARD,
	.shift_mode = { .address = 0xf2, .modes = SHIFT_MODES_SPORT },
	.super_battery = { .address = MSI_EC_ADDR_UNSUPP, .mask = 0x0f },
	.fan_mode = { .address = 0xf4, .modes = FAN_MODES_SILENT },
	.cpu = CPU_STANDARD,
	.gpu = GPU_UNSUPPORTED,
	.leds = LEDS_G1,
	.kbd_bl = KBD_BACKLIGHT(MSI_EC_ADDR_UNSUPP, 0xf3),
};

static const char *ALLOWED_FW_G1_6[] __initconst = {
	"14D1EMS1.1", // Modern 14 B10MW
	"14DKEMS1.1", // Modern 14 B4MW
	"14DLEMS1.1", // Modern 14 B5M
	"155LEMS1.1", // Modern 15 A5M
	"15HKEMS1.1", // Modern 15 B7M
	"15HKEMS1.5",
	NULL
};

static struct msi_ec_conf CONF_G1_6 __initdata = {
	.allowed_fw = ALLOWED_FW_G1_6, // legacy fw_16
	.charge_control_address = 0xef,
	.webcam = WEBCAM_STANDARD,
	.fn_win_swap = FN_WIN_SWAP(0xbf, true),
	.cooler_boost = COOLER_BOOST_STANDARD,
	.shift_mode = { .address = 0xf2, .modes = SHIFT_MODES_SPORT },
	.super_battery = {
		.address = MSI_EC_ADDR_UNKNOWN, // 0xed
		.mask    = 0x0f, // a5, a4, a2
	},
	.fan_mode = { .address = 0xf4, .modes = FAN_MODES_SILENT },
	.cpu = CPU_STANDARD,
	.gpu = GPU_UNSUPPORTED,
	.leds = LEDS_G1,
	.kbd_bl = KBD_BACKLIGHT(MSI_EC_ADDR_UNKNOWN, 0xf3),
};

static const char *ALLOWED_FW_G1_7[] __initconst = {
	"16R1EMS1.1", // GF63 8RC-249
	"16R3EMS1.1", // GF63 Thin 9SC
	"16R4EMS1.1", // GF63 Thin 10SCX(R) / 10SCS(R)
	"16R4EMS2.1", // GF63 Thin 9SCSR
	"16R5EMS1.1", // GF63 Thin 10U(C/D) / 10SC
	"16W1EMS1.1", // GF65 Thin 9SE(X(R)) / 9SD
	"16W1EMS2.1", // GF65 Thin 10SCSXR / 10SD(R) / 10SE(R)
	"16W2EMS1.1", // GF65 Thin 10UE
	NULL
};

static struct msi_ec_conf CONF_G1_7 __initdata = {
	.allowed_fw = ALLOWED_FW_G1_7, // legacy fw_21, fw_46 (G1_10)
	.charge_control_address = 0xef,
	.webcam = WEBCAM_STANDARD,
	.fn_win_swap = FN_WIN_SWAP(0xbf, true),
	.cooler_boost = COOLER_BOOST_STANDARD,
	.shift_mode = { .address = 0xf2, .modes = SHIFT_MODES_TURBO_SPORT },
	.super_battery = { .address = MSI_EC_ADDR_UNSUPP, .mask = 0x0f },
	.fan_mode = { .address = 0xf4, .modes = FAN_MODES_SILENT_BASIC },
	.cpu = CPU_STANDARD,
	.gpu = GPU_STANDARD,
	.leds = LEDS_UNSUPPORTED(1),
	.kbd_bl = KBD_BACKLIGHT(MSI_EC_ADDR_UNSUPP, 0xf3),
};

static const char *ALLOWED_FW_G1_8[] __initconst = {
	"16S1EMS1.1", // PS63 MODERN 8RD
	"16WKEMS1.1", // Bravo 15 A4DDR
	NULL
};

static struct msi_ec_conf CONF_G1_8 __initdata = {
	.allowed_fw = ALLOWED_FW_G1_8, // legacy fw_23
	.charge_control_address = 0xef,
	.webcam = WEBCAM_STANDARD,
	.fn_win_swap = FN_WIN_SWAP(0xbf, true),
	.cooler_boost = COOLER_BOOST_STANDARD,
	.shift_mode = {
		.address = 0xf2,
		.modes = {
			{ SM_TURBO_NAME,   0xc4 }, // Performance
			{ SM_ECO_NAME,     0xc2 }, // Super Battery
			{ SM_COMFORT_NAME, 0xc1 }, // Silent / Balanced / AI
			MSI_EC_MODE_NULL
		},
	},
	.super_battery = { .address = MSI_EC_ADDR_UNSUPP }, // enabled by "Super Battery" shift mode
	.fan_mode = { .address = 0xf4, .modes = FAN_MODES_SILENT },
	.cpu = CPU_STANDARD,
	.gpu = GPU_STANDARD,
	.leds = LEDS_UNSUPPORTED(0),
	.kbd_bl = KBD_BACKLIGHT(MSI_EC_ADDR_UNSUPP, 0xf3),
};

static const char *ALLOWED_FW_G1_9[] __initconst = {
	"17E9EMS1.1", // GE75 Raider 10 SF / SFS / SGS
	"17G1EMS1.1", // GS75 Stealth 8SF / 9SF
	"17G1EMS2.1", // P75  CREATOR 9SG
	"17G3EMS1.1", // GS75 Stealth 10SF
	"17G3EWS1.1", // WS75 10TK
	"17H1EMS1.1", // GT76 Titan DT 9 SF / SFS / SG / SGS
	NULL
};

static struct msi_ec_conf CONF_G1_9 __initdata = {
	.allowed_fw = ALLOWED_FW_G1_9, // legacy fw_31, fw_55 (G1_12)
	.charge_control_address = 0xef,
	.webcam = WEBCAM_STANDARD,
	.fn_win_swap = FN_WIN_SWAP(0xbf, false),
	.cooler_boost = COOLER_BOOST_STANDARD,
	.shift_mode = {
		.address = 0xf2,
		.modes = {
			{ SM_TURBO_NAME,   0xc4 }, // extreme
			{ SM_ECO_NAME,     0xc2 }, // super battery
			{ SM_COMFORT_NAME, 0xc1 }, // balanced
			{ SM_SPORT_NAME,   0xc0 }, // sport
			MSI_EC_MODE_NULL
		},
	},
	.super_battery = { .address = MSI_EC_ADDR_UNSUPP },
	.fan_mode = { .address = 0xf4, .modes = FAN_MODES_BASIC },
	.cpu = CPU_STANDARD,
	.gpu = GPU_STANDARD,
	.leds = LEDS_UNSUPPORTED(1),
	.kbd_bl = KBD_BACKLIGHT(MSI_EC_ADDR_UNSUPP, MSI_EC_ADDR_UNSUPP),
};

static const char *ALLOWED_FW_G1_10[] __initconst = {
	"16P5EMS1.1", // GE63 Raider 8RE
	"1782EMS1.1", // GT72 6QE Dominator Pro
	"1799EMS1.1", // GP72 7REX Leopard Pro
	NULL
};

static struct msi_ec_conf CONF_G1_10 __initdata = {
	.allowed_fw = ALLOWED_FW_G1_10, // new
	.charge_control_address = MSI_EC_ADDR_UNSUPP, // unsupported
	.webcam = WEBCAM_STANDARD,
	.fn_win_swap = FN_WIN_SWAP(0xbf, false),
	.cooler_boost = COOLER_BOOST_STANDARD,
	.shift_mode = {
		.address = 0xf2,
		.modes = {
			{ SM_ECO_NAME,     0xc2 }, // green
			{ SM_COMFORT_NAME, 0xc1 }, // comfort
			{ SM_SPORT_NAME,   0xc0 }, // sport
			MSI_EC_MODE_NULL
		},
	},
	.super_battery = { .address = MSI_EC_ADDR_UNSUPP },
	.fan_mode = {
		.address = 0xf4,
		.modes = {
			{ FM_AUTO_NAME,     0x0c },
			{ FM_BASIC_NAME,    0x4c },
			{ FM_ADVANCED_NAME, 0x8c },
			MSI_EC_MODE_NULL
		},
	},
	.cpu = CPU_STANDARD,
	.gpu = GPU_STANDARD,
	.leds = LEDS_UNSUPPORTED(1),
	.kbd_bl = KBD_BACKLIGHT(MSI_EC_ADDR_UNSUPP, MSI_EC_ADDR_UNSUPP), // RGB
};

static const char *ALLOWED_FW_G1_11[] __initconst = {
	"158KEMS1.1", // Bravo 15 B5DD
	"158MEMS1.1", // Bravo 15 B5ED
	NULL
};

static struct msi_ec_conf CONF_G1_11 __initdata = {
	.allowed_fw = ALLOWED_FW_G1_11, // legacy fw_51
	.charge_control_address = 0xef,
	.webcam = WEBCAM_STANDARD,
	.fn_win_swap = FN_WIN_SWAP(0xbf, true),
	.cooler_boost = COOLER_BOOST_STANDARD,
	.shift_mode = { .address = 0xf2, .modes = SHIFT_MODES_TURBO },
	.super_battery = { .address = MSI_EC_ADDR_UNKNOWN, .mask = 0x0f }, // 0xd5 (automatic switching with shift mode)
	.fan_mode = { .address = 0xf4, .modes = FAN_MODES_SILENT },
	.cpu = CPU_STANDARD,
	.gpu = GPU_STANDARD,
	.leds = LEDS_G1,
	.kbd_bl = KBD_BACKLIGHT(MSI_EC_ADDR_UNKNOWN, 0xf3),
};

static const char *ALLOWED_FW_G1_13[] __initconst = {
	"16V2EMS1.1", // Creator 15 A10SD / A10SET / A10SFS
	NULL
};

static struct msi_ec_conf CONF_G1_13 __initdata = {
	.allowed_fw = ALLOWED_FW_G1_13, // legacy fw_58
	.charge_control_address = 0xef,
	.webcam = WEBCAM_STANDARD,
	.fn_win_swap = FN_WIN_SWAP(0xbf, true),
	.cooler_boost = COOLER_BOOST_STANDARD,
	.shift_mode = {
		.address = 0xf2,
		.modes = {
			{ SM_ECO_NAME,     0xc2 }, // Super Battery
			{ SM_COMFORT_NAME, 0xc1 }, // Balanced + Silent
			{ SM_SPORT_NAME,   0xc0 },
			MSI_EC_MODE_NULL
		},
	},
	.super_battery = { .address = 0xd5, .mask = 0x0f },
	.fan_mode = { .address = 0xf4, .modes = FAN_MODES_SILENT },
	.cpu = CPU_STANDARD,
	.gpu = GPU_STANDARD,
	.leds = LEDS_G1,
	.kbd_bl = KBD_BACKLIGHT(MSI_EC_ADDR_UNSUPP, 0xF3),
};

/* ^^^^^^^^^^^^^^^^ Gen 1 - WMI1 ^^^^^^^^^^^^^^^^ */

/* **************** Gen 2 - WMI2 **************** */

static const char *ALLOWED_FW_G2_0[] __initconst = {
	"14D2EMS1.1", // Modern 14 B11M
	"14D3EMS1.1", // Modern 14 B11MOU
	"1552EMS1.1", // Modern 15 A11M
	"159KIMS1.1", // Prestige A16 AI+ A3HMG / Summit A16 AI+ A3HMTG
	"15H1IMS1.2", // Modern 15 B12MO / B13M
	"15H4IMS1.1", // Modern 15 H B13M
	"15H5EMS1.1", // Modern 15 H AI C1MG
	NULL
};

static struct msi_ec_conf CONF_G2_0 __initdata = {
	.allowed_fw = ALLOWED_FW_G2_0, // legacy fw_2, fw_53 (G2_19), 159K - Center S app
	.charge_control_address = 0xd7,
	.webcam = WEBCAM_STANDARD, // 159K, 15H5 have no webcam control
	.fn_win_swap = FN_WIN_SWAP(0xe8, true),
	.cooler_boost = COOLER_BOOST_STANDARD,
	.shift_mode = { .address = 0xd2, .modes = SHIFT_MODES_TURBO },
	.super_battery = { .address = 0xeb, .mask = 0x0f },
	.fan_mode = { .address = 0xd4, .modes = FAN_MODES_SILENT },
	.cpu = CPU_STANDARD,
	.gpu = GPU_UNSUPPORTED,
	.leds = LEDS_G2,
	.kbd_bl = KBD_BACKLIGHT(0x2c, 0xd3),
};

static const char *ALLOWED_FW_G2_1[] __initconst = {
	"14C4EMS1.1", // Prestige 14 A11SCX / A11SCS
	"14C6EMS1.1", // Prestige 14 Evo A12M
	"1581EMS1.1", // Katana GF66 11UE / 11UG
	"1582EMS1.1", // Pulse GL66 11UDK / Katana GF66 11UC / 11UD /
	"1583EMS1.1", // Crosshair 15 B12UEZ / B12UGSZ / Katana GF66 12UG / Pulse GL66 12UEK / 12UGK
	"1584EMS1.1", // Katana GF66 12U(C/D) (ENE)
	"1584IMS1.1", // Katana GF66 12UDO (ITE) (#467)
	"1585EMS1.1", // Creator M16 B13VF / Katana 15 B13VGK / Pulse 15 B13VGK
	"1585EMS2.1", // Katana 15 B12VEK / B12VFK / B12VGK
	"158NIMS1.1", // Bravo 15 C7UCX / C7V
	"158NIMS1.3", // Bravo 15 C7VFKP
	"158PIMS1.1", // Bravo 15 B7ED
	"158PIMS1.2", // Bravo 15 B7E
	"1591EMS1.1", // Summit E16 Flip A11UCT
	"1592EMS1.1", // Summit E16 Flip A12UCT / A12MT
	"1594EMS1.1", // Prestige 16 Studio A13VE
	"1596EMS1.1", // Summit E16 AI Studio A1VETG
	"15B1EMS1.1", // Stealth 15M B12UE
	"15H2IMS1.1", // Modern 15 B12HW
	"15K1IMS1.1", // Cyborg 15 A12VF / A13VF(K)
	"16S6EMS1.1", // Prestige 15 A11SCX
	"16S8EMS1.1", // Prestige 15 A12SC / A12UC
	"16V6EMS1.1", // Stealth 15 A13V
	"17L1EMS1.1", // Crosshair 17 A11UEK / Katana GF76 11UE / 11UG
	"17L2EMS1.1", // Katana 17 B11UCX / Katana GF76 11UC / 11UD
	"17L3EMS1.1", // Crosshair 17 B12UGZ / Katana GF76 12UG / Pulse GL76 12U
	"17L4EMS1.1", // Katana GF76 12UC
	"17LNIMS1.1", // Bravo 17 C7VE
	"17LNIMS1.5", // Katana A17 AI B8VF
	"17M1EMS2.1", // Creator 17 B11UE
	NULL
};

static struct msi_ec_conf CONF_G2_1 __initdata = {
	.allowed_fw = ALLOWED_FW_G2_1, // legacy fw_3, fw_10 (G2_4), fw_11 (G2_5), fw_14 (G2_7), fw_17 (G2_8), fw_32 (G2_12), fw_34 (G2_14)
	.charge_control_address = 0xd7,
	.webcam = WEBCAM_STANDARD,
	.fn_win_swap = FN_WIN_SWAP(0xe8, true),
	.cooler_boost = COOLER_BOOST_STANDARD,
	.shift_mode = { .address = 0xd2, .modes = SHIFT_MODES_TURBO },
	.super_battery = { .address = 0xeb, .mask = 0x0f },
	.fan_mode = { .address = 0xd4, .modes = FAN_MODES_SILENT },
	.cpu = CPU_STANDARD,
	.gpu = GPU_STANDARD,
	.leds = LEDS_G2,
	.kbd_bl = KBD_BACKLIGHT(0x2c, 0xd3), // mix of single and RGB
};

static const char *ALLOWED_FW_G2_2[] __initconst = {
	"1543EMS1.1", // GE66 Raider 11UE / GP66 Leopard 11UG / 11UH
	"1544EMS1.1", // Vector GP66 12UGS
	"1545IMS1.1", // Raider GE67 HX 12U
	"16V4EMS1.1", // GS66 Stealth 11UE / 11UG
	"16V4EMS2.1", // Creator 15 A11UE
	"16V5EMS1.1", // Stealth GS66 12UE / 12UGS
	"17K3EMS1.1", // GE76 Raider 11U / 11UE / 11UH / GP76 Leopard 11UG
	"17K4EMS1.1", // Raider GE76 12UE / 12UGS / Vector GP76 12UH
	"17K5IMS1.1", // Raider GE77 HX 12UGS
	"17KKIMS1.1", // Alpha 17 C7VF / C7VG
	"17M1EMS1.1", // Stealth GS76 11UG
	NULL
};

static struct msi_ec_conf CONF_G2_2 __initdata = {
	.allowed_fw = ALLOWED_FW_G2_2, // legacy fw_4, fw_47 (G2_18)
	.charge_control_address = 0xd7,
	.webcam = WEBCAM_STANDARD,
	.fn_win_swap = FN_WIN_SWAP(0xe8, true),
	.cooler_boost = COOLER_BOOST_STANDARD,
	.shift_mode = { .address = 0xd2, .modes = SHIFT_MODES_TURBO },
	.super_battery = { .address = 0xeb, .mask = 0x0f },
	.fan_mode = { .address = 0xd4, .modes = FAN_MODES_SILENT },
	.cpu = CPU_STANDARD,
	.gpu = GPU_STANDARD,
	.leds = LEDS_UNSUPPORTED(1),
	.kbd_bl = {
		.bl_mode_address  = MSI_EC_ADDR_UNSUPP,
		.bl_modes         = { },
		.max_mode         = 1,
		.bl_state_address = MSI_EC_ADDR_UNSUPP,
		.state_base_value = 0x80,
		.max_state        = 3,
	},
};

static const char *ALLOWED_FW_G2_3[] __initconst = {
	"13P3EMS1.1", // Summit E13 Flip A12MT
	"13P3EMS1.5", // Summit E13 Flip Evo A13MT
	"13P5EMS1.1", // Summit 13 AI+ Evo A2VM
	"13Q2EMS1.1", // Prestige 13 AI Evo A1MG
	"13Q3EMS1.1", // Prestige 13 AI+ Evo A2VMG
	"14F1EMS1.1", // Summit E14 Evo A12M / E14 Flip Evo A12MT
	"14F1EMS1.2", // Prestige 14 Evo B13M / Summit E14 Flip Evo A13MT
	"14J1IMS1.1", // Modern 14 C12M
	"14J1IMS1.2",
	"14L1EMS1.3", // Modern 14 H D13M
	"14N1EMS1.1", // Prestige 14 AI Evo C1MG
	"14N1EMS1.3", // Prestige 14 AI Evo C2HMG
	"14Q2EMS1.3", // Venture 14 AI A2HMG
	"14QKIMS1.1", // Venture A14 AI+ A3HMG
	"14T2EMS1.1", // Prestige 14 Flip AI+ D3MTG
	"15A1EMS1.1", // Prestige 16 AI Evo B1MG
	"15A3EMS1.1", // Prestige 16 AI+ Evo B2VMG
	"15A3EBA1.1", // Prestige 16 AI+ MercedesAMG B2VMG
	"15QKIMS1.5", // Venture A15 AI A2HMG / A2HMTG
	NULL
};

static struct msi_ec_conf CONF_G2_3 __initdata = {
	.allowed_fw = ALLOWED_FW_G2_3, // legacy fw_8, fw_25, fw_42 (G2_17)
	.charge_control_address = 0xd7,
	.webcam = WEBCAM_STANDARD, // Has no hardware webcam control: 13P5
	.fn_win_swap = FN_WIN_SWAP(0xe8, false),
	.cooler_boost = COOLER_BOOST_STANDARD,
	.shift_mode = { .address = 0xd2, .modes = SHIFT_MODES_TURBO },
	.super_battery = { .address = 0xeb, .mask = 0x0f },
	.fan_mode = { .address = 0xd4, .modes = FAN_MODES_SILENT },
	.cpu = CPU_STANDARD,
	.gpu = GPU_UNSUPPORTED,
	.leds = {
		.micmute_led_address = 0x2c, // not present on `14F1`
		.mute_led_address    = 0x2d, // not present on `14L1`, `14N1`, `14QK`. May require udev rule to have ALSA drive LED state on 13P5.
		.bit                 = 1,
	},
	.kbd_bl = KBD_BACKLIGHT(0x2c, 0xd3), // 00 - on, 08 - 10 sec auto off
};

static const char *ALLOWED_FW_G2_4[] __initconst = {
	"14N2EMS1.1", // Prestige 14 AI Studio C1UDXG
	"14P1IMS1.1", // Cyborg 14 A13VF
	"14P1IWS1.1", // Creator M14 A13VF
	NULL
};

static struct msi_ec_conf CONF_G2_4 __initdata = {
	.allowed_fw = ALLOWED_FW_G2_4, // new
	.charge_control_address = 0xd7,
	.webcam = WEBCAM_STANDARD,
	.fn_win_swap = FN_WIN_SWAP(0xe8, false),
	.cooler_boost = COOLER_BOOST_STANDARD,
	.shift_mode = { .address = 0xd2, .modes = SHIFT_MODES_TURBO },
	.super_battery = { .address = 0xeb, .mask = 0x0f },
	.fan_mode = { .address = 0xd4, .modes = FAN_MODES_SILENT },
	.cpu = CPU_STANDARD,
	.gpu = GPU_STANDARD,
	.leds = LEDS_G2,
	.kbd_bl = KBD_BACKLIGHT(0x2c, 0xd3), // 00 - on, 08 - 10 sec auto off
};

static const char *ALLOWED_FW_G2_5[] __initconst = {
	"14K1EMS1.1", // Stealth 14 Studio A13VF
	"14K2EMS1.1", // Stealth 14 AI Studio A1VGG / A1VFG
	"15Q3EMS1.1", // Cyborg 15 B13WFKG / B2RWFKG / B2RWEKG
	NULL
};

static struct msi_ec_conf CONF_G2_5 __initdata = {
	.allowed_fw = ALLOWED_FW_G2_5, // new
	.charge_control_address = 0xd7,
	.webcam = WEBCAM_STANDARD,
	.fn_win_swap = FN_WIN_SWAP(0xe8, false),
	.cooler_boost = COOLER_BOOST_STANDARD,
	.shift_mode = { .address = 0xd2, .modes = SHIFT_MODES_TURBO },
	.super_battery = { .address = 0xeb, .mask = 0x0f },
	.fan_mode = { .address = 0xd4, .modes = FAN_MODES_SILENT },
	.cpu = CPU_STANDARD,
	.gpu = GPU_STANDARD,
	.leds = LEDS_G2,
	.kbd_bl = KBD_BACKLIGHT(MSI_EC_ADDR_UNSUPP, MSI_EC_ADDR_UNSUPP),
};

static const char *ALLOWED_FW_G2_6[] __initconst = {
	"16R6EMS1.1", // GF63 Thin 11UC / 11SC
	"16R7IMS1.0", // Thin GF63 12HW
	"16R7IMS1.1",
	"16R8IMS1.1", // Thin GF63 12UC(X) / 12V(E/F)
	"16R8IMS2.1", // Thin 15 B12UCX / B12VE
	"16RKIMS1.1", // Thin A15 B7VF
	"16RKIMS2.1",
	NULL
};

static struct msi_ec_conf CONF_G2_6 __initdata = {
	.allowed_fw = ALLOWED_FW_G2_6, // legacy fw_12
	.charge_control_address = 0xd7,
	.webcam = WEBCAM_STANDARD,
	.fn_win_swap = FN_WIN_SWAP(0xe8, true),
	.cooler_boost = COOLER_BOOST_STANDARD,
	.shift_mode = { .address = 0xd2, .modes = SHIFT_MODES_TURBO },
	.super_battery = { .address = 0xeb, .mask = 0x0f },
	.fan_mode = { .address = 0xd4, .modes = FAN_MODES_SILENT },
	.cpu = CPU_STANDARD,
	.gpu = GPU_STANDARD,
	.leds = LEDS_UNSUPPORTED(1),
	.kbd_bl = {
		.bl_mode_address  = MSI_EC_ADDR_UNSUPP,
		.bl_modes         = { },
		.max_mode         = 1,
		.bl_state_address = 0xd3,
		.state_base_value = 0x80,
		.max_state        = 3,
	},
};

static const char *ALLOWED_FW_G2_10[] __initconst = {
	"1562EMS1.1", // Stealth 15M A11SEK
	"1563EMS1.1", // Stealth 15M A11UEK
	"1571EMS1.1", // Creator Z16 A11UE
	"1572EMS1.1", // Creator Z16 A12U
	"1587EMS1.1", // Katana 15 HX B14WEK / B14WGK
	"158NIMS1.5", // Katana A15 AI B8V
	"15F2EMS1.1", // Stealth 16 Studio A13VG
	"15F3EMS1.1", // Stealth 16 AI Studio A1VHG
	"15F4EMS1.1", // Stealth 16 AI Studio A1VFG
	"15F5EMS1.1", // Stealth 16 AI A2HWFG
	"15FKIMS1.1", // Stealth A16 AI+ A3XVFG / A3XVGG
	"15FLIMS1.1", // Stealth A16 AI+ A3XWHG
	"15FMIBA1.1", // Stealth A16 Mercedes AMG AI+ A3XWGG
	"15G2EWS1.1", // CreatorPro Z16HXStudio B13VJTO / B13VKTO
	"15K2EMS1.1", // Cyborg 15 AI A1VFK
	"15M1IMS1.1", // Vector GP68 HX 12V / 13V
	"15M1IMS2.1", // Raider GE68 HX 14VIG / Vector 16 HX A13V* / A14V*
	"15M2IMS1.1", // Raider GE68HX 13V(F/G) / Vector GP68HX 13VF
	"15M2IMS2.1", // Raider GE68 HX 14VGG
	"15M3EMS1.1", // Vector 16 HX AI A2XWHG / A2XWIG
	"15P2EMS1.1", // Sword 16 HX B13V / B14V
	"15P3EMS1.1", // Pulse 16 AI C1VGKG/C1VFKG
	"15P4EMS1.1", // Crosshair 16 HX AI D2XW(GKG)
	"17L5EMS1.1", // Pulse/Katana 17 B13V/GK
	"17L5EMS2.1", // Katana 17 B12UCXK / B12VEK
	"17L7EMS1.1", // Katana 17 HX B14WGK
	"17N1EMS1.1", // Creator Z17 A12UGST
	"17P1EMS1.1", // Stealth GS77 12U(E/GS)
	"17P2EMS1.1", // Stealth 17 Studio A13VI
	"17Q1IMS1.1", // Titan GT77 12UHS
	"17Q2IMS1.1", // Titan GT77HX 13VH
	"17S1IMS1.1", // Raider GE78HX 13VI
	"17S1IMS2.1", // Raider GE78 HX 14VHG / Vector 17 HX A13VHG / A14V
	"17S2IMS1.1", // Raider GE78 HX Smart Touchpad 13V
	"17S3EMS1.1", // Vector 17 HX AI A2XWHG
	"17T2EMS1.1", // Sword 17 HX B14VGKG
	"1822EMS1.1", // Titan 18 HX A14V
	"1824EMS1.1", // Raider 18 HX AI A2XWJG / Titan 18 HX Dragon Edition
	"1824EMS1.5", // Titan 18 HX A2WJ
	"182KIMS1.1", // Raider A18 HX A7VIG
	"182LIMS1.1", // Vector A18 HX A9WHG
	NULL
};

static struct msi_ec_conf CONF_G2_10 __initdata = {
	.allowed_fw = ALLOWED_FW_G2_10, // legacy fw_27, fw_28 (G2_11), fw_33 (G2_13) fw_35 (G2_15), fw_37 (G2_16), fw_56 (G2_20), fw_59 (G2_21)
	.charge_control_address = 0xd7,
	.webcam = WEBCAM_STANDARD,
	.fn_win_swap = FN_WIN_SWAP(0xe8, true),
	.cooler_boost = COOLER_BOOST_STANDARD,
	.shift_mode = {
		.address = 0xd2,
		.modes = {
			// NOTE: on the Crosshair A16 HX (15PLIMS1.106), 0xc4 caps the
			// fans at ~5000 rpm (sport) while 0xc5 reaches ~6400 rpm
			// (turbo). This config uses 0xc4 as turbo, which may need
			// revisiting if the Vector A18 HX shows the same split.
			{ SM_TURBO_NAME,   0xc4 }, // sometimes 0xc0
			{ SM_ECO_NAME,     0xc2 },
			{ SM_COMFORT_NAME, 0xc1 },
			MSI_EC_MODE_NULL
		},
	},
	.super_battery = { .address = 0xeb, .mask = 0x0f },
	.fan_mode = { .address = 0xd4, .modes = FAN_MODES_SILENT },
	.cpu = CPU_STANDARD,
	.gpu = GPU_STANDARD,
	.leds = LEDS_G2,
	.kbd_bl = KBD_BACKLIGHT(MSI_EC_ADDR_UNSUPP, MSI_EC_ADDR_UNSUPP),
};

// MSI Crosshair A16 HX D7WFKG (the D8WFKG shares EC firmware 15PLIMS1.106).
// The register map was established by diffing full 256-byte EC dumps taken
// on Windows while switching MSI Center's scenarios, then re-verified on
// Linux with the cooler boost hotkey:
//   0xd2 shift_mode: 0xc1 comfort (balanced and the AI mode)
//                    0xc2 eco (power saving)
//                    0xc4 sport (gaming mode)
//                    0xc5 turbo (gaming mode + extreme performance toggle)
//                    (0xc0 is also seen as the cold-boot default, unknown)
//   0x98 bit7 cooler_boost: hotkey toggles 0x03 <-> 0x83
//   0xd4 fan_mode:   0x0d (auto) and 0x8d (advanced) observed; 0x1d
//                    (silent) was not seen in the dumps, but the EC keeps
//                    it and the fans audibly slow down
//   0x68 cpu temp: tracks k10temp's Tctl (within ~1C)
//   0x80 gpu temp: tracks the amdgpu edge sensor, sitting ~2C below it;
//                    the discrete gpu is not readable on this machine, so
//                    it is not known whether the EC follows that one too
//   0x71/0x89 are not the fan speed here: they stayed at 0x30/0x3c while
//                    the fans went from ~2400 to ~3700 rpm. The speed is
//                    the RPM divisor at 0xc9/0xcb (rpm = 478000 / value),
//                    which the driver does not convert, so fan speed is
//                    left unsupported rather than reporting a constant
//   0xeb stays 0x00 in every scenario, so super battery is not mapped
//   everything else left unsupported until it can be verified
static const char *ALLOWED_FW_G2_11[] __initconst = {
	"15PLIMS1.106", // Crosshair A16 HX D7WFKG
	NULL
};

static struct msi_ec_conf CONF_G2_11 __initdata = {
	.allowed_fw = ALLOWED_FW_G2_11,
	.charge_control_address = MSI_EC_ADDR_UNSUPP,
	.webcam = {
		.address       = MSI_EC_ADDR_UNSUPP,
		.block_address = MSI_EC_ADDR_UNSUPP,
		.bit           = 1,
	},
	.fn_win_swap = FN_WIN_SWAP(MSI_EC_ADDR_UNSUPP, true),
	.cooler_boost = COOLER_BOOST_STANDARD,
	.shift_mode = {
		.address = 0xd2,
		.modes = {
			// 0xc5 is gaming mode with the extreme performance toggle
			// on, 0xc4 is gaming mode on its own (milder fan policy:
			// ~5000 rpm against ~6400 rpm at the same temperature)
			{ SM_TURBO_NAME,   0xc5 },
			{ SM_SPORT_NAME,   0xc4 },
			{ SM_ECO_NAME,     0xc2 },
			{ SM_COMFORT_NAME, 0xc1 },
			MSI_EC_MODE_NULL
		},
	},
	.super_battery = { .address = MSI_EC_ADDR_UNSUPP, .mask = 0x0f },
	.fan_mode = {
		.address = 0xd4,
		.modes = {
			{ FM_AUTO_NAME,     0x0d },
			{ FM_SILENT_NAME,   0x1d }, // kept by the EC, fans slow down
			{ FM_ADVANCED_NAME, 0x8d },
			MSI_EC_MODE_NULL
		},
	},
	.cpu = {
		.rt_temp_address      = 0x68,
		/*
		 * 0x71 does not follow the fans on this model: it sat at 0x30
		 * while the cpu fan went from ~2400 to ~3700 rpm (the real
		 * value is the RPM divisor at 0xc9, rpm = 478000 / value).
		 * Reporting it as the fan speed would show a constant.
		 */
		.rt_fan_speed_address = MSI_EC_ADDR_UNSUPP,
	},
	.gpu = {
		.rt_temp_address      = 0x80,
		.rt_fan_speed_address = MSI_EC_ADDR_UNSUPP, // see 0xc9/0xcb above
	},
	.leds = LEDS_UNSUPPORTED(1),
	.kbd_bl = KBD_BACKLIGHT(MSI_EC_ADDR_UNSUPP, MSI_EC_ADDR_UNSUPP),
};

/* ^^^^^^^^^^^^^^^^ Gen 2 - WMI2 ^^^^^^^^^^^^^^^^ */

static struct msi_ec_conf *CONFIGURATIONS[] __initdata = {
	/* **** Gen 1 - WMI1 **** */
	&CONF_G1_0,
	&CONF_G1_1,
	&CONF_G1_2,
	&CONF_G1_3,
	&CONF_G1_4,
	&CONF_G1_5,
	&CONF_G1_6,
	&CONF_G1_7,
	&CONF_G1_8,
	&CONF_G1_9,
	&CONF_G1_10,
	&CONF_G1_11,
	&CONF_G1_13,

	/* **** Gen 2 - WMI2 **** */
	&CONF_G2_0,
	&CONF_G2_1,
	&CONF_G2_2,
	&CONF_G2_3,
	&CONF_G2_4,
	&CONF_G2_5,
	&CONF_G2_6,
	&CONF_G2_10,
	&CONF_G2_11,
	NULL
};

#endif /* MSI_EC_CONFIG_H */
