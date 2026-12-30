# Processes

`process_t` starts an external programme with literal arguments and owns its child until it is collected.
Use `process-t.h` for native command execution, worker supervision and application-controlled output collection.
The module supports Linux and introduces no additional runtime library dependency.

## Start, wait and release

```c
#include "process-t.h"

int main(void)
{
    const char *arguments[] = {"/bin/echo", "Hello from MARS", NULL};
    process_t *child = process_new(arguments, NULL);
    process_result_t result;
    bool ok = child && process_wait(child) && process_result(child, &result) &&
              !result.signal_number && !result.exit_code;
    ok = process_free(child) && ok;
    return ok ? 0 : 1;
}
```

Output:

```text
Hello from MARS
```

Arguments are passed directly. Spaces, quotes, wildcards and dollar signs inside an argument remain ordinary
characters. To execute shell syntax, the caller must explicitly choose a shell as the programme and supply its
script as an argument. Bare executable names use the parent's `PATH` for lookup.

`process_new()` borrows the argument vector and the options' directory, environment and stream paths only during
construction. The caller can release those inputs after it returns. A failed constructor returns `NULL` with
`errno` set and leaves no owned child. A successful constructor returns an owned handle: always release it with
`process_free()`, including after an unsuccessful wait.

`process_wait()` returns collection success, independently of the child's exit code. Check `process_result()`
afterwards: `exit_code` contains a normal exit status, while a non-zero `signal_number` identifies termination
by a signal. A non-zero programme exit is a collected result rather than a spawn failure.

## Standard streams and child settings

Zero-initialised `process_options_t` inherits the three standard streams, the environment and the working
directory. Its `input`, `output` and `errors` fields accept these modes:

| Mode | Behaviour |
| --- | --- |
| `PROCESS_IO_INHERIT` | Inherit the corresponding standard stream. |
| `PROCESS_IO_NULL` | Read or write the null device. |
| `PROCESS_IO_FILE` | Open `path` in the child's working directory. Output files are created or truncated. |
| `PROCESS_IO_DESCRIPTOR` | Duplicate an open `descriptor`; ownership remains with the caller. |
| `PROCESS_IO_STDOUT` | Standard error only: share the child's configured standard output. |

New output files use permissions `0600`; existing permissions are retained. A final symbolic link is rejected;
directory components use normal path resolution.
An unsuccessful executable launch can still leave a redirected output file created or truncated. Unrelated
descriptors are closed in the child. The parent's descriptors stay open, including borrowed descriptors numbered
0, 1 or 2. Merging standard error into standard output shares their destination and file offset.

For additional pipes or listening sockets, set `descriptors` to a borrowed array of open source descriptors and
`descriptor_count` to its length. The child receives them as descriptors 3, 4 and upwards in array order, with
close-on-exec cleared. Sources may repeat or overlap the standard streams. The parent retains ownership of every
source; the array and sources need remain valid only until `process_new()` returns. An invalid source prevents
launching. All other descriptors are closed in the child.

Set `directory` to choose a child working directory. A non-NULL `environment` supplies the complete,
NULL-terminated child environment; an empty vector supplies no variables. These settings do not change the
parent. Replacing the child environment does not change which parent `PATH` resolves a bare executable name.

Applications own captured data and its limits. A pipe must be drained while its writer runs; waiting for a
programme before draining a full pipe can deadlock. Use `process_poll()` and `process_interval()` to interleave
bounded reads with supervision. File capture can instead be observed while the programme runs. Stream data
is not decoded, normalised or copied by the process module.

## Deadlines, cancellation and cleanup

`timeout_ms` gives a monotonic deadline from construction; zero leaves it unlimited. A supplied `computation`
is retained until the handle is freed. If omitted, the current `computation_run()` control is inherited when
one exists. Its deadline and stop conditions also apply. Process supervision never marks that control completed
or failed. See [Computation controls](computation.md).

`process_cancel()` requests a sticky stop for one handle and may be called from another thread while the
handle's lifetime is protected. It does not cancel a shared computation. An optional `cancelled` callback can
observe application state or a signal-safe flag. It runs in ordinary calling code; return promptly and keep its
borrowed context alive until the handle is released. No process API is a signal-handler operation.

Waits check cancellation and deadlines. Caller-managed collectors must call `process_interval()` between
bounded reads and explicitly stop/release the child on failure. A failed interval does not itself signal or reap
the programme. `process_poll()` only observes whether the direct child has exited; it does not check stop controls.
Output collection can therefore continue after direct-child exit while retaining safe ownership of its group.

`process_stop()` stops the child and its owned process group, then collects the direct child. A non-zero grace
period first sends `SIGTERM` to the leader; the final hard stop still applies to remaining group members.
`stop_grace_ms` selects that allowance when a wait is cancelled or times out. Other wait failures stop immediately.

The default `PROCESS_CLEANUP_ALWAYS` policy also stops remaining group members on normal completion, before
collecting the leader. `PROCESS_CLEANUP_ON_FAILURE` permits those members to continue after a successful wait;
applications choosing it must arrange their remaining lifetimes. `process_free()` hard-stops an uncollected child.
If release fails, it returns false and retains the handle for a retry.

Descendants that leave the owned group are outside this cleanup guarantee. This module does not provide a
security sandbox or memory/CPU limits. File operations and spawning cannot be interrupted by the local deadline.
Do not reap a handle's child elsewhere or configure `SIGCHLD` with `SIG_IGN` or `SA_NOCLDWAIT` while it lives.
Constructors reject those signal dispositions. An inherited handle after `fork()` cannot operate on its parent's
child; releasing the inherited copy discards only that copy.

## API reference

| Function | Purpose |
| --- | --- |
| `process_new()` | Launch a programme and acquire its child handle. |
| `process_poll()` | Observe direct-child exit without collecting it. |
| `process_interval()` | Check stopping conditions and obtain a bounded polling interval. |
| `process_wait()` | Wait, apply the cleanup policy and collect direct-child status. |
| `process_stop()` | Terminate the child/group with an optional grace period and collect status. |
| `process_cancel()` | Request cancellation without signalling directly. |
| `process_result()` | Copy a collected exit code and terminating signal. |
| `process_elapsed_seconds()` | Read monotonic elapsed time. |
| `process_diagnostic()` | Obtain an independently owned diagnostic, released with `diagnostic_free()`. |
| `process_free()` | Release the handle after ensuring child cleanup. |

`process_diagnostic()` distinguishes infrastructure errors (`process`), non-zero exits (`process.exit`) and
signals (`process.signal`). It includes no command arguments, environment or captured output. A successful
process needs no diagnostic; an unfinished process without a recorded error returns `NULL` with `EBUSY`.

Serialise lifecycle operations on each handle. Protect its lifetime during concurrent `process_cancel()` calls.
Independent handles can be used concurrently; the module does not change global signal dispositions.
