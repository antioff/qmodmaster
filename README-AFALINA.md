# qmodmaster: gear-репозиторий для AltLinux (p11)

Пакет `qmodmaster`: графический мастер Modbus RTU и TCP с монитором шины (виден весь обмен). Команда `qModMaster`, ярлык «QModMaster» в меню (Разработка). Для проверки устройств RS-485 через ОВЕН АС4, ОВЕН АС3-М и шлюзы Hi-Flying (HF2211, HF5111A, Elfin, PW21, PE11). Настройки и журнал: `~/.config/qModMaster`.

Upstream: https://github.com/elbarbas/QModMaster, лицензия GPL-3.0-or-later. Зеркало на GitHub: `antioff/qmodmaster` (публичный).

## Описание программы

### Что это и для чего

QModMaster это графический мастер Modbus RTU и TCP. Показывает регистры
таблицей, пишет значения и ведёт монитор шины: видно каждый запрос и ответ в
байтах. Удобен для наладки, когда надо смотреть на значения глазами. Для
скриптов и быстрых проверок есть `mbpoll`.

### Установка

От root:

```bash
apt-get update && apt-get install qmodmaster
```

Для портов `/dev/ttyUSB*` нужна группа `uucp` (потом войти в сеанс заново):

```bash
usermod -aG uucp ПОЛЬЗОВАТЕЛЬ
```

### Настройка

| Что | Где |
|---|---|
| настройки порта RTU и адреса TCP | в программе, меню Options |
| файл настроек | `~/.config/qModMaster/qModMaster.ini` |
| журнал | `~/.config/qModMaster/QModMaster.log` |
| подробность журнала | `LoggingLevel` в файле настроек, от 0 до 6, обычно 3 |
| руководство | `/usr/share/doc/qmodmaster-*/ManModbus` |

### Как пользоваться

1. Выбрать Modbus Mode: RTU или TCP.
2. В меню Options указать порт, скорость и чётность (RTU) либо адрес и порт 502
   (TCP).
3. Commands → Connect.
4. Указать адрес устройства (Slave Addr), функцию (Function Code), начало (Start
   Address) и количество.
5. Commands → Read / Write для одного чтения или Scan для опроса с периодом
   Scan Rate.
6. При ошибке открыть View → Bus Monitor: видно, ушёл ли запрос и пришёл ли
   ответ.

Набор настроек сохраняется через File → Save Session и открывается через Load
Session. Вид чисел (Dec, Hex, Bin, Float) меняет Data Format.

### Примеры

Прибор на RS-485, 9600 8N1, адрес 1, десять регистров хранения: режим RTU,
порт `/dev/ttyUSB0`, 9600, 8, 1, None; Slave Addr 1, функция Read Holding Registers
(0x03), начало 0, количество 10.

Тот же прибор через шлюз Ethernet: режим TCP, адрес шлюза, порт 502, Slave Addr 1.
Шлюз должен работать в режиме преобразования Modbus TCP в RTU, а не в
прозрачном.

Изменить значение: функция Write Single Register (0x06), ввести число, отправить.
Запись меняет настройки прибора сразу.

### Быстрые команды

```bash
qModMaster                                   # запуск
ls -l /dev/ttyUSB* /dev/ttyACM*              # какие порты есть
tail -f ~/.config/qModMaster/QModMaster.log  # журнал
rm ~/.config/qModMaster/qModMaster.ini       # вернуть настройки по умолчанию
```

| Признак | Что проверить |
|---|---|
| нет ответа (timeout) | A и B на линии, скорость, чётность, адрес |
| Illegal data address | регистра нет, проверьте начало (с 0 или с 1) |
| порт не открывается | группа `uucp`, не занят ли порт другой программой |

### Что проверено

25.12.2026, с системной libmodbus 3.1.10:

- в чистой p11 программа по TCP прочитала регистры с локального сервера Modbus,
  в View → Bus Monitor видны строки Tx и Rx с правильными байтами;
- тест `.gear/busmonitortap-test.c` (идёт в `%check`): чтение, 125 регистров,
  ответ с ошибкой, запись по TCP. RTU через псевдотерминал, ответ по частям и
  таймаут проверены этим же тестом на рабочей системе, в hasher псевдотерминалов нет.

Обмен с настоящим прибором по RS-485 не проверялся. Проверить на приборе: в Bus
Monitor видны Tx и Rx при чтении и записи; при неверном адресе виден Tx и таймаут
без Rx; ответ на 100 и более регистров показан целиком; Scan идёт без ошибок.

## Как устроен репозиторий

Это клон git upstream (remote `upstream`). Ветка `afalina` начинается с
тега upstream и добавляет только наши файлы:

| Путь | Что это |
|---|---|
| `.gear/rules` | правило `tar: v@version@:.`: архив дерева upstream по тегу |
| `.gear/qmodmaster.spec` | spec, подробности в комментариях |
| `.gear/qmodmaster-system-libmodbus.patch` | работа с системной libmodbus |
| `.gear/busmonitortap-test.c` | тест монитора шины для `%check` |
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

- **libmodbus**: системная 3.1.10 из p11 (та же, что у `mbpoll`), встроенная 3.1.4 удаляется в `%prep`. Авторы qModMaster вписали в свою копию вызовы монитора шины. В системной их нет, поэтому монитор сделан в самой программе, патч `.gear/qmodmaster-system-libmodbus.patch`, файлы `src/busmonitortap.{c,h}`: программа объявляет свои `read`, `write`, `send`, `recv`, вызывает через них функции libc и на время запроса Modbus копирует байты его порта или сокета в окно монитора. Сама библиотека не меняется. Адреса 248-255 разрешены штатным `MODBUS_QUIRK_MAX_SLAVE`.
- **QsLog** (`3rdparty/QsLog`): маленькая библиотека журнала, в p11 её нет.
- Qt 6 (base, 5compat) системные.

Особенность версии: у upstream пока только тег `v0.5.3-beta`, правило tar в `.gear/rules` содержит `-beta`, Release `alt0.N.beta`. Когда выйдет обычный релиз, убрать `-beta` из `.gear/rules` и запустить `./update-sources.sh`.

Правило: всегда системные библиотеки p11 вместо встроенных копий, где
можно; проверять при каждом обновлении пакета или ветки ALT.
