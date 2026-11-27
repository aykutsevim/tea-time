# Contract: File mapping (FR-004)

All 41 files of the original `handover/` pack. "moved" = `git mv`, content changes limited to reference rewrites (documents) or none (binaries, code). "merged" = content absorbed into the named file, source deleted.

| # | Old path (`handover/…`) | Kind | Fate | New path / merged into |
|---|---|---|---|---|
| 1 | `README.md` | document | merged | `docs/README.md` |
| 2 | `01-legacy-analysis.md` | document | moved | `docs/legacy/legacy-analysis.md` |
| 3 | `02-functional-spec.md` | document | moved | `docs/product/functional-spec.md` |
| 4 | `03-technical-spec.md` | document | moved | `docs/design/technical-spec.md` |
| 5 | `04-ui-spec.md` | document | moved + merge target | `docs/design/ui-spec.md` (absorbs `docs/ui-design-reference.md`) |
| 6 | `05-hardware.md` | document | moved | `docs/hardware/hardware.md` |
| 7 | `06-acceptance-criteria.md` | document | moved | `docs/product/acceptance-criteria.md` |
| 8 | `07-open-questions.md` | document | merged | `docs/product/decisions.md` §1 (with `docs/decisions.md` → §2) |
| 9 | `CLAUDE.md.template` | template | merged | `CLAUDE.md` |
| 10 | `assets/README.md` | document | moved | `assets/README.md` |
| 11 | `assets/images/cay_acik.png` | image | moved | `assets/images/cay_acik.png` |
| 12 | `assets/images/cay_demle.png` | image | moved | `assets/images/cay_demle.png` |
| 13 | `assets/images/cay_standart.png` | image | moved | `assets/images/cay_standart.png` |
| 14 | `assets/images/cay_zift.png` | image | moved | `assets/images/cay_zift.png` |
| 15 | `assets/images/rdc_partner.png` | image | moved | `assets/images/rdc_partner.png` |
| 16 | `assets/images/rdc_partner_s.png` | image | moved | `assets/images/rdc_partner_s.png` |
| 17 | `assets/lvgl8_c_arrays/cay_acik.c` | code | moved | `docs/legacy/lvgl8_c_arrays/cay_acik.c` |
| 18 | `assets/lvgl8_c_arrays/cay_demle.c` | code | moved | `docs/legacy/lvgl8_c_arrays/cay_demle.c` |
| 19 | `assets/lvgl8_c_arrays/cay_standart.c` | code | moved | `docs/legacy/lvgl8_c_arrays/cay_standart.c` |
| 20 | `assets/lvgl8_c_arrays/cay_zift.c` | code | moved | `docs/legacy/lvgl8_c_arrays/cay_zift.c` |
| 21 | `assets/lvgl8_c_arrays/rdc_partner_s.c` | code | moved | `docs/legacy/lvgl8_c_arrays/rdc_partner_s.c` |
| 22 | `datasheets/README.md` | document | moved | `docs/hardware/datasheets/README.md` |
| 23 | `datasheets/CH422DS1_EN.pdf` | datasheet | moved | `docs/hardware/datasheets/CH422DS1_EN.pdf` |
| 24 | `datasheets/ESP32-S3-Touch-LCD-4.3-Sch.pdf` | datasheet | moved | `docs/hardware/datasheets/ESP32-S3-Touch-LCD-4.3-Sch.pdf` |
| 25 | `datasheets/Esp32-s3-wroom-1_wroom-1u_datasheet_en.pdf` | datasheet | moved | `docs/hardware/datasheets/Esp32-s3-wroom-1_wroom-1u_datasheet_en.pdf` |
| 26 | `datasheets/GT911_EN_Datasheet.pdf` | datasheet | moved | `docs/hardware/datasheets/GT911_EN_Datasheet.pdf` |
| 27 | `datasheets/PCF85063A.pdf` | datasheet | moved | `docs/hardware/datasheets/PCF85063A.pdf` |
| 28 | `datasheets/ST7262.pdf` | datasheet | moved | `docs/hardware/datasheets/ST7262.pdf` |
| 29 | `reference/README.md` | document | merged | `docs/legacy/README.md` |
| 30 | `reference/board_bringup/CMakeLists.txt` | code | moved | `docs/legacy/board_bringup/CMakeLists.txt` |
| 31 | `reference/board_bringup/idf_component.yml` | code | moved | `docs/legacy/board_bringup/idf_component.yml` |
| 32 | `reference/board_bringup/Kconfig.projbuild` | code | moved | `docs/legacy/board_bringup/Kconfig.projbuild` |
| 33 | `reference/board_bringup/lvgl_port.c` | code | moved | `docs/legacy/board_bringup/lvgl_port.c` |
| 34 | `reference/board_bringup/lvgl_port.h` | code | moved | `docs/legacy/board_bringup/lvgl_port.h` |
| 35 | `reference/board_bringup/main.c` | code | moved | `docs/legacy/board_bringup/main.c` |
| 36 | `reference/board_bringup/project_CMakeLists.txt` | code | moved | `docs/legacy/board_bringup/project_CMakeLists.txt` |
| 37 | `reference/board_bringup/sdkconfig.defaults` | code | moved | `docs/legacy/board_bringup/sdkconfig.defaults` |
| 38 | `reference/board_bringup/waveshare_rgb_lcd_port.c` | code | moved | `docs/legacy/board_bringup/waveshare_rgb_lcd_port.c` |
| 39 | `reference/board_bringup/waveshare_rgb_lcd_port.h` | code | moved | `docs/legacy/board_bringup/waveshare_rgb_lcd_port.h` |
| 40 | `reference/legacy_app/lv_tea_timer.c` | code | moved | `docs/legacy/app/lv_tea_timer.c` |
| 41 | `reference/legacy_app/lv_tea_timer.h` | code | moved | `docs/legacy/app/lv_tea_timer.h` |

**Totals**: 37 moved (8 documents, 6 images, 6 datasheets, 17 code), 4 merged (handover README, open questions, CLAUDE template, reference README), 0 removed. Of the moved files, 29 must stay byte-identical (images, PDFs, code).

Non-handover files also retired by merging: `docs/decisions.md` → `docs/product/decisions.md` §2; `docs/ui-design-reference.md` → `docs/design/ui-spec.md` §1/§3/§7.

## Corrections made during the move

| Where | Original reference | Corrected to | Why |
|---|---|---|---|
| `acceptance-criteria` AC-19 | `(05 §5)` | `(hardware §8)` | §5 is software versions; the drift caveats are §8 |
| `legacy-analysis` B2 | `(02 §4.4)` | `(functional-spec §4, FR-14)` | functional spec has no §4.4; persistence is FR-14 in §4 |
| `ui-spec`, `technical-spec`, `assets/README.md` | `04 §3` palette | `ui-spec §3` | the section did not exist; filled from the design reference |
