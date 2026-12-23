// SPDX-License-Identifier: GPL-2.0
/*
 * Minimal init + shell for the ALOR/vantage mainline bring-up initramfs.
 *
 * Built with: zig cc -target aarch64-linux-musl -static
 *
 * It mounts the pseudo filesystems, runs /init.sh line by line and then
 * offers an interactive prompt on the console. Commands are either
 * builtins (implemented here) or executed from /bin via execvp().
 */
#define _GNU_SOURCE
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mount.h>
#include <sys/reboot.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/types.h>
#include <sys/utsname.h>
#include <sys/wait.h>
#include <unistd.h>

#define MAX_ARGS 32

static void mount_pseudo(void)
{
	mkdir("/proc", 0755);
	mkdir("/sys", 0755);
	mkdir("/dev", 0755);
	mkdir("/tmp", 01777);
	mkdir("/dev/pts", 0755);

	mount("proc", "/proc", "proc", 0, NULL);
	mount("sysfs", "/sys", "sysfs", 0, NULL);
	mount("devtmpfs", "/dev", "devtmpfs", 0, NULL);
	mount("devpts", "/dev/pts", "devpts", 0, NULL);
	mount("tmpfs", "/tmp", "tmpfs", 0, NULL);
	mkdir("/sys/fs/pstore", 0755);
	mount("pstore", "/sys/fs/pstore", "pstore", 0, NULL);
}

static int kmsg_fd = -1;
static char bound_udc[64];

static void klog(const char *fmt, ...)
{
	char buf[512];
	va_list ap;
	int n;

	if (kmsg_fd < 0)
		return;
	va_start(ap, fmt);
	n = vsnprintf(buf, sizeof(buf), fmt, ap);
	va_end(ap);
	if (n > 0)
		write(kmsg_fd, buf, n < (int)sizeof(buf) ? n : (int)sizeof(buf) - 1);
}

static int wait_udc_configured(const char *udc, int seconds)
{
	char path[128], buf[64];
	int i;

	snprintf(path, sizeof(path), "/sys/class/udc/%s/state", udc);
	for (i = 0; i < seconds * 2; i++) {
		int fd = open(path, O_RDONLY);
		ssize_t n;

		if (fd >= 0) {
			n = read(fd, buf, sizeof(buf) - 1);
			close(fd);
			if (n > 0) {
				buf[n] = '\0';
				buf[strcspn(buf, "\r\n")] = '\0';
				if (!strcmp(buf, "configured"))
					return 0;
			}
		}
		usleep(500000);
	}
	return -1;
}

static void setup_console(void)
{
	int fd = open("/dev/console", O_RDWR);

	if (fd < 0)
		return;
	dup2(fd, 0);
	dup2(fd, 1);
	dup2(fd, 2);
	if (fd > 2)
		close(fd);
}

static void disarm_panic_after(void)
{
	int fd = open("/proc/sys/kernel/panic_after", O_WRONLY);

	if (fd < 0)
		return;
	if (write(fd, "0\n", 2) == 2)
		printf("init: panic_after disarmed\n");
	close(fd);
}

static int use_usb_console(void)
{
	int fd = -1;
	int i;

	for (i = 0; i < 20; i++) {
		fd = open("/dev/ttyGS0", O_RDWR);
		if (fd >= 0)
			break;
		sleep(1);
	}
	if (fd < 0) {
		printf("usb: /dev/ttyGS0 not available\n");
		return -1;
	}
	dup2(fd, 0);
	dup2(fd, 1);
	dup2(fd, 2);
	if (fd > 2)
		close(fd);
	printf("\n== ALOR/vantage USB console on ttyGS0 ==\n");
	printf("type 'dmesg', 'ls /proc/device-tree', ... ('reboot' to leave)\n");
	return 0;
}

