import { Gauge, RotateCcw } from 'lucide-react';
import { SPEAKERS } from '../data/voices';
import type { RawWeights } from '../engine/ttsCore';
import { BlendPad } from './BlendPad';
import { JrpgCornerFiligree } from './JrpgCornerFiligree';
import { PortraitFrame } from './PortraitFrame';

interface StatusPanelProps {
  rawWeights: RawWeights;
  normalizedWeights: Float32Array;
  durationScale: number;
  onChangeRawWeight: (index: 0 | 1 | 2 | 3, value: number) => void;
  onChangeAllRawWeights: (next: RawWeights) => void;
  onChangeDurationScale: (value: number) => void;
  onReset: () => void;
}

/**
 * Middle-left Character Voice Combination Panel (JRPG status screen).
 */
export function StatusPanel({
  rawWeights,
  normalizedWeights,
  durationScale,
  onChangeRawWeight,
  onChangeAllRawWeights,
  onChangeDurationScale,
  onReset,
}: StatusPanelProps) {
  const vectorLabel = Array.from(normalizedWeights)
    .map((v) => v.toFixed(2))
    .join(', ');

  return (
    <section
      aria-labelledby="status-panel-heading"
      className="jrpg-window jrpg-texture flex flex-col gap-4 p-4 sm:p-5"
    >
      <JrpgCornerFiligree />

      {/* Section header */}
      <div className="flex flex-wrap items-center justify-between gap-3 border-b border-[#c9a662]/30 pb-2.5">
        <div>
          <h2
            id="status-panel-heading"
            className="font-dialogue text-lg font-bold tracking-wide text-[#f2d593]"
          >
            캐릭터 보이스 조합
          </h2>
          <p className="mt-0.5 text-xs text-[#9aa6c1]">
            4개 기본 화자 축을 혼합해 음색 비율을 조율합니다
          </p>
        </div>

        <button
          type="button"
          onClick={onReset}
          className="jrpg-cmd inline-flex shrink-0 items-center gap-1.5 whitespace-nowrap rounded-[4px] border border-[#c9a662]/45 bg-[#101e3b]/80 px-3 py-1.5 text-xs font-medium text-[#e9dfc4] transition-colors hover:border-[#f2d593] hover:bg-[#192d57] focus-visible:outline-2 focus-visible:outline-offset-2 focus-visible:outline-[#f2d593]"
        >
          <RotateCcw className="h-3.5 w-3.5 text-[#f2d593]" aria-hidden="true" />
          초기화
        </button>
      </div>

      {/* Four Speaker Portraits strip with weight-reactive border glow & opacity */}
      <div className="grid grid-cols-2 gap-2.5 sm:grid-cols-4">
        {SPEAKERS.map((speaker) => {
          const w = normalizedWeights[speaker.id] ?? 0;
          const pct = Math.round(w * 100);
          return (
            <button
              key={speaker.id}
              type="button"
              onClick={() => {
                const solo: RawWeights = [0, 0, 0, 0];
                solo[speaker.id] = 1;
                onChangeAllRawWeights(solo);
              }}
              aria-label={`${speaker.name} 단독 선택 (현재 비중 ${pct}%)`}
              className="group flex flex-col items-center gap-1.5 rounded-[5px] border border-[#c9a662]/20 bg-[#081022]/60 p-2 text-center transition-colors hover:border-[#f2d593]/60 focus-visible:outline-2 focus-visible:outline-offset-2 focus-visible:outline-[#f2d593]"
            >
              <PortraitFrame
                src={speaker.portraitPath}
                alt={`${speaker.name} (${speaker.checkpoint}) 포트레이트`}
                label={speaker.name}
                accentHex={speaker.accentHex}
                weight={w}
                sizeClass="w-16 h-16 sm:w-[68px] sm:h-[68px]"
                fallbackText={speaker.glyph}
              />
              <div className="w-full">
                <div className="flex items-center justify-center gap-1 text-xs font-semibold text-[#f3ecd9]">
                  <span className="font-mono text-[10px] text-[#c9a662]">{speaker.id}</span>
                  <span>{speaker.name}</span>
                </div>
                <div
                  className="font-mono text-xs font-medium tabular-nums"
                  style={{ color: pct > 0 ? speaker.accentHex : '#73809d' }}
                >
                  {pct}%
                </div>
              </div>
            </button>
          );
        })}
      </div>

      {/* Main split: 2D Blend Pad + 4 Axis RPG Sliders */}
      <div className="grid grid-cols-1 gap-5 md:grid-cols-[216px_minmax(0,1fr)] md:items-start">
        <BlendPad weights={normalizedWeights} onChange={onChangeAllRawWeights} />

        <div className="flex flex-col gap-4">
          <div className="flex flex-col gap-3.5">
            {SPEAKERS.map((speaker) => {
              const rawVal = rawWeights[speaker.id];
              const normPct = Math.round((normalizedWeights[speaker.id] ?? 0) * 100);
              const rawPct = Math.round(rawVal * 100);
              const inputId = `slider-speaker-${speaker.id}`;

              return (
                <div key={speaker.id} className="flex flex-col gap-1.5">
                  <div className="flex flex-wrap items-baseline justify-between gap-2">
                    <label
                      htmlFor={inputId}
                      className="flex items-baseline gap-2 text-sm font-medium text-[#f3ecd9]"
                    >
                      <span className="font-mono text-[11px] font-semibold text-[#c9a662]">
                        ID {speaker.id}
                      </span>
                      <span>{speaker.name}</span>
                      <span className="font-mono text-[11px] text-[#8e9cb8]">
                        {speaker.checkpoint}
                      </span>
                    </label>
                    <div className="flex items-center gap-2 font-mono text-xs tabular-nums">
                      <span className="text-[#9aa6c1]">{rawVal.toFixed(2)}</span>
                      <span aria-hidden="true" className="text-[#c9a662]/40">
                        ·
                      </span>
                      <span className="w-10 text-right font-semibold" style={{ color: speaker.accentHex }}>
                        {normPct}%
                      </span>
                    </div>
                  </div>

                  {/* RPG Status Bar + Range Slider Overlay */}
                  <div className="relative flex h-5 items-center">
                    <div
                      aria-hidden="true"
                      className="pointer-events-none absolute inset-x-0 h-2.5 overflow-hidden rounded-[2px] border border-[#c9a662]/35 bg-[#060c1a]"
                    >
                      <div
                        className="h-full transition-all duration-100"
                        style={{
                          width: `${rawPct}%`,
                          background: `linear-gradient(90deg, ${speaker.accentHex}70 0%, ${speaker.accentHex} 100%)`,
                          boxShadow: rawPct > 0 ? `0 0 8px ${speaker.accentHex}66` : undefined,
                        }}
                      />
                    </div>
                    <input
                      id={inputId}
                      type="range"
                      min={0}
                      max={1}
                      step={0.01}
                      value={rawVal}
                      onChange={(e) =>
                        onChangeRawWeight(speaker.id, parseFloat(e.target.value))
                      }
                      aria-valuetext={`원시 ${rawVal.toFixed(2)}, 정규화 비율 ${normPct}%`}
                      className="jrpg-slider relative z-10 w-full"
                    />
                  </div>
                </div>
              );
            })}
          </div>

          {/* Normalized vector readout */}
          <div className="jrpg-recess flex flex-wrap items-center justify-between gap-2 px-3.5 py-2.5 text-xs">
            <span className="text-[#b7b19e]">정규화 벡터 (합계 100%)</span>
            <code
              data-testid="normalized-vector"
              className="font-mono text-xs font-medium tabular-nums text-[#f2d593]"
            >
              w = [{vectorLabel}]
            </code>
          </div>

          {/* Speed (duration_scale) control */}
          <div className="border-t border-[#c9a662]/25 pt-3.5">
            <div className="mb-1.5 flex items-center justify-between gap-2">
              <label
                htmlFor="duration-scale-slider"
                className="flex items-center gap-1.5 text-sm font-medium text-[#f3ecd9]"
              >
                <Gauge className="h-3.5 w-3.5 text-[#f2d593]" aria-hidden="true" />
                <span>발화 속도</span>
                <span className="font-mono text-[11px] text-[#8e9cb8]">duration_scale</span>
              </label>
              <span
                data-testid="duration-scale-value"
                className="font-mono text-sm font-semibold tabular-nums text-[#f2d593]"
              >
                {durationScale.toFixed(2)}x
              </span>
            </div>

            <div className="relative flex h-5 items-center">
              <div
                aria-hidden="true"
                className="pointer-events-none absolute inset-x-0 h-2.5 overflow-hidden rounded-[2px] border border-[#c9a662]/35 bg-[#060c1a]"
              >
                <div
                  className="h-full transition-all duration-100"
                  style={{
                    width: `${((durationScale - 0.7) / (1.5 - 0.7)) * 100}%`,
                    background: 'linear-gradient(90deg, #9f7c3c 0%, #f2d593 100%)',
                  }}
                />
              </div>
              <input
                id="duration-scale-slider"
                type="range"
                min={0.7}
                max={1.5}
                step={0.05}
                value={durationScale}
                onChange={(e) => onChangeDurationScale(parseFloat(e.target.value))}
                className="jrpg-slider relative z-10 w-full"
              />
            </div>

            <div className="mt-1 flex items-center justify-between font-mono text-[11px] tabular-nums text-[#8e9cb8]">
              <span>0.7x (빠르게)</span>
              <span>기본 1.10x</span>
              <span>1.5x (여유롭게)</span>
            </div>
          </div>
        </div>
      </div>
    </section>
  );
}
