import { useState, type FormEvent } from 'react';
import { BookmarkPlus, Trash2 } from 'lucide-react';
import { SPEAKERS, type VoicePreset } from '../data/voices';
import { normalizeVoiceWeights, weightsMatch, type RawWeights } from '../engine/ttsCore';
import { JrpgCornerFiligree } from './JrpgCornerFiligree';
import { PortraitFrame } from './PortraitFrame';

interface PresetPanelProps {
  presets: VoicePreset[];
  currentRawWeights: RawWeights;
  selectedPresetId: string | null;
  onSelectPreset: (preset: VoicePreset) => void;
  onAddCustomPreset: (name: string) => void;
  onDeleteCustomPreset: (id: string) => void;
}

/**
 * Middle-right Voice Preset Slot panel (built-in + localStorage custom presets).
 */
export function PresetPanel({
  presets,
  currentRawWeights,
  selectedPresetId,
  onSelectPreset,
  onAddCustomPreset,
  onDeleteCustomPreset,
}: PresetPanelProps) {
  const [newName, setNewName] = useState('');
  const [error, setError] = useState('');

  const handleSubmit = (e: FormEvent) => {
    e.preventDefault();
    const trimmed = newName.trim();
    if (!trimmed) {
      setError('프리셋 이름을 입력해 주세요.');
      return;
    }
    if (trimmed.length > 20) {
      setError('프리셋 이름은 20자 이내로 입력해 주세요.');
      return;
    }
    setError('');
    onAddCustomPreset(trimmed);
    setNewName('');
  };

  return (
    <section
      aria-labelledby="preset-panel-heading"
      className="jrpg-window jrpg-texture flex flex-col gap-3.5 p-4 sm:p-5"
    >
      <JrpgCornerFiligree />

      <div className="flex items-baseline justify-between gap-2 border-b border-[#c9a662]/30 pb-2.5">
        <div>
          <h2
            id="preset-panel-heading"
            className="font-dialogue text-lg font-bold tracking-wide text-[#f2d593]"
          >
            보이스 프리셋
          </h2>
          <p className="mt-0.5 text-xs text-[#9aa6c1]">
            슬롯을 선택해 화자 조합을 즉시 불러옵니다
          </p>
        </div>
        <span className="shrink-0 font-mono text-xs tabular-nums text-[#b7b19e]">
          {presets.length}개
        </span>
      </div>

      {/* Preset slot list — comfortably fits all 7 default presets cleanly */}
      <div
        role="list"
        aria-label="보이스 프리셋 목록"
        className="jrpg-scroll flex flex-1 flex-col gap-1.5 overflow-y-auto pr-1 lg:max-h-[420px]"
      >
        {presets.map((preset) => {
          const isActive = selectedPresetId
            ? preset.id === selectedPresetId
            : weightsMatch(preset.weights, currentRawWeights);
          const norm = normalizeVoiceWeights(preset.weights);
          const topIdx = getDominantIndex(norm);
          const accent = preset.accentHex ?? SPEAKERS[topIdx].accentHex;
          const secondaryAccent =
            preset.id === 'assistant' ? SPEAKERS[2].accentHex : undefined;
          const pctText = Array.from(norm)
            .map((v, i) => `${SPEAKERS[i].name[0]}${Math.round(v * 100)}`)
            .join(' · ');

          return (
            <div
              key={preset.id}
              role="listitem"
              data-active={isActive ? 'true' : 'false'}
              className={`group relative flex items-center gap-2 rounded-[5px] border px-1.5 py-1 transition-all duration-150 ${
                isActive
                  ? 'border-[#f2d593] bg-gradient-to-r from-[#243968]/90 via-[#1a2c54]/90 to-[#111e3a]/90 shadow-[0_0_16px_rgba(242,213,147,0.16)]'
                  : 'border-[#c9a662]/24 bg-[#081022]/65 hover:border-[#c9a662]/65 hover:bg-[#111f40]/80'
              }`}
            >
              <button
                type="button"
                onClick={() => onSelectPreset(preset)}
                data-active={isActive ? 'true' : 'false'}
                aria-pressed={isActive}
                className="jrpg-cmd flex min-w-0 flex-1 items-center gap-2.5 rounded-[4px] px-1 py-0.5 text-left focus-visible:outline-2 focus-visible:outline-offset-1 focus-visible:outline-[#f2d593]"
              >
                <span
                  aria-hidden="true"
                  className="jrpg-cursor shrink-0 text-xs leading-none text-[#f2d593]"
                >
                  ▸
                </span>

                <PortraitFrame
                  src={preset.portraitPath}
                  alt={`${preset.name} 프리셋 아이콘`}
                  label={preset.isCustom ? '커스텀' : preset.name.slice(0, 2)}
                  accentHex={accent}
                  secondaryAccentHex={secondaryAccent}
                  fallbackText={preset.id === 'assistant' ? '조' : preset.name.slice(0, 1)}
                  sizeClass="w-10 h-10"
                  active={isActive}
                />

                <div className="min-w-0 flex-1">
                  <div className="flex items-center gap-1.5">
                    <span
                      className={`truncate text-sm font-semibold ${
                        isActive ? 'text-[#fff4d6]' : 'text-[#ece4cf]'
                      }`}
                    >
                      {preset.name}
                    </span>
                    {preset.isCustom && (
                      <span className="shrink-0 text-[10px] font-medium text-[#c9a662]">
                        · 저장됨
                      </span>
                    )}
                  </div>
                  <div className="mt-0.5 truncate font-mono text-[11px] tabular-nums text-[#8e9cb8]">
                    {pctText}
                  </div>
                </div>
              </button>

              {preset.isCustom && (
                <button
                  type="button"
                  onClick={() => onDeleteCustomPreset(preset.id)}
                  aria-label={`${preset.name} 프리셋 삭제`}
                  className="mr-1 inline-flex h-8 w-8 shrink-0 items-center justify-center rounded-[4px] text-[#9aa6c1] transition-colors hover:bg-[#3a1d28]/70 hover:text-[#f59c9c] focus-visible:outline-2 focus-visible:outline-offset-1 focus-visible:outline-[#f2d593]"
                >
                  <Trash2 className="h-3.5 w-3.5" aria-hidden="true" />
                </button>
              )}
            </div>
          );
        })}
      </div>

      {/* Add custom preset form */}
      <form
        onSubmit={handleSubmit}
        className="flex flex-col gap-2 border-t border-[#c9a662]/30 pt-3"
        noValidate
      >
        <label
          htmlFor="custom-preset-name"
          className="text-xs font-medium text-[#e9dfc4]"
        >
          현재 조합을 커스텀 슬롯에 저장
        </label>
        <div className="flex items-center gap-2">
          <input
            id="custom-preset-name"
            type="text"
            value={newName}
            maxLength={20}
            placeholder="예: 밤의 순찰자"
            onChange={(e) => {
              setNewName(e.target.value);
              if (error) setError('');
            }}
            className="jrpg-recess min-w-0 flex-1 px-3 py-2 text-sm text-[#f3ecd9] placeholder:text-[#73809d] focus-visible:outline-2 focus-visible:outline-offset-1 focus-visible:outline-[#f2d593]"
          />
          <button
            type="submit"
            className="jrpg-cmd inline-flex shrink-0 items-center gap-1.5 whitespace-nowrap rounded-[4px] border border-[#f2d593]/80 bg-gradient-to-b from-[#304775] to-[#1a2b52] px-3.5 py-2 text-xs font-semibold text-[#fff4d6] transition-colors hover:from-[#3c578f] hover:to-[#223768] focus-visible:outline-2 focus-visible:outline-offset-2 focus-visible:outline-[#f2d593]"
          >
            <BookmarkPlus className="h-3.5 w-3.5 text-[#f2d593]" aria-hidden="true" />
            저장
          </button>
        </div>
        {error && (
          <p role="alert" className="text-xs text-[#f59c9c]">
            {error}
          </p>
        )}
      </form>
    </section>
  );
}

function getDominantIndex(norm: Float32Array): 0 | 1 | 2 | 3 {
  let best = 0;
  for (let i = 1; i < 4; i++) {
    if (norm[i] > norm[best]) best = i;
  }
  return best as 0 | 1 | 2 | 3;
}
