#include "Interface.h"
#include "System.h"
#include <iostream>
#include <conio.h>
#include <windows.h>
#include <iomanip>
#include <algorithm>
#include <functional>

// ==================== УТИЛИТЫ КОНСОЛИ ====================

// clearScreen — очищает консоль
static void clearScreen() { system("cls"); }

// setupConsole — настраивает кодировку консоли для корректного отображения кириллицы
void setupConsole() {
    SetConsoleOutputCP(1251);
    SetConsoleCP(1251);
    system("chcp 1251 > nul");
}

// waitForEnter — ожидает нажатия Enter с выводом приглашения
static void waitForEnter(const string& prompt = "Для продолжения нажмите Enter...") {
    cout << "\n" << prompt;
    while (_getch() != 13) {}
    cout << "\n";
}

// readKey — считывает одно нажатие клавиши, пропуская двухбайтовые расширенные клавиши
static int readKey() {
    while (true) {
        int key = _getch();
        // Расширенная клавиша приходит двумя байтами: если второй ждёт в буфере — пропускаем оба
        if ((key == 0 || key == 224) && _kbhit()) {
            _getch();
            continue;
        }
        return key;
    }
}

// backspace — удаляет последний символ строки и стирает его на экране
static void backspace(string& s) {
    if (!s.empty()) {
        s.pop_back();
        cout << "\b \b";
    }
}

// readMenuDigit — считывает одну цифру из разрешённого набора без ожидания Enter
static char readMenuDigit(const string& allowed) {
    while (true) {
        unsigned char c = static_cast<unsigned char>(readKey());
        char lower = static_cast<char>(c);
        // Приведение к нижнему регистру для регистронезависимого сравнения
        if (lower >= 'A' && lower <= 'Z') lower = lower - 'A' + 'a';
        if (allowed.find(lower) != string::npos) {
            cout << static_cast<char>(c) << "\n";
            return lower;
        }
    }
}

// readNumberInput — считывает числовую строку с клавиатуры (только цифры, Enter, Backspace)
static string readNumberInput(const string& prompt) {
    cout << prompt;
    string result;
    while (true) {
        unsigned char uc = static_cast<unsigned char>(readKey());
        if (uc == 13) {
            cout << "\n";
            return result;
        }
        if (uc == 8) {
            backspace(result);
            continue;
        }
        if (isDigit(uc)) {
            result += static_cast<char>(uc);
            cout << static_cast<char>(uc);
        }
    }
}

// readMenuChoice — считывает выбор пункта главного меню (0-9 или 10)
static int readMenuChoice() {
    string result;
    while (true) {
        unsigned char uc = static_cast<unsigned char>(readKey());
        if (uc == 13) {
            // Допускаем: одиночная цифра или "10"
            if (result == "10" || (result.length() == 1 && result[0] >= '0' && result[0] <= '9')) {
                cout << "\n";
                return stoi(result);
            }
            continue;
        }
        if (uc == 8) {
            backspace(result);
            continue;
        }
        if (isDigit(uc)) {
            char c = static_cast<char>(uc);
            // Первая цифра — любая, вторая — только '0' после '1' (для ввода "10")
            if (result.empty() && c >= '0' && c <= '9') {
                result += c;
                cout << c;
            }
            else if (result == "1" && c == '0') {
                result += c;
                cout << c;
            }
        }
    }
}

// normalizeFileName — добавляет расширение .txt к имени файла, если его нет
static string normalizeFileName(const string& name) {
    if (name.length() < 4 || name.substr(name.length() - 4) != ".txt")
        return name + ".txt";
    return name;
}

// ==================== ФИЛЬТРОВАННЫЙ ВВОД ====================

