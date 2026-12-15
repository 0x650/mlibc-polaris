#include <abi-bits/fcntl.h>
#include <abi-bits/ioctls.h>
#include <abi-bits/pid_t.h>
#include <bits/syscall.h>
#include <errno.h>
#include <mlibc/all-sysdeps.hpp>
#include <mlibc/debug.hpp>
#include <mlibc/sysdeps.hpp>
#include <mlibc/tcb.hpp>
#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>
#include <sys/uio.h>
#include <syslog.h>
#include <termios.h>

#define STRINGIFY_(X) #X
#define STRINGIFY(X) STRINGIFY_(X)
#define STUB_ONLY                                                                                  \
	{                                                                                              \
		sysdep<LibcLog>("STUB_ONLY function on line " STRINGIFY(__LINE__) " was called\r\n");      \
		sysdep<LibcPanic>();                                                                       \
	}

namespace mlibc {

int Sysdeps<Ioctl>::operator()(int fd, unsigned long request, void *arg, int *result) {
	int ret = syscall(SYSCALL_IOCTL, fd, request, arg);
	if (ret < 0) {
		if (result != nullptr) {
			*result = -1;
		}
		return -ret;
	}

	if (result != nullptr) {
		*result = ret;
	}
	return 0;
}

int Sysdeps<Isatty>::operator()(int fd) {
	struct winsize ws;
	// If we're a TTY then this call will succeed.
	if (!sysdep<Ioctl>(fd, TIOCGWINSZ, &ws, nullptr))
		return 0;

	return ENOTTY;
}

int Sysdeps<Stat>::operator()(
    fsfd_target fsfdt, int fd, const char *path, int flags, struct stat *statbuf
) {
	switch (fsfdt) {
		case fsfd_target::path:
			return -syscall(SYSCALL_STATAT, AT_FDCWD, path, flags, statbuf);
		case fsfd_target::fd:
			return -syscall(SYSCALL_FSTAT, fd, statbuf);
		case fsfd_target::fd_path:
			return -syscall(SYSCALL_STATAT, AT_FDCWD, path, flags, statbuf);
		default:
			mlibc::infoLogger() << "mlibc: stat: Unknown fsfd_target: " << (int)fsfdt
			                    << frg::endlog;
			return ENOSYS;
	}
}

// clang-format off
int Sysdeps<Socket>::operator()(int family, int type, int protocol, int *fd) STUB_ONLY

int Sysdeps<Dup>::operator()(int fd, int flags, int *newfd) STUB_ONLY

int Sysdeps<Dup2>::operator()(int fd, int flags, int newfd) STUB_ONLY
// clang-format on

} // namespace mlibc
