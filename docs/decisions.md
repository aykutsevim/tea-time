# Decisions to confirm

`handover/04-ui-spec.md §1` says to implement the Design canvas at
`https://claude.ai/code/artifact/e47e3c8d-fd0e-46bd-8792-d9b02ff9a0ba` ("Ofis Çay Zamanlayıcısı").
That canvas holds two designs: **A · Porselen** (light, the `Main` artboard) and **B · Gece Ocağı** (dark).
The design was made independently of the written specs, and in a few places it disagrees with them. Also, `04-ui-spec.md` refers to a palette in "§3" that is not in the file; the design is the only palette source.

Each row has a **default** (what the slice prompts assume). Change the default here *before* running the affected slice's `/speckit-specify`, then adjust that slice file.

The product-level open questions (Q1–Q15) are in `handover/07-open-questions.md`; their defaults are used unchanged.

| # | Topic | Handover spec says | Design A shows | **Default** | Affects |
|---|---|---|---|---|---|
| D0 | Which design | — | A (light) and B (dark) | **Design A · Porselen** (the `Main` artboard). B is out of scope for v1 | 03 |
| D1 | Start while brewing | FR-9 / AC-2: Başlat disabled while a brew runs | While running, the primary button becomes **"Taze demledim"** (restart from 0) next to Sıfırla | **Follow the spec**: Başlat disabled while running (keeps AC-2). Use the design's button styling; label idle button "Çayı demledim, başlat" | 03 |
| D2 | Header left | Q6: keep RDC Partner logo (`rdc_partner_s`, 225×40) | Status dot + wordmark "OFİS ÇAYI" | **Logo** in the header-left slot (Q6 default), followed by the state-coloured dot | 03 |
| D3 | Header right icons | Gear (FR-8), mute (FR-31 / 04 §5a), Wi-Fi with long press (FR-23), 56×56 hit areas | Only Wi-Fi icon + clock | **Add** gear, mute and Wi-Fi icons left of the clock, 56×56 hit areas (04 §6) | 03 (gear/icons as placeholders), 04, 05, 06 |
| D4 | Colour palette | Tokens `text_primary`, `ok`, `warn`, `danger`, `card`, `muted` (04 §3, missing) | Per-state `bar` / `deep` / `soft` colours + neutrals | **Adopt the design palette** ([ui-design-reference.md §3](ui-design-reference.md)); map `ok`→FRESH/PERFECT `deep`, `warn`→OVER `deep`, `danger`→SPOILED `deep`, `text_primary` `#1F1A17`, `muted` `#6F675F` | 03 |
| D5 | Fonts | Montserrat or Inter; sizes 20/28/32/48 | Inter (body) + Space Grotesk (numbers); sizes 12–17 body, 26 clock, 34 title, 56 elapsed | **Design fonts and sizes**: Inter 14/17 (+13 bold caps), Space Grotesk 26 and 56 (digits + `:` only for 56). Both are OFL. Keep 04 §4 glyph ranges and symbol merge | 03 |
| D6 | Elapsed format | FR-11 / AC-5: `MM:SS` below 1 h, `H:MM:SS` from 1 h; AC-1 idle shows `00:00` | Always `HH:MM:SS`; idle `--:--:--` | **Follow the spec** (FR-11, AC-1, AC-5) | 02, 03 |
| D7 | "Next" line text | 04 §2: "Taze olmasına N dk", "Tam demine N dk", "Bayatlamasına N dk", "Zift olmasına N dk", SPOILED "—"; N = ceil minutes, "1 dk'dan az" under 1 min | "Tazeliğini yitirmesine", `M:SS kaldı`, SPOILED "Zift olalı … oldu" | **Follow the spec** texts (04 §2, AC-4) | 03 |
| D8 | Bottom stage timeline | Not in 04, but AC-9 mentions "the footer legend" | 5-segment timeline: per stage a bar, name, clock time it starts, "+N dk" / "şu an" | **Adopt the design's timeline** as the footer legend. Show clock times only when the clock is synced; otherwise show "+N dk" only | 03, 07 |
| D9 | Image backgrounds | PNGs are 200×200 with solid **white** background; assets README suggests `CF_TRUE_COLOR` (no alpha) on a white card | Images drawn at 196×196 inside a 240×240 circle filled with the state's `soft` colour | **Alpha-key** the white background in a reproducible script (`tools/`), convert to `CF_TRUE_COLOR_ALPHA`, show inside the coloured circle. Fallback if edges look bad: white circle | 03 |
| D10 | Chip label | Not in spec | Small pill above the title: BEKLEMEDE / DEMLENİYOR / TAZE / TAM DEMİNDE / BAYATLIYOR / İÇİLMEZ | **Adopt** (add to `ui_strings.c`) | 03 |
| D11 | Header centre | Not in spec (date/time "area" only) | Date centred (`27 Kasım 2026 Cuma`), clock `HH:MM` + small `:SS` on the right | **Adopt**: date centre, clock right. Not-synced: `--:--` + small "Saat senkronize edilmedi" in the date slot (FR-18) | 03, 07 |
| D12 | Image fade on change | Optional 300 ms fade | — | **Skip in 03**, add in 09 only if time allows | 03, 09 |

When a decision changes, update: this file → the affected slice prompts → (if already specified) the slice's `spec.md` via `/speckit-specify` or `/speckit-clarify`.