// readFilteredInput — считывает строку с клавиатуры с фильтрацией по заданному типу
static string readFilteredInput(const string& prompt, FilterType type) {
    cout << prompt;
    string result;
    while (true) {
        unsigned char uc = static_cast<unsigned char>(readKey());

        if (uc == 13) {
            cout << "\n";
            return result;
        }
        if (uc == 8) {
            backspace(result);
            continue;
        }

        bool allow = false;
        unsigned char finalChar = uc;

        if (type == FilterType::Date) {
            allow = isDigit(uc) || uc == '.';
        }
        else if (type == FilterType::DigitsOnly) {
            allow = isDigit(uc);
        }
        else if (type == FilterType::TextWithSingleSpaces) {
            // Пробел разрешён только если предыдущий символ не пробел
            if (uc == ' ') allow = !result.empty() && result.back() != ' ';
            else allow = isCyrillicLetter(uc) || isLatinLetter(uc) || isDigit(uc) || isSpecialChar(uc);
        }
        else if (type == FilterType::TextWithCommas) {
            // Быстрый выход по '0' в пустом поле — сигнал возврата в меню
            if (uc == '0' && result.empty()) {
                cout << "0\n";
                return "0";
            }
            if (uc == ' ') allow = !result.empty() && result.back() != ' ';
            else allow = isCyrillicLetter(uc) || isLatinLetter(uc) ||
                uc == ',' || uc == '.' || uc == '-' || uc == '!' || uc == '?';
        }
        else if (type == FilterType::FullNameOnly) {
            if (uc == '0' && result.empty()) {
                cout << "0\n";
                return "0";
            }
            // Пробел и дефис запрещены в начале и после пробела/дефиса
            if (uc == ' ') allow = !result.empty() && result.back() != ' ' && result.back() != '-';
            else if (uc == '-') allow = !result.empty() && result.back() != ' ' && result.back() != '-';
            else allow = isCyrillicLetter(uc) || isLatinLetter(uc);

            // Автоматическая капитализация: после пробела/дефиса — заглавная, иначе — строчная
            if (allow && (isCyrillicLetter(uc) || isLatinLetter(uc))) {
                bool capitalizeNext = result.empty() || result.back() == ' ' || result.back() == '-';
                if (capitalizeNext) {
                    if (uc >= 0xE0 && uc <= 0xFF) finalChar = uc - 0x20;
                    else if (uc == 0xB8) finalChar = 0xA8;
                    else if (uc >= 'a' && uc <= 'z') finalChar = uc - 32;
                }
                else {
                    if (uc >= 0xC0 && uc <= 0xDF) finalChar = uc + 0x20;
                    else if (uc == 0xA8) finalChar = 0xB8;
                    else if (uc >= 'A' && uc <= 'Z') finalChar = uc + 32;
                }
            }
        }

        if (allow) {
            result += static_cast<char>(finalChar);
            cout << static_cast<char>(finalChar);
        }
    }
}

// askQuestion — задаёт вопрос с вариантами ответа "да/нет"
static bool askQuestion(const string& question) {
    cout << question << " (1 - да, 0 - нет): ";
    return readMenuDigit("01") == '1';
}

// ==================== ВВОД ПОЛЕЙ С ПОДСКАЗКАМИ ====================

// FieldSpec — описание экрана ввода одного поля: заголовок, правила, фильтр и валидатор
struct FieldSpec {
    string title;                              // Название поля в шапке экрана
    vector<string> rules;                      // Строки правил ввода
    string prompt;                             // Приглашение перед вводом
    FilterType filter;                         // Тип посимвольной фильтрации
    function<bool(const string&, string&)> validate; // Валидатор: true при успехе, иначе заполняет msg
    bool topError;                             // true: ошибка сверху без ожидания; false: снизу с ожиданием
    bool trim;                                 // Убирать ли хвостовые пробелы перед проверкой
    string emptyMsg;                           // Сообщение для пустого ввода (пусто = проверить валидатором)
};

// readValidatedField — общий экран ввода поля с валидацией и повтором при ошибке
static string readValidatedField(const string& header, const FieldSpec& spec) {
    string result, errorMsg;
    while (true) {
        clearScreen();
        cout << header << "\n\n";
        cout << "--- " << spec.title << " ---\n\n";
        if (spec.topError && !errorMsg.empty()) cout << "[ОШИБКА] " << errorMsg << "\n\n";
        cout << "Правила ввода:\n";
        for (const auto& rule : spec.rules) cout << "  - " << rule << "\n";
        cout << "\n";
        cout << spec.prompt;
        result = readFilteredInput("", spec.filter);
        if (result == "0") return "";
        if (spec.trim) while (!result.empty() && result.back() == ' ') result.pop_back();
        if (!spec.emptyMsg.empty() && result.empty()) errorMsg = spec.emptyMsg;
        else if (spec.validate(result, errorMsg)) return result;
        if (spec.topError) continue; // Ошибка уже будет показана сверху на следующем круге
        cout << "\n[ОШИБКА] " << errorMsg << "\n";
        cout << "Попробуйте ввести еще раз.\n\n";
        waitForEnter();
        errorMsg.clear();
    }
}

