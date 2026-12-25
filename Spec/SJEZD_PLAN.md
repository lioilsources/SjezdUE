# SJEZD_PLAN.md

**Sjezd (pracovní název)** — čtyři zimní disciplíny z pohledu jezdce: sjezd na lyžích, boby, skeleton, saně.
Handoff pro Opus (Claude Code). Verze 1, 2026-12-18. Autor zadání: Ol1n.

Přílohy (ulož do `plans/ref/`):

- `sjezd_refsim.py` — referenční simulace fyziky (Python 3, bez závislostí). Přesná specifikace výpočtu.
- `sjezd_golden.json` — zlaté hodnoty z referenční simulace (18 běhů).

---

## 0. Jak s plánem pracovat

1. Plán je úplné zadání. Nic nevymýšlej. Kde chybí detail fyziky, platí `sjezd_refsim.py`. Kde se plán a refsim ve fyzice rozcházejí, platí refsim (je odladěný a odsimulovaný) a rozpor zapiš do `PROGRESS.md`.
2. Otevřené otázky jsou v kap. 20. U každé je výchozí volba. Použij ji a pokračuj, na odpověď nečekej.
3. Čekáš jen na dvou místech: **STOP po M0** a **STOP po M1**. Tam Ol1n hraje šedou verzi a rozhodne, jestli to baví. Do té doby žádný art.
4. Pořadí milníků (kap. 17) je závazné. Každý milník je samostatně hratelný přírůstek nasazený na GitHub Pages.
5. Simulační jádro (`src/sim`) má jednoho vlastníka. Od M3 lze render, zvuk a server dělat paralelně v subagentech.
6. Postup zapisuj podle kap. 18.

## 1. Cíl a rozsah

Předloha: *No Flat Ground* (Split82) — jedna krátká trať, pohled z první osoby, okamžitý restart, žebříček. Děláme totéž pro zimu a ve čtyřech disciplínách.

**Je v rozsahu**

- 2 fiktivní tratě: sjezdovka **Černá stěna** (1 292 m měřených, převýšení 359 m) a ledové koryto **Kotlina** (1 028 m měřených, převýšení 110 m, 9 oblouků).
- 4 disciplíny: `sjezd`, `bob` (dvojbob), `skeleton`, `sane`. Tři poslední sdílejí Kotlinu.
- Ovládání těžištěm: gyro na mobilu, dotyk a klávesnice jako náhrada.
- Režimy Asistovaný a Manuální, lokální osobní rekord, duch, žebříček světový a národní.

**Není v rozsahu** (kap. 21): další tratě, reálný terén, multiplayer, čtyřbob, slalom, obchodní verze do storů.

**Cílový pocit:** jízda 41–48 s, restart do půl vteřiny, „ještě jednou". Každá disciplína se musí řídit jinak (kap. 8.4).

## 2. Rozhodnutí

| # | Rozhodnutí |
|---|---|
| R1 | Web-first: TypeScript + Babylon.js + Vite, statický build na GitHub Pages (stejně jako klient W u GTT). UI v čistém DOM + CSS, bez frameworku. |
| R2 | Jedno simulační jádro v čistém TS bez závislosti na Babylonu. Deterministické, pevný krok 1/240 s. |
| R3 | Geometrii obou tratí generuje kód z receptu (kap. 4.2). Žádný Blender. V M0–M4 žádné externí modely. |
| R4 | Kamera jen z první osoby. Jediná alternativa je „klidná kamera" (klávesa C). |
| R5 | Vstup hráče je **těžiště** `(cx, cy)` a jedno tlačítko **akce**. Gyro je hlavní ovládání na mobilu (kap. 10). |
| R6 | Dva režimy, Asistovaný a Manuální, každý s vlastním žebříčkem. V Asistovaném dojede do cíle i hráč, který neřídí. |
| R7 | Zvuk je procedurální přes WebAudio. Během jízdy žádná hudba. |
| R8 | Žádné násilí ani zranění. Pád = sprška sněhu nebo ledu, stmívačka, restart. |
| R9 | Žádné reálné značky, loga federací ani olympijské symboly. Bannery u trati nesou Ol1novy appky a `olin.now`. |
| R10 | Žádné sledování hráče, žádná analytika třetích stran, žádné reklamy. |
| R11 | Backend: Go + SQLite (`sqlc`, `golang-migrate`), Docker Compose na JODA, za Cloudflare Tunnel + Caddy na `sjezd-api.ol1n.com`. Hra funguje i bez něj. |
| R12 | Žádné shell skripty. Nástroje jako npm skripty (TS přes `tsx`) a Go. Python je jen `plans/ref/sjezd_refsim.py` a do buildu nevstupuje. |
| R13 | UI česky a anglicky od začátku (`src/i18n/cs.json`, `en.json`). Žádné texty natvrdo v kódu. |
| R14 | Referenční jezdec (bot) z refsim je součást hry: duch „Trenér" a regresní test. |
| R15 | Parametry fyziky v kap. 6 a 8 jsou výchozí a odladěné na cílové časy. Měnit je smí jen Ol1n po dogfoodingu. Po každé změně se přegenerují zlaté hodnoty. |

## 3. Repozitář a architektura

Repo `Sjezd` (pracovní název, viz Q1).

```
CLAUDE.md                 pravidla pro agenty (kap. 3.1)
PROGRESS.md               generovaný přehled postupu
plans/SJEZD_PLAN.md       tento soubor
plans/progress.yaml       položky postupu (kap. 18)
plans/ref/                sjezd_refsim.py, sjezd_golden.json
index.html
package.json  vite.config.ts  tsconfig.json
src/
  main.ts
  sim/                    ČISTÉ TS, žádný import z Babylonu ani z DOM
    const.ts              G, RHO, DT, DS
    math.ts               clamp, lerp, smooth, sign
    types.ts              Com, Buttons, InputFrame, RunResult
    track/recipe.ts       typy receptu, S(), T()
    track/frame.ts        TrackFrame (kap. 4.3)
    track/piste.ts        povrch sjezdovky, brány
    track/trough.ts       příčný profil koryta (kap. 7.2)
    ski.ts                fyzika lyžaře (kap. 6)
    sled.ts               fyzika v korytě (kap. 8)
    start.ts              startovní sekvence (kap. 9.2)
    run.ts                stavový automat jízdy (kap. 9.1)
    bot.ts                referenční jezdci (kap. 16.2)
    replay.ts             záznam a přehrání vstupu (kap. 15.1)
  data/
    tracks/cernaStena.ts  recept + brány (kap. 5)
    tracks/kotlina.ts     recept (kap. 7)
    disciplines.ts        parametry čtyř disciplín (kap. 6.2, 8.3)
  input/                  gyro.ts, touch.ts, keyboard.ts, com.ts (slučování zdrojů)
  game/                   app.ts (obrazovky), session.ts (jedna jízda), settings.ts
  camera/                 rig.ts, profily kamer (kap. 11)
  render/                 pisteMesh.ts, troughMesh.ts, scenery.ts, rider.ts, materials/
  audio/                  engine.ts, vrstvy (kap. 12)
  hud/                    hud.ts, comDot.ts, results.ts
  net/                    leaderboard.ts (adaptér, kap. 15.3)
  i18n/                   cs.json, en.json
tools/                    simCli.ts, golden.ts, plotTrack.ts (SVG půdorys), shots.ts (Playwright)
tests/                    vitest: golden, determinismus, replay
server/                   Go: cmd/sjezd-api, internal/, migrations/, sqlc.yaml, Dockerfile
.github/workflows/        ci.yml (testy), pages.yml (build + nasazení)
```

npm skripty: `dev`, `build`, `test`, `sim` (`npm run sim -- --discipline bob --scenario bot` vypíše JSON), `golden` (porovná s `plans/ref/sjezd_golden.json`), `plot`, `shots`.

Závislosti klienta: `@babylonjs/core` (tree-shaking, importy po modulech), `lil-gui` (jen ladicí panel, do produkce se nenačítá), `vitest`, `tsx`, `playwright` (dev).

### 3.1 CLAUDE.md (obsah)

