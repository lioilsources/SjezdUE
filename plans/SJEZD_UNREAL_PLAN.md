# SJEZD_UNREAL_PLAN.md

**Sjezd v Unreal Engine (pracovní název SjezdUE)** — test enginu na hře Sjezd: stejné jádro a stejné tratě, obraz a zvuk v Unreal Engine 5.9.
Handoff pro Opus (Claude Code). Verze 1, 2026-12-25. Autor zadání: Ol1n.

Samostatný plán pro samostatné repo a samostatnou session. `SJEZD_PLAN.md` se nemění; tady slouží jen jako herní specifikace ke čtení.

Vstupy (ulož do `Spec/`, kap. 7):

- `SJEZD_PLAN.md` — herní specifikace: fyzika, tratě, ovládání, kamera, zvuk, obraz.
- `sjezd_refsim.py` — referenční simulace fyziky (Python 3, bez závislostí).
- `sjezd_golden.json` — zlaté hodnoty (18 běhů).

Vývojový stroj: MacBook Pro M1 Pro, 32 GB RAM. Engine: Unreal Engine 5.9 (vyšel 2026-12-10).

---

## 0. Jak s plánem pracovat

1. Tento plán říká, **jak** Sjezd postavit v Unrealu. **Co** se staví (fyzika, tratě, ovládání, kamera), říká `Spec/SJEZD_PLAN.md`. Které jeho kapitoly platí, určuje kap. 3. Fyziku ani parametry nikdy neměň. Kde se specifikace a refsim rozcházejí, platí refsim.
2. Odkaz „Spec kap. N" znamená kapitolu v `Spec/SJEZD_PLAN.md`. Odkaz „kap. N" znamená tento plán.
3. Místa označená **OVĚŘ** jsem při psaní nemohl vyzkoušet. Plán vznikl bez přístupu k enginu, z dokumentace Epicu k verzím 5.8 a 5.9. Ověř je na stroji dřív, než na nich stavíš, a výsledek zapiš do `docs/verdikt/overeni.md` (platí / neplatí / jak to je doopravdy).
4. **Časová pojistka.** Každá experimentální nebo neověřená cesta má dva pokusy nebo 60 minut. Pak použij náhradní cestu z plánu a zapiš to do `docs/verdikt/overeni.md`. Žádné bloudění.
5. Čekáš jen na třech místech: příprava stroje (kap. 5.1), **STOP po U4**, **STOP po U6**. Jinde pokračuj. Krátké „čeká na Ol1na" uvnitř milníku neblokuje ostatní položky.
6. Otevřené otázky jsou v kap. 17. U každé je výchozí volba. Použij ji a pokračuj.
7. Všechno měř (kap. 14). Tahle větev je test. Jejím výstupem je hratelný řez a verdikt s čísly, ne hotová hra.

## 1. Cíl a rozsah

Větev odpovídá na pět otázek:

| # | Otázka | Kde se rozhodne |
|---|---|---|
| A | Jde jádro přenést do C++ a sedí na zlaté běhy? | U1, U2 |
| B | Jde s Unrealem pracovat z textu a přes agenta, bez klikání v editoru? | U0, průběžně |
| C | Co engine umí navíc proti webu na stejné trati (světlo, sníh, led, rychlost)? | U4, U5 |
| D | Jak dopadne stejný projekt na telefonu s gyrem? | U6 |
| E | Kolik to stojí: čas sestavení, velikost balíčku, snímky za sekundu? | U7 |

**Je v rozsahu** (svislý řez hrou):

- Obě tratě ze Spec kap. 5 a 7: sjezdovka **Černá stěna** (1 292 m měřených, převýšení 359 m) a ledové koryto **Kotlina** (1 028 m měřených, převýšení 110 m, 9 oblouků).
- Všechny čtyři disciplíny: `sjezd`, `bob`, `skeleton`, `sane`. Režimy Asistovaný a Manuální (jsou součást jádra).
- Jízda od odpočtu po cíl nebo pád, okamžitý restart, start vždy jako „start bota" (Spec kap. 9.2, poslední odstavec).
- Kamera z první osoby, zvuk, obraz ve třech stupních kvality (kap. 11.1).
- Ovládání těžištěm: klávesnice a gamepad na Macu, gyro a dotyk na telefonu.
- Duch „Trenér" (referenční jezdec).
- Build pro macOS, iOS a Android na zařízení v ruce.

**Není v rozsahu** (kap. 19): startovní sekvence s ťukáním, menu, nastavení, výsledkové obrazovky nad rámec jedné karty, záznam a přehrání, žebříček, backend, vydání do storů, Windows build, web build, reálný terén.

## 2. Souběh s webovou větví

Webová větev (repo `Sjezd`, plán `SJEZD_PLAN.md`) a tahle větev běží souběžně a každá může být v jiné fázi. Pravidla:

1. **Web vede, Unreal následuje.** Hratelnost se ladí na webu (STOP po M0 a M1). Fyzika a parametry se mění jen tam, a to nejdřív v refsim (Spec R15). Tahle větev specifikaci jen čte.
2. **Jediná vazba jsou tři vstupní soubory.** Žádný milník U0–U7 nepotřebuje kód webové větve ani to, aby byla v určité fázi.
3. **Zámek specifikace.** `Spec/SPEC_LOCK.json` říká, ze které revize repa `Sjezd` soubory pocházejí (kap. 7). Do `Spec/` se nikdy nepíše ručně.
4. **Převzetí nové specifikace** (web po dogfoodingu změní parametry nebo trať): `sjezdue spec sync` → `spec gen` → `sim golden` → `ue test` → `ue bake` → `ue shots`. Je to jedna položka postupu „Převzetí specifikace `<spec_id>`". Změna čísel je mechanická. Změna algoritmu znamená ruční port dotčené funkce z refsim.
5. **Unreal nesmí předbíhat web v hratelnosti.** Startovní sekvence, menu, duch ze záznamu a žebříček se portují až poté, co je Ol1n odjezdil na webu (web M3, M6, M7). Jsou to samostatné přírůstky (kap. 19).
6. **Unreal smí předbíhat** ve všem, co je jen jeho: obraz, zvuk, platformy, build.
7. **Zpětný tok.** Chybu v refsim nebo ve specifikaci nalezenou při portu nahlas jako issue nebo PR do repa `Sjezd`. Tady mezitím drž zámek. Žádná místní oprava.
8. **Dvě repa, dvě session.** Tahle session do repa `Sjezd` nesahá jinak než přes PR.

## 3. Co platí ze SJEZD_PLAN.md

