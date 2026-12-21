"""Compile a separate WASM pilot. Preserve the v2.3 Web Worker ABI and custom section."""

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

OUT = HERE / "wasm"
SDK = ROOT / ".cache/wasi-sdk/wasi-sdk-35.0-x86_64-windows"
SYS = SDK / "share/wasi-sysroot"
SRC = OUT / "tts_v24_core.cpp"
CORE = OUT / "tts_v24_code_only.wasm"
RESULT = OUT / "tts_v24_w8a32_simd128.wasm"


def edit(text, old, new):
    assert text.count(old) == 1, old
    return text.replace(old, new)


def compile_core():
    t = CXX.read_text(encoding="utf8")
    t = edit(t, "Korean TTS v2.3 +", "Korean TTS v2.4 +")
    t = edit(
        t,
        "Student v2.3 with 3-way 4-speaker linear interpolation (speaker_emb, voice_vec->FiLM, log-F0 mu/sd)",
        "v2.4 gated residuals on post-tanh FiLM and embedding, independent pitch control",
    )
    t = edit(t, "static ActiveUtterance g_utt;", 'static ActiveUtterance g_utt;\n#include "mix24.h"')
    t = edit(t, "bin_size != KTTS_BIN_SIZE", "bin_size != KTTS_BIN_SIZE + MIX_BYTES")
    t = edit(
        t,
        "    g_initialized = true;",
        "    if (!init_mix24(bin+KTTS_BIN_SIZE)) return -24;\n    g_initialized = true;",
    )
    t = edit(
        t,
        "    // 1. Encoder: embedding(ids)",
        "    const float* pw = g_pitch_override ? g_pitch_mix : w;\n    // 1. Encoder: embedding(ids)",
    )
    t = edit(t, "c[16 + s] = w[s]", "c[16 + s] = pw[s]")
    for name in ("means", "stds"):
        t = edit(t, "w[s] * g_student." + name, "pw[s] * g_student." + name)
    t = edit(t, "float loghz = mu + z[t] * sd;", "float loghz = mu + z[t] * sd + g_pitch_offset;")
    t = edit(
        t,
        "    // 7. PitchCondition + Decoder input",
        """    bool mixed = w[0]<1.f && w[1]<1.f && w[2]<1.f && w[3]<1.f;
    float film_mix[2048], detail[80];
    if (mixed) adapt_mix24(w,spk_vec,film_mix,detail);
    // 7. PitchCondition + Decoder input""",
    )
    t = edit(
        t,
        "        float u = clampf(z[t]",
        "        if (mixed) for(int c=0;c<80;++c) pb[c]*=detail[c];\n        float u = clampf(z[t]",
    )
    t = edit(t, "film_out[c] = dot_f32(cond,", "film_out[c] = mixed ? film_mix[l*512+c] : dot_f32(cond,")
    t = edit(
        t,
        "    // 6. Three-way simultaneous 4-speaker linear interpolation:\n    //    (1) speaker_embedding  (2) voice_vector -> voice_encoder -> tanh -> FiLM  (3) log-F0 mu/sd",
        "    // 6. Voice embedding and pitch controls. Retain legacy FiLM for exact single-speaker parity.",
    )
    new_bytes(SRC, t.encode())
    runtime = next((SDK / "lib/clang").glob("*/lib/wasm32-unknown-wasip1/libclang_rt.builtins.a"))
    dest = HERE / "tmp/compiled.wasm"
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
    print("WASM ready", len(wasm), flush=True)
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
    p.add_argument("--compile-only", action="store_true")
    p.add_argument("--pack-only", action="store_true")
    args = p.parse_args()
    if not args.pack_only:
        compile_core()
    if not args.compile_only:
        bundle()
