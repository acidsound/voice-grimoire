import { useState, useEffect } from 'react';
import { Sparkles } from 'lucide-react';

interface PortraitFrameProps {
  src?: string;
  alt: string;
  label: string;
  accentHex: string;
  /** Optional 0..1 intensity for weight-reactive glow, border highlight, and opacity. */
  weight?: number;
  sizeClass?: string;
  /** Optional dual emblem colors when no portrait file is assigned yet. */
  secondaryAccentHex?: string;
  fallbackText?: string;
  active?: boolean;
  speaking?: boolean;
}

/**
 * 1:1 square portrait slot designed for `/portraits/{id}.png` drop-in replacement.
 * Gracefully renders a styled typographic emblem when no image exists or loading fails.
 */
export function PortraitFrame({
  src,
  alt,
  label,
  accentHex,
  weight,
  sizeClass = 'w-14 h-14',
  secondaryAccentHex,
  fallbackText,
  active = false,
  speaking = false,
}: PortraitFrameProps) {
  const [failed, setFailed] = useState(false);

  useEffect(() => {
    setFailed(false);
  }, [src]);

  const showImage = Boolean(src) && !failed;
  const clampedWeight = weight === undefined ? 1 : Math.min(1, Math.max(0, weight));
  const opacity = weight === undefined ? 1 : 0.42 + clampedWeight * 0.58;
  const glowStrength = active || speaking ? 0.55 : weight === undefined ? 0.12 : clampedWeight * 0.55;
  const borderColor =
    active || speaking
      ? '#f2d593'
      : weight !== undefined && clampedWeight > 0.15
        ? accentHex
        : 'rgba(201, 166, 98, 0.35)';

  return (
    <div
      className={`relative aspect-square shrink-0 overflow-hidden rounded-[4px] border transition-all duration-200 ${sizeClass}`}
      style={{
        borderColor,
        opacity,
        boxShadow:
          glowStrength > 0.08
            ? `0 0 ${Math.round(6 + glowStrength * 18)}px ${accentHex}${Math.round(glowStrength * 160)
                .toString(16)
                .padStart(2, '0')}, inset 0 0 0 1px rgba(243,236,217,0.22)`
            : 'inset 0 0 0 1px rgba(243,236,217,0.14)',
        transform: speaking ? 'scale(1.03)' : undefined,
      }}
    >
      {showImage ? (
        <img
          src={src}
          alt={alt}
          referrerPolicy="no-referrer"
          onError={() => setFailed(true)}
          className="h-full w-full object-cover object-top select-none"
          style={{
            filter:
              weight !== undefined
                ? `saturate(${(0.55 + clampedWeight * 0.55).toFixed(2)}) brightness(${(0.75 + clampedWeight * 0.3).toFixed(2)})`
                : undefined,
          }}
        />
      ) : (
        <div
          className="flex h-full w-full flex-col items-center justify-center p-1 text-center select-none"
          style={{
            background: secondaryAccentHex
              ? `linear-gradient(135deg, ${accentHex}44 0%, #0d1730 50%, ${secondaryAccentHex}44 100%)`
              : `radial-gradient(circle at 50% 35%, ${accentHex}40 0%, #0d1730 78%)`,
          }}
          aria-label={alt}
        >
          {fallbackText ? (
            <span
              className="font-dialogue text-lg font-bold leading-none text-[#f3ecd9]"
              style={{ textShadow: `0 0 10px ${accentHex}` }}
            >
              {fallbackText}
            </span>
          ) : (
            <Sparkles className="h-4 w-4 text-[#f2d593]/85" aria-hidden="true" />
          )}
          <span className="mt-1 line-clamp-1 text-[10px] leading-tight text-[#d8d0bd]/80">
            {label}
          </span>
        </div>
      )}

      {/* Fine inner gold bezel highlight */}
      <span
        aria-hidden="true"
        className="pointer-events-none absolute inset-0 rounded-[3px] ring-1 ring-inset ring-[#fff5d8]/15"
      />
    </div>
  );
}
