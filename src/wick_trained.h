// Generated with tools/sync_wick.py
#define WK_HP_BASE 2300
#define WK_HP_PER 2700
#define WK_P2_FRAC 0.66f
#define WK_P3_FRAC 0.33f
#define WK_TRANSITION 30
#define WK_HOVER 2.0f
#define WK_R 0.75f
#define WK_H 2.5f
#define WK_LEASH 14.0f
#define WK_IDLE_P1 31
#define WK_IDLE_P2 26
#define WK_IDLE_P3 21
#define WK_GLIDE 0.20f
#define WK_GLIDE_DIST 5.0f
#define WK_STUN_MULT 1.5f
#define WK_P3_TELL 80
#define WK_P3_REC 70
#define WK_P3_REC_MIN 6
#define WK_GUST_TELL 12
#define WK_GUST_N 5
#define WK_GUST_GAP 4
#define WK_GUST_SPEED 0.70f
#define WK_GUST_TURN 0.0873f
#define WK_GUST_TURN3 0.1047f
#define WK_GUST_HOME_T 20
#define WK_GUST_LIFE 40
#define WK_GUST_DMG 1
#define WK_GUST_KB 2.5f
#define WK_GUST_HIT 0.15f
#define WK_GUST_REC 12
#define WK_GUST_IFRAMES 10
#define WK_MAX_CHARGES 5
#define WK_SHOVE_TELL 8
#define WK_SHOVE_CHAIN 4
#define WK_SHOVE_R 2.5f
#define WK_SHOVE_DMG 3
#define WK_SHOVE_KB 4.0f
#define WK_SHOVE_REC 10
#define WK_HUG_R 3.0f
#define WK_HUG_T 30
#define WK_LINE_TELL 10
#define WK_LINE_LEN 8.0f
#define WK_LINE_HALF 0.75f
#define WK_LINE_DMG 2
#define WK_LINE_KB 2.0f
#define WK_LINE_REC 8
#define WK_RING_TELL 12
#define WK_RING_IN 3.0f
#define WK_RING_OUT 6.0f
#define WK_RING_DMG 2
#define WK_RING_KB 2.0f
#define WK_RING_REC 10
#define WK_RAM_TELL 16
#define WK_RAM_LEN 10.0f
#define WK_RAM_SPEED 0.6f
#define WK_RAM_HALF 1.05f
#define WK_RAM_DMG 5
#define WK_RAM_KB 6.0f
#define WK_RAM_STUN 30
#define WK_RAM_BELL 50
#define WK_UND_TELL 10
#define WK_UND_R 8.0f
#define WK_UND_PULL 2.5f
#define WK_UND_T 5
#define WK_UND_REC 14
#define WK_SKY_TELL 12
#define WK_SKY_RISE 3.0f
#define WK_SKY_GROW 0.5f
#define WK_SKY_R 6.0f
#define WK_SKY_H 0.9f
#define WK_SKY_DMG 4
#define WK_SKY_KB 3.0f
#define WK_SKY_STUN 20
#define WK_PIN_TELL 20
#define WK_PIN_BEAT 10
#define WK_PIN_BEATS 4
#define WK_PIN_ARM 0.5f
#define WK_PIN_R0 1.2f
#define WK_PIN_R1 5.5f
#define WK_PIN_H 0.9f
#define WK_PIN_DMG 2
#define WK_PIN_KB 2.0f
#define WK_PIN_OPEN 12
#define WK_PERCH_Y 2.5f
#define WK_PERCH_T 40
#define WK_ELIGIBLE_T 160
#define WK_RETURN_SHIELD 20
#define WK_VOID_DMG 3
#define WK_VOID_STREAK_T 2400
#define WK_SOUP_CREDITS 4
#define WK_SOUP_CD 400
#define WK_SOUP_HEAL 8
#define WK_SOUP_EAT 32
static const int8_t WK_WEIGHTS[8][8] = {
    {12, -4, -12, -7, -9, 5, 15, -3},
    {2, 2, -14, 8, 8, -4, 13, -3},
    {1, -8, 7, -10, 7, -2, -16, -11},
    {-3, 2, -3, -14, 14, 11, 12, 13},
    {-13, -6, 10, -7, -14, 1, -12, -4},
    {-5, 5, 4, -3, 14, -2, 5, 9},
    {-9, 5, 0, 12, -16, -5, 13, -14},
    {-4, 12, 15, 12, -5, -13, 0, -11},
};
static const int8_t WK_GLIDE_W[8] = {14, -16, 6, -8, 4, 3, -11, 0};
