/*
 * The emulator only knows the CAN sockets of Linux, which many computers and containers do not
 * have. This small library (LD_PRELOAD) carries the frames over UDP to rig.mjs instead:
 * struct can_frame as it is, 16 bytes. The port comes from JETCU_CAN_PORT.
 *
 * It also keeps the sending memory of the network connections small. Otherwise this computer
 * takes megabytes for a page that reads nothing, and the ESP32 never notices such a page.
 */
#define _GNU_SOURCE
#include <arpa/inet.h>
#include <dlfcn.h>
#include <linux/can.h>
#include <net/if.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/socket.h>

static int can_fd = -1;

int socket(int domain, int type, int protocol)
{
	int (*real)(int, int, int) = (int (*)(int, int, int))dlsym(RTLD_NEXT, "socket");
	if (domain != PF_CAN)
		return real(domain, type, protocol);
	return can_fd = real(AF_INET, SOCK_DGRAM | (type & (SOCK_CLOEXEC | SOCK_NONBLOCK)), 0);
}

int bind(int fd, const struct sockaddr *a, socklen_t n)
{
	int (*real)(int, const struct sockaddr *, socklen_t) = (int (*)(int, const struct sockaddr *, socklen_t))dlsym(RTLD_NEXT, "bind");
	struct sockaddr_in to;
	const char *port = getenv("JETCU_CAN_PORT");
	if (fd < 0 || fd != can_fd || !port)
		return real(fd, a, n);
	memset(&to, 0, sizeof to);
	to.sin_family = AF_INET;
	to.sin_port = htons((unsigned short)atoi(port));
	to.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	if (connect(fd, (struct sockaddr *)&to, sizeof to))
		return -1;
	return send(fd, "", 1, 0) == 1 ? 0 : -1;     /* tells rig.mjs where to send */
}

int setsockopt(int fd, int level, int name, const void *v, socklen_t n)
{
	int (*real)(int, int, int, const void *, socklen_t) = (int (*)(int, int, int, const void *, socklen_t))dlsym(RTLD_NEXT, "setsockopt");
	return fd >= 0 && fd == can_fd ? 0 : real(fd, level, name, v, n);
}

int ioctl(int fd, unsigned long what, ...)
{
	int (*real)(int, unsigned long, ...) = (int (*)(int, unsigned long, ...))dlsym(RTLD_NEXT, "ioctl");
	va_list l;
	void *p;
	va_start(l, what);
	p = va_arg(l, void *);
	va_end(l);
	if (fd >= 0 && fd == can_fd && (what == SIOCGIFINDEX || what == SIOCGIFMTU)) {
		if (what == SIOCGIFMTU)
			((struct ifreq *)p)->ifr_mtu = CAN_MTU;
		else
			((struct ifreq *)p)->ifr_ifindex = 1;
		return 0;
	}
	return real(fd, what, p);
}

int accept(int fd, struct sockaddr *a, socklen_t *n)
{
	int (*real)(int, struct sockaddr *, socklen_t *) = (int (*)(int, struct sockaddr *, socklen_t *))dlsym(RTLD_NEXT, "accept");
	int s = real(fd, a, n), size = 8192;
	if (s >= 0)
		(void)setsockopt(s, SOL_SOCKET, SO_SNDBUF, &size, sizeof size);
	return s;
}
