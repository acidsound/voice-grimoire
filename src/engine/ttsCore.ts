/**
 * Pure voice-weight math, Korean clause preprocessing, mock PCM synthesis,
 * and RIFF/WAVE encoding helpers (zero DOM / AudioContext dependencies).
 */

export type RawWeights = [number, number, number, number];

export interface PreprocessResult {
  clauses: string[];
  punctuationCounts: {
    comma: number;
    period: number;
    question: number;
    exclamation: number;
  };
  note: string;
}

export interface WeightedVoiceProfile {
  baseFreqHz: number;
  formantShift: number;
  warmth: number;
  vibratoDepthHz: number;
  energy: number;
}

export const SAMPLE_RATE = 24000;

/**
 * Fixed speaker acoustic baselines ordered strictly by checkpoint ID:
 * 0: voice4_adventurer (energetic young male)
 * 1: voice5_scholar    (calm mature adult female)
 * 2: voice1_guide      (bright high-pitched youthful female)
 * 3: voice7_wizard     (deep resonant bass)
 */
const SPEAKER_BASELINES: readonly WeightedVoiceProfile[] = [
  { baseFreqHz: 185, formantShift: 1.04, warmth: 0.48, vibratoDepthHz: 3.2, energy: 0.92 },
  { baseFreqHz: 220, formantShift: 1.14, warmth: 0.68, vibratoDepthHz: 2.0, energy: 0.78 },
  { baseFreqHz: 295, formantShift: 1.32, warmth: 0.42, vibratoDepthHz: 3.6, energy: 0.90 },
  { baseFreqHz: 108, formantShift: 0.84, warmth: 0.84, vibratoDepthHz: 2.2, energy: 0.84 },
];

/**
 * Normalizes a 4-element raw speaker weight tuple into a unit-sum Float32Array.
 * Negative or non-finite values are clamped to 0.
 * If all values are 0, falls back to [0, 1, 0, 0] (scholar baseline).
 */
export function normalizeVoiceWeights(raw: RawWeights): Float32Array {
  const sanitized = new Float32Array(4);
  let sum = 0;

  for (let i = 0; i < 4; i++) {
    const v = raw[i];
    const clamped = Number.isFinite(v) && v > 0 ? v : 0;
    sanitized[i] = clamped;
    sum += clamped;
  }

  if (sum <= 1e-8) {
    return new Float32Array([0, 1, 0, 0]);
  }

  for (let i = 0; i < 4; i++) {
    sanitized[i] = sanitized[i] / sum;
  }

  return sanitized;
}

/**
 * Computes bilinear weights from a normalized 2D pad coordinate (x, y in [0, 1]).
 * Corner layout (indices in returned w = [w0, w1, w2, w3] remain fixed):
 *   Top-Left  (0, 0) -> speaker 0 (모험가 · 남·밝음)
 *   Top-Right (1, 0) -> speaker 3 (마법사 · 남·침착)
 *   Bot-Left  (0, 1) -> speaker 2 (안내자 · 여·밝음)
 *   Bot-Right (1, 1) -> speaker 1 (학자   · 여·침착)
 * Axes: X = 밝음(0) ↔ 침착(1), Y = 남성(0) ↔ 여성(1).
 */
export function bilinearWeightsFromPad(x: number, y: number): RawWeights {
  const cx = Math.min(1, Math.max(0, Number.isFinite(x) ? x : 0.5));
  const cy = Math.min(1, Math.max(0, Number.isFinite(y) ? y : 0.5));

  const w0 = (1 - cx) * (1 - cy); // TL: 모험가 (ID 0)
  const w3 = cx * (1 - cy);       // TR: 마법사 (ID 3)
  const w2 = (1 - cx) * cy;       // BL: 안내자 (ID 2)
  const w1 = cx * cy;             // BR: 학자   (ID 1)

  return [
    roundWeight(w0),
    roundWeight(w1),
    roundWeight(w2),
    roundWeight(w3),
  ];
}

/**
 * Projects any normalized 4-weight vector back onto the 2D pad coordinates.
 *   x = w1 + w3 (right side = 침착: 학자/마법사)
 *   y = w1 + w2 (bottom side = 여성: 학자/안내자)
 */
export function padPositionFromWeights(weights: Float32Array | RawWeights): { x: number; y: number } {
  const norm = normalizeVoiceWeights([weights[0], weights[1], weights[2], weights[3]]);
  return {
    x: Math.min(1, Math.max(0, norm[1] + norm[3])),
    y: Math.min(1, Math.max(0, norm[1] + norm[2])),
  };
}

/**
 * Checks whether two raw weight tuples normalize to the same voice blend.
 */
export function weightsMatch(a: RawWeights, b: RawWeights, epsilon = 0.015): boolean {
  const na = normalizeVoiceWeights(a);
  const nb = normalizeVoiceWeights(b);
  for (let i = 0; i < 4; i++) {
    if (Math.abs(na[i] - nb[i]) > epsilon) return false;
  }
  return true;
}

export function roundWeight(val: number): number {
  return Math.round(val * 100) / 100;
}

