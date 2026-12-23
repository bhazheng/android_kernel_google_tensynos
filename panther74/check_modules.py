"""Verify Panther boot dependencies and account for each Google Kbuild target."""
import csv
import graphlib
import pathlib
import re
import sys

dep_file = pathlib.Path(sys.argv[1])
vkb_dir, sdlkm_dir, vdlkm_dir, vdlkm_etc = [pathlib.Path(p) for p in sys.argv[2:6]]
deps = {}
for line in dep_file.read_text().splitlines():
    if ":" not in line:
        continue
    lhs, rhs = line.split(":", 1)
    deps[pathlib.Path(lhs.strip()).name] = [pathlib.Path(x).name for x in rhs.split() if x.strip()]

parts = [
    ("vendor_kernel_boot", vkb_dir),
    ("system_dlkm", sdlkm_dir),
    ("vendor_dlkm", vdlkm_dir),
]
avail = set()
errors = []
locations = {}
requests = {}


def check_request(source, module):
    requests.setdefault(module, []).append(source)
    if module not in avail:
        errors.append(f"[{source}] missing requested module {module}")
    if module == "ptp_kvm.ko" or "ptp_kvm.ko" in deps.get(module, ()):
        errors.append(f"[{source}] {module} would load KVM guest PTP on Panther")


for pname, pdir in parts:
    p_kos = {p.name for p in pdir.glob("*.ko")}
    avail |= p_kos
    for module in p_kos:
        locations.setdefault(module, []).append(pname)
    load = [l.strip() for l in (pdir / "modules.load").read_text().splitlines() if l.strip()]
    idx = {m: i for i, m in enumerate(load)}
    # Physical Panther has no KVM guest clock. Keep the optional driver
    # packaged but out of mandatory boot paths, including indirect loads.
    # Check intra-partition ordering
    for m in load:
        check_request(pname, m)
        for d in deps.get(m, ()):
            if d not in avail:
                errors.append(f"[{pname}] {m} missing dep {d} (not in {pname} or earlier partition)")
            if d in idx and idx[d] > idx[m]:
                errors.append(f"[{pname}] out-of-order: {m} (idx {idx[m]}) before dep {d} (idx {idx[d]})")
    # Check all .ko files in partition have transitive deps available
    for m in sorted(p_kos):
        for d in deps.get(m, ()):
            if d not in avail:
                errors.append(f"[{pname}] staged module {m} missing dep {d}")

# Android resolves soft dependencies by module name across partitions.
def module_key(name):
    return pathlib.Path(name).name.removesuffix(".ko").replace("-", "_")


order = graphlib.TopologicalSorter()
for module, requires in deps.items():
    order.add(module_key(module), *map(module_key, requires))
for pname, pdir in parts:
    for line in (pdir / "modules.alias").read_text().splitlines():
        fields = line.split("#", 1)[0].split()
        if fields and (fields[0] != "alias" or len(fields) != 3):
            errors.append(f"[{pname}] malformed alias: {line}")
    for line in (pdir / "modules.softdep").read_text().splitlines():
        fields = line.split("#", 1)[0].split()
        if not fields:
            continue
        if len(fields) < 3 or fields[0] != "softdep" or fields[2] not in ("pre:", "post:"):
            errors.append(f"[{pname}] malformed softdep: {line}")
            continue
        module = module_key(fields[1])
        for token in fields[2:]:
            if token in ("pre:", "post:"):
                before = token == "pre:"
            elif before:
                order.add(module, module_key(token))
            else:
                order.add(module_key(token), module)
try:
    order.prepare()
except graphlib.CycleError as exc:
    errors.append("Hard/soft dependency cycle: " + " -> ".join(exc.args[1]))

# Other device variants request drivers that Panther does not ship.
cfg = vdlkm_etc / "init.insmod.panther.cfg"
for name in re.findall(r"^\s*modprobe\|([^\s]+)", cfg.read_text(), re.MULTILINE):
    check_request(cfg.name, pathlib.Path(name).name)

google, logs = map(pathlib.Path, sys.argv[6:8])
logs.mkdir(parents=True, exist_ok=True)
targets = sorted(google.rglob("*.mod"))
if not targets:
    errors.append("No Google Kbuild module descriptions found")
with (logs / "google-modules.tsv").open("w", newline="") as stream:
    rows = csv.writer(stream, delimiter="\t", lineterminator="\n")
    rows.writerow(["target", "linked", "partitions", "requested_by"])
    for target in targets:
        ko = target.with_suffix(".ko")
        linked = ko.is_file()
        if not linked:
            errors.append(f"Google target {target} did not link")
        rows.writerow([ko.relative_to(google), int(linked),
                       ",".join(locations.get(ko.name, [])),
                       ",".join(requests.get(ko.name, []))])
print(f"Google targets: {len(targets)}, staged: {sum(t.with_suffix('.ko').name in avail for t in targets)}")

if errors:
    print("Cross-partition dependency closure errors:", file=sys.stderr)
    for e in errors[:50]:
        print(" ", e, file=sys.stderr)
    sys.exit(1)
print(f"Cross-partition depmod closure PASSED ({len(avail)} unique .ko files, 0 missing deps, 0 ordering violations)")
