#define _GNU_SOURCE
#include <errno.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/prctl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#define KSU_INSTALL_MAGIC1 0xDEADBEEF

#define CMD_SUSFS_ADD_SUS_PATH 0x55550
#define CMD_SUSFS_ADD_SUS_PATH_LOOP 0x55553
#define CMD_SUSFS_ADD_SUS_MOUNT 0x55560
#define CMD_SUSFS_ADD_SUS_KSTAT 0x55570
#define CMD_SUSFS_UPDATE_SUS_KSTAT 0x55571
#define CMD_SUSFS_ADD_SUS_KSTAT_STATICALLY 0x55572
#define CMD_SUSFS_ADD_TRY_UMOUNT 0x55580
#define CMD_SUSFS_SET_UNAME 0x55590
#define CMD_SUSFS_ENABLE_LOG 0x555a0
#define CMD_SUSFS_SET_CMDLINE_OR_BOOTCONFIG 0x555b0
#define CMD_SUSFS_ADD_OPEN_REDIRECT 0x555c0
#define CMD_SUSFS_RUN_UMOUNT_FOR_CURRENT_MNT_NS 0x555d0
#define CMD_SUSFS_SHOW_VERSION 0x555e1
#define CMD_SUSFS_SHOW_ENABLED_FEATURES 0x555e2
#define CMD_SUSFS_SHOW_VARIANT 0x555e3
#define CMD_SUSFS_SHOW_SUS_SU_WORKING_MODE 0x555e4
#define CMD_SUSFS_SUS_SU 0x60000
#define CMD_SUSFS_ENABLE_AVC_LOG_SPOOFING 0x60010
#define CMD_SUSFS_ADD_SUS_MAP 0x60020
#define CMD_SUSFS_SET_PRIORITY_UID_FILTER 0x60030

#define SUSFS_MAX_LEN_PATHNAME 256
#define SUSFS_FAKE_CMDLINE_OR_BOOTCONFIG_SIZE 4096
#define NEW_UTS_LEN 64

struct st_susfs_sus_path {
	unsigned long target_ino;
	char target_pathname[SUSFS_MAX_LEN_PATHNAME];
};

struct st_susfs_sus_mount {
	char target_pathname[SUSFS_MAX_LEN_PATHNAME];
	unsigned long target_dev;
};

struct st_susfs_sus_kstat {
	int is_statically;
	unsigned long target_ino;
	char target_pathname[SUSFS_MAX_LEN_PATHNAME];
	unsigned long spoofed_ino;
	unsigned long spoofed_dev;
	unsigned int spoofed_nlink;
	long long spoofed_size;
	long spoofed_atime_tv_sec;
	long spoofed_mtime_tv_sec;
	long spoofed_ctime_tv_sec;
	long spoofed_atime_tv_nsec;
	long spoofed_mtime_tv_nsec;
	long spoofed_ctime_tv_nsec;
	unsigned long spoofed_blksize;
	unsigned long long spoofed_blocks;
};

struct st_susfs_try_umount {
	char target_pathname[SUSFS_MAX_LEN_PATHNAME];
	int mnt_mode;
};

struct st_susfs_uname {
	char release[NEW_UTS_LEN + 1];
	char version[NEW_UTS_LEN + 1];
};

struct st_susfs_open_redirect {
	unsigned long target_ino;
	char target_pathname[SUSFS_MAX_LEN_PATHNAME];
	char redirected_pathname[SUSFS_MAX_LEN_PATHNAME];
};

struct st_sus_su {
	int mode;
};

struct st_susfs_sus_map {
	char target_pathname[SUSFS_MAX_LEN_PATHNAME];
};

struct st_susfs_priority_uid_filter {
	char uid_strings[4096];
};

struct st_susfs_avc_log_spoofing {
	bool enabled;
};

