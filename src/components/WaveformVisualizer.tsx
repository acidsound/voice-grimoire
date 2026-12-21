import { useEffect, useRef } from 'react';

interface WaveformVisualizerProps {
  analyser: AnalyserNode | null;
  pcm: Float32Array | null;
  isPlaying: boolean;
  progress: number; // 0..1
  accentHex?: string;
}

/**
 * Retro-modern JRPG audio waveform & level meter rendered on a HiDPI canvas.
 * Shows live Web Audio AnalyserNode data while playing, or static PCM envelope when idle.
 */
export function WaveformVisualizer({
  analyser,
  pcm,
  isPlaying,
  progress,
  accentHex = '#f2d593',
}: WaveformVisualizerProps) {
  const canvasRef = useRef<HTMLCanvasElement | null>(null);

  useEffect(() => {
    const canvas = canvasRef.current;
    if (!canvas) return;
    const ctx = canvas.getContext('2d');
    if (!ctx) return;

    const dpr = Math.min(window.devicePixelRatio || 1, 2);
    const width = canvas.clientWidth || 420;
    const height = canvas.clientHeight || 52;
    if (canvas.width !== Math.round(width * dpr) || canvas.height !== Math.round(height * dpr)) {
      canvas.width = Math.round(width * dpr);
      canvas.height = Math.round(height * dpr);
    }
    ctx.setTransform(dpr, 0, 0, dpr, 0, 0);

    const drawStatic = () => {
      ctx.clearRect(0, 0, width, height);

      // Subtle centerline rule
      ctx.strokeStyle = 'rgba(201, 166, 98, 0.24)';
      ctx.lineWidth = 1;
      ctx.beginPath();
      ctx.moveTo(0, height / 2);
      ctx.lineTo(width, height / 2);
      ctx.stroke();

      const barCount = Math.max(36, Math.floor(width / 7));
      const step = width / barCount;
      const barWidth = Math.max(2, step - 3);

      for (let i = 0; i < barCount; i++) {
        let amp = 0.08;
        if (pcm && pcm.length > 0) {
          const start = Math.floor((i / barCount) * pcm.length);
          const end = Math.min(pcm.length, Math.floor(((i + 1) / barCount) * pcm.length));
          let peak = 0;
          for (let j = start; j < end; j += 4) {
            const v = Math.abs(pcm[j]);
            if (v > peak) peak = v;
          }
          amp = Math.max(0.06, Math.min(1, peak * 1.65));
        } else {
          // Gentle ornamental idle cadence line
          amp = 0.08 + Math.abs(Math.sin(i * 0.42)) * 0.09;
        }

        const barH = amp * (height - 10);
        const x = i * step + (step - barWidth) / 2;
        const y = (height - barH) / 2;
        const played = pcm && i / barCount <= progress;

        ctx.fillStyle = played
          ? accentHex
          : pcm
            ? 'rgba(201, 166, 98, 0.34)'
            : 'rgba(142, 156, 184, 0.26)';
        ctx.fillRect(x, y, barWidth, barH);
      }

      if (pcm && progress > 0 && progress < 1) {
        const cursorX = progress * width;
        ctx.fillStyle = '#fff5d6';
        ctx.fillRect(cursorX - 1, 2, 2, height - 4);
      }
    };

    if (!isPlaying || !analyser) {
      drawStatic();
      return;
    }

    const bufferLength = analyser.frequencyBinCount;
    const freqData = new Uint8Array(bufferLength);
    const timeData = new Uint8Array(bufferLength);
    let rafId = 0;

    // Precompute envelope bars from full synthesized PCM so pause frames remain visually legible
    const envelopeBars: number[] = [];
    const barCount = Math.max(44, Math.floor(width / 7));
    for (let i = 0; i < barCount; i++) {
      let amp = 0.08;
      if (pcm && pcm.length > 0) {
        const start = Math.floor((i / barCount) * pcm.length);
        const end = Math.min(pcm.length, Math.floor(((i + 1) / barCount) * pcm.length));
        let peak = 0;
        for (let j = start; j < end; j += 6) {
          const v = Math.abs(pcm[j]);
          if (v > peak) peak = v;
        }
        amp = Math.max(0.06, Math.min(1, peak * 1.65));
      }
      envelopeBars.push(amp);
    }

    const renderLive = () => {
      analyser.getByteFrequencyData(freqData);
      analyser.getByteTimeDomainData(timeData);

      ctx.clearRect(0, 0, width, height);

      // Centerline rule
      ctx.strokeStyle = 'rgba(201, 166, 98, 0.22)';
      ctx.lineWidth = 1;
      ctx.beginPath();
      ctx.moveTo(0, height / 2);
      ctx.lineTo(width, height / 2);
      ctx.stroke();

      // Background PCM envelope bars colored by playback progress + live bin shimmer
      const step = width / barCount;
      const barWidth = Math.max(2, step - 3);
      for (let i = 0; i < barCount; i++) {
        const binIdx = Math.min(bufferLength - 1, Math.floor((i / barCount) * (bufferLength * 0.45)));
        const liveLevel = freqData[binIdx] / 255;
        const barAmp = Math.max(envelopeBars[i], liveLevel * 0.85);
        const barH = Math.max(3, barAmp * (height - 10));
        const x = i * step + (step - barWidth) / 2;
        const y = (height - barH) / 2;
        const played = i / barCount <= progress;
        ctx.fillStyle = played
          ? accentHex
          : 'rgba(201, 166, 98, 0.28)';
        ctx.fillRect(x, y, barWidth, barH);
      }

      // Live crisp oscilloscope waveform overlay
      ctx.beginPath();
      ctx.strokeStyle = '#fff5d8';
      ctx.lineWidth = 1.4;
      ctx.shadowColor = accentHex;
      ctx.shadowBlur = 5;
      for (let i = 0; i < bufferLength; i++) {
        const x = (i / (bufferLength - 1)) * width;
        const v = (timeData[i] - 128) / 128;
        const y = height / 2 + v * (height * 0.44);
        if (i === 0) ctx.moveTo(x, y);
        else ctx.lineTo(x, y);
      }
      ctx.stroke();
      ctx.shadowBlur = 0;

      // Playback cursor needle
      const cursorX = progress * width;
      ctx.fillStyle = '#fff5d6';
      ctx.fillRect(cursorX - 1, 2, 2, height - 4);

      rafId = requestAnimationFrame(renderLive);
    };

    rafId = requestAnimationFrame(renderLive);
    return () => cancelAnimationFrame(rafId);
  }, [analyser, pcm, isPlaying, progress, accentHex]);

  return (
    <div className="jrpg-recess flex items-center gap-3 px-3 py-2">
      <canvas
        ref={canvasRef}
        data-testid="waveform-canvas"
        aria-label="실시간 음성 파형 및 레벨 미터"
        className="h-12 w-full"
      />
    </div>
  );
}
