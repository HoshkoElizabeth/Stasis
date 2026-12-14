# Stasis

[![Build and test](https://github.com/HoshkoElizabeth/Stasis/actions/workflows/build.yml/badge.svg)](https://github.com/HoshkoElizabeth/Stasis/actions/workflows/build.yml)

> Кросплатформна система профільного користування комп'ютером: під час сесії в обраному середовищі зайві сайти блокуються для всіх браузерів, а зайві програми ставляться на паузу без закриття.

---

## Автор

- **ПІБ**: Гошко Єлизавета Валентинівна
- **Група**: ФеІ-36
- **Керівник**: Шувар Роман Ярославович, завідувач кафедри системного проєктування
- **Дата виконання**: I семестр 2026/2027 навчального року

---

## Загальна інформація

- **Тип проєкту**: настільний застосунок (клієнт + системна служба) для Windows і Linux
- **Мова програмування**: C++17
- **Фреймворки / Бібліотеки**: Qt 6 (Core, Network, Sql, Widgets, Test), SQLite, CMake, GitHub Actions

---

## Опис функціоналу

- Середовища («Навчання», «Робота» тощо) зі списком заблокованих сайтів і програм, що ставляться на паузу
- Блокування сайтів на рівні ОС через файл `hosts` (разом із `www.`, `m.` і відомими синонімами), блокування QUIC, розрив відкритих з'єднань браузерів
- Призупинення програм без закриття: `SuspendThread` у Windows, `SIGSTOP`/`SIGCONT` у Linux
- Сторож кожні 2 с: ставить на паузу програми, запущені під час сесії, і повертає видалені записи `hosts`
- Строгий режим: сесію не можна завершити раніше, вона продовжується після перезапуску
- Розклад (щотижневі й разові запуски) з перевіркою накладок
- Статистика: час у середовищах, карта активності за пів року, серії днів
- Відновлення після збою під час запуску служби

---

## Опис основних класів / файлів

| Клас / Файл | Призначення |
|---|---|
| `core/SessionManager` | вхід у середовище, вихід, сторож |
| `core/model/Schedule` | правила розкладу, пошук накладок |
| `core/UsageStats` | розрахунок статистики й серій |
| `core/protocol/Protocol` | формат повідомлень між клієнтом і службою |
| `core/ports/INetworkBlocker`, `IProcessController` | інтерфейси до ОС (шаблон «порти й адаптери») |
| `platform/common/HostsFile`, `HostsNetworkBlocker` | робота з файлом `hosts` |
| `platform/windows/*`, `platform/linux/*` | адаптери ОС: мережа й процеси |
| `storage/Database` | схема SQLite і міграції |
| `service/ServiceController` | служба: сервер, команди, таймери, відновлення |
| `ui/ServiceClient` | підключення клієнта до служби |
| `ui/pages/*` | сторінки Now, Spaces, Schedule, Stats |
| `tests/tst_*` | модульні та інтеграційні тести (Qt Test) |

---

## Встановлення та перший запуск

### 1. Встановлення інструментів

- Qt 6.4+ (компоненти Core, Network, Sql, Widgets, Test), CMake 3.19+, компілятор C++17
- **Windows**: Qt Online Installer → Qt (MinGW 64-bit) + Qt Creator
- **Linux (Fedora 44)**:

```bash
sudo dnf install gcc-c++ cmake ninja-build git qt6-qtbase-devel qt6-qtwayland mesa-libGL-devel
```

### 2. Клонування репозиторію

```bash
git clone https://github.com/HoshkoElizabeth/Stasis.git
cd Stasis
```

### 3. Збирання

- **Windows**: відкрити `CMakeLists.txt` у Qt Creator і зібрати (Ctrl+B)
- **Linux**:

```bash
cmake -B build -G Ninja
cmake --build build
```

### 4. Запуск

- **Windows**: запустити `stasis.exe` з теки `bin` у каталозі збирання → **Start service** → підтвердити запит UAC
- **Linux**: `./build/bin/stasis` → **Start service** → ввести пароль у вікні `pkexec`

### 5. Тести

```bash
ctest --test-dir build --output-on-failure
```

8 наборів, 57 тестових випадків. Після кожного push їх запускає GitHub Actions у Windows і Linux.

---

## API приклади

Клієнт і служба обмінюються рядками JSON через локальний канал `stasis-service` (опис — [`core/protocol/Protocol.h`](core/protocol/Protocol.h)).

**activate** — увійти в середовище:

```json
{ "id": 7, "cmd": "activate", "params": { "id": 2, "minutes": 25, "strict": false } }
```

**Response:**

```json
{ "id": 7, "ok": true, "data": { "active": true, "profileName": "Study", "blockedCount": 3, "pausedApps": 2 } }
```

**Помилка** (наприклад, у строгому режимі):

```json
{ "id": 8, "ok": false, "error": "Strict mode is on: 20 min left" }
```

Після кожної зміни служба розсилає всім клієнтам подію `{ "event": "state", "data": { ... } }`.

| Команда | Параметри | Дія |
|---|---|---|
| `ping`, `status` | – | перевірка зв'язку, поточний стан |
| `listProfiles`, `saveProfile`, `deleteProfile` | `profile` / `id` | середовища |
| `activate`, `stop` | `id`, `minutes`, `strict` | початок і завершення сесії |
| `listSchedules`, `saveSchedule`, `deleteSchedule` | `schedule` / `id` | правила розкладу |
| `agenda` | `from`, `to` | заплановані запуски (до 62 днів) |
| `stats` | `days` | статистика |

---

## Інструкція для користувача

1. **Spaces** (Ctrl+2):
   - `+ New space` (Ctrl+N) — нове середовище: назва, **Blocked sites**, **Paused apps** (`Add apps` — вибір зі списку встановлених і запущених програм)
   - `Save` — зберегти, `Delete` — видалити середовище
2. **Now** (Ctrl+1):
   - у реченні-налаштуванні вибрати середовище й тривалість (`No limit` або час); клік на «You can stop early.» вмикає строгий режим
   - `Start` (Ctrl+Enter) — почати сесію, `End session` — завершити
3. **Schedule** (Ctrl+3): `+ Plan` — щотижневий або разовий запуск (`Lock until it ends` — строгий режим, `Plan it` — зберегти); перемикач біля правила вмикає й вимикає його
4. **Stats** (Ctrl+4): час у середовищах, карта активності, серії, тижневий ритм

---

## Приклади / скриншоти

| Середовище | Заблокований сайт |
|---|---|
| ![Spaces](docs/screenshots/spaces.png) | ![Blocked](docs/screenshots/blocked.png) |
| **Призупинений Chrome** | **Статистика** |
| ![Paused](docs/screenshots/paused-chrome.png) | ![Stats](docs/screenshots/stats.png) |


---

## Проблеми і рішення

| Проблема | Рішення |
|---|---|
| «Service isn't running» | натиснути **Start service** і підтвердити права адміністратора |
| сайт не блокується | вимкнути в браузері DNS over HTTPS і VPN — вони оминають `hosts` |
| відео, відкрите до сесії, продовжує йти | перезавантажити вкладку: відкриті з'єднання з піддоменами відео не розриваються |

---

## Структура комітів

Один коміт — одна логічна зміна; повідомлення англійською. Перші коміти названо за дією (`Add core: ...`), пізніші — з префіксом частини системи:

```
platform: block www., m. and known alias hosts for each domain
ui: fit small screens and keep dial/telemetry labels inside bounds
```

---

## Використані джерела / література

- Документація Qt 6 — https://doc.qt.io/qt-6/
- Документація SQLite — https://www.sqlite.org/docs.html
- Документація CMake — https://cmake.org/documentation/
- Документація Win32 API (Process and Thread Functions) — https://learn.microsoft.com/windows/win32/procthread/
- man-сторінки Linux: signal(7), proc(5), hosts(5)
- A. Cockburn, «Hexagonal Architecture»