- `src/sim` nesmí importovat nic mimo `src/sim` a `src/data`. Žádné `Math.random`, žádné `Date.now`, žádný přístup k DOM.
- Stav simulace se mění jen ve funkci `step(state, input)`. Jeden krok = `DT`.
- Pořadí operací ve `step` drž podle refsim řádek po řádku. Přeskládání výrazů mění zaokrouhlení a rozbije zlaté hodnoty.
- Před commitem `npm test`. Zlaté testy nesmí selhat. Když je potřeba změnit fyziku, změň ji nejdřív v refsim, přegeneruj `sjezd_golden.json` a teprve pak v TS.
- Žádné shell skripty. Žádné texty UI mimo `src/i18n`.
- `localStorage` vždy v `try/catch`.

## 4. Společné jádro simulace

### 4.1 Konvence

| | |
|---|---|
| Jednotky | SI. Úhly v datech ve stupních, ve výpočtu v radiánech. |
| `s` | dráha po ose trati [m], roste dolů |
| `u` | boční souřadnice [m], **kladná vpravo** ve směru jízdy |
| `κ` (kappa) | křivost osy, **κ > 0 = osa zatáčí vlevo** |
| `θ` (theta) | sklon osy, θ > 0 = trať klesá |
| Krok | `DT = 1/240 s`, semi-implicitní Euler, čísla `float64` |
| Konstanty | `G = 9.81`, `RHO = 1.20` (vzduch), `DS = 0.5` (vzorkování osy) |
| Vstup | těžiště `cx` (vlevo −1 … vpravo +1), `cy` (vzad −1 … vpřed +1), tlačítko `akce` |

Smyčka hry: akumulátor času, na snímek nejvýš 8 kroků simulace, render interpoluje mezi posledními dvěma stavy.

### 4.2 Recept trati

Trať je seznam úseků. Dva druhy:

- `S(name, L, g)` — rovný úsek délky `L` [m]. Sklon `g = (g0, g1)` [°] se mění lineárně po délce.
- `T(name, R, deg, g, ramp)` — oblouk s poloměrem osy `R` [m] a úhlem `deg` [°] (**+ vlevo**). Na obou koncích přechodnice délky `ramp` [m], křivost v ní roste lineárně 0 → 1/R. Délka úseku `L = R·|deg|·π/180 + ramp`.

Sklon musí na hranicích úseků navazovat (`g1` předchozího = `g0` dalšího). Úsek může nést vlastnosti: sjezdovka `W` (šířka), `cf` (klopení), `grip`, `lip` (hrana skoku); koryto `rho` (poloměr příčného profilu stěny).

### 4.3 TrackFrame

Postav jednou při načtení trati. Rozhraní (názvy drž):

| Funkce | Vrací |
|---|---|
| `length` | celková délka včetně dojezdu |
| `kappa(s)` | křivost: v přechodnici lineárně, v oblouku ±1/R, jinde 0 |
| `theta(s)` | sklon [rad], lineárně uvnitř úseku |
| `dtheta(s)` | `(g1 − g0)/L` úseku [rad/m], po úsecích konstantní |
| `bank(s)` | jen koryto: `clamp(|kappa(s)|·R, 0, 1)` aktuálního oblouku, jinde 0 |
| `prop(key, s, blend)` | vlastnost úseku; ±`blend/2` kolem hranice lineární prolnutí se sousedem (výchozí `blend = 20 m`; `rho` se čte s `blend = 0`) |
| `yc(s)` | výška osy, lineární interpolace vzorků |
| `sample(s)` | `{x, y, z, psi}` osy pro mesh a kameru |

Integrace osy po `DS = 0.5 m` pravidlem středního bodu (přesně jako `Frame.__init__` v refsim): `psi` je kurz kladný vlevo, `x += cosθ·cos(psi)·DS`, `zLeft += cosθ·sin(psi)·DS`, `y −= sinθ·DS`.

**Převod do Babylonu** (levotočivý systém, Y nahoru, Z dopředu): `B = (−zLeft, y, x)`.
Jednotkové vektory v bodě osy: dopředu `f = (−sin psi·cosθ, −sinθ, cos psi·cosθ)`, vpravo `r = (cos psi, 0, sin psi)`, nahoru v řezu `n = f × r` (normalizovat; na rovině vyjde `(0, 1, 0)`).
Kontrola: v Karuselu (levý oblouk) se trať na obrazovce stáčí doleva; brána 4 v Kotli (`u = +10`) stojí vpravo.

## 5. Trať 1: sjezdovka Černá stěna

Výchozí vlastnosti: `W = 30`, `cf = 0`, `grip = 1`. Cíl je na začátku úseku Dojezd, `s = 1292,2 m`. Časomíra běží od `s = 0`.

| # | Úsek | Druh | s od [m] | L [m] | Sklon [°] | Vlastnosti |
|---|---|---|---|---|---|---|
| 1 | Start | S | 0,0 | 15 | 10 → 27 | W 12 |
| 2 | Startovní hang | S | 15,0 | 110 | 27 → 22 | W 26 |
| 3 | Plošina | S | 125,0 | 45 | 22 → 9 | W 30 |
| 4 | Hrana | S | 170,0 | 12 | 9 → 28 | W 30, `lip` |
| 5 | Dopad | S | 182,0 | 80 | 28 → 25 | W 34 |
| 6 | Kotel | T, R 95, −40° (vpravo), ramp 30 | 262,0 | 96,3 | 25 → 9 | W 34 |
| 7 | Karusel | T, R 115, +65° (vlevo), ramp 30 | 358,3 | 160,5 | 9 → 14 | W 30 |
| 8 | Traverz | S | 518,8 | 150 | 14 → 12 | W 26, cf +10°, grip 0,72 |
| 9 | Esíčko L | T, R 90, +50°, ramp 30 | 668,8 | 108,5 | 12 → 18 | W 30 |
| 10 | Esíčko P | T, R 90, −50°, ramp 30 | 777,3 | 108,5 | 18 → 15 | W 30 |
| 11 | Lesní roura | S | 885,9 | 190 | 15 → 7 | W 18 |
| 12 | Cílová hrana | S | 1075,9 | 14 | 7 → 24 | W 24, `lip` |
| 13 | Cílový dopad | S | 1089,9 | 60 | 24 → 22 | W 30 |
| 14 | Cílový hang | T, R 150, +20°, ramp 30 | 1149,9 | 82,4 | 22 → 16 | W 34 |
| 15 | Cílová rovina | S | 1232,2 | 60 | 16 → 11 | W 40 |
| 16 | Dojezd | S | 1292,2 | 140 | 11 → −4 | W 50 |

`cf > 0` znamená, že svah padá vpravo. `grip < 1` je led. Mezičasy na `s = 323,1 / 646,1 / 969,2 m`.

**Brány** (střed `u`, polovina šířky). Barvy se střídají červená a modrá kvůli čitelnosti. Bránu hráč projede, když při průjezdu `s` brány platí `|u − střed| ≤ polovina šířky`.

| # | s [m] | střed u [m] | ± [m] | Úsek |
|---|---|---|---|---|
| 1 | 75,5 | 0 | 6,0 | Startovní hang |
| 2 | 152,0 | 0 | 6,0 | Plošina |
| 3 | 242,0 | −3,0 | 6,0 | Dopad |
| 4 | 310,2 | +10,0 | 5,5 | Kotel |
| 5 | 406,5 | −9,0 | 5,5 | Karusel |
| 6 | 473,9 | −9,0 | 5,5 | Karusel |
| 7 | 563,8 | −5,0 | 5,0 | Traverz |
| 8 | 638,8 | −6,0 | 5,0 | Traverz |
| 9 | 723,1 | −9,5 | 5,5 | Esíčko L |
| 10 | 831,6 | +9,5 | 5,5 | Esíčko P |
| 11 | 933,4 | 0 | 4,5 | Lesní roura |
| 12 | 1037,9 | 0 | 4,5 | Lesní roura |
| 13 | 1191,0 | −6,0 | 6,0 | Cílový hang |
| 14 | 1268,2 | 0 | 7,0 | Cílová rovina |

Pozice bran v datech zadávej jako (úsek, poměr 0–1, střed, polovina šířky) podle `SKI_GATES` v refsim; tabulka výše je jejich přepočet.

Povrch: `y(s, u) = yc(s) − u·tan(cf)`. Okraj upravené trati `|u| = W/2`. Za ním 4 m hlubokého sněhu, pak síť.

