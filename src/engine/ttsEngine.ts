import {
  SAMPLE_RATE,
  encodeWavBytes,
  normalizeVoiceWeights,
  preprocessKoreanText,
  synthesizeMockPcm,
  type PreprocessResult,
  type RawWeights,
} from './ttsCore';
import { prepareV23Clauses } from './koreanG2p';

export { normalizeVoiceWeights, SAMPLE_RATE };
export type { RawWeights, PreprocessResult };

export interface SynthesizeRequest {
  text: string;
  weights: Float32Array;
  durationScale: number;
  pitchWeights?: Float32Array;
  pitchSemitones?: number;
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
  warmup?: () => Promise<void>;
  synthesize(req: SynthesizeRequest): Promise<SynthesizeResult>;
  preprocess(text: string): { clauses: string[]; note: string };
}

/**
 * Web Audio compatible mock TTS engine (preserved as fallback if WASM SIMD128 is unavailable).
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
 * Inline Blob Web Worker source for single-threaded WASM SIMD128 TTS inference.
 * Zero external worker file paths, zero SharedArrayBuffer / COOP-COEP dependencies:
 * compatible with GitHub Pages, local static servers, and single-HTML deployments.
 */
const INLINE_WASM_WORKER_SOURCE = `
let ex = null;
let idsPtr = 0;
let wPtr = 0;
let pwPtr = 0;
let chunkPtr = 0;
const MAX_IDS = 1024;
const CHUNK_CAP = 16384;
const CLAUSE_PAUSE_SAMPLES = 2880; // 120 ms at 24 kHz

async function initEngine(wasmUrl, wasmBytes) {
  if (ex) return { compileMs: 0, initMs: 0, cached: true };
  const t0 = performance.now();
  let buf = wasmBytes;
  if (!buf) {
    const resp = await fetch(wasmUrl);
    if (!resp.ok) throw new Error('WASM fetch failed: HTTP ' + resp.status);
    buf = await resp.arrayBuffer();
  }
  const mod = await WebAssembly.compile(buf);
  const sections = WebAssembly.Module.customSections(mod, 'ktts_weights_v23');
  if (!sections || sections.length === 0) {
    throw new Error('Missing custom section ktts_weights_v23 in .wasm');
  }
  const instance = await WebAssembly.instantiate(mod, {});
  const exports = instance.exports;
  const tCompile = performance.now();

  const weights = new Uint8Array(sections[0]);
  const binPtr = exports.ktts_alloc(weights.byteLength);
  if (!binPtr) throw new Error('Failed to allocate WASM memory for weights');
  new Uint8Array(exports.memory.buffer, binPtr, weights.byteLength).set(weights);

  const rc = exports.ktts_init(binPtr, weights.byteLength);
  if (rc !== 0) throw new Error('ktts_init returned error ' + rc);

  idsPtr = exports.ktts_alloc(MAX_IDS * 4);
  wPtr = exports.ktts_alloc(16);
  pwPtr = exports.ktts_alloc(16);
  chunkPtr = exports.ktts_alloc(CHUNK_CAP * 4);
  ex = exports;

  const tInit = performance.now();
  return {
    compileMs: tCompile - t0,
    initMs: tInit - tCompile,
    weightsBytes: weights.byteLength,
  };
}

self.onmessage = async (ev) => {
  const msg = ev.data;
  try {
    if (msg.type === 'init') {
      const info = await initEngine(msg.wasmUrl, msg.wasmBytes);
      self.postMessage({ type: 'ready', ...info });
      return;
    }
    if (msg.type === 'synthesize') {
      if (!ex) {
        await initEngine(msg.wasmUrl, msg.wasmBytes);
      }
      const { id, clauses, weights, durationScale, tailFrames, firstC, pitchWeights, pitchSemitones } = msg;
      const tStart = performance.now();
      let firstLatencyMs = -1;
      let totalSamples = 0;

      new Float32Array(ex.memory.buffer, wPtr, 4).set(weights);
      if (typeof ex.ktts_set_pitch_control === 'function') {
        const shift = typeof pitchSemitones === 'number' && Number.isFinite(pitchSemitones) ? pitchSemitones : 0;
        if (pitchWeights && pitchWeights.length === 4) {
          new Float32Array(ex.memory.buffer, pwPtr, 4).set(pitchWeights);
          ex.ktts_set_pitch_control(pwPtr, shift);
        } else {
          ex.ktts_set_pitch_control(0, shift);
        }
      }

      for (let cIdx = 0; cIdx < clauses.length; cIdx++) {
        const ids = clauses[cIdx];
        if (!ids || ids.length < 2) continue;
        const nIds = Math.min(ids.length, MAX_IDS);
        new Int32Array(ex.memory.buffer, idsPtr, nIds).set(ids.subarray ? ids.subarray(0, nIds) : ids.slice(0, nIds));

        const expected = ex.ktts_start_utterance(idsPtr, nIds, wPtr, durationScale, tailFrames, 1);
        if (expected <= 0) continue;

        let isFirstOfClause = true;
        while (true) {
          const stepFrames = isFirstOfClause ? (firstC + 14) : 12;
          isFirstOfClause = false;
          const n = ex.ktts_step_chunk(stepFrames, chunkPtr, 1);
          if (n <= 0) break;
          const out = new Float32Array(n);
          out.set(new Float32Array(ex.memory.buffer, chunkPtr, n));
          if (firstLatencyMs < 0) {
            firstLatencyMs = performance.now() - tStart;
          }
          totalSamples += n;
          self.postMessage({ type: 'chunk', id, pcm: out }, [out.buffer]);
        }

        if (cIdx + 1 < clauses.length) {
          const pause = new Float32Array(CLAUSE_PAUSE_SAMPLES);
          totalSamples += CLAUSE_PAUSE_SAMPLES;
          self.postMessage({ type: 'chunk', id, pcm: pause }, [pause.buffer]);
        }
      }

      const totalMs = performance.now() - tStart;
      self.postMessage({
        type: 'done',
        id,
        latencyMs: firstLatencyMs >= 0 ? firstLatencyMs : totalMs,
        totalMs,
        totalSamples,
      });
    }
  } catch (err) {
    self.postMessage({
      type: 'error',
      id: msg && msg.id,
      message: err && err.message ? err.message : String(err),
    });
  }
};
`;

