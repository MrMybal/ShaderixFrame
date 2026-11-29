"""Run a release acceptance command on an invisible Windows desktop.

Never switches the user's input desktop. A job owns all test descendants and
closes them on exit, including detached updater/worker processes.
"""
import argparse
import ctypes as c
from ctypes import wintypes as w
import msvcrt
import os
from pathlib import Path
import subprocess
import time
import uuid


class Startup(c.Structure):
    _fields_ = [('cb', w.DWORD), ('reserved', w.LPWSTR), ('desktop', w.LPWSTR),
        ('title', w.LPWSTR), *[(name, w.DWORD) for name in
        ('x', 'y', 'width', 'height', 'xchars', 'ychars', 'fill', 'flags')],
        ('show', w.WORD), ('reserved_size', w.WORD), ('reserved_data', c.c_void_p),
        ('stdin', w.HANDLE), ('stdout', w.HANDLE), ('stderr', w.HANDLE)]


class Process(c.Structure):
    _fields_ = [('process', w.HANDLE), ('thread', w.HANDLE), ('pid', w.DWORD), ('tid', w.DWORD)]


class Limits(c.Structure):
    _fields_ = [('process_time', c.c_longlong), ('job_time', c.c_longlong),
        ('flags', w.DWORD), ('minimum', c.c_size_t), ('maximum', c.c_size_t),
        ('active', w.DWORD), ('affinity', c.c_size_t), ('priority', w.DWORD), ('scheduling', w.DWORD)]


class ExtendedLimits(c.Structure):
    _fields_ = [('basic', Limits), ('io', c.c_ulonglong * 6),
        ('process_memory', c.c_size_t), ('job_memory', c.c_size_t),
        ('peak_process', c.c_size_t), ('peak_job', c.c_size_t)]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--log', type=Path, required=True)
    parser.add_argument('--timeout', type=int, default=1800)
    parser.add_argument('command', nargs=argparse.REMAINDER)
    args = parser.parse_args()
    assert os.name == 'nt' and 1 <= args.timeout <= 7200
    command = args.command[1:] if args.command[:1] == ['--'] else args.command
    assert command
    root = Path(__file__).resolve().parents[1]
    log = args.log.resolve()
    assert log.is_relative_to(root / 'build'), 'Acceptance logs stay in the private build tree'
    log.parent.mkdir(parents=True, exist_ok=True)
    kernel, user = c.WinDLL('kernel32', use_last_error=True), c.WinDLL('user32', use_last_error=True)
    user.CreateDesktopW.argtypes = [w.LPCWSTR, c.c_void_p, c.c_void_p, w.DWORD, w.DWORD, c.c_void_p]
    user.CreateDesktopW.restype = w.HANDLE
    user.CloseDesktop.argtypes = [w.HANDLE]
    user.GetProcessWindowStation.restype = w.HANDLE
    user.GetUserObjectInformationW.argtypes = [w.HANDLE, c.c_int, c.c_void_p, w.DWORD, c.POINTER(w.DWORD)]
    kernel.CreateJobObjectW.argtypes = [c.c_void_p, w.LPCWSTR]
    kernel.CreateJobObjectW.restype = w.HANDLE
    kernel.SetInformationJobObject.argtypes = [w.HANDLE, c.c_int, c.c_void_p, w.DWORD]
    kernel.AssignProcessToJobObject.argtypes = [w.HANDLE, w.HANDLE]
    kernel.CreateProcessW.argtypes = [w.LPCWSTR, w.LPWSTR, c.c_void_p, c.c_void_p,
        w.BOOL, w.DWORD, c.c_void_p, w.LPCWSTR, c.POINTER(Startup), c.POINTER(Process)]
    kernel.WaitForSingleObject.argtypes = [w.HANDLE, w.DWORD]
    kernel.GetExitCodeProcess.argtypes = [w.HANDLE, c.POINTER(w.DWORD)]
    kernel.ResumeThread.argtypes = [w.HANDLE]
    kernel.CloseHandle.argtypes = [w.HANDLE]
    kernel.TerminateProcess.argtypes = [w.HANDLE, w.UINT]
    station, needed = c.create_unicode_buffer(512), w.DWORD()
    assert user.GetUserObjectInformationW(user.GetProcessWindowStation(), 2, station, c.sizeof(station), c.byref(needed))
    name = 'ShaderixFrameAcceptance-' + uuid.uuid4().hex
    desktop = user.CreateDesktopW(name, None, None, 0, 0x00c7, None)
    if not desktop:
        raise c.WinError(c.get_last_error())
    job, process = None, Process()
    try:
        job = kernel.CreateJobObjectW(None, None)
        if not job:
            raise c.WinError(c.get_last_error())
        limits = ExtendedLimits()
        limits.basic.flags = 0x2000  # JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE; no breakaway.
        if not kernel.SetInformationJobObject(job, 9, c.byref(limits), c.sizeof(limits)):
            raise c.WinError(c.get_last_error())
        with log.open('wb') as output, open(os.devnull, 'rb') as input_file:
            si = Startup()
            si.cb, si.desktop, si.flags = c.sizeof(si), station.value + '\\' + name, 0x100
            si.stdin = msvcrt.get_osfhandle(input_file.fileno())
            si.stdout = si.stderr = msvcrt.get_osfhandle(output.fileno())
            os.set_handle_inheritable(si.stdin, True)
            os.set_handle_inheritable(si.stdout, True)
            line = c.create_unicode_buffer(subprocess.list2cmdline(command))
            if not kernel.CreateProcessW(None, line, None, None, True, 0x08000004,
                                         None, str(root), c.byref(si), c.byref(process)):
                raise c.WinError(c.get_last_error())
            if not kernel.AssignProcessToJobObject(job, process.process):
                kernel.TerminateProcess(process.process, 1)
                raise c.WinError(c.get_last_error())
            kernel.ResumeThread(process.thread)
            kernel.CloseHandle(process.thread)
            process.thread = None
            if kernel.WaitForSingleObject(process.process, args.timeout * 1000) != 0:
                kernel.TerminateProcess(process.process, 124)
                raise TimeoutError('Isolated desktop acceptance exceeded its deadline')
            result = w.DWORD()
            if not kernel.GetExitCodeProcess(process.process, c.byref(result)):
                raise c.WinError(c.get_last_error())
        print('Isolated desktop command exit:', result.value, '; log:', log.name, flush=True)
        return result.value
    finally:
        if process.thread:
            kernel.CloseHandle(process.thread)
        if process.process:
            kernel.CloseHandle(process.process)
        if job:
            kernel.CloseHandle(job)
        user.CloseDesktop(desktop)


if __name__ == '__main__':
    raise SystemExit(main())
