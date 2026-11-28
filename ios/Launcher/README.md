# iOS Launcher

Matches the Android `SetupActivity` pre-game flow:

| Tab | Shipping IPA (`iOSLauncher.cpp`) | Swift shell (signed/xcodegen) |
|-----|----------------------------------|-------------------------------|
| Home | Launch Game / data status | Prefs + instructions |
| Online Account | Safari device-code → `generalsonline_session.txt` | Status + site link |
| Language | Menu/popup + Game text (separate, like Android) | Dual pickers → `menu_language` / `game_text` + `game_language.cfg` |
| Graphics | 30/60 Hz + UI scale | Sim rate |
| Help | IPAFire © / Telegram / site | Links |

**Sign In / Sign Up** are launcher-owned (Android `GeneralsOnlineActivity` parity). In-game Online only consumes the session file — it does not open Safari itself.

Store listing status: **Hidden** on IPAFire.
