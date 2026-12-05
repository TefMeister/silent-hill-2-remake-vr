# 2026-12-05b — offline name lookups for the overnight /pd (grabs, the game's camera)

Our scripts only; they read `SHProto-Win64-Shipping.exe` on disk, nothing is kept from it. Run with the exe path first.

| script | what it answers |
| --- | --- |
| `names.py <exe> <regex>` | every identifier (UTF-8 and UTF-16) in the exe that matches |
| `functable.py <exe> <UFunction name>...` | the class's whole native UFunction table (`{name, exec}` pairs) around a name |
| `near.py <exe> <word> [span]` | the reflection names stored next to a word (a class's fields sit together) |
| `callers.py <exe> <ClassName>...` | the code that names a class (its StaticClass) and every direct call to it |

Results: modding-notes/2026-12-05b-overnight-grabs-camera-puddles-health-corners.md.
