# Этап 1 — перенос WAV DSL Processor

## Аудит и выбор переноса

- **А2, чистый репозиторий.** Снимок взят из `oop` на коммите `8ac1961`. Проект был переименован из `lab2` в `lab2_sound_processor` коммитом `5c9caf5`. На момент аудита локальная ссылка `origin/master` содержала то же дерево проекта. В локальных ссылках найдено 102 коммита, затрагивающих старый или новый путь, включая промежуточные `little updates`, `little changes` и `other fix with checking token before`. Тяжёлых Git-объектов не найдено. Крупнейший blob занимает 19 129 байт. История исключена из переноса из-за качества промежуточных коммитов.
- **Б1, автономная сборка.** Корневой CMake проекта `oop` включает три учебных подпроекта. WAV-процессор содержит собственные `project()`, настройки C++23, поиск GoogleTest и подключение каталогов `src` и `tests`. Относительные включения в исходниках и тестах ведут в пределах проекта. Общие заголовки, данные и файлы сборки из `oop` не требуются.
- **Файлы.** Исходный снимок содержит 87 отслеживаемых файлов. В локальной рабочей копии дополнительно находились `.vscode/{c_cpp_properties,launch,settings,tasks}.json`, входные `media/{Smoke,Alive}.wav` и четыре результата тестов `Mixed.wav`, `SmokeWithInsert.wav`, `mediaUltraBass.wav`, `multyEffects.wav` в `tests/tests_data/wav_lib/`. Весь локальный каталог аудио занимал около 251 МиБ. Источник, IDE-файлы и результаты в `oop` сохранены.
- **Учебные следы.** В корневом README `oop` остались ссылки на структуру курса. В перенесённом README удалено «Lab 2» из заголовка. В CMake и сообщениях CLI учебных имён не найдено, поэтому имена целей и команд сохранились. В снимке не обнаружено файлов методички, номеров вариантов или имён преподавателей. Очистка кода затронула только комментарии.

## Сборка

```bash
cmake -S . -B build
cmake --build build -j 4
ctest --test-dir build --output-on-failure
```

CMake создаёт `build/bin/sound_processor` и `build/bin/sound_processor_tests`. Внутренние библиотечные цели — `cmd_parser`, `command_executor`, `file_executor`, `file_parser`, `interpreter`, `tokenizer`, `tree_interpreter`, `wav_lib`. Внешняя зависимость — GoogleTest. Минимум CMake поднят с 3.10 до 3.20, как у сборки в корне `oop`. Эта версия задаёт C++23 и поддерживает используемые импортируемые цели GoogleTest.

Проверено на CMake 4.4.3, GCC 16.2.1 и GoogleTest 1.18.0. Сборка прошла без доступа к файлам родительского проекта. В чистом снимке прошли 16 из 21 тестов, ещё пять требуют входные файлы `Smoke.wav` и `Alive.wav`. С этими двумя локальными файлами прошли все 21 тест и полный `examples/workflow_demo.sh`, включая оба DSL-сценария. У CLI и DSL получились выходные WAV с ожидаемой длительностью. Входные WAV и результаты проверок не входят в коммит.

## Архитектура

- **Лексер** (`src/libs/file_parser/tokenizer/`) написан на C. Он читает текст, отслеживает вложенность по отступам и выдаёт токены `INDENT`, `DEDENT` и `NEWLINE` вместе с идентификаторами, литералами и знаками.
- **Парсер** (`src/libs/file_parser/`) написан на C++ и строит AST рекурсивным спуском. Поддерживаются присваивания, отдельные вызовы функций и методов, вложенные блоки `if/else` с вызовом предиката в условии, числовые, строковые и логические литералы. В аргументах вызовов можно использовать переменные. Список токенов шире грамматики, которую реализует парсер.
- **Интерпретатор** (`src/interpreter/`) обходит AST, хранит переменные в таблице и вызывает встроенные функции `open_wav`, `create_wav`, `time`, `print` и предикат `exists`. Методы WAV-объектов `get_interval`, `write_interval` и `set_effect` связывают DSL с аудиодвижком.
- **Аудиодвижок** (`src/libs/wav/`) открывает, создаёт и записывает RIFF/WAV PCM, выделяет интервалы, записывает их с наложением или вставкой и дополняет промежутки тишиной. Реализованы `normal`, `bass`, `hach_lada`, `raise_high` и искажение. Для искажения DSL использует `distorsion`, а CLI — `distortion`.
- **CLI** (`src/command_executor/`) предоставляет команды `help`, `info`, `create`, `mix`, `effect` и `config`. Команда `config` передаёт скрипт через `file_executor` парсеру и интерпретатору.

## Вопросы для этапа 2

