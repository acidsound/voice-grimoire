"""Build the checked-in v2.4 core and bundle the existing W8A32 base and Mix24 adapter."""

from __future__ import annotations

import argparse
import struct
import subprocess
import sys

import brotli
import torch
from common24 import CXX, HERE, ROOT, W8, WEIGHT, engine, new_bytes, read, save, sha
from model24 import DIM, NF, Mix24

sys.path.insert(0, str(CXX.parent))
from build_wasm import make_custom_section

SRC = HERE / "wasm/tts_v24_core.cpp"
# Keep prior pilot, short_tail, and tail_guard binaries intact under their own directories.
OUT = SRC.parent / "tail_aligned"
SDK = ROOT / ".cache/wasi-sdk/wasi-sdk-35.0-x86_64-windows"
SYS = SDK / "share/wasi-sysroot"
CORE = OUT / "tts_v24_code_only.wasm"
RESULT = OUT / "tts_v24_w8a32_simd128.wasm"


def compile_core():
    runtime = next((SDK / "lib/clang").glob("*/lib/wasm32-unknown-wasip1/libclang_rt.builtins.a"))
    dest = HERE / "tmp/tail_aligned.wasm"
    cmd = [
        str(SDK / "bin/clang++.exe"),
        "--target=wasm32-wasip1",
        f"--sysroot={SYS}",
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
        f"-I{CXX.parent}",
        str(SRC),
        str(SYS / "lib/wasm32-wasip1/libc.a"),
        str(runtime),
        "-o",
        str(dest),
    ]
    subprocess.run(cmd, check=True, cwd=HERE)
    new_bytes(CORE, dest.read_bytes())
    print("Built", CORE, CORE.stat().st_size)


def bundle():
    torch.set_num_threads(2)
    m = Mix24(engine("cpu")).load_adapter()
    assert read(HERE / "training.json")["adapter_sha256"] == sha(WEIGHT)
    packed = (m.theta * m.scales).detach().numpy().astype("<f4")
    assert packed.shape == (NF, DIM) == (20, 2384)
    appendix = struct.pack("<8sII", b"KTTSM24A", NF, DIM) + packed.tobytes()
    payload = W8.read_bytes() + appendix
    wasm = CORE.read_bytes() + make_custom_section("ktts_weights_v23", payload)
    new_bytes(RESULT, wasm)
    print("WASM ready", RESULT, len(wasm), flush=True)
    compressed = brotli.compress(wasm, quality=11)
    assert brotli.decompress(compressed) == wasm
    new_bytes(RESULT.with_suffix(".wasm.br"), compressed)
    stats = dict(
        file=RESULT.name,
        base_sha256=sha(W8),
        wasm_sha256=sha(RESULT),
        adapter_sha256=sha(WEIGHT),
        new_coefficients=m.theta.numel(),
        adapter_bytes=len(appendix),
        bytes=len(wasm),
        brotli_bytes=len(compressed),
        section="ktts_weights_v23",
        pitch_api="ktts_set_pitch_control(float32[4] pointer or 0 for linked pitch, semitone shift)",
    )
    save(OUT / "build.json", stats)
    print(stats)


if __name__ == "__main__":
    p = argparse.ArgumentParser()
    mode = p.add_mutually_exclusive_group()
    mode.add_argument("--compile-only", action="store_true")
    mode.add_argument("--pack-only", action="store_true")
    args = p.parse_args()
    if not args.pack_only:
        compile_core()
    if not args.compile_only:
        bundle()
