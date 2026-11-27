# Data Model: Main Screen

## BrewSession (`components/brew_timer`)

| Field | Type | Meaning |
|---|---|---|
| `running` | bool | brew in progress |
| `start_us` | int64 | `esp_timer_get_time()` at Start |

- `elapsed_s = (now_us − start_us) / 1 000 000`, clamped to `UINT32_MAX` (monotonic, no tick wrap — B1).
- Transitions: `idle --start--> running`; `running --reset--> idle`; start while running and reset while idle are no-ops.
- Not persisted in this slice (slice 07 adds the epoch and resume).

## DisplayState (computed by the UI refresh, from `brew_model`)

| Field | Source |
|---|---|
| `state` | `brew_state_for(running, elapsed, &thr)` |
| `elapsed_text` | `brew_format_elapsed()`; idle → `"00:00"` (FR-004) |
| `next_text` | per state (below) with `N = brew_remaining_minutes_ceil(remaining)` |
| `stage_permille` | `brew_stage_progress_permille()` |
| `footer[5]` | per stage: fill 0…1000, role (done / current / future) |

### Per-state presentation (values from `docs/design/ui-spec.md §3.1`, texts from `ui_strings.c`)

| State | Image symbol | Chip | Title / description (functional-spec §2) | Next line | Stage bar | Start | Sıfırla |
|---|---|---|---|---|---|---|---|
| IDLE | `img_tea_idle` | BEKLEMEDE | Henüz demlenmedi / Şöyle güzel… | idle hint "Demleyince düğmeye dokun, gerisini ben takip ederim." | hidden | enabled | disabled |
| BREWING | `img_tea_brewing` | DEMLENİYOR | Demleniyor... / Biraz sabır… | "Taze olmasına N dk" | to t_fresh | disabled | enabled |
| FRESH | `img_tea_ready` | TAZE | Taze! / Artık içilebilir… | "Tam demine N dk" | to t_perfect | disabled | enabled |
| PERFECT | `img_tea_ready` | TAM DEMİNDE | Tam demini aldı! / Off şu çay… | "Bayatlamasına N dk" | to t_over | disabled | enabled |
| OVER_STEEPED | `img_tea_ready` | BAYATLIYOR | Hâlâ güzel, içilir! / Taze değil… | "Zift olmasına N dk" | to t_spoiled | disabled | enabled |
| SPOILED | `img_tea_spoiled` | İÇİLMEZ | Artık İçme! / Zift gibi… | "—" | full, SPOILED `bar` | disabled | enabled |

`N == 0` → "1 dk'dan az". Colours per state: `bar` (dot, stage bar, footer bar), `deep` (chip text, start button bg, current footer label, SPOILED elapsed), `soft` (chip bg, image circle). Title colour per D4 mapping. Elapsed colour: `text_primary` running, `disabled` idle, SPOILED `deep`.

## FooterStage (5 entries)

| # | Name (ui_strings) | Start offset | End | Colour set |
|---|---|---|---|---|
| 0 | Demleniyor | 0 | t_fresh | BREWING |
| 1 | Taze | t_fresh | t_perfect | FRESH |
| 2 | Tam demi | t_perfect | t_over | PERFECT |
| 3 | Hâlâ güzel | t_over | t_spoiled | OVER_STEEPED |
| 4 | Zift | t_spoiled | — (open) | SPOILED |

Rules (running): stage i is **done** if `elapsed ≥ end_i` (fill 1000), **current** if it contains `elapsed` (fill = stage progress; stage 4 → 1000), **future** otherwise (fill 0). Idle: all future, fill 0. Label: current → bold `deep` + "şu an"; done → `text_button_secondary` + "+N dk"; future → `muted` + "+N dk". Clock time: "—" (no clock until slice 07).

## RefreshCache (inside `ui_main.c`)

`{ state, running, elapsed_shown, remaining_min, stage_permille, footer_fill[5], footer_role[5] }` initialised to impossible values so the first refresh paints everything. A widget is updated only if its cached input changed.

## Assets

| Symbol | From (`assets/images/`) | Format | Size |
|---|---|---|---|
| `img_tea_idle` | cay_demle.png | TRUE_COLOR_ALPHA, keyed | 200×200 |
| `img_tea_brewing` | cay_acik.png | TRUE_COLOR_ALPHA, keyed | 200×200 |
| `img_tea_ready` | cay_standart.png | TRUE_COLOR_ALPHA, keyed | 200×200 |
| `img_tea_spoiled` | cay_zift.png | TRUE_COLOR_ALPHA, keyed | 200×200 |
| `img_logo` | rdc_partner_s.png | TRUE_COLOR_ALPHA, own alpha | 225×40 |

Fonts: see research R2 table.