/**
 * Splits Korean text into clauses while preserving sentence punctuation (, . ? !).
 * Future Korean G2P / number-to-Hangul reading module will plug in before tokenization.
 */
export function preprocessKoreanText(text: string): PreprocessResult {
  const trimmed = text.replace(/\s+/g, ' ').trim();
  if (!trimmed) {
    return {
      clauses: [],
      punctuationCounts: { comma: 0, period: 0, question: 0, exclamation: 0 },
      note: '입력된 대사가 없습니다. 추후 한국어 G2P·숫자 읽기 전처리기가 이 단계에 연결됩니다.',
    };
  }

  // Split right after punctuation clusters (, . ? ! …) while preserving them inside each clause.
  const rawClauses = trimmed
    .split(/(?<=[,.?!…]+)\s+/)
    .map((part) => part.trim())
    .filter(Boolean);

  const punctuationCounts = {
    comma: (trimmed.match(/,/g) ?? []).length,
    period: (trimmed.match(/\./g) ?? []).length,
    question: (trimmed.match(/\?/g) ?? []).length,
    exclamation: (trimmed.match(/!/g) ?? []).length,
  };

  const hasDigits = /\d/.test(trimmed);
  const digitHint = hasDigits
    ? ' 숫자 토큰이 감지되었습니다 (추후 숫자→한글 변환 모듈 연결 대상).'
    : '';

  return {
    clauses: rawClauses.length > 0 ? rawClauses : [trimmed],
    punctuationCounts,
    note: `절 분할 및 문장부호(, . ? !) 보존 모의 처리 완료.${digitHint} 추후 한국어 G2P/숫자 읽기 모듈이 이 어댑터에 연결됩니다.`,
  };
}

/**
 * Interpolates acoustic profile parameters from normalized 4-speaker weights.
 */
export function computeWeightedVoiceParams(weights: Float32Array): WeightedVoiceProfile {
  const w = normalizeVoiceWeights([weights[0], weights[1], weights[2], weights[3]]);
  let baseFreqHz = 0;
  let formantShift = 0;
  let warmth = 0;
  let vibratoDepthHz = 0;
  let energy = 0;

  for (let i = 0; i < 4; i++) {
    const profile = SPEAKER_BASELINES[i];
    baseFreqHz += w[i] * profile.baseFreqHz;
    formantShift += w[i] * profile.formantShift;
    warmth += w[i] * profile.warmth;
    vibratoDepthHz += w[i] * profile.vibratoDepthHz;
    energy += w[i] * profile.energy;
  }

  return { baseFreqHz, formantShift, warmth, vibratoDepthHz, energy };
}

/**
 * Deterministic mock 24 kHz PCM synthesis resembling rhythmic Korean speech cadence.
 * Punctuation modulates intonation contour (rising for ?, accented for !, pause for ,).
 */
