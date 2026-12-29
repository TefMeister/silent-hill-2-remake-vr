"""exepiece.py <rva hex>:<bytes hex> ... : disassemble small pieces of the game's exe file (read only, no game). [ID SH2-145]"""
import sys, capstone, pefile
pe = pefile.PE(r"C:\Steam\steamapps\common\SILENT HILL 2\SHProto\Binaries\Win64\SHProto-Win64-Shipping.exe", fast_load=True)
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
for a in sys.argv[1:]:
    r, n = (int(x, 16) for x in a.split(":")); print("---", hex(r))
    for i in md.disasm(pe.get_data(r, n), r): print("%x: %s %s" % (i.address, i.mnemonic, i.op_str))
