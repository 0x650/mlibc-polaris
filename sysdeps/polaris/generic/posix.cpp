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
#include <stdio.h>
#include <stdlib.h>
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

int Sysdeps<GetResuid>::operator()(uid_t *ruid, uid_t *euid, uid_t *suid) {
	if (ruid != nullptr) {
		*ruid = 0;
	}

	if (euid != nullptr) {
		*euid = 0;
	}

	if (suid != nullptr) {
		*suid = 0;
	}

	return (ruid != nullptr && euid != nullptr && suid != nullptr) ? 0 : EFAULT;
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

int Sysdeps<Ppoll>::operator()(
    struct pollfd *fds,
    nfds_t count,
    const struct timespec *timeout,
    const sigset_t *sigmask,
    int *num_events
) {
	ssize_t ret = syscall(SYSCALL_PPOLL, fds, count, timeout, sigmask);
	if (ret < 0) {
		return -ret;
	}

	if (num_events != nullptr) {
		*num_events = ret;
	}

	return 0;
}

int Sysdeps<Poll>::operator()(struct pollfd *fds, nfds_t count, int timeout, int *num_events) {
	struct timespec ts;
	ts.tv_sec = timeout / 1000;
	ts.tv_nsec = (timeout % 1000) * 1000000;

	return sysdep<Ppoll>(fds, count, timeout != -1 ? &ts : nullptr, nullptr, num_events);
}

int Sysdeps<Pselect>::operator()(
    int num_fds,
    fd_set *read_set,
    fd_set *write_set,
    fd_set *except_set,
    const struct timespec *timeout,
    const sigset_t *sigmask,
    int *num_events
) {
	pollfd *fds = (pollfd *)malloc(num_fds * sizeof(pollfd));

	if (fds == NULL)
		return ENOMEM;

	int actual_count = 0;

	for (int fd = 0; fd < num_fds; ++fd) {
		short events = 0;
		if (read_set && FD_ISSET(fd, read_set)) {
			events |= POLLIN;
		}

		if (write_set && FD_ISSET(fd, write_set)) {
			events |= POLLOUT;
		}

		if (except_set && FD_ISSET(fd, except_set)) {
			events |= POLLPRI;
		}

		if (events) {
			fds[actual_count].fd = fd;
			fds[actual_count].events = events;
			fds[actual_count].revents = 0;
			actual_count++;
		}
	}

	int num;
	int err = sysdep<Ppoll>(fds, actual_count, timeout, sigmask, &num);

	if (err) {
		free(fds);
		return err;
	}

#define READ_SET_POLLSTUFF (POLLIN | POLLHUP | POLLERR)
#define WRITE_SET_POLLSTUFF (POLLOUT | POLLERR)
#define EXCEPT_SET_POLLSTUFF (POLLPRI)

	int return_count = 0;
	for (int fd = 0; fd < actual_count; ++fd) {
		int events = fds[fd].events;
		if ((events & POLLIN) && (fds[fd].revents & READ_SET_POLLSTUFF) == 0) {
			FD_CLR(fds[fd].fd, read_set);
			events &= ~POLLIN;
		}

		if ((events & POLLOUT) && (fds[fd].revents & WRITE_SET_POLLSTUFF) == 0) {
			FD_CLR(fds[fd].fd, write_set);
			events &= ~POLLOUT;
		}

		if ((events & POLLPRI) && (fds[fd].revents & EXCEPT_SET_POLLSTUFF) == 0) {
			FD_CLR(fds[fd].fd, except_set);
			events &= ~POLLPRI;
		}

		if (events)
			return_count++;
	}
	*num_events = return_count;
	free(fds);
	return 0;
}

int Sysdeps<Pipe>::operator()(int *fds, int flags) { return -syscall(SYSCALL_PIPE, fds, flags); }

int Sysdeps<Sleep>::operator()(clockid_t clockid, time_t *secs, long *nanos) {
	if (clockid != CLOCK_REALTIME && clockid != CLOCK_TAI && clockid != CLOCK_MONOTONIC)
		return EINVAL;

	struct timespec req = {.tv_sec = *secs, .tv_nsec = *nanos};
	struct timespec rem = {};
	int ret = syscall(SYSCALL_SLEEP, (size_t)&req, (size_t)&rem);

	if (ret < 0)
		return -ret;

	if (secs != nullptr)
		*secs = rem.tv_sec;

	if (nanos != nullptr)
		*nanos = rem.tv_nsec;

	return 0;
}

int Sysdeps<Ptsname>::operator()(int fd, char *buffer, size_t length) {
	int index;
	if (int e = sysdep<Ioctl>(fd, TIOCGPTN, &index, nullptr); e)
		return e;
	if ((size_t)snprintf(buffer, length, "/dev/pts/%d", index) >= length) {
		return ERANGE;
	}
	return 0;
}

int Sysdeps<Tcgetattr>::operator()(int fd, struct termios *attr) {
	int ret;
	return sysdep<Ioctl>(fd, TCGETS, attr, &ret);
}

int Sysdeps<Tcsetattr>::operator()(int fd, int optional_action, const struct termios *attr) {
	int req;
	switch (optional_action) {
		case TCSANOW:
			req = TCSETS;
			break;
		case TCSADRAIN:
			req = TCSETSW;
			break;
		case TCSAFLUSH:
			req = TCSETSF;
			break;
		default:
			return EINVAL;
	}

	int ret;
	return sysdep<Ioctl>(fd, req, (void *)attr, &ret);
}

int Sysdeps<Tcsendbreak>::operator()(int fd, int) {
	// Like Linux, we ignore the duration and always send a break of the default length.
	int ret;
	return sysdep<Ioctl>(fd, TCSBRK, (void *)0, &ret);
}

int Sysdeps<Tcdrain>::operator()(int fd) {
	int ret;
	return sysdep<Ioctl>(fd, TCSBRK, (void *)1, &ret);
}

int Sysdeps<Tcflow>::operator()(int fd, int action) {
	int ret;
	return sysdep<Ioctl>(fd, TCXONC, (void *)(uintptr_t)action, &ret);
}

int Sysdeps<Tcflush>::operator()(int fd, int queue) {
	int ret;
	return sysdep<Ioctl>(fd, TCFLSH, (void *)(uintptr_t)queue, &ret);
}

int Sysdeps<Tcgetwinsize>::operator()(int fd, struct winsize *winsz) {
	int result;
	return sysdep<Ioctl>(fd, TIOCGWINSZ, winsz, &result);
}

int Sysdeps<Tcsetwinsize>::operator()(int fd, const struct winsize *winsz) {
	int result;
	return sysdep<Ioctl>(fd, TIOCSWINSZ, const_cast<struct winsize *>(winsz), &result);
}

int Sysdeps<Access>::operator()(const char *path, int mode) {
	return sysdep<Faccessat>(AT_FDCWD, path, mode, 0);
}

int Sysdeps<Faccessat>::operator()(int dirfd, const char *pathname, int mode, int flags) {
	(void)flags;
	struct stat buf = {0};
	return sysdep<Stat>(fsfd_target::fd_path, dirfd, pathname, mode & AT_SYMLINK_FOLLOW, &buf);
}

int Sysdeps<Fsync>::operator()(int fd) { return -syscall(SYSCALL_FSYNC, fd); }

int Sysdeps<OpenDir>::operator()(const char *path, int *handle) {
	return sysdep<Open>(path, O_RDONLY | O_DIRECTORY, 0600, handle);
}

int
Sysdeps<ReadEntries>::operator()(int handle, void *buffer, size_t max_size, size_t *bytes_read) {
	ssize_t ret = syscall(SYSCALL_READDIR, handle, (size_t)buffer, (size_t)max_size);
	if (ret < 0) {
		return ret;
	}
	*bytes_read = ret;
	return 0;
}

int Sysdeps<Mkdir>::operator()(const char *path, mode_t mode) {
	return sysdep<Mkdirat>(AT_FDCWD, path, mode);
}

int Sysdeps<Mkdirat>::operator()(int dirfd, const char *path, mode_t mode) {
	int fd = -1;
	int ret = sysdep<Openat>(
	    dirfd, path, O_RDONLY | O_CREAT | O_EXCL | O_DIRECTORY | O_CLOEXEC, mode, &fd
	);
	if (ret != 0) {
		return ret;
	}
	sysdep<Close>(fd);
	return 0;
}

int
Sysdeps<Readlink>::operator()(const char *path, void *buffer, size_t max_size, ssize_t *length) {
	return sysdep<Readlinkat>(AT_FDCWD, path, buffer, max_size, length);
}

int Sysdeps<Readlinkat>::operator()(
    int dirfd, const char *path, void *buffer, size_t max_size, ssize_t *length
) {
	ssize_t ret = syscall(SYSCALL_READLINKAT, dirfd, path, buffer, max_size);
	if (ret < 0) {
		return -ret;
	}
	if (length != nullptr) {
		*length = ret;
	}
	return 0;
}

void Sysdeps<Sync>::operator()() { syscall(SYSCALL_SYNC); }

int Sysdeps<Unlinkat>::operator()(int fd, const char *path, int flags) {
	return -syscall(SYSCALL_UNLINKAT, fd, path, flags);
}

int Sysdeps<Sigprocmask>::operator()(
    int how, const sigset_t *__restrict set, sigset_t *__restrict retrieve
) {
	return -syscall(SYSCALL_SIGPROCMASK, how, set, retrieve);
}

extern "C" void __mlibc_restorer();

int Sysdeps<Sigaction>::operator()(
    int sig, const struct sigaction *__restrict act, struct sigaction *__restrict oact
) {
	if (act != nullptr) {
		struct sigaction modified = *act;
		modified.sa_restorer = __mlibc_restorer;
		return -syscall(SYSCALL_SIGACTION, sig, &modified, oact);
	}
	return -syscall(SYSCALL_SIGACTION, sig, nullptr, oact);
}

int Sysdeps<Kill>::operator()(pid_t pid, int signal) { return -syscall(SYSCALL_KILL, pid, signal); }

} // namespace mlibc
