/**
 * @file checks_process.h
 * @brief Shell-free subprocesses and compiler argument parsing for check tools.
 *
 * Argument strings follow POSIX shlex quoting without expansion or execution.
 * Children receive owned capture files, optional working directories and a
 * monotonic deadline. Captured text belongs to the caller. This Linux tools API
 * is synchronous and intended for sequential repository checks. Owned process
 * groups are terminated on completion and failure, preventing retained background
 * writers from outliving a README programme or compiler invocation.
 * Detailed test execution can merge both descriptors into one capture for ordered live output.
 */
#ifndef MARS_CHECKS_PROCESS_H
#define MARS_CHECKS_PROCESS_H

#include "checks_support.h"

/**
 * @brief Install cooperative SIGINT and SIGTERM handlers for one sequential command.
 * @return True on success; false with errno set on installation failure or an already active scope.
 * @details Call outside subprocess execution and pair with checks_process_interrupt_end.
 * Handlers only record the first signal; ordinary cleanup performs process termination.
 */
bool checks_process_interrupt_begin(void);

/**
 * @brief Restore the signal dispositions saved by checks_process_interrupt_begin.
 * @return No value; an inactive scope is ignored. The recorded signal is cleared.
 */
void checks_process_interrupt_end(void);

/**
 * @brief Read the interruption recorded by the active command scope.
 * @return SIGINT or SIGTERM when interrupted, otherwise zero.
 */
int checks_process_interrupt_signal(void);

/**
 * @brief Append POSIX-shlex words to an owned collection; false means malformed quoting.
 * @param text Borrowed UTF-8 input string.
 * @param words Borrowed collection receiving owned argument strings.
 * @return True when the condition or operation described above succeeds; false otherwise.
 */
bool checks_shell_words(const string_t *text, checks_strings_t *words);

/**
 * @brief Run argv without a shell; timeout zero means unlimited and signals produce negative status values.
 * @param arguments Borrowed argument collection; each element is one literal argument.
 * @param cwd Borrowed child working directory, or NULL to inherit the current directory.
 * @param timeout Execution deadline in seconds; zero disables the deadline.
 * @param output Required destination for owned standard output; release with string_free.
 * @param errors Required destination for owned standard error; release with string_free.
 * @param status Required destination for the child exit code, or negative terminating signal.
 * @return True after collection and reaping, including non-zero child exit codes;
 * false on infrastructure failure, with errno set (ETIMEDOUT for expiry or ECANCELED for interruption).
 * @details Sends SIGKILL to the owned process group on normal completion, timeout
 * and wait errors, then reaps the direct child before collecting output. The
 * child's ordinary exit status is retained when it has already exited. Descendants
 * which leave the group cannot be terminated by this interface. Callers must not
 * reap these children elsewhere or ignore SIGCHLD. Adopted descendants, if the
 * caller is a subreaper, remain the caller's responsibility to reap.
 */
bool checks_process_run(const checks_strings_t *arguments, const string_t *cwd, double timeout, string_t **output,
                        string_t **errors, int *status);

/**
 * @brief Observe a running child's captured standard output without changing its execution or deadline.
 * @param[in] output_path Borrowed temporary capture pathname; valid only during the callback.
 * @param[in] elapsed Monotonic elapsed seconds since spawning the child.
 * @param[in,out] context Caller-owned state retained until the observed run returns.
 * @return No value. The callback must return promptly, must not reap the child and must not modify its output file.
 * @note Called synchronously by the owning runner, including once after the child stops. No thread is created.
 */
typedef void (*checks_process_observer_t)(const string_t *output_path, double elapsed, void *context);

/**
 * @brief Run a programme with periodic observation of its output while retaining normal cleanup guarantees.
 * @param[in] arguments Borrowed non-empty argument vector; strings are not retained after return.
 * @param[in] cwd Borrowed child working directory, or NULL to inherit it.
 * @param[in] timeout Monotonic execution deadline in seconds; zero disables it.
 * @param[out] output Owned captured standard output; release with string_free, including partial output on failure.
 * @param[out] errors Owned captured standard error; release with string_free, including partial output on failure.
 * @param[out] status Child exit code, negative terminating signal, or -1 when no status is available.
 * @param[in] observer Optional callback, invoked at most four times per second and after completion.
 * @param[in,out] context Borrowed observer state; its lifetime must cover this synchronous call.
 * @return True after collection and reaping, including a non-zero child exit; false with errno set on infrastructure
 * failure, interruption or timeout. Argument, ownership and process-group rules match checks_process_run.
 */
