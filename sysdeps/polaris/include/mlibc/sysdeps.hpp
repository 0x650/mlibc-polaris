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
                           Waitpid,
                           GetGid,
                           GetEgid,
                           GetUid,
                           GetEuid,
                           GetPid,
                           GetTid,
                           GetPpid,
                           Sigprocmask,
                           Sigaction,
                           GetPgid,
                           GetSid,
                           SetPgid,
                           Uname,
                           GetHostname,
                           Fcntl,
                           GetCwd,
                           Chdir,
                           Ppoll,
                           Poll,
                           Pselect,
                           Pipe,
                           Sleep,
                           Ptsname,
                           Tcsendbreak,
                           Tcdrain,
                           Tcflow,
                           Tcflush,
                           Tcgetwinsize,
                           Tcsetwinsize,
                           Tcgetattr,
                           Tcsetattr,
                           Faccessat,
                           Access,
                           Fsync,
                           OpenDir,
                           ReadEntries,
                           GetResuid {};

template <typename Tag>
using Sysdeps = SysdepOf<PolarisSysdepTags, Tag>;

struct SysdepTraits {
	static constexpr bool usesRtNetlink = false;
};

} // namespace mlibc