// readDate — запрашивает дату создания с валидацией формата и диапазона
static string readDate(const string& header) {
    return readValidatedField(header, { "ВВОД ДАТЫ",
        { "Формат: ДД.ММ.ГГГГ (1926-2026гг).", "Для возврата в главное меню введите 0 и нажмите Enter." },
        "Введите дату создания: ", FilterType::Date,
        [](const string& s, string& msg) { return validateDate(s, msg) == 0; },
        true, false, "" });
}

// readEquipment — запрашивает наименование оборудования с валидацией
static string readEquipment(const string& header) {
    return readValidatedField(header, { "ВВОД НАИМЕНОВАНИЯ ОБОРУДОВАНИЯ",
        { "Разрешены русские и латинские буквы, цифры, спецсимволы.", "Для возврата в главное меню введите 0 и нажмите Enter." },
        "Введите наименование: ", FilterType::TextWithSingleSpaces,
        [](const string& s, string& msg) {
            if (isValidEquipment(s)) return true;
            msg = "Обнаружены недопустимые символы.";
            return false;
        },
        false, false, "Поле не может быть пустым." });
}

// readProblem — запрашивает описание неисправности с валидацией и обрезкой хвостовых пробелов
static string readProblem(const string& header) {
    return readValidatedField(header, { "ВВОД ОПИСАНИЯ НЕИСПРАВНОСТИ",
        { "Разрешены буквы и знаки препинания.", "Для возврата в главное меню введите 0." },
        "Введите описание: ", FilterType::TextWithCommas,
        [](const string& s, string& msg) {
            if (isValidProblem(s)) return true;
            msg = "Обнаружены недопустимые символы (например, цифры).";
            return false;
        },
        false, true, "Поле не может быть пустым." });
}

// readFullName — запрашивает ФИО ответственного лица с валидацией и автокапитализацией
static string readFullName(const string& header) {
    return readValidatedField(header, { "ВВОД ФИО ОТВЕТСТВЕННОГО ЛИЦА",
        { "Формат: Фамилия Имя Отчество.", "Для возврата в главное меню введите 0." },
        "Введите ФИО: ", FilterType::FullNameOnly,
        [](const string& s, string& msg) {
            if (isValidFullName(s)) return true;
            msg = "Неверный формат. Ожидается ровно 3 слова (Фамилия Имя Отчество).";
            return false;
        },
        true, false, "Поле не может быть пустым." });
}

// readUpdateField — ввод одного поля при редактировании: пустое значение оставляет прежнее
static bool readUpdateField(const string& prompt, FilterType filter,
    function<bool(const string&, string&)> validate, string& out) {
    cout << prompt;
    out = readFilteredInput("", filter);
    if (out == "0") return false;
    if (out.empty()) return true; // Пустой ввод — оставляем прежнее значение
    string msg;
    if (validate(out, msg)) return true;
    cout << "\n[ОШИБКА] " << msg << "\n";
    waitForEnter();
    return false;
}

// ==================== ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ МЕНЮ ====================

// printFileList — выводит нумерованный список файлов с заголовком
static void printFileList(const vector<string>& files, const string& header) {
    cout << header << "\n";
    if (files.empty()) {
        cout << "  (Список пуст)\n";
    }
    else {
        for (size_t i = 0; i < files.size(); ++i) {
            cout << "  " << (i + 1) << ". " << files[i] << "\n";
        }
    }
    cout << "\n";
}