| Spec | Platí tady? |
|---|---|
| R1 (web stack) | Ne. Nahrazuje UR1. |
| R2 (jedno deterministické jádro, krok 1/240 s) | Ano, v C++ (kap. 8). |
| R3 (geometrie z receptu, žádný Blender) | Ano (kap. 10). |
| R4, R5, R6, R8, R9, R10 | Ano, beze změny. |
| R7 (zvuk přes WebAudio) | Ne. Stejné vrstvy, jiná technika (kap. 12). |
| R11 (backend) | Ne. Žádný backend. |
| R12 (žádné shell skripty) | Ano. Nástroje v Go (UR9). |
| R13 (texty mimo kód, cs + en) | Ano (kap. 9.6). |
| R14 (Trenér) | Ano: duch a regresní test. |
| R15 (parametry mění jen Ol1n přes refsim) | Ano, přísně: tady se nemění nikdy. |
| Kap. 3 (repo webu) | Ne. Nahrazuje kap. 6. |
| Kap. 4–8 (jádro, tratě, fyzika) | Ano, celé. Výjimka: převod do Babylonu (Spec kap. 4.3) tady nahrazuje kap. 9.1. |
| Kap. 9 (jízda) | 9.1 zúženě (kap. 9.5), z 9.2 jen start bota, 9.3 a 9.4 celé. |
| Kap. 10 (těžiště) | Ano. 10.1 platí vzorci, zdroj dat je jiný (kap. 13.3). |
| Kap. 11 (kamera) | Ano. Pozor na FOV (kap. 9.3). |
| Kap. 12 (zvuk) | Ano, tabulka vrstev. Vzorky diváků ne. |
| Kap. 13 (obraz) | 13.1–13.3 jsou základ, kap. 11 přidává. 13.4 nahrazuje kap. 11.1. |
| Kap. 14 (HUD, menu) | Jen HUD při jízdě a jedna výsledková karta. |
| Kap. 15 (záznam, duch, žebříček) | Ne. Zůstává jen kvantizace vstupu na int8 před jádrem. |
| Kap. 16 (zlaté běhy, tolerance, jezdci) | Ano, celé. |
| Kap. 17, 18, 20, 21 | Ne. Nahrazují kap. 15–17 a 19. |
| Kap. 19 (assety, reference) | Ano. Co už je v repu `Sjezd`, vezmi odtud. |

## 4. Rozhodnutí

| # | Rozhodnutí |
|---|---|
| UR1 | Unreal Engine 5.9, instalovaný build z Epic Games Launcheru, poslední hotfix v den startu. Projekt v C++. Na 5.8.4 se přejde jen kvůli zapsanému blokeru. |
| UR2 | Jádro je čisté C++ bez jediného hlavičkového souboru Unrealu, čísla `double`. Tytéž zdrojáky se překládají dvakrát: jako modul enginu a jako samostatný program `simcli`. |
| UR3 | Zlaté běhy se ověřují bez enginu (`simcli`) i v enginu (automation test). Tolerance ze Spec kap. 16.1. |
| UR4 | Žádný Chaos, žádné kolize, žádný CharacterMovement. Pohyb počítá jen jádro. Pawn je kamera. |
| UR5 | **Kód je zdroj pravdy.** Každý binární asset v `Content/` vzniká příkazem z kódu a jde znovu vygenerovat. Ruční práce v editoru se nedělá. |
| UR6 | Unreal MCP jsou oči a ruce agenta: prohlížení scény, snímky, profilování, zkoušení hodnot naživo. Co se osvědčí, zapíše se zpět do kódu. MCP není místo, kde assety trvale vznikají. |
| UR7 | Nepočítej s Nanite, Virtual Shadow Maps, hardwarovým ray tracingem ani MegaLights. Podle Epicu vyžadují Apple Silicon M2 a novější. Lumen se softwarovým ray tracingem a TSR na M1 běží. |
| UR8 | Tři stupně kvality: `Wow`, `Plynula`, `Mobil` (kap. 11.1). Hraje se v `Plynula`, ukazuje se `Wow`. |
| UR9 | Žádné shell skripty. Všechno spouští jeden nástroj v Go, `Tools/sjezdue` (kap. 6.2). Skripty Epicu (`RunUAT.sh`, `Build.sh`) nástroj jen volá. |
| UR10 | Python jen na dvou místech: `Spec/ref/sjezd_refsim.py` (cizí, jen ke čtení) a `Tools/spec/dump_spec.py` (výpis dat z refsim). Python v editoru jen jako náhradní cesta. |
| UR11 | Rozhraní (HUD, karta výsledku) ve Slate v C++. Žádné UMG assety. |
| UR12 | Vstup se čte dotazem na stav kláves a os z PlayerControlleru. Žádné assety Input Action. |
| UR13 | Zvuk generuje kód (`USynthComponent`). Žádné zvukové assety, žádná hudba. |
| UR14 | Správa verzí Git + Git LFS. Plugin Lore z 5.9 nepoužívej. |
| UR15 | MCP server zůstává jen na `127.0.0.1`. Neměň `DefaultBindAddress`, nepřidávej povolené originy. Server nemá přihlašování. |
| UR16 | Jen vlastní nebo CC0 assety (Spec kap. 19). Nic z Fabu, žádné Megascans. |
| UR17 | Žádné sledování hráče, žádná analytika. V nastavení MCP vypni `ModelContextProtocol.EnableAnalytics` **OVĚŘ**. |
| UR18 | Co má udělat člověk, je v plánu vyjmenované (kap. 5.1, 13.1). Nic dalšího po Ol1novi nechtěj; když to nejde jinak, zapiš ruční zásah do metrik (kap. 14). |

## 5. Stroj a prostředí

### 5.1 Příprava (Ol1n, jednou, před U0)

1. macOS aspoň Sonoma 14.5 (minimum Epicu pro editor), lépe aktuální Sequoia.
2. Xcode 26.1.1 (doporučený Epicem; minimum 26.0; **verze 26.4 podle Epicu s enginem nefunguje**). Jednou spustit, přijmout licenci, v Settings > Accounts přihlásit Apple ID s vývojářským členstvím.
3. Epic Games Launcher → Unreal Engine 5.9. V Options zaškrtnout cílové platformy iOS a Android. Starter Content ne.
4. Git LFS, Go, Claude Code.
5. Volné místo na disku aspoň 150 GB (můj odhad pro engine, platformy a mezipaměť shaderů).
6. Editor jednou ručně spustit a zavřít (první kompilace shaderů, dialogy macOS).

Všechno ostatní dělá Opus. Projekt vzniká z textových souborů, průvodce v editoru není potřeba.

### 5.2 Co M1 Pro umí

Podle požadavků Epicu pro macOS (stránka dokumentace pro 5.9):

| Funkce | M1 Pro |
|---|---|
| Lumen GI a odrazy, softwarový ray tracing | ano |
| Temporal Super Resolution (TSR) | ano, něco stojí |
| Nanite, Virtual Shadow Maps | ne (M2+, beta) |
| Lumen s hardwarovým ray tracingem, MegaLights | ne (M2+, experimentální) |
| Paměť | 32 GB je doporučená hodnota Epicu, minimum je 16 GB |

Důsledky: sítě tratí jsou obyčejné Static Meshe (řádově stovky tisíc trojúhelníků na trať, Nanite není potřeba), stíny kaskádové, v `DefaultEngine.ini` `r.Shadow.Virtual.Enable=0` **OVĚŘ**.

### 5.3 Unreal MCP

Fakta z dokumentace Epicu (psaná pro 5.8, v 5.9 rozšířeno) **OVĚŘ v 5.9**:

