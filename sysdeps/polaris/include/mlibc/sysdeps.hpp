#pragma once

#include <mlibc/sysdep-signatures.hpp>

namespace mlibc {

struct PolarisSysdepTags : LibcPanic,
                           LibcLog,
                           Isatty,
                           Write,
                           TpSet,
                           AnonAllocate,
                           AnonFree,
                           Seek,
                           Exit,
                           Ioctl,
                           Close,
                           FutexTid,
                           FutexWake,
                           FutexWait,
                           Read,
                           Open,
                           Openat,
                           VmMap,
                           VmUnmap,
                           VmProtect,
                           ClockGet,
                           Clone,
                           PrepareStack,
                           ThreadExit,
                           Socket,
                           Stat,
                           Dup,
                           Dup2,
                           Fork,
                           Execve,
                           Waitpid {};

template <typename Tag>
using Sysdeps = SysdepOf<PolarisSysdepTags, Tag>;

struct SysdepTraits {
	static constexpr bool usesRtNetlink = false;
};

} // namespace mlibc