// readRequestId — запрашивает ID заявки с проверкой её существования в системе
static int readRequestId(const string& prompt, MaintenanceSystem& system) {
    cout << prompt;
    string idStr = readNumberInput("");
    if (idStr == "0" || idStr.empty()) return -1;
    int id = stoi(idStr);
    if (!system.requestExists(id)) {
        cout << "[ОШИБКА] Заявка #" << id << " не найдена.\n";
        waitForEnter();
        return -2;
    }
    return id;
}

// showRequestsTable — выводит таблицу заявок с фильтрацией по статусу
static void showRequestsTable(const MaintenanceSystem& system, const string& title, bool useFilter, Status filter) {
    vector<Request> requests = system.getAllRequests();
    cout << title << "\n";
    cout << left << setw(6) << "ID" << setw(20) << "Оборудование" << setw(13) << "Приоритет" << "Статус\n";
    cout << string(50, '-') << "\n";
    bool found = false;
    for (const auto& req : requests) {
        if (useFilter && req.status != filter) continue;
        // Обрезаем длинные названия оборудования, добавляя "..."
        string eqName = req.equipmentName;
        if (eqName.length() > 18) eqName = eqName.substr(0, 15) + "...";
        cout << left << setw(6) << req.id;
        cout << setw(20) << eqName;
        cout << setw(13) << req.priority;
        cout << req.getStatusString() << "\n";
        found = true;
    }
    if (!found) cout << "(Список пуст)\n";
    cout << "\n";
}

// showAllRequests — выводит таблицу всех заявок в системе
static void showAllRequests(const MaintenanceSystem& system) {
    showRequestsTable(system, "ТЕКУЩИЙ СПИСОК ЗАЯВОК:\n", false, Status::New);
}

// ==================== ОБРАБОТЧИКИ МЕНЮ ====================

// showMainMenu — выводит главное меню программы
static void showMainMenu() {
    cout << "\n===========================================================\n";
    cout << "   СИСТЕМА ОБРАБОТКИ ЗАЯВОК НА ТЕХНИЧЕСКОЕ ОБСЛУЖИВАНИЕ\n";
    cout << "===========================================================\n";
    cout << "  1.  Создать новую заявку\n";
    cout << "  2.  Изменить информацию о заявке\n";
    cout << "  3.  Удалить заявку\n";
    cout << "  4.  Принять заявку в работу\n";
    cout << "  5.  Просмотр заявок по статусу\n";
    cout << "  6.  Поиск заявки по номеру\n";
    cout << "  7.  Вывод заявок заданного приоритета\n";
    cout << "  8.  Завершить заявку\n";
    cout << "  9.  Загрузить из файла\n";
    cout << "  10. Сохранить в файл\n";
    cout << "  0.  Выход из программы\n";
    cout << "===========================================================\n";
    cout << "Выберите пункт меню и нажмите Enter: ";
}

// handleCreate — обработчик создания новой заявки (с проверкой на дубликат)
static void handleCreate(MaintenanceSystem& system) {
    string header = "=== СОЗДАНИЕ НОВОЙ ЗАЯВКИ ===";
    while (true) {
        string date = readDate(header);
        if (date.empty()) return;
        string equipment = readEquipment(header);
        if (equipment.empty()) return;
        string problem = readProblem(header);
        if (problem.empty()) return;

        clearScreen();
        cout << header << "\n\n";
        cout << "--- ВВОД ПРИОРИТЕТА ---\n\n";
        cout << "Правила ввода:\n";
        cout << "  - Введите число от 1 до 5 (где 5 - наивысший приоритет).\n";
        cout << "  - Для возврата в главное меню введите 0.\n\n";
        cout << "Введите приоритет: ";
        char prioChar = readMenuDigit("012345");
        if (prioChar == '0') return;
        int priority = prioChar - '0';

        string responsible = readFullName(header);
        if (responsible.empty()) return;

        // Проверяем на абсолютный дубликат перед созданием (по всем статусам)
        Request tempReq(0, date, equipment, problem, priority, responsible);
        int duplicateId = system.findDuplicateRequestId(tempReq);
        if (duplicateId != -1) {
            Request dup;
            system.getRequestById(duplicateId, dup);
            clearScreen();
            cout << "[ОШИБКА] Такая заявка уже существует в системе (Заявка #" << duplicateId << ")!\n\n";
            cout << "Совпадающие поля:\n";
            cout << "  Дата:          " << date << "\n";
            cout << "  Оборудование:  " << equipment << "\n";
            cout << "  Проблема:      " << problem << "\n";
            cout << "  Приоритет:     " << priority << "\n";
            cout << "  Ответственный: " << responsible << "\n";
            cout << "  Статус дубликата: " << dup.getStatusString() << "\n\n";
            cout << "  1. Ввести заявку повторно\n";
            cout << "  0. Вернуться в главное меню\n\n";
            cout << "Ваш выбор: ";
            if (readMenuDigit("01") == '0') return;
            continue; // Возврат к началу цикла создания
        }

        int newId = system.createRequest(date, equipment, problem, priority, responsible);
        clearScreen();
        cout << "[УСПЕХ] Заявка #" << newId << " успешно создана и добавлена в очередь.\n";
        system.findRequestById(newId);
        if (!askQuestion("Создать еще одну заявку?")) return;
    }
}

