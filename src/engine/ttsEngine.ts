// TODO: load compiled .wasm & bind Int32Array tokens + Float32Array[4] weights
// Drop-in replacement guide:
// 1. Place compiled inference artifact (e.g., /public/tts_engine.wasm + vocab/g2p table).
// 2. Replace `defaultTTSEngine` export with `new WasmTTSEngine(wasmInstance)`.
// 3. Pass `Int32Array` phoneme/token IDs from the real Korean G2P `preprocess(text)`
//    alongside the normalized `Float32Array[4]` speaker vector and `durationScale`.

import {
  SAMPLE_RATE,
  encodeWavBytes,
  normalizeVoiceWeights,
  preprocessKoreanText,
  synthesizeMockPcm,
  type PreprocessResult,
  type RawWeights,
} from './ttsCore';

export { normalizeVoiceWeights, SAMPLE_RATE };
export type { RawWeights, PreprocessResult };

export interface SynthesizeRequest {
  text: string;
  weights: Float32Array;
  durationScale: number;
  onChunk?: (pcm: Float32Array) => void;
}

export interface SynthesizeResult {
  pcm: Float32Array;
  latencyMs: number;
  totalMs: number;
}

export interface TTSEngine {
  mode: 'mock' | 'wasm';
  sampleRate: number;
  synthesize(req: SynthesizeRequest): Promise<SynthesizeResult>;
  preprocess(text: string): { clauses: string[]; note: string };
}

/**
 * Web Audio compatible mock TTS engine for frontend verification before .wasm integration.
 * Emits 24 kHz harmonic speech-cadence PCM shaped by the 4-speaker blend vector.
 */
export class MockTTSEngine implements TTSEngine {
  readonly mode: 'mock' = 'mock';
  readonly sampleRate: number = SAMPLE_RATE;

  preprocess(text: string): { clauses: string[]; note: string } {
    const result = preprocessKoreanText(text);
    return { clauses: result.clauses, note: result.note };
  }

  async synthesize(req: SynthesizeRequest): Promise<SynthesizeResult> {
    const start = typeof performance !== 'undefined' ? performance.now() : Date.now();
    const normWeights = normalizeVoiceWeights([
      req.weights[0],
      req.weights[1],
      req.weights[2],
      req.weights[3],
    ]);

    // Yield one short frame to mimic asynchronous inference startup latency
    await new Promise<void>((resolve) => setTimeout(resolve, 65));

    const firstChunkAt = typeof performance !== 'undefined' ? performance.now() : Date.now();
    const pcm = synthesizeMockPcm(req.text, normWeights, req.durationScale, this.sampleRate);

    if (req.onChunk && pcm.length > 0) {
      const chunkSize = Math.floor(this.sampleRate * 0.25);
      for (let offset = 0; offset < pcm.length; offset += chunkSize) {
        req.onChunk(pcm.subarray(offset, Math.min(pcm.length, offset + chunkSize)));
      }
    }

    const doneAt = typeof performance !== 'undefined' ? performance.now() : Date.now();
    return {
      pcm,
      latencyMs: Math.max(1, Math.round(firstChunkAt - start)),
      totalMs: Math.max(1, Math.round(doneAt - start)),
    };
  }
}

/**
 * Encodes a 24 kHz Float32 PCM buffer as a downloadable `.wav` Blob.
 */
export function encodeWavBlob(pcm: Float32Array, sampleRate = SAMPLE_RATE): Blob {
  const bytes = encodeWavBytes(pcm, sampleRate);
  const copy = new ArrayBuffer(bytes.byteLength);
  new Uint8Array(copy).set(bytes);
  return new Blob([copy], { type: 'audio/wav' });
}

// TODO: swap MockTTSEngine with WasmTTSEngine once compiled .wasm binary is ready
export const defaultTTSEngine: TTSEngine = new MockTTSEngine();
