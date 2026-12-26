# SjezdUE

Test Unreal Enginu 5.9 na hře Sjezd: stejné jádro a tratě jako web (repo `Sjezd`), jiný obraz a zvuk.
Zadání: `plans/SJEZD_UNREAL_PLAN.md`, postup: `PROGRESS.md` (generovaný), herní specifikace: `Spec/SJEZD_PLAN.md`.

## Gate (před každým commitem)

```
go run ./Tools/sjezdue test
go test ./Tools/sjezdue
```

Bez nainstalovaného enginu `test` přeskočí `ue test` a řekne to.

## Jádro (`Source/SjezdSim`)

- Žádná hlavička enginu (jen `SjezdSimModule.cpp`). Žádná náhoda, čas, globální proměnné, alokace ve `step`.
- Pořadí operací ve `step` drž podle `Spec/ref/sjezd_refsim.py` řádek po řádku; přeskládání mění zaokrouhlení.
- Jména jako v refsim, ne styl Unrealu. `psi` osy je kladné vlevo, `psi` lyžaře vpravo; nespojuj je.
- Do `Spec/` a `Spec.gen.h` se nepíše. Fyzika a parametry se mění jen v repu `Sjezd`; nesrovnalost = issue tam.
- Převzetí nové specifikace: `spec sync --from <Sjezd>` → `spec gen` → `test`.

## Engine

- První `ue build` po změně `.uproject` trvá minuty, jinak do 15 s. `ue test` píše log do `run/ue-test.log`.
- Pluginy jsou vypnuté ve výchozím stavu; nový se zapíná v `SjezdUE.uproject`, jen pro editor, pokud ho hra nepotřebuje.
- `SjezdGame/Private`: `Gen` (sítě z jádra, čisté funkce), `Play` (jízda, session, kamera, vstup) a `Sound` (syntéza zvuku) bez objektů enginu, `View` (trať, HUD, hráč, snímky).
- Metry a centimetry převádí jen `SjezdUnits`.
- Změna materiálu (`Shaders/*.hlsl`) nebo geometrie: `ue build`, `ue bake`, `ue levels`. Změna světla: `ue build`, `ue levels`. Pak `ue shots` a snímky si prohlédnout.
- Rychlý náhled: `ue shots|bench|video --only cernastena` (do `run/look`). Focení obou stupňů smí běžet naráz, `ue bench` jen sám.
- TestFlight: `ue package --platform ios`, pak `ue testflight` (`--no-upload` jen podepíše). Klíče a profil bere z checkoutu Distribution (`distribution:` v `local.yaml`).
- Zjištěné pasti enginu: `docs/verdikt/overeni.md`.

## Ostatní

- Žádné shell skripty: nový úkon = nový podpříkaz `sjezdue`.
- Žádný ručně vyrobený asset: binární soubor v `Content/` má generátor a řádek v `Content/ASSETS.yaml`.
- MCP: jedno volání naráz, nic nad 60 s, výsledek pokusu zapsat zpět do kódu.
- Experimentální cesta: dva pokusy nebo 60 minut, pak náhradní cesta a zápis do `docs/verdikt/overeni.md`.
- Texty rozhraní jen v `Content/Texts/{cs,en}.json`.
- Podpisové údaje a cesta k enginu (`Tools/sjezdue/local.yaml`) nikdy do gitu.
- LFS: globální `core.hooksPath` nepustí `git lfs install`; nový klon: `git -c core.hooksPath="$PWD/.git/hooks" lfs install --local`.
