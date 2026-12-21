/**
 * Korean Text Normalization (numbers/units/dates), Exact 1:1 G2P Port of Python code/g2p.py,
 * Punctuation Slot Mapping (1/2/5/6), and >75-token Clause Splitting for Korean TTS v2.3.
 */

export const SPECIALS = ['<pad>', '<bos>', '<eos>', '<sp>', '<sil>', '<q>', '<ex>'] as const;
export const INITIALS = [
  'g', 'kk', 'n', 'd', 'tt', 'r', 'm', 'b', 'pp', 's', 'ss',
  'j', 'jj', 'ch', 'k', 't', 'p', 'h',
] as const;
export const VOWELS = [
  'a', 'ae', 'ya', 'yae', 'eo', 'e', 'yeo', 'ye', 'o', 'wa', 'wae',
  'oe', 'yo', 'u', 'wo', 'we', 'wi', 'yu', 'eu', 'ui', 'i',
] as const;
export const FINALS = ['g$', 'n$', 'd$', 'r$', 'm$', 'b$', 'ng$'] as const;

export const PHONEMES: readonly string[] = [...SPECIALS, ...INITIALS, ...VOWELS, ...FINALS];
export const PHONEME_TO_ID: Record<string, number> = Object.fromEntries(
  PHONEMES.map((p, i) => [p, i])
);

export const PUNCTUATION_SLOTS: Record<string, number> = {
  ',': 1,
  '.': 2,
  '?': 5,
  '!': 6,
};
export const MAX_TRAIN_TOKENS = 75;

// ---------------------------------------------------------------------------
// Hangul syllable structure & phonological tables (exact match to code/g2p.py)
// ---------------------------------------------------------------------------
const S_BASE = 0xac00;
const S_END = 0xd7a3;
const V_COUNT = 21;
const T_COUNT = 28;

const MEDIAL_JAMO = Array.from('ㅏㅐㅑㅒㅓㅔㅕㅖㅗㅘㅙㅚㅛㅜㅝㅞㅟㅠㅡㅢㅣ');

const INITIAL_PHONEME: (string | null)[] = [
  'g', 'kk', 'n', 'd', 'tt', 'r', 'm', 'b', 'pp', 's', 'ss',
  null, 'j', 'jj', 'ch', 'k', 't', 'p', 'h',
];
const MEDIAL_PHONEME: readonly string[] = VOWELS;

// Final indices
const F_NONE = 0;
const F_G = 1, F_KK = 2, F_GS = 3;
const F_N = 4, F_NJ = 5, F_NH = 6;
const F_D = 7, F_R = 8;
const F_RG = 9, F_RM = 10, F_RB = 11;
const F_RS = 12, F_RT = 13, F_RP = 14, F_RH = 15;
const F_M = 16, F_B = 17, F_BS = 18;
const F_S = 19, F_SS = 20, F_NG = 21;
const F_J = 22, F_CH = 23, F_K = 24, F_T = 25, F_P = 26, F_H = 27;

// Initial indices
const I_G = 0, I_N = 2, I_D = 3, I_R = 5, I_M = 6, I_B = 7;
const I_S = 9, I_NG = 11, I_J = 12, I_H = 18;

const DOUBLE_FINAL: Record<number, [number, number]> = {
  [F_GS]: [F_G, F_S],
  [F_NJ]: [F_N, F_J],
  [F_NH]: [F_N, F_H],
  [F_RG]: [F_R, F_G],
  [F_RM]: [F_R, F_M],
  [F_RB]: [F_R, F_B],
  [F_RS]: [F_R, F_S],
  [F_RT]: [F_R, F_T],
  [F_RP]: [F_R, F_P],
  [F_RH]: [F_R, F_H],
  [F_BS]: [F_B, F_S],
};

const DOUBLE_SIMPLIFY: Record<number, number> = {
  [F_GS]: F_G,
  [F_NJ]: F_N,
  [F_NH]: F_N,
  [F_RG]: F_G,
  [F_RM]: F_M,
  [F_RB]: F_R,
  [F_RS]: F_R,
  [F_RT]: F_R,
  [F_RP]: F_B,
  [F_RH]: F_R,
  [F_BS]: F_B,
};