- Plugin **Unreal MCP** je zapnutý ve výchozím stavu. Sady nástrojů zapíná plugin **All Toolsets** (v 5.9 mají být zapnuté rovnou). Vnitřní názvy pluginů pro `.uproject` najdi v `Engine/Plugins/**/*.uplugin` podle `FriendlyName`.
- Server startuje s editorem na `http://127.0.0.1:8000/mcp`. Nastavení: Editor Preferences > Agentic Workflows > Model Context Protocol.
- Příkazy konzole: `ModelContextProtocol.StartServer [port]`, `.StopServer`, `.RefreshTools`, `.GenerateClientConfig ClaudeCode`.
- `.mcp.json` v kořeni projektu:

```json
{ "mcpServers": { "unreal-mcp": { "type": "http", "url": "http://127.0.0.1:8000/mcp" } } }
```

- Commandlety server samy nespouštějí; přepínač `-ModelContextProtocolStartServer`, port `-ModelContextProtocolPort=N`.
- Volání nástrojů běží po jednom na herním vlákně. Neposílej je souběžně.
- Claude Code ukončí volání delší než zhruba 120 s. Dlouhé operace (bake, cook, balení) proto nikdy přes MCP, vždy přes `sjezdue`.
- Vlastní sada nástrojů v C++: třída odvozená od `UToolsetDefinition`, `UCLASS(BlueprintType, Hidden)`, funkce s `UFUNCTION(meta = (AICallable, AIAccessMode = "Read"))`, registrace při startu modulu přes `UToolsetRegistry::RegisterToolsetClass()`. Nový nástroj v C++ vyžaduje restart editoru, Live Coding nové `UFUNCTION` nenačte.
- Vestavěné oblasti nástrojů: aktéři, materiály, Blueprinty, Niagara, MetaSounds, PCG, Sequencer, import assetů, automation testy, profilování, Scene Capture, konzole.
- Funkce je experimentální. Rozhraní se může změnit.

Jak se připojit: session Claude Code načítá MCP servery při startu. Server běží až s editorem, takže po prvním spuštění editoru (U0, krok 6) požádej Ol1na o `/mcp` reconnect. To je jediný ruční krok. Náhradní cesta bez něj: `sjezdue mcp call` (kap. 6.2), jednoduchý klient MCP přes Streamable HTTP v Go.

V 5.9 umí panel Unreal Assistant spustit Claude Code přímo v editoru (experimentální, bez konfiguračního souboru). Tady se nepoužívá (UQ3).

### 5.4 Příkazová řádka enginu

Kořen enginu na Macu bývá `/Users/Shared/Epic Games/UE_5.9` **OVĚŘ**. Cestu drž v `Tools/sjezdue/local.yaml` (není v gitu) nebo v proměnné `SJEZDUE_ENGINE`. Tvary příkazů, které `sjezdue` volá **OVĚŘ přepínače v 5.9**:

| Účel | Příkaz |
|---|---|
| Překlad editoru | `Engine/Build/BatchFiles/Mac/Build.sh SjezdUEEditor Mac Development -project=<abs>/SjezdUE.uproject` |
| Testy bez okna | `Engine/Binaries/Mac/UnrealEditor-Cmd <uproject> -ExecCmds="Automation RunTests Sjezd; Quit" -unattended -nopause -nosplash -nullrhi -stdout -FullStdOutLogOutput -ReportExportPath=<dir>` |
| Commandlet | `UnrealEditor-Cmd <uproject> -run=SjezdBake -unattended -nopause -stdout` |
| Hra bez editoru | `UnrealEditor <uproject> /Game/Maps/CernaStena -game -windowed -ResX=1920 -ResY=1200` |
| Balíček | `Engine/Build/BatchFiles/RunUAT.sh BuildCookRun -project=<uproject> -platform=Mac -clientconfig=Development -build -cook -stage -pak -archive -archivedirectory=<dir> -nop4 -utf8output` |

## 6. Repozitář a architektura

Repo `SjezdUE` (pracovní název, UQ1).

```
CLAUDE.md                     pravidla pro agenty (kap. 6.1)
PROGRESS.md                   generovaný přehled postupu
plans/SJEZD_UNREAL_PLAN.md    tento soubor
plans/progress.yaml           položky postupu (kap. 16)
Spec/                         sdílená specifikace, jen ke čtení (kap. 7)
SjezdUE.uproject
.mcp.json  .gitignore  .gitattributes (LFS: *.uasset, *.umap, *.png, *.wav)
Config/                       DefaultEngine.ini, DefaultGame.ini, DefaultInput.ini,
                              SjezdTiers.ini (kap. 11.1), SjezdGyro.ini (kap. 13.3)
Source/
  SjezdUE.Target.cs  SjezdUEEditor.Target.cs
  SjezdSim/                   ČISTÉ C++, žádný #include z enginu (kap. 8)
    SjezdSim.Build.cs
    Public/SjezdSim/          Const.h Math.h Types.h Recipe.h TrackFrame.h Piste.h Trough.h
                              Ski.h Sled.h Run.h Bot.h Spec.gen.h
    Private/                  *.cpp, SjezdSimModule.cpp (jediný soubor s makrem enginu)
  SjezdGame/                  běhový modul
    Private/Core/             SjezdUnits (převod souřadnic), SjezdSession (smyčka), SjezdSettings
    Private/Play/             SjezdGameMode, SjezdPawn (kamera), SjezdPlayerController (vstup), SjezdGhost
    Private/Gen/              PisteMesh, TroughMesh, Scenery (čisté generátory dat sítí)
    Private/World/            SjezdTrackActor (šedá verze za běhu), SjezdSpray (částice)
    Private/Audio/            SjezdSynth
    Private/Ui/               SSjezdHud, SSjezdResult, SSjezdGyroTest, SjezdTexts
    Private/Tests/            automation testy
  SjezdEditor/                jen editor
    Private/Bake/             commandlet SjezdBake (sítě → Static Mesh)
    Private/Levels/           commandlet SjezdLevels (mapy od nuly)
    Private/Materials/        materiály jako kód
    Private/Mcp/              SjezdToolset (vlastní nástroje pro MCP)
Shaders/                      úryvky HLSL pro Custom uzly materiálů (text)
Content/
  Generated/                  výstup bake + STAMP.json
  Maps/                       výstup SjezdLevels
  ASSETS.yaml                 každý binární soubor: cesta, čím vznikl, licence
Tools/
  sjezdue/                    Go: jediný vstupní bod (kap. 6.2)
  simcli/main.cpp             samostatný program nad SjezdSim
  spec/dump_spec.py           výpis dat z refsim do JSON
docs/
  shots/ue/                   snímky (kap. 11.6)
  verdikt/                    metrics.yaml, overeni.md, UNREAL_VERDIKT.md
```

### 6.1 CLAUDE.md (obsah)

