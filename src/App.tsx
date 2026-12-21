import { useCallback, useEffect, useMemo, useRef, useState } from 'react';
import {
  DEFAULT_PRESETS,
  PRESET_STORAGE_KEY,
  SAMPLE_LINES,
  type VoicePreset,
} from './data/voices';
import {
  defaultTTSEngine,
  encodeWavBlob,
  normalizeVoiceWeights,
  type RawWeights,
} from './engine/ttsEngine';
import { weightsMatch } from './engine/ttsCore';
import { DialogueWindow } from './components/DialogueWindow';
import { PresetPanel } from './components/PresetPanel';
import { StatusPanel } from './components/StatusPanel';

const DEFAULT_RAW_WEIGHTS: RawWeights = [0.5, 0.5, 0.1, 0.2]; // 여엔지니어 starter blend
const DEFAULT_DURATION_SCALE = 1.1;

function loadCustomPresets(): VoicePreset[] {
  try {
    const raw = window.localStorage.getItem(PRESET_STORAGE_KEY);
    if (!raw) return [];
    const parsed = JSON.parse(raw);
    if (!Array.isArray(parsed)) return [];
    return parsed.filter(
      (item): item is VoicePreset =>
        item &&
        typeof item.id === 'string' &&
        typeof item.name === 'string' &&
        Array.isArray(item.weights) &&
        item.weights.length === 4
    );
  } catch {
    return [];
  }
}

