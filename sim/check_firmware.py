"""Type-check every sketch against stand-in headers (catches C++ mistakes, not hardware behaviour).
Uses g++ if present, otherwise MSVC found through vswhere. Skips with code 0 if neither exists."""
import shutil, subprocess, sys, tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SHIM = ROOT / "sim" / "shim"

def compiler():
    if shutil.which("g++"):
        return lambda f: ["g++", "-std=c++17", "-fsyntax-only", "-Wall", f"-I{SHIM}", "-x", "c++", str(f)], None
    vswhere = Path(r"C:\Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe")
    if vswhere.exists():
        base = subprocess.run([str(vswhere), "-latest", "-property", "installationPath"], capture_output=True, text=True).stdout.strip()
        vcvars = Path(base) / "VC/Auxiliary/Build/vcvars64.bat"
        if vcvars.exists():
            return lambda f: f'"{vcvars}" >nul && cl /nologo /std:c++17 /EHsc /Zs /I"{SHIM}" /Tp"{f}"', True
    return None

def check():
    found = compiler()
    if not found:
        print("no C++ compiler found; skipped")
        return []
    command, shell = found
    failed = []
    for sketch in sorted((ROOT / "firmware").rglob("*.ino")):
        # arduino-builder adds prototypes itself; these sketches declare functions before use
        run = subprocess.run(command(sketch), shell=bool(shell), capture_output=True, text=True)
        print(sketch.name, "OK" if run.returncode == 0 else "FAILED")
        if run.returncode:
            print(run.stdout[-3000:], run.stderr[-3000:])
            failed.append(sketch.name)
    return failed

if __name__ == "__main__":
    sys.exit(1 if check() else 0)