- `Source/SjezdSim` nesmí vložit žádnou hlavičku enginu. Žádný náhodný generátor, žádný čas, žádné globální proměnné, žádná alokace ve `step`.
- Pořadí operací ve `step` drž podle refsim řádek po řádku. Přeskládání výrazů mění zaokrouhlení.
- Do `Spec/` se nepíše. Fyzika a parametry se tady nemění. Nesrovnalost = issue do repa `Sjezd`.
- Před commitem `sjezdue test`. Zlaté testy nesmí selhat.
- Žádné shell skripty. Nový úkon = nový podpříkaz `sjezdue`.
- Žádný ručně vyrobený asset. Nový binární soubor v `Content/` musí mít generátor a řádek v `Content/ASSETS.yaml`.
- MCP: jedno volání naráz, nic delšího než 60 s, výsledek pokusu vždy zapsat zpět do kódu.
- Experimentální cesta má dva pokusy nebo 60 minut (kap. 0, bod 4).
- Žádné texty rozhraní v kódu (kap. 9.6).
- Podpisové údaje (tým Apple, klíče Androidu) nikdy do gitu.

### 6.2 Nástroj `sjezdue`

`go run ./Tools/sjezdue <příkaz>`:

| Příkaz | Co dělá |
|---|---|
| `doctor` | Zkontroluje macOS, Xcode, cestu k enginu, git-lfs, clang, python3, místo na disku. Zapíše `docs/verdikt/env.yaml`. |
| `spec sync --from <cesta k Sjezd> [--rev <sha>]` | Zkopíruje tři vstupní soubory do `Spec/`, zapíše zámek. |
| `spec check` | Porovná zámek s aktuální hlavou repa `Sjezd`. Jen hlásí. |
| `spec gen` | `dump_spec.py` → `Spec/sjezd_spec.json` → `Spec.gen.h`. |
| `sim build` / `sim run` / `sim golden` | Přeloží `simcli`, spustí scénář (JSON), porovná 18 běhů se zlatými. |
| `ue build` / `ue test` | Překlad editoru, automation testy bez okna. |
| `ue editor` / `ue run <mapa>` | Spustí editor (s MCP), spustí hru bez editoru. |
| `ue bake` / `ue levels` | Commandlety z kap. 10. |
| `ue shots` | Vyfotí 8 míst na každé trati ve zvoleném stupni (kap. 11.6). |
| `ue package --platform mac|ios|android` | Cook a balíček přes UAT. |
| `mcp call <nástroj> <json>` | Náhradní klient MCP (kap. 5.3). Volitelné. |
| `metrics add <klíč> <hodnota>` | Zápis do `docs/verdikt/metrics.yaml` (kap. 14). Časy měří `sjezdue` sám u každého příkazu. |
| `progress` | Vygeneruje `PROGRESS.md` z `plans/progress.yaml`. |

## 7. Sdílená specifikace

```
Spec/SJEZD_PLAN.md          kopie
Spec/ref/sjezd_refsim.py    kopie
Spec/ref/sjezd_golden.json  kopie
Spec/SPEC_LOCK.json         { source_repo, source_rev, synced_at, spec_id, sha256: {...} }
Spec/sjezd_spec.json        generováno z refsim
```

- `spec_id` = prvních 8 znaků SHA-256 ze spojení refsim a golden. Vypisuje se v ladicím HUD a v každém snímku a měření.
- Když repo `Sjezd` ještě není po ruce, ulož tři soubory do `Spec/` ručně a do zámku napiš `source_rev: "ruční"`. V repu `Sjezd` jsou v `plans/SJEZD_PLAN.md` a `plans/ref/`.
- `Tools/spec/dump_spec.py` načte refsim jako modul a vypíše data do JSON: konstanty (`G`, `RHO`, `DT`, `DS`), recept a výchozí vlastnosti obou tratí, brány, body časomíry a cíle, parametry lyžaře a tří strojů. Jména proměnných si přečti v refsim (například `SKI_RECIPE`, `SKI_DEFAULTS`, `SKI_GATES`, `ICE_RECIPE`, `ICE_DEFAULTS`, `SKI`, `SLEDS`). Skript refsim nemění a nic nepočítá.
- `spec gen` z JSON vyrobí `Source/SjezdSim/Public/SjezdSim/Spec.gen.h` (tabulky `constexpr`). Soubor je v gitu. Test ověřuje, že nové vygenerování dá tentýž soubor.
- Co v refsim není v datech, ale v kódu (konstanty jezdců, profil koryta, meze pádů), přepiš ručně a kryj zlatým testem.
- `python3 Spec/ref/sjezd_refsim.py --json` musí dát přesně obsah `sjezd_golden.json`. `spec sync` to kontroluje.

## 8. Jádro v C++ (`SjezdSim`)

Obsah je port refsim podle Spec kap. 4–9 a 16. Tady jen to, co je pro C++ jiné.

- Jmenný prostor `sjezd`. Názvy funkcí a proměnných stejné jako v refsim (`kappa`, `theta`, `dtheta`, `bank`, `prop`, `yc`, `sample`, `step`), aby se oba soubory daly číst vedle sebe. Styl Unrealu se v tomhle modulu nedodržuje.
- Jen standardní knihovna: `<cmath>`, `<cstdint>`, `<array>`, `<vector>`. Bez výjimek, bez RTTI, bez `iostream`.
- Všechna čísla `double`. Žádný `float`, žádné rychlé matematické optimalizace.
- Na začátku každého `.cpp`: `#pragma STDC FP_CONTRACT OFF`. V `SjezdSim.Build.cs`: `FPSemantics = FPSemanticsMode.Precise;` (existuje od UE 5.4; podle Epicu k tomu modul potřebuje vlastní `PrivatePCHHeaderFile`) **OVĚŘ**. `simcli` se překládá s `-std=c++20 -O2 -ffp-contract=off`.
- `SjezdSimModule.cpp` obsahuje jen `IMPLEMENT_MODULE(FDefaultModuleImpl, SjezdSim)` a do `simcli` se nepřekládá.
- Pozor na dvě veličiny `psi`: kurz osy v TrackFrame je kladný **vlevo**, kurz lyžaře vůči ose (Spec kap. 6) je kladný **vpravo**. Pojmenuj je stejně jako refsim a nespojuj je.
- Stav se mění jen ve `step(state, input)`. Jeden krok = `DT = 1/240 s`.
- Start bota (Spec kap. 9.2): sjezd 3,2 odpichu připočtené v `t = 0`; koryto kvalita 0,85 a naskočení v 60 % zóny.
- Stabilizace na skeletonu a saních (Spec kap. 8.2) v refsim není. Implementuj ji podle specifikace, zlaté běhy ji nepoužívají.

`simcli` (`Tools/simcli/main.cpp`, překládá `sjezdue sim build` přímo přes `clang++`, bez CMake): `simcli --json` vypíše všech 18 běhů ve stejném tvaru jako `sjezd_refsim.py --json`. Klíče jednoho běhu: `finished`, `crash`, `time`, `splits`, `vmax`, `v_fin`, `gmax`, `missed`, `hits`, `lip_hits`, `beta_max`, `v_clock`, `jumps` (jen ty, které běh má).

**Tolerance proti zlatým hodnotám** (Spec kap. 16.1): čas ±0,02 s, mezičasy ±0,02 s, rychlost ±0,3 km/h, G ±0,03, délka skoku ±0,5 m, místo pádu ±5 m, stejný výsledek dojel / nedojel a stejný druh pádu. Časy se porovnávají zaokrouhlené na celé kroky.