const FINAL_PHONEME: Record<number, string> = {
  [F_G]: 'g$', [F_KK]: 'g$', [F_K]: 'g$',
  [F_N]: 'n$',
  [F_D]: 'd$', [F_S]: 'd$', [F_SS]: 'd$', [F_J]: 'd$', [F_CH]: 'd$',
  [F_T]: 'd$', [F_H]: 'd$',
  [F_R]: 'r$',
  [F_M]: 'm$',
  [F_B]: 'b$', [F_P]: 'b$',
  [F_NG]: 'ng$',
};

const FINAL_TO_INITIAL: Record<number, string> = {
  [F_G]: 'g', [F_KK]: 'kk', [F_N]: 'n', [F_D]: 'd', [F_R]: 'r', [F_M]: 'm',
  [F_B]: 'b', [F_S]: 's', [F_SS]: 'ss', [F_J]: 'j', [F_CH]: 'ch',
  [F_K]: 'k', [F_T]: 't', [F_P]: 'p',
};

const NASALIZED: Record<number, string> = {
  [F_G]: 'ng$', [F_KK]: 'ng$', [F_K]: 'ng$', [F_GS]: 'ng$', [F_RG]: 'ng$',
  [F_D]: 'n$', [F_S]: 'n$', [F_SS]: 'n$', [F_J]: 'n$', [F_CH]: 'n$', [F_T]: 'n$',
  [F_B]: 'm$', [F_P]: 'm$', [F_RP]: 'm$', [F_BS]: 'm$',
};

const TENSIFYING_FINALS = new Set<number>([
  F_G, F_KK, F_K, F_D, F_S, F_SS, F_J, F_CH, F_T, F_B, F_P,
  F_GS, F_NJ, F_RG, F_RM, F_RB, F_RS, F_RT, F_RP, F_BS,
]);

const TENSE_OF: Record<string, string> = { g: 'kk', d: 'tt', b: 'pp', s: 'ss', j: 'jj' };
const TENSIFIABLE_INITIALS = new Set<number>([I_G, I_D, I_B, I_S, I_J]);
const PALATAL_MEDIALS = new Set<number>([2, 6, 12, 17, 20]);
const RG_R_STEMS = new Set<string>(['읽', '맑', '밝']);
const RB_B_STEMS = new Set<string>(['밟']);

export const PROPER_NOUNS: Record<string, readonly string[]> = {
  '코페르니쿠스': ['k', 'o', 'p', 'e', 'r', 'eu', 'n', 'i', 'k', 'u', 's', 'eu'],
  '아인슈타인': ['a', 'i', 'n$', 's', 'yu', 't', 'a', 'i', 'n$'],
  '셰익스피어': ['s', 'ye', 'i', 'g$', 'ss', 'eu', 'p', 'i', 'eo'],
  '베토벤': ['b', 'e', 't', 'o', 'b', 'e', 'n$'],
  '피카소': ['p', 'i', 'k', 'a', 's', 'o'],
  '게르니카': ['g', 'e', 'r', 'eu', 'n', 'i', 'k', 'a'],
  '아리스토텔레스': ['a', 'r', 'i', 's', 'eu', 't', 'o', 't', 'e', 'r$', 'r', 'e', 's', 'eu'],
  '플라톤': ['p', 'eu', 'r$', 'r', 'a', 't', 'o', 'n$'],
  '뉴턴': ['n', 'yu', 't', 'eo', 'n$'],
  '서울': ['s', 'eo', 'u', 'r$'],
  '부산': ['b', 'u', 's', 'a', 'n$'],
  '경복궁': ['g', 'yeo', 'ng$', 'b', 'o', 'g$', 'kk', 'u', 'ng$'],
  '제주도': ['j', 'e', 'j', 'u', 'd', 'o'],
  '한라산': ['h', 'a', 'r$', 'r', 'a', 's', 'a', 'n$'],
};
const PROPER_KEYS = Object.keys(PROPER_NOUNS).sort((a, b) => b.length - a.length);

