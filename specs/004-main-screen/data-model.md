# Data Model: Main Screen (Design B · Gece Ocağı)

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
| `stage_permille` | `brew_stage_progress_permille()` (progress of the current stage) |
| `stage[5]` | per stage: fill 0…1000 and role (done / current / future) — drives both the ring arcs and the list rows |
| `marker_angle` | `(current_stage_index × 1000 + stage_permille) × 72° / 1000`, measured clockwise from 12 o'clock; hidden when idle |

### Per-state presentation (colours from `docs/design/ui-spec.md §3.1`, texts from `ui_strings.c`)

| State | Image | Chip | Title / description (functional-spec §2) | Next line | Start | Sıfırla |
|---|---|---|---|---|---|---|
| IDLE | `img_tea_idle` | BEKLEMEDE | Henüz demlenmedi / Şöyle güzel… | idle hint | enabled | disabled |
| BREWING | `img_tea_brewing` | DEMLENİYOR | Demleniyor... / Biraz sabır… | "Taze olmasına N dk" | disabled | enabled |
| FRESH | `img_tea_ready` | TAZE | Taze! / Artık içilebilir… | "Tam demine N dk" | disabled | enabled |
| PERFECT | `img_tea_ready` | TAM DEMİNDE | Tam demini aldı! / Off şu çay… | "Bayatlamasına N dk" | disabled | enabled |
| OVER_STEEPED | `img_tea_ready` | BAYATLIYOR | Hâlâ güzel, içilir! / Taze değil… | "Zift olmasına N dk" | disabled | enabled |
| SPOILED | `img_tea_spoiled` | ⚠ İÇİLMEZ (`danger`) | Artık İçme! / Zift gibi… | "—" | disabled | enabled |

`N == 0` → "1 dk'dan az". Per state: chip and title colour = state `text` (SPOILED chip `danger` + warning icon), halo = state `halo`, start button bg = state `bar` with text = state button-text colour, marker border = state `bar`. Elapsed colour: `text_primary` running, `faint` idle. Disabled buttons: bg `outline`, text `faint`.

## Stage (5 entries, shared by ring and list)

| # | Name (ui_strings) | Start | End | Colour set (ui-spec §3.1) |
|---|---|---|---|---|
| 0 | Demleniyor | 0 | t_fresh | BREWING |
| 1 | Taze | t_fresh | t_perfect | FRESH |
| 2 | Tam demi | t_perfect | t_over | PERFECT |
| 3 | Hâlâ güzel | t_over | t_spoiled | OVER_STEEPED |
| 4 | Zift | t_spoiled | — (open) | SPOILED |

Rules (running): stage i is **done** if `elapsed ≥ end_i` (fill 1000), **current** if it contains `elapsed` (fill = `stage_permille`; stage 4 → 1000), **future** otherwise (fill 0). Idle: all future, fill 0.

| Role | Ring arc | List dot | List name | Offset | Time | Row bg |
|---|---|---|---|---|---|---|
| done | track `dim`, fill 1000 `bar` | filled `bar` | `text_done`, regular | "+N dk" `muted` | `text_secondary` | none |
| current | track `dim`, fill = progress `bar` | filled `bar` | stage `text`, **bold** | "şimdi" `muted` | `text_primary` | `row_hi` |
| future | track `dim`, fill 0 | hollow (border `bar`) | `muted`, regular | "+N dk" `muted` | `muted` | none |

Clock time: "—" until the clock is synced (slice 07).

## RefreshCache (inside `ui_main.c`)

`{ state, running, elapsed_shown, remaining_min, stage_permille, stage_fill[5], stage_role[5], marker_angle }` initialised to impossible values so the first refresh paints everything. A widget is updated only if its cached input changed.

## Assets

| Symbol | From (`assets/images/`) | Format | Size |
|---|---|---|---|
| `img_tea_idle` | cay_demle.png | TRUE_COLOR_ALPHA, keyed, box-downscaled | 156×156 |
| `img_tea_brewing` | cay_acik.png | same | 156×156 |
| `img_tea_ready` | cay_standart.png | same | 156×156 |
| `img_tea_spoiled` | cay_zift.png | same | 156×156 |

No logo (D2). Fonts: research R2 table.
