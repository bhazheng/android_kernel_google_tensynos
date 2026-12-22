#!/usr/bin/env bash
set -euo pipefail
export PATH="/usr/sbin:/sbin:$PATH"

# Build YAAP-compatible Android 17 Pixel 7 (panther) packaging payloads on Linux CI:
#   - Image.lz4 (LZ4 legacy 02 21 4c 18)
#   - dtb.img (concatenated gs201-a0, gs201-b0, gs201-b0_v2-ipop)
#   - dtbo.raw.img (24-entry DTBO v0 matching YAAP board_id/board_rev table)
#   - vendor_kernel_boot.ramdisk.lz4 (stripped .ko + depmod + LZ4 legacy newc cpio)
#   - vendor_dlkm.raw.img (EXT4 12460x4K = 51036160 B with SELinux xattrs)
#   - system_dlkm.raw.img (EXT4 3427x4K = 14036992 B with SELinux xattrs)
#   - manifest.json

root=$(pwd)
ksrc="$root/linux"
kout="$ksrc/out"
tmpl="$root/panther74/yaap-pack"
out="$root/yaap-pack-out"
rm -rf "$out"
mkdir -p "$out"

krel=$(cat "$kout/include/config/kernel.release")
echo "Packaging kernel release: $krel"

# 0. Verify arm64 Image header image_size fits inside Pixel 7 ABL's 64 MiB kernel window
# (ABL places init_boot at kernel_base + 0x04000000; 64.31 MiB overflowed and hung at Google logo)
python3 - "$kout/arch/arm64/boot/Image" <<'PY'
import pathlib, struct, sys
p = pathlib.Path(sys.argv[1])
hdr = p.read_bytes()[:64]
_, _, text_off, img_sz, flags = struct.unpack("<IIQQQ", hdr[:32])
magic = hdr[56:60]
print(f"arm64 Image: file_size={p.stat().st_size} ({p.stat().st_size/1048576:.2f} MiB) "
      f"image_size=0x{img_sz:x} ({img_sz/1048576:.2f} MiB) text_off=0x{text_off:x} flags=0x{flags:x} magic={magic!r}")
assert magic == b"ARMd", f"Bad arm64 Image magic: {magic!r}"
assert img_sz < 0x3c00000, f"arm64 image_size {img_sz/1048576:.2f} MiB exceeds 60 MiB safety ceiling (ABL hard limit 64 MiB)"
PY

# 1. Image.lz4 (LZ4 legacy format matching YAAP boot.img)
lz4 -l -12 --favor-decSpeed -f "$kout/arch/arm64/boot/Image" "$out/Image.lz4"
test "$(head -c4 "$out/Image.lz4" | od -An -tx1 | tr -d ' \n')" = "02214c18"

# 2. Concatenate 3 base DTBs (gs201-a0, gs201-b0, gs201-b0_v2-ipop)
dtb_dir="$kout/google-modules/soc/gs/arch/arm64/boot/dts/google"
cat \
  "$dtb_dir/gs201-a0.dtb" \
  "$dtb_dir/gs201-b0.dtb" \
  "$dtb_dir/gs201-b0_v2-ipop.dtb" \
  > "$out/dtb.img"

# 3. Compile all 24 GS201 .dtso overlays and pack 24-entry DTBO v0 image (page=4096)
gs="$ksrc/google-modules/soc/gs"
dts_src="$gs/arch/arm64/boot/dts/google"
dtbo_work=$(mktemp -d)
trap 'rm -rf "$dtbo_work"' EXIT
for dtso in "$dts_src"/gs201-*.dtso; do
  base=$(basename "$dtso" .dtso)
  clang -E -x assembler-with-cpp -nostdinc -undef -D__DTS__ \
    -I "$gs/include/dtc" -I "$ksrc/scripts/dtc/include-prefixes" "$dtso" |
    dtc -q -I dts -O dtb -i "$dts_src" -o "$dtbo_work/$base.dtbo"
done

python3 - "$dtbo_work" "$out/dtbo.raw.img" <<'PY'
import pathlib, struct, subprocess, sys

work = pathlib.Path(sys.argv[1])
out_path = pathlib.Path(sys.argv[2])
entries = []
for p in sorted(work.glob("*.dtbo")):
    bid = int(subprocess.check_output(["fdtget", "-t", "x", str(p), "/", "board_id"], text=True).strip(), 16)
    brev = int(subprocess.check_output(["fdtget", "-t", "x", str(p), "/", "board_rev"], text=True).strip(), 16)
    entries.append((bid, brev, p.name, p.read_bytes()))
