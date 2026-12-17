#include <abi-bits/fcntl.h>
#include <abi-bits/ioctls.h>
#include <abi-bits/pid_t.h>
#include <bits/syscall.h>
#include <cstdint>
#include <errno.h>
#include <mlibc/all-sysdeps.hpp>
#include <mlibc/debug.hpp>
#include <mlibc/sysdeps.hpp>
#include <mlibc/tcb.hpp>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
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
			return -syscall(SYSCALL_STATAT, fd, path, flags, statbuf);
		default:
			mlibc::infoLogger() << "mlibc: stat: Unknown fsfd_target: " << (int)fsfdt
			                    << frg::endlog;
			return ENOSYS;
	}
}

int Sysdeps<Fork>::operator()(pid_t *child) {
	int ret = syscall(SYSCALL_FORK);
	if (ret < 0) {
		return -ret;
	}
	*child = ret;
	return 0;
}

int Sysdeps<Execve>::operator()(const char *path, char *const argv[], char *const envp[]) {
	return -syscall(SYSCALL_EXEC, path, argv, envp);
}

int
Sysdeps<Waitpid>::operator()(pid_t pid, int *status, int flags, struct rusage *ru, pid_t *ret_pid) {
	if (ru != nullptr) {
		mlibc::infoLogger() << "mlibc: waitpid: rusage is not implemented " << frg::endlog;
		return ENOSYS;
	}
again:
	int ret = syscall(SYSCALL_WAITPID, pid, status, flags);
	if (ret < 0) {
		if (ret == -EINTR) {
			goto again;
		}
		return -ret;
	}
	*ret_pid = ret;
	return 0;
}

int Sysdeps<Socket>::operator()(int family, int type, int protocol, int *fd) STUB_ONLY

    gid_t Sysdeps<GetGid>::operator()() {
	return 0;
}

gid_t Sysdeps<GetEgid>::operator()() { return 0; }

uid_t Sysdeps<GetUid>::operator()() { return 0; }

uid_t Sysdeps<GetEuid>::operator()() { return 0; }

pid_t Sysdeps<GetPid>::operator()() { return syscall(SYSCALL_GETPID); }

pid_t Sysdeps<GetTid>::operator()() { return syscall(SYSCALL_GETTID); }

pid_t Sysdeps<GetPpid>::operator()() { return syscall(SYSCALL_GETPPID); }

int Sysdeps<GetPgid>::operator()(pid_t pid, pid_t *pgid) { return 0; }

int Sysdeps<GetSid>::operator()(pid_t pid, pid_t *sid) { return 0; }

int Sysdeps<SetPgid>::operator()(pid_t pid, pid_t pgid) { return 0; }

int Sysdeps<Sigprocmask>::operator()(
    int how, const sigset_t *__restrict set, sigset_t *__restrict retrieve
) {
	mlibc::infoLogger() << "mlibc: sys_sigprocmask() is a stub" << frg::endlog;
	return 0;
}

int Sysdeps<Sigaction>::operator()(
    int sig, const struct sigaction *__restrict act, struct sigaction *__restrict oact
) {
	mlibc::infoLogger() << "mlibc: sys_sigaction() is a stub" << frg::endlog;
	return 0;
}

int Sysdeps<Uname>::operator()(struct utsname *buf) { return -syscall(SYSCALL_UNAME, buf); }

int Sysdeps<GetHostname>::operator()(char *buffer, size_t bufsize) {
	struct utsname name;
	int i = sysdep<Uname>(&name);
	if (i)
		return i;
	if (bufsize >= sizeof(name.nodename))
		bufsize = sizeof(name.nodename) - 1;
	memcpy(buffer, name.nodename, bufsize);
	return 0;
}

int Sysdeps<Fcntl>::operator()(int fd, int request, va_list args, int *result) {
	int ret = syscall(SYSCALL_FCNTL, fd, request, va_arg(args, size_t));
	if (ret < 0) {
		return -ret;
	}
	if (result != nullptr) {
		*result = ret;
	}
	return 0;
}

int Sysdeps<GetCwd>::operator()(char *buffer, size_t size) {
	return -syscall(SYSCALL_GETCWD, (size_t)buffer, size);
}

int Sysdeps<Chdir>::operator()(const char *path) { return -syscall(SYSCALL_CHDIR, (size_t)path); }

int Sysdeps<Dup>::operator()(int fd, int flags, int *newfd) {
	int ret = syscall(SYSCALL_FCNTL, fd, F_DUPFD, flags);
	if (ret < 0) {
		return -ret;
	}
	if (newfd != nullptr) {
		*newfd = ret;
	}
	return 0;
}

int Sysdeps<Dup2>::operator()(int fd, int flags, int newfd) {
	if (fd == newfd) {
		return 0;
	}

	int ret = syscall(SYSCALL_DUP3, fd, newfd, flags);
	if (ret < 0) {
		return -ret;
	}
	return 0;
}

} // namespace mlibc
