#!/bin/sh -eu
# Обновить qmodmaster до нового тега upstream.
# Сейчас у upstream есть только тег v0.5.3-beta; общий скрипт ищет теги
# вида v<цифры и точки>, то есть первый настоящий релиз (v0.5.3 или
# новее). Когда он появится: в .gear/rules убрать «-beta» из правила tar,
# тогда скрипт сам поставит Version и Release alt1.
# Конкретный тег: ./update-sources.sh -t vX.Y.Z
# Подробности: ../update-upstream-git.sh и README-AFALINA.md.
# Запуск: ./update-sources.sh [-t ТЕГ] [-c]   (-c: ещё сборка и выкладка)
G="$(cd "$(dirname "$(readlink -f "$0")")" && pwd)"
exec "$G/../update-upstream-git.sh" -d "$G" -p v "$@"