Kontrolní čísla: `sjezd` 41,121 s a 138,0 km/h; `bob` 47,354 s; `skeleton` 48,213 s; `sane` 47,221 s. V Manuálním režimu bez řízení nedojede nikdo, v Asistovaném všichni.

**Přesnost mezi platformami.** Shoda na bit s Pythonem ani s webem se nečeká: matematické funkce (`sin`, `pow`, `atan2`) se mezi knihovnami liší v posledním bitu. Rozhodují tolerance. Shoda na bit se čeká mezi `simcli` a modulem v enginu na stejném stroji; když není, zapiš rozdíl do `overeni.md` a pokračuj podle tolerancí. Důsledek pro budoucnost je v kap. 19 (záznamy mezi větvemi).

## 9. Unreal: souřadnice, smyčka, kamera, vstup

### 9.1 Převod souřadnic

Jádro (Spec kap. 4.3): `x` vpřed, `zLeft` vlevo, `y` nahoru, metry. Unreal: X vpřed, Y vpravo, Z nahoru, centimetry.

- Bod: `P_ue = 100 · (x, −zLeft, y)`.
- Vektory v bodě osy (`psi` osy, kladné vlevo): dopředu `f = (cos psi·cos θ, −sin psi·cos θ, −sin θ)`, vpravo `r = (sin psi, cos psi, 0)`, nahoru v řezu `n = normalize(f × r)` (`FVector::CrossProduct(f, r)`); musí platit `n.Z > 0`.
- Bod povrchu sjezdovky: `osa(s) + u·r + (0, 0, −u·tan(cf))`, vše v metrech, pak ×100.
- Bod profilu koryta: `osa(s) + out·d·r + h·n` (Spec kap. 7.1 a 7.2), stejná funkce profilu pro obraz i fyziku.
- Otočení kamery: `FRotationMatrix::MakeFromXZ(směr pohledu, nahoru s náklonem)`.

Kontrola (test i pohledem): v Karuselu (levý oblouk) souřadnice Y osy klesá a trať se na obrazovce stáčí doleva; brána 4 v Kotli (`u = +10`) stojí vpravo.

Převod žije jen v `SjezdUnits`. Nikde jinde se metry a centimetry nemíchají.

### 9.2 Smyčka

`SjezdSession` v každém snímku: akumulátor času, nejvýš 8 kroků jádra na snímek, obraz interpoluje mezi posledními dvěma stavy (Spec kap. 4.1). Vstup se před jádrem kvantizuje na int8 (`cx·127`, `cy·127`), jádro dál počítá s `double`.

### 9.3 Kamera

Podle Spec kap. 11: výška oka, náklon obzoru, FOV podle rychlosti, směr pohledu, otřes, klidná kamera, posun podle `cx`.

**FOV.** Hodnoty `fov0` ve specifikaci jsou zadané pro web. Babylon bere FOV ve výchozím stavu svisle, Unreal vodorovně. Zjisti z repa `Sjezd` (`src/camera/`), jak je web používá, a v Unrealu nastav tak, aby svislý zorný úhel vyšel stejně: `hfov = 2·atan(tan(vfov/2)·poměr stran)`. Když web ještě kameru nemá, ber hodnoty jako svislé. Zapiš, co platí. **OVĚŘ**

Rozmazání pohybem jen ve stupních `Wow` a `Plynula`, v klidné kameře vypnuté.

### 9.4 Vstup na Macu

Spec kap. 10.2 pro klávesnici (náběh `cx` 4 s⁻¹, návrat 6 s⁻¹). Navíc:

| Vstup | Funkce |
|---|---|
| Gamepad, levá páčka | `(cx, cy)` |
| Gamepad, spodní tlačítko | `akce` |
| `1`–`4` | disciplína: sjezd, bob, skeleton, saně |
| `M` | Asistovaný / Manuální |
| `T` | stupeň kvality `Wow` / `Plynula` |
| `G` | duch Trenér zap / vyp |
| `F1` | ladicí HUD |
| `R`, `Esc`, `C` | restart, pauza, klidná kamera |

Aktivní je zdroj, který se naposledy pohnul.

### 9.5 Jízda

Stavy: `READY` → `COUNTDOWN` (3 pípnutí a start) → `RUN` (start bota) → `FINISH` → `OUTRUN` (brzdění 6 m/s²). Vedlejší konce `CRASH`, `DNF`. Restart kdykoli, do `READY` pod 0,5 s (trať se znovu nenačítá ani negeneruje). Čas v krocích jádra, cíl dopočtený lineárně uvnitř posledního kroku. Pád podle Spec kap. 9.4.

Duch Trenér: při načtení trati se jednou spočítá běh referenčního jezdce a uloží stopa po 1/30 s. Průsvitná silueta.

### 9.6 HUD a texty

- HUD při jízdě (Slate): čas, rychlost, mezičas proti Trenérovi, G v korytě, počítadlo bran ve sjezdu, tečka těžiště (Spec kap. 10.3), pruh postupu.
- Karta výsledku: čas, mezičasy, nejvyšší rychlost, největší G, délky skoků, tlačítko Znovu.
- Ladicí HUD (`F1`): snímky za sekundu, čas snímku, počet kroků jádra ve snímku, `spec_id`, stupeň kvality, příznak smyku, stav jádra.
- Texty v `Content/Texts/cs.json` a `en.json` (obyčejný JSON, načítá `SjezdTexts`). Jazyk podle systému, výchozí čeština.

## 10. Geometrie a scéna jako kód

### 10.1 Generátory

`SjezdGame/Private/Gen/` obsahuje čisté funkce: TrackFrame a parametry dovnitř, data sítě ven (pozice, normály, UV, barvy vrcholů, indexy). Tytéž funkce slouží šedé verzi za běhu i bake.

- Sjezdovka podle Spec kap. 13.1. Hustota pro Mac: řezy po 1 m, napříč 65 vrcholů. Pro `Mobil`: po 2 m a 33 vrcholů jako na webu.
- Koryto podle Spec kap. 13.2: řezy po 1 m, 28 bodů z funkce profilu s `u_w = 0,70`. Skořepina, podpěry, stříška, most pod Kruhem.
- Okolní terén navíc proti webu: pás do `±(W/2 + 300 m)` v hrubší síti, plynule navazuje na okraj ze Spec kap. 13.1.
- UV0 = `(u, s)` v metrech.
- Barva vrcholu: R = led (0 pro `grip = 1`, roste k 1 s klesajícím `grip`), G = zapečené zatmavení, B = 0 na upravené trati a 1 v hlubokém sněhu, A = 1 na hraně skoku.
- Sítě se dělí na díly po 48 m podél `s`. Lumen pracuje s menšími díly lépe než s jedním kilometrovým pásem.

### 10.2 Šedá verze za běhu

`SjezdTrackActor` postaví sítě při načtení mapy z `UDynamicMeshComponent` **OVĚŘ** (náhradně `UProceduralMeshComponent`). Žádné assety. Slouží milníku U3 a stupni `Mobil`, dokud není bake.

