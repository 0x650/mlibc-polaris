#include <bits/syscall.h>
#include <cstdint>
#include <errno.h>
#include <mlibc/all-sysdeps.hpp>
#include <mlibc/page_size.hpp>
#include <mlibc/tcb.hpp>
#include <sys/mman.h>
#include <sys/resource.h>
#include <sys/types.h>

extern "C" uintptr_t *__dlapi_entrystack();

extern "C" void __mlibc_enter_thread(void *entry, void *user_arg, void *tp) {
	if (mlibc::sysdep<TpSet>(tp))
		__ensure(!"failed to set tp for new thread");

	auto tcb = mlibc::tp_to_tcb(tp);

	while (__atomic_load_n(&tcb->tid, __ATOMIC_RELAXED) == 0)
		mlibc::sysdep<FutexWait>(&tcb->tid, 0, nullptr);

	// Enable cancellation once the TCB is up
	__atomic_fetch_or(&tcb->cancelBits, tcbCancelEnableBit, __ATOMIC_RELAXED);

	tcb->invokeThreadFunc(entry, user_arg);
	mlibc::thread_exit(tcb->returnValue);
}

// Defined in <arch>/thread.S
extern "C" void __mlibc_start_thread();

#define DEFAULT_STACK 0x200000

namespace mlibc {

int Sysdeps<Clone>::operator()(void *tcb, pid_t *pid_out, void *stack) {
	(void)tcb;
	int ret = syscall(SYSCALL_THREAD_NEW, (uintptr_t)__mlibc_start_thread, (uintptr_t)stack);
	if (ret < 0) {
		return -ret;
	}
	*pid_out = ret;
	return 0;
}

[[noreturn]] void Sysdeps<ThreadExit>::operator()() {
	syscall(SYSCALL_THREAD_EXIT);
	__builtin_unreachable();
}

int Sysdeps<PrepareStack>::operator()(
    void **stack,
    void *entry,
    void *arg,
    void *tp,
    size_t *stack_size,
    size_t *guard_size,
    void **stack_base
) {
	*guard_size = mlibc::page_size;

	*stack_size = *stack_size ? *stack_size : DEFAULT_STACK;

	if (!*stack) {
		*stack_base = mmap(
		    NULL,
		    *stack_size + mlibc::page_size,
		    PROT_READ | PROT_WRITE,
		    MAP_ANONYMOUS | MAP_PRIVATE,
		    -1,
		    0
		);
		if (*stack_base == MAP_FAILED) {
			return errno;
		}
		munmap((char *)*stack_base + *stack_size, mlibc::page_size);
	} else {
		*stack_base = *stack;
	}

	*stack = (void *)((char *)*stack_base + *stack_size);

	void **stack_it = (void **)*stack;

	*--stack_it = tp;    // a2
	*--stack_it = arg;   // a1
	*--stack_it = entry; // a0

	*stack = (void *)stack_it;

	return 0;
}

} // namespace mlibc
