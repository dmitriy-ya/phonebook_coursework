# phonebook_coursework
Курсовая работа по ООП на C++ - Телефонная книга

Выполнил: Якушонок Дмитрий

Группа: 5130203/50201

## Консольная версия

Все команды выполняются из корня проекта, где находится `CMakeLists.txt`. Для консольной версии нужны CMake и компилятор C++17. CTest входит в состав CMake.

### macOS и Linux

На macOS установите Xcode Command Line Tools и CMake. На Linux понадобятся CMake, Make и компилятор с поддержкой C++17 и `std::filesystem`, например GCC 9 или новее. Для приведённых команд достаточно CMake 3.13.

```sh
cmake -S . -B build -G "Unix Makefiles" -DBUILD_TESTING=ON
cmake --build build
./build/phonebook
```

### Windows

Для сборки через Visual Studio 2022 установите компонент «Разработка классических приложений на C++» и CMake 3.21 или новее. Выполните в PowerShell следующие команды. Параметр `/utf-8` задаёт кодировку русских строк при компиляции, а `chcp 65001` включает UTF-8 в консоли.

```powershell
chcp 65001
cmake -S . -B build -G "Visual Studio 17 2022" -DBUILD_TESTING=ON -DCMAKE_CXX_FLAGS=/utf-8
cmake --build build --config Debug
.\build\Debug\phonebook.exe
```

### Запуск тестов

После сборки выйдите из меню справочника командой `0`. Запустите тесты из корня проекта.

| Система | Команда |
|---|---|
| macOS и Linux | `cmake -E chdir build ctest --output-on-failure` |
| Windows (Visual Studio) | `cmake -E chdir build ctest -C Debug --output-on-failure` |

CTest запускает четыре группы проверок: валидацию полей, операции с контактами, файловое хранилище и консольное меню. При успешном запуске в итоговой строке будет `100% tests passed, 0 tests failed out of 4`. Тесты создают отдельные временные справочники.

### Работа со справочником

По умолчанию контакты сохраняются в `contacts.txt` в текущем каталоге. Чтобы открыть другой справочник, добавьте его путь к команде запуска, например `./build/phonebook friends.txt` на macOS и Linux или `.\build\Debug\phonebook.exe friends.txt` на Windows. Новый файл создаётся при первом сохранении. При изменении программа записывает новую версию во временный файл и затем заменяет исходный.

В меню доступны просмотр, добавление, изменение, удаление и поиск. Для изменения и удаления введите ID из списка. При редактировании можно заменить любое поле или список телефонов и сохранить изменения командой 8. Поиск учитывает регистр и все заполненные условия.

## Графический интерфейс

### Запуск с файлом

Программа `phonebook_gui` открывает окно справочника. По умолчанию она читает `contacts.txt` из текущего каталога. Путь после имени программы позволяет открыть другой файл, в том числе созданный консольной версией. При первом запуске с новым именем таблица будет пустой, файл появится после сохранения контакта.

Если GUI уже собран в `build/gui`, на macOS или Linux достаточно выполнить из корня проекта:

```sh
./build/gui/phonebook_gui ./build/gui/demo.txt
```

**Сборка на macOS и Linux.** Нужны компилятор C++17, CMake и настольный комплект Qt **5.14.2** с модулями Widgets и Sql. В `CMAKE_PREFIX_PATH` указывается каталог комплекта, внутри которого лежит `lib/cmake/Qt5/Qt5Config.cmake`. Если Qt установлен в другом месте, замените путь.

На macOS с процессором Apple Silicon для комплекта Qt 5.14.2 `clang_64` нужны Rosetta 2 и сборка для x86_64. На Intel Mac подходит та же команда.

```sh
cmake -S . -B build/gui -DBUILD_PHONEBOOK_GUI=ON -DBUILD_TESTING=ON \
  -DCMAKE_PREFIX_PATH="$HOME/Qt/5.14.2/clang_64" -DCMAKE_OSX_ARCHITECTURES=x86_64
cmake --build build/gui --parallel
./build/gui/phonebook_gui
```

Для Linux x86_64 используйте комплект `gcc_64`:

```sh
cmake -S . -B build/gui -DBUILD_PHONEBOOK_GUI=ON -DBUILD_TESTING=ON \
  -DCMAKE_PREFIX_PATH="$HOME/Qt/5.14.2/gcc_64"
cmake --build build/gui --parallel
./build/gui/phonebook_gui
```

**Сборка на Windows.** Пример для PowerShell, Visual Studio 2022 и 64-разрядного комплекта Qt для MSVC. Укажите свой путь к комплекту. Его каталог `bin` нужен в `PATH` и при запуске тестов.