### 10.3 Bake

Commandlet `SjezdBake` (`sjezdue ue bake`): z generátorů vyrobí Static Meshe přes `FMeshDescription`, zapne jim distance fields a uloží do `/Game/Generated/<trať>/`. Zapíše `Content/Generated/STAMP.json` (`spec_id`, verze generátoru). Test hlídá, že razítko odpovídá zámku. Vygenerované assety jsou v gitu přes LFS (UQ6).

### 10.4 Mapy od nuly

Commandlet `SjezdLevels` (`sjezdue ue levels`) vytvoří mapy `/Game/Maps/Seda`, `/Game/Maps/CernaStena`, `/Game/Maps/Kotlina` vždy znovu od prázdné: díly trati, světla, obloha, mlha, post-process, instance stromů, tyčí, žeber, světel. Mapa se ručně neupravuje. Hodnoty světel a mlhy jsou v `Config/SjezdTiers.ini` a v kódu commandletu.

### 10.5 Materiály jako kód

Materiály staví `SjezdEditor/Private/Materials` přes `UMaterialEditingLibrary` a uzly `Custom` s úryvky HLSL ze složky `Shaders/` **OVĚŘ**. Náhradní cesta: skript v Pythonu editoru se stejnou knihovnou. Druhá náhradní cesta: nástroje MCP pro materiály, s přesným postupem zapsaným do `Content/ASSETS.yaml`.

### 10.6 Vlastní nástroje pro MCP

`SjezdToolset` (kap. 5.3) dává agentovi krátké cesty. Všechny do 60 s:

| Nástroj | Co vrací nebo dělá |
|---|---|
| `GetSpec` | `spec_id`, délky tratí, stupeň kvality |
| `TeleportCamera(track, s, u)` | postaví kameru jezdce na dané místo |
| `RunBot(discipline, mode)` | odsimuluje běh, vrátí JSON jako `simcli` |
| `CaptureShot(name)` | uloží snímek do `docs/shots/ue/` a vrátí cestu |
| `SetTier(name)` | přepne stupeň kvality |
| `FrameStats(seconds)` | průměr a 95. percentil času snímku |

## 11. Obraz

### 11.1 Stupně kvality

Přepíná příkaz konzole `sjezd.Tier`, hodnoty jsou v `Config/SjezdTiers.ini` jako seznam cvarů **OVĚŘ názvy v 5.9**.

| | `Wow` | `Plynula` | `Mobil` |
|---|---|---|---|
| Kde | Mac, snímky a videa | Mac, hraní | iOS, Android |
| Globální osvětlení | Lumen, softwarový RT | skylight + distance field AO | skylight, zatmavení z vrcholů |
| Odrazy | Lumen | screen space + reflection capture | reflection capture |
| Stíny | kaskády + distance field stíny | kaskády | žádné dynamické |
| Mlha | výšková + objemová | výšková | výšková |
| Mraky | objemové | statická obloha | statická obloha |
| Vyhlazování | TSR, 67 % | TSR, 75 % | podle mobilního rendereru |
| Rozlišení | 1920×1200 | 1920×1200 | nativní × 0,8 |
| Cíl na referenčním stroji | aspoň 30 fps | aspoň 60 fps, nikdy pod 50 | aspoň 55 fps průměr |

Cíle jsou odhad, ne změřená čísla. Když `Wow` na M1 Pro nedá 30 fps, sniž procento TSR po 5 bodech až na 50 %, pak vypni objemovou mlhu. Když `Plynula` nedá 60 fps, zapiš to jako nález pro verdikt, nesnižuj kvalitu pod úroveň webu.

### 11.2 Světlo a expozice

- Zimní slunce nízko: 16° nad obzorem, zhruba 40° vlevo od směru Startovního hangu. Stíny stromů a bran padají šikmo přes trať, sníh jiskří v protisvětle. Kotlina má stejné slunce; světlo a stín se střídají mezi žebry stříšek.
- Sky Atmosphere, výšková mlha s lehkým modrým nádechem, vzdálené hřebeny mizí ve vzdušné perspektivě.
- Expozice pevná. Automatická expozice v rychlosti pumpuje.
- Měřitelné cíle ze snímků (počítá `sjezdue ue shots`): sníh na slunci 85–95 % jasu, nejvýš 1 % přepálených pixelů, sníh ve stínu 25–40 % jasu a namodralý (B > R).

### 11.3 Sníh

Jeden materiál, kreslí z UV a barvy vrcholů (Spec kap. 13.1): manšestr (proužky po 4 cm podél `s`, do 25 m, dál plynule mizí), modré čáry u okrajů a na hranách skoků, ledové plotny tam, kde R > 0, hluboký sníh tam, kde B > 0. Jiskření jako jemný šum v odlesku závislý na úhlu pohledu. Lehký podpovrchový rozptyl do modra **OVĚŘ cena na M1**.

### 11.4 Led a koryto

Led hladký a lesklý (drsnost 0,08–0,2), lehce modrý, rýhy podél jízdy v normále. Odrazy žeber a světel v ledu jsou hlavní efekt Kotliny. Beton, žebra, průsvitné panely, emisní světla, cedule K1–K9 podle Spec kap. 13.2. Dutý tvar koryta může Lumen pokrýt špatně; zkontroluj pohled Lumen Scene a při dírách přidej reflection capture.

### 11.5 Scenérie a částice

- Stromy, tyče sítí, brány, žebra, světla: instance jednoduchých tvarů z kódu (Spec kap. 13.1, 13.2).
- Hřebeny v dálce navíc proti webu: nízkopolygonové sítě z kódu ve vzdálenosti 3–8 km místo panoramatické textury.
- Start, cíl, tribuna, bannery (Spec R9).
- Části těla jezdce z první osoby (Spec kap. 13.3).
- Sprška sněhu a ledová tříšť (Spec kap. 11): nejdřív Niagara vytvořená přes nástroje MCP **OVĚŘ**. Náhradní cesta: `SjezdSpray`, instancované čtverce řízené z C++.

### 11.6 Snímky

`sjezdue ue shots --tier <stupeň>` vyfotí okamžik, kdy Trenér míjí dané `s` (kamera, náklon i FOV odpovídají jízdě), do `docs/shots/ue/<stupeň>/<trať>_<s>.png`.

| Trať | `s` [m] |
|---|---|
| Černá stěna | 5, 100, 176, 300, 430, 590, 980, 1250 |
| Kotlina (bob) | 20, 95, 165, 290, 420, 670, 810, 960 |

Když už webová větev má vlastní seznam míst (`tools/shots.ts`), použij ten, aby šly snímky porovnat vedle sebe. Snímky si po každé změně obrazu prohlédni sám a porovnej s referenčními snímky (Spec kap. 19), jsou-li dodané.

## 12. Zvuk

`USjezdSynth` odvozený od `USynthComponent` **OVĚŘ rozhraní v 5.9**: generuje vzorky v kódu. Vrstvy, zdroje a řízení přesně podle tabulky ve Spec kap. 12 (vítr, skluz, hrany, nože po ledu, škrtnutí, odpočet, brána a cíl). Parametry posílá herní vlákno 60× za sekundu přes atomické proměnné. Filtry jako biquad sekce. Náhradní cesta: MetaSounds vytvořené přes MCP.