static void start_kmsg_mirror(void)
{
	int kfd, cfd;
	pid_t pid;

	kfd = open("/dev/kmsg", O_RDONLY | O_NONBLOCK);
	if (kfd < 0)
		return;
	cfd = open("/dev/ttyGS0", O_WRONLY);
	if (cfd < 0) {
		close(kfd);
		return;
	}
	pid = fork();
	if (pid != 0) {
		close(kfd);
		close(cfd);
		return;
	}
	for (;;) {
		char buf[1024];
		ssize_t n = read(kfd, buf, sizeof(buf));

		if (n > 0)
			write(cfd, buf, n);
		else
			usleep(100000);
	}
}

static int parse(char *line, char **argv)
{
	int argc = 0;

	for (;;) {
		while (*line == ' ' || *line == '\t')
			line++;
		if (!*line)
			break;
		if (argc >= MAX_ARGS - 1)
			break;
		argv[argc++] = line;
		while (*line && *line != ' ' && *line != '\t')
			line++;
		if (*line)
			*line++ = '\0';
	}
	argv[argc] = NULL;
	return argc;
}

static void do_ls(const char *path)
{
	DIR *d = opendir(path ? path : ".");
	struct dirent *de;

	if (!d) {
		printf("ls: %s: %s\n", path ? path : ".", strerror(errno));
		return;
	}
	while ((de = readdir(d)))
		printf("%s  ", de->d_name);
	printf("\n");
	closedir(d);
}

static void do_cat(const char *path)
{
	char buf[1024];
	ssize_t n;
	int fd = open(path, O_RDONLY);

	if (fd < 0) {
		printf("cat: %s: %s\n", path, strerror(errno));
		return;
	}
	while ((n = read(fd, buf, sizeof(buf))) > 0)
		fwrite(buf, 1, n, stdout);
	close(fd);
}

static void do_dmesg(void)
{
	char buf[4096];
	ssize_t n;
	int fd = open("/dev/kmsg", O_RDONLY | O_NONBLOCK);

	if (fd < 0) {
		printf("dmesg: %s\n", strerror(errno));
		return;
	}
	while ((n = read(fd, buf, sizeof(buf))) > 0)
		fwrite(buf, 1, n, stdout);
	close(fd);
}

static int run(char **argv)
{
	pid_t pid;
	int status;

	pid = fork();
	if (pid == 0) {
		execvp(argv[0], argv);
		printf("%s: not found\n", argv[0]);
		_exit(127);
	}
	if (pid < 0) {
		printf("fork: %s\n", strerror(errno));
		return -1;
	}
	waitpid(pid, &status, 0);
	return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}

/* Returns 1 if the command was handled as a builtin. */
static int builtin(int argc, char **argv)
{
	if (!strcmp(argv[0], "cd")) {
		if (chdir(argc > 1 ? argv[1] : "/"))
			printf("cd: %s\n", strerror(errno));
		return 1;
	}
	if (!strcmp(argv[0], "echo")) {
		for (int i = 1; i < argc; i++)
			printf("%s%s", i > 1 ? " " : "", argv[i]);
		printf("\n");
		return 1;
	}
	if (!strcmp(argv[0], "insmod")) {
		int fd, ret;

		if (argc < 2) {
			printf("insmod: missing module path\n");
			return 1;
		}
		fd = open(argv[1], O_RDONLY);
		if (fd < 0) {
			printf("insmod: %s: %s\n", argv[1], strerror(errno));
			return 1;
		}
		ret = syscall(__NR_finit_module, fd, "", 0);
		if (ret)
			printf("insmod: %s: %s\n", argv[1], strerror(errno));
		else
			printf("insmod: loaded %s\n", argv[1]);
		close(fd);
		return 1;
	}
	if (!strcmp(argv[0], "ls")) {
		do_ls(argc > 1 ? argv[1] : NULL);
		return 1;
	}
	if (!strcmp(argv[0], "cat")) {
		for (int i = 1; i < argc; i++)
			do_cat(argv[i]);
		return 1;
	}
	if (!strcmp(argv[0], "dmesg")) {
		do_dmesg();
		return 1;
	}
	if (!strcmp(argv[0], "mount")) {
		if (argc < 4) {
			FILE *f = fopen("/proc/mounts", "r");
			char line[512];

			if (f) {
				while (fgets(line, sizeof(line), f))
					fputs(line, stdout);
				fclose(f);
			}
			return 1;
		}
		if (mount(argv[1], argv[2], argv[3], 0, NULL))
			printf("mount: %s\n", strerror(errno));
		return 1;
	}
	if (!strcmp(argv[0], "umount")) {
		if (argc > 1 && umount(argv[1]))
			printf("umount: %s\n", strerror(errno));
		return 1;
	}
	if (!strcmp(argv[0], "mkdir")) {
		for (int i = 1; i < argc; i++)
			mkdir(argv[i], 0755);
		return 1;
	}
	if (!strcmp(argv[0], "sleep")) {
		sleep(argc > 1 ? atoi(argv[1]) : 1);
		return 1;
	}
	if (!strcmp(argv[0], "reboot")) {
		sync();
		reboot(RB_AUTOBOOT);
		return 1;
	}
	if (!strcmp(argv[0], "poweroff")) {
		sync();
		reboot(RB_POWER_OFF);
		return 1;
	}
	return 0;
}