const FINALS_SET = new Set<string>(FINALS);
const VOWELS_SET = new Set<string>(VOWELS);
const FINAL_TO_INITIAL_PHONEME: Record<string, string> = {
  'g$': 'g', 'n$': 'n', 'd$': 'd', 'r$': 'r', 'm$': 'm', 'b$': 'b',
};
const NASALIZED_PHONEME: Record<string, string> = {
  'g$': 'ng$', 'd$': 'n$', 'b$': 'm$',
};
const DIGIT_READING = '공일이삼사오육칠팔구';
const LETTER_READING: Record<string, string> = {
  a: '에이', b: '비', c: '씨', d: '디', e: '이', f: '에프',
  g: '지', h: '에이치', i: '아이', j: '제이', k: '케이',
  l: '엘', m: '엠', n: '엔', o: '오', p: '피', q: '큐',
  r: '알', s: '에스', t: '티', u: '유', v: '브이',
  w: '더블유', x: '엑스', y: '와이', z: '지',
};
const JAMO_READING: Record<string, string> = {
  'ㄱ': '기역', 'ㄲ': '쌍기역', 'ㄴ': '니은', 'ㄷ': '디귿', 'ㄸ': '쌍디귿',
  'ㄹ': '리을', 'ㅁ': '미음', 'ㅂ': '비읍', 'ㅃ': '쌍비읍', 'ㅅ': '시옷',
  'ㅆ': '쌍시옷', 'ㅇ': '이응', 'ㅈ': '지읒', 'ㅉ': '쌍지읒', 'ㅊ': '치읓',
  'ㅋ': '키읔', 'ㅌ': '티읕', 'ㅍ': '피읖', 'ㅎ': '히읗',
};
const BOUNDARY_PUNCT = new Set<string>(Array.from('.,;:…·'));
const SILENT_PUNCT = new Set<string>(Array.from('"\'“”‘’«»()[]{}<>-–—/\\|@#^&*_+=~`'));

interface Syllable {
  char: string;
  initial: number;
  medial: number;
  final: number;
  initialPhoneme: string | null;
  finalPhoneme: string | null;
}

function isSyllable(ch: string): boolean {
  if (ch.length !== 1) return false;
  const code = ch.charCodeAt(0);
  return code >= S_BASE && code <= S_END;
}

function decomposeIndices(ch: string): [number, number, number] {
  const code = ch.charCodeAt(0) - S_BASE;
  const initial = Math.floor(code / (V_COUNT * T_COUNT));
  const rest = code % (V_COUNT * T_COUNT);
  const medial = Math.floor(rest / T_COUNT);
  const final = rest % T_COUNT;
  return [initial, medial, final];
}

function vowelPhoneme(syl: Syllable): string {
  if (syl.initial !== I_NG) {
    if (syl.medial === 7) return 'e';
    if (syl.medial === 19) return 'i';
  }
  return MEDIAL_PHONEME[syl.medial];
}

function initialPhoneme(syl: Syllable): string | null {
  if (syl.initialPhoneme !== null) return syl.initialPhoneme || null;
  return INITIAL_PHONEME[syl.initial];
}

function finalPhoneme(syl: Syllable): string | null {
  if (syl.finalPhoneme !== null) return syl.finalPhoneme || null;
  if (syl.final === F_NONE) return null;
  if (syl.final in DOUBLE_SIMPLIFY) {
    if (RB_B_STEMS.has(syl.char) && syl.final === F_RB) return 'b$';
    return FINAL_PHONEME[DOUBLE_SIMPLIFY[syl.final]];
  }
  return FINAL_PHONEME[syl.final];
}

function palatalized(fin: number, medial: number): string | null {
  if (!PALATAL_MEDIALS.has(medial)) return null;
  if (fin === F_D) return 'j';
  if (fin === F_T) return 'ch';
  return null;
}

function aspirated(fin: number, nextMedial: number): string | null {
  if (fin === F_G || fin === F_KK || fin === F_K) return 'k';
  if (fin === F_B || fin === F_P) return 'p';
  if (fin === F_J || fin === F_CH) return 'ch';
  if (fin === F_D || fin === F_T) return PALATAL_MEDIALS.has(nextMedial) ? 'ch' : 't';
  if (fin === F_S || fin === F_SS) return 't';
  return null;
}

