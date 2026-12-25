# Ověření míst označených OVĚŘ

| Místo v plánu | Stav | Jak to je |
|---|---|---|
| 5.1 Xcode | otevřené, riziko | Na stroji je Xcode 27.3 a macOS 27.2.1. Epic pro 5.9 uvádí Xcode 26.1.1 a macOS 14.5 až 15, verzi 26.4 označuje za nefunkční. O Xcode 27 a macOS 27 dokumentace nic neříká (hledáno 2026-12-25). |
| 5.3, 5.4 MCP a příkazy enginu | neověřeno | Engine není nainstalovaný. Obaly `sjezdue ue …` jsou přepsané z plánu a nikdy neběžely. |
| 8 `FPSemantics`, vlastní PCH | neověřeno | Zapsané v `SjezdSim.Build.cs`, přeložené zatím jen přes `clang++`. |
| 8 shoda s Pythonem | platí lépe, než plán čekal | Na tomhle Macu je výstup `simcli --json` shodný s `sjezd_golden.json` na bajt (čísla zaokrouhlená jako v refsim). |
| 9.3 FOV | zjištěno z webu | Web bere FOV jako vodorovné (`FOVMODE_HORIZONTAL_FIXED`), na výšku svislé. Unreal ho má taky vodorovně, na šířku se tedy hodnoty použijí přímo, bez přepočtu z kap. 9.3. |