## 13. Telefon

### 13.1 Co dodá Ol1n

- Tým Apple (Team ID) a telefon připojený a důvěryhodný v Xcode.
- Android telefon s povoleným laděním přes USB.
- Referenční telefon pro měření (Spec Q7: spodní hranice iPhone 12 / Pixel 6a).

### 13.2 Build

- iOS (z dokumentace k 5.8, **OVĚŘ pro 5.9**): cílový systém iOS 17 a novější, iPhone 11 a novější. Podpis přes moderní Xcode workflow v `DefaultEngine.ini`, automatické podepisování, identifikátor balíčku z UQ5.
- Android (z dokumentace k 5.8, **OVĚŘ pro 5.9**): nástroje nainstaluje Turnkey (Platforms > SDK Management > Android > Install SDK, nebo z příkazové řádky), NDK r27c, SDK 35, zařízení s Androidem 8+ a 64bitovým ARM. Jen arm64, textury ASTC, Vulkan.
- **Android: v nastavení projektu zapni Allow IMU Sampling.** Bez toho vrací pohybové senzory nuly.
- Jen na šířku, obě orientace.
- Na telefonu běží šedá cesta sítí za běhu nebo zjednodušený bake, stupeň `Mobil`.

### 13.3 Gyro jako těžiště

Vzorce ze Spec kap. 10.1 platí od vektoru tíže dál. Zdroj je jiný: `APlayerController::GetInputMotionState`, z něj jen vektor `Gravity`. Hodnoty `Tilt` nepoužívej.

Cílová soustava obrazovky: x vpravo, y nahoru, z k hráči. Mapování os a znamének z Unrealu do této soustavy se liší mezi iOS a Androidem a nemám ho ověřené. Zjisti ho na zařízení třemi polohami a zapiš do `Config/SjezdGyro.ini` pro každou platformu zvlášť:

| Poloha telefonu | Očekávaný `g` v soustavě obrazovky |
|---|---|
| leží na stole displejem nahoru | (0, 0, −1) |
| na šířku, displej svisle k hráči | (0, −1, 0) |
| z předchozí polohy pravý okraj o 30° níž | (+0,5, −0,87, 0) |

Pak: `roll = asin(clamp(gx, −1, 1))`, `pitch = atan2(−gz, −gy)`, kalibrace `roll0`, `pitch0` při každém `READY`, mrtvé zóny 1,5° a 3°, plný rozsah 22° a 14°, dolní propust 50 ms. Zkontroluj obě orientace na šířku.

Obrazovka `SSjezdGyroTest` (tlačítko v ladicím HUD): syrový vektor, `g` po převodu, `roll`, `pitch`, tečka těžiště. Naklonění doprava musí poslat tečku doprava, horní okraj od sebe nahoru.

Dotyk podle Spec kap. 10.2: levý palec plovoucí páčka, pravý palec `akce`. Když senzory vracejí nuly, přepni na dotyk a zapiš zařízení.

## 14. Měření a verdikt

`docs/verdikt/metrics.yaml` plní `sjezdue` průběžně. Na konci z něj vznikne `docs/verdikt/UNREAL_VERDIKT.md`.

| Oblast | Co se měří | Mez pro „obstál" |
|---|---|---|
| Jádro | zlaté běhy v `simcli` a v enginu | 18 z 18 v toleranci, dvakrát |
| Práce z textu | ruční zásahy Ol1na v editoru po kap. 5.1 | 0 (reconnect MCP se nepočítá) |
| Práce z textu | binární assety bez generátoru | 0 |
| MCP | volání úspěšná / neúspěšná podle oblasti; které náhradní cesty byly potřeba | jen zaznamenat |
| Prostředí | čas od `doctor` po první hratelnou šedou trať | jen zaznamenat |
| Iterace | změna v C++ → znovu ve hře | do 90 s (cíl) |
| Build | čistý překlad editoru; cook a balíček pro Mac, iOS, Android | jen zaznamenat |
| Velikost | `.app`, `.ipa`, `.apk` proti velikosti webového buildu | jen zaznamenat |
| Výkon | průměr a 95. percentil času snímku při jízdě Trenéra, každý stupeň a zařízení | cíle z kap. 11.1 |
| Dojem | Ol1novo hodnocení 1–5 po U4 a U6 | 4 a víc |

Verdikt má tři části: čísla, co šlo a nešlo z textu, doporučení (pokračovat přírůstky z kap. 19, nebo skončit). Rozhoduje Ol1n.

## 15. Milníky

Pořadí je závazné, s jednou výjimkou: U1 a U2 nepotřebují engine a můžou běžet, zatímco se engine instaluje a zatímco U0 čeká na Ol1na.

### U0 — Prostředí

1. `sjezdue doctor`. Repo, LFS, `CLAUDE.md`, kostra `sjezdue`.
2. Projekt z textu: `.uproject`, cíle, tři moduly, prázdná mapa `/Game/Maps/Seda` z commandletu.
3. `sjezdue ue build`, `sjezdue ue test` (jeden prázdný test) bez okna.
4. `sjezdue ue package --platform mac`, spustit balíček, zavřít.
5. `.mcp.json`, zapnuté pluginy MCP, `sjezdue ue editor`.
6. Čeká na Ol1na: `/mcp` reconnect. Mezitím U1.
7. Zkouška MCP: vypsat nástroje, přidat krychli, vyfotit, snímek si přečíst, krychli smazat, spustit automation test přes MCP.
8. `SjezdToolset` s nástrojem `GetSpec`.

**Hotovo, když:** kroky 1–8 proběhly, časy jsou v metrikách a `overeni.md` má vyřešená všechna **OVĚŘ** z kap. 5.

### U1 — Jádro: sjezd

- `spec sync`, `spec gen`. `SjezdSim`: konstanty, matematika, recept, TrackFrame, sjezdovka, brány, fyzika lyžaře, skok, režimy, start bota, jezdec.
- `simcli`, `sjezdue sim golden`: 6 běhů `sjezd*` v toleranci. Test determinismu (tři běhy, stejný otisk stavu). TrackFrame proti tabulce ve Spec kap. 5 (tolerance 0,1 m).

**Hotovo, když:** 6 z 6, bez enginu.

### U2 — Jádro: koryto

- `bank`, profil koryta, fyzika v korytě, tři sady parametrů, jezdci, stěny a pády.
- 12 běhů `bob*`, `skeleton*`, `sane*` v toleranci. Spojitost profilu na hranicích. TrackFrame proti tabulce ve Spec kap. 7.
- Modul přeložený v enginu, test `Sjezd.Sim.Golden`: všech 18 běhů uvnitř enginu.

**Hotovo, když:** 18 z 18 v `simcli` i v enginu.

### U3 — Šedý Unreal