function applyPair(cur: Syllable, nxt: Syllable): void {
  const fin = cur.final;
  const ini = nxt.initial;
  if (fin === F_NONE) return;

  if (ini === I_NG) {
    if (fin === F_NG) return;
    if (fin === F_H) {
      cur.final = F_NONE;
      return;
    }
    if (fin in DOUBLE_FINAL) {
      const [first, second] = DOUBLE_FINAL[fin];
      if (second === F_H) {
        cur.final = F_NONE;
        nxt.initialPhoneme = FINAL_TO_INITIAL[first];
        return;
      }
      cur.final = first;
      let moved = palatalized(second, nxt.medial) ?? FINAL_TO_INITIAL[second];
      if ((first === F_G || first === F_B) && moved in TENSE_OF) {
        moved = TENSE_OF[moved];
      }
      nxt.initialPhoneme = moved;
      return;
    }
    nxt.initialPhoneme = palatalized(fin, nxt.medial) ?? FINAL_TO_INITIAL[fin];
    cur.final = F_NONE;
    return;
  }

  if (ini === I_H) {
    if (fin in DOUBLE_FINAL) {
      const [first, second] = DOUBLE_FINAL[fin];
      const asp = aspirated(second, nxt.medial);
      if (asp !== null) {
        cur.final = first;
        nxt.initialPhoneme = asp;
      }
      return;
    }
    const asp = aspirated(fin, nxt.medial);
    if (asp !== null) {
      cur.final = F_NONE;
      nxt.initialPhoneme = asp;
    }
    return;
  }

  if (fin === F_H || fin === F_NH || fin === F_RH) {
    const survivor = fin === F_H ? F_NONE : DOUBLE_FINAL[fin][0];
    if (ini === I_G || ini === I_D || ini === I_B || ini === I_J) {
      cur.final = survivor;
      const aspMap: Record<string, string> = { g: 'k', d: 't', b: 'p', j: 'ch' };
      nxt.initialPhoneme = aspMap[INITIAL_PHONEME[ini]!];
    } else if (ini === I_S) {
      cur.final = survivor;
      nxt.initialPhoneme = 'ss';
    } else if (ini === I_N || ini === I_M || ini === I_R) {
      cur.final = fin === F_H ? F_N : survivor;
      if (cur.final === F_R && (ini === I_N || ini === I_R)) {
        nxt.initialPhoneme = 'r';
      } else if (ini === I_R) {
        nxt.initialPhoneme = 'n';
      }
    }
    return;
  }

  if (ini === I_N || ini === I_M) {
    if (fin in NASALIZED) {
      cur.finalPhoneme = NASALIZED[fin];
      return;
    }
    if (ini === I_N && finalPhoneme(cur) === 'r$') {
      nxt.initialPhoneme = 'r';
      return;
    }
  } else if (ini === I_R) {
    if (fin in NASALIZED) {
      cur.finalPhoneme = NASALIZED[fin];
      nxt.initialPhoneme = 'n';
      return;
    }
    const simplified = DOUBLE_SIMPLIFY[fin] ?? fin;
    if (simplified === F_N) {
      cur.finalPhoneme = 'r$';
      nxt.initialPhoneme = 'r';
      return;
    }
    if (simplified === F_M || simplified === F_NG) {
      nxt.initialPhoneme = 'n';
      return;
    }
    if (simplified === F_R) return;
  }

  if (TENSIFIABLE_INITIALS.has(ini) && TENSIFYING_FINALS.has(fin)) {
    if (fin === F_RG && RG_R_STEMS.has(cur.char) && (ini === I_G || ini === I_J)) {
      cur.finalPhoneme = 'r$';
    }
    nxt.initialPhoneme = TENSE_OF[INITIAL_PHONEME[ini]!];
  }
}

function wordPhonemes(word: string): string[] {
  const syllables: Syllable[] = Array.from(word).map((ch) => {
    const [i, m, f] = decomposeIndices(ch);
    return { char: ch, initial: i, medial: m, final: f, initialPhoneme: null, finalPhoneme: null };
  });
  for (let i = 0; i + 1 < syllables.length; i++) {
    applyPair(syllables[i], syllables[i + 1]);
  }
  const phones: string[] = [];
  for (const syl of syllables) {
    const ini = initialPhoneme(syl);
    if (ini) phones.push(ini);
    phones.push(vowelPhoneme(syl));
    const fin = finalPhoneme(syl);
    if (fin) phones.push(fin);
  }
  return phones;
}