static void arm_hardware_watchdog(void)
{
	int fd = open("/dev/watchdog", O_WRONLY);

	if (fd < 0) {
		printf("init: no /dev/watchdog\n");
		return;
	}
	/* Keep the fd open and never pet it: a hang now resets the phone. */
	printf("init: hardware watchdog armed (not petted), a hang resets\n");
}

static void run_line(char *line)
{
	char *argv[MAX_ARGS];
	int argc;

	while (*line == ' ' || *line == '\t')
		line++;
	if (!*line || *line == '#')
		return;
	argc = parse(line, argv);
	if (!argc)
		return;
	if (!builtin(argc, argv))
		run(argv);
}

static int write_file(const char *dir, const char *name, const char *val)
{
	char path[256];
	int fd;

	snprintf(path, sizeof(path), "%s/%s", dir, name);
	fd = open(path, O_WRONLY);
	if (fd < 0)
		return -errno;
	if (write(fd, val, strlen(val)) != (ssize_t)strlen(val)) {
		close(fd);
		return -EIO;
	}
	close(fd);
	return 0;
}

/*
 * Bring up a USB ACM serial gadget so the initramfs can be driven over the
 * phone's USB port when no UART is available (ttyGS0 on the host side).
 */
static int usb_acm_gadget(void)
{
	static const char *const gadget = "/sys/kernel/config/usb_gadget/g1";
	static const char *const config = "/sys/kernel/config/usb_gadget/g1/configs/c.1";
	static const char *const func = "/sys/kernel/config/usb_gadget/g1/functions/acm.GS0";
	static const char *const link = "/sys/kernel/config/usb_gadget/g1/configs/c.1/acm.GS0";
	char udc[64] = "";
	DIR *d;
	struct dirent *de;
	int tries;

	mkdir("/sys/kernel/config", 0755);
	mount("configfs", "/sys/kernel/config", "configfs", 0, NULL);

	/* dwc3 probes through deferred probing; give it time to publish UDC. */
	for (tries = 0; tries < 40 && !udc[0]; tries++) {
		d = opendir("/sys/class/udc");
		if (d) {
			while ((de = readdir(d))) {
				if (de->d_name[0] == '.')
					continue;
				snprintf(udc, sizeof(udc), "%s", de->d_name);
				break;
			}
			closedir(d);
		}
		if (!udc[0])
			sleep(1);
	}
	if (!udc[0]) {
		printf("usb: no UDC controller\n");
		klog("HR usb: no UDC controller after 40s\n");
		return -ENODEV;
	}
	klog("HR usb: UDC %s\n", udc);

	mkdir(gadget, 0755);
	mkdir(config, 0755);
	mkdir(func, 0755);
	symlink(func, link);

	write_file(gadget, "idVendor", "0x1d6b");
	write_file(gadget, "idProduct", "0x0104");
	write_file(gadget, "bcdDevice", "0x0100");
	write_file(gadget, "bcdUSB", "0x0200");
	write_file(config, "MaxPower", "500");

	if (write_file(gadget, "UDC", udc)) {
		printf("usb: failed to bind UDC %s\n", udc);
		klog("HR usb: failed to bind UDC %s\n", udc);
		return -EIO;
	}
	snprintf(bound_udc, sizeof(bound_udc), "%s", udc);

	printf("usb: ACM gadget bound to %s (ttyGS0 on the host)\n", udc);
	klog("HR usb: gadget bound to %s\n", udc);
	return 0;
}

