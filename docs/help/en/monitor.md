# System Monitor

System Monitor shows live CPU, memory, ZFS ARC, network, file system, and process activity on Freesbee.

## Views

### Resources
- **CPU** displays overall utilization over the last 60 seconds, kernel/system usage, load averages, and per-core bars.
- **Memory** separates **Active** application memory, **ZFS ARC** cache, **Wired** kernel memory, and **Free** memory, plus swap usage. On FreeBSD, ZFS ARC is subtracted from wired pages so it is never counted twice.
- **Network** tracks live download and upload throughput on the primary active network interface.
- **File Systems** summarizes top mounted datasets and volumes. Click **View all** to open the full list.

### Processes
- Filter processes in real time by name, user, jail name, or PID (`Ctrl+F`).
- Switch between **My Processes** and **All** processes.
- Click column headers (**Process**, **CPU %**, **Memory**, **PID**) to change the sort order.
- On FreeBSD, processes running inside a jail display their jail name and JID in the **Jail** column.
- Select one of your own processes to send **End Process** (`SIGTERM`) or **Force Quit** (`SIGKILL`) after confirmation. System Monitor never elevates privileges and cannot signal processes owned by other users.

### File Systems
- Lists mounted local and network file systems (such as ZFS datasets, UFS partitions, and tmpfs) with capacity bars, used space, and available space.

## Keyboard Shortcuts

| Shortcut | Action |
| --- | --- |
| `Ctrl+1` | Open Resources |
| `Ctrl+2` | Open Processes |
| `Ctrl+3` | Open File Systems |
| `Ctrl+F` | Focus process filter |
| `Ctrl+R` | Refresh immediately |
| `Ctrl+P` | Pause or resume live updates |
| `F1` | Open Help |
| `Ctrl+Q` | Quit |