- Сделать WAV-фикстуры воспроизводимыми в чистом клоне. Тесты и примеры обращаются к фиксированным относительным путям, CTest запускает тесты из исходного каталога `tests/`, туда же записываются артефакты. Рассмотреть генерацию PCM-фикстур и временный рабочий каталог.
- Сверить `grammar.gram` и Python-примеры в `language_syntax/` с фактической грамматикой в `parser_rules.cpp`. В частности, файл грамматики описывает правую часть присваивания уже, чем поддерживает парсер.
- Зафиксировать ожидаемое поведение при присваивании результата вызова, который возвращает `nullptr`. Сейчас в `executeAssign` создаётся исключение без `throw`.
- Определить совместимость имён `distortion` и `distorsion` для CLI и DSL перед любым переименованием.
- Заменить `<NEW_REPO_URL>` в исходном README после появления адреса нового репозитория. В имеющемся снимке `origin/master` прежний путь `lab2` уже отсутствует из-за переименования, файл с пометкой расположен по текущему пути `lab2_sound_processor/README.md`.

## Дерево файлов

```text
wav-dsl-processor/
├── .gitignore
├── CMakeLists.txt
├── HANDOFF.md
├── README.md
├── examples/
│   ├── README.md
│   ├── apply_effects.dsl
│   ├── mix_audio.dsl
│   └── workflow_demo.sh
├── grammar.gram
├── language_syntax/
│   ├── examples.py
│   └── interface.py
├── src/
│   ├── CMakeLists.txt
│   ├── command_executor/
│   │   ├── CMakeLists.txt
│   │   ├── cmd_commands.cpp
│   │   ├── cmd_commands.hpp
│   │   ├── commands_impl.cpp
│   │   ├── commands_impl.hpp
│   │   └── executor.cpp
│   ├── file_executor/
│   │   ├── CMakeLists.txt
│   │   └── file_executor.cpp
│   ├── include/
│   │   ├── command_executor.hpp
│   │   ├── file_executor.hpp
│   │   └── interpreter.hpp
│   ├── interpreter/
│   │   ├── CMakeLists.txt
│   │   ├── interpreter.cpp
│   │   └── tree_interpreter/
│   │       ├── CMakeLists.txt
│   │       ├── base_calls/
│   │       │   ├── base_calls.hpp
│   │       │   ├── func_calls.cpp
│   │       │   └── predicates.cpp
│   │       ├── core/
│   │       │   ├── exceptions.hpp
│   │       │   ├── types.cpp
│   │       │   ├── types.hpp
│   │       │   ├── utils.cpp
│   │       │   └── utils.hpp
│   │       ├── rules.cpp
│   │       ├── tree_interpreter.cpp
│   │       └── tree_interpreter.hpp
│   ├── libs/
│   │   ├── CMakeLists.txt
│   │   ├── cmd_parser/
│   │   │   ├── CMakeLists.txt
│   │   │   ├── cmd_parser.cpp
│   │   │   └── cmd_parser.hpp
│   │   ├── file_parser/
│   │   │   ├── CMakeLists.txt
│   │   │   ├── parser.cpp
│   │   │   ├── parser.hpp
│   │   │   ├── parser_exceptions.hpp
│   │   │   ├── parser_rules.cpp
│   │   │   ├── tokenizer/
│   │   │   │   ├── CMakeLists.txt
│   │   │   │   ├── syntax_errors.h
│   │   │   │   ├── tokenizer_api.c
│   │   │   │   ├── tokenizer_api.h
│   │   │   │   └── tokenizer_objects/
│   │   │   │       ├── syntax_errors.c
│   │   │   │       ├── token.h
│   │   │   │       ├── token_buffer.c
│   │   │   │       ├── token_buffer.h
│   │   │   │       ├── tokenizer.c
│   │   │   │       └── tokenizer.h
│   │   │   └── types.hpp
│   │   └── wav/
│   │       ├── CMakeLists.txt
│   │       ├── internal/
│   │       │   ├── config.hpp
│   │       │   ├── exceptions.hpp
│   │       │   ├── sample_reader.cpp
│   │       │   ├── sample_reader.hpp
│   │       │   ├── sound_effects/
│   │       │   │   ├── effects.cpp
│   │       │   │   └── effects.hpp
│   │       │   ├── types.hpp
│   │       │   ├── wav_utils.cpp
│   │       │   └── wav_utils.hpp
│   │       ├── wav.hpp
│   │       ├── wav_file.cpp
│   │       ├── wav_file.hpp
│   │       └── wav_reader.cpp
│   └── main.cpp
└── tests/
    ├── CMakeLists.txt
    ├── cmd_commands_tests.cpp
    ├── cmd_parser_tests.cpp
    ├── file_parser_tests.cpp
    ├── main.cpp
    ├── test_paths.hpp
    ├── tests_data/
    │   └── file_parser/
    │       ├── all_types_args.txt
    │       ├── func_and_method.txt
    │       ├── if_block.txt
    │       ├── if_else_block.txt
    │       ├── invalid_scripts/
    │       │   ├── args_missing.txt
    │       │   ├── assign_missing.txt
    │       │   ├── else_wrong_indent.txt
    │       │   └── if_missing_block.txt
    │       ├── recursive_if_block.txt
    │       └── simple_assign.txt
    └── wav_tests.cpp
```
