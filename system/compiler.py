import json, shutil, subprocess, sys
from pathlib import Path

root = Path(__file__).resolve().parent.parent
src, out, dist = root / "src", root / "out", root / "dist"
mods = src / "modules"

CXXFLAGS = ["/nologo", "/EHsc", "/permissive-", "/MT", "/std:c++20", "/D_UNICODE", "/DUNICODE",
            "/DNDEBUG", "/GS", "/GL", "/W4", "/WX", "/Gy", "/Zc:wchar_t", "/Zc:inline", "/fp:precise",
            "/Qspectre", "/QIntel-jcc-erratum", "/Gm-", "/O2", "/Gd", "/Oi", "/guard:ehcont", "/guard:cf"]

LDFLAGS = ["/nologo", "/MANIFEST:EMBED", "/INCREMENTAL:NO",
           "/MANIFESTUAC:level='asInvoker' uiAccess='false'", "/NXCOMPAT", "/DYNAMICBASE",
           "/OPT:REF", "/OPT:ICF", "/LTCG", "/guard:ehcont", "/guard:cf", "/RELEASE", "/Brepro"]

def load(path):
    return json.loads(Path(path).read_text(encoding="utf-8-sig"))

def run(cmd, cwd):
    r = subprocess.run(cmd, cwd=str(cwd))
    if r.returncode:
        sys.exit(r.returncode)

def cl(args, cwd):
    run(["cl"] + [str(a) for a in args], cwd)

def order(name, seen):
    if name in seen:
        return
    for d in load(mods / name / "manifest.json").get("need", []):
        order(d, seen)
    seen.append(name)

def strlist(v):
    if not v:
        return []
    return [v] if isinstance(v, str) else list(v)

def files_of(m):
    return strlist(m["file"])

def resolve_lib(entry, roots):
    p = Path(entry)
    if p.is_absolute():
        return p
    names = [p] if p.suffix else [p.with_name(p.name + ".lib"), p]
    for n in names:
        for r in roots:
            c = r / n
            if c.is_file():
                return c
    return p

def libs_of(m, base):
    # "libs" entries are looked up next to the sources of the target, in the
    # installed output directory and in the output of the built modules.
    # Anything that is not found there is handed to the linker untouched, so
    # system libraries (kernel32.lib, user32.lib, ...) keep working via LIB.
    roots = [base, dist]
    roots += sorted(p for p in (out / "modules").glob("*") if p.is_dir())
    return [resolve_lib(e, roots) for e in strlist(m.get("libs"))]

def flags(m):
    f = list(CXXFLAGS)
    if m.get("runtime") == "dynamic":
        f[f.index("/MT")] = "/MD"
    return f

def linkflags(m, base):
    f = list(LDFLAGS)
    if m.get("manifest"):
        f.append(f"/MANIFESTINPUT:{base / m['manifest']}")
    return f

def build(name, m, base, work, incs):
    work.mkdir(parents=True, exist_ok=True)
    files = files_of(m)
    outname = m.get("outname", name)
    kind = m.get("type", "exe")
    args = [*flags(m), f"/I{base}"] + [f"/I{i}" for i in incs]

    if kind == "dll":
        args += ["/LD", *[base / f for f in files]]
        args += ["/link", *linkflags(m, base), "/DLL",
                 f"/OUT:{work / (outname + '.dll')}", f"/IMPLIB:{work / (outname + '.lib')}",
                 *libs_of(m, base)]
        if m.get("definition"):
            args.append(f"/DEF:{base / m['definition']}")
        cl(args, work)

    elif kind == "lib":
        cl([*args, "/c", *[base / f for f in files]], work)
        objs = [work / (Path(f).stem + ".obj") for f in files]
        run(["lib", "/nologo", f"/OUT:{work / (outname + '.lib')}", *objs], work)

    else:
        libs = []
        for n in m.get("need", []):
            dep = load(mods / n / "manifest.json")
            libs.append(out / "modules" / n / (dep.get("outname", n) + ".lib"))
        libs += libs_of(m, base)
        sub = str(m.get("subsystem", "console")).upper()
        args += [*[base / f for f in files], *libs, f"/Fe:{work / (outname + '.exe')}"]
        args += ["/link", *linkflags(m, base), f"/SUBSYSTEM:{sub}"]
        cl(args, work)

def put(f, dst):
    if dst.exists() and dst.resolve() == f.resolve():
        return
    dst.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(f, dst)

def install(m, base, work, root, depdir=None):
    inst = m.get("install") or {}
    for kind, sub in (("binaries", ""), ("libraries", "lib"), ("include", "include")):
        folder = root / sub if sub else root
        entries = inst.get(kind, [])
        if isinstance(entries, (str, dict)):
            entries = [entries]
        for entry in entries:
            pairs = list(entry.items()) if isinstance(entry, dict) else [(entry, None)]
            for s, d in pairs:
                pool = base if kind == "include" else work
                found = [pool / s] if (pool / s).is_file() else sorted(pool.glob(s))
                for f in found:
                    put(f, folder / (d or f.name))
                    if kind == "binaries" and depdir is not None:
                        put(f, depdir / (d or f.name))

def main():
    out.mkdir(exist_ok=True)
    dist.mkdir(exist_ok=True)
    app = load(src / "main.json")
    names = []
    for n in app.get("need", []):
        order(n, names)
    for n in names:
        m = load(mods / n / "manifest.json")
        work = out / "modules" / n
        build(n, m, mods / n, work, [out / "modules" / d / "include" for d in m.get("need", [])])
        dep = dist if (m.get("install") or {}).get("dependence") else None
        install(m, mods / n, work, work, dep)
    work = out / "app"
    build("app", app, src, work, [out / "modules" / d / "include" for d in app.get("need", [])])
    install(app, src, work, dist)

main()
