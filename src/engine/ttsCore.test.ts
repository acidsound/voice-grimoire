import test from 'node:test';
import assert from 'node:assert/strict';
import {
  SAMPLE_RATE,
  bilinearWeightsFromPad,
  computeWeightedVoiceParams,
  encodeWavBytes,
  normalizeVoiceWeights,
  padPositionFromWeights,
  preprocessKoreanText,
  synthesizeMockPcm,
  weightsMatch,
} from './ttsCore';
import {
  g2pIds,
  normalizeKoreanFrontend,
  prepareV23Clauses,
  punctuationIds,
} from './koreanG2p';

test('normalizeVoiceWeights normalizes positive vectors to unit sum', () => {
  const w = normalizeVoiceWeights([0.5, 0.5, 0.1, 0.2]);
  assert.ok(w instanceof Float32Array);
  assert.equal(w.length, 4);
  const sum = w[0] + w[1] + w[2] + w[3];
  assert.ok(Math.abs(sum - 1) < 1e-5);
  assert.ok(Math.abs(w[0] - 0.5 / 1.3) < 1e-5);
  assert.ok(Math.abs(w[3] - 0.2 / 1.3) < 1e-5);
});

test('normalizeVoiceWeights falls back to [0, 1, 0, 0] when all zero or invalid', () => {
  const zero = normalizeVoiceWeights([0, 0, 0, 0]);
  assert.deepEqual(Array.from(zero), [0, 1, 0, 0]);

  const neg = normalizeVoiceWeights([-1, -2, Number.NaN, 0]);
  assert.deepEqual(Array.from(neg), [0, 1, 0, 0]);
});

test('bilinearWeightsFromPad maps all four corners accurately', () => {
  assert.deepEqual(bilinearWeightsFromPad(0, 0), [1, 0, 0, 0]); // TL: adventurer (0)
  assert.deepEqual(bilinearWeightsFromPad(1, 0), [0, 0, 0, 1]); // TR: wizard (3)
  assert.deepEqual(bilinearWeightsFromPad(0, 1), [0, 0, 1, 0]); // BL: guide (2)
  assert.deepEqual(bilinearWeightsFromPad(1, 1), [0, 1, 0, 0]); // BR: scholar (1)

  const center = bilinearWeightsFromPad(0.5, 0.5);
  assert.deepEqual(center, [0.25, 0.25, 0.25, 0.25]);
});

test('padPositionFromWeights round-trips corner and center positions', () => {
  const p = padPositionFromWeights([0.25, 0.25, 0.25, 0.25]);
  assert.ok(Math.abs(p.x - 0.5) < 1e-5);
  assert.ok(Math.abs(p.y - 0.5) < 1e-5);

  const wizard = padPositionFromWeights([0, 0, 0, 1]);
  assert.equal(wizard.x, 1);
  assert.equal(wizard.y, 0);

  const scholar = padPositionFromWeights([0, 1, 0, 0]);
  assert.equal(scholar.x, 1);
  assert.equal(scholar.y, 1);

  const guide = padPositionFromWeights([0, 0, 1, 0]);
  assert.equal(guide.x, 0);
  assert.equal(guide.y, 1);
});

test('weightsMatch ignores scale differences after normalization', () => {
  assert.equal(weightsMatch([1, 0, 0, 0], [0.5, 0, 0, 0]), true);
  assert.equal(weightsMatch([0.5, 0.5, 0.1, 0.2], [0.2, 0.3, 0, 0.5]), false);
});

test('preprocessKoreanText splits clauses while preserving punctuation', () => {
  const res = preprocessKoreanText('안녕, 모험가님! 오늘의 기록을 열어볼까요? 네, 바로 시작합니다.');
  assert.equal(res.clauses.length, 5);
  assert.equal(res.clauses[0], '안녕,');
  assert.equal(res.clauses[1], '모험가님!');
  assert.equal(res.clauses[2], '오늘의 기록을 열어볼까요?');
  assert.equal(res.clauses[3], '네,');
  assert.equal(res.clauses[4], '바로 시작합니다.');
  assert.deepEqual(res.punctuationCounts, {
    comma: 2,
    period: 1,
    question: 1,
    exclamation: 1,
  });
});

test('computeWeightedVoiceParams shifts pitch across speaker axes', () => {
  const guide = computeWeightedVoiceParams(new Float32Array([0, 0, 1, 0]));
  const wizard = computeWeightedVoiceParams(new Float32Array([0, 0, 0, 1]));
  assert.ok(guide.baseFreqHz > wizard.baseFreqHz * 2);
});

test('synthesizeMockPcm generates bounded 24kHz audio matching duration scale', () => {
  const fast = synthesizeMockPcm('시험 대사입니다.', new Float32Array([1, 0, 0, 0]), 0.75, SAMPLE_RATE);
  const slow = synthesizeMockPcm('시험 대사입니다.', new Float32Array([1, 0, 0, 0]), 1.35, SAMPLE_RATE);
  assert.ok(slow.length > fast.length);

  for (let i = 0; i < fast.length; i += 97) {
    assert.ok(fast[i] >= -1 && fast[i] <= 1);
  }
});

test('encodeWavBytes produces valid RIFF/WAVE header for 24kHz mono PCM16', () => {
  const pcm = new Float32Array([0, 0.5, -0.5, 1, -1]);
  const bytes = encodeWavBytes(pcm, SAMPLE_RATE);
  assert.equal(bytes.byteLength, 44 + pcm.length * 2);

  const view = new DataView(bytes.buffer);
  const riff = String.fromCharCode(bytes[0], bytes[1], bytes[2], bytes[3]);
  const wave = String.fromCharCode(bytes[8], bytes[9], bytes[10], bytes[11]);
  assert.equal(riff, 'RIFF');
  assert.equal(wave, 'WAVE');
  assert.equal(view.getUint16(22, true), 1); // mono
  assert.equal(view.getUint32(24, true), 24000); // 24 kHz
  assert.equal(view.getUint16(34, true), 16); // 16-bit
  assert.equal(view.getUint32(40, true), pcm.length * 2);
});

test('koreanG2p normalizes dates/times/numbers and splits >75-token sentences', () => {
  const norm = normalizeKoreanFrontend('2026-12-22 3:15에 3명, 3.5% 할인!');
  assert.ok(norm.includes('이천이십육년'));
  assert.ok(norm.includes('세시 십오분'));
  assert.ok(norm.includes('세명'));
  assert.ok(norm.includes('삼점오퍼센트'));

  const qIds = punctuationIds('옷장 위에 둔 손전등 좀 내려 주실래요?');
  assert.equal(qIds[0], 4);
  assert.equal(qIds[qIds.length - 2], 5); // '?' -> slot 5
  assert.equal(qIds[qIds.length - 1], 4);

  const sIds = punctuationIds('창밖에 내리는 눈을 보세요.');
  assert.equal(sIds[sIds.length - 2], 2); // '.' -> slot 2

  const longRes = prepareV23Clauses(
    '아침부터 비가 조금씩 내리는 바람에 야외에서 진행하려던 작은 음악회를 마을 회관으로 옮기게 되었습니다.'
  );
  assert.equal(longRes.clauses.length, 2);
  assert.ok(longRes.clauses.every((c) => c.ids.length <= 75));

  assert.ok(g2pIds('한국어 학교 국물 같이').length > 10);
});
