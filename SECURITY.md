# Security Policy

## Reporting a Vulnerability

Please report security issues privately by emailing **security@freesbee.dev** instead of opening a public issue.

Include a brief description of the problem, steps to reproduce it, and the version of `freesbee-monitor` you tested.

## Security Model

`freesbee-monitor` is a read-mostly desktop utility with a deliberately narrow privilege surface:

- **No privilege escalation:** `freesbee-monitor` runs strictly as the current desktop user and never invokes `sudo`, `doas`, `su`, or setuid helpers.
- **Process signaling boundary:** `End Process` (`SIGTERM`) and `Force Quit` (`SIGKILL`) always require an explicit confirmation dialog. Before calling `kill(2)`, the sampler rejects PIDs `<= 1` and its own PID, and re-verifies directly against the kernel (`CTL_KERN / KERN_PROC / KERN_PROC_PID` on FreeBSD, `/proc/<pid>/status` on Linux) that the target process's UID matches `geteuid()`.
- **Untrusted system strings & bounded reads:** Process names, user names, jail names, mount points, and host metadata are sanitized (control characters and bidirectional overrides stripped) and rendered exclusively with `Text.PlainText` in QML to prevent markup injection. Kernel `sysctl` / `getfsstat` buffers and `/proc` file reads are explicitly size-bounded.
- **External links:** External URL opening (such as the GitHub link in the About dialog) is restricted to valid `https://` URLs with a non-empty host and no embedded credentials.
- **No network access:** `freesbee-monitor` never opens outbound sockets or listens on any port.