static int cmdline_has(const char *key)
{
	char buf[2048];
	ssize_t n;
	int fd = open("/proc/cmdline", O_RDONLY);

	if (fd < 0)
		return 0;
	n = read(fd, buf, sizeof(buf) - 1);
	close(fd);
	if (n <= 0)
		return 0;
	buf[n] = '\0';
	return strstr(buf, key) != NULL;
}

static void run_script(const char *path)
{
	char line[1024];
	FILE *f = fopen(path, "r");

	if (!f)
		return;
	printf("init: running %s\n", path);
	while (fgets(line, sizeof(line), f)) {
		line[strcspn(line, "\r\n")] = '\0';
		run_line(line);
	}
	fclose(f);
}

static int is_mainline_kernel(void)
{
	struct utsname u;

	if (uname(&u))
		return 0;
	return strstr(u.release, "halcyon_rain") != NULL;
}

int main(int argc, char **argv)
{
	char line[1024];

	/*
	 * Dual-mode init_boot: on the stock Android kernel immediately chain
	 * to the original KernelSU init, so the phone still boots normally.
	 * On the mainline bring-up kernel run the diagnostic shell instead.
	 */
	if (!is_mainline_kernel()) {
		execv("/init.ksu", argv);
		execv("/init.real", argv);
		printf("init: cannot chain to /init.ksu or /init.real\n");
		for (;;)
			pause();
	}

	mount_pseudo();
	kmsg_fd = open("/dev/kmsg", O_WRONLY);
	klog("HR init: mainline init start\n");
	setup_console();

	printf("\n== ALOR/vantage bring-up init ==\n");

	if (cmdline_has("hr.usb")) {
		int ok = usb_acm_gadget() == 0;

		if (ok && wait_udc_configured(bound_udc, 20) != 0) {
			klog("HR usb: UDC %s not configured\n", bound_udc);
			ok = 0;
		}
		if (ok)
			ok = use_usb_console() == 0;
		if (ok) {
			/* Shell is reachable: cancel the 60 s boot deadline. */
			klog("HR usb: console ready, disarming panic_after\n");
			disarm_panic_after();
			start_kmsg_mirror();
		} else {
			klog("HR usb: console failed, panic_after stays armed\n");
			printf("init: USB console failed, panic_after stays armed\n");
		}
	} else {
		disarm_panic_after();
		arm_hardware_watchdog();
	}

	run_script("/init.sh");

	if (cmdline_has("hr.panic")) {
		int fd;

		/* Marker for the pstore record: proves init was reached. */
		fd = open("/dev/kmsg", O_WRONLY);
		if (fd >= 0) {
			write(fd, "HR_INIT_REACHED\n", 16);
			close(fd);
		}

		printf("init: hr.panic, panicking in 5s to keep the log in ramoops\n");
		sleep(5);
		sync();
		fd = open("/proc/sysrq-trigger", O_WRONLY);
		if (fd >= 0) {
			write(fd, "c", 1);
			close(fd);
		}
	} else if (cmdline_has("hr.diag")) {
		printf("init: hr.diag, rebooting in 5s (log kept in ramoops)\n");
		sleep(5);
		sync();
		reboot(RB_AUTOBOOT);
	}

	for (;;) {
		printf("vantage# ");
		fflush(stdout);
		if (!fgets(line, sizeof(line), stdin))
			break;
		line[strcspn(line, "\r\n")] = '\0';
		if (!strcmp(line, "exit"))
			break;
		run_line(line);
	}

	printf("init: console closed, sleeping\n");
	for (;;)
		pause();
}