- Převod souřadnic, smyčka, generátory sítí, `SjezdTrackActor`, kamery čtyř disciplín bez otřesu, klávesnice a gamepad, jízda podle kap. 9.5, duch, HUD, ladicí HUD, texty.
- Šedý obraz jako web M0 a M1: pruhy po 10 m na sjezdovce a po 5 m v korytě, brány jako barevné kvádry, žebra jako čáry.
- Testy: orientace (kap. 9.1), shoda sítě s fyzikou (200 náhodných bodů `(s, u)`, odchylka do 2 cm; v korytě jezdec nevisí nad ledem ani v něm není zabořený), smyčka nikdy nepřekročí 8 kroků.
- `sjezdue ue shots --tier Plynula` na šedé mapě.

**Hotovo, když:** všechny čtyři disciplíny jdou odjet klávesnicí v obou režimech, 60 fps na M1 Pro, restart pod 0,5 s, testy projdou. Ol1novi pošli snímky a krátké video; nečeká se.

### U4 — Wow: Černá stěna ⛔ STOP

- `SjezdBake`, `SjezdLevels`, materiál sněhu, světlo, obloha, mlha, scenérie, hřebeny, kamera naplno (FOV, otřes, komprese), sprška, zvuk pro sjezd.
- Stupně `Wow` a `Plynula`, měření obou.
- Snímky 8 míst v obou stupních, video jízdy Trenéra, stránka `docs/shots/porovnani.html` se snímky webu a Unrealu vedle sebe (má-li web co ukázat).

**Hotovo, když:** cíle jasu z kap. 11.2 platí, `Plynula` drží 60 fps, `Wow` je změřené. **Pak STOP:** Ol1n odjede 10 jízd, ohodnotí dojem 1–5 a řekne, co je jinak než na webu a jestli se pokračuje na telefon.

### U5 — Wow: Kotlina

- Led, beton, stříšky, světla, cedule, most, terén pod korytem, tři kamery naplno, tříšť, zvuk nožů a škrtnutí.
- Volitelný pokus s časovou pojistkou: terén pod korytem přes Mesh Terrain (experimentální od 5.8, umí převisy a tunely) **OVĚŘ na Macu**.

**Hotovo, když:** snímky 8 míst v obou stupních, jezdec sedí na ledě ve všech obloucích, `Plynula` drží 60 fps.

### U6 — Telefon ⛔ STOP

- Stupeň `Mobil`, build pro iOS, pak pro Android, instalace na zařízení.
- Gyro podle kap. 13.3 včetně tabulky poloh na obou platformách, kalibrace, dotyk, `SSjezdGyroTest`.
- Měření výkonu a velikosti balíčků.

**Hotovo, když:** na iPhonu i na Androidu jde odjet všechny čtyři disciplíny v Asistovaném režimu jen náklonem a znaménka sedí v obou orientacích. **Pak STOP:** Ol1n jezdí na telefonu a hodnotí 1–5.

### U7 — Verdikt

- Doplnit metriky, `UNREAL_VERDIKT.md`, seznam nálezů pro webovou větev (issue do `Sjezd`), návrh dalších přírůstků z kap. 19 s odhadem velikosti.

## 16. Testy a postup

- `sjezdue test` = `sim golden` + determinismus + `ue test`. Před každým commitem.
- CI není součástí testu. GitHub Actions na Linuxu pustí jen `sim golden` (jádro se dá přeložit kdekoli).
- Postup: `plans/progress.yaml` a z něj `PROGRESS.md`, stejná pravidla jako ve Spec kap. 18: položky S/M/L, „hotovo" jen s důkazem (test, snímek, číslo v metrikách), stav „čeká na Ol1na", tempo v bodech za den.

## 17. Otevřené otázky

| # | Otázka | Výchozí volba |
|---|---|---|
| UQ1 | Název repa a projektu? | `SjezdUE` |
| UQ2 | 5.9 hned po vydání, nebo odladěná 5.8.4? | 5.9 (UR1) |
| UQ3 | Claude Code v terminálu, nebo v panelu Unreal Assistant? | terminál s `.mcp.json` |
| UQ4 | Gamepad na Macu? | ano, když je po ruce; jinak jen klávesnice |
| UQ5 | Identifikátor balíčku pro iOS a Android? | `now.olin.sjezdue` |
| UQ6 | Vygenerované assety v gitu (LFS), nebo jen generovat? | v gitu, s razítkem |
| UQ7 | Který telefon je referenční? | Ol1nův; spodní hranice iPhone 12 / Pixel 6a |
| UQ8 | Vzhled: realističtější než web, nebo stejné low-poly? | stejné čisté tvary, realistické světlo, sníh a led |
| UQ9 | První telefon iOS, nebo Android? | iOS (Mac a Xcode už jsou připravené) |
| UQ10 | Textury z ComfyUI (Spec kap. 19) i tady? | ano, když už existují; jinak procedurální |

## 18. Rizika

| Riziko | Co s tím |
|---|---|
| 5.9 je dva týdny stará | Zkouška v U0. Blokery zapisovat. Návrat na 5.8.4 podle UR1. |
| MCP je experimentální a psané podle 5.8 | UR6: nic na něm trvale nestojí. Náhradní cesty v kap. 5.3, 10.5, 11.5, 12. |
| M1 Pro nemá Nanite ani VSM a Lumen na něm může být pomalý | UR7, UR8. `Wow` je na ukázku, hraje se v `Plynula`. |
| Lumen špatně pokryje dutý tvar koryta | Kap. 11.4: kontrola Lumen Scene, reflection capture. |
| Jádro se v enginu chová jinak než v `simcli` (příznaky překladu) | Kap. 8: pragma, `FPSemantics`, test shody. |
| Gyro: osy a znaménka se liší podle platformy, některé Androidy vracejí nuly | Kap. 13.3: tabulka poloh, Allow IMU Sampling, dotyk jako záloha. |
| Web změní fyziku uprostřed práce | Kap. 2, bod 4. Převzetí je mechanické. |
| Dlouhé překlady a cook berou čas session | Časy v metrikách. Dlouhé příkazy pouštět na pozadí a mezitím dělat jádro nebo testy. |
| Balíčky pro telefon budou velké | Jen změřit. Je to jedna z otázek testu. |

## 19. Po verdiktu (další přírůstky)

Každý jako samostatný plán, až po rozhodnutí z U7:

- Startovní sekvence, menu, nastavení, výsledky: port po webu M3.
- Záznam, duch osobního rekordu, žebříček: po webu M6 a M7. Pozor: záznam z webu se v Unrealu nepřehraje na krok přesně (kap. 8). Buď vlastní sezóna pro Unreal, nebo společná knihovna matematických funkcí v obou větvích.
- Vydání: macOS build na Steam, Epic Games Store a itch.io; TestFlight a interní test v Google Play. Windows build potřebuje stroj s Windows.
- Web build z 5.9 (WebAssembly + WebGPU, experimentální): podle Epicu běží na mobilním rendereru a zatím vyžaduje engine přeložený ze zdrojáků a projekt v C++. Hostování potřebuje hlavičky pro cross-origin izolaci, které GitHub Pages neumí nastavit; šlo by to přes Caddy na JODA nebo itch.io **OVĚŘ**.
- Reálný kopec v pozadí přes `terrain-fetch`.
- Noční závod pod reflektory, sněžení.
