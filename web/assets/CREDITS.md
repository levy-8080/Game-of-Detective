# DEAD AIR — Asset Credits & Production Inventory

All assets listed below are original project assets created specifically for
this university software engineering project. No copyrighted third-party artwork
or external CDN assets are used. All presentation asset IDs are mapped centrally
in `web/js/assets.js` so individual expression variants or higher-resolution
revisions can be swapped cleanly in Milestone M7 without altering C++ or UI
rendering code.

## Backgrounds

| Asset Path | Asset ID | Milestone | Source / License |
|---|---|---|---|
| `backgrounds/main_menu.jpg` | `bg_main_menu` | M5 | Original AI-generated dark-noir illustration (local file) |
| `backgrounds/station_exterior.jpg` | `bg_station_exterior` | M6 | Original AI-generated dark-noir illustration (local file) |
| `backgrounds/broadcasting_studio.jpg` | `bg_broadcasting_studio` | M5 | Original AI-generated dark-noir illustration (local file) |
| `backgrounds/audio_archive.jpg` | `bg_audio_archive` | M5 | Original AI-generated dark-noir illustration (local file) |
| `backgrounds/basement.jpg` | `bg_basement` | M6 | Original AI-generated dark-noir illustration (local file) |
| `backgrounds/records_office.jpg` | `bg_records_office` | M6 | Original AI-generated dark-noir illustration (local file) |

## Character Portraits

| Asset Path | Character ID(s) | Expression Slots Mapped | Milestone | Source / License |
|---|---|---|---|---|
| `characters/nora_vale.jpg` | `nora_vale` | `normal`, `calm`, `suspicious`, `nervous`, `shocked` | M6 | Original AI-generated dark-noir portrait (local file) |
| `characters/felix_marr.jpg` | `felix_marr` | `normal`, `nervous`, `impatient`, `suspicious`, `shocked`, `tense` | M5 | Original AI-generated dark-noir portrait (local file) |
| `characters/saira_rahman.jpg` | `saira_rahman` | `normal`, `calm`, `suspicious`, `nervous`, `shocked` | M6 | Original AI-generated dark-noir portrait (local file) |
| `characters/jonah_pike.jpg` | `jonah_pike` | `normal`, `calm`, `nervous`, `suspicious`, `shocked` | M6 | Original AI-generated dark-noir portrait (local file) |
| `characters/arthur_hale.jpg` | `arthur_hale` | `normal`, `calm`, `suspicious`, `shocked`, `angry` | M6 | Original AI-generated dark-noir portrait (local file) |
| `characters/evelyn_voss.jpg` | `evelyn_voss` | `normal` (historical 2010 studio portrait) | M6 | Original AI-generated dark-noir portrait (local file) |

## UI & Audio

| Asset Path | Asset ID / Purpose | Milestone | Source / License |
|---|---|---|---|
| `ui/fallback-bg.svg` | fallback background | M5 | Original project SVG |
| `ui/fallback-portrait.svg` | fallback portrait | M5 | Original project SVG |
| `ui/signal-mark.svg` | UI frequency divider | M5 | Original project SVG |
| *(Web Audio API)* | dialogue blips & clue cue | M5 | Pure Web Audio oscillator synthesis in `web/js/audio.js` |

> [!NOTE]
> Expression slots (`characterId:expression`) are already wired in
> `web/js/assets.js` and rendered by `web/js/renderer.js` with mood labels.
> Per-expression portrait variations (e.g., separate `shocked` / `angry` face
> plates) and image compression/WebP optimization can be slotted into
> `CHARACTER_PORTRAITS` during Milestone M7 without touching engine logic.