## 6. Fyzika lyžaře

Stav: `s, u, v` (rychlost po povrchu), `psi` (kurz vůči ose, + vpravo), `cxEff` (setrvačné těžiště), `post` (postoj 0 = vzpřímený … 1 = vajíčko), let: `air, vh, vy, yAir`.

Vstup: `steer = cx`, `tuck = max(cy, 0)`, `brake = max(−cy, 0)`, `akce` = předskok (událost).

### 6.1 Krok na sněhu

1. `post` se blíží k `tuck` rychlostí `1/t_post` za sekundu.
2. `cxEff` se blíží k `steer` rychlostí `rate = lerp(rate_up, rate_tuck, post)` za sekundu.
3. Normálové zrychlení: `a_n = G·cosθ·cos(cf) − (v·cos psi)²·dtheta(s)`.
4. **Odraz** (kap. 6.3), když `a_n ≤ 0` a `v > 8`.
5. Mez držení hrany: `hold = lerp(H_up, H_tuck, post)·grip·clamp(a_n/G, 0.3, 1.6)`.
6. Mez řezaného oblouku: `carve = min(hold, v²/r_min)`, kde `r_min = R_sc·cos(lerp(phi_up, phi_tuck, post))`.
7. Požadované boční zrychlení: `a_cmd = sign(cxEff)·|cxEff|^1.3·lerp(A_up, A_tuck, post)`.
8. Když `|a_cmd| > carve`, je to **smyk**: `skid = clamp((|a_cmd| − carve)/max(carve, 0.1), 0, 1)`, `a_lat = sign·min(|a_cmd|, carve·over)`. Jinak `skid = 0`, `a_lat = a_cmd`.
9. Klopení táhne do strany: `a_gam = G·cosθ·sin(cf)`.
10. Otáčení: `omega = (a_lat + a_gam)/max(v, 3)`, `sDot = v·cos psi/(1 + κ·u)`.
11. Podélně: `a_long = G·sinθ·cos psi + a_gam·sin psi − mu·a_n − drag − k_carve·|a_lat| − k_skid·skid·carve − brake·a_brake`, kde `drag = RHO·CdA/(2m)·v²`, `CdA = lerp(CdA_up, CdA_tuck, post)`. Mimo trať (`|u| > W/2`) se místo `mu` bere `mu_off`.
12. Integrace v tomto pořadí: `v` (nejméně 0,5), `psi += (omega + κ·sDot)·DT`, `u += v·sin psi·DT`, `s += sDot·DT`.
13. `|u| > W/2 + off_margin` = síť (kap. 9.3).

Přetížení pro HUD: `hypot(a_n, a_lat)/G`. Úhel náklonu pro kameru a postavu: `atan2(a_lat, G)`.

### 6.2 Parametry `sjezd`

| Parametr | Hodnota | Význam |
|---|---|---|
| `m` | 95 kg | lyžař s výbavou |
| `mu` / `mu_off` | 0,045 / 0,20 | tření na trati / v hlubokém sněhu |
| `CdA_up` / `CdA_tuck` / `CdA_air` | 0,48 / 0,17 / 0,36 m² | odpor vzpřímeně / ve vajíčku / v letu |
| `A_up` / `A_tuck` | 2,6 G / 1,05 G | boční zrychlení při plném náklonu |
| `H_up` / `H_tuck` | 2,2 G / 0,9 G | mez držení hrany |
| `R_sc` | 45 m | poloměr vykrojení |
| `phi_up` / `phi_tuck` | 65° / 30° | největší úhel zahranění |
| `k_carve` / `k_skid` / `over` | 0,04 / 0,30 / 1,15 | ztráta v oblouku / ve smyku / přetažení smykem |
| `rate_up` / `rate_tuck` | 3,0 / 1,8 s⁻¹ | rychlost přesunu těžiště |
| `t_post` | 0,35 s | změna postoje |
| `a_brake` | 4,0 m/s² | brzdný smyk při plném záklonu |
| `off_margin` | 4,0 m | hluboký sníh před sítí |
| `prejump_deg` | 6° | o kolik předskok „pohltí" hranu |
| `v_imp_crash` / `c_land` | 9,0 m/s / 0,06 | pád při dopadu / ztráta tvrdým dopadem |
| `v0` / `push` | 2,0 / 0,9 m/s | rychlost ze startu / přírůstek za odpich (max 4) |

Ve vajíčku se jede rychleji, ale zatočit jde jen do 0,9 G. Ostřejší oblouky (Kotel, Karusel, Esíčka) vyžadují se zvednout.

### 6.3 Skok a předskok

- Hrana je úsek s `lip`. Když tam `a_n ≤ 0`, lyžař ztrácí kontakt.
- Kvalita předskoku `q` podle času od stisku akce do okamžiku ztráty kontaktu: 0,15–0,45 s → 1,0; 0,05–0,60 s → 0,5; jinak 0.
- Bez předskoku (`q = 0`) odraz hned. S předskokem lyžař hranu pohltí: zůstává na sněhu (s `a_n = 0`), dokud sklon nevzroste o `q·prejump_deg` nebo dokud hrana neskončí (`dtheta ≤ 0`). Pak se odrazí pod aktuálním sklonem, pokud je stále `a_n ≤ 0`. Skok je kratší a nižší.
- Odraz: `vh = v·cosθ`, `vy = −v·sinθ`, `yAir = y(s,u) + 0,02`.
- Krok letu v tomto pořadí: `ad = RHO·CdA_air/(2m)·hypot(vh, vy)`; `vh −= ad·vh·DT`; `vy −= (G + ad·vy)·DT`; `yAir += vy·DT`; `sDot = vh·cos psi/(cosθ·(1 + κ·u))`; `psi += κ·sDot·DT`; `u += vh·sin psi·DT`; `s += sDot·DT`. Těžiště a postoj se v letu mění dál, na dráhu nemají vliv.
- Dopad, když `yAir ≤ y(s, u)`: tečná složka `v_t = vh·cosθ − vy·sinθ`, dopadová `v_imp = max(0, −(vh·sinθ + vy·cosθ))`, nová rychlost `v = v_t·(1 − c_land·clamp(v_imp/8, 0, 1))`. Po dopadu 0,25 s nelze znovu odskočit.
- V Manuálním režimu je `v_imp > v_imp_crash` pád.

Odsimulováno: s předskokem 40 m a 43 m (1,3 s ve vzduchu), bez něj 57 m a 64 m (1,9 s). Předskok na obou hranách šetří 0,45 s.

## 7. Trať 2: ledové koryto Kotlina

Výchozí `rho = 3,5`. Sklon je v tabulce v procentech; v datech se převádí na stupně `atan(p/100)` (viz `P()` v refsim). Start `s = 0`, časomíra od `s = 15 m`, cíl na začátku Dojezdu `s = 1043,4 m`. Mezičasy na `s = 272,1 / 529,2 / 786,3 m`.

| # | Úsek | Druh | s od [m] | L [m] | Sklon [%] | rho [m] | Bob: rychlost / G |
|---|---|---|---|---|---|---|---|
| 1 | Start | S | 0,0 | 50 | 2 → 13 | | 41 km/h |
| 2 | R1 | S | 50,0 | 30 | 13 | | 51 |
| 3 | K1 | T, R 18, −60° (vpravo), ramp 12 | 80,0 | 30,8 | 13 | 3,0 | 56 / 1,5 |
| 4 | R2 | S | 110,8 | 20 | 13 | | 60 |
| 5 | K2 | T, R 22, +140° (vlevo), ramp 12 | 130,8 | 65,8 | 13 → 12 | 3,0 | 70 / 1,7 |
| 6 | R3 | S | 196,6 | 30 | 12 → 8 | | 74 |
| 7 | K3 Kruh | T, R 24, +270°, ramp 18 | 226,6 | 131,1 | 8 → 6 | 3,5 | 80 / 2,0 |
| 8 | R4 | S | 357,7 | 35 | 6 → 12 | | 83 |
| 9 | K4 | T, R 42, −50°, ramp 20 | 392,7 | 56,7 | 12 → 13 | 3,5 | 88 / 1,7 |
| 10 | K5 | T, R 42, +50°, ramp 20 | 449,4 | 56,7 | 13 | 3,5 | 92 / 1,8 |
| 11 | K6 | T, R 40, −45°, ramp 20 | 506,0 | 51,4 | 13 | 3,5 | 93 / 2,0 |
| 12 | R5 | S | 557,4 | 60 | 13 → 14 | | 101 |
| 13 | K7 Omega | T, R 34, +150°, ramp 24 | 617,4 | 113,0 | 14 → 12 | 3,8 | 109 / 2,7 |
| 14 | R6 | S | 730,4 | 30 | 12 | | 111 |
| 15 | K8 | T, R 46, −100°, ramp 26 | 760,4 | 106,3 | 12 → 11 | 3,8 | 115 / 2,5 |
| 16 | R7 | S | 866,7 | 50 | 11 → 9 | | 119 |
| 17 | K9 Cílová | T, R 42, −80°, ramp 28 | 916,7 | 86,6 | 9 → 5 | 3,8 | 119 / 3,0 |
| 18 | Cílová rovina | S | 1003,4 | 40 | 5 → 3 | | 116 |
| 19 | Dojezd | S | 1043,4 | 130 | 3 → −9 | | |

