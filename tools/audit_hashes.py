import re

SN = r"D:\Games\Grand Theft Auto IV - The Complete Edition\_TrainerSource\deps\sdk\gtaiv-scripthook-sdk-main\ScriptHook\ScriptingNatives.h"
SH = r"D:\Games\Grand Theft Auto IV - The Complete Edition\_TrainerSource\src\SafeNatives.h"

sn = open(SN, encoding="utf-8").read()
sh = open(SH, encoding="utf-8").read()

bad = []
cnt = 0
for m in re.finditer(r"H_([A-Z0-9_]+)\s*=\s*(0x[0-9a-fA-F]+)", sh):
    cnt += 1
    name = "NATIVE_" + m.group(1)
    val = int(m.group(2), 16)
    ms = re.search(r"\b" + name + r"\s*=\s*(0x[0-9a-fA-F]+)", sn)
    if not ms:
        bad.append((name, f"0x{val:08x}", "MISSING"))
    else:
        exp = int(ms.group(1), 16)
        if exp != val:
            bad.append((name, f"0x{val:08x}", f"0x{exp:08x}"))

if bad:
    print(f"HASH AUDIT FAILED ({len(bad)} mismatches out of {cnt}):")
    for b in bad:
        print(" ", b)
    raise SystemExit(1)

print(f"HASH AUDIT: ALL {cnt} HASHES MATCH ScriptingNatives.h")
