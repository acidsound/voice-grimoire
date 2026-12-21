// Added after the locked v2.3 globals. The original W8A32 byte range is unchanged.
static constexpr int MIX_FEATURES = 20;
static constexpr int MIX_D = 2384;
static constexpr size_t MIX_BYTES = 16u + 4u * MIX_FEATURES * MIX_D;
static const float* g_mix_coeff = nullptr;
static float g_end_film[4][2048];
static bool g_pitch_override = false;
static float g_pitch_mix[4];
static float g_pitch_offset = 0.0f;

// Set an optional separate prosody blend. A null pointer restores timbre-linked prosody.
extern "C" KTTS_EXPORT int32_t ktts_set_pitch_control(const float* mix, float shift_st) {
    if (!isfinite(shift_st) || fabsf(shift_st) > 24.f) return -1;
    if (mix) {
        float sum = 0;
        for (int k=0; k<4; ++k) {
            if (!isfinite(mix[k]) || mix[k]<0.f) return -2;
            sum += mix[k];
        }
        if (sum<=1e-8f || !isfinite(sum)) return -2;
        for (int k=0; k<4; ++k) g_pitch_mix[k] = mix[k]/sum;
    }
    g_pitch_override = mix != nullptr;
    g_pitch_offset = shift_st * (0.6931471805599453f/12.f);
    return 0;
}

static bool init_mix24(const uint8_t* extra) {
    const char magic[] = "KTTSM24A";
    for (int b=0;b<8;++b) if (extra[b]!=magic[b]) return false;
    const uint32_t* shape = reinterpret_cast<const uint32_t*>(extra+8);
    if (shape[0]!=MIX_FEATURES || shape[1]!=MIX_D) return false;
    g_mix_coeff = reinterpret_cast<const float*>(extra+16);
    for (int s=0;s<4;++s) {
        float cond[64];
        for (int c=0;c<64;++c) {
            const float* weight = g_student.voice_enc_w + c*224;
            cond[c]=tanhf(dot_f32(g_student.voice_vectors+s*224,weight,224)+g_student.voice_enc_b[c]);
        }
        for (int l=0;l<4;++l) {
            for (int c=0;c<512;++c)
                g_end_film[s][l*512+c]=dot_f32(cond,g_student.film_w[l]+c*64,64)+g_student.film_b[l][c];
        }
    }
    return true;
}

// Mixtures are continuous over all faces of the simplex. No per-frame speaker MLP.
static void adapt_mix24(const float* w,float* speaker,float* gb,float* detail) {
    float f[MIX_FEATURES];
    float gate=0;
    for (int s=0;s<4;++s) gate+=w[s]*w[s];
    gate=clampf(2.f*(1.f-gate),0.f,1.f);
    for (int s=0;s<4;++s) f[s]=w[s]*gate;
    int p=4;
    for (int i=0;i<4;++i) for (int j=i+1;j<4;++j) {
        f[p]=4.f*w[i]*w[j];
        f[p+6]=f[p]*(w[j]-w[i]);
        ++p;
    }
    p=16;
    for (int i=0;i<4;++i) for (int j=i+1;j<4;++j) for (int k=j+1;k<4;++k)
        f[p++]=9.f*w[i]*w[j]*w[k];
    float delta[MIX_D];
    k_memset(delta,0,sizeof(delta));
    for (int k=0;k<MIX_FEATURES;++k) {
        if (f[k]==0.f) continue;
        const float* src=g_mix_coeff+k*MIX_D;
        for (int i=0;i<MIX_D;++i) delta[i]+=f[k]*src[i];
    }
    for(int c=0;c<256;++c) speaker[c]+=delta[c];
    for(int i=0;i<2048;++i) {
        float a=0.f;
        for(int s=0;s<4;++s) a+=w[s]*g_end_film[s][i];
        gb[i]=a+delta[256+i];
    }
    for(int c=0;c<80;++c) detail[c]=1.f+.55f*tanhf(delta[2304+c]);
}
