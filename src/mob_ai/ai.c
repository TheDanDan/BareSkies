// Integer-only tactician inference. See ai.h. Firmware-portable.
#include "ai.h"

static inline int mob_ai_weight_count(int type, int na, int nh) {
    if (type == MOB_AI_SCORER) return na * MOB_AI_NF + na * MOB_AI_NROW;
    return nh * MOB_AI_NF + na * (nh + 1) + na * MOB_AI_NROW;
}

static inline int8_t mob_ai_q(int32_t num, int32_t den) {
    if (den == 0) return 0;
    int32_t v = (num * 127) / den;
    if (v > 127) v = 127;
    if (v < -127) v = -127;
    return (int8_t)v;
}

static inline int mob_ai_decide(const mob_ai_net_t *net, const int8_t feat[MOB_AI_NF],
              const int8_t rowf[][MOB_AI_NROW], uint16_t mask, int32_t *scores_out) {
    const int8_t *w = net->w;
    int na = net->na;
    int32_t h[MOB_AI_MAX_HID + 1];
    const int8_t *wr;
    if (net->type == MOB_AI_MLP) {
        int nh = net->nh;
        for (int j = 0; j < nh; j++) {
            int32_t s = 0;
            for (int i = 0; i < MOB_AI_NF; i++) s += (int32_t)w[i] * feat[i];
            w += MOB_AI_NF;
            s >>= 7;
            h[j] = s < 0 ? 0 : (s > 127 ? 127 : s);
        }
        h[nh] = 127;
    }
    // w now points at the output layer
    const int8_t *wo = w;
    int stride = net->type == MOB_AI_MLP ? net->nh + 1 : MOB_AI_NF;
    wr = wo + na * stride;
    int best = -1;
    int32_t bests = 0;
    for (int a = 0; a < na; a++) {
        int32_t s = 0;
        const int8_t *row = wo + a * stride;
        if (net->type == MOB_AI_MLP)
            for (int j = 0; j < stride; j++) s += (int32_t)row[j] * h[j];
        else
            for (int i = 0; i < MOB_AI_NF; i++) s += (int32_t)row[i] * feat[i];
        if (rowf)
            for (int k = 0; k < MOB_AI_NROW; k++) s += (int32_t)wr[a * MOB_AI_NROW + k] * rowf[a][k];
        if (scores_out) scores_out[a] = s;
        if (!(mask & (1u << a))) continue;
        if (best < 0 || s > bests) { best = a; bests = s; }
    }
    return best;
}
