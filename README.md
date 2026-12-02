# QtFileManager 0.1.0
Прототип файлового менеджера C++20 / Qt Widgets 6.11. Интерфейс в стиле Dolphin: боковая панель, адрес, вкладки, таблица, меню и инструменты. Oxygen выбирается через QIcon::fromTheme; оригинальные ресурсы не включены. Установите тему Oxygen в ОС или добавьте её в каталог поиска тем Qt. При отсутствии используются стандартные значки Qt.

## Сборка
`cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/Qt/6.11/compiler`

`cmake --build build --config Release`

`ctest --test-dir build -C Release --output-on-failure`

Альтернатива: qmake QtFileManager.pro, затем make (или nmake для MSVC).

## Ограничения
- Смонтированные NTFS: доступ через Qt и драйвер ОС, права ОС обязательны. На macOS штатный драйвер обычно только читает NTFS.
- Независимый NTFS: только проверка загрузочного сектора образа раздела с нулевого смещения. Не поддерживает MFT, извлечение файлов, таблицы разделов, прямую запись. Не открывает физические устройства намеренно.
- Копирование синхронное, без перезаписи, без копирования ссылок; при ошибке частичная копия остаётся. Не сохраняет все метаданные NTFS. Перемещение только через rename, без собственного межтомного алгоритма. Удаление без корзины, с подтверждением. Не использовать для критических данных без резервной копии.
- Две панели, предпросмотр, поиск, фоновые операции и расширенный движок запланированы, но не реализованы.
- CI предоставлен как конфигурация, не запускался. Qt SDK отсутствует в среде создания; сборка и Qt Test не выполнены.

## 0.2.0 — промежуточная версия
Добавлены дополнительная панель навигации, краткий/подробный список, контекстное меню, исходящий drag, ограниченный поиск (до 10000 результатов), диалог предпросмотра, фоновое копирование с неопределённым индикатором и отменой между блоками. Перемещение — переименование в пределах возможностей ОС. Частичные каталоги могут остаться после отмены. Вторая панель не является полностью равноправной. Поиск синхронный. Oxygen используется из установленной темы, оригинальные ресурсы не включены.
Экспериментальный NtfsRecord читает записи с предположением непрерывной MFT, проверяет fixup и извлекает безымянный resident DATA. Не использовать для доверенного извлечения с произвольных томов: карта размещения MFT не проверяется. Нет интерфейса экспорта, non-resident DATA, независимой записи. Qt SDK отсутствует, сборка и тесты не выполнены.

## 0.3.0 — промежуточная версия
Добавлены ограниченный декодер Data Runs (включая отрицательные смещения и sparse runs), чтение диапазонов до 16 МиБ, синтетический тест, фоновый поиск с отменой и параметры CMake для ASan/UBSan/TSan. Декодер пока не подключён к MFT и извлечению файлов. Остальные ограничения 0.2.0 сохраняются. Оригинальные Oxygen не включены. Конфигурации CMake проверены попыткой запуска; Qt SDK отсутствует, компиляция и тесты не выполнены. См. build-check.txt.

## 0.3.1 — промежуточная версия
- MFT читается через Data Runs базового атрибута DATA записи 0.
- Извлечение resident/non-resident, sparse и неинициализированных участков; сжатие, шифрование и ATTRIBUTE_LIST не поддерживаются.
- Просмотр имён и родительских номеров MFT через сканирование, не через индекс каталогов; повреждённые записи пропускаются. Не гарантируется полнота списка.
- Извлечение в новый файл через QSaveFile; исходный образ открыт только для чтения.
- Интерфейс Dolphin, оригинальные встроенные Oxygen, полноценный Drag & Drop и скорость копирования остаются незавершёнными.
- Qt SDK отсутствует, DNS загрузки SDK недоступен; сборки и тесты не выполнены. См. build-check.txt.

## 0.3.2 — промежуточная версия
Поддержаны resident ATTRIBUTE_LIST и ограниченный non-resident ATTRIBUTE_LIST (один атрибут, до 16 МиБ), проверка ссылок и объединение DATA. Расширения самой MFT и фрагментация списка по нескольким атрибутам не поддерживаются. Добавлены отрицательные тесты Data Runs. Сборка не подтверждена.

## 0.3.3 — промежуточный этап
Добавлена независимая STL-библиотека ntfs_core: разбор INDEX_HEADER и INDX с USA fixup. Старый Qt-движок сохранён без изменений; новый модуль пока не подключён к нему. Обход дерева, BITMAP, проверка ссылок MFT и полный перенос движка остаются задачами. Тесты синтетические, не реальные образы. Один тест CTest (включая проверки усечённых узлов) прошёл в обычной сборке и с ASan, UBSan, TSan; TSan не проверяет конкурентную нагрузку. GUI не проверен.

Независимая сборка: `cmake -S . -B build -DQFM_BUILD_GUI=OFF`, `cmake --build build`, `ctest --test-dir build --output-on-failure`.