entries.sort(key=lambda x: (x[0], x[1], x[2]))
assert len(entries) == 24, f"Expected 24 GS201 DTBOs, got {len(entries)}"
assert any(b == 0x30406 and r == 0x10000 for b, r, _, _ in entries), "Missing Panther MP (0x30406/0x10000)"

hdr_sz = 32
ent_sz = 32
ent_cnt = len(entries)
page_sz = 4096
data_off = hdr_sz + ent_sz * ent_cnt
total_sz = data_off + sum(len(d) for _, _, _, d in entries)

buf = bytearray()
buf += struct.pack(">8I", 0xd7b7ab1e, total_sz, hdr_sz, ent_sz, ent_cnt, hdr_sz, page_sz, 0)
cur = data_off
for bid, brev, name, data in entries:
    buf += struct.pack(">8I", len(data), cur, bid, brev, 0, 0, 0, 0)
    cur += len(data)
for _, _, _, data in entries:
    buf += data
assert len(buf) == total_sz
out_path.write_bytes(buf)
print(f"Packed {ent_cnt} DTBO entries ({total_sz} bytes) -> {out_path}")
PY

# 4. Strip debug info from all built .ko modules (keep .BTF and symbol tables!)
stripped_dir="$dtbo_work/stripped_ko"
mkdir -p "$stripped_dir"
while IFS= read -r -d '' ko; do
  name=$(basename "$ko")
  cp "$ko" "$stripped_dir/$name"
  llvm-strip --strip-debug "$stripped_dir/$name"
done < <(find "$kout" -name '*.ko' -type f -print0)

ko_total=$(find "$stripped_dir" -maxdepth 1 -name '*.ko' | wc -l)
echo "Stripped $ko_total .ko modules ($(du -sh "$stripped_dir" | cut -f1))"

