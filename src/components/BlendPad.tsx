import { useCallback, useRef, type KeyboardEvent, type PointerEvent } from 'react';
import { bilinearWeightsFromPad, padPositionFromWeights, type RawWeights } from '../engine/ttsCore';
import { SPEAKERS } from '../data/voices';

interface BlendPadProps {
  weights: Float32Array;
  onChange: (nextRaw: RawWeights) => void;
}

/**
 * Interactive 2D bilinear speaker blend pad.
 * Corner layout: TL=모험가(0), TR=마법사(3), BL=안내자(2), BR=학자(1).
 */
export function BlendPad({ weights, onChange }: BlendPadProps) {
  const padRef = useRef<HTMLDivElement | null>(null);
  const draggingRef = useRef(false);

  const pos = padPositionFromWeights(weights);

  const updateFromClientPoint = useCallback(
    (clientX: number, clientY: number) => {
      const el = padRef.current;
      if (!el) return;
      const rect = el.getBoundingClientRect();
      if (rect.width <= 0 || rect.height <= 0) return;
      const x = Math.min(1, Math.max(0, (clientX - rect.left) / rect.width));
      const y = Math.min(1, Math.max(0, (clientY - rect.top) / rect.height));
      onChange(bilinearWeightsFromPad(x, y));
    },
    [onChange]
  );

  const handlePointerDown = (e: PointerEvent<HTMLDivElement>) => {
    e.preventDefault();
    draggingRef.current = true;
    e.currentTarget.setPointerCapture(e.pointerId);
    updateFromClientPoint(e.clientX, e.clientY);
  };

  const handlePointerMove = (e: PointerEvent<HTMLDivElement>) => {
    if (!draggingRef.current) return;
    updateFromClientPoint(e.clientX, e.clientY);
  };

  const handlePointerUp = (e: PointerEvent<HTMLDivElement>) => {
    draggingRef.current = false;
    if (e.currentTarget.hasPointerCapture(e.pointerId)) {
      e.currentTarget.releasePointerCapture(e.pointerId);
    }
  };

  const handleKeyDown = (e: KeyboardEvent<HTMLDivElement>) => {
    const step = e.shiftKey ? 0.1 : 0.05;
    let nextX = pos.x;
    let nextY = pos.y;
    if (e.key === 'ArrowLeft') nextX = Math.max(0, nextX - step);
    else if (e.key === 'ArrowRight') nextX = Math.min(1, nextX + step);
    else if (e.key === 'ArrowUp') nextY = Math.max(0, nextY - step);
    else if (e.key === 'ArrowDown') nextY = Math.min(1, nextY + step);
    else return;
    e.preventDefault();
    onChange(bilinearWeightsFromPad(nextX, nextY));
  };

  const corners = [
    { speaker: SPEAKERS[0], trait: '남·밝음', posClass: 'top-2.5 left-2.5 text-left', glowAt: '0% 0%' },
    { speaker: SPEAKERS[3], trait: '남·침착', posClass: 'top-2.5 right-2.5 text-right', glowAt: '100% 0%' },
    { speaker: SPEAKERS[2], trait: '여·밝음', posClass: 'bottom-2.5 left-2.5 text-left', glowAt: '0% 100%' },
    { speaker: SPEAKERS[1], trait: '여·침착', posClass: 'bottom-2.5 right-2.5 text-right', glowAt: '100% 100%' },
  ];

  return (
    <div className="flex flex-col gap-2">
      <div className="flex items-center justify-between text-xs text-[#b7b19e]">
        <span className="font-medium text-[#e9dfc4]">2D 블렌드 패드</span>
        <span className="font-mono tabular-nums text-[11px] text-[#8e9cb8]">
          X {Math.round(pos.x * 100)}% · Y {Math.round(pos.y * 100)}%
        </span>
      </div>

      <div
        ref={padRef}
        role="application"
        tabIndex={0}
        aria-label="4화자 2D 블렌드 패드 (가로 밝음↔침착, 세로 남성↔여성)"
        data-testid="blend-pad"
        onPointerDown={handlePointerDown}
        onPointerMove={handlePointerMove}
        onPointerUp={handlePointerUp}
        onPointerCancel={handlePointerUp}
        onKeyDown={handleKeyDown}
        className="jrpg-recess relative aspect-square w-full touch-none select-none overflow-hidden cursor-crosshair focus-visible:outline-2 focus-visible:outline-offset-2 focus-visible:outline-[#f2d593]"
      >
        {/* Dynamic corner radiance proportional to speaker weight */}
        {corners.map(({ speaker, glowAt }) => {
          const w = weights[speaker.id] ?? 0;
          return (
            <div
              key={speaker.id}
              aria-hidden="true"
              className="pointer-events-none absolute inset-0 transition-opacity duration-150"
              style={{
                opacity: Math.max(0.06, w * 0.72),
                background: `radial-gradient(circle at ${glowAt}, ${speaker.accentHex}88 0%, transparent 62%)`,
              }}
            />
          );
        })}

        {/* Subtle geometric coordinate grid */}
        <svg className="pointer-events-none absolute inset-0 h-full w-full" aria-hidden="true">
          <line x1="50%" y1="0%" x2="50%" y2="100%" stroke="rgba(201,166,98,0.22)" strokeDasharray="3 4" />
          <line x1="0%" y1="50%" x2="100%" y2="50%" stroke="rgba(201,166,98,0.22)" strokeDasharray="3 4" />
          <line x1="25%" y1="0%" x2="25%" y2="100%" stroke="rgba(201,166,98,0.08)" />
          <line x1="75%" y1="0%" x2="75%" y2="100%" stroke="rgba(201,166,98,0.08)" />
          <line x1="0%" y1="25%" x2="100%" y2="25%" stroke="rgba(201,166,98,0.08)" />
          <line x1="0%" y1="75%" x2="100%" y2="75%" stroke="rgba(201,166,98,0.08)" />
          <rect
            x="10"
            y="10"
            width="calc(100% - 20px)"
            height="calc(100% - 20px)"
            fill="none"
            stroke="rgba(243,236,217,0.08)"
          />
          {/* Live guide lines to reticle */}
          <line
            x1={`${pos.x * 100}%`}
            y1="0%"
            x2={`${pos.x * 100}%`}
            y2="100%"
            stroke="rgba(242,213,147,0.28)"
            strokeWidth="1"
          />
          <line
            x1="0%"
            y1={`${pos.y * 100}%`}
            x2="100%"
            y2={`${pos.y * 100}%`}
            stroke="rgba(242,213,147,0.28)"
            strokeWidth="1"
          />
        </svg>

        {/* Subtle axis edge labels: 가로(밝음 ↔ 침착), 세로(남성 ↔ 여성) */}
        <span
          aria-hidden="true"
          className="pointer-events-none absolute top-1.5 left-1/2 -translate-x-1/2 text-[10px] font-medium tracking-wider text-[#c9a662]/75"
        >
          남성
        </span>
        <span
          aria-hidden="true"
          className="pointer-events-none absolute bottom-1.5 left-1/2 -translate-x-1/2 text-[10px] font-medium tracking-wider text-[#c9a662]/75"
        >
          여성
        </span>
        <span
          aria-hidden="true"
          className="pointer-events-none absolute top-1/2 left-2 -translate-y-1/2 text-[10px] font-medium tracking-wider text-[#c9a662]/75"
        >
          밝음
        </span>
        <span
          aria-hidden="true"
          className="pointer-events-none absolute top-1/2 right-2 -translate-y-1/2 text-[10px] font-medium tracking-wider text-[#c9a662]/75"
        >
          침착
        </span>

        {/* Four speaker corner labels */}
        {corners.map(({ speaker, trait, posClass }) => {
          const pct = Math.round((weights[speaker.id] ?? 0) * 100);
          const isStrong = pct >= 35;
          return (
            <div key={speaker.id} className={`pointer-events-none absolute ${posClass}`}>
              <div className="flex items-center gap-1">
                <span
                  className={`text-xs font-semibold transition-colors ${
                    isStrong ? 'text-[#fff4d6]' : 'text-[#c8c1ad]/80'
                  }`}
                >
                  {speaker.name}
                </span>
              </div>
              <div className="text-[9px] leading-tight text-[#8e9cb8]/85">{trait}</div>
              <div
                className="font-mono text-[11px] tabular-nums"
                style={{ color: isStrong ? speaker.accentHex : 'rgba(183,177,158,0.72)' }}
              >
                {pct}%
              </div>
            </div>
          );
        })}

        {/* Diamond JRPG cursor reticle */}
        <div
          aria-hidden="true"
          className="pointer-events-none absolute -translate-x-1/2 -translate-y-1/2 transition-transform duration-75"
          style={{
            left: `${pos.x * 100}%`,
            top: `${pos.y * 100}%`,
          }}
        >
          <span className="absolute -inset-3 rounded-full border border-[#f2d593]/45 bg-[#f2d593]/10" />
          <span className="block h-3.5 w-3.5 rotate-45 border-2 border-[#fff7dc] bg-[#d8b878] shadow-[0_0_12px_rgba(242,213,147,0.85)]" />
        </div>
      </div>

      <p className="text-[11px] leading-relaxed text-[#8e9cb8]">
        가로(밝음 ↔ 침착) · 세로(남성 ↔ 여성) 축으로 드래그해 보간합니다.
      </p>
    </div>
  );
}