export default function App() {
  const [rawWeights, setRawWeights] = useState<RawWeights>(DEFAULT_RAW_WEIGHTS);
  const [selectedPresetId, setSelectedPresetId] = useState<string | null>('engineer');
  const [durationScale, setDurationScale] = useState<number>(DEFAULT_DURATION_SCALE);
  const [customPresets, setCustomPresets] = useState<VoicePreset[]>(() => loadCustomPresets());
  const [text, setText] = useState<string>(SAMPLE_LINES[0].text);

  const [status, setStatus] = useState<'idle' | 'synthesizing' | 'playing'>('idle');
  const [typingProgress, setTypingProgress] = useState<number>(1);
  const [lastPcm, setLastPcm] = useState<Float32Array | null>(null);
  const [lastMetrics, setLastMetrics] = useState<{
    latencyMs: number;
    totalMs: number;
    durationSec: number;
  } | null>(null);
  const [errorMessage, setErrorMessage] = useState<string | null>(null);
  const [analyser, setAnalyser] = useState<AnalyserNode | null>(null);

  const audioCtxRef = useRef<AudioContext | null>(null);
  const activeSourcesRef = useRef<Set<AudioBufferSourceNode>>(new Set());
  const playbackRunIdRef = useRef<number>(0);
  const rafRef = useRef<number>(0);

  const normalizedWeights = useMemo(
    () => normalizeVoiceWeights(rawWeights),
    [rawWeights]
  );

  const allPresets = useMemo(
    () => [...DEFAULT_PRESETS, ...customPresets],
    [customPresets]
  );

  const activePreset = useMemo(() => {
    if (selectedPresetId) {
      const explicit = allPresets.find((p) => p.id === selectedPresetId);
      if (explicit && weightsMatch(explicit.weights, rawWeights)) {
        return explicit;
      }
    }
    return allPresets.find((p) => weightsMatch(p.weights, rawWeights)) ?? null;
  }, [allPresets, rawWeights, selectedPresetId]);

  useEffect(() => {
    try {
      window.localStorage.setItem(PRESET_STORAGE_KEY, JSON.stringify(customPresets));
    } catch {
      // Ignore storage quota errors gracefully
    }
  }, [customPresets]);

  useEffect(() => {
    defaultTTSEngine.warmup?.();
  }, []);

  const stopPlayback = useCallback(() => {
    playbackRunIdRef.current += 1;
    if (rafRef.current) {
      cancelAnimationFrame(rafRef.current);
      rafRef.current = 0;
    }
    for (const src of activeSourcesRef.current) {
      try {
        src.onended = null;
        src.stop();
        src.disconnect();
      } catch {
        // Ignore if already stopped
      }
    }
    activeSourcesRef.current.clear();
    setStatus('idle');
    setTypingProgress(1);
    setAnalyser(null);
  }, []);

  useEffect(() => {
    return () => {
      stopPlayback();
      if (audioCtxRef.current && audioCtxRef.current.state !== 'closed') {
        audioCtxRef.current.close().catch(() => undefined);
      }
    };
  }, [stopPlayback]);

  const handleChangeRawWeight = useCallback((index: 0 | 1 | 2 | 3, value: number) => {
    const safe = Math.min(1, Math.max(0, Number.isFinite(value) ? value : 0));
    setSelectedPresetId(null);
    setRawWeights((prev) => {
      const next: RawWeights = [...prev] as RawWeights;
      next[index] = Math.round(safe * 100) / 100;
      return next;
    });
  }, []);

  const handleChangeAllRawWeights = useCallback((next: RawWeights) => {
    setSelectedPresetId(null);
    setRawWeights(next);
  }, []);

  const handleSelectPreset = useCallback((preset: VoicePreset) => {
    setSelectedPresetId(preset.id);
    setRawWeights([...preset.weights] as RawWeights);
    if (typeof preset.durationScale === 'number') {
      setDurationScale(Math.min(1.5, Math.max(0.7, preset.durationScale)));
    }
  }, []);

  const handleAddCustomPreset = useCallback(
    (name: string) => {
      const id = `custom-${Date.now()}`;
      const newPreset: VoicePreset = {
        id,
        name,
        description: `커스텀 조합 · 속도 ${durationScale.toFixed(2)}x`,
        weights: [...rawWeights] as RawWeights,
        durationScale,
        isCustom: true,
      };
      setCustomPresets((prev) => [...prev, newPreset]);
      setSelectedPresetId(id);
    },
    [rawWeights, durationScale]
  );

  const handleDeleteCustomPreset = useCallback((id: string) => {
    setCustomPresets((prev) => prev.filter((p) => p.id !== id));
    setSelectedPresetId((prev) => (prev === id ? null : prev));
  }, []);

  const handleReset = useCallback(() => {
    setSelectedPresetId('scholar');
    setRawWeights([0, 1, 0, 0]);
    setDurationScale(DEFAULT_DURATION_SCALE);
  }, []);

  const handleSynthesizeAndPlay = useCallback(async () => {
    const trimmed = text.trim();
    if (!trimmed) {
      setErrorMessage('합성할 대사를 한 글자 이상 입력해 주세요.');
      return;
    }

    setErrorMessage(null);
    stopPlayback();
    const runId = playbackRunIdRef.current;
    setStatus('synthesizing');

    // Prepare Web Audio graph up front so onChunk streams immediately at TTFA (C=4)
    let ctx = audioCtxRef.current;
    if (!ctx || ctx.state === 'closed') {
      const AudioCtx =
        window.AudioContext ||
        (window as unknown as { webkitAudioContext: typeof AudioContext }).webkitAudioContext;
      if (AudioCtx) {
        ctx = new AudioCtx();
        audioCtxRef.current = ctx;
      }
    }

    let nextAnalyser: AnalyserNode | null = null;
    if (ctx) {
      if (ctx.state === 'suspended') {
        await ctx.resume().catch(() => undefined);
      }
      nextAnalyser = ctx.createAnalyser();
      nextAnalyser.fftSize = 256;
      nextAnalyser.smoothingTimeConstant = 0.78;
      nextAnalyser.connect(ctx.destination);
      setAnalyser(nextAnalyser);
    }

    let nextPlayTime = 0;
    let firstScheduledAt = 0;
    let totalScheduledSec = 0;
    let synthFinished = false;
    let streamingStarted = false;

    const startTypingLoop = () => {
      const tick = () => {
        if (playbackRunIdRef.current !== runId) return;
        const estSec = Math.max(0.3, totalScheduledSec);
        const elapsedSec = ctx ? Math.max(0, ctx.currentTime - firstScheduledAt) : 0;
        const pct = synthFinished ? Math.min(1, elapsedSec / estSec) : Math.min(0.95, elapsedSec / Math.max(estSec, 0.8));
        setTypingProgress(pct);
        if (!synthFinished || activeSourcesRef.current.size > 0) {
          rafRef.current = requestAnimationFrame(tick);
        }
      };
      rafRef.current = requestAnimationFrame(tick);
    };

    try {
      const result = await defaultTTSEngine.synthesize({
        text: trimmed,
        weights: normalizedWeights,
        durationScale,
        onChunk: (chunk) => {
          if (playbackRunIdRef.current !== runId || !ctx || !nextAnalyser || chunk.length === 0) {
            return;
          }
          const audioBuffer = ctx.createBuffer(1, chunk.length, defaultTTSEngine.sampleRate);
          audioBuffer.getChannelData(0).set(chunk);
          const src = ctx.createBufferSource();
          src.buffer = audioBuffer;
          src.connect(nextAnalyser);

          const now = ctx.currentTime;
          if (!streamingStarted) {
            streamingStarted = true;
            nextPlayTime = now + 0.006;
            firstScheduledAt = nextPlayTime;
            setStatus('playing');
            setTypingProgress(0);
            startTypingLoop();
          } else if (nextPlayTime < now) {
            nextPlayTime = now + 0.002;
          }

          const startAt = nextPlayTime;
          nextPlayTime += chunk.length / defaultTTSEngine.sampleRate;
          totalScheduledSec += chunk.length / defaultTTSEngine.sampleRate;

          activeSourcesRef.current.add(src);
          src.onended = () => {
            activeSourcesRef.current.delete(src);
            if (playbackRunIdRef.current === runId && synthFinished && activeSourcesRef.current.size === 0) {
              stopPlayback();
            }
          };
          src.start(startAt);
        },
      });

      if (playbackRunIdRef.current !== runId) return;

      synthFinished = true;
      const durationSec = result.pcm.length / defaultTTSEngine.sampleRate;
      setLastPcm(result.pcm);
      setLastMetrics({
        latencyMs: result.latencyMs,
        totalMs: result.totalMs,
        durationSec,
      });

      if (streamingStarted) {
        if (activeSourcesRef.current.size === 0) {
          stopPlayback();
        }
      } else if (!ctx) {
        // Fallback timer-only typing preview if AudioContext is unavailable
        const playStartMs = performance.now();
        const totalDurationMs = Math.max(300, durationSec * 1000);
        setStatus('playing');
        setTypingProgress(0);
        const tick = () => {
          if (playbackRunIdRef.current !== runId) return;
          const pct = Math.min(1, (performance.now() - playStartMs) / totalDurationMs);
          setTypingProgress(pct);
          if (pct < 1) {
            rafRef.current = requestAnimationFrame(tick);
          } else {
            stopPlayback();
          }
        };
        rafRef.current = requestAnimationFrame(tick);
      } else {
        stopPlayback();
      }
    } catch (err) {
      if (playbackRunIdRef.current === runId) {
        setStatus('idle');
        setErrorMessage(err instanceof Error ? err.message : '음성 합성 중 오류가 발생했습니다.');
      }
    }
  }, [text, normalizedWeights, durationScale, stopPlayback]);

  const handleDownloadWav = useCallback(() => {
    if (!lastPcm) return;
    const blob = encodeWavBlob(lastPcm, defaultTTSEngine.sampleRate);
    const url = URL.createObjectURL(blob);
    const link = document.createElement('a');
    const safeTag = activePreset ? activePreset.name.replace(/\s+/g, '_') : 'custom_blend';
    link.href = url;
    link.download = `voice_grimoire_${safeTag}_24kHz.wav`;
    document.body.appendChild(link);
    link.click();
    link.remove();
    setTimeout(() => URL.revokeObjectURL(url), 1000);
  }, [lastPcm, activePreset]);

  const isWasmReady = defaultTTSEngine.mode === 'wasm';

  return (
    <div className="min-h-screen px-4 py-4 sm:px-6 lg:px-8">
      <div className="mx-auto flex max-w-[1220px] flex-col gap-4">
        {/* Top Title Bar */}
        <header className="jrpg-window flex flex-wrap items-center justify-between gap-4 px-5 py-3 sm:px-6">
          <div className="flex flex-wrap items-baseline gap-x-3 gap-y-0.5">
            <h1 className="font-display text-xl font-bold tracking-[0.14em] text-[#f2d593] sm:text-2xl">
              VOICE GRIMOIRE
            </h1>
            <span className="font-dialogue text-sm font-medium text-[#e9dfc4]/90">
              보이스 스튜디오
            </span>
          </div>

          <div className="flex items-center gap-3 font-mono text-xs tabular-nums">
            <span
              data-testid="engine-mode-badge"
              className={`inline-flex shrink-0 items-center whitespace-nowrap rounded-[3px] border px-2.5 py-1 font-semibold tracking-wider ${
                isWasmReady
                  ? 'border-[#63c497]/70 bg-[#63c497]/15 text-[#9ee8c5]'
                  : 'border-[#c9a662]/65 bg-[#c9a662]/15 text-[#f2d593]'
              }`}
            >
              {isWasmReady ? 'WASM READY' : 'MOCK MODE'}
            </span>
            <span aria-hidden="true" className="text-[#c9a662]/40">
              ·
            </span>
            <span className="whitespace-nowrap text-[#d8d0bd]">
              {defaultTTSEngine.sampleRate / 1000} kHz
            </span>
          </div>
        </header>

        {/* Main workspace grid: Status panel (left) + Preset slots (right) */}
        <main className="flex flex-col gap-4">
          <div className="grid grid-cols-1 gap-4 lg:grid-cols-[minmax(0,1.52fr)_minmax(290px,0.88fr)] lg:items-stretch">
            <StatusPanel
              rawWeights={rawWeights}
              normalizedWeights={normalizedWeights}
              durationScale={durationScale}
              onChangeRawWeight={handleChangeRawWeight}
              onChangeAllRawWeights={handleChangeAllRawWeights}
              onChangeDurationScale={setDurationScale}
              onReset={handleReset}
            />

            <PresetPanel
              presets={allPresets}
              currentRawWeights={rawWeights}
              selectedPresetId={selectedPresetId}
              onSelectPreset={handleSelectPreset}
              onAddCustomPreset={handleAddCustomPreset}
              onDeleteCustomPreset={handleDeleteCustomPreset}
            />
          </div>

          {/* Bottom JRPG Dialogue & Synthesis Window */}
          <DialogueWindow
            text={text}
            onChangeText={(next) => {
              setText(next);
              if (errorMessage) setErrorMessage(null);
            }}
            activePreset={activePreset}
            normalizedWeights={normalizedWeights}
            status={status}
            typingProgress={typingProgress}
            analyser={analyser}
            lastPcm={lastPcm}
            lastMetrics={lastMetrics}
            errorMessage={errorMessage}
            onSynthesizeAndPlay={handleSynthesizeAndPlay}
            onStop={stopPlayback}
            onDownloadWav={handleDownloadWav}
          />
        </main>
      </div>
    </div>
  );
}