Poslední sloupec je orientační průběh referenčního jezdce na bobu.

Půdorys je ověřený: trať se kříží jen jednou, Kruh přechází nad úsekem R3 (`s ≈ 210` nad `s ≈ 374`, svislý rozdíl 11,9 m, most). Jinak se osa nikde nepřibližuje sama k sobě pod 6 m. Trať klesá jedním směrem a sedí na svah.

K4–K6 je „labyrint": tři oblouky bez rovinky mezi nimi.

### 7.1 Souřadnice v korytě

Pro výpočet se boční souřadnice převádí k vnější stěně oblouku: `out = sign(κ)` (při κ = 0 je `out = +1`), `w = u·out`, `vw = vu·out`. Vnější stěna je tedy vždy na `w > 0`. Po kroku zpět `u = w·out`.

### 7.2 Příčný profil (pro střed stroje)

Konstanty: `u_f = 0,20 m` (polovina rovného dna), `beta_top = 95°` (úhel stěny u hrany, mírný převis), `W = 1,40 m` (světlá šířka dna), `u_w = W/2 − half` (kam nejdál dojede střed stroje ke svislé stěně; `half` je polovina jeho šířky).

Pro `b = bank(s)`:

- `q = min(1, 2·b)` — stěna má plnou výšku už v polovině přechodnice.
- `beta_m = q·beta_top`, hrana stěny `w_lip = u_f + (u_w − u_f)·(1 − q) + rho·beta_top·q`.
- `w ≤ u_f` nebo `beta_m = 0`: rovné dno, `beta = 0`, `d = w`, `h = 0`.
- Jinak `a = (w − u_f)/rho`. Pro `a ≤ beta_m` kruhový oblouk: `beta = a`, `d = u_f + rho·sin a`, `h = rho·(1 − cos a)`, `onArc = true`.
- Pro `a > beta_m` rovná rampa pod úhlem `beta_m` (viz `trough_profile` v refsim).

`beta` je sklon povrchu, `d` vodorovný odstup od osy směrem ven, `h` výška nade dnem. Vnitřní strana je vždy rovné dno se svislou stěnou na `w = −u_w`.

Bod povrchu ve světě: `P = C(s) + out·d·r + h·n` (vektory z kap. 4.3). Normála povrchu pro kameru a jezdce: `n·cos beta − out·r·sin beta`.

Tutéž funkci použij pro mesh koryta s `u_w = 0,70` (kap. 13.2), aby obraz a fyzika seděly.

## 8. Fyzika v korytě (bob, skeleton, saně)

Stav: `s, u, vs` (podél), `vu` (napříč), `cxEff`. Vstup: `steer = cx`, `aero = clamp(cy·aeroDir, 0, 1)`, `akce` = stabilizace.

### 8.1 Krok

1. `cxEff += (steer − cxEff)·min(1, DT/tau)`.
2. Z profilu: `beta, d, onArc, w_lip`. `ak = |κ|`, `k_eff = ak/(1 + ak·d)`.
3. Odstředivé `a_c = vs²·k_eff`, `gp = G·cosθ`.
4. Normálové `a_n = a_c·sin beta + gp·cos beta + (onArc ? vw²/rho : 0)`. Přetížení `a_n/G`.
5. Řízení: `steerAcc = cxEff·out·A_steer·min(1, a_n/G)`. V Asistovaném se přičte tlumení `clamp(−1,2·vw, −1, 1)·A_steer·0,5`.
6. Odpor `kdrag = lerp(RHO·CdA/(2m), RHO·CdA_aero/(2m), aero)`, `sp = hypot(vs, vu)`.
7. Napříč: `a_w = a_c·cos beta − gp·sin beta + steerAcc − c_lat·vw − mu·a_n·vw/max(sp, 1)`.
8. Podél: `a_s = G·sinθ − k_eff·vs·vw·cos beta − mu·a_n·vs/max(sp, 1) − kdrag·sp·vs − eta·|steerAcc|`.
9. Integrace: `vs` (nejméně 0,3), `vw`, `w += vw·DT`, `s += vs/(1 + ak·d)·DT`.
10. Stěny (kap. 8.2).

Co z toho plyne pro hru:

- Stroj na stěně kmitá kolem rovnovážné výšky `tan beta = a_c/gp` s periodou kolem 2 s. V dlouhém oblouku (Kruh, Omega) to dá dva až tři „tlaky".
- Každý zásah řízením stojí rychlost (`eta`) a každé kmitání taky (`c_lat`). Nejrychlejší je hladká stopa s co nejmenším řízením.
- Vjezd do oblouku vynese stroj nahoru. Kdo nepřidrží, přestřelí hranu.

### 8.2 Stěny a pády

- Hrana vnější stěny (`w > w_lip`): `w = w_lip`. Když `vw > 0`: při `b > 0,5` a `vw > v_flip` **převrácení**; při `b ≤ 0,5` a `vw > v_crash` **náraz**. Jinak škrtnutí: `vs *= 1 − max(0,01, 0,015·|vw|)`, `vw = −0,35·vw`.
- Vnitřní stěna (`w < −u_w`): `w = −u_w`. Když `−vw > v_crash`, náraz. Jinak stejné škrtnutí.
- `beta > 60°` a `a_n < 0,2 G` = pád ze stěny.

Stabilizace (jen skeleton a saně, držená akce): `c_lat` se zvýší o 3,0 s⁻¹ a k `a_s` se přičte −1,5 m/s² (špičky bot o led). V refsim není, zlaté běhy ji nepoužívají.

### 8.3 Parametry

| Parametr | bob | skeleton | sane | Význam |
|---|---|---|---|---|
| `m` [kg] | 390 | 118 | 112 | hmotnost s posádkou |
| `half` [m] | 0,43 | 0,25 | 0,24 | polovina šířky |
| `mu` | 0,0070 | 0,0090 | 0,0065 | tření nožů |
| `CdA` / `CdA_aero` [m²] | 0,130 / 0,112 | 0,045 / 0,040 | 0,036 / 0,030 | odpor normálně / v aero poloze |
| `A_steer` [m/s²] | 6,0 | 2,6 | 5,0 | síla řízení při 1 G |
| `eta` | 0,05 | 0,05 | 0,04 | ztráta řízením |
| `c_lat` [s⁻¹] | 0,60 | 0,80 | 0,30 | boční tlumení |
| `tau` [s] | 0,12 | 0,25 | 0,08 | odezva na těžiště |
| `v_flip` / `v_crash` [m/s] | 3,5 / 4,0 | 3,0 / 3,2 | 3,0 / 3,2 | meze pádu |
| `aeroDir` | +1 | +1 | −1 | směr náklonu do aero polohy |
| start | rozběh `push_a` 2,8, `push_cap` 11,5, naskočení 38–50 m | rozběh 3,6 / 10,8, naskočení 25–35 m | odraz `pull_v` 6,0, 3 záběry po 0,5 m/s | kap. 9.2 |

### 8.4 Jak se disciplíny liší

| | Řízení | Charakter |
|---|---|---|
| bob | silné, rychlá odezva, dobře tlumené | nejsnazší na řízení, těžký, málo místa mezi stěnami (±0,27 m) |
| skeleton | slabé a líné, hodně tlumené | odpouští, ale chybu už nejde opravit, musí se předvídat; hlava 15 cm nad ledem |
| saně | silné, okamžité, skoro netlumené | nejrychlejší a nejtěžší, snadno se rozkmitají; v aero poloze skoro není vidět |