function joinSegments(leftIn: string[], rightIn: string[]): string[] {
  if (leftIn.length === 0 || rightIn.length === 0) return [...leftIn, ...rightIn];
  const left = [...leftIn];
  const right = [...rightIn];
  const last = left[left.length - 1];
  const first = right[0];
  if (FINALS_SET.has(last) && VOWELS_SET.has(first)) {
    if (last !== 'ng$') {
      let moved = FINAL_TO_INITIAL_PHONEME[last];
      if (moved === 'd' && (first === 'ya' || first === 'yeo' || first === 'yo' || first === 'yu' || first === 'i')) {
        moved = 'j';
      }
      left.pop();
      right.unshift(moved);
    }
  } else if (last in NASALIZED_PHONEME && (first === 'n' || first === 'm')) {
    left[left.length - 1] = NASALIZED_PHONEME[last];
  } else if (last in NASALIZED_PHONEME && first === 'r') {
    left[left.length - 1] = NASALIZED_PHONEME[last];
    right[0] = 'n';
  } else if (last === 'n$' && first === 'r') {
    left[left.length - 1] = 'r$';
    right[0] = 'r';
  } else if (last === 'r$' && first === 'n') {
    right[0] = 'r';
  } else if ((last === 'm$' || last === 'ng$') && first === 'r') {
    right[0] = 'n';
  } else if (last in NASALIZED_PHONEME && first in TENSE_OF) {
    right[0] = TENSE_OF[first];
  }
  return [...left, ...right];
}

function tokenPhonemes(token: string): string[] {
  const segments: string[][] = [];
  let i = 0;
  while (i < token.length) {
    const match = PROPER_KEYS.find((k) => token.startsWith(k, i));
    if (match !== undefined) {
      segments.push([...PROPER_NOUNS[match]]);
      i += match.length;
      continue;
    }
    let j = i + 1;
    while (j < token.length && !PROPER_KEYS.some((k) => token.startsWith(k, j))) {
      j++;
    }
    segments.push(wordPhonemes(token.slice(i, j)));
    i = j;
  }
  let phones: string[] = [];
  for (const seg of segments) {
    phones = joinSegments(phones, seg);
  }
  return phones;
}

/** Exact 1:1 port of Python code/g2p.py:g2p(text). */
export function g2p(text: string): string[] {
  const phones: string[] = [];
  const token: string[] = [];
  let needSpace = false;

  const flushToken = () => {
    if (token.length === 0) return;
    if (
      needSpace &&
      phones.length > 0 &&
      phones[phones.length - 1] !== '<sp>' &&
      phones[phones.length - 1] !== '<q>' &&
      phones[phones.length - 1] !== '<ex>'
    ) {
      phones.push('<sp>');
    }
    phones.push(...tokenPhonemes(token.join('')));
    token.length = 0;
    needSpace = false;
  };

  const chars = Array.from(text);
  for (let idx = 0; idx < chars.length; idx++) {
    const ch = chars[idx];
    if (isSyllable(ch)) {
      token.push(ch);
    } else if (/\s/.test(ch)) {
      flushToken();
      needSpace = true;
    } else if (ch === '?' || ch === '!' || ch === '？' || ch === '！') {
      flushToken();
      const prosody = ch === '?' || ch === '？' ? '<q>' : '<ex>';
      if (phones.length === 0 || phones[phones.length - 1] !== prosody) {
        phones.push(prosody);
      }
      needSpace = false;
    } else if (ch >= '0' && ch <= '9') {
      token.push(DIGIT_READING[ch.charCodeAt(0) - 48]);
    } else if (ch === '.' && token.length > 0 && idx + 1 < chars.length && chars[idx + 1] >= '0' && chars[idx + 1] <= '9') {
      token.push('점');
    } else if (ch === ',' && token.length > 0 && idx + 1 < chars.length && chars[idx + 1] >= '0' && chars[idx + 1] <= '9') {
      // thousands separator skipped
    } else if (ch === '%') {
      token.push('퍼', '센', '트');
    } else if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z')) {
      token.push(...Array.from(LETTER_READING[ch.toLowerCase()]));
    } else if (ch in JAMO_READING) {
      token.push(...Array.from(JAMO_READING[ch]));
    } else if (MEDIAL_JAMO.includes(ch)) {
      const medial = MEDIAL_JAMO.indexOf(ch);
      token.push(String.fromCharCode(S_BASE + (I_NG * V_COUNT + medial) * T_COUNT));
    } else if (BOUNDARY_PUNCT.has(ch)) {
      flushToken();
      needSpace = true;
    } else if (SILENT_PUNCT.has(ch)) {
      // silent
    }
  }
  flushToken();
  return phones;
}

