// Auto-generated from releases/v23-wasm-ready-20261222/weights_manifest.json
#pragma once
#include <stdint.h>

static constexpr uint32_t KTTS_BIN_SIZE = 6532800u;
static constexpr uint32_t KTTS_NUM_TENSORS = 324u;

struct TensorDesc {
    uint32_t data_offset;
    uint32_t scale_offset; // 0 if fp32
    uint32_t numel;
    uint16_t d0, d1, d2;
    uint8_t is_int8;
};

static constexpr TensorDesc KTTS_TENSORS[KTTS_NUM_TENSORS] = {
    {16u, 0u, 896u, 4u, 224u, 1u, 0u}, // 0: speakers.voice_vector
    {3600u, 0u, 4u, 4u, 1u, 1u, 0u}, // 1: student.means
    {3616u, 0u, 4u, 4u, 1u, 1u, 0u}, // 2: student.stds
    {3632u, 0u, 13568u, 53u, 256u, 1u, 0u}, // 3: student.base.embedding.weight
    {57904u, 254512u, 196608u, 256u, 256u, 3u, 1u}, // 4: student.base.encoder.0.conv.weight
    {255536u, 0u, 256u, 256u, 1u, 1u, 0u}, // 5: student.base.encoder.0.conv.bias
    {256560u, 0u, 256u, 256u, 1u, 1u, 0u}, // 6: student.base.encoder.0.norm.weight
    {257584u, 0u, 256u, 256u, 1u, 1u, 0u}, // 7: student.base.encoder.0.norm.bias
    {258608u, 455216u, 196608u, 256u, 256u, 3u, 1u}, // 8: student.base.encoder.1.conv.weight
    {456240u, 0u, 256u, 256u, 1u, 1u, 0u}, // 9: student.base.encoder.1.conv.bias
    {457264u, 0u, 256u, 256u, 1u, 1u, 0u}, // 10: student.base.encoder.1.norm.weight
    {458288u, 0u, 256u, 256u, 1u, 1u, 0u}, // 11: student.base.encoder.1.norm.bias
    {459312u, 655920u, 196608u, 256u, 256u, 3u, 1u}, // 12: student.base.encoder.2.conv.weight
    {656944u, 0u, 256u, 256u, 1u, 1u, 0u}, // 13: student.base.encoder.2.conv.bias
    {657968u, 0u, 256u, 256u, 1u, 1u, 0u}, // 14: student.base.encoder.2.norm.weight
    {658992u, 0u, 256u, 256u, 1u, 1u, 0u}, // 15: student.base.encoder.2.norm.bias
    {660016u, 856624u, 196608u, 256u, 256u, 3u, 1u}, // 16: student.base.encoder.3.conv.weight
    {857648u, 0u, 256u, 256u, 1u, 1u, 0u}, // 17: student.base.encoder.3.conv.bias
    {858672u, 0u, 256u, 256u, 1u, 1u, 0u}, // 18: student.base.encoder.3.norm.weight
    {859696u, 0u, 256u, 256u, 1u, 1u, 0u}, // 19: student.base.encoder.3.norm.bias
    {860720u, 926256u, 65536u, 256u, 256u, 1u, 1u}, // 20: student.base.duration_trunk.0.weight
    {927280u, 0u, 256u, 256u, 1u, 1u, 0u}, // 21: student.base.duration_trunk.0.bias
    {928304u, 0u, 256u, 256u, 1u, 1u, 0u}, // 22: student.base.duration_trunk.2.weight
    {929328u, 0u, 256u, 256u, 1u, 1u, 0u}, // 23: student.base.duration_trunk.2.bias
    {930352u, 0u, 256u, 1u, 256u, 1u, 0u}, // 24: student.base.duration_head.weight
    {931376u, 0u, 1u, 1u, 1u, 1u, 0u}, // 25: student.base.duration_head.bias
    {931392u, 0u, 14336u, 64u, 224u, 1u, 0u}, // 26: student.base.voice_encoder.weight
    {988736u, 0u, 64u, 64u, 1u, 1u, 0u}, // 27: student.base.voice_encoder.bias
    {988992u, 0u, 1024u, 4u, 256u, 1u, 0u}, // 28: student.base.speaker_embedding.weight
    {993088u, 0u, 32768u, 512u, 64u, 1u, 0u}, // 29: student.base.film.0.weight
    {1124160u, 0u, 512u, 512u, 1u, 1u, 0u}, // 30: student.base.film.0.bias
    {1126208u, 0u, 32768u, 512u, 64u, 1u, 0u}, // 31: student.base.film.1.weight
    {1257280u, 0u, 512u, 512u, 1u, 1u, 0u}, // 32: student.base.film.1.bias
    {1259328u, 0u, 32768u, 512u, 64u, 1u, 0u}, // 33: student.base.film.2.weight
    {1390400u, 0u, 512u, 512u, 1u, 1u, 0u}, // 34: student.base.film.2.bias
    {1392448u, 0u, 32768u, 512u, 64u, 1u, 0u}, // 35: student.base.film.3.weight
    {1523520u, 0u, 512u, 512u, 1u, 1u, 0u}, // 36: student.base.film.3.bias
    {1525568u, 1722176u, 196608u, 256u, 256u, 3u, 1u}, // 37: student.base.decoder.0.conv.weight
    {1723200u, 0u, 256u, 256u, 1u, 1u, 0u}, // 38: student.base.decoder.0.conv.bias
    {1724224u, 0u, 256u, 256u, 1u, 1u, 0u}, // 39: student.base.decoder.0.norm.weight
    {1725248u, 0u, 256u, 256u, 1u, 1u, 0u}, // 40: student.base.decoder.0.norm.bias
    {1726272u, 1922880u, 196608u, 256u, 256u, 3u, 1u}, // 41: student.base.decoder.1.conv.weight
    {1923904u, 0u, 256u, 256u, 1u, 1u, 0u}, // 42: student.base.decoder.1.conv.bias
    {1924928u, 0u, 256u, 256u, 1u, 1u, 0u}, // 43: student.base.decoder.1.norm.weight
    {1925952u, 0u, 256u, 256u, 1u, 1u, 0u}, // 44: student.base.decoder.1.norm.bias
    {1926976u, 2123584u, 196608u, 256u, 256u, 3u, 1u}, // 45: student.base.decoder.2.conv.weight
    {2124608u, 0u, 256u, 256u, 1u, 1u, 0u}, // 46: student.base.decoder.2.conv.bias
    {2125632u, 0u, 256u, 256u, 1u, 1u, 0u}, // 47: student.base.decoder.2.norm.weight
    {2126656u, 0u, 256u, 256u, 1u, 1u, 0u}, // 48: student.base.decoder.2.norm.bias
    {2127680u, 2324288u, 196608u, 256u, 256u, 3u, 1u}, // 49: student.base.decoder.3.conv.weight
    {2325312u, 0u, 256u, 256u, 1u, 1u, 0u}, // 50: student.base.decoder.3.conv.bias
    {2326336u, 0u, 256u, 256u, 1u, 1u, 0u}, // 51: student.base.decoder.3.norm.weight
    {2327360u, 0u, 256u, 256u, 1u, 1u, 0u}, // 52: student.base.decoder.3.norm.bias
    {2328384u, 2348864u, 20480u, 80u, 256u, 1u, 1u}, // 53: student.base.mel_head.weight
    {2349184u, 0u, 80u, 80u, 1u, 1u, 0u}, // 54: student.base.mel_head.bias
    {2349504u, 2451904u, 102400u, 256u, 80u, 5u, 1u}, // 55: student.base.postnet.0.weight
    {2452928u, 0u, 256u, 256u, 1u, 1u, 0u}, // 56: student.base.postnet.0.bias
    {2453952u, 2781632u, 327680u, 256u, 256u, 5u, 1u}, // 57: student.base.postnet.1.weight
    {2782656u, 0u, 256u, 256u, 1u, 1u, 0u}, // 58: student.base.postnet.1.bias
    {2783680u, 3111360u, 327680u, 256u, 256u, 5u, 1u}, // 59: student.base.postnet.2.weight
    {3112384u, 0u, 256u, 256u, 1u, 1u, 0u}, // 60: student.base.postnet.2.bias
    {3113408u, 3441088u, 327680u, 256u, 256u, 5u, 1u}, // 61: student.base.postnet.3.weight
    {3442112u, 0u, 256u, 256u, 1u, 1u, 0u}, // 62: student.base.postnet.3.bias
    {3443136u, 3545536u, 102400u, 80u, 256u, 5u, 1u}, // 63: student.base.postnet.4.weight
    {3545856u, 0u, 80u, 80u, 1u, 1u, 0u}, // 64: student.base.postnet.4.bias
    {3546176u, 0u, 12288u, 48u, 256u, 1u, 0u}, // 65: student.head.text.weight
    {3595328u, 0u, 48u, 48u, 1u, 1u, 0u}, // 66: student.head.text.bias
    {3595520u, 0u, 1152u, 48u, 24u, 1u, 0u}, // 67: student.head.context.weight
    {3600128u, 0u, 48u, 48u, 1u, 1u, 0u}, // 68: student.head.context.bias
    {3600320u, 0u, 6912u, 48u, 48u, 3u, 0u}, // 69: student.head.blocks.0.conv.weight
    {3627968u, 0u, 48u, 48u, 1u, 1u, 0u}, // 70: student.head.blocks.0.conv.bias
    {3628160u, 0u, 48u, 48u, 1u, 1u, 0u}, // 71: student.head.blocks.0.norm.weight
    {3628352u, 0u, 48u, 48u, 1u, 1u, 0u}, // 72: student.head.blocks.0.norm.bias
    {3628544u, 0u, 6912u, 48u, 48u, 3u, 0u}, // 73: student.head.blocks.1.conv.weight
    {3656192u, 0u, 48u, 48u, 1u, 1u, 0u}, // 74: student.head.blocks.1.conv.bias
    {3656384u, 0u, 48u, 48u, 1u, 1u, 0u}, // 75: student.head.blocks.1.norm.weight
    {3656576u, 0u, 48u, 48u, 1u, 1u, 0u}, // 76: student.head.blocks.1.norm.bias
    {3656768u, 0u, 6912u, 48u, 48u, 3u, 0u}, // 77: student.head.blocks.2.conv.weight
    {3684416u, 0u, 48u, 48u, 1u, 1u, 0u}, // 78: student.head.blocks.2.conv.bias
    {3684608u, 0u, 48u, 48u, 1u, 1u, 0u}, // 79: student.head.blocks.2.norm.weight
    {3684800u, 0u, 48u, 48u, 1u, 1u, 0u}, // 80: student.head.blocks.2.norm.bias
    {3684992u, 0u, 6912u, 48u, 48u, 3u, 0u}, // 81: student.head.blocks.3.conv.weight
    {3712640u, 0u, 48u, 48u, 1u, 1u, 0u}, // 82: student.head.blocks.3.conv.bias
    {3712832u, 0u, 48u, 48u, 1u, 1u, 0u}, // 83: student.head.blocks.3.norm.weight
    {3713024u, 0u, 48u, 48u, 1u, 1u, 0u}, // 84: student.head.blocks.3.norm.bias
    {3713216u, 0u, 48u, 48u, 1u, 1u, 0u}, // 85: student.head.norm.weight
    {3713408u, 0u, 48u, 48u, 1u, 1u, 0u}, // 86: student.head.norm.bias
    {3713600u, 0u, 96u, 2u, 48u, 1u, 0u}, // 87: student.head.readout.weight
    {3713984u, 0u, 2u, 2u, 1u, 1u, 0u}, // 88: student.head.readout.bias
    {3714000u, 0u, 5760u, 72u, 80u, 1u, 0u}, // 89: student.cond.emb
    {3737040u, 0u, 2304u, 256u, 9u, 1u, 0u}, // 90: student.cond.hidden.weight
    {3746256u, 0u, 224u, 224u, 1u, 1u, 0u}, // 91: vocoder.pre.bias
    {3747152u, 3872592u, 125440u, 224u, 80u, 7u, 1u}, // 92: vocoder.pre.weight
    {3873488u, 0u, 224u, 1u, 224u, 1u, 0u}, // 93: vocoder.blocks.0.up.0.log_alpha
    {3874384u, 0u, 112u, 112u, 1u, 1u, 0u}, // 94: vocoder.blocks.0.up.1.bias
    {3874832u, 4276240u, 401408u, 224u, 112u, 16u, 1u}, // 95: vocoder.blocks.0.up.1.weight
    {4277136u, 0u, 112u, 1u, 112u, 1u, 0u}, // 96: vocoder.blocks.0.blocks.0.layers.0.0.log_alpha
    {4277584u, 0u, 112u, 112u, 1u, 1u, 0u}, // 97: vocoder.blocks.0.blocks.0.layers.0.1.bias
    {4278032u, 4315664u, 37632u, 112u, 112u, 3u, 1u}, // 98: vocoder.blocks.0.blocks.0.layers.0.1.weight
    {4316112u, 0u, 112u, 1u, 112u, 1u, 0u}, // 99: vocoder.blocks.0.blocks.0.layers.0.2.log_alpha
    {4316560u, 0u, 112u, 112u, 1u, 1u, 0u}, // 100: vocoder.blocks.0.blocks.0.layers.0.3.bias
    {4317008u, 4354640u, 37632u, 112u, 112u, 3u, 1u}, // 101: vocoder.blocks.0.blocks.0.layers.0.3.weight
    {4355088u, 0u, 112u, 1u, 112u, 1u, 0u}, // 102: vocoder.blocks.0.blocks.0.layers.1.0.log_alpha
    {4355536u, 0u, 112u, 112u, 1u, 1u, 0u}, // 103: vocoder.blocks.0.blocks.0.layers.1.1.bias
    {4355984u, 4393616u, 37632u, 112u, 112u, 3u, 1u}, // 104: vocoder.blocks.0.blocks.0.layers.1.1.weight
    {4394064u, 0u, 112u, 1u, 112u, 1u, 0u}, // 105: vocoder.blocks.0.blocks.0.layers.1.2.log_alpha
    {4394512u, 0u, 112u, 112u, 1u, 1u, 0u}, // 106: vocoder.blocks.0.blocks.0.layers.1.3.bias
    {4394960u, 4432592u, 37632u, 112u, 112u, 3u, 1u}, // 107: vocoder.blocks.0.blocks.0.layers.1.3.weight
    {4433040u, 0u, 112u, 1u, 112u, 1u, 0u}, // 108: vocoder.blocks.0.blocks.0.layers.2.0.log_alpha
    {4433488u, 0u, 112u, 112u, 1u, 1u, 0u}, // 109: vocoder.blocks.0.blocks.0.layers.2.1.bias
    {4433936u, 4471568u, 37632u, 112u, 112u, 3u, 1u}, // 110: vocoder.blocks.0.blocks.0.layers.2.1.weight
    {4472016u, 0u, 112u, 1u, 112u, 1u, 0u}, // 111: vocoder.blocks.0.blocks.0.layers.2.2.log_alpha
    {4472464u, 0u, 112u, 112u, 1u, 1u, 0u}, // 112: vocoder.blocks.0.blocks.0.layers.2.3.bias
    {4472912u, 4510544u, 37632u, 112u, 112u, 3u, 1u}, // 113: vocoder.blocks.0.blocks.0.layers.2.3.weight
    {4510992u, 0u, 112u, 1u, 112u, 1u, 0u}, // 114: vocoder.blocks.0.blocks.1.layers.0.0.log_alpha
    {4511440u, 0u, 112u, 112u, 1u, 1u, 0u}, // 115: vocoder.blocks.0.blocks.1.layers.0.1.bias
    {4511888u, 4599696u, 87808u, 112u, 112u, 7u, 1u}, // 116: vocoder.blocks.0.blocks.1.layers.0.1.weight
    {4600144u, 0u, 112u, 1u, 112u, 1u, 0u}, // 117: vocoder.blocks.0.blocks.1.layers.0.2.log_alpha
    {4600592u, 0u, 112u, 112u, 1u, 1u, 0u}, // 118: vocoder.blocks.0.blocks.1.layers.0.3.bias
    {4601040u, 4688848u, 87808u, 112u, 112u, 7u, 1u}, // 119: vocoder.blocks.0.blocks.1.layers.0.3.weight
    {4689296u, 0u, 112u, 1u, 112u, 1u, 0u}, // 120: vocoder.blocks.0.blocks.1.layers.1.0.log_alpha
    {4689744u, 0u, 112u, 112u, 1u, 1u, 0u}, // 121: vocoder.blocks.0.blocks.1.layers.1.1.bias
    {4690192u, 4778000u, 87808u, 112u, 112u, 7u, 1u}, // 122: vocoder.blocks.0.blocks.1.layers.1.1.weight
    {4778448u, 0u, 112u, 1u, 112u, 1u, 0u}, // 123: vocoder.blocks.0.blocks.1.layers.1.2.log_alpha
    {4778896u, 0u, 112u, 112u, 1u, 1u, 0u}, // 124: vocoder.blocks.0.blocks.1.layers.1.3.bias
    {4779344u, 4867152u, 87808u, 112u, 112u, 7u, 1u}, // 125: vocoder.blocks.0.blocks.1.layers.1.3.weight
    {4867600u, 0u, 112u, 1u, 112u, 1u, 0u}, // 126: vocoder.blocks.0.blocks.1.layers.2.0.log_alpha
    {4868048u, 0u, 112u, 112u, 1u, 1u, 0u}, // 127: vocoder.blocks.0.blocks.1.layers.2.1.bias
    {4868496u, 4956304u, 87808u, 112u, 112u, 7u, 1u}, // 128: vocoder.blocks.0.blocks.1.layers.2.1.weight
    {4956752u, 0u, 112u, 1u, 112u, 1u, 0u}, // 129: vocoder.blocks.0.blocks.1.layers.2.2.log_alpha
    {4957200u, 0u, 112u, 112u, 1u, 1u, 0u}, // 130: vocoder.blocks.0.blocks.1.layers.2.3.bias
    {4957648u, 5045456u, 87808u, 112u, 112u, 7u, 1u}, // 131: vocoder.blocks.0.blocks.1.layers.2.3.weight
    {5045904u, 0u, 112u, 1u, 112u, 1u, 0u}, // 132: vocoder.blocks.0.blocks.2.layers.0.0.log_alpha
    {5046352u, 0u, 112u, 112u, 1u, 1u, 0u}, // 133: vocoder.blocks.0.blocks.2.layers.0.1.bias
    {5046800u, 5184784u, 137984u, 112u, 112u, 11u, 1u}, // 134: vocoder.blocks.0.blocks.2.layers.0.1.weight
    {5185232u, 0u, 112u, 1u, 112u, 1u, 0u}, // 135: vocoder.blocks.0.blocks.2.layers.0.2.log_alpha
    {5185680u, 0u, 112u, 112u, 1u, 1u, 0u}, // 136: vocoder.blocks.0.blocks.2.layers.0.3.bias
    {5186128u, 5324112u, 137984u, 112u, 112u, 11u, 1u}, // 137: vocoder.blocks.0.blocks.2.layers.0.3.weight
    {5324560u, 0u, 112u, 1u, 112u, 1u, 0u}, // 138: vocoder.blocks.0.blocks.2.layers.1.0.log_alpha
    {5325008u, 0u, 112u, 112u, 1u, 1u, 0u}, // 139: vocoder.blocks.0.blocks.2.layers.1.1.bias
    {5325456u, 5463440u, 137984u, 112u, 112u, 11u, 1u}, // 140: vocoder.blocks.0.blocks.2.layers.1.1.weight
    {5463888u, 0u, 112u, 1u, 112u, 1u, 0u}, // 141: vocoder.blocks.0.blocks.2.layers.1.2.log_alpha
    {5464336u, 0u, 112u, 112u, 1u, 1u, 0u}, // 142: vocoder.blocks.0.blocks.2.layers.1.3.bias
    {5464784u, 5602768u, 137984u, 112u, 112u, 11u, 1u}, // 143: vocoder.blocks.0.blocks.2.layers.1.3.weight
    {5603216u, 0u, 112u, 1u, 112u, 1u, 0u}, // 144: vocoder.blocks.0.blocks.2.layers.2.0.log_alpha
    {5603664u, 0u, 112u, 112u, 1u, 1u, 0u}, // 145: vocoder.blocks.0.blocks.2.layers.2.1.bias
    {5604112u, 5742096u, 137984u, 112u, 112u, 11u, 1u}, // 146: vocoder.blocks.0.blocks.2.layers.2.1.weight
    {5742544u, 0u, 112u, 1u, 112u, 1u, 0u}, // 147: vocoder.blocks.0.blocks.2.layers.2.2.log_alpha
    {5742992u, 0u, 112u, 112u, 1u, 1u, 0u}, // 148: vocoder.blocks.0.blocks.2.layers.2.3.bias
    {5743440u, 5881424u, 137984u, 112u, 112u, 11u, 1u}, // 149: vocoder.blocks.0.blocks.2.layers.2.3.weight
    {5881872u, 0u, 112u, 1u, 112u, 1u, 0u}, // 150: vocoder.blocks.1.up.0.log_alpha
    {5882320u, 0u, 56u, 56u, 1u, 1u, 0u}, // 151: vocoder.blocks.1.up.1.bias
    {5882544u, 5982896u, 100352u, 112u, 56u, 16u, 1u}, // 152: vocoder.blocks.1.up.1.weight
    {5983344u, 0u, 56u, 1u, 56u, 1u, 0u}, // 153: vocoder.blocks.1.blocks.0.layers.0.0.log_alpha
    {5983568u, 0u, 56u, 56u, 1u, 1u, 0u}, // 154: vocoder.blocks.1.blocks.0.layers.0.1.bias
    {5983792u, 5993200u, 9408u, 56u, 56u, 3u, 1u}, // 155: vocoder.blocks.1.blocks.0.layers.0.1.weight
    {5993424u, 0u, 56u, 1u, 56u, 1u, 0u}, // 156: vocoder.blocks.1.blocks.0.layers.0.2.log_alpha
    {5993648u, 0u, 56u, 56u, 1u, 1u, 0u}, // 157: vocoder.blocks.1.blocks.0.layers.0.3.bias
    {5993872u, 6003280u, 9408u, 56u, 56u, 3u, 1u}, // 158: vocoder.blocks.1.blocks.0.layers.0.3.weight
    {6003504u, 0u, 56u, 1u, 56u, 1u, 0u}, // 159: vocoder.blocks.1.blocks.0.layers.1.0.log_alpha
    {6003728u, 0u, 56u, 56u, 1u, 1u, 0u}, // 160: vocoder.blocks.1.blocks.0.layers.1.1.bias
    {6003952u, 6013360u, 9408u, 56u, 56u, 3u, 1u}, // 161: vocoder.blocks.1.blocks.0.layers.1.1.weight
    {6013584u, 0u, 56u, 1u, 56u, 1u, 0u}, // 162: vocoder.blocks.1.blocks.0.layers.1.2.log_alpha
    {6013808u, 0u, 56u, 56u, 1u, 1u, 0u}, // 163: vocoder.blocks.1.blocks.0.layers.1.3.bias
    {6014032u, 6023440u, 9408u, 56u, 56u, 3u, 1u}, // 164: vocoder.blocks.1.blocks.0.layers.1.3.weight
    {6023664u, 0u, 56u, 1u, 56u, 1u, 0u}, // 165: vocoder.blocks.1.blocks.0.layers.2.0.log_alpha
    {6023888u, 0u, 56u, 56u, 1u, 1u, 0u}, // 166: vocoder.blocks.1.blocks.0.layers.2.1.bias
    {6024112u, 6033520u, 9408u, 56u, 56u, 3u, 1u}, // 167: vocoder.blocks.1.blocks.0.layers.2.1.weight
    {6033744u, 0u, 56u, 1u, 56u, 1u, 0u}, // 168: vocoder.blocks.1.blocks.0.layers.2.2.log_alpha
    {6033968u, 0u, 56u, 56u, 1u, 1u, 0u}, // 169: vocoder.blocks.1.blocks.0.layers.2.3.bias
    {6034192u, 6043600u, 9408u, 56u, 56u, 3u, 1u}, // 170: vocoder.blocks.1.blocks.0.layers.2.3.weight
    {6043824u, 0u, 56u, 1u, 56u, 1u, 0u}, // 171: vocoder.blocks.1.blocks.1.layers.0.0.log_alpha
    {6044048u, 0u, 56u, 56u, 1u, 1u, 0u}, // 172: vocoder.blocks.1.blocks.1.layers.0.1.bias
    {6044272u, 6066224u, 21952u, 56u, 56u, 7u, 1u}, // 173: vocoder.blocks.1.blocks.1.layers.0.1.weight
    {6066448u, 0u, 56u, 1u, 56u, 1u, 0u}, // 174: vocoder.blocks.1.blocks.1.layers.0.2.log_alpha
    {6066672u, 0u, 56u, 56u, 1u, 1u, 0u}, // 175: vocoder.blocks.1.blocks.1.layers.0.3.bias
    {6066896u, 6088848u, 21952u, 56u, 56u, 7u, 1u}, // 176: vocoder.blocks.1.blocks.1.layers.0.3.weight
    {6089072u, 0u, 56u, 1u, 56u, 1u, 0u}, // 177: vocoder.blocks.1.blocks.1.layers.1.0.log_alpha
    {6089296u, 0u, 56u, 56u, 1u, 1u, 0u}, // 178: vocoder.blocks.1.blocks.1.layers.1.1.bias
    {6089520u, 6111472u, 21952u, 56u, 56u, 7u, 1u}, // 179: vocoder.blocks.1.blocks.1.layers.1.1.weight
    {6111696u, 0u, 56u, 1u, 56u, 1u, 0u}, // 180: vocoder.blocks.1.blocks.1.layers.1.2.log_alpha
    {6111920u, 0u, 56u, 56u, 1u, 1u, 0u}, // 181: vocoder.blocks.1.blocks.1.layers.1.3.bias
    {6112144u, 6134096u, 21952u, 56u, 56u, 7u, 1u}, // 182: vocoder.blocks.1.blocks.1.layers.1.3.weight
    {6134320u, 0u, 56u, 1u, 56u, 1u, 0u}, // 183: vocoder.blocks.1.blocks.1.layers.2.0.log_alpha
    {6134544u, 0u, 56u, 56u, 1u, 1u, 0u}, // 184: vocoder.blocks.1.blocks.1.layers.2.1.bias
    {6134768u, 6156720u, 21952u, 56u, 56u, 7u, 1u}, // 185: vocoder.blocks.1.blocks.1.layers.2.1.weight
    {6156944u, 0u, 56u, 1u, 56u, 1u, 0u}, // 186: vocoder.blocks.1.blocks.1.layers.2.2.log_alpha
    {6157168u, 0u, 56u, 56u, 1u, 1u, 0u}, // 187: vocoder.blocks.1.blocks.1.layers.2.3.bias
    {6157392u, 6179344u, 21952u, 56u, 56u, 7u, 1u}, // 188: vocoder.blocks.1.blocks.1.layers.2.3.weight
    {6179568u, 0u, 56u, 1u, 56u, 1u, 0u}, // 189: vocoder.blocks.1.blocks.2.layers.0.0.log_alpha
    {6179792u, 0u, 56u, 56u, 1u, 1u, 0u}, // 190: vocoder.blocks.1.blocks.2.layers.0.1.bias
    {6180016u, 6214512u, 34496u, 56u, 56u, 11u, 1u}, // 191: vocoder.blocks.1.blocks.2.layers.0.1.weight
    {6214736u, 0u, 56u, 1u, 56u, 1u, 0u}, // 192: vocoder.blocks.1.blocks.2.layers.0.2.log_alpha
    {6214960u, 0u, 56u, 56u, 1u, 1u, 0u}, // 193: vocoder.blocks.1.blocks.2.layers.0.3.bias
    {6215184u, 6249680u, 34496u, 56u, 56u, 11u, 1u}, // 194: vocoder.blocks.1.blocks.2.layers.0.3.weight
    {6249904u, 0u, 56u, 1u, 56u, 1u, 0u}, // 195: vocoder.blocks.1.blocks.2.layers.1.0.log_alpha
    {6250128u, 0u, 56u, 56u, 1u, 1u, 0u}, // 196: vocoder.blocks.1.blocks.2.layers.1.1.bias
    {6250352u, 6284848u, 34496u, 56u, 56u, 11u, 1u}, // 197: vocoder.blocks.1.blocks.2.layers.1.1.weight
    {6285072u, 0u, 56u, 1u, 56u, 1u, 0u}, // 198: vocoder.blocks.1.blocks.2.layers.1.2.log_alpha
    {6285296u, 0u, 56u, 56u, 1u, 1u, 0u}, // 199: vocoder.blocks.1.blocks.2.layers.1.3.bias
    {6285520u, 6320016u, 34496u, 56u, 56u, 11u, 1u}, // 200: vocoder.blocks.1.blocks.2.layers.1.3.weight
    {6320240u, 0u, 56u, 1u, 56u, 1u, 0u}, // 201: vocoder.blocks.1.blocks.2.layers.2.0.log_alpha
    {6320464u, 0u, 56u, 56u, 1u, 1u, 0u}, // 202: vocoder.blocks.1.blocks.2.layers.2.1.bias
    {6320688u, 6355184u, 34496u, 56u, 56u, 11u, 1u}, // 203: vocoder.blocks.1.blocks.2.layers.2.1.weight
    {6355408u, 0u, 56u, 1u, 56u, 1u, 0u}, // 204: vocoder.blocks.1.blocks.2.layers.2.2.log_alpha
    {6355632u, 0u, 56u, 56u, 1u, 1u, 0u}, // 205: vocoder.blocks.1.blocks.2.layers.2.3.bias
    {6355856u, 6390352u, 34496u, 56u, 56u, 11u, 1u}, // 206: vocoder.blocks.1.blocks.2.layers.2.3.weight
    {6390576u, 0u, 56u, 1u, 56u, 1u, 0u}, // 207: vocoder.blocks.2.up.0.log_alpha
    {6390800u, 0u, 28u, 28u, 1u, 1u, 0u}, // 208: vocoder.blocks.2.up.1.bias
    {6390912u, 6397184u, 6272u, 56u, 28u, 4u, 1u}, // 209: vocoder.blocks.2.up.1.weight
    {6397408u, 0u, 28u, 1u, 28u, 1u, 0u}, // 210: vocoder.blocks.2.blocks.0.layers.0.0.log_alpha
    {6397520u, 0u, 28u, 28u, 1u, 1u, 0u}, // 211: vocoder.blocks.2.blocks.0.layers.0.1.bias
    {6397632u, 6399984u, 2352u, 28u, 28u, 3u, 1u}, // 212: vocoder.blocks.2.blocks.0.layers.0.1.weight
    {6400096u, 0u, 28u, 1u, 28u, 1u, 0u}, // 213: vocoder.blocks.2.blocks.0.layers.0.2.log_alpha
    {6400208u, 0u, 28u, 28u, 1u, 1u, 0u}, // 214: vocoder.blocks.2.blocks.0.layers.0.3.bias
    {6400320u, 6402672u, 2352u, 28u, 28u, 3u, 1u}, // 215: vocoder.blocks.2.blocks.0.layers.0.3.weight
    {6402784u, 0u, 28u, 1u, 28u, 1u, 0u}, // 216: vocoder.blocks.2.blocks.0.layers.1.0.log_alpha
    {6402896u, 0u, 28u, 28u, 1u, 1u, 0u}, // 217: vocoder.blocks.2.blocks.0.layers.1.1.bias
    {6403008u, 6405360u, 2352u, 28u, 28u, 3u, 1u}, // 218: vocoder.blocks.2.blocks.0.layers.1.1.weight
    {6405472u, 0u, 28u, 1u, 28u, 1u, 0u}, // 219: vocoder.blocks.2.blocks.0.layers.1.2.log_alpha
    {6405584u, 0u, 28u, 28u, 1u, 1u, 0u}, // 220: vocoder.blocks.2.blocks.0.layers.1.3.bias
    {6405696u, 6408048u, 2352u, 28u, 28u, 3u, 1u}, // 221: vocoder.blocks.2.blocks.0.layers.1.3.weight
    {6408160u, 0u, 28u, 1u, 28u, 1u, 0u}, // 222: vocoder.blocks.2.blocks.0.layers.2.0.log_alpha
    {6408272u, 0u, 28u, 28u, 1u, 1u, 0u}, // 223: vocoder.blocks.2.blocks.0.layers.2.1.bias
    {6408384u, 6410736u, 2352u, 28u, 28u, 3u, 1u}, // 224: vocoder.blocks.2.blocks.0.layers.2.1.weight
    {6410848u, 0u, 28u, 1u, 28u, 1u, 0u}, // 225: vocoder.blocks.2.blocks.0.layers.2.2.log_alpha
    {6410960u, 0u, 28u, 28u, 1u, 1u, 0u}, // 226: vocoder.blocks.2.blocks.0.layers.2.3.bias
    {6411072u, 6413424u, 2352u, 28u, 28u, 3u, 1u}, // 227: vocoder.blocks.2.blocks.0.layers.2.3.weight
    {6413536u, 0u, 28u, 1u, 28u, 1u, 0u}, // 228: vocoder.blocks.2.blocks.1.layers.0.0.log_alpha
    {6413648u, 0u, 28u, 28u, 1u, 1u, 0u}, // 229: vocoder.blocks.2.blocks.1.layers.0.1.bias
    {6413760u, 6419248u, 5488u, 28u, 28u, 7u, 1u}, // 230: vocoder.blocks.2.blocks.1.layers.0.1.weight
    {6419360u, 0u, 28u, 1u, 28u, 1u, 0u}, // 231: vocoder.blocks.2.blocks.1.layers.0.2.log_alpha
    {6419472u, 0u, 28u, 28u, 1u, 1u, 0u}, // 232: vocoder.blocks.2.blocks.1.layers.0.3.bias
    {6419584u, 6425072u, 5488u, 28u, 28u, 7u, 1u}, // 233: vocoder.blocks.2.blocks.1.layers.0.3.weight
    {6425184u, 0u, 28u, 1u, 28u, 1u, 0u}, // 234: vocoder.blocks.2.blocks.1.layers.1.0.log_alpha
    {6425296u, 0u, 28u, 28u, 1u, 1u, 0u}, // 235: vocoder.blocks.2.blocks.1.layers.1.1.bias
    {6425408u, 6430896u, 5488u, 28u, 28u, 7u, 1u}, // 236: vocoder.blocks.2.blocks.1.layers.1.1.weight
    {6431008u, 0u, 28u, 1u, 28u, 1u, 0u}, // 237: vocoder.blocks.2.blocks.1.layers.1.2.log_alpha
    {6431120u, 0u, 28u, 28u, 1u, 1u, 0u}, // 238: vocoder.blocks.2.blocks.1.layers.1.3.bias
    {6431232u, 6436720u, 5488u, 28u, 28u, 7u, 1u}, // 239: vocoder.blocks.2.blocks.1.layers.1.3.weight
    {6436832u, 0u, 28u, 1u, 28u, 1u, 0u}, // 240: vocoder.blocks.2.blocks.1.layers.2.0.log_alpha
    {6436944u, 0u, 28u, 28u, 1u, 1u, 0u}, // 241: vocoder.blocks.2.blocks.1.layers.2.1.bias
    {6437056u, 6442544u, 5488u, 28u, 28u, 7u, 1u}, // 242: vocoder.blocks.2.blocks.1.layers.2.1.weight
    {6442656u, 0u, 28u, 1u, 28u, 1u, 0u}, // 243: vocoder.blocks.2.blocks.1.layers.2.2.log_alpha
    {6442768u, 0u, 28u, 28u, 1u, 1u, 0u}, // 244: vocoder.blocks.2.blocks.1.layers.2.3.bias
    {6442880u, 6448368u, 5488u, 28u, 28u, 7u, 1u}, // 245: vocoder.blocks.2.blocks.1.layers.2.3.weight
    {6448480u, 0u, 28u, 1u, 28u, 1u, 0u}, // 246: vocoder.blocks.2.blocks.2.layers.0.0.log_alpha
    {6448592u, 0u, 28u, 28u, 1u, 1u, 0u}, // 247: vocoder.blocks.2.blocks.2.layers.0.1.bias
    {6448704u, 6457328u, 8624u, 28u, 28u, 11u, 1u}, // 248: vocoder.blocks.2.blocks.2.layers.0.1.weight
    {6457440u, 0u, 28u, 1u, 28u, 1u, 0u}, // 249: vocoder.blocks.2.blocks.2.layers.0.2.log_alpha
    {6457552u, 0u, 28u, 28u, 1u, 1u, 0u}, // 250: vocoder.blocks.2.blocks.2.layers.0.3.bias
    {6457664u, 6466288u, 8624u, 28u, 28u, 11u, 1u}, // 251: vocoder.blocks.2.blocks.2.layers.0.3.weight
    {6466400u, 0u, 28u, 1u, 28u, 1u, 0u}, // 252: vocoder.blocks.2.blocks.2.layers.1.0.log_alpha
    {6466512u, 0u, 28u, 28u, 1u, 1u, 0u}, // 253: vocoder.blocks.2.blocks.2.layers.1.1.bias
    {6466624u, 6475248u, 8624u, 28u, 28u, 11u, 1u}, // 254: vocoder.blocks.2.blocks.2.layers.1.1.weight
    {6475360u, 0u, 28u, 1u, 28u, 1u, 0u}, // 255: vocoder.blocks.2.blocks.2.layers.1.2.log_alpha
    {6475472u, 0u, 28u, 28u, 1u, 1u, 0u}, // 256: vocoder.blocks.2.blocks.2.layers.1.3.bias
    {6475584u, 6484208u, 8624u, 28u, 28u, 11u, 1u}, // 257: vocoder.blocks.2.blocks.2.layers.1.3.weight
    {6484320u, 0u, 28u, 1u, 28u, 1u, 0u}, // 258: vocoder.blocks.2.blocks.2.layers.2.0.log_alpha
    {6484432u, 0u, 28u, 28u, 1u, 1u, 0u}, // 259: vocoder.blocks.2.blocks.2.layers.2.1.bias
    {6484544u, 6493168u, 8624u, 28u, 28u, 11u, 1u}, // 260: vocoder.blocks.2.blocks.2.layers.2.1.weight
    {6493280u, 0u, 28u, 1u, 28u, 1u, 0u}, // 261: vocoder.blocks.2.blocks.2.layers.2.2.log_alpha
    {6493392u, 0u, 28u, 28u, 1u, 1u, 0u}, // 262: vocoder.blocks.2.blocks.2.layers.2.3.bias
    {6493504u, 6502128u, 8624u, 28u, 28u, 11u, 1u}, // 263: vocoder.blocks.2.blocks.2.layers.2.3.weight
    {6502240u, 0u, 28u, 1u, 28u, 1u, 0u}, // 264: vocoder.blocks.3.up.0.log_alpha
    {6502352u, 0u, 14u, 14u, 1u, 1u, 0u}, // 265: vocoder.blocks.3.up.1.bias
    {6502416u, 6503984u, 1568u, 28u, 14u, 4u, 1u}, // 266: vocoder.blocks.3.up.1.weight
    {6504096u, 0u, 14u, 1u, 14u, 1u, 0u}, // 267: vocoder.blocks.3.blocks.0.layers.0.0.log_alpha
    {6504160u, 0u, 14u, 14u, 1u, 1u, 0u}, // 268: vocoder.blocks.3.blocks.0.layers.0.1.bias
    {6504224u, 6504816u, 588u, 14u, 14u, 3u, 1u}, // 269: vocoder.blocks.3.blocks.0.layers.0.1.weight
    {6504880u, 0u, 14u, 1u, 14u, 1u, 0u}, // 270: vocoder.blocks.3.blocks.0.layers.0.2.log_alpha
    {6504944u, 0u, 14u, 14u, 1u, 1u, 0u}, // 271: vocoder.blocks.3.blocks.0.layers.0.3.bias
    {6505008u, 6505600u, 588u, 14u, 14u, 3u, 1u}, // 272: vocoder.blocks.3.blocks.0.layers.0.3.weight
    {6505664u, 0u, 14u, 1u, 14u, 1u, 0u}, // 273: vocoder.blocks.3.blocks.0.layers.1.0.log_alpha
    {6505728u, 0u, 14u, 14u, 1u, 1u, 0u}, // 274: vocoder.blocks.3.blocks.0.layers.1.1.bias
    {6505792u, 6506384u, 588u, 14u, 14u, 3u, 1u}, // 275: vocoder.blocks.3.blocks.0.layers.1.1.weight
    {6506448u, 0u, 14u, 1u, 14u, 1u, 0u}, // 276: vocoder.blocks.3.blocks.0.layers.1.2.log_alpha
    {6506512u, 0u, 14u, 14u, 1u, 1u, 0u}, // 277: vocoder.blocks.3.blocks.0.layers.1.3.bias
    {6506576u, 6507168u, 588u, 14u, 14u, 3u, 1u}, // 278: vocoder.blocks.3.blocks.0.layers.1.3.weight
    {6507232u, 0u, 14u, 1u, 14u, 1u, 0u}, // 279: vocoder.blocks.3.blocks.0.layers.2.0.log_alpha
    {6507296u, 0u, 14u, 14u, 1u, 1u, 0u}, // 280: vocoder.blocks.3.blocks.0.layers.2.1.bias
    {6507360u, 6507952u, 588u, 14u, 14u, 3u, 1u}, // 281: vocoder.blocks.3.blocks.0.layers.2.1.weight
    {6508016u, 0u, 14u, 1u, 14u, 1u, 0u}, // 282: vocoder.blocks.3.blocks.0.layers.2.2.log_alpha
    {6508080u, 0u, 14u, 14u, 1u, 1u, 0u}, // 283: vocoder.blocks.3.blocks.0.layers.2.3.bias
    {6508144u, 6508736u, 588u, 14u, 14u, 3u, 1u}, // 284: vocoder.blocks.3.blocks.0.layers.2.3.weight
    {6508800u, 0u, 14u, 1u, 14u, 1u, 0u}, // 285: vocoder.blocks.3.blocks.1.layers.0.0.log_alpha
    {6508864u, 0u, 14u, 14u, 1u, 1u, 0u}, // 286: vocoder.blocks.3.blocks.1.layers.0.1.bias
    {6508928u, 6510304u, 1372u, 14u, 14u, 7u, 1u}, // 287: vocoder.blocks.3.blocks.1.layers.0.1.weight
    {6510368u, 0u, 14u, 1u, 14u, 1u, 0u}, // 288: vocoder.blocks.3.blocks.1.layers.0.2.log_alpha
    {6510432u, 0u, 14u, 14u, 1u, 1u, 0u}, // 289: vocoder.blocks.3.blocks.1.layers.0.3.bias
    {6510496u, 6511872u, 1372u, 14u, 14u, 7u, 1u}, // 290: vocoder.blocks.3.blocks.1.layers.0.3.weight
    {6511936u, 0u, 14u, 1u, 14u, 1u, 0u}, // 291: vocoder.blocks.3.blocks.1.layers.1.0.log_alpha
    {6512000u, 0u, 14u, 14u, 1u, 1u, 0u}, // 292: vocoder.blocks.3.blocks.1.layers.1.1.bias
    {6512064u, 6513440u, 1372u, 14u, 14u, 7u, 1u}, // 293: vocoder.blocks.3.blocks.1.layers.1.1.weight
    {6513504u, 0u, 14u, 1u, 14u, 1u, 0u}, // 294: vocoder.blocks.3.blocks.1.layers.1.2.log_alpha
    {6513568u, 0u, 14u, 14u, 1u, 1u, 0u}, // 295: vocoder.blocks.3.blocks.1.layers.1.3.bias
    {6513632u, 6515008u, 1372u, 14u, 14u, 7u, 1u}, // 296: vocoder.blocks.3.blocks.1.layers.1.3.weight
    {6515072u, 0u, 14u, 1u, 14u, 1u, 0u}, // 297: vocoder.blocks.3.blocks.1.layers.2.0.log_alpha
    {6515136u, 0u, 14u, 14u, 1u, 1u, 0u}, // 298: vocoder.blocks.3.blocks.1.layers.2.1.bias
    {6515200u, 6516576u, 1372u, 14u, 14u, 7u, 1u}, // 299: vocoder.blocks.3.blocks.1.layers.2.1.weight
    {6516640u, 0u, 14u, 1u, 14u, 1u, 0u}, // 300: vocoder.blocks.3.blocks.1.layers.2.2.log_alpha
    {6516704u, 0u, 14u, 14u, 1u, 1u, 0u}, // 301: vocoder.blocks.3.blocks.1.layers.2.3.bias
    {6516768u, 6518144u, 1372u, 14u, 14u, 7u, 1u}, // 302: vocoder.blocks.3.blocks.1.layers.2.3.weight
    {6518208u, 0u, 14u, 1u, 14u, 1u, 0u}, // 303: vocoder.blocks.3.blocks.2.layers.0.0.log_alpha
    {6518272u, 0u, 14u, 14u, 1u, 1u, 0u}, // 304: vocoder.blocks.3.blocks.2.layers.0.1.bias
    {6518336u, 6520496u, 2156u, 14u, 14u, 11u, 1u}, // 305: vocoder.blocks.3.blocks.2.layers.0.1.weight
    {6520560u, 0u, 14u, 1u, 14u, 1u, 0u}, // 306: vocoder.blocks.3.blocks.2.layers.0.2.log_alpha
    {6520624u, 0u, 14u, 14u, 1u, 1u, 0u}, // 307: vocoder.blocks.3.blocks.2.layers.0.3.bias
    {6520688u, 6522848u, 2156u, 14u, 14u, 11u, 1u}, // 308: vocoder.blocks.3.blocks.2.layers.0.3.weight
    {6522912u, 0u, 14u, 1u, 14u, 1u, 0u}, // 309: vocoder.blocks.3.blocks.2.layers.1.0.log_alpha
    {6522976u, 0u, 14u, 14u, 1u, 1u, 0u}, // 310: vocoder.blocks.3.blocks.2.layers.1.1.bias
    {6523040u, 6525200u, 2156u, 14u, 14u, 11u, 1u}, // 311: vocoder.blocks.3.blocks.2.layers.1.1.weight
    {6525264u, 0u, 14u, 1u, 14u, 1u, 0u}, // 312: vocoder.blocks.3.blocks.2.layers.1.2.log_alpha
    {6525328u, 0u, 14u, 14u, 1u, 1u, 0u}, // 313: vocoder.blocks.3.blocks.2.layers.1.3.bias
    {6525392u, 6527552u, 2156u, 14u, 14u, 11u, 1u}, // 314: vocoder.blocks.3.blocks.2.layers.1.3.weight
    {6527616u, 0u, 14u, 1u, 14u, 1u, 0u}, // 315: vocoder.blocks.3.blocks.2.layers.2.0.log_alpha
    {6527680u, 0u, 14u, 14u, 1u, 1u, 0u}, // 316: vocoder.blocks.3.blocks.2.layers.2.1.bias
    {6527744u, 6529904u, 2156u, 14u, 14u, 11u, 1u}, // 317: vocoder.blocks.3.blocks.2.layers.2.1.weight
    {6529968u, 0u, 14u, 1u, 14u, 1u, 0u}, // 318: vocoder.blocks.3.blocks.2.layers.2.2.log_alpha
    {6530032u, 0u, 14u, 14u, 1u, 1u, 0u}, // 319: vocoder.blocks.3.blocks.2.layers.2.3.bias
    {6530096u, 6532256u, 2156u, 14u, 14u, 11u, 1u}, // 320: vocoder.blocks.3.blocks.2.layers.2.3.weight
    {6532320u, 0u, 14u, 1u, 14u, 1u, 0u}, // 321: vocoder.head.0.log_alpha
    {6532384u, 0u, 1u, 1u, 1u, 1u, 0u}, // 322: vocoder.head.1.bias
    {6532400u, 0u, 98u, 1u, 14u, 7u, 0u}, // 323: vocoder.head.1.weight
};

