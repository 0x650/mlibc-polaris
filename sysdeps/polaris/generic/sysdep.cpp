#include <abi-bits/fcntl.h>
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

namespace mlibc {

void Sysdeps<LibcLog>::operator()(const char *message) {
	syscall(SYSCALL_DEBUG, (uintptr_t)message);
}

[[noreturn]] void Sysdeps<LibcPanic>::operator()() {
	sysdep<LibcLog>("mlibc panic!\r\n");
	syscall(SYSCALL_EXIT, 1);
	__builtin_unreachable();
}

[[notreturn]] void Sysdeps<Exit>::operator()(int status) {
	syscall(SYSCALL_EXIT, status);
	__builtin_unreachable();
}

int Sysdeps<TpSet>::operator()(void *pointer) {
#if defined(__x86_64__)
	return -syscall(SYSCALL_THREAD_POINTER_SET, (uintptr_t)pointer);
#elif defined(__aarch64__)
	asm volatile("msr tpidr_el0, %0" ::"r"(pointer));
	return 0;
#elif defined(__riscv)
	asm volatile("mv tp, %0" ::"r"(pointer));
	return 0;
#else
#error "Unsupported architecture!"
#endif
}

int Sysdeps<FutexTid>::operator()() { return syscall(SYSCALL_GETTID); }

int Sysdeps<FutexWait>::operator()(int *pointer, int expected, const struct timespec *time) {
	return -syscall(SYSCALL_FUTEX_WAIT, (uintptr_t)pointer, expected, (uintptr_t)time);
}

int Sysdeps<FutexWake>::operator()(int *pointer, bool all) {
	(void)all;
	return -syscall(SYSCALL_FUTEX_WAKE, (uintptr_t)pointer);
}

int Sysdeps<AnonAllocate>::operator()(size_t size, void **pointer) {
	void *ret = (void *)syscall(
	    SYSCALL_MMAP, NULL, size, PROT_READ | PROT_WRITE, MAP_ANON | MAP_PRIVATE, -1, 0
	);

	if ((intptr_t)ret < 0) {
		*pointer = NULL;
		return -((intptr_t)ret);
	}

	*pointer = ret;
	return 0;
}

int Sysdeps<AnonFree>::operator()(void *pointer, size_t size) {
	return -syscall(SYSCALL_MUNMAP, (uintptr_t)pointer, size);
}

int Sysdeps<Openat>::operator()(int dirfd, const char *path, int flags, mode_t mode, int *fd) {
	int ret = syscall(SYSCALL_OPENAT, dirfd, (uintptr_t)path, flags, mode);

	if (ret < 0) {
		return -ret;
	}

	*fd = ret;
	return 0;
}

int Sysdeps<Open>::operator()(const char *pathname, int flags, mode_t mode, int *fd) {
	return sysdep<Openat>(AT_FDCWD, pathname, flags, mode, fd);
}

int Sysdeps<Read>::operator()(int fd, void *buf, size_t count, ssize_t *bytes_read) {
	ssize_t ret = syscall(SYSCALL_READ, fd, (uintptr_t)buf, count);
	if (ret < 0) {
		return -ret;
	}

	*bytes_read = ret;
	return 0;
}

int Sysdeps<Write>::operator()(int fd, const void *buf, size_t count, ssize_t *bytes_written) {
	ssize_t ret = syscall(SYSCALL_WRITE, fd, (uintptr_t)buf, count);
	if (ret < 0) {
		return -ret;
	}

	*bytes_written = ret;
	return 0;
}

int Sysdeps<Seek>::operator()(int fd, off_t offset, int whence, off_t *new_offset) {
	ssize_t ret = syscall(SYSCALL_SEEK, fd, offset, whence);
	if (ret < 0) {
		return -ret;
	}

	*new_offset = ret;
	return 0;
}

int Sysdeps<Close>::operator()(int fd) { return -syscall(SYSCALL_CLOSE, fd); }

int Sysdeps<VmMap>::operator()(
    void *hint, size_t size, int prot, int flags, int fd, off_t offset, void **window
) {
	void *ret = reinterpret_cast<void *>(
	    syscall(SYSCALL_MMAP, (uintptr_t)hint, size, prot, flags, fd, offset)
	);

	if ((intptr_t)ret < 0) {
		*window = NULL;
		return -((intptr_t)ret);
	}

	*window = ret;
	return 0;
}

int Sysdeps<VmUnmap>::operator()(void *pointer, size_t size) {
	return -syscall(SYSCALL_MUNMAP, (uintptr_t)pointer, size);
}

int Sysdeps<VmProtect>::operator()(void *pointer, size_t size, int prot) {
	return -syscall(SYSCALL_MPROTECT, (uintptr_t)pointer, size, prot);
}

int Sysdeps<ClockGet>::operator()(int clock, time_t *secs, long *nanos) {
	struct timespec ts = {0};
	int ret = syscall(SYSCALL_GET_TIME, clock, &ts);
	if (ret < 0) {
		return -ret;
	}

	*secs = ts.tv_sec;
	*nanos = ts.tv_nsec;

	return 0;
}

int Sysdeps<Stat>::operator()(
    fsfd_target fsfdt, int fd, const char *path, int flags, struct stat *statbuf
) {
	switch (fsfdt) {
		case fsfd_target::path:
			return -syscall(SYSCALL_STATAT, AT_FDCWD, path, flags, statbuf);
		case fsfd_target::fd:
			return -syscall(SYSCALL_STATAT, fd, "", flags | 0x1000, statbuf);
		case fsfd_target::fd_path:
			return -syscall(SYSCALL_STATAT, fd, path, flags, statbuf);
		default:
			mlibc::infoLogger() << "mlibc: stat: Unknown fsfd_target: " << (int)fsfdt
			                    << frg::endlog;
			return ENOSYS;
	}
}

} // namespace mlibc
