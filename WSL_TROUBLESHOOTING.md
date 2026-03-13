# WSL2 `accept4 failed 110` Troubleshooting Guide

## Error

When launching Cursor (or VS Code) from a WSL2 terminal:

```
$ cursor .
<3>WSL (4914 - ) ERROR: UtilAcceptVsock:271: accept4 failed 110
```

## Cause

This is a known WSL2 infrastructure issue (not a problem with this repository).
Error code 110 (`ETIMEDOUT`) means the virtual socket (`vsock`) connection between the
WSL2 VM and the Windows host timed out during the interop handshake. WSL2 uses vsock
to communicate with the Windows side when launching Windows applications from within
the Linux environment.

Common triggers:

- Heavy resource usage (Docker containers, large builds running inside WSL2)
- Restrictive memory limits in `.wslconfig`
- Long environment variables in shell config (`~/.bashrc`, `~/.zshrc`)
- Running interop commands over SSH into WSL2

Upstream tracking issues:

- [microsoft/WSL#13864](https://github.com/microsoft/WSL/issues/13864)
- [microsoft/WSL#13740](https://github.com/microsoft/WSL/issues/13740)
- [microsoft/WSL#8677](https://github.com/microsoft/WSL/issues/8677)

## Workarounds

Try these in order, starting with the quickest fixes:

### 1. Restart WSL (most reliable quick fix)

Open **PowerShell** or **Windows Terminal** (on the Windows side) and run:

```powershell
wsl --shutdown
```

Then reopen your WSL terminal and try `cursor .` again.

### 2. Update WSL

From **PowerShell** (as Administrator):

```powershell
wsl --update
```

Then restart WSL:

```powershell
wsl --shutdown
```

### 3. Check `.wslconfig` memory limits

If you have a `C:\Users\<username>\.wslconfig` file with restrictive memory settings,
increase or remove the limit:

```ini
[wsl2]
memory=8GB
```

Restart WSL after making changes.

### 4. Reduce environment variable size

Very long `PATH` or other environment variables in `~/.bashrc` or `~/.zshrc` can
break the WSL interop layer. Audit and shorten them if possible:

```bash
# Check total environment size
env | wc -c
```

If the total is very large (> 32KB), consider trimming unnecessary entries.

### 5. Launch Cursor from Windows side instead

Instead of running `cursor .` from inside WSL, open Cursor on Windows and use the
**Remote - WSL** extension to connect to your WSL distribution. This avoids the
vsock interop path entirely.

### 6. Retry with interop disabled/re-enabled

As a last resort, temporarily toggle WSL interop:

```bash
# In WSL, create/edit /etc/wsl.conf
sudo tee /etc/wsl.conf <<EOF
[interop]
enabled=true
appendWindowsPath=false
EOF
```

Then restart WSL (`wsl --shutdown` from PowerShell) and try again. Setting
`appendWindowsPath=false` reduces the `PATH` variable size significantly, which
can help resolve the timeout.