interface PendingJob {
  chunks: Float32Array[];
  onChunk?: (pcm: Float32Array) => void;
  resolve: (res: SynthesizeResult) => void;
  reject: (err: Error) => void;
}

/**
 * Single-threaded WASM SIMD128 Korean TTS v2.3 Engine running inside an inline Blob Web Worker.
 * Fetches a single self-contained `.wasm` (code + embedded W8A32 weights custom section).
 * Automatically falls back to MockTTSEngine if WebAssembly SIMD128 or Worker is unavailable.
 */
export class WasmTTSEngine implements TTSEngine {
  mode: 'wasm' | 'mock' = 'wasm';
  readonly sampleRate: number = SAMPLE_RATE;

  private readonly wasmPath: string;
  private readonly fallback = new MockTTSEngine();
  private worker: Worker | null = null;
  private workerBlobUrl: string | null = null;
  private readyPromise: Promise<void> | null = null;
  private failed = false;
  private nextJobId = 1;
  private jobs = new Map<number, PendingJob>();

  constructor(wasmPath = './tts_v24_w8a32_simd128.wasm?v=24.3') {
    this.wasmPath = wasmPath;
  }

  private resolveAbsoluteWasmUrl(): string {
    if (typeof window !== 'undefined' && window.location) {
      return new URL(this.wasmPath, window.location.href).href;
    }
    return this.wasmPath;
  }

  preprocess(text: string): { clauses: string[]; note: string } {
    const { normalized, clauses } = prepareV23Clauses(text);
    const totalTokens = clauses.reduce((acc, c) => acc + c.ids.length, 0);
    return {
      clauses: clauses.map((c) => c.text),
      note:
        clauses.length > 0
          ? `한국어 G2P 및 숫자·단위 정규화 완료 (${clauses.length}절 · 총 ${totalTokens}토큰, 75토큰 초과 자동 절 분할 · 문장부호 슬롯 1/2/5/6 적용). 정규화: "${normalized}"`
          : '입력된 대사가 없습니다.',
    };
  }