static const char *const FEATURE_NAMES[] = {
	"CONFIG_KSU_SUSFS_SUS_PATH",                          /* bit 0 */
	"CONFIG_KSU_SUSFS_SUS_MOUNT",                         /* bit 1 */
	"CONFIG_KSU_SUSFS_AUTO_ADD_SUS_KSU_DEFAULT_MOUNT",    /* bit 2 */
	"CONFIG_KSU_SUSFS_AUTO_ADD_SUS_BIND_MOUNT",           /* bit 3 */
	"CONFIG_KSU_SUSFS_SUS_KSTAT",                         /* bit 4 */
	"CONFIG_KSU_SUSFS_SUS_OVERLAYFS",                     /* bit 5 */
	"CONFIG_KSU_SUSFS_TRY_UMOUNT",                        /* bit 6 */
	"CONFIG_KSU_SUSFS_AUTO_ADD_TRY_UMOUNT_FOR_BIND_MOUNT",/* bit 7 */
	"CONFIG_KSU_SUSFS_SPOOF_UNAME",                       /* bit 8 */
	"CONFIG_KSU_SUSFS_ENABLE_LOG",                        /* bit 9 */
	"CONFIG_KSU_SUSFS_HIDE_KSU_SUSFS_SYMBOLS",            /* bit 10 */
	"CONFIG_KSU_SUSFS_SPOOF_CMDLINE_OR_BOOTCONFIG",       /* bit 11 */
	"CONFIG_KSU_SUSFS_OPEN_REDIRECT",                     /* bit 12 */
	"CONFIG_KSU_SUSFS_SUS_SU",                            /* bit 13 */
	"CONFIG_KSU_SUSFS_HAS_MAGIC_MOUNT",                   /* bit 14 */
	"CONFIG_KSU_SUSFS_SUS_MAP",                           /* bit 15 */
	"CONFIG_KSU_SUSFS_PRIORITY_UID_FILTER",               /* bit 16 */
	"CONFIG_KSU_SUSFS_AVC_LOG_SPOOFING",                  /* bit 17 */
	"CONFIG_KSU_SUSFS_SUS_PATH_LOOP",                     /* bit 18 */
};

static int susfs_prctl(unsigned long cmd, unsigned long arg3, unsigned long arg4, int *error) {
	int ret;
	*error = -1;
	ret = prctl(KSU_INSTALL_MAGIC1, cmd, arg3, arg4, error);
	if (ret != 0) {
		fprintf(stderr, "ksu_susfs:[-] CMD: '0x%lx', prctl failed (ret=%d, errno=%d)\n",
			cmd, ret, errno);
		return -1;
	}
	return 0;
}

static void print_usage(const char *prog) {
	fprintf(stderr,
		"usage: %s <CMD> [CMD options]\n"
		"  add_sus_path <path>\n"
		"  add_sus_path_loop <path>\n"
		"  add_sus_mount <mounted_path>\n"
		"  add_try_umount <path> <0|1>\n"
		"  run_try_umount\n"
		"  add_sus_kstat <path>\n"
		"  update_sus_kstat <path>\n"
		"  update_sus_kstat_full_clone <path>\n"
		"  add_sus_kstat_statically <path> <ino> <dev> <nlink> <size> <atime> <atime_nsec> <mtime> <mtime_nsec> <ctime> <ctime_nsec> <blocks> <blksize>\n"
		"  set_uname <release> <version>\n"
		"  enable_log <0|1>\n"
		"  set_cmdline_or_bootconfig <file_path>\n"
		"  add_open_redirect <target_path> <redirected_path>\n"
		"  add_sus_map <path>\n"
		"  set_priority_uid_filter <uid1,uid2,...>\n"
		"  enable_avc_log_spoofing <0|1>\n"
		"  show <version|variant|enabled_features>\n",
		prog);
}

static void fill_stat_info(struct st_susfs_sus_kstat *info, const struct stat *sb) {
	info->spoofed_ino = sb->st_ino;
	info->spoofed_dev = sb->st_dev;
	info->spoofed_nlink = sb->st_nlink;
	info->spoofed_size = sb->st_size;
	info->spoofed_atime_tv_sec = sb->st_atim.tv_sec;
	info->spoofed_atime_tv_nsec = sb->st_atim.tv_nsec;
	info->spoofed_mtime_tv_sec = sb->st_mtim.tv_sec;
	info->spoofed_mtime_tv_nsec = sb->st_mtim.tv_nsec;
	info->spoofed_ctime_tv_sec = sb->st_ctim.tv_sec;
	info->spoofed_ctime_tv_nsec = sb->st_ctim.tv_nsec;
	info->spoofed_blocks = sb->st_blocks;
	info->spoofed_blksize = sb->st_blksize;
}

