import ctypes
class L(ctypes.Structure): _fields_=[('c',ctypes.c_uint),('t',ctypes.c_uint)]
def idle():
    l=L(); l.c=8; ctypes.windll.user32.GetLastInputInfo(ctypes.byref(l)); return round(((ctypes.windll.kernel32.GetTickCount()-l.t)&0xFFFFFFFF)/1000,1)
if __name__ == "__main__": print(idle())
