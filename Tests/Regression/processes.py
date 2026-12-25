"""Scope timeout cleanup to the current test and its descendants."""
import ctypes
import os
import signal
import subprocess


class WindowsJob:
    """Assign the waiting Bash process before it can launch any children."""

    def __init__(self, pid):
        from ctypes import wintypes as win

        self.api = ctypes.WinDLL("kernel32", use_last_error=True)
        for name, result, args in (
            ("CreateJobObjectW", win.HANDLE, [win.LPVOID, win.LPCWSTR]),
            ("OpenProcess", win.HANDLE, [win.DWORD, win.BOOL, win.DWORD]),
            ("AssignProcessToJobObject", win.BOOL, [win.HANDLE, win.HANDLE]),
            ("TerminateJobObject", win.BOOL, [win.HANDLE, win.UINT]),
            ("CloseHandle", win.BOOL, [win.HANDLE]),
        ):
            func = getattr(self.api, name)
            func.restype = result
            func.argtypes = args
        self.handle = self.api.CreateJobObjectW(None, None)
        if not self.handle:
            raise ctypes.WinError(ctypes.get_last_error())
        child = self.api.OpenProcess(0x0101, False, pid)  # SET_QUOTA | TERMINATE
        try:
            if not child or not self.api.AssignProcessToJobObject(self.handle, child):
                error = ctypes.get_last_error()
                self.api.CloseHandle(self.handle)
                raise ctypes.WinError(error)
        finally:
            if child:
                self.api.CloseHandle(child)

    def close(self):
        try:
            if not self.api.TerminateJobObject(self.handle, 124):
                raise ctypes.WinError(ctypes.get_last_error())
        finally:
            self.api.CloseHandle(self.handle)


def execute(command, env, log, limit):
    # The gate also prevents an uncontained launch if job assignment fails.
    gate = [env["RTS_BASH"], "-c", 'read -r ready || exit 2; exec "$@"', "stage"]
    with subprocess.Popen(gate + command, env=env, stdin=subprocess.PIPE,
                          stdout=log, stderr=subprocess.STDOUT,
                          start_new_session=os.name != "nt") as child:
        job = None
        try:
            if os.name == "nt":
                job = WindowsJob(child.pid)
            child.communicate(b"go\n", timeout=limit)
            return child.returncode
        finally:
            if job:
                job.close()
            elif os.name == "nt":
                if child.poll() is None:
                    child.kill()
            else:
                try:
                    os.killpg(child.pid, signal.SIGKILL)
                except ProcessLookupError:
                    pass