enum TensorId : uint32_t {
    T_SPEAKERS_VOICE_VECTOR = 0u,
    T_STUDENT_MEANS = 1u,
    T_STUDENT_STDS = 2u,
    T_STUDENT_BASE_EMBEDDING_WEIGHT = 3u,
    T_STUDENT_BASE_ENCODER_0_CONV_WEIGHT = 4u,
    T_STUDENT_BASE_ENCODER_0_CONV_BIAS = 5u,
    T_STUDENT_BASE_ENCODER_0_NORM_WEIGHT = 6u,
    T_STUDENT_BASE_ENCODER_0_NORM_BIAS = 7u,
    T_STUDENT_BASE_ENCODER_1_CONV_WEIGHT = 8u,
    T_STUDENT_BASE_ENCODER_1_CONV_BIAS = 9u,
    T_STUDENT_BASE_ENCODER_1_NORM_WEIGHT = 10u,
    T_STUDENT_BASE_ENCODER_1_NORM_BIAS = 11u,
    T_STUDENT_BASE_ENCODER_2_CONV_WEIGHT = 12u,
    T_STUDENT_BASE_ENCODER_2_CONV_BIAS = 13u,
    T_STUDENT_BASE_ENCODER_2_NORM_WEIGHT = 14u,
    T_STUDENT_BASE_ENCODER_2_NORM_BIAS = 15u,
    T_STUDENT_BASE_ENCODER_3_CONV_WEIGHT = 16u,
    T_STUDENT_BASE_ENCODER_3_CONV_BIAS = 17u,
    T_STUDENT_BASE_ENCODER_3_NORM_WEIGHT = 18u,
    T_STUDENT_BASE_ENCODER_3_NORM_BIAS = 19u,
    T_STUDENT_BASE_DURATION_TRUNK_0_WEIGHT = 20u,
    T_STUDENT_BASE_DURATION_TRUNK_0_BIAS = 21u,
    T_STUDENT_BASE_DURATION_TRUNK_2_WEIGHT = 22u,
    T_STUDENT_BASE_DURATION_TRUNK_2_BIAS = 23u,
    T_STUDENT_BASE_DURATION_HEAD_WEIGHT = 24u,
    T_STUDENT_BASE_DURATION_HEAD_BIAS = 25u,
    T_STUDENT_BASE_VOICE_ENCODER_WEIGHT = 26u,
    T_STUDENT_BASE_VOICE_ENCODER_BIAS = 27u,
    T_STUDENT_BASE_SPEAKER_EMBEDDING_WEIGHT = 28u,
    T_STUDENT_BASE_FILM_0_WEIGHT = 29u,
    T_STUDENT_BASE_FILM_0_BIAS = 30u,
    T_STUDENT_BASE_FILM_1_WEIGHT = 31u,
    T_STUDENT_BASE_FILM_1_BIAS = 32u,
    T_STUDENT_BASE_FILM_2_WEIGHT = 33u,
    T_STUDENT_BASE_FILM_2_BIAS = 34u,
    T_STUDENT_BASE_FILM_3_WEIGHT = 35u,
    T_STUDENT_BASE_FILM_3_BIAS = 36u,
    T_STUDENT_BASE_DECODER_0_CONV_WEIGHT = 37u,
    T_STUDENT_BASE_DECODER_0_CONV_BIAS = 38u,
    T_STUDENT_BASE_DECODER_0_NORM_WEIGHT = 39u,
    T_STUDENT_BASE_DECODER_0_NORM_BIAS = 40u,
    T_STUDENT_BASE_DECODER_1_CONV_WEIGHT = 41u,
    T_STUDENT_BASE_DECODER_1_CONV_BIAS = 42u,
    T_STUDENT_BASE_DECODER_1_NORM_WEIGHT = 43u,
    T_STUDENT_BASE_DECODER_1_NORM_BIAS = 44u,
    T_STUDENT_BASE_DECODER_2_CONV_WEIGHT = 45u,
    T_STUDENT_BASE_DECODER_2_CONV_BIAS = 46u,
    T_STUDENT_BASE_DECODER_2_NORM_WEIGHT = 47u,
    T_STUDENT_BASE_DECODER_2_NORM_BIAS = 48u,
    T_STUDENT_BASE_DECODER_3_CONV_WEIGHT = 49u,
    T_STUDENT_BASE_DECODER_3_CONV_BIAS = 50u,
    T_STUDENT_BASE_DECODER_3_NORM_WEIGHT = 51u,
    T_STUDENT_BASE_DECODER_3_NORM_BIAS = 52u,
    T_STUDENT_BASE_MEL_HEAD_WEIGHT = 53u,
    T_STUDENT_BASE_MEL_HEAD_BIAS = 54u,
    T_STUDENT_BASE_POSTNET_0_WEIGHT = 55u,
    T_STUDENT_BASE_POSTNET_0_BIAS = 56u,
    T_STUDENT_BASE_POSTNET_1_WEIGHT = 57u,
    T_STUDENT_BASE_POSTNET_1_BIAS = 58u,
    T_STUDENT_BASE_POSTNET_2_WEIGHT = 59u,
    T_STUDENT_BASE_POSTNET_2_BIAS = 60u,
    T_STUDENT_BASE_POSTNET_3_WEIGHT = 61u,
    T_STUDENT_BASE_POSTNET_3_BIAS = 62u,
    T_STUDENT_BASE_POSTNET_4_WEIGHT = 63u,
    T_STUDENT_BASE_POSTNET_4_BIAS = 64u,
    T_STUDENT_HEAD_TEXT_WEIGHT = 65u,
    T_STUDENT_HEAD_TEXT_BIAS = 66u,
    T_STUDENT_HEAD_CONTEXT_WEIGHT = 67u,
    T_STUDENT_HEAD_CONTEXT_BIAS = 68u,
    T_STUDENT_HEAD_BLOCKS_0_CONV_WEIGHT = 69u,
    T_STUDENT_HEAD_BLOCKS_0_CONV_BIAS = 70u,
    T_STUDENT_HEAD_BLOCKS_0_NORM_WEIGHT = 71u,
    T_STUDENT_HEAD_BLOCKS_0_NORM_BIAS = 72u,
    T_STUDENT_HEAD_BLOCKS_1_CONV_WEIGHT = 73u,
    T_STUDENT_HEAD_BLOCKS_1_CONV_BIAS = 74u,
    T_STUDENT_HEAD_BLOCKS_1_NORM_WEIGHT = 75u,
    T_STUDENT_HEAD_BLOCKS_1_NORM_BIAS = 76u,
    T_STUDENT_HEAD_BLOCKS_2_CONV_WEIGHT = 77u,
    T_STUDENT_HEAD_BLOCKS_2_CONV_BIAS = 78u,
    T_STUDENT_HEAD_BLOCKS_2_NORM_WEIGHT = 79u,
    T_STUDENT_HEAD_BLOCKS_2_NORM_BIAS = 80u,
    T_STUDENT_HEAD_BLOCKS_3_CONV_WEIGHT = 81u,
    T_STUDENT_HEAD_BLOCKS_3_CONV_BIAS = 82u,
    T_STUDENT_HEAD_BLOCKS_3_NORM_WEIGHT = 83u,
    T_STUDENT_HEAD_BLOCKS_3_NORM_BIAS = 84u,
    T_STUDENT_HEAD_NORM_WEIGHT = 85u,
    T_STUDENT_HEAD_NORM_BIAS = 86u,
    T_STUDENT_HEAD_READOUT_WEIGHT = 87u,
    T_STUDENT_HEAD_READOUT_BIAS = 88u,
    T_STUDENT_COND_EMB = 89u,
    T_STUDENT_COND_HIDDEN_WEIGHT = 90u,
    T_VOCODER_PRE_BIAS = 91u,
    T_VOCODER_PRE_WEIGHT = 92u,
    T_VOCODER_BLOCKS_0_UP_0_LOG_ALPHA = 93u,
    T_VOCODER_BLOCKS_0_UP_1_BIAS = 94u,
    T_VOCODER_BLOCKS_0_UP_1_WEIGHT = 95u,
    T_VOCODER_BLOCKS_0_BLOCKS_0_LAYERS_0_0_LOG_ALPHA = 96u,
    T_VOCODER_BLOCKS_0_BLOCKS_0_LAYERS_0_1_BIAS = 97u,
    T_VOCODER_BLOCKS_0_BLOCKS_0_LAYERS_0_1_WEIGHT = 98u,
    T_VOCODER_BLOCKS_0_BLOCKS_0_LAYERS_0_2_LOG_ALPHA = 99u,
    T_VOCODER_BLOCKS_0_BLOCKS_0_LAYERS_0_3_BIAS = 100u,
    T_VOCODER_BLOCKS_0_BLOCKS_0_LAYERS_0_3_WEIGHT = 101u,
    T_VOCODER_BLOCKS_0_BLOCKS_0_LAYERS_1_0_LOG_ALPHA = 102u,
    T_VOCODER_BLOCKS_0_BLOCKS_0_LAYERS_1_1_BIAS = 103u,
    T_VOCODER_BLOCKS_0_BLOCKS_0_LAYERS_1_1_WEIGHT = 104u,
    T_VOCODER_BLOCKS_0_BLOCKS_0_LAYERS_1_2_LOG_ALPHA = 105u,
    T_VOCODER_BLOCKS_0_BLOCKS_0_LAYERS_1_3_BIAS = 106u,
    T_VOCODER_BLOCKS_0_BLOCKS_0_LAYERS_1_3_WEIGHT = 107u,
    T_VOCODER_BLOCKS_0_BLOCKS_0_LAYERS_2_0_LOG_ALPHA = 108u,
    T_VOCODER_BLOCKS_0_BLOCKS_0_LAYERS_2_1_BIAS = 109u,
    T_VOCODER_BLOCKS_0_BLOCKS_0_LAYERS_2_1_WEIGHT = 110u,
    T_VOCODER_BLOCKS_0_BLOCKS_0_LAYERS_2_2_LOG_ALPHA = 111u,
    T_VOCODER_BLOCKS_0_BLOCKS_0_LAYERS_2_3_BIAS = 112u,
    T_VOCODER_BLOCKS_0_BLOCKS_0_LAYERS_2_3_WEIGHT = 113u,
    T_VOCODER_BLOCKS_0_BLOCKS_1_LAYERS_0_0_LOG_ALPHA = 114u,
    T_VOCODER_BLOCKS_0_BLOCKS_1_LAYERS_0_1_BIAS = 115u,
    T_VOCODER_BLOCKS_0_BLOCKS_1_LAYERS_0_1_WEIGHT = 116u,
    T_VOCODER_BLOCKS_0_BLOCKS_1_LAYERS_0_2_LOG_ALPHA = 117u,
    T_VOCODER_BLOCKS_0_BLOCKS_1_LAYERS_0_3_BIAS = 118u,
    T_VOCODER_BLOCKS_0_BLOCKS_1_LAYERS_0_3_WEIGHT = 119u,
    T_VOCODER_BLOCKS_0_BLOCKS_1_LAYERS_1_0_LOG_ALPHA = 120u,
    T_VOCODER_BLOCKS_0_BLOCKS_1_LAYERS_1_1_BIAS = 121u,
    T_VOCODER_BLOCKS_0_BLOCKS_1_LAYERS_1_1_WEIGHT = 122u,
    T_VOCODER_BLOCKS_0_BLOCKS_1_LAYERS_1_2_LOG_ALPHA = 123u,
    T_VOCODER_BLOCKS_0_BLOCKS_1_LAYERS_1_3_BIAS = 124u,
    T_VOCODER_BLOCKS_0_BLOCKS_1_LAYERS_1_3_WEIGHT = 125u,
    T_VOCODER_BLOCKS_0_BLOCKS_1_LAYERS_2_0_LOG_ALPHA = 126u,
    T_VOCODER_BLOCKS_0_BLOCKS_1_LAYERS_2_1_BIAS = 127u,
    T_VOCODER_BLOCKS_0_BLOCKS_1_LAYERS_2_1_WEIGHT = 128u,
    T_VOCODER_BLOCKS_0_BLOCKS_1_LAYERS_2_2_LOG_ALPHA = 129u,
    T_VOCODER_BLOCKS_0_BLOCKS_1_LAYERS_2_3_BIAS = 130u,
    T_VOCODER_BLOCKS_0_BLOCKS_1_LAYERS_2_3_WEIGHT = 131u,
    T_VOCODER_BLOCKS_0_BLOCKS_2_LAYERS_0_0_LOG_ALPHA = 132u,
    T_VOCODER_BLOCKS_0_BLOCKS_2_LAYERS_0_1_BIAS = 133u,
    T_VOCODER_BLOCKS_0_BLOCKS_2_LAYERS_0_1_WEIGHT = 134u,
    T_VOCODER_BLOCKS_0_BLOCKS_2_LAYERS_0_2_LOG_ALPHA = 135u,
    T_VOCODER_BLOCKS_0_BLOCKS_2_LAYERS_0_3_BIAS = 136u,
    T_VOCODER_BLOCKS_0_BLOCKS_2_LAYERS_0_3_WEIGHT = 137u,
    T_VOCODER_BLOCKS_0_BLOCKS_2_LAYERS_1_0_LOG_ALPHA = 138u,
    T_VOCODER_BLOCKS_0_BLOCKS_2_LAYERS_1_1_BIAS = 139u,
    T_VOCODER_BLOCKS_0_BLOCKS_2_LAYERS_1_1_WEIGHT = 140u,
    T_VOCODER_BLOCKS_0_BLOCKS_2_LAYERS_1_2_LOG_ALPHA = 141u,
    T_VOCODER_BLOCKS_0_BLOCKS_2_LAYERS_1_3_BIAS = 142u,
    T_VOCODER_BLOCKS_0_BLOCKS_2_LAYERS_1_3_WEIGHT = 143u,
    T_VOCODER_BLOCKS_0_BLOCKS_2_LAYERS_2_0_LOG_ALPHA = 144u,
    T_VOCODER_BLOCKS_0_BLOCKS_2_LAYERS_2_1_BIAS = 145u,
    T_VOCODER_BLOCKS_0_BLOCKS_2_LAYERS_2_1_WEIGHT = 146u,
    T_VOCODER_BLOCKS_0_BLOCKS_2_LAYERS_2_2_LOG_ALPHA = 147u,
    T_VOCODER_BLOCKS_0_BLOCKS_2_LAYERS_2_3_BIAS = 148u,
    T_VOCODER_BLOCKS_0_BLOCKS_2_LAYERS_2_3_WEIGHT = 149u,
    T_VOCODER_BLOCKS_1_UP_0_LOG_ALPHA = 150u,
    T_VOCODER_BLOCKS_1_UP_1_BIAS = 151u,
    T_VOCODER_BLOCKS_1_UP_1_WEIGHT = 152u,
    T_VOCODER_BLOCKS_1_BLOCKS_0_LAYERS_0_0_LOG_ALPHA = 153u,
    T_VOCODER_BLOCKS_1_BLOCKS_0_LAYERS_0_1_BIAS = 154u,
    T_VOCODER_BLOCKS_1_BLOCKS_0_LAYERS_0_1_WEIGHT = 155u,
    T_VOCODER_BLOCKS_1_BLOCKS_0_LAYERS_0_2_LOG_ALPHA = 156u,
    T_VOCODER_BLOCKS_1_BLOCKS_0_LAYERS_0_3_BIAS = 157u,
    T_VOCODER_BLOCKS_1_BLOCKS_0_LAYERS_0_3_WEIGHT = 158u,
    T_VOCODER_BLOCKS_1_BLOCKS_0_LAYERS_1_0_LOG_ALPHA = 159u,
    T_VOCODER_BLOCKS_1_BLOCKS_0_LAYERS_1_1_BIAS = 160u,
    T_VOCODER_BLOCKS_1_BLOCKS_0_LAYERS_1_1_WEIGHT = 161u,
    T_VOCODER_BLOCKS_1_BLOCKS_0_LAYERS_1_2_LOG_ALPHA = 162u,
    T_VOCODER_BLOCKS_1_BLOCKS_0_LAYERS_1_3_BIAS = 163u,
    T_VOCODER_BLOCKS_1_BLOCKS_0_LAYERS_1_3_WEIGHT = 164u,
    T_VOCODER_BLOCKS_1_BLOCKS_0_LAYERS_2_0_LOG_ALPHA = 165u,
    T_VOCODER_BLOCKS_1_BLOCKS_0_LAYERS_2_1_BIAS = 166u,
    T_VOCODER_BLOCKS_1_BLOCKS_0_LAYERS_2_1_WEIGHT = 167u,
    T_VOCODER_BLOCKS_1_BLOCKS_0_LAYERS_2_2_LOG_ALPHA = 168u,
    T_VOCODER_BLOCKS_1_BLOCKS_0_LAYERS_2_3_BIAS = 169u,
    T_VOCODER_BLOCKS_1_BLOCKS_0_LAYERS_2_3_WEIGHT = 170u,
    T_VOCODER_BLOCKS_1_BLOCKS_1_LAYERS_0_0_LOG_ALPHA = 171u,
    T_VOCODER_BLOCKS_1_BLOCKS_1_LAYERS_0_1_BIAS = 172u,
    T_VOCODER_BLOCKS_1_BLOCKS_1_LAYERS_0_1_WEIGHT = 173u,
    T_VOCODER_BLOCKS_1_BLOCKS_1_LAYERS_0_2_LOG_ALPHA = 174u,
    T_VOCODER_BLOCKS_1_BLOCKS_1_LAYERS_0_3_BIAS = 175u,
    T_VOCODER_BLOCKS_1_BLOCKS_1_LAYERS_0_3_WEIGHT = 176u,
    T_VOCODER_BLOCKS_1_BLOCKS_1_LAYERS_1_0_LOG_ALPHA = 177u,
    T_VOCODER_BLOCKS_1_BLOCKS_1_LAYERS_1_1_BIAS = 178u,
    T_VOCODER_BLOCKS_1_BLOCKS_1_LAYERS_1_1_WEIGHT = 179u,
    T_VOCODER_BLOCKS_1_BLOCKS_1_LAYERS_1_2_LOG_ALPHA = 180u,
    T_VOCODER_BLOCKS_1_BLOCKS_1_LAYERS_1_3_BIAS = 181u,
    T_VOCODER_BLOCKS_1_BLOCKS_1_LAYERS_1_3_WEIGHT = 182u,
    T_VOCODER_BLOCKS_1_BLOCKS_1_LAYERS_2_0_LOG_ALPHA = 183u,
    T_VOCODER_BLOCKS_1_BLOCKS_1_LAYERS_2_1_BIAS = 184u,
    T_VOCODER_BLOCKS_1_BLOCKS_1_LAYERS_2_1_WEIGHT = 185u,
    T_VOCODER_BLOCKS_1_BLOCKS_1_LAYERS_2_2_LOG_ALPHA = 186u,
    T_VOCODER_BLOCKS_1_BLOCKS_1_LAYERS_2_3_BIAS = 187u,
    T_VOCODER_BLOCKS_1_BLOCKS_1_LAYERS_2_3_WEIGHT = 188u,
    T_VOCODER_BLOCKS_1_BLOCKS_2_LAYERS_0_0_LOG_ALPHA = 189u,
    T_VOCODER_BLOCKS_1_BLOCKS_2_LAYERS_0_1_BIAS = 190u,
    T_VOCODER_BLOCKS_1_BLOCKS_2_LAYERS_0_1_WEIGHT = 191u,
    T_VOCODER_BLOCKS_1_BLOCKS_2_LAYERS_0_2_LOG_ALPHA = 192u,
    T_VOCODER_BLOCKS_1_BLOCKS_2_LAYERS_0_3_BIAS = 193u,
    T_VOCODER_BLOCKS_1_BLOCKS_2_LAYERS_0_3_WEIGHT = 194u,
    T_VOCODER_BLOCKS_1_BLOCKS_2_LAYERS_1_0_LOG_ALPHA = 195u,
    T_VOCODER_BLOCKS_1_BLOCKS_2_LAYERS_1_1_BIAS = 196u,
    T_VOCODER_BLOCKS_1_BLOCKS_2_LAYERS_1_1_WEIGHT = 197u,
    T_VOCODER_BLOCKS_1_BLOCKS_2_LAYERS_1_2_LOG_ALPHA = 198u,
    T_VOCODER_BLOCKS_1_BLOCKS_2_LAYERS_1_3_BIAS = 199u,
    T_VOCODER_BLOCKS_1_BLOCKS_2_LAYERS_1_3_WEIGHT = 200u,
    T_VOCODER_BLOCKS_1_BLOCKS_2_LAYERS_2_0_LOG_ALPHA = 201u,
    T_VOCODER_BLOCKS_1_BLOCKS_2_LAYERS_2_1_BIAS = 202u,
    T_VOCODER_BLOCKS_1_BLOCKS_2_LAYERS_2_1_WEIGHT = 203u,
    T_VOCODER_BLOCKS_1_BLOCKS_2_LAYERS_2_2_LOG_ALPHA = 204u,
    T_VOCODER_BLOCKS_1_BLOCKS_2_LAYERS_2_3_BIAS = 205u,
    T_VOCODER_BLOCKS_1_BLOCKS_2_LAYERS_2_3_WEIGHT = 206u,
    T_VOCODER_BLOCKS_2_UP_0_LOG_ALPHA = 207u,
    T_VOCODER_BLOCKS_2_UP_1_BIAS = 208u,
    T_VOCODER_BLOCKS_2_UP_1_WEIGHT = 209u,
    T_VOCODER_BLOCKS_2_BLOCKS_0_LAYERS_0_0_LOG_ALPHA = 210u,
    T_VOCODER_BLOCKS_2_BLOCKS_0_LAYERS_0_1_BIAS = 211u,
    T_VOCODER_BLOCKS_2_BLOCKS_0_LAYERS_0_1_WEIGHT = 212u,
    T_VOCODER_BLOCKS_2_BLOCKS_0_LAYERS_0_2_LOG_ALPHA = 213u,
    T_VOCODER_BLOCKS_2_BLOCKS_0_LAYERS_0_3_BIAS = 214u,
    T_VOCODER_BLOCKS_2_BLOCKS_0_LAYERS_0_3_WEIGHT = 215u,
    T_VOCODER_BLOCKS_2_BLOCKS_0_LAYERS_1_0_LOG_ALPHA = 216u,
    T_VOCODER_BLOCKS_2_BLOCKS_0_LAYERS_1_1_BIAS = 217u,
    T_VOCODER_BLOCKS_2_BLOCKS_0_LAYERS_1_1_WEIGHT = 218u,
    T_VOCODER_BLOCKS_2_BLOCKS_0_LAYERS_1_2_LOG_ALPHA = 219u,
    T_VOCODER_BLOCKS_2_BLOCKS_0_LAYERS_1_3_BIAS = 220u,
    T_VOCODER_BLOCKS_2_BLOCKS_0_LAYERS_1_3_WEIGHT = 221u,
    T_VOCODER_BLOCKS_2_BLOCKS_0_LAYERS_2_0_LOG_ALPHA = 222u,
    T_VOCODER_BLOCKS_2_BLOCKS_0_LAYERS_2_1_BIAS = 223u,
    T_VOCODER_BLOCKS_2_BLOCKS_0_LAYERS_2_1_WEIGHT = 224u,
    T_VOCODER_BLOCKS_2_BLOCKS_0_LAYERS_2_2_LOG_ALPHA = 225u,
    T_VOCODER_BLOCKS_2_BLOCKS_0_LAYERS_2_3_BIAS = 226u,
    T_VOCODER_BLOCKS_2_BLOCKS_0_LAYERS_2_3_WEIGHT = 227u,
    T_VOCODER_BLOCKS_2_BLOCKS_1_LAYERS_0_0_LOG_ALPHA = 228u,
    T_VOCODER_BLOCKS_2_BLOCKS_1_LAYERS_0_1_BIAS = 229u,
    T_VOCODER_BLOCKS_2_BLOCKS_1_LAYERS_0_1_WEIGHT = 230u,
    T_VOCODER_BLOCKS_2_BLOCKS_1_LAYERS_0_2_LOG_ALPHA = 231u,
    T_VOCODER_BLOCKS_2_BLOCKS_1_LAYERS_0_3_BIAS = 232u,
    T_VOCODER_BLOCKS_2_BLOCKS_1_LAYERS_0_3_WEIGHT = 233u,
    T_VOCODER_BLOCKS_2_BLOCKS_1_LAYERS_1_0_LOG_ALPHA = 234u,
    T_VOCODER_BLOCKS_2_BLOCKS_1_LAYERS_1_1_BIAS = 235u,
    T_VOCODER_BLOCKS_2_BLOCKS_1_LAYERS_1_1_WEIGHT = 236u,
    T_VOCODER_BLOCKS_2_BLOCKS_1_LAYERS_1_2_LOG_ALPHA = 237u,
    T_VOCODER_BLOCKS_2_BLOCKS_1_LAYERS_1_3_BIAS = 238u,
    T_VOCODER_BLOCKS_2_BLOCKS_1_LAYERS_1_3_WEIGHT = 239u,
    T_VOCODER_BLOCKS_2_BLOCKS_1_LAYERS_2_0_LOG_ALPHA = 240u,
    T_VOCODER_BLOCKS_2_BLOCKS_1_LAYERS_2_1_BIAS = 241u,
    T_VOCODER_BLOCKS_2_BLOCKS_1_LAYERS_2_1_WEIGHT = 242u,
    T_VOCODER_BLOCKS_2_BLOCKS_1_LAYERS_2_2_LOG_ALPHA = 243u,
    T_VOCODER_BLOCKS_2_BLOCKS_1_LAYERS_2_3_BIAS = 244u,
    T_VOCODER_BLOCKS_2_BLOCKS_1_LAYERS_2_3_WEIGHT = 245u,
    T_VOCODER_BLOCKS_2_BLOCKS_2_LAYERS_0_0_LOG_ALPHA = 246u,
    T_VOCODER_BLOCKS_2_BLOCKS_2_LAYERS_0_1_BIAS = 247u,
    T_VOCODER_BLOCKS_2_BLOCKS_2_LAYERS_0_1_WEIGHT = 248u,
    T_VOCODER_BLOCKS_2_BLOCKS_2_LAYERS_0_2_LOG_ALPHA = 249u,
    T_VOCODER_BLOCKS_2_BLOCKS_2_LAYERS_0_3_BIAS = 250u,
    T_VOCODER_BLOCKS_2_BLOCKS_2_LAYERS_0_3_WEIGHT = 251u,
    T_VOCODER_BLOCKS_2_BLOCKS_2_LAYERS_1_0_LOG_ALPHA = 252u,
    T_VOCODER_BLOCKS_2_BLOCKS_2_LAYERS_1_1_BIAS = 253u,
    T_VOCODER_BLOCKS_2_BLOCKS_2_LAYERS_1_1_WEIGHT = 254u,
    T_VOCODER_BLOCKS_2_BLOCKS_2_LAYERS_1_2_LOG_ALPHA = 255u,
    T_VOCODER_BLOCKS_2_BLOCKS_2_LAYERS_1_3_BIAS = 256u,
    T_VOCODER_BLOCKS_2_BLOCKS_2_LAYERS_1_3_WEIGHT = 257u,
    T_VOCODER_BLOCKS_2_BLOCKS_2_LAYERS_2_0_LOG_ALPHA = 258u,
    T_VOCODER_BLOCKS_2_BLOCKS_2_LAYERS_2_1_BIAS = 259u,
    T_VOCODER_BLOCKS_2_BLOCKS_2_LAYERS_2_1_WEIGHT = 260u,
    T_VOCODER_BLOCKS_2_BLOCKS_2_LAYERS_2_2_LOG_ALPHA = 261u,
    T_VOCODER_BLOCKS_2_BLOCKS_2_LAYERS_2_3_BIAS = 262u,
    T_VOCODER_BLOCKS_2_BLOCKS_2_LAYERS_2_3_WEIGHT = 263u,
    T_VOCODER_BLOCKS_3_UP_0_LOG_ALPHA = 264u,
    T_VOCODER_BLOCKS_3_UP_1_BIAS = 265u,
    T_VOCODER_BLOCKS_3_UP_1_WEIGHT = 266u,
    T_VOCODER_BLOCKS_3_BLOCKS_0_LAYERS_0_0_LOG_ALPHA = 267u,
    T_VOCODER_BLOCKS_3_BLOCKS_0_LAYERS_0_1_BIAS = 268u,
    T_VOCODER_BLOCKS_3_BLOCKS_0_LAYERS_0_1_WEIGHT = 269u,
    T_VOCODER_BLOCKS_3_BLOCKS_0_LAYERS_0_2_LOG_ALPHA = 270u,
    T_VOCODER_BLOCKS_3_BLOCKS_0_LAYERS_0_3_BIAS = 271u,
    T_VOCODER_BLOCKS_3_BLOCKS_0_LAYERS_0_3_WEIGHT = 272u,
    T_VOCODER_BLOCKS_3_BLOCKS_0_LAYERS_1_0_LOG_ALPHA = 273u,
    T_VOCODER_BLOCKS_3_BLOCKS_0_LAYERS_1_1_BIAS = 274u,
    T_VOCODER_BLOCKS_3_BLOCKS_0_LAYERS_1_1_WEIGHT = 275u,
    T_VOCODER_BLOCKS_3_BLOCKS_0_LAYERS_1_2_LOG_ALPHA = 276u,
    T_VOCODER_BLOCKS_3_BLOCKS_0_LAYERS_1_3_BIAS = 277u,
    T_VOCODER_BLOCKS_3_BLOCKS_0_LAYERS_1_3_WEIGHT = 278u,
    T_VOCODER_BLOCKS_3_BLOCKS_0_LAYERS_2_0_LOG_ALPHA = 279u,
    T_VOCODER_BLOCKS_3_BLOCKS_0_LAYERS_2_1_BIAS = 280u,
    T_VOCODER_BLOCKS_3_BLOCKS_0_LAYERS_2_1_WEIGHT = 281u,
    T_VOCODER_BLOCKS_3_BLOCKS_0_LAYERS_2_2_LOG_ALPHA = 282u,
    T_VOCODER_BLOCKS_3_BLOCKS_0_LAYERS_2_3_BIAS = 283u,
    T_VOCODER_BLOCKS_3_BLOCKS_0_LAYERS_2_3_WEIGHT = 284u,
    T_VOCODER_BLOCKS_3_BLOCKS_1_LAYERS_0_0_LOG_ALPHA = 285u,
    T_VOCODER_BLOCKS_3_BLOCKS_1_LAYERS_0_1_BIAS = 286u,
    T_VOCODER_BLOCKS_3_BLOCKS_1_LAYERS_0_1_WEIGHT = 287u,
    T_VOCODER_BLOCKS_3_BLOCKS_1_LAYERS_0_2_LOG_ALPHA = 288u,
    T_VOCODER_BLOCKS_3_BLOCKS_1_LAYERS_0_3_BIAS = 289u,
    T_VOCODER_BLOCKS_3_BLOCKS_1_LAYERS_0_3_WEIGHT = 290u,
    T_VOCODER_BLOCKS_3_BLOCKS_1_LAYERS_1_0_LOG_ALPHA = 291u,
    T_VOCODER_BLOCKS_3_BLOCKS_1_LAYERS_1_1_BIAS = 292u,
    T_VOCODER_BLOCKS_3_BLOCKS_1_LAYERS_1_1_WEIGHT = 293u,
    T_VOCODER_BLOCKS_3_BLOCKS_1_LAYERS_1_2_LOG_ALPHA = 294u,
    T_VOCODER_BLOCKS_3_BLOCKS_1_LAYERS_1_3_BIAS = 295u,
    T_VOCODER_BLOCKS_3_BLOCKS_1_LAYERS_1_3_WEIGHT = 296u,
    T_VOCODER_BLOCKS_3_BLOCKS_1_LAYERS_2_0_LOG_ALPHA = 297u,
    T_VOCODER_BLOCKS_3_BLOCKS_1_LAYERS_2_1_BIAS = 298u,
    T_VOCODER_BLOCKS_3_BLOCKS_1_LAYERS_2_1_WEIGHT = 299u,
    T_VOCODER_BLOCKS_3_BLOCKS_1_LAYERS_2_2_LOG_ALPHA = 300u,
    T_VOCODER_BLOCKS_3_BLOCKS_1_LAYERS_2_3_BIAS = 301u,
    T_VOCODER_BLOCKS_3_BLOCKS_1_LAYERS_2_3_WEIGHT = 302u,
    T_VOCODER_BLOCKS_3_BLOCKS_2_LAYERS_0_0_LOG_ALPHA = 303u,
    T_VOCODER_BLOCKS_3_BLOCKS_2_LAYERS_0_1_BIAS = 304u,
    T_VOCODER_BLOCKS_3_BLOCKS_2_LAYERS_0_1_WEIGHT = 305u,
    T_VOCODER_BLOCKS_3_BLOCKS_2_LAYERS_0_2_LOG_ALPHA = 306u,
    T_VOCODER_BLOCKS_3_BLOCKS_2_LAYERS_0_3_BIAS = 307u,
    T_VOCODER_BLOCKS_3_BLOCKS_2_LAYERS_0_3_WEIGHT = 308u,
    T_VOCODER_BLOCKS_3_BLOCKS_2_LAYERS_1_0_LOG_ALPHA = 309u,
    T_VOCODER_BLOCKS_3_BLOCKS_2_LAYERS_1_1_BIAS = 310u,
    T_VOCODER_BLOCKS_3_BLOCKS_2_LAYERS_1_1_WEIGHT = 311u,
    T_VOCODER_BLOCKS_3_BLOCKS_2_LAYERS_1_2_LOG_ALPHA = 312u,
    T_VOCODER_BLOCKS_3_BLOCKS_2_LAYERS_1_3_BIAS = 313u,
    T_VOCODER_BLOCKS_3_BLOCKS_2_LAYERS_1_3_WEIGHT = 314u,
    T_VOCODER_BLOCKS_3_BLOCKS_2_LAYERS_2_0_LOG_ALPHA = 315u,
    T_VOCODER_BLOCKS_3_BLOCKS_2_LAYERS_2_1_BIAS = 316u,
    T_VOCODER_BLOCKS_3_BLOCKS_2_LAYERS_2_1_WEIGHT = 317u,
    T_VOCODER_BLOCKS_3_BLOCKS_2_LAYERS_2_2_LOG_ALPHA = 318u,
    T_VOCODER_BLOCKS_3_BLOCKS_2_LAYERS_2_3_BIAS = 319u,
    T_VOCODER_BLOCKS_3_BLOCKS_2_LAYERS_2_3_WEIGHT = 320u,
    T_VOCODER_HEAD_0_LOG_ALPHA = 321u,
    T_VOCODER_HEAD_1_BIAS = 322u,
    T_VOCODER_HEAD_1_WEIGHT = 323u,
};

