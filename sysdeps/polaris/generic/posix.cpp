#include <abi-bits/fcntl.h>
#include <abi-bits/ioctls.h>
#include <abi-bits/pid_t.h>
#include <bits/syscall.h>
#include <cstdint>
#include <errno.h>
#include <mlibc/all-sysdeps.hpp>
#include <mlibc/sysdeps.hpp>
#include <mlibc/tcb.hpp>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <sys/types.h>
#include <sys/uio.h>
#include <syslog.h>
#include <termios.h>

namespace mlibc {

int Sysdeps<Ioctl>::operator()(int fd, unsigned long request, void *arg, int *result) {
	(void)fd;
	(void)request;
	(void)arg;
	(void)result;
	return ENOSYS;
}

int Sysdeps<Isatty>::operator()(int fd) {
	struct winsize ws;
	// If we're a TTY then this call will succeed.
	// if (!sysdep<Ioctl>(fd, TIOCGWINSZ, &ws, nullptr))
	return 0;

	// return ENOTTY;
}

} // namespace mlibc
