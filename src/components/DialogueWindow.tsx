import { useState } from 'react';
import { ChevronDown, ChevronUp, Download, Play, Square } from 'lucide-react';
import { SAMPLE_LINES, SPEAKERS, type VoicePreset } from '../data/voices';
import { computeWeightedVoiceParams, preprocessKoreanText } from '../engine/ttsCore';
import { defaultTTSEngine } from '../engine/ttsEngine';
import { JrpgCornerFiligree } from './JrpgCornerFiligree';
import { PortraitFrame } from './PortraitFrame';
import { WaveformVisualizer } from './WaveformVisualizer';

interface DialogueWindowProps {
  text: string;
  onChangeText: (next: string) => void;
  activePreset: VoicePreset | null;
  normalizedWeights: Float32Array;
  status: 'idle' | 'synthesizing' | 'playing';
  typingProgress: number; // 0..1
  analyser: AnalyserNode | null;
  lastPcm: Float32Array | null;
  lastMetrics: { latencyMs: number; totalMs: number; durationSec: number } | null;
  errorMessage: string | null;
  onSynthesizeAndPlay: () => void;
  onStop: () => void;
  onDownloadWav: () => void;
}

/**
 * Bottom JRPG Dialogue Input & Playback Command Window.
 */
export function DialogueWindow({
  text,
  onChangeText,
  activePreset,
  normalizedWeights,
  status,
  typingProgress,
  analyser,
  lastPcm,
  lastMetrics,
  errorMessage,
  onSynthesizeAndPlay,
  onStop,
  onDownloadWav,
}: DialogueWindowProps) {
  const [previewOpen, setPreviewOpen] = useState(false);

  const isBusy = status === 'synthesizing' || status === 'playing';
  const isPlaying = status === 'playing';

  // Determine dominant speaker for the dialogue portrait
  let dominantIdx: 0 | 1 | 2 | 3 = 0;
  for (let i = 1; i < 4; i++) {
    if (normalizedWeights[i] > normalizedWeights[dominantIdx]) dominantIdx = i as 0 | 1 | 2 | 3;
  }
  const dominantSpeaker = SPEAKERS[dominantIdx];
  const displayName = activePreset ? activePreset.name : `${dominantSpeaker.name} 조합`;
  const displayAccent = activePreset?.accentHex ?? dominantSpeaker.accentHex;
  const displayPortrait =
    activePreset?.id === 'assistant'
      ? undefined
      : activePreset?.portraitPath ?? dominantSpeaker.portraitPath;

  const voiceProfile = computeWeightedVoiceParams(normalizedWeights);
  const blendedHzLabel = `${Math.round(voiceProfile.baseFreqHz)} Hz`;

  const prep = preprocessKoreanText(text);
  const enginePrep = defaultTTSEngine.preprocess(text);
  const displayClauses = enginePrep.clauses.length > 0 ? enginePrep.clauses : prep.clauses;
  const fullChars = Array.from(text);
  const visibleCount =
    isPlaying && typingProgress < 1
      ? Math.max(1, Math.ceil(fullChars.length * typingProgress))
      : fullChars.length;
  const typedText = fullChars.slice(0, visibleCount).join('');

  return (
    <section
      aria-labelledby="dialogue-window-heading"
      className="jrpg-window jrpg-texture relative flex flex-col gap-4 p-4 sm:p-5"
    >
      <JrpgCornerFiligree />

      {/* Top row: Speaker nameplate + sample line buttons */}
      <div className="flex flex-wrap items-center justify-between gap-3 border-b border-[#c9a662]/30 pb-3">
        <div className="flex items-baseline gap-3">
          <h2
            id="dialogue-window-heading"
            className="font-dialogue text-lg font-bold tracking-wide text-[#f2d593]"
          >
            대사 입력 및 재생
          </h2>
          <span className="text-xs text-[#9aa6c1]">
            현재 화자: <strong className="font-semibold text-[#f3ecd9]">{displayName}</strong>
          </span>
        </div>

        <div className="flex flex-wrap items-center gap-1.5" role="group" aria-label="샘플 대사 선택">
          {SAMPLE_LINES.map((sample) => (
            <button
              key={sample.id}
              type="button"
              onClick={() => onChangeText(sample.text)}
              className="jrpg-cmd inline-flex shrink-0 items-center gap-1 whitespace-nowrap rounded-[4px] border border-[#c9a662]/40 bg-[#0d1832]/85 px-2.5 py-1 text-xs font-medium text-[#e9dfc4] transition-colors hover:border-[#f2d593] hover:bg-[#192d57] focus-visible:outline-2 focus-visible:outline-offset-1 focus-visible:outline-[#f2d593]"
            >
              <span aria-hidden="true" className="jrpg-cursor text-[10px] text-[#f2d593]">
                ▸
              </span>
              {sample.label}
            </button>
          ))}
        </div>
      </div>

      {/* Main dialogue box: portrait left + textarea/typing stage right */}
      <div className="flex flex-col gap-4 md:flex-row md:items-stretch">
        <div className="flex items-center gap-3 md:flex-col md:items-center md:justify-start md:gap-2">
          <PortraitFrame
            src={displayPortrait}
            alt={`${displayName} 현재 화자 포트레이트`}
            label={displayName}
            accentHex={displayAccent}
            secondaryAccentHex={activePreset?.id === 'assistant' ? SPEAKERS[2].accentHex : undefined}
            fallbackText={activePreset?.id === 'assistant' ? '조' : dominantSpeaker.glyph}
            sizeClass="w-20 h-20 md:w-28 md:h-28"
            active
            speaking={isPlaying}
          />
          <div className="md:text-center">
            <div className="font-dialogue text-sm font-bold text-[#fff4d6]">{displayName}</div>
            <div className="font-mono text-[11px] tabular-nums text-[#8e9cb8]">
              {isPlaying ? '재생 중…' : status === 'synthesizing' ? '합성 중…' : blendedHzLabel}
            </div>
          </div>
        </div>

        <div className="flex min-w-0 flex-1 flex-col gap-3">
          {/* Editable dialogue box OR live typing playback stage */}
          <div className="jrpg-recess relative flex flex-col p-3.5">
            <label htmlFor="dialogue-textarea" className="sr-only">
              합성할 한국어 대사 입력
            </label>
            {isPlaying ? (
              <div
                data-testid="typing-preview"
                aria-live="polite"
                className="min-h-[88px] font-dialogue text-base leading-relaxed text-[#fff6df]"
              >
                {typedText}
                <span aria-hidden="true" className="jrpg-caret ml-0.5 inline-block h-4 w-1.5 bg-[#f2d593] align-middle" />
              </div>
            ) : (
              <textarea
                id="dialogue-textarea"
                rows={3}
                value={text}
                onChange={(e) => onChangeText(e.target.value)}
                placeholder="합성할 한국어 대사를 입력하세요..."
                className="min-h-[88px] w-full resize-y bg-transparent font-dialogue text-base leading-relaxed text-[#f7f1e1] placeholder:text-[#73809d] focus:outline-none"
              />
            )}

            <div className="mt-2 flex flex-wrap items-center justify-between gap-2 border-t border-[#c9a662]/15 pt-2 text-[11px] text-[#8e9cb8]">
              <span className="font-mono tabular-nums">{text.trim().length}자 · {displayClauses.length}절</span>
              {lastMetrics ? (
                <span data-testid="synthesis-metrics" className="font-mono tabular-nums text-[#c9a662]">
                  지연 {lastMetrics.latencyMs}ms · 합성 {lastMetrics.totalMs}ms · 길이 {lastMetrics.durationSec.toFixed(2)}s
                </span>
              ) : (
                <span>문장부호(, . ? !)에 따라 억양과 휴지가 반영됩니다</span>
              )}
            </div>
          </div>

          {errorMessage && (
            <p role="alert" className="text-xs text-[#f59c9c]">
              {errorMessage}
            </p>
          )}

          {/* Waveform / Level Meter */}
          <WaveformVisualizer
            analyser={analyser}
            pcm={lastPcm}
            isPlaying={isPlaying}
            progress={isPlaying ? typingProgress : lastPcm ? 1 : 0}
            accentHex={displayAccent}
          />
        </div>
      </div>

      {/* Bottom command menu bar + preprocessing disclosure toggle */}
      <div className="flex flex-wrap items-center justify-between gap-3 border-t border-[#c9a662]/25 pt-4">
        <div className="flex flex-wrap items-center gap-2.5">
          <button
            type="button"
            onClick={onSynthesizeAndPlay}
            disabled={isBusy}
            className="jrpg-cmd inline-flex shrink-0 items-center gap-2 whitespace-nowrap rounded-[4px] border border-[#f5dfa5] bg-gradient-to-b from-[#c9a662] via-[#b48f48] to-[#8f6e32] px-5 py-2.5 text-sm font-bold text-[#0c1324] shadow-[0_4px_16px_rgba(201,166,98,0.28)] transition-all hover:brightness-110 disabled:cursor-not-allowed disabled:opacity-60 focus-visible:outline-2 focus-visible:outline-offset-2 focus-visible:outline-[#f2d593]"
          >
            <span aria-hidden="true" className="jrpg-cursor text-xs text-[#0c1324]">
              ▸
            </span>
            <Play className="h-4 w-4 fill-current" aria-hidden="true" />
            {status === 'synthesizing' ? '합성 중…' : '합성 & 재생'}
          </button>

          <button
            type="button"
            onClick={onStop}
            disabled={!isBusy}
            className="jrpg-cmd inline-flex shrink-0 items-center gap-1.5 whitespace-nowrap rounded-[4px] border border-[#c9a662]/55 bg-[#101e3b]/85 px-4 py-2.5 text-sm font-medium text-[#f3ecd9] transition-colors hover:border-[#f2d593] hover:bg-[#192d57] disabled:cursor-not-allowed disabled:opacity-45 focus-visible:outline-2 focus-visible:outline-offset-2 focus-visible:outline-[#f2d593]"
          >
            <span aria-hidden="true" className="jrpg-cursor text-xs text-[#f2d593]">
              ▸
            </span>
            <Square className="h-3.5 w-3.5" aria-hidden="true" />
            중지
          </button>

          <button
            type="button"
            onClick={onDownloadWav}
            disabled={!lastPcm || status === 'synthesizing'}
            className="jrpg-cmd inline-flex shrink-0 items-center gap-1.5 whitespace-nowrap rounded-[4px] border border-[#c9a662]/55 bg-[#101e3b]/85 px-4 py-2.5 text-sm font-medium text-[#f3ecd9] transition-colors hover:border-[#f2d593] hover:bg-[#192d57] disabled:cursor-not-allowed disabled:opacity-45 focus-visible:outline-2 focus-visible:outline-offset-2 focus-visible:outline-[#f2d593]"
          >
            <span aria-hidden="true" className="jrpg-cursor text-xs text-[#f2d593]">
              ▸
            </span>
            <Download className="h-3.5 w-3.5 text-[#f2d593]" aria-hidden="true" />
            WAV 저장
          </button>
        </div>

        <button
          type="button"
          aria-expanded={previewOpen}
          aria-controls="preprocess-preview-panel"
          onClick={() => setPreviewOpen((prev) => !prev)}
          className="inline-flex shrink-0 items-center gap-1.5 whitespace-nowrap rounded-[4px] border border-[#c9a662]/30 px-3 py-2 text-xs font-medium text-[#d8d0bd] transition-colors hover:border-[#c9a662]/70 hover:text-[#fff4d6] focus-visible:outline-2 focus-visible:outline-offset-2 focus-visible:outline-[#f2d593]"
        >
          <span>토큰/전처리 미리보기</span>
          {previewOpen ? (
            <ChevronUp className="h-3.5 w-3.5 text-[#f2d593]" aria-hidden="true" />
          ) : (
            <ChevronDown className="h-3.5 w-3.5 text-[#f2d593]" aria-hidden="true" />
          )}
        </button>
      </div>

      {/* Collapsible preprocessing / clause-splitting preview */}
      {previewOpen && (
        <div
          id="preprocess-preview-panel"
          className="jrpg-recess flex flex-col gap-3 p-4 text-xs"
        >
          <div className="flex flex-wrap items-center justify-between gap-2 text-[#b7b19e]">
            <span className="font-semibold text-[#f2d593]">절 분할 및 문장부호 보존 결과</span>
            <span className="font-mono tabular-nums text-[#8e9cb8]">
              쉼표 {prep.punctuationCounts.comma} · 마침표 {prep.punctuationCounts.period} · 물음표 {prep.punctuationCounts.question} · 느낌표 {prep.punctuationCounts.exclamation}
            </span>
          </div>

          {displayClauses.length > 0 ? (
            <ol className="flex flex-wrap gap-2">
              {displayClauses.map((clause, idx) => (
                <li
                  key={`${idx}-${clause}`}
                  className="rounded-[3px] border border-[#c9a662]/30 bg-[#101e3b]/80 px-2.5 py-1.5 font-dialogue text-sm text-[#f3ecd9]"
                >
                  <span className="mr-2 inline-block font-mono text-[10px] text-[#c9a662]">
                    {String(idx + 1).padStart(2, '0')}
                  </span>
                  <span>{clause}</span>
                </li>
              ))}
            </ol>
          ) : (
            <p className="text-[#8e9cb8]">분할할 대사가 없습니다.</p>
          )}

          <p className="border-t border-[#c9a662]/15 pt-2.5 leading-relaxed text-[#9aa6c1]">
            {enginePrep.note}
          </p>
        </div>
      )}
    </section>
  );
}