export function synthesizeMockPcm(
  text: string,
  weights: Float32Array,
  durationScale: number,
  sampleRate = SAMPLE_RATE
): Float32Array {
  const norm = normalizeVoiceWeights([weights[0], weights[1], weights[2], weights[3]]);
  const profile = computeWeightedVoiceParams(norm);
  const clampedScale = Math.min(1.5, Math.max(0.7, Number.isFinite(durationScale) ? durationScale : 1.1));
  const prep = preprocessKoreanText(text);
  const clauses = prep.clauses.length > 0 ? prep.clauses : ['안녕하세요.'];

  interface SyllableToken {
    kind: 'syllable' | 'space' | 'comma' | 'stop' | 'question' | 'exclaim';
    pitchMult: number;
    durationSec: number;
  }

  const tokens: SyllableToken[] = [];
  for (let cIdx = 0; cIdx < clauses.length; cIdx++) {
    const clause = clauses[cIdx];
    const isQuestion = clause.includes('?');
    const isExclaim = clause.includes('!');
    const chars = Array.from(clause);
    const len = Math.max(1, chars.length);

    chars.forEach((ch, idx) => {
      if (ch === ' ') {
        tokens.push({ kind: 'space', pitchMult: 1, durationSec: 0.045 * clampedScale });
      } else if (ch === ',') {
        tokens.push({ kind: 'comma', pitchMult: 1, durationSec: 0.16 * clampedScale });
      } else if (ch === '?' || ch === '!') {
        tokens.push({
          kind: ch === '?' ? 'question' : 'exclaim',
          pitchMult: ch === '?' ? 1.24 : 1.16,
          durationSec: 0.24 * clampedScale,
        });
      } else if (ch === '.' || ch === '…') {
        tokens.push({ kind: 'stop', pitchMult: 0.88, durationSec: 0.22 * clampedScale });
      } else {
        // Gentle melodic cadence across clause positions
        const progress = idx / len;
        let intonation = 1.0 + Math.sin(progress * Math.PI) * 0.06;
        if (isQuestion && progress > 0.65) {
          intonation += (progress - 0.65) * 0.62;
        } else if (isExclaim) {
          intonation += 0.08 * (1 - progress * 0.5);
        } else if (progress > 0.78) {
          intonation -= (progress - 0.78) * 0.38;
        }

        // Subtle deterministic syllable step from character code
        const codeJitter = ((ch.charCodeAt(0) % 7) - 3) * 0.018;
        tokens.push({
          kind: 'syllable',
          pitchMult: intonation + codeJitter,
          durationSec: 0.105 * clampedScale,
        });
      }
    });

    if (cIdx < clauses.length - 1) {
      tokens.push({ kind: 'comma', pitchMult: 1, durationSec: 0.12 * clampedScale });
    }
  }

  // Cap mock duration to 14 seconds so long paragraphs remain snappy in browser
  let totalSec = tokens.reduce((acc, t) => acc + t.durationSec, 0);
  const maxSec = 14;
  if (totalSec > maxSec) {
    const ratio = maxSec / totalSec;
    for (const t of tokens) t.durationSec *= ratio;
    totalSec = maxSec;
  }

  const totalSamples = Math.max(Math.floor(sampleRate * 0.25), Math.floor(totalSec * sampleRate));
  const pcm = new Float32Array(totalSamples);

  let sampleOffset = 0;
  let phase1 = 0;
  let phase2 = 0;
  let phase3 = 0;

  for (const token of tokens) {
    const len = Math.floor(token.durationSec * sampleRate);
    if (len <= 0 || sampleOffset >= totalSamples) continue;

    if (token.kind !== 'syllable') {
      sampleOffset += len;
      continue;
    }

    const attackSamples = Math.max(1, Math.floor(len * 0.14));
    const releaseSamples = Math.max(1, Math.floor(len * 0.28));

    for (let i = 0; i < len && sampleOffset + i < totalSamples; i++) {
      const tGlobal = (sampleOffset + i) / sampleRate;
      const vibrato = Math.sin(2 * Math.PI * 5.4 * tGlobal) * profile.vibratoDepthHz;
      const freq = Math.max(65, profile.baseFreqHz * token.pitchMult + vibrato);

      phase1 += (2 * Math.PI * freq) / sampleRate;
      phase2 += (2 * Math.PI * freq * 2.0 * profile.formantShift) / sampleRate;
      phase3 += (2 * Math.PI * freq * 3.0 * (0.94 + profile.formantShift * 0.08)) / sampleRate;

      let env = 1;
      if (i < attackSamples) {
        env = i / attackSamples;
      } else if (i > len - releaseSamples) {
        env = Math.max(0, (len - i) / releaseSamples);
      }
      // Smooth sine-squared envelope avoids clicks
      env = Math.sin((env * Math.PI) / 2);

      // Blend harmonic partials shaped by speaker warmth
      const h1 = Math.sin(phase1) * (0.58 + profile.warmth * 0.18);
      const h2 = Math.sin(phase2) * (0.28 * (1.15 - profile.warmth * 0.45));
      const h3 = Math.sin(phase3) * (0.14 * (1.2 - profile.warmth * 0.6));

      const rawSample = (h1 + h2 + h3) * env * 0.36 * profile.energy;
      pcm[sampleOffset + i] = Math.max(-0.98, Math.min(0.98, rawSample));
    }

    sampleOffset += len;
  }

  // Gentle fade-in and fade-out at buffer edges
  const edge = Math.min(Math.floor(sampleRate * 0.02), Math.floor(totalSamples / 4));
  for (let i = 0; i < edge; i++) {
    const g = i / edge;
    pcm[i] *= g;
    pcm[totalSamples - 1 - i] *= g;
  }

  return pcm;
}

/**
 * Encodes mono Float32 PCM [-1, 1] into standard 16-bit RIFF/WAVE bytes.
 */
export function encodeWavBytes(pcm: Float32Array, sampleRate = SAMPLE_RATE): Uint8Array {
  const numChannels = 1;
  const bitsPerSample = 16;
  const blockAlign = (numChannels * bitsPerSample) / 8;
  const byteRate = sampleRate * blockAlign;
  const dataSize = pcm.length * blockAlign;
  const buffer = new ArrayBuffer(44 + dataSize);
  const view = new DataView(buffer);

  const writeStr = (offset: number, str: string) => {
    for (let i = 0; i < str.length; i++) {
      view.setUint8(offset + i, str.charCodeAt(i));
    }
  };

  writeStr(0, 'RIFF');
  view.setUint32(4, 36 + dataSize, true);
  writeStr(8, 'WAVE');
  writeStr(12, 'fmt ');
  view.setUint32(16, 16, true); // PCM subchunk size
  view.setUint16(20, 1, true); // PCM format = 1
  view.setUint16(22, numChannels, true);
  view.setUint32(24, sampleRate, true);
  view.setUint32(28, byteRate, true);
  view.setUint16(32, blockAlign, true);
  view.setUint16(34, bitsPerSample, true);
  writeStr(36, 'data');
  view.setUint32(40, dataSize, true);

  let offset = 44;
  for (let i = 0; i < pcm.length; i++) {
    const s = Math.max(-1, Math.min(1, pcm[i]));
    view.setInt16(offset, s < 0 ? s * 0x8000 : s * 0x7fff, true);
    offset += 2;
  }

  return new Uint8Array(buffer);
}
