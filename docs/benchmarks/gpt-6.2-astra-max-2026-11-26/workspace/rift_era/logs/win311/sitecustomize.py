"""Backport nonblocking anonymous pipes for the Windows Python 3.11 test host.

Only the local judge inherits this module. Strategy workers run with -S.
"""
import os

if os.name == "nt" and not hasattr(os, "set_blocking"):
    import ctypes
    import errno
    import msvcrt
    from ctypes import wintypes

    _kernel = ctypes.WinDLL("kernel32", use_last_error=True)
    _fds = set()
    _read, _write, _close = os.read, os.write, os.close

    def set_blocking(fd, blocking):
        mode = wintypes.DWORD(0 if blocking else 1)
        handle = wintypes.HANDLE(msvcrt.get_osfhandle(fd))
        if not _kernel.SetNamedPipeHandleState(handle, ctypes.byref(mode), None, None):
            raise ctypes.WinError(ctypes.get_last_error())
        if blocking:
            _fds.discard(fd)
        else:
            _fds.add(fd)

    def read(fd, size):
        if fd not in _fds:
            return _read(fd, size)
        handle = wintypes.HANDLE(msvcrt.get_osfhandle(fd))
        available = wintypes.DWORD()
        if not _kernel.PeekNamedPipe(handle, None, 0, None, ctypes.byref(available), None):
            error = ctypes.get_last_error()
            if error in (109, 232, 233):
                return b""
            raise ctypes.WinError(error)
        if not available.value:
            raise BlockingIOError(errno.EAGAIN, "pipe has no data")
        return _read(fd, min(size, available.value))

    def write(fd, data):
        if fd not in _fds:
            return _write(fd, data)
        # An anonymous pipe in byte mode accepts a bufferful or a partial write.
        # The 3.11 CRT reports ERROR_NO_DATA as EINVAL on a full pipe.
        try:
            count = _write(fd, data[:4096])
        except OSError as exc:
            if exc.errno not in (errno.EINVAL, errno.EAGAIN, errno.ENOSPC):
                raise
            count = 0
        if count == 0 and len(data):
            raise BlockingIOError(errno.EAGAIN, "pipe has no space")
        return count

    os.set_blocking = set_blocking
    os.read = read
    os.write = write