bool checks_process_run_observed(const checks_strings_t *arguments, const string_t *cwd, double timeout,
                                string_t **output, string_t **errors, int *status,
                                checks_process_observer_t observer, void *context);

/**
 * @brief Run a programme with standard output and error sharing one observed capture file.
 * @param[in] arguments Borrowed non-empty argument vector; strings are not retained after return.
 * @param[in] cwd Borrowed child working directory, or NULL to inherit it.
 * @param[in] timeout Monotonic execution deadline in seconds; zero disables it.
 * @param[out] output Owned combined standard streams; release with string_free, including partial output on failure.
 * @param[out] errors Owned empty string after collection; release with string_free. NULL when collection cannot start.
 * @param[out] status Child exit code, negative terminating signal, or -1 when unavailable.
 * @param[in] observer Optional synchronous callback receiving the combined capture, also called after completion.
 * @param[in,out] context Borrowed observer state whose lifetime must cover this synchronous call.
 * @return True after collection and reaping, including non-zero child exits; false on infrastructure failure,
 * interruption or timeout, with errno set. The process-group cleanup rules of checks_process_run_observed() apply.
 * @note Both descriptors share their file offset. The observer must return promptly and must not modify the capture
 * or reap the child. No observer thread is created and no caller-owned arguments or context are retained.
 */
bool checks_process_run_merged_observed(const checks_strings_t *arguments, const string_t *cwd, double timeout,
                                       string_t **output, string_t **errors, int *status,
                                       checks_process_observer_t observer, void *context);

/**
 * @brief Run one test executable with compact progress or detailed live output and a coloured final summary.
 * @param[in] root Borrowed working directory used for execution and relative log paths.
 * @param[in] argc Number of arguments; at least the executable is required.
 * @param[in] argv Borrowed executable followed by literal test arguments, forwarded without a shell. Optional
 * leading --resume reuses a successful suite for the identical build, input contents and selection; failed or
 * interrupted suites run again from their setup. Reuse creates no test report or timing sample. An optional
 * --detailed after --resume (or before the executable alone) streams both descriptors without progress bars and
 * forces fresh execution, invalidating the old success before running and refreshing it only after success. Optional
 * leading --suite-progress INDEX TOTAL reports the overall suite count; these three arguments are not forwarded.
 * INDEX and TOTAL are positive decimal integers with INDEX no greater than TOTAL. Optional --summary-width WIDTH
 * follows that prefix (or precedes the executable alone) and pads executable labels to WIDTH columns, from 1 to
 * 4096, without truncation; these two arguments are not forwarded. Suite indices align to TOTAL's digit count.
 * @return Zero on success; a non-zero child status or 1 on execution/logging failure; 2 on invalid arguments.
 * @note Execution remains sequential. Failure output is retained beside the executable as a .log file;
 * successful runs remove a previous log. The caller retains all arguments for this call's duration. Terminal
 * output in compact mode uses separate suite and module progress bars plus the current case, with bold result colours.
 * Native PLAN/PROGRESS records provide enabled-case totals, excluding disabled cases and group wrappers.
 * Missing/new configuration uses discovery activity; legacy executables without plans remain supported.
 * No test database or installed resource is created by this observer.
 */
int checks_test_suite(const string_t *root, int argc, char **argv);

/**
 * @brief Read sorted NUL-separated Git index paths; return NULL on a Git inspection failure.
 * @param root Borrowed repository root path.
 * @param staged Whether to inspect only staged added, copied, modified and renamed paths.
 * @return Owned result; release with the corresponding free function. NULL denotes an inspection error where
 * documented.
 */
checks_strings_t *checks_git_paths(const string_t *root, bool staged);

#endif