/** Exact 1:1 port of Python code/g2p.py:g2p_ids(text, add_special_tokens). */
export function g2pIds(text: string, addSpecialTokens = false): number[] {
  const ids = g2p(text).map((p) => PHONEME_TO_ID[p]);
  return addSpecialTokens ? [PHONEME_TO_ID['<bos>'], ...ids, PHONEME_TO_ID['<eos>']] : ids;
}

// ---------------------------------------------------------------------------
// Korean Number / Unit / Date Frontend Normalizer (for natural TTS reading)
// ---------------------------------------------------------------------------
const SINO_DIGITS = ['', '일', '이', '삼', '사', '오', '육', '칠', '팔', '구'];
const SINO_SMALL = ['', '십', '백', '천'];
const SINO_BIG = ['', '만', '억', '조'];

const NATIVE_UNITS = ['', '하나', '둘', '셋', '넷', '다섯', '여섯', '일곱', '여덟', '아홉'];
const NATIVE_UNITS_MOD = ['', '한', '두', '세', '네', '다섯', '여섯', '일곱', '여덟', '아홉'];
const NATIVE_TENS = ['', '열', '스물', '서른', '마흔', '쉰', '예순', '일흔', '여든', '아흔'];

const NATIVE_COUNTERS = new Set<string>([
  '시', '개', '명', '마리', '권', '잔', '살', '번', '가지', '대', '병', '벌',
  '송이', '채', '척', '켤레', '장', '달', '시간', '분쯤', '곳', '군데', '줄', '조각', '쪽',
]);

export function intToSinoKorean(n: number): string {
  if (!Number.isFinite(n) || n < 0) return '영';
  if (n === 0) return '영';
  let s = Math.floor(n).toString();
  const groups: string[] = [];
  let gIdx = 0;
  while (s.length > 0) {
    const chunk = s.slice(Math.max(0, s.length - 4));
    s = s.slice(0, Math.max(0, s.length - 4));
    const val = parseInt(chunk, 10);
    if (val > 0) {
      let part = '';
      for (let i = 0; i < chunk.length; i++) {
        const d = chunk.charCodeAt(i) - 48;
        const pos = chunk.length - 1 - i;
        if (d === 0) continue;
        if (d === 1 && pos > 0) {
          part += SINO_SMALL[pos];
        } else {
          part += SINO_DIGITS[d] + SINO_SMALL[pos];
        }
      }
      if (gIdx === 1 && val === 1) {
        groups.unshift('만');
      } else {
        groups.unshift(part + (SINO_BIG[gIdx] ?? ''));
      }
    }
    gIdx++;
  }
  return groups.join('');
}

export function intToNativeKorean(n: number, modifier = true): string {
  if (n <= 0 || n >= 100) return intToSinoKorean(n);
  if (n === 20 && modifier) return '스무';
  const tens = Math.floor(n / 10);
  const ones = n % 10;
  const uTable = modifier ? NATIVE_UNITS_MOD : NATIVE_UNITS;
  return NATIVE_TENS[tens] + uTable[ones];
}

function readDecimalDigits(frac: string): string {
  return Array.from(frac)
    .map((c) => (c === '0' ? '영' : SINO_DIGITS[c.charCodeAt(0) - 48] ?? ''))
    .join('');
}

/**
 * Normalizes Korean dates, times, percentages, decimals, counters, and numbers into Hangul
 * while preserving , . ? ! punctuation slots.
 */
