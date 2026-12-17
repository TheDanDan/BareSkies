// BareSkies mob / boss tactician: integer-only inference.
//
// This file and ai.c are written to drop into the firmware unchanged: no floats,
// no malloc, no libc beyond <stdint.h>. Everything else in tools/sim is host-only.
//
// A policy picks one of AI_MAX_ACT discrete "macro actions" (attack, approach,
// flank, ...) from a vector of int8 features (127 ~= 1.0). The executor in the
// game then carries the action out; the AI never changes attack timing, so every
// telegraph stays exactly as designed.
//
// Two model types share one interface:
//   AI_SCORER: score[a] = sum_i W[a][i] * f[i]                (linear utility)
//   AI_MLP:    h[j] = relu(sum_i W1[j][i] * f[i] >> 7)          (int8 hidden layer)
//              score[a] = sum_j W2[a][j] * h[j] + W2[a][nh] * 127
// Both add per-row terms R[a][k] * rowf[a][k] (k < 2: "same as previous action"
// and "time since this action became ready"). Impossible actions are masked.
#ifndef BS_AI_H
#define BS_AI_H
#include <stdint.h>

#define AI_NF 16       // features per decision (feature 0 is the constant 127)
#define AI_NROW 2      // per-action row features
#define AI_MAX_ACT 10
#define AI_MAX_HID 16

enum { AI_SCORER = 0, AI_MLP = 1 };

// Boss actions
enum { BA_GUST, BA_UPDRAFT, BA_DIVE, BA_SCORCH, BA_INHALE,
       BA_APPROACH, BA_RETREAT, BA_CIRCLE_L, BA_CIRCLE_R, BA_HOLD, BA_N };
#define BA_NATK 5
// Ordinary mob actions
enum { MA_ATTACK, MA_ATTACK_LEAD, MA_APPROACH, MA_RETREAT, MA_FLANK_L, MA_FLANK_R,
       MA_INLAND, MA_BEHIND, MA_HOLD, MA_N };

typedef struct {
    uint8_t type;     // AI_SCORER or AI_MLP
    uint8_t na;       // number of actions
    uint8_t nh;       // hidden units (MLP only)
    const int8_t *w;  // weights, layout given by ai_weight_count()
} ai_net_t;

// Number of int8 weights the net uses.
int ai_weight_count(int type, int na, int nh);

// Returns the chosen action (lowest index wins ties), or -1 if mask is 0.
// rowf may be 0 (treated as all zero). scores_out may be 0.
int ai_decide(const ai_net_t *net, const int8_t feat[AI_NF],
              const int8_t rowf[][AI_NROW], uint16_t mask, int32_t *scores_out);

// Integer helpers usable by feature extraction on the device.
int8_t ai_q(int32_t num, int32_t den);  // clamp(127*num/den, -127, 127)

#endif