## 0.3.4 (промежуточная)
Добавлены независимые функции qfm::boot, qfm::runs, qfm::readRuns, тест core_test. Старый Qt-движок сохранён; подключение библиотеки к сборке GUI не означает переключения на новый API. readRuns может частично заполнить выходной буфер при ошибке. MFT, ATTRIBUTE_LIST, ADS, обход индексов и BITMAP в STL ещё не завершены. Проверки на синтетических данных, не на реальном образе. Журнал текущих сборок: build-034.txt.

## 0.3.4.1 (промежуточная)
Добавлен STL-разбор FILE/USA, резидентных и нерезидентных атрибутов, имён потоков, записей ATTRIBUTE_LIST, проверка sequence и потоковая выдача отдельного атрибута с обнулением неинициализированных данных. Сжатые и зашифрованные атрибуты отклоняются. Объединение экстентов, чтение MFT с диска, обход дерева индексов, BITMAP и адаптер GUI ещё не завершены. Тесты синтетические; mkntfs отсутствует. Qt SDK отсутствует. Фактические результаты в build-0341.txt.

## 0.3.4.2
New STL Volume API reads MFT records from the initial MFT runlist, resolves attribute-list references and contiguous extents, extracts named DATA streams, and enumerates allocated directory index blocks using BITMAP. This is not a tree traversal: unreachable allocated blocks are not distinguished. MFT bootstrap extension records and split ATTRIBUTE_LIST streams remain unsupported. Qt GUI still uses legacy engine. Reader callback must be thread-safe for shared concurrent use. New test exercises concurrent rejection of invalid boot sectors on independent instances; successful image reads are not yet covered. See build-0342.txt for actual results.

## 0.3.4.3
Added child-link parsing (including terminal entries) and bounded recursive index traversal with VCN, bitmap, cycle and sequence checks. Added synthetic in-memory volume integration test for resident DATA/ADS, eight concurrent readers and corrupt FILE fixup. All five CTest executables passed in each of GCC, ASan, UBSan and TSan configurations (see build-0343.txt). The synthetic volume is not a mountable filesystem. Extended MFT bootstrap, fragmented ATTRIBUTE_LIST, Qt adapter and real-volume verification remain incomplete. Index traversal is not yet tested on a complete multi-level synthetic directory. Reader callbacks must support concurrent calls for shared-volume reads; open must not run concurrently with reads.

## 0.3.4.4 (intermediate)
- Iterative MFT bootstrap for reachable extension records with readable attribute lists; fragmented attribute lists themselves are not yet supported.
- Synthetic byte comparison for fragmented sparse nonresident ADS and uninitialized tail.
- Qt read-only adapter with serialized QFile reads and QSaveFile extraction; GUI listing remains legacy. Qt build unverified.
- CI job creates a real NTFS volume with mkntfs and checks root directory. CI not executed locally; mkntfs absent. No runtime dependency added.
- Multi-level index fixture, full fragmented ATTRIBUTE_LIST, and dedicated MFT bootstrap regression remain outstanding. Raw writes disabled.
- See build-0344.txt for local build and CTest logs.

## 0.3.4.5 (partial)
Added synthetic three-level directory traversal test with valid leaf, missing bitmap bit, cyclic child VCN and damaged INDX USA. All five CTest programs passed in normal, ASan, UBSan and TSan builds. See build-0345.txt. Extended MFT and fragmented ATTRIBUTE_LIST implementation, nonresident unnamed stream integration test, GUI migration and real-image validation remain unfinished. No new runtime dependencies.

## 0.3.4.6
Incremental nonresident ATTRIBUTE_LIST prefix resolution (16 MiB, 1024 passes), with reference validation. Synthetic fragmented list and unnamed nonresident stream tests. Does not resolve list extents whose references are inaccessible in the readable prefix. Extended MFT bootstrap, GUI listing integration and multi-child tree tests remain incomplete. See build-0346.txt for actual local results; real NTFS and Qt GUI not verified.

## 0.3.4.7
- Bootstrap MFT and ATTRIBUTE_LIST jointly from complete references in the readable prefix; bounded to 1024 passes and 16 MiB list.
- Synthetic test: three MFT extents, two list extents, extraction from newly reachable record, rejection of missing next VCN.
- Qt adapter traverses directory indexes starting at record 5, with legacy listing fallback. Qt compilation unavailable locally.
- GCC, ASan, UBSan, TSan: 5/5 each (sanitizer builds non-PIE). See build-0347.txt.
- Remaining: multiple-child index fixture, exhaustive malformed extent tests, real NTFS images, Qt SDK and remote CI verification. Raw writes disabled.

## 0.3.4.8
Проверка пересечений физических диапазонов одного потока при объединении экстентов MFT, ATTRIBUTE_LIST и обычных атрибутов. Разреженные диапазоны обычных потоков допускаются. Объединение транзакционное: при ошибке исходное отображение не меняется. Добавлены синтетические проверки пропуска VCN, неверной последовательности ссылки, пересечения MFT и ATTRIBUTE_LIST, двух дочерних узлов индекса, BITMAP и повторной ссылки. Исправлен выбор движка извлечения при переходе GUI на старый список. CI дополнен вторым образом и CTest. Qt SDK, qmake и mkntfs локально недоступны; CI не запускался. Межпоточные пересечения разных атрибутов и полная проверка реальных томов не реализованы. Прямая запись отключена.

