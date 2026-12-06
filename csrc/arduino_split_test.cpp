/* G-SP5: Arduino ライブラリ（arduino/src/SanoTTS.cpp）の**長文の経路**をホストで確かめる（D-070）。
 *
 *   make -C csrc arduino-split
 *
 * `SanoTTS.cpp` をそのままホストでコンパイルし、重み・stream・辞書・漢字 G2P だけを
 * 偽物に差し替える（**かなの G2P `saan_g2p` と区切り `saan_split_say` は本物**）。
 * 見るのは「どの区間がどの経路で読まれたか」と「合成を何回始めたか」だけで、音は見ない。
 *
 * ケース:
 *   kanji_within   上限内の漢字文 → 漢字 G2P 1 回・合成 1 回（区切らない = 今と同じ経路）
 *   kanji_split    上限を超える漢字文 + 末尾の `ありがとう`（**単独ならかな経路に判定される**）
 *                  → **全区間が漢字 G2P を通る**（ESP-IDF の main.c と同じ）・合成 3 回
 *   kana_over      350 ids を超えるかな中間表現（途中に `?`）
 *                  → **区切らずに断る**（かな経路は今どおり）・合成 0 回
 *
 * ⚠️ 前提（崩れたら以降を走らせない）: 全体が DICT / `ありがとう` 単独が KANA /
 *    かなの長文が KANA かつ 350 ids 超え。前提が崩れるとケースが何も試さなくなる。
 * ⚠️ 見ていないもの: 本物の辞書での読み / 音 / スピーカー経路（`say`）。
 */
#include <stdio.h>
#include <string.h>
#include <string>
#include <vector>

#include "SanoTTS.h"

extern "C" {
#include "core/saanotts.h"
#include "core/saanotts_stream.h"
#include "core/g2p.h"
#include "core/saan_pcm.h"
#include "core/saan_model.h"
#include "core/jdict.h"
#include "core/saan_dict.h"
#include "core/saan_kanji.h"
}

/* --- 偽物 ------------------------------------------------------------------ */
static std::vector<std::string> g_kanji_calls;   /* 漢字 G2P に渡った文 */
static int g_stream_inits = 0;                    /* 合成を始めた回数 */
static const size_t kFakeKanjiMaxBytes = 200;     /* これを超えたら「長すぎる」 */

extern "C" {
bool saan_model_open(saan_weights *w) { (void)w; return true; }
bool saan_dict_open(jdict_t *d) { (void)d; return true; }
int  saan_kanji_init(void) { return 1; }
const char *saan_kanji_strerror(saan_kanji_status s) { (void)s; return "偽の漢字 G2P"; }
saan_kanji_status saan_kanji_to_ids(const jdict_t *d, const char *text, size_t nbytes,
                                    void *arena, size_t arena_n, int32_t *ids,
                                    int32_t ids_cap, int32_t *n_ids, int *n_tokens) {
    (void)d; (void)arena; (void)arena_n;
    g_kanji_calls.push_back(std::string(text, nbytes));
    *n_tokens = 0;
    if (nbytes > kFakeKanjiMaxBytes) return SAAN_KANJI_ERR_TOO_LONG;
    const int32_t n = (int32_t)(nbytes / 3u) + 3;
    if (n > ids_cap) return SAAN_KANJI_ERR_TOO_LONG;
    for (int32_t i = 0; i < n; ++i) ids[i] = 0;
    *n_ids = n;
    return SAAN_KANJI_OK;
}
void saan_arena_init(saan_arena *a, void *buf, size_t size) {
    (void)buf; (void)size; memset(a, 0, sizeof *a);
}
size_t saan_stream_arena_used(int32_t n_ids) { (void)n_ids; return 0; }
saan_status saan_stream_init(saan_stream *st, const saan_weights *w, saan_arena *a,
                             const int32_t *ids, int32_t n_ids, float s_v) {
    (void)st; (void)w; (void)a; (void)ids; (void)n_ids; (void)s_v;
    ++g_stream_inits;
    return SAAN_OK;
}
saan_status saan_stream_pull_ptr(saan_stream *st, const float **pcm, int32_t *n_out) {
    (void)st; *pcm = NULL; *n_out = 0; return SAAN_OK;
}
int16_t  saan_f32_to_i16(float x) { return (int16_t)x; }
void     saan_pcm_reset(void) {}
uint64_t saan_pcm_checksum(void) { return 0; }
uint32_t saan_pcm_samples(void) { return 0; }
int32_t  saan_pcm_absmax(void) { return 0; }
}

/* --- 判定 ------------------------------------------------------------------ */
static int g_ng = 0;
#define OK(...) do { printf("OK   "); printf(__VA_ARGS__); printf("\n"); } while (0)
#define NG(...) do { printf("NG!  "); printf(__VA_ARGS__); printf("\n"); ++g_ng; } while (0)

