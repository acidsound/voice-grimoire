import type { RawWeights } from '../engine/ttsCore';

export interface SpeakerDef {
  id: 0 | 1 | 2 | 3;
  key: 'adventurer' | 'scholar' | 'guide' | 'wizard';
  name: string;
  checkpoint: string;
  role: string;
  description: string;
  portraitPath: string;
  accentHex: string;
  accentSoft: string;
  glyph: string;
  baseHzLabel: string;
}

export interface VoicePreset {
  id: string;
  name: string;
  description: string;
  weights: RawWeights;
  durationScale?: number;
  /** True for user-created presets persisted in localStorage. */
  isCustom?: boolean;
  /** Only set when /portraits/{id}.png is bundled or supplied locally. */
  portraitPath?: string;
  accentHex?: string;
}

export interface SampleLine {
  id: 'declarative' | 'interrogative' | 'exclamatory';
  label: string;
  text: string;
}

/**
 * Fixed checkpoint ID order (0, 1, 2, 3) required by the parametric TTS model.
 */
export const SPEAKERS: readonly SpeakerDef[] = [
  {
    id: 0,
    key: 'adventurer',
    name: '모험가',
    checkpoint: 'voice4_adventurer',
    role: '활기찬 선봉',
    description: '활기찬 젊은 남성 모험가',
    portraitPath: './portraits/adventurer.png',
    accentHex: '#e6a84c',
    accentSoft: 'rgba(230, 168, 76, 0.25)',
    glyph: '검',
    baseHzLabel: '185 Hz',
  },
  {
    id: 1,
    key: 'scholar',
    name: '학자',
    checkpoint: 'voice5_scholar',
    role: '차분한 기록관',
    description: '차분하고 어른스러운 여성 학자',
    portraitPath: './portraits/scholar.png',
    accentHex: '#5ab4c6',
    accentSoft: 'rgba(90, 180, 198, 0.25)',
    glyph: '서',
    baseHzLabel: '220 Hz',
  },
  {
    id: 2,
    key: 'guide',
    name: '안내자',
    checkpoint: 'voice1_guide',
    role: '밝은 길잡이',
    description: '고음의 밝고 어린 여성 안내자',
    portraitPath: './portraits/guide.png',
    accentHex: '#63c497',
    accentSoft: 'rgba(99, 196, 151, 0.25)',
    glyph: '등',
    baseHzLabel: '295 Hz',
  },
  {
    id: 3,
    key: 'wizard',
    name: '마법사',
    checkpoint: 'voice7_wizard',
    role: '차분한 마도사',
    description: '중후하고 차분한 마법사',
    portraitPath: './portraits/wizard.png',
    accentHex: '#a38ce8',
    accentSoft: 'rgba(163, 140, 232, 0.25)',
    glyph: '성',
    baseHzLabel: '108 Hz',
  },
];

export const DEFAULT_PRESETS: readonly VoicePreset[] = [
  {
    id: 'adventurer',
    name: '모험가',
    description: '기본 화자 0 · 경쾌한 청년 톤',
    weights: [1, 0, 0, 0],
    portraitPath: './portraits/adventurer.png',
    accentHex: '#e6a84c',
  },
  {
    id: 'scholar',
    name: '학자',
    description: '기본 화자 1 · 차분한 해설 톤',
    weights: [0, 1, 0, 0],
    portraitPath: './portraits/scholar.png',
    accentHex: '#5ab4c6',
  },
  {
    id: 'guide',
    name: '안내자',
    description: '기본 화자 2 · 밝고 상냥한 톤',
    weights: [0, 0, 1, 0],
    portraitPath: './portraits/guide.png',
    accentHex: '#63c497',
  },
  {
    id: 'wizard',
    name: '마법사',
    description: '기본 화자 3 · 묵직한 저음 톤',
    weights: [0, 0, 0, 1],
    portraitPath: './portraits/wizard.png',
    accentHex: '#a38ce8',
  },
  {
    id: 'engineer',
    name: '여엔지니어',
    description: '모험가·학자 중심의 경쾌한 혼합',
    weights: [0.5, 0.5, 0.1, 0.2],
    portraitPath: './portraits/engineer.png',
    accentHex: '#df8c52',
  },
  {
    id: 'sage',
    name: '현자',
    description: '마법사·학자 중심의 깊은 울림',
    weights: [0.2, 0.3, 0.0, 0.5],
    portraitPath: './portraits/sage.png',
    accentHex: '#9d95d8',
  },
  {
    id: 'assistant',
    name: '밝은 조수',
    description: '학자·안내자 혼합 (public/portraits/assistant.png 교체 가능)',
    weights: [0.1, 0.6, 0.3, 0.0],
    // Omit default portraitPath to avoid a 404 until the user adds public/portraits/assistant.png;
    // the card displays a crisp dual-tone scholar/guide emblem instead.
    accentHex: '#5cc2b4',
  },
];

export const SAMPLE_LINES: readonly SampleLine[] = [
  {
    id: 'declarative',
    label: '평서',
    text: '고대 서고의 기록에 따르면, 잃어버린 성좌의 문은 자정이 되면 조용히 열린다고 합니다.',
  },
  {
    id: 'interrogative',
    label: '의문',
    text: '잠깐, 저 안쪽에서 울리는 종소리... 혹시 우리보다 먼저 도착한 일행이 있는 걸까요?',
  },
  {
    id: 'exclamatory',
    label: '감탄',
    text: '대단해! 마침내 네 가지 목소리의 파장이 하나로 완벽하게 공명하기 시작했어!',
  },
];

export const PRESET_STORAGE_KEY = 'voice_grimoire_custom_presets_v1';