## 0.3.4.9 — подготовка RC
- Детерминированный фаззинг: 4000 мутаций образа, seed 0x349; ограничение извлечения 64 КиБ. 3607 образов открылись (это не означает их корректность).
- Volume::disjointData проверяет пересечения выбранных DATA/ADS, включая MFT при явном указании записи 0. Не является аудитом всех кластеров тома.
- appendExtent больше не копирует весь атрибут и не сортирует старые диапазоны при каждом добавлении; попарная проверка может быть медленнее на больших списках, сравнительный бенчмарк не выполнен.
- Qt: сброс состояния при повторном открытии, тест извлечения ADS через QSaveFile и отказа после открытия отсутствующего файла. Qt SDK отсутствует, тест не собран.
- CI: добавлены образ с кластером 512 байт и повреждение сигнатуры. Удалённый CI не запускался, mkntfs отсутствует.
- GCC/ASan/UBSan/TSan: 6/6 каждый; 128 мс и 2048 КиБ peak RSS для отдельного запуска fuzz_test без санитайзера. Это не измерение реального тома. Прямая запись отключена.

## 0.3.4.9.1 — корректирующий выпуск

- Потоки тестов используют RAII и std::thread вместо std::jthread.
- VERSION содержит полную пятикомпонентную версию. Windows VERSIONINFO имеет четыре числовых поля (0,3,4,9), строковая версия — 0.3.4.9.1.
- Удаление через системную корзину, без автоматического безвозвратного удаления.
- Добавлены собственный значок приложения, manifest, VERSIONINFO, параметры защиты Windows, проверка PE и windeployqt в CI.
- CI расширен до MSVC/MinGW, повторной установки Qt и извлечения двух файлов из реальных образов NTFS.
- Release-тесты компилируются с -UNDEBUG или /UNDEBUG.
- Оригинальные изображения Oxygen не поставлены: в среде отсутствуют. Сохранены системная тема Oxygen и резервные значки Qt. Новый значок приложения собственный, не Oxygen.
- Локально проверено только независимое ядро GCC и три санитайзера; Qt SDK, qmake, Windows, macOS, mkntfs отсутствуют. CI не запускался. Настройки зеркал и инструментов MinGW требуют подтверждения в CI. Подпись Authenticode не добавлена.

## 0.3.4.9.2
- QFM_VERSION.txt вместо VERSION: устранено перекрытие стандартного заголовка <version> на Windows.
- Windows RC генерируется из шаблона с литеральными строками версии, без макроса версии в VALUE.
- Windows CI вызывает aqtinstall через проверенный Python 3.12; резерв Qt 6.11.0, два зеркала.
- Исправлены восемь мест с предупреждениями о misleading indentation из 1.log.
- Новый тест version_header_test проверяет STL и assert в Release.
- Локально GCC, ASan, UBSan, TSan: по 7/7. Qt SDK, qmake, windres, mkntfs и оригинальная тема Oxygen отсутствуют; Windows RC/qmake и CI требуют проверки на целевой платформе. Системная тема и резервные значки сохранены.

## 0.3.4.9.3
Удалите старый VERSION из Git (git rm VERSION), если он остался. Конфигурация теперь останавливается при конфликте. ICO и manifest копируются в qfm-resources каталога сборки; RC использует короткие относительные пути, чтобы не зависеть от кодировки абсолютного пути. После изменения ресурсов повторите qmake. Для Windows CI резервный ZIP SDK задаётся переменными репозитория QFM_MINGW_SDK_URL / QFM_MINGW_SDK_SHA256 либо QFM_MSVC_SDK_URL / QFM_MSVC_SDK_SHA256. Архив должен содержать установленный совместимый Qt 6.11 и для MinGW также Tools с компилятором. SHA256 должен быть получен из доверенного источника; проверка обязательна. Для собственного runner допускается QFM_PREINSTALLED_QT и заранее настроенный компилятор. Без предоставленного SDK резервный ZIP не доступен. Windows/qmake/RC и macOS в локальной Linux-среде не проверены.

## 0.3.4.9.4
Корень исходников исключён из путей поиска заголовков; старый VERSION вызывает предупреждение. Удалять его из Git всё равно рекомендуется. Диагностика aqt проверяет оба предполагаемых пути Updates.xml; list-qt больше не получает --base. Резервная сборка qtbase 6.11.0 требует доступного Ninja и компилятора; SHA256 берётся из QFM_QT_SOURCE_SHA256 или официального файла .sha256, при отсутствии или несовпадении сборка прекращается. Сетевой доступ и Windows-инструменты локально отсутствуют, поэтому этот сценарий не подтверждён. CMake Release MinGW отделяет DWARF, MSVC формирует PDB; CI публикует символы отдельно. qmake сохраняет прежнюю конфигурацию Release. Проверки PE и наличия DLL расширены, но не являются полной проверкой транзитивных зависимостей. Оригинальная тема Oxygen отсутствует в среде; сохранён системный поиск темы и запасные значки Qt. Ядро NTFS не изменено.