static unsigned long parse_ul_or_default(const char *s, unsigned long def) {
	return strcmp(s, "default") == 0 ? def : strtoul(s, NULL, 10);
}

static long long parse_ll_or_default(const char *s, long long def) {
	return strcmp(s, "default") == 0 ? def : strtoll(s, NULL, 10);
}

static long parse_l_or_default(const char *s, long def) {
	return strcmp(s, "default") == 0 ? def : strtol(s, NULL, 10);
}

static int parse_u32_or_default(const char *s, unsigned int def) {
	return strcmp(s, "default") == 0 ? def : (unsigned int)strtoul(s, NULL, 10);
}

int main(int argc, char *argv[]) {
	int error = 0;
	const char *cmd;

	if (argc < 2) {
		print_usage(argv[0]);
		return 1;
	}
	if (getuid() != 0) {
		fprintf(stderr, "ksu_susfs:[-] Must run as root\n");
		return 1;
	}

	cmd = argv[1];

	if (strcmp(cmd, "add_sus_path") == 0 && argc == 3) {
		struct st_susfs_sus_path info = {0};
		struct stat sb;
		if (stat(argv[2], &sb) != 0) {
			fprintf(stderr, "ksu_susfs:[-] Failed to get stat from path: '%s'\n", argv[2]);
			return 1;
		}
		info.target_ino = sb.st_ino;
		strncpy(info.target_pathname, argv[2], SUSFS_MAX_LEN_PATHNAME - 1);
		if (susfs_prctl(CMD_SUSFS_ADD_SUS_PATH, (unsigned long)&info, 0, &error) != 0)
			return 1;
		return error;
	}

	if (strcmp(cmd, "add_sus_path_loop") == 0 && argc == 3) {
		struct st_susfs_sus_path info = {0};
		struct stat sb;
		if (stat(argv[2], &sb) == 0)
			info.target_ino = sb.st_ino;
		strncpy(info.target_pathname, argv[2], SUSFS_MAX_LEN_PATHNAME - 1);
		if (susfs_prctl(CMD_SUSFS_ADD_SUS_PATH_LOOP, (unsigned long)&info, 0, &error) != 0)
			return 1;
		return error;
	}

	if (strcmp(cmd, "add_sus_mount") == 0 && argc == 3) {
		struct st_susfs_sus_mount info = {0};
		struct stat sb;
		if (stat(argv[2], &sb) != 0) {
			fprintf(stderr, "ksu_susfs:[-] Failed to get stat from path: '%s'\n", argv[2]);
			return 1;
		}
		info.target_dev = sb.st_dev;
		strncpy(info.target_pathname, argv[2], SUSFS_MAX_LEN_PATHNAME - 1);
		if (susfs_prctl(CMD_SUSFS_ADD_SUS_MOUNT, (unsigned long)&info, 0, &error) != 0)
			return 1;
		return error;
	}

	if (strcmp(cmd, "add_try_umount") == 0 && argc == 4) {
		struct st_susfs_try_umount info = {0};
		strncpy(info.target_pathname, argv[2], SUSFS_MAX_LEN_PATHNAME - 1);
		info.mnt_mode = atoi(argv[3]);
		if (info.mnt_mode != 0 && info.mnt_mode != 1) {
			fprintf(stderr, "ksu_susfs:[-] mnt_mode must be 0 or 1\n");
			return 1;
		}
		if (susfs_prctl(CMD_SUSFS_ADD_TRY_UMOUNT, (unsigned long)&info, 0, &error) != 0)
			return 1;
		return error;
	}

	if (strcmp(cmd, "run_try_umount") == 0 && argc == 2) {
		if (susfs_prctl(CMD_SUSFS_RUN_UMOUNT_FOR_CURRENT_MNT_NS, 0, 0, &error) != 0)
			return 1;
		return error;
	}

	if (strcmp(cmd, "add_sus_kstat") == 0 && argc == 3) {
		struct st_susfs_sus_kstat info = {0};
		struct stat sb;
		if (stat(argv[2], &sb) != 0) {
			fprintf(stderr, "ksu_susfs:[-] Failed to get stat from path: '%s'\n", argv[2]);
			return 1;
		}
		info.is_statically = 0;
		info.target_ino = sb.st_ino;
		strncpy(info.target_pathname, argv[2], SUSFS_MAX_LEN_PATHNAME - 1);
		fill_stat_info(&info, &sb);
		if (susfs_prctl(CMD_SUSFS_ADD_SUS_KSTAT, (unsigned long)&info, 0, &error) != 0)
			return 1;
		return error;
	}

	if ((strcmp(cmd, "update_sus_kstat") == 0 || strcmp(cmd, "update_sus_kstat_full_clone") == 0) && argc == 3) {
		struct st_susfs_sus_kstat info = {0};
		struct stat sb;
		if (stat(argv[2], &sb) != 0) {
			fprintf(stderr, "ksu_susfs:[-] Failed to get stat from path: '%s'\n", argv[2]);
			return 1;
		}
		info.target_ino = sb.st_ino;
		strncpy(info.target_pathname, argv[2], SUSFS_MAX_LEN_PATHNAME - 1);
		if (strcmp(cmd, "update_sus_kstat_full_clone") == 0)
			info.is_statically = 0;
		else
			info.is_statically = 1;
		if (susfs_prctl(CMD_SUSFS_UPDATE_SUS_KSTAT, (unsigned long)&info, 0, &error) != 0)
			return 1;
		return error;
	}

	if (strcmp(cmd, "add_sus_kstat_statically") == 0 && argc == 15) {
		struct st_susfs_sus_kstat info = {0};
		struct stat sb;
		if (stat(argv[2], &sb) != 0) {
			fprintf(stderr, "ksu_susfs:[-] Failed to get stat from path: '%s'\n", argv[2]);
			return 1;
		}
		info.is_statically = 1;
		info.target_ino = sb.st_ino;
		strncpy(info.target_pathname, argv[2], SUSFS_MAX_LEN_PATHNAME - 1);
		info.spoofed_ino = parse_ul_or_default(argv[3], sb.st_ino);
		info.spoofed_dev = parse_ul_or_default(argv[4], sb.st_dev);
		info.spoofed_nlink = parse_u32_or_default(argv[5], sb.st_nlink);
		info.spoofed_size = parse_ll_or_default(argv[6], sb.st_size);
		info.spoofed_atime_tv_sec = parse_l_or_default(argv[7], sb.st_atim.tv_sec);
		info.spoofed_atime_tv_nsec = parse_l_or_default(argv[8], sb.st_atim.tv_nsec);
		info.spoofed_mtime_tv_sec = parse_l_or_default(argv[9], sb.st_mtim.tv_sec);
		info.spoofed_mtime_tv_nsec = parse_l_or_default(argv[10], sb.st_mtim.tv_nsec);
		info.spoofed_ctime_tv_sec = parse_l_or_default(argv[11], sb.st_ctim.tv_sec);
		info.spoofed_ctime_tv_nsec = parse_l_or_default(argv[12], sb.st_ctim.tv_nsec);
		info.spoofed_blocks = (unsigned long long)parse_ll_or_default(argv[13], sb.st_blocks);
		info.spoofed_blksize = parse_ul_or_default(argv[14], sb.st_blksize);
		if (susfs_prctl(CMD_SUSFS_ADD_SUS_KSTAT_STATICALLY, (unsigned long)&info, 0, &error) != 0)
			return 1;
		return error;
	}

	if (strcmp(cmd, "set_uname") == 0 && argc == 4) {
		struct st_susfs_uname info = {0};
		strncpy(info.release, argv[2], NEW_UTS_LEN);
		strncpy(info.version, argv[3], NEW_UTS_LEN);
		if (susfs_prctl(CMD_SUSFS_SET_UNAME, (unsigned long)&info, 0, &error) != 0)
			return 1;
		return error;
	}

	if (strcmp(cmd, "enable_log") == 0 && argc == 3) {
		unsigned long val = (strcmp(argv[2], "1") == 0) ? 1 : 0;
		if (susfs_prctl(CMD_SUSFS_ENABLE_LOG, val, 0, &error) != 0)
			return 1;
		return 0;
	}

	if (strcmp(cmd, "set_cmdline_or_bootconfig") == 0 && argc == 3) {
		char buf[SUSFS_FAKE_CMDLINE_OR_BOOTCONFIG_SIZE];
		FILE *fp = fopen(argv[2], "rb");
		size_t n;
		if (!fp) {
			fprintf(stderr, "ksu_susfs:[-] Failed to open '%s'\n", argv[2]);
			return 1;
		}
		memset(buf, 0, sizeof(buf));
		n = fread(buf, 1, sizeof(buf) - 1, fp);
		fclose(fp);
		if (n == 0) {
			fprintf(stderr, "ksu_susfs:[-] File '%s' is empty\n", argv[2]);
			return 1;
		}
		if (susfs_prctl(CMD_SUSFS_SET_CMDLINE_OR_BOOTCONFIG, (unsigned long)buf, 0, &error) != 0)
			return 1;
		return error;
	}

	if (strcmp(cmd, "add_open_redirect") == 0 && argc == 4) {
		struct st_susfs_open_redirect info = {0};
		struct stat sb;
		if (stat(argv[2], &sb) != 0) {
			fprintf(stderr, "ksu_susfs:[-] Failed to get stat from path: '%s'\n", argv[2]);
			return 1;
		}
		info.target_ino = sb.st_ino;
		strncpy(info.target_pathname, argv[2], SUSFS_MAX_LEN_PATHNAME - 1);
		strncpy(info.redirected_pathname, argv[3], SUSFS_MAX_LEN_PATHNAME - 1);
		if (susfs_prctl(CMD_SUSFS_ADD_OPEN_REDIRECT, (unsigned long)&info, 0, &error) != 0)
			return 1;
		return error;
	}

	if (strcmp(cmd, "add_sus_map") == 0 && argc == 3) {
		struct st_susfs_sus_map info = {0};
		strncpy(info.target_pathname, argv[2], SUSFS_MAX_LEN_PATHNAME - 1);
		if (susfs_prctl(CMD_SUSFS_ADD_SUS_MAP, (unsigned long)&info, 0, &error) != 0)
			return 1;
		return error;
	}

	if (strcmp(cmd, "set_priority_uid_filter") == 0 && argc == 3) {
		struct st_susfs_priority_uid_filter info = {0};
		strncpy(info.uid_strings, argv[2], sizeof(info.uid_strings) - 1);
		if (susfs_prctl(CMD_SUSFS_SET_PRIORITY_UID_FILTER, (unsigned long)&info, 0, &error) != 0)
			return 1;
		return error;
	}

	if (strcmp(cmd, "enable_avc_log_spoofing") == 0 && argc == 3) {
		struct st_susfs_avc_log_spoofing info = {0};
		info.enabled = (strcmp(argv[2], "1") == 0);
		if (susfs_prctl(CMD_SUSFS_ENABLE_AVC_LOG_SPOOFING, (unsigned long)&info, 0, &error) != 0)
			return 1;
		return error;
	}

	if (strcmp(cmd, "show") == 0 && argc == 3) {
		if (strcmp(argv[2], "version") == 0) {
			char version[64] = {0};
			if (susfs_prctl(CMD_SUSFS_SHOW_VERSION, (unsigned long)version, 0, &error) != 0)
				return 1;
			printf("%s\n", version);
			return error;
		}
		if (strcmp(argv[2], "variant") == 0) {
			char variant[64] = {0};
			if (susfs_prctl(CMD_SUSFS_SHOW_VARIANT, (unsigned long)variant, 0, &error) != 0)
				return 1;
			printf("%s\n", variant);
			return error;
		}
		if (strcmp(argv[2], "enabled_features") == 0) {
			uint64_t features = 0;
			size_t i;
			if (susfs_prctl(CMD_SUSFS_SHOW_ENABLED_FEATURES, (unsigned long)&features, 0, &error) != 0)
				return 1;
			for (i = 0; i < sizeof(FEATURE_NAMES) / sizeof(FEATURE_NAMES[0]); i++) {
				if (features & (1ULL << i))
					printf("%s\n", FEATURE_NAMES[i]);
			}
			return error;
		}
	}

	print_usage(argv[0]);
	return 1;
}
