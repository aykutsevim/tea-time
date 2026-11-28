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

const char *const UI_STR_BTN_START = LV_SYMBOL_PLAY " Demledim, başlat";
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

const char *const UI_STR_SETTINGS_TITLE = "Demleme Süreleri";
const char *const ui_str_settings_row[UI_SETTINGS_ROWS] = {
    "Taze", "Tam dem", "Fazla demli", "Zift",
};
const char *const UI_STR_SETTINGS_MIN_FMT = "%u dk";
const char *const UI_STR_SETTINGS_MINUS = "-";
const char *const UI_STR_SETTINGS_PLUS = "+";
const char *const UI_STR_SETTINGS_SOUND = "Sesli uyarı";
const char *const UI_STR_SETTINGS_BTN_DEFAULT = "Varsayılan";
const char *const UI_STR_SETTINGS_BTN_CANCEL = "İptal";
const char *const UI_STR_SETTINGS_BTN_SAVE = "Kaydet";
const char *const UI_STR_SETTINGS_ERR_ORDER = "Her süre bir öncekinden büyük olmalı";
const char *const UI_STR_SETTINGS_ERR_RANGE = "Süreler geçerli aralık dışında (1-1440 dk)";
const char *const UI_STR_SETTINGS_ERR_WHOLE = "Süreler tam dakika olmalı";

const char *const UI_STR_TOAST_READY = "Çay hazır!";
const char *const UI_STR_SETTINGS_BTN_TEST = "Test";

const char *const UI_STR_WIFI_AP_BADGE = "AP";
const char *const UI_STR_WIFI_BANNER_TITLE = "Wi-Fi Kurulumu";
const char *const UI_STR_WIFI_BANNER_MSG_FMT = "Wi-Fi kurulumu: %s ağına bağlanın";
const char *const UI_STR_WIFI_BANNER_PASS_FMT = "Şifre: %s";
const char *const UI_STR_WIFI_BANNER_CLOSE = "Kapat";
const char *const UI_STR_WIFI_TOAST_CONNECTED_FMT = "%s\nIP: %s";
const char *const UI_STR_WIFI_TOAST_CONNECTING_FMT = "Bağlanıyor: %s";
const char *const UI_STR_WIFI_FORGET_TITLE = "Wi-Fi ağını unut?";
const char *const UI_STR_WIFI_FORGET_BODY = "Kayıtlı ağ silinecek ve kurulum ağı açılacak.";
const char *const UI_STR_WIFI_FORGET_CANCEL = "İptal";
const char *const UI_STR_WIFI_FORGET_CONFIRM = "Unut";

const char *const ui_str_weekday[7] = {
    "Pazar", "Pazartesi", "Salı", "Çarşamba", "Perşembe", "Cuma", "Cumartesi",
};
const char *const ui_str_month[12] = {
    "Ocak", "Şubat", "Mart", "Nisan", "Mayıs", "Haziran",
    "Temmuz", "Ağustos", "Eylül", "Ekim", "Kasım", "Aralık",
};
const char *const UI_STR_DATE_FMT = "%d %s %d";
const char *const UI_STR_CLOCK_HM_FMT = "%02d:%02d";
const char *const UI_STR_CLOCK_SEC_FMT = ":%02d";
