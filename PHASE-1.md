# Phase 1 — English + Arabic

## Done
- MYSOREZ `languages/arabic/generals.str` (+ all other packs) in repo and IPA `Defaults/languages/`.
- `g_strFile` → `data/%s/generals.str` (MYSOREZ layout).
- MYSOREZ `render2dsentence.cpp` RTL / Arabic shaping + FreeType iOS font locate.
- MYSOREZ `GameText.cpp` language-aware STR loading.
- `GX_LANGUAGE` env honored in `GetRegistryLanguage()`.
- Device locale default (`ar*` → Arabic, else English); launcher override.

## Exit criteria
- Menus/tooltips readable in EN (retail CSF) and AR (`.str` + RTL).
