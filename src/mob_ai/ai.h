// BareSkies mob / boss tactician: integer-only inference.
//
// This file and ai.c are written to drop into the firmware unchanged: no floats,
// no malloc, no libc beyond <stdint.h>. Everything else in tools/sim is host-only.
//
// A policy picks one of MOB_AI_MAX_ACT discrete "macro actions" (attack, approach,
// flank, ...) from a vector of int8 features (127 ~= 1.0). The executor in the
// game then carries the action out; the AI never changes attack timing, so every
// telegraph stays exactly as designed.
//
// Two model types share one interface:
//   MOB_AI_SCORER: score[a] = sum_i W[a][i] * f[i]                (linear utility)
//   MOB_AI_MLP:    h[j] = relu(sum_i W1[j][i] * f[i] >> 7)          (int8 hidden layer)
//              score[a] = sum_j W2[a][j] * h[j] + W2[a][nh] * 127
// Both add per-row terms R[a][k] * rowf[a][k] (k < 2: "same as previous action"
// and "time since this action became ready"). Impossible actions are masked.
#ifndef BS_ORDINARY_H
#define BS_ORDINARY_H
#include <stdint.h>

#define MOB_AI_NF 16       // features per decision (feature 0 is the constant 127)
#define MOB_AI_NROW 2      // per-action row features
#define MOB_AI_MAX_ACT 10
#define MOB_AI_MAX_HID 16

enum { MOB_AI_SCORER = 0, MOB_AI_MLP = 1 };

// Ordinary mob actions
enum { MOB_MA_ATTACK, MOB_MA_ATTACK_LEAD, MOB_MA_APPROACH, MOB_MA_RETREAT, MOB_MA_FLANK_L, MOB_MA_FLANK_R,
       MOB_MA_INLAND, MOB_MA_BEHIND, MOB_MA_HOLD, MOB_MA_N };

typedef struct {
    uint8_t type;     // MOB_AI_SCORER or MOB_AI_MLP
    uint8_t na;       // number of actions
    uint8_t nh;       // hidden units (MLP only)
    const int8_t *w;  // weights, layout given by mob_ai_weight_count()
} mob_ai_net_t;

// Number of int8 weights the net uses.
static inline int mob_ai_weight_count(int type, int na, int nh);

// Returns the chosen action (lowest index wins ties), or -1 if mask is 0.
// rowf may be 0 (treated as all zero). scores_out may be 0.
static inline int mob_ai_decide(const mob_ai_net_t *net, const int8_t feat[MOB_AI_NF],
              const int8_t rowf[][MOB_AI_NROW], uint16_t mask, int32_t *scores_out);

// Integer helpers usable by feature extraction on the device.
static inline int8_t mob_ai_q(int32_t num, int32_t den);  // clamp(127*num/den, -127, 127)

#endif