## 9. Jízda

### 9.1 Stavy

`READY` (kamera na startu, kalibrace těžiště) → `COUNTDOWN` (3 pípnutí + start) → `START` (kap. 9.2) → `RUN` → `FINISH` (průjezd cílem, výsledky hned) → `OUTRUN` (automatické brzdění 6 m/s², kamera dojede). Vedlejší konce: `CRASH`, `DNF`.

Restart (R, dvojité ťuknutí dvěma prsty) funguje kdykoli a do `READY` vrátí do 0,5 s.

Čas se měří v krocích simulace. Čas cíle se dopočítá lineárně uvnitř posledního kroku podle polohy. Zobrazení: sjezd, bob, skeleton na setiny; saně na tisíciny. Žebříček ukládá milisekundy.

### 9.2 Starty

Všechny starty používají jen `ťuk vlevo`, `ťuk vpravo` a `akce`. Výsledkem je kvalita `q` 0–1.

- **Sjezd.** Po startovním tónu `akce` = vyjetí z branky (`v = v0`, čas běží od `s = 0`). Pak do 3 s až 4 odpichy holemi: střídavé ťuky vlevo/vpravo. Každý přidá `push·q_i`; `q_i = 1` při rozestupu 0,35–0,60 s, lineárně k 0 při odchylce 0,2 s. Stejná strana dvakrát = 0.
- **Bob a skeleton.** Rozběh: střídavé ťuky jsou kroky. Ideální rozestup se zkracuje z 0,40 s na 0,24 s během 12 kroků. Skóre kroku `q_i = 1 − clamp(|Δt − ideál|/0,12, 0, 1)`, špatná strana 0. Běžná kvalita `q` = průměr posledních 4 kroků; 0,6 s bez ťuku = 0. Zrychlení `push_a·q·max(0, 1 − vs/push_cap)` se přičítá k `a_s`. **Naskočení:** `akce` v zóně (tabulka 8.3). Před zónou tlačítko nereaguje. Kdo zónu přejede, naskočí automaticky se ztrátou 8 % rychlosti. Po naskočení se řízení plynule zapne během 0,4 s.
- **Saně.** Držená `akce` napíná: ukazatel kmitá 0 → 1 → 0 s periodou 0,9 s, nejvýš třikrát. Puštění u vrcholu dá `q = 1`, lineárně k 0 na okrajích. Rychlost `pull_v·(0,7 + 0,3·q)`. Pak 3 záběry rukama: ťuky v rozestupu 0,38 s, každý `+paddle_dv·q_i`.

**Start bota** (zlaté běhy a duch Trenér, bez ťukání; jádro ho musí umět):

- Sjezd: v `t = 0` na `s = 0` rychlost `v0 + 3,2·push = 4,88 m/s`, `u = 0`, `psi = 0`, vzpřímený postoj.
- Bob a skeleton: na `s = 0` rychlost 0,5 m/s, stálá kvalita `q = 0,85`, vstup nulový až do naskočení v 60 % zóny (bob `s = 45,2 m`, skeleton `s = 31,0 m`). Řízení se pak zapne hned, bez prolnutí.
- Saně: na `s = 0` rychlost `pull_v·(0,7 + 0,3·0,85) + 3·paddle_dv·0,85 = 7,0 m/s`, řízení hned.

### 9.3 Asistovaný a Manuální režim

| | Asistovaný | Manuální |
|---|---|---|
| Sjezd: smyk | `a_cmd` omezeno na 0,97·`carve` | podle fyziky |
| Sjezd: předskok | kvalita nejméně 0,8 i bez stisku | jen podle stisku |
| Sjezd: vedení | k `cx` se přičte 0,6 × řízení referenčního jezdce | žádné |
| Sjezd: minutá brána | +1,5 s | DNF |
| Sjezd: síť | odraz: `v = 8 m/s`, zpět na okraj, `psi = 0` | pád |
| Sjezd: tvrdý dopad | bez pádu | pád nad 9 m/s |
| Koryto: tlumení | přídavné (kap. 8.1 bod 5) | žádné |
| Koryto: pády | stejné meze jako Manuální | podle kap. 8.2 |

V jádře jsou pomůcky sjezdu tři samostatné přepínače: `clampSkid` + `autoPrejump` (v refsim společně `assisted=True`) a `guide`. Herní režim Asistovaný zapíná všechny. Zlaté běhy je zapínají jednotlivě (kap. 16.1).

Odsimulováno: v Asistovaném dojede do cíle hráč, který vůbec neřídí (sjezd 52,6 s vzpřímeně; bob 49,4; skeleton 49,3; saně 50,0). V Manuálním bez řízení nedojede nikdo (kap. 16.1).

### 9.4 Pád

Stmívačka 0,6 s s bílou sprškou, zvuk tlumeně dozní, výsledková karta „Nedokončeno" s místem pádu a tlačítkem Znovu. Žádná postava v bolestech, žádný pohled zvenku.

## 10. Ovládání: těžiště

Hráč neovládá volant, ale těžiště. `cx` je přenos váhy do strany, `cy` dopředu a dozadu.

| Disciplína | `cx` | `cy > 0` (vpřed) | `cy < 0` (vzad) | `akce` |
|---|---|---|---|---|
| sjezd | náklon do oblouku | vajíčko | záklon = brzdný smyk | předskok |
| bob | řízení | posádka se skrčí (aero) | nic | po cíli brzda |
| skeleton | tlak ramenem a kolenem | brada k ledu (aero, kamera níž) | nic | stabilizace |
| saně | tlak lýtkem a ramenem | nic (hlava nahoře, je vidět) | hlava dozadu (aero, skoro není vidět) | stabilizace |

Aero poloha vždy něco bere: ve sjezdu řiditelnost, na saních a skeletonu výhled. To je záměr.

### 10.1 Gyro (hlavní na mobilu)

- Zdroj: `DeviceOrientationEvent` (`beta`, `gamma`; `alpha` se nepoužívá). **Nepočítej přímo s úhly**, v poloze na šířku se lámou. Spočítej vektor tíže v souřadnicích zařízení: `g_dev = (cos β·sin γ, −sin β, −cos β·cos γ)`.
- Převod do souřadnic obrazovky podle `screen.orientation.angle`: 0 → `(x, y)`; 90 → `(−y, x)`; 270 → `(y, −x)`; 180 → `(−x, −y)`. Složka `z` zůstává.
- `roll = asin(clamp(gx, −1, 1))` — pravý okraj obrazovky níž = kladné.
- `pitch = atan2(−gz, −gy)` — horní okraj od sebe = roste.
- `cx = křivka((roll − roll0)/roll_full)`, `cy = křivka((pitch − pitch0)/pitch_full)`. Výchozí `roll_full = 22°`, `pitch_full = 14°`, mrtvá zóna 1,5° a 3°. Křivka: po odečtení mrtvé zóny lineární, ořez na ±1.
- Filtr: dolní propust s časovou konstantou 50 ms. Další setrvačnost už dělá fyzika (`rate`, `tau`).
- **Kalibrace** `roll0`, `pitch0` při každém `READY`: „Drž telefon, jak ti sedí, a ťukni." V pauze tlačítko Znovu zkalibrovat.
- Citlivost v nastavení: Nízká / Střední / Vysoká = `roll_full` 28° / 22° / 16°.
- iOS: `DeviceOrientationEvent.requestPermission()` se smí volat jen z ťuknutí. Volej ho z tlačítka „Ovládání náklonem". Odmítnutí = přepnutí na dotyk.
- Simulace čte poslední vzorek v každém kroku. Do záznamu jde `cx`, `cy` po kvantizaci na int8.
- Za jízdy je `akce` ťuknutí kamkoli. Během startu jsou levá a pravá polovina obrazovky ťuk vlevo / vpravo a `akce` je samostatné tlačítko dole uprostřed (na klávesnici ←/→ a mezerník).

Znaménka ověř na skutečném telefonu (M2): ladicí stránka `?gyrotest` s tečkou těžiště a čísly `roll`, `pitch`. Naklonění doprava musí poslat tečku doprava a horní okraj od sebe nahoru, v obou orientacích na šířku.