// handleUpdate — обработчик изменения существующей заявки (пустой ввод = прежнее значение)
static void handleUpdate(MaintenanceSystem& system) {
    while (true) {
        clearScreen();
        showAllRequests(system);
        cout << "Введите номер заявки для изменения и нажмите Enter.\n";
        cout << "Для возврата в главное меню введите 0 и нажмите Enter.\n\n";
        int id = readRequestId("Введите номер заявки: ", system);
        if (id == -1 || id == -2) return; // Отмена или заявка не найдена — выход в меню

        // Получаем текущие данные заявки для частичного обновления
        Request oldReq;
        system.getRequestById(id, oldReq);

        system.findRequestById(id);
        cout << "\n--- Ввод новых данных ---\n";
        cout << "Нажмите Enter, чтобы оставить прежнее значение.\n";
        cout << "Введите 0 и нажмите Enter, чтобы отменить изменение и вернуться в главное меню.\n\n";

        string date, equipment, problem, responsible, prioStr;
        if (!readUpdateField("Дата (ДД.ММ.ГГГГ): ", FilterType::Date,
            [](const string& s, string& m) { return validateDate(s, m) == 0; }, date)) return;
        if (!readUpdateField("Оборудование: ", FilterType::TextWithSingleSpaces,
            [](const string&, string&) { return true; }, equipment)) return;
        if (!readUpdateField("Проблема: ", FilterType::TextWithCommas,
            [](const string&, string&) { return true; }, problem)) return;
        if (!readUpdateField("Приоритет (1-5): ", FilterType::DigitsOnly,
            [](const string& s, string& m) {
                if (isValidPriority(s)) return true;
                m = "Допустимые значения: 1-5.";
                return false;
            }, prioStr)) return;
        if (!readUpdateField("Ответственный (ФИО): ", FilterType::FullNameOnly,
            [](const string& s, string& m) {
                if (isValidFullName(s)) return true;
                m = "Неверный формат. Ожидается ровно 3 слова.";
                return false;
            }, responsible)) return;
        int finalPriority = prioStr.empty() ? oldReq.priority : stoi(prioStr);

        system.updateRequest(id, date, equipment, problem, finalPriority, responsible);
        if (!askQuestion("Изменить еще одну заявку?")) return;
    }
}

// handleDelete — обработчик удаления заявки
static void handleDelete(MaintenanceSystem& system) {
    while (true) {
        clearScreen();
        showAllRequests(system);
        cout << "Введите номер заявки для удаления и нажмите Enter.\n";
        cout << "Для возврата в главное меню введите 0 и нажмите Enter.\n\n";
        int id = readRequestId("Введите номер заявки: ", system);
        if (id == -1) return;
        if (id == -2) continue;

        system.findRequestById(id);
        cout << "\n";
        if (!askQuestion("Вы действительно хотите удалить эту заявку?")) {
            cout << "Операция отменена.\n";
            if (!askQuestion("Удалить другую заявку?")) return;
            continue;
        }
        system.deleteRequest(id);
        if (!askQuestion("Удалить еще одну заявку?")) return;
    }
}

