/*
 * All user-visible Turkish texts (UTF-8). The only file in the firmware that may contain them.
 * Sources: docs/product/functional-spec.md §2, docs/design/ui-spec.md §1–§3, docs/product/decisions.md §2.
 */
#include "ui_strings.h"

#include "lvgl.h" /* LV_SYMBOL_PLAY */

const char *const ui_str_chip[BREW_STATE_COUNT] = {
    [BREW_IDLE] = "BEKLEMEDE",
    [BREW_BREWING] = "DEMLENİYOR",
    [BREW_FRESH] = "TAZE",
    [BREW_PERFECT] = "TAM DEMİNDE",
    [BREW_OVER] = "BAYATLIYOR",
    [BREW_SPOILED] = "İÇİLMEZ",
};

const char *const ui_str_title[BREW_STATE_COUNT] = {
    [BREW_IDLE] = "Henüz demlenmedi",
    [BREW_BREWING] = "Demleniyor...",
    [BREW_FRESH] = "Taze!",
    [BREW_PERFECT] = "Tam demini aldı!",
    [BREW_OVER] = "Hâlâ güzel, içilir!",
    [BREW_SPOILED] = "Artık İçme!",
};

const char *const ui_str_desc[BREW_STATE_COUNT] = {
    [BREW_IDLE] = "Şöyle güzel bir çay olsa da içsek.",
    [BREW_BREWING] = "Biraz sabır, güzel bir çay için beklenir.",
    [BREW_FRESH] = "Artık içilebilir, afiyet olsun.",
    [BREW_PERFECT] = "Off şu çay var ya dünyalara bedel, afiyet olsun.",
    [BREW_OVER] = "Taze değil ama hiç yoktan iyidir, iç bir tane daha.",
    [BREW_SPOILED] = "Zift gibi olmuştur, içip de mideni bozma. Yenisini mi demlesek?",
};

const char *const ui_str_next_fmt[BREW_STATE_COUNT] = {
    [BREW_IDLE] = "",
    [BREW_BREWING] = "Taze olmasına %u dk",
    [BREW_FRESH] = "Tam demine %u dk",
    [BREW_PERFECT] = "Bayatlamasına %u dk",
    [BREW_OVER] = "Zift olmasına %u dk",
    [BREW_SPOILED] = "",
};

const char *const ui_str_next_under_minute[BREW_STATE_COUNT] = {
    [BREW_IDLE] = "",
    [BREW_BREWING] = "Taze olmasına 1 dk'dan az",
    [BREW_FRESH] = "Tam demine 1 dk'dan az",
    [BREW_PERFECT] = "Bayatlamasına 1 dk'dan az",
    [BREW_OVER] = "Zift olmasına 1 dk'dan az",
    [BREW_SPOILED] = "",
};

const char *const UI_STR_NEXT_SPOILED = "—";
const char *const UI_STR_IDLE_HINT = "Demleyince düğmeye dokun, gerisini ben takip ederim.";

const char *const UI_STR_BTN_START = LV_SYMBOL_PLAY "  Demledim, başlat";
const char *const UI_STR_BTN_RESET = "Sıfırla";
const char *const UI_STR_ELAPSED_SUFFIX = "demlemeden beri";

const char *const UI_STR_CLOCK_UNSYNCED = "--:--";
const char *const UI_STR_WEEKDAY_UNSYNCED = "Saat senkronize edilmedi";
const char *const UI_STR_DATE_UNSYNCED = "--";

const char *const ui_str_stage[UI_FOOTER_STAGES] = {
    "Demleniyor", "Taze", "Tam demi", "Hâlâ güzel", "Zift",
};
const char *const UI_STR_NOW = "şimdi";
const char *const UI_STR_OFFSET_FMT = "+%u dk";
const char *const UI_STR_NO_TIME = "—";

const char *const UI_STR_GLYPH_TEST = "ş ğ ı İ ç ö ü â Ş Ğ Ç Ö Ü — →";