  private ensureWorker(): Promise<void> {
    if (this.failed) return Promise.reject(new Error('WASM engine previously failed'));
    if (this.readyPromise) return this.readyPromise;

    if (typeof Worker === 'undefined' || typeof WebAssembly === 'undefined' || typeof Blob === 'undefined') {
      this.failed = true;
      this.mode = 'mock';
      return Promise.reject(new Error('WebAssembly or Web Worker unavailable'));
    }

    this.readyPromise = new Promise<void>((resolve, reject) => {
      try {
        const blob = new Blob([INLINE_WASM_WORKER_SOURCE], { type: 'application/javascript' });
        this.workerBlobUrl = URL.createObjectURL(blob);
        const worker = new Worker(this.workerBlobUrl);
        this.worker = worker;

        let settled = false;
        worker.onmessage = (ev: MessageEvent) => {
          const msg = ev.data;
          if (msg.type === 'ready') {
            if (!settled) {
              settled = true;
              resolve();
            }
            return;
          }
          if (msg.type === 'chunk') {
            const job = this.jobs.get(msg.id);
            if (job) {
              const pcm = msg.pcm as Float32Array;
              job.chunks.push(pcm);
              if (job.onChunk) job.onChunk(pcm);
            }
            return;
          }
          if (msg.type === 'done') {
            const job = this.jobs.get(msg.id);
            if (job) {
              this.jobs.delete(msg.id);
              const totalLen = job.chunks.reduce((acc, c) => acc + c.length, 0);
              const joined = new Float32Array(totalLen);
              let off = 0;
              for (const c of job.chunks) {
                joined.set(c, off);
                off += c.length;
              }
              job.resolve({
                pcm: joined,
                latencyMs: Math.max(1, Math.round(msg.latencyMs)),
                totalMs: Math.max(1, Math.round(msg.totalMs)),
              });
            }
            return;
          }
          if (msg.type === 'error') {
            const err = new Error(msg.message || 'WASM inference error');
            if (!settled) {
              settled = true;
              this.failed = true;
              this.mode = 'mock';
              reject(err);
            }
            if (typeof msg.id === 'number') {
              const job = this.jobs.get(msg.id);
              if (job) {
                this.jobs.delete(msg.id);
                job.reject(err);
              }
            }
          }
        };

        worker.onerror = (e) => {
          const err = new Error(e.message || 'WASM Worker runtime error');
          if (!settled) {
            settled = true;
            this.failed = true;
            this.mode = 'mock';
            reject(err);
          }
          for (const [, job] of this.jobs) job.reject(err);
          this.jobs.clear();
        };

        worker.postMessage({ type: 'init', wasmUrl: this.resolveAbsoluteWasmUrl() });
      } catch (err) {
        this.failed = true;
        this.mode = 'mock';
        reject(err instanceof Error ? err : new Error(String(err)));
      }
    });

    return this.readyPromise;
  }

  async warmup(): Promise<void> {
    try {
      await this.ensureWorker();
    } catch {
      // Fallback to MockTTSEngine gracefully on unsupported environments
    }
  }

  async synthesize(req: SynthesizeRequest): Promise<SynthesizeResult> {
    try {
      await this.ensureWorker();
    } catch {
      return this.fallback.synthesize(req);
    }

    const { clauses } = prepareV23Clauses(req.text);
    if (clauses.length === 0) {
      throw new Error('합성할 한글 대사를 입력해 주세요.');
    }

    const normWeights = normalizeVoiceWeights([
      req.weights[0],
      req.weights[1],
      req.weights[2],
      req.weights[3],
    ]);
    const clampedScale = Math.min(2.0, Math.max(0.5, Number.isFinite(req.durationScale) ? req.durationScale : 1.1));
    const id = this.nextJobId++;

    return new Promise<SynthesizeResult>((resolve, reject) => {
      this.jobs.set(id, {
        chunks: [],
        onChunk: req.onChunk,
        resolve,
        reject,
      });
      this.worker!.postMessage({
        type: 'synthesize',
        id,
        clauses: clauses.map((c) => c.ids),
        weights: normWeights,
        durationScale: clampedScale,
        tailFrames: 16,
        firstC: 4,
        pitchWeights: req.pitchWeights
          ? normalizeVoiceWeights([
              req.pitchWeights[0],
              req.pitchWeights[1],
              req.pitchWeights[2],
              req.pitchWeights[3],
            ])
          : null,
        pitchSemitones: req.pitchSemitones ?? 0,
      });
    });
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

export const defaultTTSEngine: TTSEngine = new WasmTTSEngine();