```powershell
$qt = "C:\Qt\5.14.2\msvc2017_64"
$env:Path = "$qt\bin;$env:Path"
cmake -S . -B build/gui -G "Visual Studio 17 2022" -A x64 -DBUILD_PHONEBOOK_GUI=ON -DBUILD_TESTING=ON "-DCMAKE_PREFIX_PATH=$qt" -DCMAKE_CXX_FLAGS=/utf-8
cmake --build build/gui --config Release
.\build\gui\Release\phonebook_gui.exe
```

### Запуск с PostgreSQL

Для этого режима нужны работающий сервер PostgreSQL, драйвер Qt `QPSQL` и клиентская библиотека `libpq` той же архитектуры, что и приложение. Создайте базу `phonebook` под пользователем, которому разрешено создавать таблицы. Например, на локальном сервере с настроенной ролью выполните `createdb phonebook`. При первом подключении приложение создаст таблицы контактов и номеров.

Если установлен Docker Desktop, локальный сервер для демонстрации можно создать одной командой. Замените значение пароля своим.

```sh
docker run --name phonebook-demo-db -p 127.0.0.1:55432:5432 -e POSTGRES_DB=phonebook -e POSTGRES_USER=phonebook -e POSTGRES_PASSWORD=your-demo-password -d postgres:16
docker exec phonebook-demo-db pg_isready -U phonebook -d phonebook
```

После ответа `accepting connections` укажите параметры подключения и запустите GUI. Для обычного локального PostgreSQL вместо 55432 обычно используется 5432. Пароль можно задать через файл паролей PostgreSQL (`.pgpass` на macOS/Linux) или на время демонстрации через `PGPASSWORD` в текущем терминале.

```sh
export PGHOST=127.0.0.1 PGPORT=55432 PGUSER=phonebook PGDATABASE=phonebook
export PGPASSWORD=your-demo-password
./build/gui/phonebook_gui --storage postgres
```

В PowerShell:

```powershell
$env:PGHOST="127.0.0.1"
$env:PGPORT="55432"
$env:PGUSER="phonebook"
$env:PGDATABASE="phonebook"
$env:PGPASSWORD="your-demo-password"
.\build\gui\Release\phonebook_gui.exe --storage postgres
```

Завершить демонстрационный сервер можно командой `docker stop phonebook-demo-db`, запустить его снова с сохранёнными данными — `docker start phonebook-demo-db`. При ошибке `Driver not loaded` проверьте наличие плагина в `plugins/sqldrivers` и доступность его зависимости `libpq`. При ошибке подключения проверьте хост, порт, имя базы и учётные данные.

### Как проверить интерфейс вручную

1. Откройте демонстрационный файл. Нажмите «Добавить», введите имя Анна, фамилию Орлова, email `anna@example.ru` и номер `8(812)123-45-67`. Добавьте второй номер другого типа и сохраните контакт.
2. Создайте второй контакт. Нажмите заголовок «Фамилия» и проверьте порядок строк. В «Поиск» укажите фамилию Орлова и часть номера `45-67`. В таблице должна остаться Анна.
3. Откройте Анну двойным щелчком. Попробуйте сохранить дату `2023-02-29`. После сообщения об ошибке исправьте дату на `2000-02-29`, измените адрес и сохраните. Сбросьте поиск.
4. Закройте окно и снова запустите программу с тем же файлом. Убедитесь, что адрес, дата и оба телефона сохранились. Выберите строку, нажмите «Удалить» и подтвердите удаление.
5. Повторите сценарий с `--storage postgres`. Этот режим открывает отдельный справочник в базе данных. Для проверки сохранения перезапустите программу с тем же ключом и параметрами подключения.

### Автоматические тесты GUI и базы

Команды ниже выполняются после сборки с `BUILD_PHONEBOOK_GUI=ON` и `BUILD_TESTING=ON`. Четыре консольные группы дополняются тестами `gui` и `postgres`. GUI-тест работает с виджетами Qt и временным файлом. Для теста PostgreSQL задайте `PHONEBOOK_TEST_DB` с именем доступной базы и те же параметры подключения, что и для приложения. Тест использует временную схему сеанса, проверяет запись, изменение, откат при ошибке и каскадное удаление телефонов.

```sh
export PHONEBOOK_TEST_DB=phonebook
cmake -E chdir build/gui ctest --output-on-failure
```

```powershell
$env:PHONEBOOK_TEST_DB="phonebook"
cmake -E chdir build/gui ctest -C Release --output-on-failure
```

Если переменная `PHONEBOOK_TEST_DB` не задана, CTest пометит `postgres` как `Skipped`. Для полной проверки все шесть групп должны иметь статус `Passed`.