### 10.2 Dotyk a klávesnice

- Dotyk: levý palec plovoucí páčka = `(cx, cy)`, plná výchylka 70 px. Pravý palec `akce`.
- Klávesnice: ←/→ nebo A/D `cx` (náběh 4 s⁻¹, návrat 6 s⁻¹), ↑/W `cy = +1`, ↓/S `cy = −1`, mezerník `akce`, R restart, Esc pauza, C klidná kamera.
- `input/com.ts` slučuje zdroje: aktivní je ten, který se naposledy pohnul.

### 10.3 Těžiště na obrazovce

HUD dole uprostřed: kruh o průměru 64 px s tečkou `(cx, cy)`. Zvýrazněná aero zóna podle disciplíny. Tečka zčervená při smyku nebo při řízení nad 80 %.
Kamera se s těžištěm hýbe (kap. 11), takže náklon telefonu je cítit i bez pohledu na HUD.

## 11. Kamera a pocit

Společné: `FOV = fov0 + fov1·(v/45)²`. Směr pohledu = 70 % tečna trati 12 m vpředu + 30 % směr rychlosti. Otřes: amplituda `shake·v·drsnost`, frekvence 18–35 Hz, šum. Klidná kamera (C): otřes 0, náklon na polovinu.

| | Výška oka | Náklon obzoru | fov0 / fov1 | Vidět z těla | Aero poloha |
|---|---|---|---|---|---|
| sjezd | 1,55 m, ve vajíčku 1,05 m | 0,6 × úhel náklonu | 78° / 14° | špičky lyží, ve vajíčku ruce s holemi | kamera klesne, předkloní se o 6° |
| bob | 0,62 m nad ledem (po normále) | 0,85 × `beta` | 80° / 12° | příď kapoty | klesne o 6 cm |
| skeleton | 0,16 m | 0,90 × `beta` | 85° / 15° | okraj helmy nahoře | 0,11 m, sklon dolů 6° |
| saně | 0,28 m | 0,90 × `beta` | 82° / 14° | špičky bot | pohled vzhůru o 14°, trať jen ve spodní čtvrtině obrazu |

- `cx` posune kameru do strany o 4 cm × `cx` (koryto) nebo 10 cm × `cx` (sjezd).
- Sjezd: při kompresi (`a_n > 1,5 G`) kamera klesne až o 8 cm. V letu se otřes vypne a šum větru zesílí.
- Koryto: při škrtnutí o stěnu ráz kamery do strany a krátké rozmazání okrajů.
- Částice: sprška sněhu při smyku a brzdění (sjezd), ledová tříšť při škrtnutí a stabilizaci (koryto).

## 12. Zvuk (procedurálně, WebAudio)

Zdroje jsou generátory šumu a oscilátory s filtry. Parametry se řídí ze stavu simulace 60× za sekundu.

| Vrstva | Zdroj | Řízení |
|---|---|---|
| vítr | růžový šum → pásmová propust | střed `300 + 28·v` Hz, hlasitost ∝ `v²`; v aero poloze −4 dB |
| skluz po sněhu | hnědý šum → dolní propust 500 Hz | hlasitost ∝ `v`, v letu 0 |
| hrany | bílý šum → horní propust 2–6 kHz | hlasitost ∝ `|a_lat|`, při smyku ×2, na ledu (`grip < 1`) střed výš |
| nože po ledu | hnědý šum → dolní propust `120 + 6·v` Hz | hlasitost ∝ `v`, drnčení ∝ `a_n` |
| škrtnutí o stěnu | krátký šum + úder 60 Hz | při události, síla podle `|vw|` |
| start | sinus 800 Hz ×3, pak 1200 Hz | odpočet |
| brána, mezičas, cíl | krátké tóny | zelený mezičas vyšší, červený nižší |
| diváci, zvonce | vzorky CC0 (až v M5, viz Q5) | hlasitost podle vzdálenosti od cíle |

Zvuk se spouští až po prvním ťuknutí (pravidla prohlížečů).

## 13. Obraz

### 13.1 Sjezdovka

- Mesh: pás po řezech každé 2 m, napříč 33 vrcholů v rozsahu `±(W/2 + 40 m)`. Uvnitř `±W/2` rovina s klopením, dál svah: 15 m plynule zvednout o 3 m a pak šum (amplituda 4 m).
- UV = `(u, s)` v metrech. Shader sněhu kreslí z UV: manšestr (proužky po 4 cm podél `s`, normálová mapa), modré čáry (podél okrajů 2 m dovnitř, čárkované po 10 m; příčně na hranách skoků), ledové plotny (kde `grip < 1`: modravý lesk).
- Brány: dvě tyče s praporkem na každé straně, střídavě červená a modrá.
- Sítě: oranžová síť na tyčích po 5 m ve vzdálenosti `W/2 + 4 m`. Tyče dávají pocit rychlosti.
- Stromy: instancované smrky (dva kužely a kmen) nejblíž 6 m za sítí. V Lesní rouře hustě po obou stranách.
- Start: budka s brankou. Cíl: oblouk s časomírou, tribuna z kvádrů, bannery.
- Pozadí: horský hřeben jako statická panoramatická textura na válci, obloha gradientem.

### 13.2 Koryto

- Mesh ledu: řezy po 1 m, v každém 28 bodů z funkce profilu (kap. 7.2) s `u_w = 0,70` od `w = −0,70` po `w_lip + 0,15`. Vnitřní svislá stěna 0,55 m.
- Betonová skořepina: tentýž profil odsazený o 0,25 m ven. Podpěry po 12 m až na terén.
- Stříška nad oblouky (`b > 0,3`): žebra po 2 m, mezi nimi průsvitné panely. Žebra jsou hlavní zdroj pocitu rychlosti.
- Světla po 6 m (jen emisní materiál), cedule s číslem oblouku K1–K9 na vjezdu, tabule po 100 m, cílová brána, startovní domek.
- Led: PBR, vysoký lesk, lehce modrý, jemná normálová mapa s rýhami podél jízdy. V rovinkách příčné pruhy po 5 m (slabé, pro rychlost).
- Terén pod korytem: výšková mapa = výška nejbližšího bodu trati minus 1,5 m, rozmazaná (poloměr 12 m), plus šum. Kruh stojí na mostě.

### 13.3 Jezdec z první osoby

Jednoduché tvary z kódu: špičky lyží a ruce s holemi; příď kapoty bobu; okraj helmy u skeletonu; špičky bot u saní. Náklon a poloha podle stavu simulace.

### 13.4 Výkon

| | Cíl |
|---|---|
| Snímky | 60 fps na telefonu střední třídy (viz Q7), nikdy pod 45 |
| Draw calls | do 120 |
| Trojúhelníky v záběru | do 250 tisíc |
| Textury v paměti | do 48 MB |
| První stažení | JS do 1,8 MB gzip, assety jedné tratě do 3 MB |
| Stíny | žádné dynamické; ambientní zatmavení zapečené do barvy vrcholů |

Instancování (thin instances) pro stromy, tyče, žebra, světla. Dynamické rozlišení: když průměr 30 snímků překročí 18 ms, zvyš `hardwareScalingLevel` o 0,1 (nejvýš 2,0); pod 14 ms snižuj. Druhá trať se načítá až při výběru disciplíny.

## 14. HUD, menu, výsledky

- **HUD při jízdě:** čas (nahoře uprostřed), rychlost km/h (vpravo dole), mezičas proti duchovi (zelený −0,32 / červený +0,18, 2 s po průjezdu), přetížení G (koryto), počítadlo bran (sjezd), tečka těžiště (kap. 10.3), pruh postupu trati.
- **Menu:** čtyři dlaždice disciplín s osobním rekordem, přepínač Asistovaný / Manuální, Žebříček, Nastavení (ovládání, citlivost, klidná kamera, jazyk, zvuk, přezdívka).
- **Výsledky:** čas, pořadí, mezičasy, nejvyšší rychlost, největší G, u sjezdu délky skoků. Tlačítka Znovu, Sdílet (Web Share API: text s časem a odkazem), Žebříček.
- Jen na šířku. Na výšku výzva otočit telefon.

## 15. Záznam, duch, žebříček

### 15.1 Záznam

