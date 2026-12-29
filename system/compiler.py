import json, shutil, subprocess, sys
from pathlib import Path

root = Path(__file__).resolve().parent.parent
src, out, dist = root / "src", root / "out", root / "dist"
SOURCE_ROOT = src.resolve()

CXXFLAGS = ["/nologo", "/EHsc", "/permissive-", "/MT", "/std:c++20", "/D_UNICODE", "/DUNICODE",
            "/DNDEBUG", "/GS", "/GL", "/W4", "/WX", "/Gy", "/Zc:wchar_t", "/Zc:inline", "/fp:precise",
            "/Qspectre", "/QIntel-jcc-erratum", "/Gm-", "/O2", "/Gd", "/Oi", "/guard:ehcont", "/guard:cf"]

LDFLAGS = ["/nologo", "/MANIFEST:EMBED", "/INCREMENTAL:NO",
           "/MANIFESTUAC:level='asInvoker' uiAccess='false'", "/NXCOMPAT", "/DYNAMICBASE",
           "/OPT:REF", "/OPT:ICF", "/LTCG", "/guard:ehcont", "/guard:cf", "/RELEASE", "/Brepro"]


def die(msg):
    print(f"error: {msg}", file=sys.stderr)
    raise SystemExit(1)


def show(p):
    try:
        return Path(p).resolve().relative_to(root).as_posix()
    except ValueError:
        return str(p)


def load(path):
    return json.loads(Path(path).read_text(encoding="utf-8-sig"))


def run(cmd, cwd):
    r = subprocess.run(cmd, cwd=str(cwd))
    if r.returncode:
        sys.exit(r.returncode)


def cl(args, cwd):
    run(["cl"] + [str(a) for a in args], cwd)


def strlist(v):
    if not v:
        return []
    return [v] if isinstance(v, str) else list(v)


def files_of(m):
    return strlist(m["file"])


def modkey(d):
    # identity of a module: its directory relative to the source root
    return Path(d).resolve().relative_to(SOURCE_ROOT).as_posix()


def modname(key):
    return key.rsplit("/", 1)[-1]


def outdir(key):
    return out / key


def has_path(entry):
    return ("/" in entry) or ("\\" in entry) or entry.startswith(".")


def resolve_need(entry, base_dir, manifest):
    # turn a `need` entry into the directory of the module it points at
    if not isinstance(entry, str) or not entry.strip():
        die(f"{show(manifest)}: invalid 'need' entry {entry!r}")
    entry = entry.strip()
    base_dir = Path(base_dir)
    if has_path(entry):
        # a path is taken relative to the directory that holds the manifest:
        # src/main.json -> "modules/Base" means src/modules/Base
        target = (base_dir / entry.replace("\\", "/")).resolve()
    else:
        # a bare name is a sibling of the manifest's own directory:
        # src/modules/XOR/manifest.json -> "AND" means src/modules/AND
        target = (base_dir.parent / entry).resolve()
    if not target.is_relative_to(SOURCE_ROOT):
        die(f"{show(manifest)}: 'need' entry {entry!r} escapes the source root -> {show(target)}")
    if target.is_file():
        target = target.parent
    if not (target / "manifest.json").is_file():
        hint = ""
        if not has_path(entry):
            hint = ("\n  a bare name means a sibling of the manifest's directory;"
                    " for a module elsewhere write a path, e.g. \"modules/NAME\"")
        die(f"{show(manifest)}: cannot find module {entry!r} -> {show(target)}/manifest.json{hint}")
    return target


def deps_of(m, mdir, manifest):
    # [(key, dir, manifest)] for every `need` entry of a manifest
    result = []
    for entry in strlist(m.get("need")):
        d = resolve_need(entry, mdir, manifest)
        result.append((modkey(d), d, load(d / "manifest.json")))
    return result


def collect(entry, mdir, manifest, modules, seen, visiting):
    d = resolve_need(entry, mdir, manifest)
    key = modkey(d)
    if key in seen:
        return
    if key in visiting:
        die(f"cyclic 'need': {' -> '.join([*visiting, key])}")
    visiting.append(key)
    m = load(d / "manifest.json")
    for sub in strlist(m.get("need")):
        collect(sub, d, d / "manifest.json", modules, seen, visiting)
    visiting.pop()
    seen[key] = d
    modules.append(key)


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
    roots += sorted(p for p in out.rglob("*") if p.is_dir())
    return [resolve_lib(e, roots) for e in strlist(m.get("libs"))]


def all_deps(m, base):
    # every module reachable through `need`, dependencies before dependents,
    # deduplicated -- `deps_of` only reports the direct ones
    modules, seen, visiting = [], {}, []
    for entry in strlist(m.get("need")):
        collect(entry, base, base / "manifest.json", modules, seen, visiting)
    return [(k, seen[k], load(seen[k] / "manifest.json")) for k in modules]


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


def build(key, m, base, work, deps):
    work.mkdir(parents=True, exist_ok=True)
    files = files_of(m)
    outname = m.get("outname", modname(key))
    kind = m.get("type", "exe")
    # every module this target needs, directly or not: a header that a module
    # installs may include headers of that module's own dependencies
    # (libbase.h includes libfileprimitives.h), so their include directories and
    # their libraries have to reach the dependent target as well
    alldeps = list(deps)
    known = {k for k, _, _ in deps}
    for d in all_deps(m, base):
        if d[0] not in known:
            known.add(d[0])
            alldeps.append(d)

    incdirs = []
    for k, _, _ in alldeps:
        i = outdir(k) / "include"
        if i not in incdirs:
            incdirs.append(i)
    args = [*flags(m), f"/I{base}", *[f"/I{i}" for i in incdirs]]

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
        libs = [outdir(k) / (dm.get("outname", modname(k)) + ".lib") for k, _, dm in alldeps]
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
    appmanifest = src / "main.json"
    app = load(appmanifest)

    modules, seen, visiting = [], {}, []
    for entry in strlist(app.get("need")):
        collect(entry, src, appmanifest, modules, seen, visiting)

    for key in modules:
        mdir = seen[key]
        m = load(mdir / "manifest.json")
        work = outdir(key)
        build(key, m, mdir, work, deps_of(m, mdir, mdir / "manifest.json"))
        dep = dist if (m.get("install") or {}).get("dependence") else None
        install(m, mdir, work, work, dep)

    work = out / "app"
    build("app", app, src, work, deps_of(app, src, appmanifest))
    install(app, src, work, dist)


if __name__ == "__main__":
    main()
