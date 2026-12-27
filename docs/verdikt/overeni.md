# Ověření míst označených OVĚŘ

| Místo v plánu | Stav | Jak to je |
|---|---|---|
| 5.1 Xcode, macOS | vyřešeno | Xcode 27.3 na macOS 27.2.1 engine přeloží. `Engine/Config/Apple/Apple_SDK.json` povoluje Xcode 15.2 až 27.9, doporučuje 26.1.1. Od Xcode 26 je potřeba zvlášť Metal Toolchain (`xcodebuild -downloadComponent MetalToolchain`, 839 MB), jinak balíček spadne na shaderech. |
| 5.4 příkazy enginu | vyřešeno pro `build`, `test`, `levels` | Tvary z plánu platí. Navíc `-UBADisableRemote`: akcelerátor překladu jinak naslouchá na síti. `ue test` věří jen zprávě `index.json`. |
| 5.3 MCP | vyřešeno | Pluginy se jmenují `ModelContextProtocol` a `ToolsetRegistry`, sady `…Toolset`. Server se sám nespouští (`bAutoStartServer`), zapíná ho `Config/DefaultEditorPerProjectUserSettings.ini`. Port je 8017, protože 8000 bývá obsazený. Naslouchá jen na 127.0.0.1. Zkouška přes `sjezdue mcp call` prošla: výpis nástrojů, krychle, snímek, smazání, oba testy, `GetSpec`. Server nabízí jen 4 obecné nástroje, ostatní se volají přes `call_tool`. Během delší úlohy editoru volání odmítne, stačí zopakovat. |
| 5.3 vlastní nástroj | registrace ověřena | Modul s commandlety se musí načítat ve fázi `Default` (jinak engine commandlet nenajde), registr nástrojů ale vzniká až po startu enginu: registrace proto čeká na `GetOnPostEngineInit()`. |
| 5.2 Virtual Shadow Maps | vyřešeno | Vypnuté v `DefaultEngine.ini` spolu s Nanite, HW ray tracingem a MegaLights. |
| UR17 analytika | vyřešeno | Proměnná `ModelContextProtocol.EnableAnalytics` existuje a je vypnutá. Engine navíc ve výchozím stavu posílá hlášení pádů a statistiky použití; vypíná to `Config/DefaultEditorSettings.ini`, hlídá test `Sjezd.Config.Privacy`. Jeden pád cooku před vypnutím se k serveru Epicu připojil. |
| pluginy | odchylka od 5.3 | Místo `All Toolsets` je `DisableEnginePluginsByDefault` a jen pět sad nástrojů. Plugin `Cascade` musí zůstat zapnutý: bez něj hlásí `RendererSettings` chybu a commandlety končí kódem 1. |
| balíček a MCP | vyřešeno | `ToolsetRegistry` přidává své manifesty do každého cooku, i když je plugin jen pro editor, a cook pak spadne. Pomáhá `DirectoriesToNeverCook`. |
| 8 `FPSemantics`, vlastní PCH | vyřešeno | Modul se s `Precise` a vlastním PCH přeloží. `SJEZDSIM_API` z enginu v jádře použít nejde (rozbalí se na `DLLEXPORT` z hlaviček enginu), proto vlastní makro v `Api.h`. |
| 8 shoda enginu se `simcli` | platí na bit | Otisky všech 18 běhů jsou v enginu stejné jako v `simcli --hash`. |
| 8 shoda s Pythonem | platí lépe, než plán čekal | Na tomhle Macu je výstup `simcli --json` shodný s `sjezd_golden.json` na bajt (čísla zaokrouhlená jako v refsim). |
| 9.3 FOV | zjištěno z webu | Web bere FOV jako vodorovné (`FOVMODE_HORIZONTAL_FIXED`), na výšku svislé. Unreal ho má taky vodorovně, na šířku se tedy hodnoty použijí přímo, bez přepočtu z kap. 9.3. |
| 5.1 disk pro engine | rozhodnuto | Externí disk je HFS+ rozlišující velikost písmen, engine proto půjde do obrazu disku s APFS, který na něm leží (`hdiutil attach` po restartu). Stroj zůstává MacBook Pro s 32 GB; M2 s 16 GB zamítl Ol1n 25. 12. |
| 5.4 balíček | vyřešeno | `-archive` na Macu zkopíruje aplikaci bez obsahu a knihoven, proto se používá jen `-stagingdirectory`. |
| UQ5 bundle id | rozhodnuto | `com.ol1n.sjezdue` podle společných pravidel, ne `now.olin.sjezdue` z plánu. |
| 5.2 SM5 a SM6 | zjištěno | Na M1 Pro engine SM6 odmítne a jede v SM5; balíček se proto sestavuje jen pro SM5. |
| 5.2 shadery nad limit M1 | vyřešeno | Příprava PSO dopředu hlásila 4 shadery, které se nevejdou do paměti M1 (49 152 B, limit 32 768 B). Hra je nepoužívá: bez přípravy globálních shaderů (`r.PSOPrecache.GlobalShaders=0`) je chyb nula. Které to jsou, se nezjišťovalo. |
| 10.2 síť za běhu | platí | `UDynamicMeshComponent` je v modulu enginu, plugin netřeba. Obě tratě (144 dílů) se postaví za běhu, UV má plnou přesnost. |
| 10.1 terén | odchylka | Místo pásu podél osy je mřížka z výšky nejbližší trati: pás ±(W/2 + 300 m) by se v zatáčkách s poloměrem 90 m překlápěl přes sebe. |
| 10.5 materiály jako kód | platí | `UMaterialEditingLibrary` a uzel `Custom` fungují z commandletu i s `-nullrhi`. |
| 11.1 stupně | platí | Seznamy proměnných jsou v `Config/DefaultSjezdTiers.ini`; předpona `Default` je nutná, aby se soubor dostal do balíčku. |
| 9.1 obloha | zjištěno | `SkyAtmosphere` je pod obzorem černá, z kopce je to vidět. Zakrývá to výšková mlha. |
| 10.3 bake | platí | Commandlet vyrobí 112 sítí ze stejných generátorů jako šedá verze. `Content/Generated/STAMP.json` drží otisk geometrie; test `Sjezd.Gen.Stamp` pozná, že generátory a assety nesedí. |
| 10.5 uzel `Custom` | zjištěno | Pomocné funkce HLSL jdou do pole `Preamble` (nové v 5.x). Uzel barvy vrcholu nemá výstup RGBA, alfa se připojuje zvlášť. |
| 11.1 názvy cvarů | platí | Všechny proměnné v `Config/DefaultSjezdTiers.ini` engine zná. |
| 11.1 výkon | změřit znovu | **Neplatí pro 1920×1200:** engine okno větší než plocha (1512×982 bodů) potichu zmenšil na 1280×720, v tom rozlišení jsou i snímky. Opraveno přepínačem `-ForceRes`. Původní zápis, M1 Pro, editor spuštěný jako hra: `Plynula` 76 fps (95. percentil 13,9 ms). `Wow` měl s TSR 67 % 27 fps, s 57 % 28,6 fps, s 50 % 30,4–30,9 fps (95. percentil 47 ms); platí 50 %. |
| 11.2 jas | splněno | Slunce a stín odlišuje `ue shots` porovnáním se snímkem bez stínů, sníh pozná podle masky z materiálu. Cíl je průměr mediánů přes místa se stínem; jednotlivá místa kolísají o několik bodů. |
| 11.3 podpovrchový rozptyl | nepoužito | Modrý stín dává barva světla oblohy. Cena rozptylu na M1 se neměřila. |
| 11.5 Niagara přes MCP | odchylka | Rovnou náhradní cesta z plánu, instancované čtverce řízené z C++: systém vyrobený přes MCP by neměl generátor v kódu (UR5). |
| 12 `USynthComponent` | platí | Zvuk počítá čistá třída `FSjezdDsp`, proto ho umí i testy a video (`ue video` má zvukovou stopu). Parametry jdou přes `SynthCommand`, ne přes atomické proměnné. |
| 10.4 mapy | odchylka | Obě tratě jsou v jedné mapě `Hory`, přepnutí disciplíny tak nenačítá. Nehraná trať je skrytá. Šedá verze zůstává v mapě `Seda`. |
| 10.3 bake, Kotlina | platí | Celkem 257 sítí za zhruba 2 minuty. |
| U5 Mesh Terrain | nezkoušeno | Volitelný pokus. Terén pod korytem dělá stejný generátor jako u sjezdovky a převis Kruhu řeší most. |
| 13.2 iOS | sestaveno | Automatický podpis přes `CodeSigningTeam` v `Config/UserEngine.ini` mimo git. `.app` má 315 MB, minimum iOS 17. Pro TestFlight `sjezdue ue testflight`: balíček se znovu podepíše profilem pro obchod (`.ipa` 122 MB) a odešle přes `altool`; sestavit na strojích GitHubu nejde, engine tam není. Na zařízení zatím nespuštěno. |
| 13.2 Android | sestaveno | APK má 139 MB, na zařízení zatím nespuštěno. NDK r28c (engine dovoluje r27c až r29), minimum Android 8, cíl SDK 35, jen arm64 a Vulkan. S `DisableEnginePluginsByDefault` je nutné zapnout plugin `AndroidPermission`, jinak spadne překlad Javy. Data se do APK dostanou jen s přepínačem `-package` a jen z výchozí složky `Saved/StagedBuilds`. |
| 13.3 osy gravitace | čeká na zařízení | Engine 5.9 vrací vektor v osách X dopředu, Y doprava, Z nahoru a otáčí ho podle displeje sám. Podle zdrojáků mu na šířku nesedí znaménka; hodnoty v `Config/DefaultSjezdGyro.ini` jsou odvozené, ne změřené. Na iOS se na výšku znaménka neobrací, proto má vlastní řádek `SignsPortrait`. |
| 13 hra na výšku | odchylka | Plán počítal jen se šířkou; Olin 27. 12. chce i výšku. Kamera jako na webu: úhel záběru svisle a pohled o 12° níž. Během jízdy se obraz neotáčí. Na zařízení zatím nespuštěno. |
| 13.3 `SSjezdGyroTest` | odchylka | Není samostatný widget, je to režim HUD (tlačítko Gyro). Hodnoty píše i do logu zařízení. |
