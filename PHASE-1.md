# Phase 1 — English + Arabic

## Done
- MYSOREZ `languages/arabic/generals.str` (+ all other packs) in repo.
- `g_strFile` → `data/%s/generals.str` (MYSOREZ layout).
- MYSOREZ `render2dsentence.cpp` RTL / Arabic shaping applied.
- MYSOREZ `GameText.cpp` language-aware STR loading applied.
- `GX_LANGUAGE` env honored in `GetRegistryLanguage()`.
- IPA bundles `Defaults/languages/*` (arabic + others); launcher copies into Documents.

## Exit criteria
- Pick Arabic or English in Setup; game text loads from `data/<lang>/generals.str` when present.