export function normalizeKoreanFrontend(input: string): string {
  let text = input.normalize('NFC').trim();
  // Map full-width punctuation and ellipsis
  text = text.replace(/？/g, '?').replace(/！/g, '!').replace(/。/g, '.').replace(/，/g, ',');
  text = text.replace(/\.{2,}|…/g, ', ');

  // 1. ISO / slash dates: 2026-12-22 or 2026/12/22 -> 이천이십육년 십이월 이십이일
  text = text.replace(/(\d{4})[-./](\d{1,2})[-./](\d{1,2})/g, (_, y, m, d) => {
    const month = parseInt(m, 10);
    const monthStr = month === 6 ? '유' : month === 10 ? '시' : intToSinoKorean(month);
    return `${intToSinoKorean(parseInt(y, 10))}년 ${monthStr}월 ${intToSinoKorean(parseInt(d, 10))}일`;
  });

  // 2. Korean month special readings: 6월 -> 유월, 10월 -> 시월
  text = text.replace(/(^|[^\d])(6|10)월/g, (_, pre, m) => `${pre}${m === '6' ? '유' : '시'}월`);

  // 3. Time hh:mm -> Native hour + Sino minute
  text = text.replace(/(\d{1,2}):(\d{2})/g, (_, h, m) => {
    const hv = parseInt(h, 10);
    const mv = parseInt(m, 10);
    const hStr = `${intToNativeKorean(hv, true)}시`;
    return mv === 0 ? hStr : `${hStr} ${intToSinoKorean(mv)}분`;
  });

  // 4. Remove thousands commas inside numbers: 1,250 -> 1250
  text = text.replace(/(\d),(\d{3})(?!\d)/g, '$1$2');
  text = text.replace(/(\d),(\d{3})(?!\d)/g, '$1$2');

  // 5. Decimals with optional % / units: 3.5% -> 삼점오 퍼센트
  text = text.replace(/(\d+)\.(\d+)%/g, (_, a, b) => `${intToSinoKorean(parseInt(a, 10))}점${readDecimalDigits(b)}퍼센트`);
  text = text.replace(/(\d+)\.(\d+)/g, (_, a, b) => `${intToSinoKorean(parseInt(a, 10))}점${readDecimalDigits(b)}`);

  // 6. Integer percentage: 85% -> 팔십오퍼센트
  text = text.replace(/(\d+)%/g, (_, a) => `${intToSinoKorean(parseInt(a, 10))}퍼센트`);

  // 7. Leading-zero numbers (e.g., 010) -> digit-by-digit 공일공
  text = text.replace(/(^|[^\d])(0\d+)/g, (_, pre, digits) => {
    const read = Array.from(digits as string).map((c) => DIGIT_READING[c.charCodeAt(0) - 48]).join('');
    return `${pre}${read}`;
  });

  // 8. Number + unit/counter (Native vs Sino-Korean)
  text = text.replace(/(\d+)\s*(시간|마리|가지|켤레|군데|조각|년|월|일|시|분|초|개|명|권|잔|살|번|대|병|벌|송이|채|척|장|달|곳|줄|쪽|원|킬로미터|미터|센티미터|킬로그램|그램|도|층|호|위|회|세)/g,
    (_, numStr, unit) => {
      const val = parseInt(numStr, 10);
      if (NATIVE_COUNTERS.has(unit) && val >= 1 && val <= 99) {
        return `${intToNativeKorean(val, true)}${unit}`;
      }
      return `${intToSinoKorean(val)}${unit}`;
    }
  );

  // 9. Remaining standalone integers -> Sino-Korean
  text = text.replace(/\d+/g, (m) => intToSinoKorean(parseInt(m, 10)));

  // 10. Common technical/English acronyms or letters -> Hangul via g2p letter table
  text = text.replace(/[A-Za-z]+/g, (word) =>
    Array.from(word.toLowerCase()).map((c) => LETTER_READING[c] ?? '').join('')
  );

  return text.replace(/\s+/g, ' ').trim();
}

