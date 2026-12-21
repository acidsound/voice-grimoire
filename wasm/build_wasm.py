"""Build single .wasm with SIMD128 C++ core + embedded weights_w8a32.bin custom section."""
from __future__ import annotations

import gzip
import json
import subprocess
import sys
from pathlib import Path

import brotli

ROOT = Path(r"G:\appWrk\acidsound\tts")
WASI_SDK = ROOT / ".cache/wasi-sdk/wasi-sdk-35.0-x86_64-windows"
CLANGXX = WASI_SDK / "bin/clang++.exe"
SYSROOT = WASI_SDK / "share/wasi-sysroot"
LIBC = SYSROOT / "lib/wasm32-wasip1/libc.a"
BUILTINS = next((WASI_SDK / "lib/clang").glob("*/lib/wasm32-wasip1/libclang_rt.builtins.a"), None)
WASM_DIR = ROOT / "wasm"
WEIGHTS_BIN = ROOT / "releases/v23-wasm-ready-20261222/weights_w8a32.bin"

CORE_WASM = WASM_DIR / "tts_v23_code_only.wasm"
BUNDLE_WASM = WASM_DIR / "tts_v23_w8a32_simd128.wasm"
SECTION_NAME = "ktts_weights_v23"


def encode_uleb128(n: int) -> bytes:
    out = bytearray()
    while True:
        b = n & 0x7F
        n >>= 7
        if n:
            out.append(b | 0x80)
        else:
            out.append(b)
            break
    return bytes(out)


def make_custom_section(name: str, payload: bytes) -> bytes:
    name_bytes = name.encode("utf-8")
    body = encode_uleb128(len(name_bytes)) + name_bytes + payload
    return b"\x00" + encode_uleb128(len(body)) + body


def main():
    cmd = [
        str(CLANGXX),
        "--target=wasm32-wasip1",
        f"--sysroot={SYSROOT}",
        "-O3",
        "-msimd128",
        "-std=c++17",
        "-fno-exceptions",
        "-fno-rtti",
        "-fno-threadsafe-statics",
        "-nostdlib",
        "-Wl,--no-entry",
        "-Wl,--export-dynamic",
        "-Wl,--gc-sections",
        "-Wl,--strip-all",
        "-Wl,--initial-memory=4194304",
        "-Wl,--max-memory=268435456",
        f"-I{WASM_DIR}",
        str(WASM_DIR / "tts_v23_core.cpp"),
        str(LIBC),
        *([str(BUILTINS)] if BUILTINS else []),
        "-o",
        str(CORE_WASM),
    ]
    print("Compiling:", " ".join(cmd))
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.stdout:
        print(r.stdout)
    if r.stderr:
        print(r.stderr, file=sys.stderr)
    if r.returncode != 0:
        raise SystemExit(r.returncode)

    code_bytes = CORE_WASM.read_bytes()
    assert code_bytes[:4] == b"\x00asm", "Invalid WASM magic"
    weights_bytes = WEIGHTS_BIN.read_bytes()
    custom_sec = make_custom_section(SECTION_NAME, weights_bytes)
    bundle_bytes = code_bytes + custom_sec
    BUNDLE_WASM.write_bytes(bundle_bytes)

    gz = gzip.compress(bundle_bytes, compresslevel=9)
    br = brotli.compress(bundle_bytes, quality=11)
    stats = {
        "code_only_bytes": len(code_bytes),
        "weights_bytes": len(weights_bytes),
        "custom_section_name": SECTION_NAME,
        "bundle_raw_bytes": len(bundle_bytes),
        "bundle_raw_mb": len(bundle_bytes) / 1e6,
        "bundle_gzip9_bytes": len(gz),
        "bundle_gzip9_mb": len(gz) / 1e6,
        "bundle_brotli11_bytes": len(br),
        "bundle_brotli11_mb": len(br) / 1e6,
    }
    (WASM_DIR / "wasm_build_stats.json").write_text(
        json.dumps(stats, indent=2) + "\n", encoding="utf-8"
    )
    print(json.dumps(stats, indent=2))


if __name__ == "__main__":
    main()
