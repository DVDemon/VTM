# VTM (Virtual Turing Machine)

Эмулятор машин Тьюринга с визуальным редактором диаграмм.

**Веб-версия (браузер):** [https://dvdemon.github.io/VTM/](https://dvdemon.github.io/VTM/) — редактор, проверка диаграммы, отладчик, обмен `.vmt.json` с десктопом; сборка из [`vmt-web/`](vmt-web/). Подробности — [`vmt-web/README.md`](vmt-web/README.md).

## Возможности

- **Адаптивный интерфейс Material 3** — светлая и тёмная темы, переключение без
  перезапуска, масштабируемые SVG-иконки и шрифты Roboto / Roboto Mono.
- **Редактор диаграмм машин Тьюринга** — инструменты Start, Write (λ), Finish,
  Move left/right, word-варианты, Copy, Link, Sub-machines, Delete и Pointer.
- **Аккуратная отрисовка связей** — линии выходят из правого порта машины,
  входят в левый порт, маршрутизируются в обход узлов и уже построенных
  соединений, скругляются и не накладываются друг на друга.
- **Навигация по диаграмме** — перетаскивание поля правой кнопкой мыши в любом
  инструменте или инструментом Pan, колесо мыши и pinch-жест — zoom
  относительно курсора, кнопка **Fit all** вписывает всю диаграмму.
- **Инспектор свойств** — мощность машины, алфавит, выбор подмашин и подсказки
  по инструментам; адаптивный side sheet / bottom sheet.
- **Отладчик** — пошаговое выполнение, пауза, продолжение и остановка; лента с
  редактируемыми ячейками и указателем головки; тесты упражнений.
- **Компилятор и проверка** — панель проблем с ошибками, подсветка проблемных
  узлов и переходов на диаграмме.
- **Упражнения** — встроенный набор заданий, отметки выполнения, описание на
  английском и русском.
- **Экспорт** — нотация «четвёрок» с настройками символов и предпросмотром,
  PlantUML, PNG.
- **Проекты** — сохранение и загрузка `.jdtp` / `.vmt.json`, недавние проекты.
- **Сборка** — динамическая и статическая линковка Qt 6.12.1; Windows, macOS,
  Linux, Android, iOS.
- **Веб-клиент** ([`vmt-web/`](vmt-web/)) — React/Vite SPA на
  [GitHub Pages](https://dvdemon.github.io/VTM/): редактор, проверка, отладчик,
  светлая/тёмная тема, иконки узлов и панелей.

## Скриншоты и описание функционала

### Новый проект

Экран создания проекта: имя, расположение с выбором папки, алфавит и
проверка ввода. Алфавит можно задать готовым пресетом (Binary, Ternary,
Octal, Decimal, Hex, Full 80 symbols) или ввести вручную; ниже показывается
предпросмотр символов. Кнопка **Create project** активируется только после
корректного заполнения имени, пути и алфавита.

![Экран нового проекта](docs/screenshots/01-new-project.png)

### Редактор диаграммы

Редактор с простой машиной `Start → Move right → Finish`. Слева — группы
инструментов View / Create / Link / Delete, в центре — canvas с сеткой,
машинами и связями, справа — инспектор свойств. Активный инструмент и его
подсказка показываются в палитре и нижней статусной строке. Для диаграммы
поддержаны масштабирование (ползунок, колесо мыши, pinch), Fit all и
перемещение поля.

![Редактор диаграммы](docs/screenshots/02-editor-diagram.png)

### Отладчик

Экран Debug: диаграмма с текущим состоянием машины, транспортные кнопки
Run/Step/Pause/Stop в верхней панели, лента с ячейками и указателем головки
внизу. В режиме упражнений дополнительно появляется панель тестов с
результатами выполнения.

![Экран отладчика](docs/screenshots/03-debug.png)

### Экспорт в «четвёрки»

Экран экспорта в нотацию 4th: настройки разделителя, левой/правой границ,
стоп-символа и кавычек слева, моноширинный предпросмотр результата справа.
Доступны **Export** и **Copy**, а также раскрываемый блок информации о
генерации.

![Экран экспорта в четвёрки](docs/screenshots/04-export-4th.png)

## Зависимости

| Компонент | Версия |
|-----------|--------|
| C++ | 17 |
| Qt | 6.12.1 (`Core`, `Gui`, `Widgets`, `Svg`; `Test` для тестов) |
| CMake | 3.16+ (для сборки через CMake) |
| Компилятор | Clang / GCC / MSVC с поддержкой C++17 |

Сборка в репозитории проверена на **Qt 6.12.1** (macOS, arm64). Для `Svg`
используется модуль Qt Svg; в статическом варианте он собирается вместе с
`qtbase` (см. варианты сборки ниже).

## Структура проекта

```
VTM/
├── CMakeLists.txt              # Корневой CMake-проект (VTM + тесты)
├── README.md
├── vmt-web/                    # Веб-клиент (Vite + React); https://dvdemon.github.io/VTM/
├── .github/workflows/          # CI: vmt-web (Pages), desktop-qt612 (macOS + Windows)
├── documentation/              # Спецификация, ADR, Structurizr
├── docs/                       # Документация и скриншоты
├── tests/                      # Unit-тесты (Qt Test)
│   ├── CMakeLists.txt
│   ├── serialization/
│   │   └── test_machine_serialization.cpp
│   └── pathfinder/
│       └── test_pathfinder.cpp
└── VirtualTuringMachine/       # Исходный код приложения
    ├── VirtualTuringMachine.pro # Сборка через qmake / Qt Creator
    ├── CMakeLists.txt          # Библиотека vtm_core + исполняемый файл VTM
    ├── main.cpp                # Точка входа
    ├── mainwindow.*            # Главное окно
    ├── configuration.*         # Настройки и недавние проекты
    ├── form*.cpp/.h/.ui        # Экраны UI (редактор, отладчик, …)
    ├── uistate*.h              # Состояния интерфейса (state machine UI)
    ├── vmtproject.*            # Модель проекта
    ├── VMTSerializer.*         # Сериализация/десериализация проекта
    ├── resources.qrc           # Ресурсы (иконки, конфиги)
    ├── config/
    │   └── exercises.xml       # Упражнения (встроенный ресурс)
    ├── interfaces/             # Абстрактные интерфейсы ядра
    ├── vmtmachines/            # Типы машин Тьюринга
    ├── vmtactions/             # Действия на диаграмме (создание, связи, …)
    ├── vmtexport4th/           # Экспорт в «четвёрки»
    ├── android-sources/        # Манифест для Android-сборки
    └── Resources/              # Иконка приложения (macOS)
```

## Сборка

Поддерживаются два варианта сборки:

| Вариант | Qt | Результат |
|---|---|---|
| **Динамическая** | установленный Qt 6.12.1 (`Core`, `Gui`, `Widgets`, `Svg`, `Test`) | `build/VirtualTuringMachine/VTM.app`; Qt подключается как frameworks |
| **Статическая** | отдельный Qt 6.12.1, собранный из исходников (`qtbase` + `qtsvg`) | `build-static/VirtualTuringMachine/VTM.app`; независимый от установленного Qt бандл |

### Qt Creator

1. Откройте корневой `CMakeLists.txt`.
2. Выберите kit **Qt 6.12.1 for macOS**.
3. Для динамической сборки используйте каталог `build`, для статической — `build-static` и укажите `CMAKE_PREFIX_PATH=$HOME/Qt/6.12.1/macos-static`.
4. **Сборка → Собрать** (⌘B).

Каталоги сборки (`build*`) в git не попадают.

### qmake (командная строка)

Проект `.pro` синхронизирован с CMake-версией и подключает Qt Svg:

```bash
export PATH="$HOME/Qt/6.12.1/macos/bin:$PATH"
cd VirtualTuringMachine
qmake VirtualTuringMachine.pro CONFIG+=release
make -j$(sysctl -n hw.ncpu)
```

Результат: `VirtualTuringMachine/VirtualTuringMachine.app`.

### Вариант 1. Динамическая сборка (CMake, Qt 6.12.1)

Использует установленный Qt с динамическими frameworks. Подходит для разработки
и локального запуска; для переноса `.app` на другой Mac нужен `macdeployqt`,
чтобы упаковать frameworks и плагины внутрь бандла.

```bash
export QTDIR="$HOME/Qt/6.12.1/macos"

cmake -B build -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH="$QTDIR"
cmake --build build -j"$(sysctl -n hw.ncpu)"
ctest --test-dir build --output-on-failure
```

Результат: `build/VirtualTuringMachine/VTM.app` (цель `VTM`, ядро — внутренняя
статическая библиотека `vtm_core`, но сам Qt подключён динамически).

Если `CMAKE_PREFIX_PATH` не задан, CMake на macOS сам ищет свежий Qt в
`~/Qt/6.*/macos`; для воспроизводимости лучше задавать путь явно.

Опции CMake:

| Опция | По умолчанию | Описание |
|-------|--------------|----------|
| `BUILD_TESTS` | `ON` | Собирать unit-тесты в `tests/` |

Отключить тесты:

```bash
cmake -B build -DBUILD_TESTS=OFF
```

### Вариант 2. Статическая сборка Qt 6 (macOS)

Установленный Qt-дистрибутив содержит только динамические frameworks, поэтому
для статической линковки нужен отдельный статический Qt, собранный из
исходников. Приложению нужны модули `Core`, `Gui`, `Widgets`, `Svg` (векторные
иконки) и `Test` (тесты), поэтому собираются `qtbase` и `qtsvg`.

```bash
# Исходники и сборка вне исходного дерева проекта
mkdir -p ~/Qt/src && cd ~/Qt/src
curl -LO https://download.qt.io/official_releases/qt/6.12/6.12.1/submodules/qtbase-everywhere-src-6.12.1.tar.xz
tar -xf qtbase-everywhere-src-6.12.1.tar.xz

mkdir -p ~/Qt/build-qtbase-6.12.1-static && cd ~/Qt/build-qtbase-6.12.1-static
~/Qt/src/qtbase-everywhere-src-6.12.1/configure \
  -static -release -no-framework \
  -prefix "$HOME/Qt/6.12.1/macos-static" \
  -nomake examples -nomake tests \
  -platform macx-clang \
  CMAKE_OSX_ARCHITECTURES=arm64 \
  CMAKE_OSX_DEPLOYMENT_TARGET=14.4
cmake --build . --parallel "$(sysctl -n hw.ncpu)"
cmake --install .

# Дополнительный модуль Qt Svg (нужен для SVG-иконок)
cd ~/Qt/src
curl -LO https://download.qt.io/official_releases/qt/6.12/6.12.1/submodules/qtsvg-everywhere-src-6.12.1.tar.xz
tar -xf qtsvg-everywhere-src-6.12.1.tar.xz
mkdir -p ~/Qt/build-qtsvg-6.12.1-static && cd ~/Qt/build-qtsvg-6.12.1-static
~/Qt/6.12.1/macos-static/bin/qt-configure-module \
  ~/Qt/src/qtsvg-everywhere-src-6.12.1 -- \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_ARCHITECTURES=arm64 \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=14.4
cmake --build . --parallel "$(sysctl -n hw.ncpu)"
cmake --install .
```

Сборка проекта со статическим Qt (обязательно отдельная директория):

```bash
cmake -B build-static -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH="$HOME/Qt/6.12.1/macos-static" \
  -DCMAKE_OSX_ARCHITECTURES=arm64 \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=14.4
cmake --build build-static -j"$(sysctl -n hw.ncpu)"
ctest --test-dir build-static --output-on-failure
```

В статической сборке CMake явно импортирует плагины `cocoa`, `macstyle`, GIF,
ICO, SVG и SVG-icon для приложения и `offscreen` для теста сериализации. Результат:
`build-static/VirtualTuringMachine/VTM.app`; проверка отсутствия динамического
Qt — `otool -L build-static/VirtualTuringMachine/VTM.app/Contents/MacOS/VTM | grep -i qt`
(вывод должен быть пустым).

Для запуска тестов без GUI используйте `QT_QPA_PLATFORM=offscreen`.

## Тесты

Тесты используют **Qt Test** и библиотеку `vtm_core`.

| Тест | Что проверяет |
|------|----------------|
| `test_machine_serialization` | Round-trip сериализации диаграммы (узлы, переходы, координаты) |
| `test_pathfinder` | Построение путей переходов: обход узлов, разделение путей на диаграммах с разным числом элементов |

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Debug -DBUILD_TESTS=ON
cmake --build build --target test_machine_serialization test_pathfinder

# Запуск напрямую (headless на macOS)
QT_QPA_PLATFORM=offscreen ./build/tests/test_machine_serialization
QT_QPA_PLATFORM=offscreen ./build/tests/test_pathfinder

# Или через CTest
cd build && ctest -R "test_machine_serialization|test_pathfinder" --output-on-failure
```

`test_pathfinder` моделирует редактор: узлы — прямоугольные препятствия, уже построенные переходы — дополнительные «стены». Для цепочек из 3–7 узлов и сеток проверяется, что каждый новый путь не проходит через промежуточные узлы и не пересекается с ранее построенными (кроме общих точек подключения).

## Формат проекта (`.jdtp`)

Файл проекта — бинарный поток `QDataStream`:

1. Алфавит (строка UTF-8)
2. Число машин верхнего уровня
3. Для каждой машины — дерево узлов и переходов

**Узлы (формат v2, текущий):** маркер `-1`, затем `center`, `size`, `power`. Координаты сохраняются в каноническом виде, без пересчёта через `Update()` при загрузке.

**Узлы (формат v1, legacy):** `bounds` + `size` + `power`. Старые проекты по-прежнему открываются; границы восстанавливаются из файла без сдвига.

**Переходы:** геометрия и условия читаются до привязки к узлам; связи восстанавливаются без вызова pathfinder на этапе десериализации.

## Сборка и релизы на GitHub (macOS / Windows)

Workflow [`.github/workflows/desktop-qt612.yml`](.github/workflows/desktop-qt612.yml):

Для установки Qt 6.12.1 используется `install-qt-action@v4.5.0` с закреплённым
коммитом `aqtinstall`, поддерживающим новый формат репозитория Qt 6.12
(версия `aqtinstall 3.3.0` из PyPI его ещё не поддерживает).

| Событие | Результат |
|---------|-----------|
| Push / PR в `main` (изменения в `VirtualTuringMachine/`) | Параллельная сборка **macOS** и **Windows** (Qt **6.12.1**), zip в артефактах Actions |
| Push тега `v*` (например `v1.0.0`) | [GitHub Release](https://github.com/DVDemon/VTM/releases) с zip в блоке **Assets** (macOS + Windows) |

Локально опубликовать релиз со ссылками на сборки:

```bash
git tag v1.0.0
git push origin v1.0.0
```

После успешного workflow откройте **Releases** → выберите тег → внизу **Assets** будут `VTM-…-macOS-….zip` и `VTM-…-Windows-….zip` (прямые ссылки на скачивание).

**Если в релизе только «Source code» / пустые Assets:** тег, скорее всего, создан **вручную** на старом коммите **до** появления workflow сборки. Тег `v1.0.0` сейчас указывает на `23a31d1`, а CI для desktop — на более новых коммитах. Варианты:

1. **Новый тег на актуальном `main`** (рекомендуется):
   ```bash
   git pull
   git tag v1.0.1
   git push origin v1.0.1
   ```
2. **Дозалить сборки в существующий [v1.0.0](https://github.com/DVDemon/VTM/releases/tag/v1.0.0):** Actions → **Desktop (Qt 6.12.1)** → **Run workflow** → включить **publish_release**, указать **release_tag** `v1.0.0` (соберёт текущий `main` и загрузит zip в этот релиз).
3. **Пересоздать тег** (если релиз можно удалить): удалить тег/релиз на GitHub, затем `git tag v1.0.0` на HEAD и `git push origin v1.0.0`.

Артефакты:

| Платформа | Архив | Содержимое |
|-----------|--------|------------|
| macOS | `VTM-<version>-macOS-Qt6.12.1.zip` | `VTM.app` (`macdeployqt`) |
| Windows | `VTM-<version>-Windows-Qt6.12.1-x64.zip` | `VTM.exe` + Qt DLL (`windeployqt`) |

macOS: Qt **6.12.1** (`clang_64`, deployment target 14.4); Windows: Qt **6.12.1** (**MSVC 2022 64-bit**), runner `windows-latest`.

Скачать сборку без тега: **Actions** → **Desktop (Qt 6.12.1)** → артефакты `VTM-macos-qt612` / `VTM-windows-qt612-x64`.

## Запуск

### macOS

После сборки через **qmake**:

```bash
open VirtualTuringMachine/VirtualTuringMachine.app
```

После сборки через **CMake**:

```bash
open build/VirtualTuringMachine/VTM.app
```

Или из Qt Creator: **Запуск** (⌘R).

### Linux / Windows

Запустите собранный исполняемый файл из каталога сборки (`.exe` / бинарник без `.app`).

## Переменные окружения

| Переменная | Назначение |
|------------|------------|
| `QTDIR` | Путь к установке Qt (для CMake и qmake) |
| `PATH` | Добавьте `$QTDIR/bin` для вызова `qmake` из терминала |
| `QT_QPA_PLATFORM` | `offscreen` — для запуска тестов без GUI (macOS/Linux) |

Пример для Qt 6.12.1 на macOS:

```bash
export QTDIR="$HOME/Qt/6.12.1/macos"
export PATH="$QTDIR/bin:$PATH"
```