// handleSelectNext — обработчик принятия заявки в работу (наивысший приоритет)
static void handleSelectNext(MaintenanceSystem& system) {
    while (true) {
        clearScreen();
        cout << "=== ПРИНЯТЬ ЗАЯВКУ В РАБОТУ ===\n\n";
        cout << "[ВНИМАНИЕ] Система автоматически выберет заявку с наивысшим приоритетом\n";
        cout << "из очереди НОВЫХ заявок и изменит её статус на АКТИВНУЮ.\n\n";
        showRequestsTable(system, "ТЕКУЩИЕ НОВЫЕ ЗАЯВКИ:\n", true, Status::New);
        if (!askQuestion("Принять следующую заявку в работу?")) {
            cout << "Операция отменена.\n";
            return;
        }
        if (!system.selectNextRequest()) {
            waitForEnter();
            return;
        }
        if (!askQuestion("Принять еще одну заявку?")) return;
    }
}

// handleViewByStatus — обработчик просмотра заявок по статусу
static void handleViewByStatus(MaintenanceSystem& system) {
    while (true) {
        clearScreen();
        cout << "--- ПРОСМОТР ЗАЯВОК ПО СТАТУСУ ---\n\n";
        cout << "  1. Новые заявки\n";
        cout << "  2. Активные заявки\n";
        cout << "  3. Завершенные заявки\n";
        cout << "  0. Выход в главное меню\n\n";
        cout << "Выберите пункт: ";
        char statusChoice = readMenuDigit("0123");
        if (statusChoice == '0') return;
        system.viewRequestsByStatus(static_cast<Status>(statusChoice - '1'));
        if (!askQuestion("Посмотреть заявки с другим статусом?")) return;
    }
}

// handleSearch — обработчик поиска заявки по номеру
static void handleSearch(MaintenanceSystem& system) {
    while (true) {
        clearScreen();
        showAllRequests(system);
        cout << "Введите номер заявки для поиска и нажмите Enter.\n";
        cout << "Для возврата в главное меню введите 0 и нажмите Enter.\n\n";
        int id = readRequestId("Введите номер заявки: ", system);
        if (id == -1) return;
        if (id == -2) continue;
        system.findRequestById(id);
        if (!askQuestion("Найти другую заявку?")) return;
    }
}

// handleViewByPriority — обработчик просмотра заявок по приоритету
static void handleViewByPriority(MaintenanceSystem& system) {
    while (true) {
        clearScreen();
        cout << "--- ПРОСМОТР ЗАЯВОК ПО ПРИОРИТЕТУ ---\n\n";
        cout << "Введите приоритет (1-5) для просмотра заявок, соответствующих ему.\n";
        cout << "Для возврата в главное меню введите 0.\n\n";
        cout << "Введите приоритет: ";
        char prioChar = readMenuDigit("012345");
        if (prioChar == '0') return;
        system.viewRequestsByPriority(prioChar - '0');
        if (!askQuestion("Посмотреть заявки с другим приоритетом?")) return;
    }
}

// handleComplete — обработчик завершения активной заявки
static void handleComplete(MaintenanceSystem& system) {
    while (true) {
        clearScreen();
        cout << "=== ЗАВЕРШЕНИЕ АКТИВНОЙ ЗАЯВКИ ===\n\n";
        cout << "[ИНФО] Ниже показаны только АКТИВНЫЕ заявки, которые можно завершить:\n\n";
        showRequestsTable(system, "АКТИВНЫЕ ЗАЯВКИ:\n", true, Status::Active);
        cout << "Введите номер заявки для завершения и нажмите Enter.\n";
        cout << "Для возврата в главное меню введите 0 и нажмите Enter.\n\n";
        int id = readRequestId("Введите номер заявки: ", system);
        if (id == -1) return;
        if (id == -2) continue;
        system.completeRequest(id);
        if (!askQuestion("Завершить еще одну заявку?")) return;
    }
}

