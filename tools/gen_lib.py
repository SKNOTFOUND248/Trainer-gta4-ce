import os
import re
import subprocess

GAME_DIR = r"D:\Games\Grand Theft Auto IV - The Complete Edition"
DUMPBIN = r"C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.51.36231\bin\Hostx64\x86\dumpbin.exe"
LIB_EXE = r"C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.51.36231\bin\Hostx64\x86\lib.exe"
DLL = os.path.join(GAME_DIR, r"_TrainerSource\deps\redist\GTAIVScriptHook_0.5.1_Redist-main\ScriptHook.dll")
DEF_OUT = os.path.join(GAME_DIR, r"_TrainerSource\deps\ScriptHook_051.def")
LIB_OUT = os.path.join(GAME_DIR, r"_TrainerSource\deps\ScriptHook_051.lib")

def main():
    proc = subprocess.run([DUMPBIN, "/EXPORTS", DLL], capture_output=True, text=True, check=True)
    exports = []
    pat = re.compile(r"^\s*(\d+)\s+[0-9A-Fa-f]+\s+[0-9A-Fa-f]+\s+(\S+)")
    for line in proc.stdout.splitlines():
        m = pat.match(line)
        if m:
            exports.append((int(m.group(1)), m.group(2)))
    if not exports:
        raise RuntimeError("No exports parsed from ScriptHook.dll")

    with open(DEF_OUT, "w", encoding="ascii") as f:
        f.write("LIBRARY ScriptHook.dll\n")
        f.write("EXPORTS\n")
        for ordinal, name in exports:
            f.write(f"    {name} @{ordinal}\n")

    subprocess.run([LIB_EXE, f"/DEF:{DEF_OUT}", f"/OUT:{LIB_OUT}", "/MACHINE:X86"], check=True)
    print(f"Generated {LIB_OUT} with {len(exports)} exports from ScriptHook.dll v0.5.1")

if __name__ == "__main__":
    main()
