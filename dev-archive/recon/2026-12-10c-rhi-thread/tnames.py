"""tnames.py <thread id> [...] : the names Windows holds for these threads (GetThreadDescription). Reads only."""
import ctypes, ctypes.wintypes as wt, sys
k = ctypes.WinDLL("kernel32", use_last_error=True)
k.OpenThread.restype = wt.HANDLE
k.GetThreadDescription.argtypes = [wt.HANDLE, ctypes.POINTER(wt.LPWSTR)]
for a in sys.argv[1:]:
    h = k.OpenThread(0x1000, False, int(a))  # THREAD_QUERY_LIMITED_INFORMATION
    s = wt.LPWSTR()
    k.GetThreadDescription(h, ctypes.byref(s))
    print(a, s.value)
    k.CloseHandle(h)