// handleLoadFile — обработчик загрузки данных из файла (конфликты ID + режим замены/объединения)
static void handleLoadFile(MaintenanceSystem& system) {
    clearScreen();
    cout << "=== ЗАГРУЗКА ИЗ ТЕКСТОВОГО ФАЙЛА ===\n\n";

    // Получаем список файлов, содержащих хотя бы одну валидную заявку
    vector<string> files = getValidSaveFiles();
    if (files.empty()) {
        cout << "[ИНФО] В текущей директории нет файлов с корректными данными для загрузки.\n";
        waitForEnter("Для возврата в главное меню нажмите Enter...");
        return;
    }

    // Единая точка отмены загрузки
    auto cancelLoad = []() {
        cout << "\nЗагрузка отменена.\n";
        waitForEnter();
        };

    printFileList(files, "Доступные файлы с корректными данными:");
    cout << "Введите номер файла для загрузки и нажмите Enter.\n";
    cout << "Для возврата в главное меню введите 0.\n\n";
    cout << "Ваш выбор: ";

    // Цикл ввода номера файла с повтором при неверном значении
    int choice = 0;
    while (true) {
        string input = readNumberInput("");
        if (input.empty() || input == "0") {
            cancelLoad();
            return;
        }
        choice = stoi(input);
        if (choice >= 1 && choice <= (int)files.size()) break;
        cout << "\n[ОШИБКА] Неверный номер файла.\n";
        cout << "  1. Повторить ввод\n";
        cout << "  0. Выйти в главное меню\n";
        cout << "Ваш выбор: ";
        if (readMenuDigit("01") == '0') {
            cancelLoad();
            return;
        }
        cout << "\nВведите номер файла для загрузки и нажмите Enter: ";
    }

    // Парсим выбранный файл в вектор заявок (без добавления в базу)
    vector<Request> fileRequests;
    int skippedLines = 0;
    if (!system.parseFileToRequests(files[choice - 1], fileRequests, skippedLines) || fileRequests.empty()) {
        cout << "\n[ОШИБКА] Не удалось прочитать файл.\n";
        waitForEnter();
        return;
    }

    // Проверяем конфликты ID между заявками из файла и текущей базой
    vector<int> idConflicts = system.findIdConflicts(fileRequests);
    if (!idConflicts.empty()) {
        cout << "\n[ВНИМАНИЕ] Обнаружены заявки с одинаковыми ID в файле и в текущей базе:\n";
        for (int id : idConflicts) {
            cout << "  - Заявка #" << id << "\n";
        }
        cout << "\nID должен быть уникальным. Выберите действие:\n";
        cout << "  1. Заменить заявки в базе на заявки из файла\n";
        cout << "  0. Отменить загрузку\n\n";
        cout << "Ваш выбор: ";
        if (readMenuDigit("01") == '0') {
            cancelLoad();
            return;
        }
        // Удаляем из базы заявки, чьи ID конфликтуют с файлом
        for (int id : idConflicts) system.deleteRequest(id);
        cout << "\nКонфликтующие заявки удалены из базы.\n";
    }

    // Выбор режима загрузки: замена всех данных или объединение с текущими
    cout << "\nВыберите действие:\n";
    cout << "[ВНИМАНИЕ] При выборе пункта 1 текущие данные в памяти будут утеряны.\n";
    cout << "  1. Заменить текущие данные данными из файла\n";
    cout << "  2. Объединить с текущими данными в памяти\n";
    cout << "  0. Отмена\n\n";
    cout << "Ваш выбор: ";
    char action = readMenuDigit("012");
    if (action == '0') {
        cancelLoad();
        return;
    }

    // Загружаем заявки с обработкой дубликатов (action == '2' означает режим объединения)
    string error;
    if (system.loadRequestsFromVector(fileRequests, action == '2', error, skippedLines)) {
        cout << "\n[УСПЕХ] " << error << "\n";
    }
    else {
        cout << "\n[ОШИБКА] " << error << "\n";
    }
    waitForEnter();
}

