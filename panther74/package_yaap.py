#!/usr/bin/env python3
"""Assemble & AVB-sign YAAP-compatible flashable Pixel 7 (panther) ACK 7.3 images.

Inputs (STRICTLY READ-ONLY):
  --pack-dir          Downloaded `panther-yaap-pack` artifact from GitHub Actions
  --yaap-local        Path to YAAP `.local` directory (read-only base headers & sizes)
  --ref-vbmeta        Live device `vbmeta_a` image (to keep vendor_boot/init_boot/vbmeta_vendor descriptors)
  --ref-vbmeta-system Live device `vbmeta_system_a` image (to keep system/system_ext/product/pvmfw descriptors)
  --sign-key          AVB RSA-4096 private key (e.g. ~/.port-keys/avb_port_rsa4096.pem); optional for unsigned dev
  --avbtool           Path to avbtool.py (default: sibling ../.tools/avb/avbtool.py of --yaap-local)
  --out               Fresh output directory for flashable images (must NOT overlap --yaap-local)

Outputs in --out:
  - boot.img                 (67108864 B, boot v4 + Image.lz4 + AVB hash footer, signed if --sign-key set)
  - vendor_kernel_boot.img   (67108864 B, VNDRBOOT v4 + ramdisk.lz4 + 3 DTBs + AVB hash footer)
  - dtbo.img                 (16777216 B, 24-entry DTBO v0 + AVB hash footer)
  - vendor_dlkm.img          (51941376 B, EXT4 + AVB hashtree footer)
  - system_dlkm.img          (14344192 B, EXT4 + AVB hashtree footer)
  - vbmeta.img               (signed with --sign-key when --sign-key + --ref-vbmeta provided)
  - vbmeta_system.img        (signed with --sign-key when --sign-key + --ref-vbmeta-system provided)
  - flash-manifest.json
"""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import shutil
import struct
import subprocess
import sys

PAGE_4K = 4096
EXT4_SUPER_MAGIC = 0xEF53
AVB_ALGO = "SHA256_RSA4096"


def align(n: int, p: int) -> int:
    return (n + p - 1) // p * p