# Verify uniform vermagic across all stripped .ko modules
shopt -s nullglob
all_kos=("$stripped_dir"/*.ko)
(( ${#all_kos[@]} > 0 ))
vermagic=$(modinfo -F vermagic "${all_kos[0]}")
echo "Verified vermagic: $vermagic"
for ko in "${all_kos[@]}"; do
  vm=$(modinfo -F vermagic "$ko")
  if [[ "$vm" != "$vermagic" ]]; then
    echo "Vermagic mismatch in $ko: $vm != $vermagic" >&2
    exit 1
  fi
done

# Helper: stage flat /lib/modules with real depmod metadata and Android path prefix
stage_modules() {
  local part=$1
  local prefix=$2
  local ko_list_file=$3
  local load_file=$4
  local blocklist_file=$5
  local out_mod_dir=$6

  local dep_root="$dtbo_work/dep_$part"
  local dep_mod="$dep_root/lib/modules/$krel"
  rm -rf "$dep_root" "$out_mod_dir"
  mkdir -p "$dep_mod/extra" "$out_mod_dir"

  # Copy selected modules (or all built modules if ko_list_file is ALL)
  if [[ "$ko_list_file" == "ALL" ]]; then
    cp "$stripped_dir"/*.ko "$dep_mod/extra/"
  else
    while IFS= read -r name || [[ -n $name ]]; do
      name=${name//$'\r'/}
      [[ -z "$name" || "$name" == \#* ]] && continue
      if [[ -f "$stripped_dir/$name" ]]; then
        cp "$stripped_dir/$name" "$dep_mod/extra/$name"
      fi
    done < "$ko_list_file"
    # Also ensure every module in modules.load is copied if built
    while IFS= read -r name || [[ -n $name ]]; do
      name=${name//$'\r'/}
      [[ -z "$name" || "$name" == \#* ]] && continue
      if [[ -f "$stripped_dir/$name" && ! -f "$dep_mod/extra/$name" ]]; then
        cp "$stripped_dir/$name" "$dep_mod/extra/$name"
      fi
    done < "$load_file"
    # For system_dlkm, include tipc_diag.ko (renamed from diag.ko in 6.13+)
    if [[ "$part" == "system_dlkm" && -f "$stripped_dir/tipc_diag.ko" ]]; then
      cp "$stripped_dir/tipc_diag.ko" "$dep_mod/extra/tipc_diag.ko"
    fi
  fi

  # Create depmod inputs
  : > "$dep_mod/modules.order"
  cp "$kout/modules.builtin" "$dep_mod/modules.builtin" 2>/dev/null || : > "$dep_mod/modules.builtin"
  cp "$kout/modules.builtin.modinfo" "$dep_mod/modules.builtin.modinfo" 2>/dev/null || : > "$dep_mod/modules.builtin.modinfo"

  depmod -b "$dep_root" -F "$kout/System.map" "$krel"

  # Move .ko files flat into out_mod_dir and rewrite modules.dep with Android prefix
  mv "$dep_mod/extra/"*.ko "$out_mod_dir/"
  sed -E "s#(^| )extra/#\1${prefix}#g" "$dep_mod/modules.dep" > "$out_mod_dir/modules.dep"
  cp "$dep_mod/modules.softdep" "$out_mod_dir/modules.softdep"
  cp "$dep_mod/modules.alias" "$out_mod_dir/modules.alias"

  # Filter modules.load to only modules actually present in out_mod_dir
  : > "$out_mod_dir/modules.load"
  while IFS= read -r name || [[ -n $name ]]; do
    name=${name//$'\r'/}
    [[ -z "$name" || "$name" == \#* ]] && continue
    if [[ -f "$out_mod_dir/$name" ]]; then
      echo "$name" >> "$out_mod_dir/modules.load"
    fi
  done < "$load_file"
  if [[ "$part" == "system_dlkm" && -f "$out_mod_dir/tipc_diag.ko" ]] && ! grep -Fxq "tipc_diag.ko" "$out_mod_dir/modules.load"; then
    echo "tipc_diag.ko" >> "$out_mod_dir/modules.load"
  fi

  # Topologically sort modules.load against modules.dep (stable post-order DFS)
  python3 - "$out_mod_dir/modules.dep" "$out_mod_dir/modules.load" "$part" <<'PY'
import pathlib, sys
dep_file, load_file, part = pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2]), sys.argv[3]
deps = {}
for line in dep_file.read_text().splitlines():
    if ":" not in line:
        continue
    lhs, rhs = line.split(":", 1)
    k = pathlib.Path(lhs.strip()).name
    deps[k] = [pathlib.Path(x).name for x in rhs.split() if x.strip()]
orig = [l.strip() for l in load_file.read_text().splitlines() if l.strip()]
present = set(orig)
ordered, visiting, visited = [], set(), set()
def visit(m):
    if m in visited:
        return
    if m in visiting:
        return
    visiting.add(m)
    for d in deps.get(m, ()):
        if d in present and d not in visited:
            visit(d)
    visiting.remove(m)
    visited.add(m)
    ordered.append(m)
for m in orig:
    visit(m)
moved = sum(1 for a, b in zip(orig, ordered) if a != b)
load_file.write_text("\n".join(ordered) + ("\n" if ordered else ""))
print(f"Toposorted {part}/modules.load: {len(ordered)} entries ({moved} positions updated)")
PY

  cp "$blocklist_file" "$out_mod_dir/modules.blocklist"
  chmod 0755 "$out_mod_dir"
  chmod 0644 "$out_mod_dir"/*

  local nko nload
  nko=$(find "$out_mod_dir" -maxdepth 1 -name '*.ko' | wc -l)
  nload=$(wc -l < "$out_mod_dir/modules.load")
  echo "Staged $part: $nko .ko files, $nload modules.load entries ($(du -sh "$out_mod_dir" | cut -f1))"
}

# 5. Stage vendor_kernel_boot ramdisk (LZ4 legacy newc cpio, root:root)
vkb_stage="$dtbo_work/vkb_stage"
mkdir -p "$vkb_stage/lib"
stage_modules vendor_kernel_boot "/lib/modules/" \
  "$tmpl/vendor_kernel_boot/modules.load" \
  "$tmpl/vendor_kernel_boot/modules.load" \
  "$tmpl/vendor_kernel_boot/modules.blocklist" \
  "$vkb_stage/lib/modules"
chmod 0755 "$vkb_stage/lib"

(
  cd "$vkb_stage"
  find . -mindepth 1 | sed 's|^\./||' | LC_ALL=C sort |
    cpio --quiet -H newc -o --owner=0:0
) | lz4 -l -12 --favor-decSpeed -c > "$out/vendor_kernel_boot.ramdisk.lz4"
test "$(head -c4 "$out/vendor_kernel_boot.ramdisk.lz4" | od -An -tx1 | tr -d ' \n')" = "02214c18"
echo "Built vendor_kernel_boot.ramdisk.lz4: $(stat -c%s "$out/vendor_kernel_boot.ramdisk.lz4") bytes"

# Helper: create EXT4 image and apply NUL-terminated Android security.selinux xattrs via debugfs
build_ext4_dlkm() {
  local part=$1
  local stage_dir=$2
  local img_path=$3
  local blocks=$4
  local root_ctx=$5
  local etc_ctx=$6
  local mod_ctx=$7

  # Ensure deterministic ownership/permissions (root:root, dirs 0755, files 0644)
  find "$stage_dir" -type d -exec chmod 0755 {} +
  find "$stage_dir" -type f -exec chmod 0644 {} +

  # Match Android/YAAP read-only ext4 superblock: -m 0, ^has_journal, ^resize_inode,
  # and tight inode count (default mke2fs wastes ~840 KB on system_dlkm and ~3 MB on vendor_dlkm).
  local file_cnt inodes
  file_cnt=$(find "$stage_dir" | wc -l)
  inodes=$(( ((file_cnt + 32 + 15) / 16) * 16 ))
  (( inodes < 128 )) && inodes=128
  echo "Building $part ext4: blocks=$blocks inodes=$inodes staged_bytes=$(du -sb "$stage_dir" | awk '{print $1}')"

  rm -f "$img_path"
  mke2fs -q -t ext4 -b 4096 -L "$part" -I 256 -m 0 -N "$inodes" \
    -O ^has_journal,^resize_inode,ext_attr,dir_index,filetype,extent,sparse_super,large_file \
    -E root_owner=0:0 \
    -d "$stage_dir" "$img_path" "$blocks"

  # Write NUL-terminated SELinux context files
  local ctx_root_f="$dtbo_work/ctx_${part}_root"
  local ctx_etc_f="$dtbo_work/ctx_${part}_etc"
  local ctx_mod_f="$dtbo_work/ctx_${part}_mod"
  printf '%s\0' "$root_ctx" > "$ctx_root_f"
  printf '%s\0' "$etc_ctx" > "$ctx_etc_f"
  printf '%s\0' "$mod_ctx" > "$ctx_mod_f"

  local dbg_cmds="$dtbo_work/dbg_${part}.txt"
  {
    echo "ea_set -f $ctx_root_f / security.selinux"
    echo "ea_set -f $ctx_root_f /lost+found security.selinux"
    echo "ea_set -f $ctx_etc_f /etc security.selinux"
    echo "ea_set -f $ctx_root_f /lib security.selinux"
    echo "ea_set -f $ctx_root_f /lib/modules security.selinux"
    while IFS= read -r rel; do
      case "$rel" in
        etc/*) echo "ea_set -f $ctx_etc_f /$rel security.selinux" ;;
        lib/modules/*.ko) echo "ea_set -f $ctx_mod_f /$rel security.selinux" ;;
        *) echo "ea_set -f $ctx_root_f /$rel security.selinux" ;;
      esac
    done < <(cd "$stage_dir" && find . -mindepth 1 -type f | sed 's|^\./||' | LC_ALL=C sort)
  } > "$dbg_cmds"

  debugfs -w -f "$dbg_cmds" "$img_path" >/dev/null
  e2fsck -fn "$img_path"

  # Verify SELinux labels on /lib/modules/modules.load (root_ctx) and first .ko (mod_ctx)
  local check_meta check_ko first_ko
  check_meta=$(debugfs -R "ea_get /lib/modules/modules.load security.selinux" "$img_path" 2>&1)
  grep -Fq "$root_ctx" <<< "$check_meta" || {
    echo "SELinux xattr verification failed for $part modules.load: $check_meta" >&2
    exit 1
  }
  shopt -s nullglob
  local stage_kos=("$stage_dir/lib/modules"/*.ko)
  first_ko=$(basename "${stage_kos[0]}")
  check_ko=$(debugfs -R "ea_get /lib/modules/$first_ko security.selinux" "$img_path" 2>&1)
  grep -Fq "$mod_ctx" <<< "$check_ko" || {
    echo "SELinux xattr verification failed for $part $first_ko: $check_ko" >&2
    exit 1
  }
  echo "Built $img_path ($(stat -c%s "$img_path") bytes, verified SELinux meta=$root_ctx ko=$mod_ctx)"
}

# 6. Build vendor_dlkm.raw.img (12460 x 4096 = 51036160 bytes, matching YAAP avb_unchanged)
vdlkm_stage="$dtbo_work/vdlkm_stage"
mkdir -p "$vdlkm_stage/etc" "$vdlkm_stage/lib"
cp -a "$tmpl/vendor_dlkm/etc/." "$vdlkm_stage/etc/"
stage_modules vendor_dlkm "/vendor/lib/modules/" \
  "$tmpl/vendor_dlkm/ko_list.txt" \
  "$tmpl/vendor_dlkm/modules.load" \
  "$tmpl/vendor_dlkm/modules.blocklist" \
  "$vdlkm_stage/lib/modules"
# Verify all 5 Panther device modules from init.insmod.panther.cfg exist in vendor_dlkm
for req in bcmdhd4389.ko snd-soc-cs35l41-spi.ko focal_touch.ko cs40l26-i2c.ko snd-soc-cs40l26.ko; do
  test -f "$vdlkm_stage/lib/modules/$req" || { echo "Missing Panther init.insmod module: $req" >&2; exit 1; }
done
# If all 327+ stripped modules exceed 47 MiB (EXT4 budget is 51036160 B), prune modules
# that are already loaded by vendor_kernel_boot and not needed by vendor_dlkm/init.insmod.
vdlkm_bytes=$(du -sb "$vdlkm_stage" | awk '{print $1}')
echo "vendor_dlkm initial staged size: $vdlkm_bytes bytes"
if (( vdlkm_bytes > 47500000 )); then
  echo "Pruning duplicate vendor_kernel_boot modules not required by vendor_dlkm dep closure..."
  python3 - "$vdlkm_stage" "$vkb_stage/lib/modules" <<'PY'
import pathlib, re, sys
vdlkm = pathlib.Path(sys.argv[1])
vkb = pathlib.Path(sys.argv[2])
mod_dir = vdlkm / "lib/modules"
# Parse modules.dep closure
deps = {}
for line in (mod_dir / "modules.dep").read_text().splitlines():
    if ":" not in line: continue
    lhs, rhs = line.split(":", 1)
    k = pathlib.Path(lhs.strip()).name
    deps[k] = [pathlib.Path(x).name for x in rhs.split() if x.strip()]
roots = set(l.strip() for l in (mod_dir / "modules.load").read_text().splitlines() if l.strip())
for cfg in (vdlkm / "etc").glob("init.insmod.*.cfg"):
    for m in re.findall(r"modprobe\|([^\s]+)", cfg.read_text()):
        roots.add(pathlib.Path(m).name)
keep = set()
stack = list(roots)
while stack:
    cur = stack.pop()
    if cur in keep: continue
    keep.add(cur)
    for d in deps.get(cur, ()):
        if d not in keep: stack.append(d)
vkb_set = {p.name for p in vkb.glob("*.ko")}
removed = 0
for ko in list(mod_dir.glob("*.ko")):
    if ko.name in vkb_set and ko.name not in keep:
        ko.unlink()
        removed += 1
print(f"Pruned {removed} duplicate vendor_kernel_boot .ko files; kept {len(list(mod_dir.glob('*.ko')))}")
PY
  # Regenerate depmod after pruning so modules.dep/alias/softdep stay 100% consistent
  vdlkm_keep_list="$dtbo_work/vdlkm_pruned.txt"
  (cd "$vdlkm_stage/lib/modules" && printf '%s\n' *.ko | LC_ALL=C sort) > "$vdlkm_keep_list"
  stage_modules vendor_dlkm "/vendor/lib/modules/" \
    "$vdlkm_keep_list" \
    "$tmpl/vendor_dlkm/modules.load" \
    "$tmpl/vendor_dlkm/modules.blocklist" \
    "$vdlkm_stage/lib/modules"
fi
build_ext4_dlkm vendor_dlkm "$vdlkm_stage" "$out/vendor_dlkm.raw.img" 12460 \
  "u:object_r:vendor_file:s0" \
  "u:object_r:vendor_configs_file:s0" \
  "u:object_r:vendor_kernel_modules:s0"

# 7. Build system_dlkm.raw.img (3427 x 4096 = 14036992 bytes, matching YAAP avb_unchanged)
sdlkm_stage="$dtbo_work/sdlkm_stage"
mkdir -p "$sdlkm_stage/etc" "$sdlkm_stage/lib"
cp -a "$tmpl/system_dlkm/etc/." "$sdlkm_stage/etc/"
stage_modules system_dlkm "/system/lib/modules/" \
  "$tmpl/system_dlkm/ko_list.txt" \
  "$tmpl/system_dlkm/modules.load" \
  "$tmpl/system_dlkm/modules.blocklist" \
  "$sdlkm_stage/lib/modules"
sdlkm_bytes=$(du -sb "$sdlkm_stage" | awk '{print $1}')
if (( sdlkm_bytes > 13650000 )); then
  echo "system_dlkm staged size ($sdlkm_bytes B) exceeds tight 3427x4K ext4 budget; stripping .BTF from system_dlkm .ko files..."
  for ko in "$sdlkm_stage/lib/modules"/*.ko; do
    llvm-objcopy --remove-section=.BTF "$ko"
  done
  echo "system_dlkm size after .BTF strip: $(du -sb "$sdlkm_stage" | awk '{print $1}') bytes"
fi
build_ext4_dlkm system_dlkm "$sdlkm_stage" "$out/system_dlkm.raw.img" 3427 \
  "u:object_r:system_dlkm_file:s0" \
  "u:object_r:system_dlkm_file:s0" \
  "u:object_r:system_dlkm_file:s0"

# 7b. Cross-partition depmod symbol & transitive dependency closure verification
echo "Verifying cross-partition depmod symbol and dependency closure..."
union_root="$dtbo_work/dep_union"
union_mod="$union_root/lib/modules/$krel"
rm -rf "$union_root"
mkdir -p "$union_mod/extra"
cp "$vkb_stage/lib/modules"/*.ko "$union_mod/extra/"
cp "$sdlkm_stage/lib/modules"/*.ko "$union_mod/extra/"
cp "$vdlkm_stage/lib/modules"/*.ko "$union_mod/extra/"
: > "$union_mod/modules.order"
cp "$kout/modules.builtin" "$union_mod/modules.builtin" 2>/dev/null || : > "$union_mod/modules.builtin"
cp "$kout/modules.builtin.modinfo" "$union_mod/modules.builtin.modinfo" 2>/dev/null || : > "$union_mod/modules.builtin.modinfo"
depmod_err=$(depmod -e -b "$union_root" -F "$kout/System.map" "$krel" 2>&1 || true)
if grep -q "needs unknown symbol" <<< "$depmod_err"; then
  echo "ERROR: Unknown symbols found in staged modules:" >&2
  echo "$depmod_err" >&2
  exit 1
fi
python3 - "$union_mod/modules.dep" "$vkb_stage/lib/modules" "$sdlkm_stage/lib/modules" "$vdlkm_stage/lib/modules" "$vdlkm_stage/etc" <<'PY'
import pathlib, re, sys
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
for pname, pdir in parts:
    p_kos = {p.name for p in pdir.glob("*.ko")}
    avail |= p_kos
    load = [l.strip() for l in (pdir / "modules.load").read_text().splitlines() if l.strip()]
    idx = {m: i for i, m in enumerate(load)}
    # Physical Panther has no KVM guest clock. Keep the optional driver
    # packaged but out of mandatory boot paths, including indirect loads.
    if "ptp_kvm.ko" in idx or any("ptp_kvm.ko" in deps.get(m, ()) for m in load):
        errors.append(f"[{pname}] KVM guest PTP must not be autoloaded on Panther")
    # Check intra-partition ordering
    for m in load:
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

# Check Panther init.insmod.*.cfg modules exist in avail
for cfg in sorted(vdlkm_etc.glob("init.insmod.*.cfg")):
    for m in re.findall(r"modprobe\|([^\s]+)", cfg.read_text()):
        bn = pathlib.Path(m).name
        if bn in avail:
            for d in deps.get(bn, ()):
                if d not in avail:
                    errors.append(f"[{cfg.name}] {bn} missing dep {d}")

if errors:
    print("Cross-partition dependency closure errors:", file=sys.stderr)
    for e in errors[:50]:
        print(" ", e, file=sys.stderr)
    sys.exit(1)
print(f"Cross-partition depmod closure PASSED ({len(avail)} unique .ko files, 0 missing deps, 0 ordering violations)")
PY

# 8. Write manifest.json with hashes and metadata
python3 - "$out" "$krel" "$vermagic" <<'PY'
import hashlib, json, pathlib, sys

out = pathlib.Path(sys.argv[1])
manifest = {
    "kernel_release": sys.argv[2],
    "vermagic": sys.argv[3],
    "files": {},
}
for p in sorted(out.iterdir()):
    if p.is_file() and p.name != "manifest.json":
        h = hashlib.sha256(p.read_bytes()).hexdigest()
        manifest["files"][p.name] = {"size": p.stat().st_size, "sha256": h}
(out / "manifest.json").write_text(json.dumps(manifest, indent=2) + "\n")
print(json.dumps(manifest, indent=2))
PY