// handleSaveFile — обработчик сохранения данных в файл (перезапись или создание нового)
static void handleSaveFile(MaintenanceSystem& system) {
    clearScreen();
    cout << "=== СОХРАНЕНИЕ В ТЕКСТОВЫЙ ФАЙЛ ===\n\n";

    // Получаем все .txt файлы для возможности перезаписи существующего
    vector<string> files = getAllTxtFiles();
    printFileList(files, "Доступные файлы .txt в текущей директории:");
    cout << "Введите номер файла из списка для перезаписи, или введите новое имя файла (например, data) для создания.\n";
    cout << "Для возврата в главное меню введите 0 и нажмите Enter.\n\n";
    cout << "Ваш выбор или новое имя: ";

    // Посимвольный ввод: допускаются цифры, буквы, '_' и '-'
    string input;
    while (true) {
        unsigned char uc = static_cast<unsigned char>(readKey());
        if (uc == 13) {
            cout << "\n";
            break;
        }
        if (uc == 8) {
            backspace(input);
            continue;
        }
        if (isDigit(uc) || isLatinLetter(uc) || isCyrillicLetter(uc) || uc == '_' || uc == '-') {
            input += static_cast<char>(uc);
            cout << static_cast<char>(uc);
        }
    }

    if (input == "0" || input.empty()) {
        cout << "\nСохранение отменено.\n";
        waitForEnter();
        return;
    }

    // Определяем, является ли ввод числом (выбор из списка) или строкой (новое имя)
    // Ведущий ноль означает, что это имя файла, а не номер из списка
    bool isNumber = input[0] != '0' && all_of(input.begin(), input.end(),
        [](char c) { return isDigit(static_cast<unsigned char>(c)); });

    string finalFilename;
    if (isNumber) {
        int choice = stoi(input);
        // Если номер в диапазоне списка — перезаписываем существующий файл
        if (choice >= 1 && choice <= (int)files.size()) finalFilename = files[choice - 1];
        else finalFilename = normalizeFileName(input);
    }
    else {
        finalFilename = normalizeFileName(input); // Добавляем .txt к новому имени
    }

    string error;
    if (system.saveToUserFile(finalFilename, error)) {
        cout << "\n[УСПЕХ] Заявки успешно сохранены в файл \"" << finalFilename << "\".\n";
    }
    else {
        cout << "\n[ОШИБКА] " << error << "\n";
    }
    waitForEnter();
}

// handleExit — обработчик выхода из программы с выбором режима сохранения
static void handleExit(MaintenanceSystem& system, bool& running) {
    clearScreen();
    cout << "=== ЗАВЕРШЕНИЕ РАБОТЫ ПРОГРАММЫ ===\n\n";
    cout << "Пожалуйста, выберите действие:\n";
    cout << "[ВНИМАНИЕ] При выборе пункта 2 несохранённые изменения будут потеряны.\n";
    cout << "  1. Сохранить все изменения и выйти\n";
    cout << "  2. Выйти без сохранения\n";
    cout << "  0. Отмена, вернуться в программу\n\n";
    cout << "Ваш выбор: ";
    char choice = readMenuDigit("012");
    if (choice == '1') {
        system.setSaveOnExit(true);
        cout << "\nДанные успешно сохранены. До свидания!\n";
        running = false;
    }
    else if (choice == '2') {
        system.setSaveOnExit(false);
        cout << "\nИзменения не сохранены. До свидания!\n";
        running = false;
    }
    else {
        cout << "\nВозврат в главное меню.\n";
        waitForEnter("Для продолжения нажмите Enter...");
    }
}

// runMainLoop — главный цикл программы, отображает меню и вызывает обработчики
void runMainLoop(MaintenanceSystem& system) {
    bool running = true;
    while (running) {
        clearScreen();
        showMainMenu();
        int choice = readMenuChoice();
        // Диспетчеризация: вызов обработчика в зависимости от выбранного пункта
        switch (choice) {
        case 1: handleCreate(system); break;
        case 2: handleUpdate(system); break;
        case 3: handleDelete(system); break;
        case 4: handleSelectNext(system); break;
        case 5: handleViewByStatus(system); break;
        case 6: handleSearch(system); break;
        case 7: handleViewByPriority(system); break;
        case 8: handleComplete(system); break;
        case 9: handleLoadFile(system); break;
        case 10: handleSaveFile(system); break;
        case 0: handleExit(system, running); break;
        default:
            cout << "\n[ОШИБКА] Неверный выбор.\n";
            waitForEnter("Для продолжения нажмите Enter...");
        }
    }
}