Jízda je čistá funkce vstupu. Záznam: hlavička `{ver: 1, simVersion, discipline, mode, trackId}` a pro každý krok 3 bajty: `cx` (int8, ×127), `cy` (int8, ×127), bity tlačítek (`akce`, `ťukL`, `ťukP`). Komprese RLE přes stejné trojice, pak base64. Kvantizuje vrstva vstupu: při živé hře jde do jádra už zaokrouhlená hodnota, jinak by se přehrání rozešlo. Jádro samo bere `float`; zlaté běhy a Trenér jedou bez kvantizace.

`simVersion` zvyš při každé změně fyziky nebo tratě. Starý záznam s jinou verzí se nepřehrává a v žebříčku je v samostatné sezóně.

### 15.2 Duch

Při načtení se záznam přepočítá (12 tisíc kroků, jednotky ms) a uloží se stopa po 1/30 s. Duch je průsvitná silueta. Výběr: osobní rekord, Trenér (bot), první v žebříčku. Lokální rekord a jeho záznam v `localStorage`.

### 15.3 Žebříček (Go)

Klient volá přes adaptér `net/leaderboard.ts` (rozhraní `submit`, `top`, `replay`), aby šlo později přepojit na Arenu (Q3).

| Endpoint | |
|---|---|
| `POST /v1/runs` | `{discipline, mode, trackId, simVersion, timeMs, name, deviceId, replay}` → `{id, rank, rankCountry, pb}` |
| `GET /v1/top?discipline=&mode=&scope=world|country&limit=50` | pořadí, přezdívka, země, čas, datum |
| `GET /v1/runs/{id}/replay` | záznam pro ducha |

- Úložiště SQLite, schéma přes `golang-migrate`, dotazy `sqlc`. Jedna tabulka `runs`, index `(discipline, mode, sim_version, time_ms)`.
- Země z hlavičky `CF-IPCountry`. Žádné účty: přezdívka 3–16 znaků a náhodné `deviceId` z klienta. Žádné osobní údaje, žádné IP v databázi.
- Kontroly při příjmu: `simVersion` je aktuální; délka záznamu odpovídá času (±0,5 s); čas není pod 80 % času Trenéra; nejvýš 20 odeslání za hodinu z jedné adresy (v paměti); přezdívka přes jednoduchý filtr.
- Plné ověření přepočtem (M7, druhá část): příkaz `npm run verify` přehraje záznamy prvních 50 v každém žebříčku stejným jádrem a neplatné označí. Spouští se ručně nebo plánovačem na JODA.
- Nasazení: Docker Compose na JODA, Caddy, Cloudflare Tunnel, `sjezd-api.ol1n.com`. CORS jen pro doménu hry.

## 16. Referenční simulace a zlaté hodnoty

### 16.1 Zlaté běhy

`python3 plans/ref/sjezd_refsim.py --json` dá totéž, co je v `sjezd_golden.json`. Výpis je opakovatelný bajt po bajtu.

| Běh | Dojel | Čas [s] | Mezičasy [s] | Max [km/h] | Max G | Poznámka |
|---|---|---|---|---|---|---|
| `sjezd` | ano | 41,121 | 13,78 / 23,15 / 32,26 | 138,0 | 1,98 | skoky 39,8 m a 43,0 m |
| `sjezd_bez_predskoku` | ano | 41,575 | 13,89 / 23,40 / 32,54 | 133,6 | 1,95 | skoky 56,7 m a 64,4 m |
| `sjezd_bez_vajicka` | ano | 52,504 | 15,05 / 27,34 / 39,84 | 107,6 | 1,32 | |
| `sjezd_asistovany` | ano | 41,192 | 13,80 / 23,19 / 32,31 | 137,3 | 1,97 | bez stisku předskoku |
| `sjezd_bez_rizeni` | ne | — | | 130,2 | | síť na s = 335 m |
| `sjezd_bez_rizeni_asist` | ano | 52,563 | 15,07 / 27,38 / 39,90 | 107,5 | 1,34 | 0 minutých bran |
| `bob` | ano | 47,354 | 17,52 / 29,44 / 38,95 | 119,2 | 2,98 | 0 škrtnutí |
| `bob_bez_aero` | ano | 47,567 | | 118,1 | 2,91 | |
| `bob_bez_rizeni` | ne | — | | 114,0 | 3,97 | převrácení na s = 961 m |
| `bob_bez_rizeni_asist` | ano | 49,408 | | 112,8 | 3,27 | 1 škrtnutí |
| `skeleton` | ano | 48,213 | 17,73 / 29,87 / 39,63 | 116,9 | 3,14 | 0 škrtnutí |
| `skeleton_bez_aero` | ano | 48,413 | | 115,9 | 3,08 | |
| `skeleton_bez_rizeni` | ne | — | | 115,9 | 3,92 | převrácení na s = 963 m |
| `skeleton_bez_rizeni_asist` | ano | 49,346 | | 113,8 | 3,38 | 1 škrtnutí |
| `sane` | ano | 47,221 | 17,95 / 29,67 / 39,03 | 122,5 | 3,38 | 0 škrtnutí |
| `sane_bez_aero` | ano | 47,475 | | 121,2 | 3,28 | |
| `sane_bez_rizeni` | ne | — | | 93,4 | 2,55 | náraz na s = 564 m |
| `sane_bez_rizeni_asist` | ano | 50,025 | | 113,2 | 3,50 | 3 škrtnutí |

Co čísla říkají o hře: vajíčko dělá 11 s, předskok 0,45 s, aero poloha v korytě 0,2–0,25 s. Pořadí v korytě: saně, bob, skeleton.

Vstupy zlatých běhů (všechny se startem bota, definice v `run_all()` v refsim):

| Běh | Vstup | Pomůcky |
|---|---|---|
| `sjezd` | bot | žádné |
| `sjezd_bez_predskoku` | bot, akce nikdy | žádné |
| `sjezd_bez_vajicka` | bot, `cy = 0` | žádné |
| `sjezd_asistovany` | bot, akce nikdy | `clampSkid`, `autoPrejump`; `guide` vypnuté |
| `sjezd_bez_rizeni` | `cx = 0`, `cy = 1` | žádné |
| `sjezd_bez_rizeni_asist` | `cx = 0`, `cy = 0` | všechny tři |
| `bob`, `skeleton`, `sane` | bot, `aero = 1` | žádné |
| `*_bez_aero` | bot, `aero = 0` | žádné |
| `*_bez_rizeni` | `cx = 0`, `aero = 0` | žádné |
| `*_bez_rizeni_asist` | `cx = 0`, `aero = 0` | asistované tlumení |

**Tolerance TS implementace proti zlatým hodnotám:** čas ±0,02 s, mezičasy ±0,02 s, rychlost ±0,3 km/h, G ±0,03, délka skoku ±0,5 m, místo pádu ±5 m, stejný výsledek dojel / nedojel a stejný druh pádu. Zlaté časy jsou zaokrouhlené na celé kroky (bez dopočtu uvnitř kroku, kap. 9.1), test porovnává stejně.

### 16.2 Referenční jezdci

Přepiš 1:1 z refsim.

- **Sjezd (`ski_bot`).** Ideální stopa: středy bran spojené funkcí `smooth` mezi sousedy (plus body `(0, 0)` a cíl `u = 0`). Míří na bod stopy `La = clamp(0,8·v, 12, 35)` metrů vpředu, požadovaný kurz `atan2(ut − u, La)`, srovnání za 0,45 s, dopředná vazba na křivost osy v `s + 0,3·La`, kompenzace klopení. Vajíčko, když požadované boční zrychlení nepřesáhne 85 % jeho meze. Omezení na 92 % meze řezaného oblouku. Předskok 0,30 s před každou hranou.
- **Koryto (`sled_bot`).** Míří na rovnovážnou výšku stěny spočtenou pro bod `look` sekund vpředu, PD regulátor `cx = clamp(kp·(u_t − u) − kd·vu, −1, 1)`, stále v aero poloze.

| | `kp` | `kd` | `low` | `look` [s] |
|---|---|---|---|---|
| bob | 0,6 | 0,9 | 1,0 | 0,45 |
| skeleton | 0,6 | 1,8 | 1,0 | 0,80 |
| sane | 1,1 | 1,3 | 1,0 | 0,45 |

