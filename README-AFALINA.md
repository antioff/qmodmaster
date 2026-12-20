# qmodmaster: gear-репозиторий для AltLinux (p11)

Пакет `qmodmaster`: графический мастер Modbus RTU и TCP с монитором шины (виден весь обмен). Команда `qModMaster`, ярлык «QModMaster» в меню (Разработка). Для проверки устройств RS-485 через ОВЕН АС4, ОВЕН АС3-М и шлюзы Hi-Flying (HF2211, HF5111A, Elfin, PW21, PE11). Настройки и журнал: `~/.config/qModMaster`.

Upstream: https://github.com/elbarbas/QModMaster, лицензия GPL-3.0-or-later. Зеркало на GitHub: `antioff/qmodmaster` (публичный).

## Как устроен репозиторий

Это клон git upstream (remote `upstream`). Ветка `afalina` начинается с
тега upstream и добавляет только наши файлы:

| Путь | Что это |
|---|---|
| `.gear/rules` | правило `tar: v@version@:.`: архив дерева upstream по тегу |
| `.gear/qmodmaster.spec` | spec, подробности в комментариях |
| `.gear/tags/` | список тегов upstream для gear (`gear-store-tags -a`) |
| `update-sources.sh` | обновление до нового тега upstream |
| `README-AFALINA.md` | этот файл |

## Сборка и выкладка

```bash
~/aflinux/git/RPM/build-gear.sh qmodmaster
```

Собирает закоммиченное состояние в hasher `~/hasher_p11`, кладёт rpm в
`~/aflinux/repo/x86_64/RPMS.aflinux`, src.rpm в `~/aflinux/repo/srpm`,
пересобирает индексы и пушит ветки и теги на GitHub. Проба без коммита:
`COMMIT=1 ~/aflinux/git/RPM/build-gear.sh qmodmaster`.

## Обновление

Автоматически:

```bash
cd ~/aflinux/git/RPM/qmodmaster
./update-sources.sh        # только слить новый тег, поправить spec, тег gear
./update-sources.sh -c     # то же и сразу сборка с выкладкой
```

Скрипт (общий `../update-upstream-git.sh`) берёт теги из remote
`upstream`, находит новейший тег `v<версия>`, сливает его в
`afalina`, ставит `Version`, `Release: alt1`, запись changelog,
обновляет `.gear/tags`, делает коммит и тег `<Version>-<Release>`.

Вручную:

```bash
git fetch --tags upstream
git merge --no-ff vНОВАЯ_ВЕРСИЯ
# в .gear/qmodmaster.spec: Version, Release: alt1
add_changelog -e "- New version НОВАЯ_ВЕРСИЯ." .gear/qmodmaster.spec
gear-store-tags -a
git add -A && gear-commit --no-edit && gear-create-tag
~/aflinux/git/RPM/build-gear.sh qmodmaster
```

Правка только упаковки (spec) при той же версии: `Release` +1
(alt2, alt3 ...), `add_changelog`, коммит, `gear-create-tag`, сборка.

## Что встроено и почему

- **libmodbus 3.1.4** (`3rdparty/libmodbus`): оставлена встроенная. В ней правки upstream для монитора шины (вызовы `busMonitorRawRequestData` и `busMonitorRawResponseData` в `modbus.c`); с системной libmodbus 3.1.10 монитор шины работать не будет. При обновлении проверить, не перешёл ли upstream на штатные хуки libmodbus.
- **QsLog** (`3rdparty/QsLog`): маленькая библиотека журнала, в p11 её нет.
- Qt 6 (base, 5compat) системные.

Особенность версии: у upstream пока только тег `v0.5.3-beta`, правило tar в `.gear/rules` содержит `-beta`, Release `alt0.N.beta`. Когда выйдет обычный релиз, убрать `-beta` из `.gear/rules` и запустить `./update-sources.sh`.

Правило: всегда системные библиотеки p11 вместо встроенных копий, где
можно; проверять при каждом обновлении пакета или ветки ALT.
