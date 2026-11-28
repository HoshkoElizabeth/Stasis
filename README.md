# Stasis

[![Build and test](https://github.com/HoshkoElizabeth/Stasis/actions/workflows/build.yml/badge.svg)](https://github.com/HoshkoElizabeth/Stasis/actions/workflows/build.yml)

Stasis — заморозь усе, що відволікає.

Крос-платформна система профільного керування цифровим середовищем
на основі обмеження ресурсів ОС (курсова робота).

## Структура

```
core/       Ядро: профілі, сесії, порти (інтерфейси), протокол обміну. Без системного коду.
platform/   Адаптери ОС. CMake збирає лише ті, що для поточної системи.
  common/   Спільне: робота з файлом hosts
  windows/  WinAPI: SuspendThread, ipconfig /flushdns
  linux/    POSIX: SIGSTOP/SIGCONT, /etc/hosts, resolvectl
storage/    База даних SQLite: профілі та історія сесій
service/    Служба (сервер) з правами адміністратора
ui/         Інтерфейс (клієнт) на Qt Widgets
tests/      Автоматичні тести ядра й логіки hosts
```

## Збірка

Qt 6, CMake, C++17. У Qt Creator: «Файл → Відкрити проєкт» → `CMakeLists.txt`.
