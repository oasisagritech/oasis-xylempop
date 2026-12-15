"""Build the actual sketches into one host process and verify their CSV output."""
import csv
import math
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]

def compile_host(directory, executable):
    gcc = shutil.which("g++") or shutil.which("clang++")
    if gcc:
        args = [gcc, "-std=c++17", "-I.", "-I"+str(HERE), "-I"+str(ROOT),
                "run.cpp", "-o", str(executable)]
    else:
        vswhere = Path(os.environ["ProgramFiles(x86)"])/"Microsoft Visual Studio/Installer/vswhere.exe"
        installation = subprocess.check_output([str(vswhere), "-latest", "-requires",
            "Microsoft.VisualStudio.Component.VC.Tools.x86.x64", "-property", "installationPath"],text=True).strip()
        vc = max((Path(installation)/"VC/Tools/MSVC").iterdir())
        sdk = Path(os.environ["ProgramFiles(x86)"])/"Windows Kits/10"
        version = max((sdk/"Include").iterdir()).name
        args = [str(vc/"bin/Hostx64/x64/cl.exe"), "/nologo", "/EHsc", "/std:c++17", "/utf-8",
                "/I.", "/I"+str(HERE), "/I"+str(ROOT), "/I"+str(vc/"include")]
        for name in ["ucrt","shared","um"]:
            args.append("/I"+str(sdk/"Include"/version/name))
        args.extend(["run.cpp", "/Fe:"+str(executable), "/link", "/LIBPATH:"+str(vc/"lib/x64")])
        for name in ["ucrt","um"]:
            args.append("/LIBPATH:"+str(sdk/"Lib"/version/name/"x64"))
    subprocess.run(args,cwd=directory,check=True)

def driver(name, companion):
    flags = [f"#define EXPECTED_STATUS {2 if name=='rhizogrid' else 0}",
             f"#define SAMPLE_RATE {100000 if name=='fluoroleaf' else 500000}"]
    if name in ("rhizogrid","stemvolt"):
        flags.append("#define ADS_BOARD")
    if name=="fluoroleaf":
        flags.append("#define INDUCTION")
    flags.append('#include "board.hpp"')
    if companion:
        flags += ['namespace pico {', 'Port Serial1;',
                  f'#include "firmware/{companion}/{companion}.ino"', '}']
    flags.append(f'#include "firmware/{name}/{name}.ino"')
    flags.append("int main() try {")
    if companion:
        flags += ["  pico::setup();", "  Serial1.peer=&pico::Serial1;",
                  "  pico::Serial1.peer=&Serial1;",
                  "  Serial1.onWrite=[](){ inCompanion=true; pico::loop(); inCompanion=false; };"]
    flags += ["  setup();", "  for (frame=0; frame<5; ++frame) {"]
    if name=="fluoroleaf":
        flags.append('    Serial.input="M";')
    flags += ["    loop();", "  }"]
    if name in ("rhizogrid","stemvolt"):
        count = 20 if name=="rhizogrid" else 50
        flags.append(f'  require(converter.conversions=={count},"Missing conversions");')
    flags += ["  return 0;", "} catch(const std::exception& err) { std::cerr << err.what(); return 1; }"]
    return "\n".join(flags)

def run(dest):
    dest.mkdir(parents=True,exist_ok=True)
    names = {p.stem for p in (ROOT/"firmware").glob("*/*.ino")}
    companion = next(iter(names & {"pickup","induction"}),None)
    name, = names - {companion}
    with tempfile.TemporaryDirectory() as temp:
        build = Path(temp)
        executable = build / ("logger.exe" if os.name=="nt" else "logger")
        for header in ("Arduino.h Wire.h SPI.h SD.h RTClib.h esp_timer.h esp_sleep.h "
                       "Adafruit_BME280.h hardware/adc.h hardware/regs/adc.h "
                       "hardware/structs/adc.h hardware/clocks.h").split():
            path=build/header
            path.parent.mkdir(exist_ok=True,parents=True)
            path.write_text('#include "board.hpp"\n',encoding='utf8')
        (build/"run.cpp").write_text(driver(name,companion),encoding='utf8')
        compile_host(build,executable)
        result=subprocess.run([str(executable)],capture_output=True,text=True,timeout=15)
        if result.returncode:
            raise RuntimeError(result.stderr or "Host sketch failed")
    path=dest/"synthetic-log.csv"
    path.write_text(result.stdout,encoding='utf8')
    rows=list(csv.DictReader(result.stdout.splitlines()))
    assert len(rows)==(20 if name=="rhizogrid" else 5)
    assert all(None not in r and None not in r.values() for r in rows)
    stamps=[int(r["utc_ms"]) for r in rows]
    assert stamps==sorted(stamps) and stamps[-1]>stamps[0]
    if name=="xylempop":
        assert [r["status"] for r in rows]==["ok","ok","rail","capture_lost","ok"]
        assert [int(r["events"]) for r in rows[:2]]==[0,2]
        assert rows[3]["live_samples"]=="0" and rows[0]["live_samples"]=="62500"
    if name=="fluoroleaf":
        assert [r["status"] for r in rows]==["ok","ok","rail","capture_lost","signal_invalid"]
        assert rows[1]["trace"].startswith("10:210;")
        report=subprocess.check_output([sys.executable,"analyze.py",str(path)],cwd=ROOT,text=True)
        assert report.splitlines()[0].split()[1:]==["ok","0.800"]
        assert all(len(s.split())==2 for s in report.splitlines()[1:])
        (dest/"ratios.txt").write_text(report,encoding="utf8")
    if name=="turgorclip":
        assert float(rows[0]["leaf_pf"])==2.25 and float(rows[0]["gap_pf"])==-0.75
        assert math.isnan(float(rows[2]["leaf_pf"])) and float(rows[3]["leaf_c"])==25
        assert 60000<=stamps[1]-stamps[0]<=60100
    if name in ("stemvolt","rhizogrid"):
        for i,row in enumerate(rows):
            if name=="stemvolt":
                expected=12345*(-1 if i==1 else 1)
                assert abs(float(row['stem_soil_mv'])-expected*5000/8388607/6)<0.00001
                assert float(row['hpa'])==1008 and float(row['rh_pct'])==43
            else:
                assert int(row['depth_cm'])==[10,25,40,60][i%4]
                expected=[12345,-23456,34567,-45678][i%4]*(-1 if i//4==1 else 1)
                assert abs(float(row['diff_mv'])-expected*5000/8388607)<0.00001
                assert math.isnan(float(row['soil_c']))==(i//4==2)
            assert int(row['adc_code'])==expected
    print(f"{name}: {len(rows)} synthetic CSV rows verified from setup() and loop()")

if __name__=="__main__":
    if not __debug__:
        raise SystemExit("Run Python with assertions enabled")
    run(Path(sys.argv[1]).resolve())