Bot je dobrý, ne dokonalý: řídí víc, než je nutné. Hráč ho má umět porazit.

## 17. Milníky

Každý milník končí nasazením na GitHub Pages a záznamem v `PROGRESS.md`.

### M0 — Šedá sjezdovka ⛔ STOP

- Kostra repa, CI, nasazení. `src/sim`: konstanty, TrackFrame, sjezdovka, fyzika lyžaře, start bota, bot.
- `npm run sim`, `npm run golden`: všech 6 běhů `sjezd*` v toleranci. Test determinismu (tři běhy, stejný otisk stavu).
- Šedý obraz: pás sjezdovky s plochým stínováním a pruhy po 10 m, brány jako barevné kvádry, sítě jako čáry. Kamera podle kap. 11 bez otřesu.
- Klávesnice. Ladicí HUD: čas, rychlost, G, tečka těžiště, příznak smyku, délka skoku. Ladicí panel (`lil-gui`) se všemi parametry z kap. 6.2 naživo. Restart R.
- **Hotovo, když:** zlaté testy projdou, 60 fps na desktopu, bot jede jako duch. **Pak STOP:** Ol1n odjede 10 jízd a řekne, jestli to v šedé baví a co je špatně na citu.

### M1 — Šedé koryto ⛔ STOP

- TrackFrame s `bank`, profil koryta, fyzika v korytě, tři sady parametrů, boti, start bota.
- Všech 12 běhů `bob*`, `skeleton*`, `sane*` v toleranci.
- Šedý mesh koryta s pruhy po 5 m a žebry stříšky jako čárami. Kamery tří disciplín. Výběr disciplíny v ladicím menu. Ladicí panel s parametry z kap. 8.3.
- `npm run plot` vykreslí půdorys obou tratí do SVG.
- **Hotovo, když:** zlaté testy projdou a obraz sedí s fyzikou (jezdec na stěně nevisí ve vzduchu ani není zabořený v ledu). **Pak STOP:** Ol1n zkusí všechny tři a potvrdí, že se řídí různě.

### M2 — Těžiště

- `input/`: gyro podle kap. 10.1 včetně povolení na iOS, kalibrace, citlivost; dotyková páčka; slučování zdrojů. Stránka `?gyrotest`.
- Tečka těžiště v HUD. Kamera reaguje na `cx`, `cy`. Kvantizace vstupu na int8 před simulací.
- **Hotovo, když:** Ol1n na telefonu dojede všechny čtyři disciplíny v Asistovaném režimu jen náklonem a znaménka sedí v obou orientacích.

### M3 — Jízda

- Stavový automat, startovní sekvence všech čtyř disciplín, brány a tresty, mezičasy, dopočet cílového času, dojezd, pády, oba režimy.
- Menu, nastavení, výsledky, lokální osobní rekord, i18n cs + en, výzva k otočení telefonu.
- **Hotovo, když:** jde odehrát celý okruh menu → start → jízda → výsledek → znovu ve všech osmi kombinacích disciplína × režim a restart trvá pod 0,5 s.

### M4 — Pocit

- Kamera naplno (FOV, otřes, komprese, ráz), části těla, částice, klidná kamera. Všechny zvukové vrstvy kromě vzorků.
- `npm run shots`: Playwright vyfotí 8 míst na každé trati do `docs/shots/`. Slouží k porovnání s referenčními snímky (kap. 19).
- **Hotovo, když:** Ol1n porovná dvojice snímek hry × reference a odsouhlasí výšku kamery, náklon a rychlostní dojem v každé disciplíně.

### M5 — Obraz

- Materiály sněhu a ledu, scenérie, stříšky, stromy, pozadí, brány, sítě, bannery, start a cíl. Dynamické rozlišení, rozpočty z kap. 13.4. Líné načítání druhé tratě.
- Textury: dokud Ol1n nedodá vybrané varianty (kap. 19), běží procedurální náhrady.
- **Hotovo, když:** rozpočty výkonu platí na referenčním telefonu a hra vypadá jako hotová věc, ne jako prototyp.

### M6 — Duch

- Záznam a přehrání, test shody (přehraný záznam dá stejný čas na krok přesně), duch osobního rekordu a Trenéra, sdílení výsledku.

### M7 — Žebříček

- `server/` podle kap. 15.3, nasazení na JODA, klient: odeslání, světový a národní žebříček, duch prvního. Pak `npm run verify`.
- **Hotovo, když:** čas z telefonu je do 2 s v žebříčku a hra bez připojení dál funguje.

### M8 — Ven

- PWA manifest a ikona, načítací obrazovka, stránka projektu na `olin.now` (Ol1nova pipeline), volitelně itch.io (Q6). Závěrečné ladění parametrů s Ol1nem a přegenerování zlatých hodnot.

## 18. Testy a postup

- `vitest`: zlaté běhy, determinismus, přehrání záznamu, profil koryta (spojitost `d`, `h` na hranicích), TrackFrame (délky úseků a výšky proti tabulkám v kap. 5 a 7, tolerance 0,1 m).
- CI na každý push: `npm test`, `npm run build`, `go test ./...` v `server/`.
- Postup: `plans/progress.yaml` a z něj generovaný `PROGRESS.md`, stejná pravidla jako v GTT. Položky velikosti S/M/L, „hotovo" jen s důkazem (test, odkaz na nasazení, snímek), stav „čeká na Ol1na", tempo v bodech za den. Žádné řádky kódu ani počty commitů.

## 19. Assety a reference

**Dodá Ol1n** (nic z toho neblokuje M0–M4):

- Referenční snímky do `reference/<disciplína>/` (v `.gitignore`): 8–10 snímků z jízd z pohledu jezdce pro každou disciplínu. Co na nich hledat: výška kamery, náklon obzoru v oblouku, co je vidět z těla, jak hustě míjí tyče a žebra, barva sněhu a ledu ve stínu.
- Textury z ComfyUI, každá ve 4+ variantách k výběru, dlaždicové: `snow_corduroy_normal` 1024, `snow_sparkle` 512, `ice_normal` 1024 (rýhy podél jízdy), `concrete` 1024, `roof_panel` 512, `net_orange` 512 s průhledností, `mountains_panorama` 4096×512.
- Bannery: loga appek a `olin.now`, PNG 1024×256.

**Pravidla:** jen vlastní nebo CC0 assety. Každý cizí soubor zapiš do `ASSETS.md` (zdroj, licence, odkaz).

## 20. Otevřené otázky

| # | Otázka | Výchozí volba |
|---|---|---|
| Q1 | Název hry a repa? Názvy tratí? | „Sjezd", Černá stěna, Kotlina |
| Q2 | Bob jako dvojbob, nebo monobob? | dvojbob |
| Q3 | Žebříček vlastní, nebo přes Mini-Games Arenu na olin.now? | vlastní `sjezd-api`, klient přes adaptér |
| Q4 | Má být gyro zapnuté hned při prvním spuštění na mobilu? | ano, s nabídkou dotyku, když hráč povolení odmítne |
| Q5 | Diváci a zvonce u cíle: vzorky CC0, nebo nic? | CC0 vzorky v M5 |
| Q6 | Kam kromě GitHub Pages? itch.io? Obal do storů? | jen GitHub Pages + stránka na olin.now |
| Q7 | Referenční telefon pro výkon? | Ol1nův telefon; spodní hranice iPhone 12 / Pixel 6a |
| Q8 | Vzhled: realistický, nebo stylizovaný low-poly? | čisté low-poly tvary s kvalitním sněhem a ledem |
| Q9 | Stabilizace na skeletonu a saních nechat, nebo vyhodit? | nechat, rozhodne se po M1 |
| Q10 | Přezdívka v žebříčku povinná? | výchozí „Host-1234", změna v nastavení |

## 21. Mimo rozsah (další přírůstky)

Každý z nich přijde jako samostatný plán-přírůstek:

- Reálný kopec: makro tvar sjezdovky z DEM přes `terrain-fetch`.
- Další tratě a disciplíny (super-G, obří slalom, čtyřbob, saně dvojic).
- Počasí a světlo: difuzní světlo, noční závod pod reflektory, sněžení.
- Závod proti duchům více hráčů najednou, denní výzva.
- Obal do storů a napojení na Ol1n Pass.
