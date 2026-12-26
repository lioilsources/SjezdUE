# SjezdUE

Sjezdová hra [Sjezd](https://github.com/lioilsources/Sjezd) v Unreal Engine 5.9. Test enginu: stejná fyzika a tratě, jiný obraz a zvuk.

Sjezdovka Černá stěna má plný obraz a zvuk (sníh, les, hory, sítě, sprška, vítr). Bob, skeleton a saně jdou odjet v šedé verzi.
Porovnání s webem: `docs/shots/porovnani.html`.

```
go run ./Tools/sjezdue ue build        # přeložit
go run ./Tools/sjezdue ue run Seda     # hrát
go run ./Tools/sjezdue ue test         # testy v enginu
go run ./Tools/sjezdue ue shots        # srovnávací snímky do docs/shots/ue
go run ./Tools/sjezdue ue bench        # osm jízd stisky kláves a časy snímků
```

Klávesy: mezerník start, ←/→ náklon, ↑/↓ postoj, `1`–`4` disciplína, `M` režim, `R` znovu, `G` duch, `C` klidná kamera, `T` kvalita, `F1` ladění, `Esc` pauza.

Jádro simulace jde spustit i bez enginu, stačí Go, clang a Python 3:

```
go run ./Tools/sjezdue sim golden      # 18 běhů proti zlatým hodnotám
go run ./Tools/sjezdue sim run bob     # jeden běh jako JSON
go run ./Tools/sjezdue test            # všechny testy
go run ./Tools/sjezdue doctor          # co na stroji chybí pro engine
```

Cesta k enginu: proměnná `SJEZDUE_ENGINE` nebo `engine: <cesta>` v `Tools/sjezdue/local.yaml`.
Postup prací: [PROGRESS.md](PROGRESS.md).