// ---------------------------------------------------------------------------
// Punctuation-aware v2.3 token IDs & >75-token clause splitting
// ---------------------------------------------------------------------------
const CLEAN_RE = /[…:;"'()\[\]{}<>~\-—/\\|@#$%^&*_+=‘’“”！？。、·`]/g;
const CONJUNCTIVE_ENDINGS = ['는데', '지만', '으니', '해서', '어서', '아서', '다가', '더니', '며', '면', '고'];

/**
 * Converts Korean text into v2.3 phoneme IDs with punctuation slots (, -> 1, . -> 2, ? -> 5, ! -> 6).
 * Matches releases/v23-wasm-ready-20261222/code/punctuation_align.py:punctuation_ids.
 */
export function punctuationIds(rawText: string, normalizeNumbers = false): number[] {
  let text = normalizeNumbers ? normalizeKoreanFrontend(rawText) : rawText.normalize('NFC').trim();
  text = text.replace(/？/g, '?').replace(/！/g, '!').replace(/。/g, '.').replace(/，/g, ',');
  text = text.replace(CLEAN_RE, ' ').replace(/\s+/g, ' ').trim();

  const words = Array.from(text.matchAll(/[가-힣]+/g));
  if (words.length === 0) {
    throw new Error('합성할 한글 대사를 입력해 주세요.');
  }
  const ids: number[] = [4];
  for (let i = 0; i < words.length; i++) {
    const w = words[i];
    const start = w.index!;
    const end = start + w[0].length;
    ids.push(...g2pIds(w[0]));
    const isFinal = i + 1 === words.length;
    const gap = text.slice(end, isFinal ? undefined : words[i + 1].index!);
    let marks = gap.replace(/[^,.!?]/g, '');
    if (marks.length > 1) marks = marks[marks.length - 1];
    if (marks.length === 1) {
      ids.push(PUNCTUATION_SLOTS[marks]);
    } else if (!isFinal) {
      ids.push(3);
    }
  }
  ids.push(4);
  return ids;
}

function findClauseBoundary(text: string, ids: number[]): [string, string] | null {
  let bestScore = Infinity;
  let bestPair: [string, string] | null = null;
  for (const m of text.matchAll(/\s+/g)) {
    const idx = m.index!;
    const a = text.slice(0, idx).trim();
    const b = text.slice(idx + m[0].length).trim();
    if (!a || !b || Math.min(a.length, b.length) < 0.2 * text.length) continue;
    let left: number[], right: number[];
    try {
      left = punctuationIds(a, false);
      right = punctuationIds(b, false);
    } catch {
      continue;
    }
    const endsWithSlot = a[a.length - 1] in PUNCTUATION_SLOTS;
    const expected = endsWithSlot
      ? [...left.slice(0, -1), ...right.slice(1)]
      : [...left.slice(0, -1), 3, ...right.slice(1)];
    if (expected.length !== ids.length || !expected.every((v, k) => v === ids[k])) continue;

    let score = Math.abs(left.length - right.length) / ids.length;
    if (/[.,?!…]$/.test(a)) {
      score -= 0.8;
    } else if (CONJUNCTIVE_ENDINGS.some((e) => a.endsWith(e))) {
      score -= 0.4;
    }
    if (score < bestScore) {
      bestScore = score;
      bestPair = [a, b];
    }
  }
  return bestPair;
}

export interface TokenizedClause {
  text: string;
  ids: Int32Array;
}

/**
 * Splits normalized Korean input into sentences, and recursively splits any sentence > 75 tokens
 * at natural clause/word boundaries (matching infer_v23.py clause_split).
 */
export function prepareV23Clauses(rawText: string): {
  normalized: string;
  clauses: TokenizedClause[];
} {
  const normalized = normalizeKoreanFrontend(rawText);
  if (!normalized) return { normalized: '', clauses: [] };

  // Split into sentence chunks on . ? ! boundaries first
  const rawSentences = normalized
    .split(/(?<=[.?!])\s+/)
    .map((s) => s.trim())
    .filter((s) => /[가-힣]/.test(s));
  const sentences = rawSentences.length > 0 ? rawSentences : [normalized];

  const out: TokenizedClause[] = [];
  const emitRecursive = (piece: string) => {
    const ids = punctuationIds(piece, false);
    if (ids.length > MAX_TRAIN_TOKENS) {
      const split = findClauseBoundary(piece, ids);
      if (split) {
        emitRecursive(split[0]);
        emitRecursive(split[1]);
        return;
      }
    }
    out.push({ text: piece, ids: Int32Array.from(ids) });
  };

  for (const s of sentences) {
    emitRecursive(s);
  }
  return { normalized, clauses: out };
}