static void sink(const int16_t *p, size_t n, void *u) { (void)p; (void)n; (void)u; }

static saan_g2p_route route_of(const std::string &s) {
    saan_g2p_status why; int32_t eb;
    return saan_g2p_classify(s.data(), s.size(), &why, &eb);
}

static int count_calls(const std::string &s) {
    int c = 0;
    for (size_t i = 0; i < g_kanji_calls.size(); ++i) c += (g_kanji_calls[i] == s);
    return c;
}

int main(void) {
    setvbuf(stdout, NULL, _IONBF, 0);

    const std::string S1 = "今日は朝から雨が降っていたので、駅まで歩いて行くのをやめてバスに乗りました。";
    const std::string S2 = "バスの中はとても混んでいて、座る場所がなかったので、ずっと立ったままでした。";
    const std::string TAIL = "ありがとう";
    const std::string LONG = S1 + S2 + TAIL;
    std::string KANA;
    for (int i = 0; i < 16; ++i) KANA += "あいうえおかきくけこ?";

    /* --- 前提 --- */
    int pre = 0;
    if (route_of(LONG) == SAAN_G2P_ROUTE_DICT) OK("前提: 長文全体は辞書経路");
    else { NG("前提: 長文全体が辞書経路にならない"); ++pre; }
    if (route_of(TAIL) == SAAN_G2P_ROUTE_KANA) OK("前提: `%s` 単独はかな経路（区間ごとに判定し直すと別経路になる）", TAIL.c_str());
    else { NG("前提: `%s` 単独がかな経路にならない（ケースが何も試さない）", TAIL.c_str()); ++pre; }
    if (LONG.size() > kFakeKanjiMaxBytes && S1.size() <= kFakeKanjiMaxBytes) OK("前提: 全体は偽の上限 %zu B を超え、1 文は収まる", kFakeKanjiMaxBytes);
    else { NG("前提: 偽の上限の置き方が違う"); ++pre; }
    {
        int32_t ids[1100]; int32_t n = 0; saan_g2p_info gi;
        const saan_g2p_status gs = saan_g2p(KANA.data(), KANA.size(), ids, 1100, &n, &gi);
        if (route_of(KANA) == SAAN_G2P_ROUTE_KANA && gs == SAAN_G2P_OK && n > SanoTTS::kMaxIds && KANA.size() <= SANOTTS_MAX_INPUT_BYTES)
            OK("前提: かなの長文は %zu B / %d ids（> %d）でかな経路", KANA.size(), (int)n, (int)SanoTTS::kMaxIds);
        else { NG("前提: かなの長文が想定と違う（route %d / g2p %d / %d ids / %zu B）", (int)route_of(KANA), (int)gs, (int)n, KANA.size()); ++pre; }
    }
    if (pre) { printf("⚠️ 前提が崩れたので以降は走らせない\n"); return 1; }

    SanoTTS tts;
    if (!tts.begin()) { NG("begin(): %s", tts.lastError()); return 1; }

    /* --- kanji_within --- */
    g_kanji_calls.clear(); g_stream_inits = 0;
    {
        const bool r = tts.synthesize(S1.c_str(), sink);
        if (r && g_kanji_calls.size() == 1 && g_stream_inits == 1)
            OK("kanji_within: 漢字 G2P 1 回・合成 1 回（区切らない）");
        else NG("kanji_within: 戻り %d / 漢字 G2P %zu 回 / 合成 %d 回（%s）", (int)r, g_kanji_calls.size(), g_stream_inits, tts.lastError());
    }

    /* --- kanji_split --- */
    g_kanji_calls.clear(); g_stream_inits = 0;
    {
        const bool r = tts.synthesize(LONG.c_str(), sink);
        const int tail = count_calls(TAIL);
        if (r && g_stream_inits == 3 && tail == 2)
            OK("kanji_split: 3 区間を合成し、`%s` も漢字 G2P を通った（検査 + 発話で 2 回）", TAIL.c_str());
        else NG("kanji_split: 戻り %d / 合成 %d 回（期待 3）/ `%s` が漢字 G2P を通った回数 %d（期待 2。**0 ならかな経路で読まれた**）（%s）",
                (int)r, g_stream_inits, TAIL.c_str(), tail, tts.lastError());
    }

    /* --- kana_over --- */
    g_kanji_calls.clear(); g_stream_inits = 0;
    {
        const bool r = tts.synthesize(KANA.c_str(), sink);
        if (!r && g_stream_inits == 0 && g_kanji_calls.empty())
            OK("kana_over: 区切らずに断った（合成 0 回）: %s", tts.lastError());
        else NG("kana_over: 戻り %d / 合成 %d 回（期待 0。**かな経路は区切らない**）", (int)r, g_stream_inits);
    }

    if (g_ng) { printf("NG! %d 件\n", g_ng); return 1; }
    printf("OK  G-SP5 全部通った\n");
    return 0;
}
