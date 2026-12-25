# SjezdUE

Sjezdová hra [Sjezd](https://github.com/lioilsources/Sjezd) v Unreal Engine 5.9. Test enginu: stejná fyzika a tratě, jiný obraz a zvuk.

Hotové je zatím jádro simulace v čistém C++. Jde spustit bez enginu, stačí Go, clang a Python 3:

```
go run ./Tools/sjezdue sim golden      # 18 běhů proti zlatým hodnotám
go run ./Tools/sjezdue sim run bob     # jeden běh jako JSON
go run ./Tools/sjezdue test            # všechny testy
go run ./Tools/sjezdue doctor          # co na stroji chybí pro engine
```

Cesta k enginu: proměnná `SJEZDUE_ENGINE` nebo `engine: <cesta>` v `Tools/sjezdue/local.yaml`.
Postup prací: [PROGRESS.md](PROGRESS.md).