def sha256_file(path: Path) -> str:
    h = hashlib.sha256()
    with path.open("rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def load_avb_module(avbtool_path: Path):
    parent = str(avbtool_path.parent)
    if parent not in sys.path:
        sys.path.insert(0, parent)
    import avbtool  # noqa: E402
    return avbtool


def parse_avb(avbtool_path: Path, img: Path):
    mod = load_avb_module(avbtool_path)
    footer, header, descs, _ = mod.Avb()._parse_image(mod.ImageHandler(str(img), read_only=True))
    return footer, header, descs


def run_avb(avbtool: Path, *args: str) -> str:
    res = subprocess.run([sys.executable, "-I", str(avbtool), *args], capture_output=True, text=True)
    if res.returncode != 0:
        raise RuntimeError(f"avbtool {args[0]} failed:\n{res.stderr}\n{res.stdout}")
    return res.stdout


def extract_props(descs) -> list[str]:
    return [f"{d.key}:{d.value.decode()}" for d in descs if type(d).__name__ == "AvbPropertyDescriptor"]


def desc_part_name(desc) -> str | None:
    return getattr(desc, "partition_name", None)


def det_salt(part_name: str, payload: Path) -> str:
    return hashlib.sha256(f"{part_name}:{sha256_file(payload)}".encode()).hexdigest()


def build_boot_img(
    base_boot: Path, kernel_lz4: Path, out_img: Path, avbtool: Path, sign_key: Path | None
) -> dict:
    base = base_boot.read_bytes()
    kernel = kernel_lz4.read_bytes()
    if base[:8] != b"ANDROID!":
        raise ValueError(f"{base_boot} is not an ANDROID! boot image")
    if kernel[:4] != b"\x02\x21\x4c\x18":
        raise ValueError(f"{kernel_lz4} is not LZ4-legacy compressed")
    ver = struct.unpack_from("<I", base, 40)[0]
    if ver != 4:
        raise ValueError(f"Expected boot header v4, got v{ver}")
    old_ksize, rsize = struct.unpack_from("<II", base, 8)
    sig_size = struct.unpack_from("<I", base, 1580)[0]
    rest_at = PAGE_4K + align(old_ksize, PAGE_4K)
    rest = base[rest_at : rest_at + align(rsize, PAGE_4K) + align(sig_size, PAGE_4K)]
    hdr = bytearray(base[:PAGE_4K])
    struct.pack_into("<I", hdr, 8, len(kernel))
    payload = bytes(hdr) + kernel + b"\0" * (align(len(kernel), PAGE_4K) - len(kernel)) + rest
    out_img.write_bytes(payload)

    _, header, descs = parse_avb(avbtool, base_boot)
    rollback = header.rollback_index
    props = extract_props(descs)
    args = [
        "add_hash_footer",
        "--image", str(out_img),
        "--partition_name", "boot",
        "--partition_size", str(len(base)),
        "--rollback_index", str(rollback),
        "--salt", det_salt("boot", out_img),
    ]
    if sign_key is not None:
        args += ["--algorithm", AVB_ALGO, "--key", str(sign_key)]
    for p in props:
        args += ["--prop", p]
    run_avb(avbtool, *args)

    _, new_hdr, new_descs = parse_avb(avbtool, out_img)
    new_props = extract_props(new_descs)
    if new_hdr.rollback_index != rollback or new_props != props:
        raise RuntimeError(f"boot AVB mismatch: {new_hdr.rollback_index}/{new_props} != {rollback}/{props}")
    assert out_img.stat().st_size == len(base)
    return {
        "size": out_img.stat().st_size,
        "sha256": sha256_file(out_img),
        "signed": sign_key is not None,
        "rollback": new_hdr.rollback_index,
        "props": new_props,
    }


def build_vendor_kernel_boot_img(
    base_vkb: Path, ramdisk_lz4: Path, dtb_img: Path, out_img: Path, avbtool: Path
) -> dict:
    base = base_vkb.read_bytes()
    ramdisk = ramdisk_lz4.read_bytes()
    dtb = dtb_img.read_bytes()
    if base[:8] != b"VNDRBOOT":
        raise ValueError(f"{base_vkb} is not a VNDRBOOT image")
    if ramdisk[:4] != b"\x02\x21\x4c\x18":
        raise ValueError(f"{ramdisk_lz4} is not LZ4-legacy compressed")
    if dtb[:4] != b"\xd0\x0d\xfe\xed":
        raise ValueError(f"{dtb_img} is not a valid DTB blob")

    hv, page_sz = struct.unpack_from("<II", base, 8)
    assert hv == 4, f"Expected vendor_boot v4, got v{hv}"
    old_rsz = struct.unpack_from("<I", base, 24)[0]
    hdr_sz, old_dtbsz = struct.unpack_from("<II", base, 2096)
    tbl_sz, tbl_cnt, tbl_ent_sz, bc_sz = struct.unpack_from("<4I", base, 2112)
    assert tbl_cnt == 1 and tbl_ent_sz == 108, f"Unexpected ramdisk table: cnt={tbl_cnt}, ent={tbl_ent_sz}"

    old_r_off = align(hdr_sz, page_sz)
    old_dtb_off = old_r_off + align(old_rsz, page_sz)
    old_tbl_off = old_dtb_off + align(old_dtbsz, page_sz)
    old_bc_off = old_tbl_off + align(tbl_sz, page_sz)

    hdr = bytearray(base[: align(hdr_sz, page_sz)])
    struct.pack_into("<I", hdr, 24, len(ramdisk))
    struct.pack_into("<I", hdr, 2100, len(dtb))

    tbl = bytearray(base[old_tbl_off : old_tbl_off + tbl_sz])
    struct.pack_into("<II", tbl, 0, len(ramdisk), 0)
    bc = base[old_bc_off : old_bc_off + bc_sz] if bc_sz else b""

    def pad(b: bytes) -> bytes:
        return b + (b"\0" * (align(len(b), page_sz) - len(b)))

    payload = bytes(hdr) + pad(ramdisk) + pad(dtb) + pad(bytes(tbl)) + (pad(bc) if bc else b"")
    out_img.write_bytes(payload)

    _, header, descs = parse_avb(avbtool, base_vkb)
    props = extract_props(descs)
    args = [
        "add_hash_footer",
        "--image", str(out_img),
        "--partition_name", "vendor_kernel_boot",
        "--partition_size", str(len(base)),
        "--rollback_index", str(header.rollback_index),
        "--salt", det_salt("vendor_kernel_boot", out_img),
    ]
    for p in props:
        args += ["--prop", p]
    run_avb(avbtool, *args)

    _, new_hdr, new_descs = parse_avb(avbtool, out_img)
    if new_hdr.rollback_index != header.rollback_index or extract_props(new_descs) != props:
        raise RuntimeError("vendor_kernel_boot AVB mismatch")
    assert out_img.stat().st_size == len(base)
    return {
        "size": out_img.stat().st_size,
        "sha256": sha256_file(out_img),
        "ramdisk_size": len(ramdisk),
        "dtb_size": len(dtb),
        "props": props,
    }


def build_dtbo_img(base_dtbo: Path, raw_dtbo: Path, out_img: Path, avbtool: Path) -> dict:
    raw = raw_dtbo.read_bytes()
    if raw[:4] != b"\xd7\xb7\xab\x1e":
        raise ValueError(f"{raw_dtbo} is not a DTBO image")
    ent_cnt = struct.unpack_from(">I", raw, 16)[0]
    assert ent_cnt == 24, f"Expected 24 DTBO entries, got {ent_cnt}"
    part_size = base_dtbo.stat().st_size
    out_img.write_bytes(raw)

    _, header, descs = parse_avb(avbtool, base_dtbo)
    props = extract_props(descs)
    args = [
        "add_hash_footer",
        "--image", str(out_img),
        "--partition_name", "dtbo",
        "--partition_size", str(part_size),
        "--rollback_index", str(header.rollback_index),
        "--salt", det_salt("dtbo", out_img),
    ]
    for p in props:
        args += ["--prop", p]
    run_avb(avbtool, *args)

    _, new_hdr, new_descs = parse_avb(avbtool, out_img)
    if new_hdr.rollback_index != header.rollback_index or extract_props(new_descs) != props:
        raise RuntimeError("dtbo AVB mismatch")
    assert out_img.stat().st_size == part_size
    return {"size": out_img.stat().st_size, "sha256": sha256_file(out_img), "entries": ent_cnt, "props": props}


def build_dlkm_img(part_name: str, base_dlkm: Path, raw_ext4: Path, out_img: Path, avbtool: Path) -> dict:
    data = raw_ext4.read_bytes()
    magic = struct.unpack_from("<H", data, 0x438)[0]
    if magic != EXT4_SUPER_MAGIC:
        raise ValueError(f"{raw_ext4} is not a valid EXT4 image (magic={magic:#x})")
    part_size = base_dlkm.stat().st_size
    shutil.copyfile(raw_ext4, out_img)

    _, header, descs = parse_avb(avbtool, base_dlkm)
    props = extract_props(descs)
    args = [
        "add_hashtree_footer",
        "--image", str(out_img),
        "--partition_name", part_name,
        "--partition_size", str(part_size),
        "--hash_algorithm", "sha256",
        "--do_not_generate_fec",
        "--rollback_index", str(header.rollback_index),
        "--salt", det_salt(part_name, out_img),
    ]
    for p in props:
        args += ["--prop", p]
    run_avb(avbtool, *args)
    assert out_img.stat().st_size == part_size
    return {"size": out_img.stat().st_size, "sha256": sha256_file(out_img), "ext4_size": len(data)}


def write_signed_vbmeta(
    avbtool: Path, out_path: Path, descriptors: list, key: Path, rollback: int, flags: int = 0
) -> None:
    mod = load_avb_module(avbtool)
    blob = mod.Avb()._generate_vbmeta_blob(
        AVB_ALGO, str(key), None, descriptors, None, None, rollback, flags, 0,
        None, None, None, None, None, None, None, None, None, None, 0,
    )
    out_path.write_bytes(bytes(blob) + b"\0" * (-len(blob) % PAGE_4K))


def rebuild_vbmeta_chain(
    avbtool: Path,
    ref_vbmeta: Path,
    ref_vbmeta_system: Path,
    out_dir: Path,
    sign_key: Path,
) -> dict:
    pubkey_path = out_dir / "avb_port.avbpubkey"
    run_avb(avbtool, "extract_public_key", "--key", str(sign_key), "--output", str(pubkey_path))
    pub = pubkey_path.read_bytes()
    pub_sha1 = hashlib.sha1(pub).hexdigest()
    pub_sha256 = hashlib.sha256(pub).hexdigest()

    # 1. vbmeta_system.img: preserve all live descriptors EXCEPT replace system_dlkm
    _, sys_hdr, sys_descs = parse_avb(avbtool, ref_vbmeta_system)
    new_sys = [d for d in sys_descs if desc_part_name(d) != "system_dlkm"]
    new_sys += [d for d in parse_avb(avbtool, out_dir / "system_dlkm.img")[2] if desc_part_name(d) == "system_dlkm"]
    vb_sys_out = out_dir / "vbmeta_system.img"
    write_signed_vbmeta(avbtool, vb_sys_out, new_sys, sign_key, sys_hdr.rollback_index, flags=0)

    # 2. vbmeta.img: preserve live vendor_boot, init_boot, vbmeta_vendor, props, chains;
    #    replace dtbo, vendor_kernel_boot, vendor_dlkm with our new ACK 7.3 descriptors
    _, top_hdr, top_descs = parse_avb(avbtool, ref_vbmeta)
    replaced = {"dtbo", "vendor_kernel_boot", "vendor_dlkm"}
    new_top = [d for d in top_descs if desc_part_name(d) not in replaced]
    for pname in ("dtbo", "vendor_kernel_boot", "vendor_dlkm"):
        new_top += [d for d in parse_avb(avbtool, out_dir / f"{pname}.img")[2] if desc_part_name(d) == pname]
    vb_top_out = out_dir / "vbmeta.img"
    write_signed_vbmeta(avbtool, vb_top_out, new_top, sign_key, top_hdr.rollback_index, flags=0)

    return {
        "pubkey_sha1": pub_sha1,
        "pubkey_sha256": pub_sha256,
        "vbmeta.img": {"size": vb_top_out.stat().st_size, "sha256": sha256_file(vb_top_out), "rollback": top_hdr.rollback_index},
        "vbmeta_system.img": {"size": vb_sys_out.stat().st_size, "sha256": sha256_file(vb_sys_out), "rollback": sys_hdr.rollback_index},
    }


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--pack-dir", type=Path, required=True, help="Downloaded panther-yaap-pack directory")
    ap.add_argument("--yaap-local", type=Path, required=True, help="Read-only YAAP .local directory")
    ap.add_argument("--ref-vbmeta", type=Path, default=None, help="Live vbmeta_a image (for signing)")
    ap.add_argument("--ref-vbmeta-system", type=Path, default=None, help="Live vbmeta_system_a image (for signing)")
    ap.add_argument("--sign-key", type=Path, default=None, help="RSA-4096 AVB signing key (.pem)")
    ap.add_argument("--avbtool", type=Path, default=None, help="Path to avbtool.py")
    ap.add_argument("--out", type=Path, required=True, help="Output directory for flashable images")
    args = ap.parse_args()

    yaap_local = args.yaap_local.resolve()
    out_dir = args.out.resolve()
    if out_dir == yaap_local or out_dir.is_relative_to(yaap_local) or yaap_local.is_relative_to(out_dir):
        raise SystemExit(f"Refusing to write inside/overlapping --yaap-local: {out_dir}")

    avbtool = (args.avbtool or (yaap_local.parent / ".tools/avb/avbtool.py")).resolve()
    if not avbtool.is_file():
        raise SystemExit(f"avbtool.py not found at {avbtool}")

    pack = args.pack_dir.resolve()
    manifest_in = json.loads((pack / "manifest.json").read_text())
    for fname, meta in manifest_in["files"].items():
        p = pack / fname
        if not p.is_file() or sha256_file(p) != meta["sha256"]:
            raise SystemExit(f"Pack integrity check failed for {fname}")

    out_dir.mkdir(parents=True, exist_ok=True)
    yaap_base = yaap_local / "yaap_base"
    avb_unchanged = yaap_local / "avb_unchanged"

    result: dict = {
        "kernel_release": manifest_in["kernel_release"],
        "vermagic": manifest_in["vermagic"],
        "images": {
            "boot.img": build_boot_img(
                yaap_base / "boot.img", pack / "Image.lz4", out_dir / "boot.img", avbtool, args.sign_key
            ),
            "vendor_kernel_boot.img": build_vendor_kernel_boot_img(
                yaap_base / "vendor_kernel_boot.img",
                pack / "vendor_kernel_boot.ramdisk.lz4",
                pack / "dtb.img",
                out_dir / "vendor_kernel_boot.img",
                avbtool,
            ),
            "dtbo.img": build_dtbo_img(yaap_base / "dtbo.img", pack / "dtbo.raw.img", out_dir / "dtbo.img", avbtool),
            "vendor_dlkm.img": build_dlkm_img(
                "vendor_dlkm", avb_unchanged / "vendor_dlkm.img", pack / "vendor_dlkm.raw.img", out_dir / "vendor_dlkm.img", avbtool
            ),
            "system_dlkm.img": build_dlkm_img(
                "system_dlkm", avb_unchanged / "system_dlkm.img", pack / "system_dlkm.raw.img", out_dir / "system_dlkm.img", avbtool
            ),
        },
    }

    if args.sign_key and args.ref_vbmeta and args.ref_vbmeta_system:
        result["avb_chain"] = rebuild_vbmeta_chain(
            avbtool, args.ref_vbmeta, args.ref_vbmeta_system, out_dir, args.sign_key
        )

    (out_dir / "flash-manifest.json").write_text(json.dumps(result, indent=2) + "\n")
    print(json.dumps(result, indent=2))
    print("\nVerified flashable images written to:", out_dir)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
