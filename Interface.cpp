#include "Interface.h"
#include "System.h"
#include <iostream>
#include <conio.h>
#include <windows.h>
#include <iomanip>
#include <algorithm>
#include <functional>
#include <fstream>

// clearScreen — очищает консоль
static void clearScreen() { system("cls"); }

// setupConsole — настраивает кодировку консоли для корректного отображения кириллицы
void setupConsole() {
    SetConsoleOutputCP(1251);
    SetConsoleCP(1251);
    system("chcp 1251 > nul");
}

// waitForEnter — ожидает нажатия Enter с выводом приглашения
static void waitForEnter(const std::string& prompt = "Для продолжения нажмите Enter...") {
    std::cout << "\n" << prompt;
    while (_getch() != 13) {}
    std::cout << "\n";
}

// readKey — считывает одно нажатие клавиши, пропуская двухбайтовые расширенные клавиши
static int readKey() {
    while (true) {
        int key = _getch();
        // Расширенная клавиша приходит двумя байтами: если второй ждёт в буфере - пропускаем оба
        if ((key == 0 || key == 224) && _kbhit()) {
            _getch();
            continue;
        }
        return key;
    }
}

// backspace — удаляет последний символ строки и стирает его на экране
static void backspace(std::string& s) {
    if (!s.empty()) {
        s.pop_back();
        std::cout << "\b \b";
    }
}

// fileExists — проверяет наличие файла по имени
static bool fileExists(const std::string& filename) {
    std::ifstream file(filename);
    return file.good();
}

// readMenuDigit — считывает одну цифру из разрешённого набора без ожидания Enter
static char readMenuDigit(const std::string& allowed) {
    while (true) {
        unsigned char c = static_cast<unsigned char>(readKey());
        char lower = static_cast<char>(c);
        // Приведение к нижнему регистру для регистронезависимого сравнения
        if (lower >= 'A' && lower <= 'Z') lower = lower - 'A' + 'a';
        if (allowed.find(lower) != std::string::npos) {
            std::cout << static_cast<char>(c) << "\n";
            return lower;
        }
    }
}

// readNumberInput — считывает числовую строку (только цифры, Enter, Backspace), не более 9 цифр
static std::string readNumberInput(const std::string& prompt) {
    std::cout << prompt;
    std::string result;
    while (true) {
        unsigned char uc = static_cast<unsigned char>(readKey());
        if (uc == 13) {
            std::cout << "\n";
            return result;
        }
        if (uc == 8) {
            backspace(result);
            continue;
        }
        // Ограничение длины защищает stoi от переполнения int
        if (isDigit(uc) && result.size() < 9) {
            result += static_cast<char>(uc);
            std::cout << static_cast<char>(uc);
        }
    }
}

// readMenuChoice — считывает выбор пункта главного меню (0-9 или 10)
static int readMenuChoice() {
    std::string result;
    while (true) {
        unsigned char uc = static_cast<unsigned char>(readKey());
        if (uc == 13) {
            // Допускаем: одиночная цифра или "10"
            if (result == "10" || (result.length() == 1 && result[0] >= '0' && result[0] <= '9')) {
                std::cout << "\n";
                return std::stoi(result);
            }
            continue;
        }
        if (uc == 8) {
            backspace(result);
            continue;
        }
        if (isDigit(uc)) {
            char c = static_cast<char>(uc);
            // Первая цифра - любая, вторая - только '0' после '1' (для ввода "10")
            if (result.empty() && c >= '0' && c <= '9') {
                result += c;
                std::cout << c;
            }
            else if (result == "1" && c == '0') {
                result += c;
                std::cout << c;
            }
        }
    }
}

// normalizeFileName — добавляет расширение .txt к имени файла, если его нет
static std::string normalizeFileName(const std::string& name) {
    if (name.length() < 4 || name.substr(name.length() - 4) != ".txt")
        return name + ".txt";
    return name;
}

// readFilteredInput — считывает строку с клавиатуры с фильтрацией по заданному типу
static std::string readFilteredInput(const std::string& prompt, FilterType type) {
    std::cout << prompt;
    std::string result;
    while (true) {
        unsigned char uc = static_cast<unsigned char>(readKey());

        if (uc == 13) {
            std::cout << "\n";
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
            // Быстрый выход по '0' в пустом поле - сигнал возврата в меню
            if (uc == '0' && result.empty()) {
                std::cout << "0\n";
                return "0";
            }
            if (uc == ' ') allow = !result.empty() && result.back() != ' ';
            else allow = isCyrillicLetter(uc) || isLatinLetter(uc) ||
                uc == ',' || uc == '.' || uc == '-' || uc == '!' || uc == '?';
        }
        else if (type == FilterType::FullNameOnly) {
            if (uc == '0' && result.empty()) {
                std::cout << "0\n";
                return "0";
            }
            // Пробел и дефис запрещены в начале и после пробела/дефиса
            if (uc == ' ') allow = !result.empty() && result.back() != ' ' && result.back() != '-';
            else if (uc == '-') allow = !result.empty() && result.back() != ' ' && result.back() != '-';
            else allow = isCyrillicLetter(uc) || isLatinLetter(uc);

            // Автоматическая капитализация: после пробела/дефиса - заглавная, иначе - строчная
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
            std::cout << static_cast<char>(finalChar);
        }
    }
}

// askQuestion — задаёт вопрос с вариантами ответа "да/нет"
static bool askQuestion(const std::string& question) {
    std::cout << question << " (1 - да, 0 - нет): ";
    return readMenuDigit("01") == '1';
}

// FieldSpec — описание экрана ввода одного поля: заголовок, правила, фильтр и валидатор
struct FieldSpec {
    std::string title;                              // Название поля в шапке экрана
    std::vector<std::string> rules;                 // Строки правил ввода
    std::string prompt;                             // Приглашение перед вводом
    FilterType filter;                              // Тип посимвольной фильтрации
    std::function<bool(const std::string&, std::string&)> validate; // Валидатор: true при успехе, иначе заполняет msg
    bool topError;                                  // true: ошибка сверху без ожидания; false: снизу с ожиданием
    bool trim;                                      // Убирать ли хвостовые пробелы перед проверкой
    std::string emptyMsg;                           // Сообщение для пустого ввода (пусто = проверить валидатором)
};

// readValidatedField — общий экран ввода поля с валидацией и повтором при ошибке
static std::string readValidatedField(const std::string& header, const FieldSpec& spec) {
    std::string result, errorMsg;
    while (true) {
        clearScreen();
        std::cout << header << "\n\n";
        std::cout << "--- " << spec.title << " ---\n\n";
        if (spec.topError && !errorMsg.empty()) std::cout << "[ОШИБКА] " << errorMsg << "\n\n";
        std::cout << "Правила ввода:\n";
        for (const auto& rule : spec.rules) std::cout << "  - " << rule << "\n";
        std::cout << "\n";
        std::cout << spec.prompt;
        result = readFilteredInput("", spec.filter);
        if (result == "0") return "";
        if (spec.trim) while (!result.empty() && result.back() == ' ') result.pop_back();
        if (!spec.emptyMsg.empty() && result.empty()) errorMsg = spec.emptyMsg;
        else if (spec.validate(result, errorMsg)) return result;
        if (spec.topError) continue; // Ошибка уже будет показана сверху на следующем круге
        std::cout << "\n[ОШИБКА] " << errorMsg << "\n";
        std::cout << "Попробуйте ввести еще раз.\n\n";
        waitForEnter();
        errorMsg.clear();
    }
}

// readDate — запрашивает дату создания с валидацией формата и диапазона
static std::string readDate(const std::string& header) {
    return readValidatedField(header, { "ВВОД ДАТЫ",
        { "Формат: ДД.ММ.ГГГГ (1926-2026гг).", "Для возврата в главное меню введите 0 и нажмите Enter." },
        "Введите дату создания: ", FilterType::Date,
        [](const std::string& s, std::string& msg) { return validateDate(s, msg) == 0; },
        true, false, "" });
}

// readEquipment — запрашивает наименование оборудования с валидацией
static std::string readEquipment(const std::string& header) {
    return readValidatedField(header, { "ВВОД НАИМЕНОВАНИЯ ОБОРУДОВАНИЯ",
        { "Разрешены русские и латинские буквы, цифры, спецсимволы.", "Для возврата в главное меню введите 0 и нажмите Enter." },
        "Введите наименование: ", FilterType::TextWithSingleSpaces,
        [](const std::string& s, std::string& msg) {
            if (isValidEquipment(s)) return true;
            msg = "Обнаружены недопустимые символы.";
            return false;
        },
        false, false, "Поле не может быть пустым." });
}

// readProblem — запрашивает описание неисправности с валидацией и обрезкой хвостовых пробелов
static std::string readProblem(const std::string& header) {
    return readValidatedField(header, { "ВВОД ОПИСАНИЯ НЕИСПРАВНОСТИ",
        { "Разрешены буквы и знаки препинания.", "Для возврата в главное меню введите 0." },
        "Введите описание: ", FilterType::TextWithCommas,
        [](const std::string& s, std::string& msg) {
            if (isValidProblem(s)) return true;
            msg = "Обнаружены недопустимые символы (например, цифры).";
            return false;
        },
        false, true, "Поле не может быть пустым." });
}

// readFullName — запрашивает ФИО ответственного лица с валидацией и автокапитализацией
static std::string readFullName(const std::string& header) {
    return readValidatedField(header, { "ВВОД ФИО ОТВЕТСТВЕННОГО ЛИЦА",
        { "Формат: Фамилия Имя Отчество.", "Для возврата в главное меню введите 0." },
        "Введите ФИО: ", FilterType::FullNameOnly,
        [](const std::string& s, std::string& msg) {
            if (isValidFullName(s)) return true;
            msg = "Неверный формат. Ожидается ровно 3 слова (Фамилия Имя Отчество).";
            return false;
        },
        true, false, "Поле не может быть пустым." });
}

// readUpdateField — ввод поля при редактировании: пустое значение оставляет прежнее; trim обрезает хвостовые пробелы
static bool readUpdateField(const std::string& prompt, FilterType filter,
    std::function<bool(const std::string&, std::string&)> validate, std::string& out, bool trim = false) {
    std::cout << prompt;
    out = readFilteredInput("", filter);
    if (out == "0") return false;
    if (trim) while (!out.empty() && out.back() == ' ') out.pop_back();
    if (out.empty()) return true; // Пустой ввод - оставляем прежнее значение
    std::string msg;
    if (validate(out, msg)) return true;
    std::cout << "\n[ОШИБКА] " << msg << "\n";
    waitForEnter();
    return false;
}

// printFileList — выводит нумерованный список файлов с заголовком
static void printFileList(const std::vector<std::string>& files, const std::string& header) {
    std::cout << header << "\n";
    if (files.empty()) {
        std::cout << "  (Список пуст)\n";
    }
    else {
        for (size_t i = 0; i < files.size(); ++i) {
            std::cout << "  " << (i + 1) << ". " << files[i] << "\n";
        }
    }
    std::cout << "\n";
}

// readRequestId — запрашивает ID заявки с проверкой её существования в системе
static int readRequestId(const std::string& prompt, MaintenanceSystem& system) {
    std::cout << prompt;
    std::string idStr = readNumberInput("");
    if (idStr == "0" || idStr.empty()) return -1;
    int id = std::stoi(idStr);
    if (!system.requestExists(id)) {
        std::cout << "[ОШИБКА] Заявка #" << id << " не найдена.\n";
        waitForEnter();
        return -2;
    }
    return id;
}

// showRequestsTable — выводит таблицу заявок с фильтрацией по статусу
static void showRequestsTable(const MaintenanceSystem& system, const std::string& title, bool useFilter, Status filter) {
    std::vector<Request> requests = system.getAllRequests();
    std::cout << title << "\n";
    std::cout << std::left << std::setw(6) << "ID" << std::setw(20) << "Оборудование" << std::setw(13) << "Приоритет" << "Статус\n";
    std::cout << std::string(50, '-') << "\n";
    bool found = false;
    for (const auto& req : requests) {
        if (useFilter && req.status != filter) continue;
        // Обрезаем длинные названия оборудования, добавляя "..."
        std::string eqName = req.equipmentName;
        if (eqName.length() > 18) eqName = eqName.substr(0, 15) + "...";
        std::cout << std::left << std::setw(6) << req.id;
        std::cout << std::setw(20) << eqName;
        std::cout << std::setw(13) << req.priority;
        std::cout << req.getStatusString() << "\n";
        found = true;
    }
    if (!found) std::cout << "(Список пуст)\n";
    std::cout << "\n";
}

// showAllRequests — выводит таблицу всех заявок в системе
static void showAllRequests(const MaintenanceSystem& system) {
    showRequestsTable(system, "ТЕКУЩИЙ СПИСОК ЗАЯВОК:\n", false, Status::New);
}

// showMainMenu — выводит главное меню программы
static void showMainMenu() {
    std::cout << "\n===========================================================\n";
    std::cout << "   СИСТЕМА ОБРАБОТКИ ЗАЯВОК НА ТЕХНИЧЕСКОЕ ОБСЛУЖИВАНИЕ\n";
    std::cout << "===========================================================\n";
    std::cout << "  1.  Создать новую заявку\n";
    std::cout << "  2.  Изменить информацию о заявке\n";
    std::cout << "  3.  Удалить заявку\n";
    std::cout << "  4.  Принять заявку в работу\n";
    std::cout << "  5.  Просмотр заявок по статусу\n";
    std::cout << "  6.  Поиск заявки по номеру\n";
    std::cout << "  7.  Вывод заявок заданного приоритета\n";
    std::cout << "  8.  Завершить заявку\n";
    std::cout << "  9.  Загрузить из файла\n";
    std::cout << "  10. Сохранить в файл\n";
    std::cout << "  0.  Выход из программы\n";
    std::cout << "===========================================================\n";
    std::cout << "Выберите пункт меню и нажмите Enter: ";
}

// handleCreate — обработчик создания новой заявки (с проверкой на дубликат)
static void handleCreate(MaintenanceSystem& system) {
    std::string header = "=== СОЗДАНИЕ НОВОЙ ЗАЯВКИ ===";
    while (true) {
        std::string date = readDate(header);
        if (date.empty()) return;
        std::string equipment = readEquipment(header);
        if (equipment.empty()) return;
        std::string problem = readProblem(header);
        if (problem.empty()) return;

        clearScreen();
        std::cout << header << "\n\n";
        std::cout << "--- ВВОД ПРИОРИТЕТА ---\n\n";
        std::cout << "Правила ввода:\n";
        std::cout << "  - Введите число от 1 до 5 (где 5 - наивысший приоритет).\n";
        std::cout << "  - Для возврата в главное меню введите 0.\n\n";
        std::cout << "Введите приоритет: ";
        char prioChar = readMenuDigit("012345");
        if (prioChar == '0') return;
        int priority = prioChar - '0';

        std::string responsible = readFullName(header);
        if (responsible.empty()) return;

        // Проверяем на абсолютный дубликат перед созданием (по всем статусам)
        Request tempReq(0, date, equipment, problem, priority, responsible);
        int duplicateId = system.findDuplicateRequestId(tempReq);
        if (duplicateId != -1) {
            Request dup;
            system.getRequestById(duplicateId, dup);
            clearScreen();
            std::cout << "[ОШИБКА] Такая заявка уже существует в системе (Заявка #" << duplicateId << ")!\n\n";
            std::cout << "Совпадающие поля:\n";
            std::cout << "  Дата:          " << date << "\n";
            std::cout << "  Оборудование:  " << equipment << "\n";
            std::cout << "  Проблема:      " << problem << "\n";
            std::cout << "  Приоритет:     " << priority << "\n";
            std::cout << "  Ответственный: " << responsible << "\n";
            std::cout << "  Статус дубликата: " << dup.getStatusString() << "\n\n";
            std::cout << "  1. Ввести заявку повторно\n";
            std::cout << "  0. Вернуться в главное меню\n\n";
            std::cout << "Ваш выбор: ";
            if (readMenuDigit("01") == '0') return;
            continue; // Возврат к началу цикла создания
        }

        int newId = system.createRequest(date, equipment, problem, priority, responsible);
        clearScreen();
        std::cout << "[УСПЕХ] Заявка #" << newId << " успешно создана и добавлена в очередь.\n";
        system.findRequestById(newId);
        if (!askQuestion("Создать еще одну заявку?")) return;
    }
}

// handleUpdate — обработчик изменения существующей заявки (пустой ввод = прежнее значение)
static void handleUpdate(MaintenanceSystem& system) {
    while (true) {
        clearScreen();
        showAllRequests(system);
        std::cout << "Введите номер заявки для изменения и нажмите Enter.\n";
        std::cout << "Для возврата в главное меню введите 0 и нажмите Enter.\n\n";
        int id = readRequestId("Введите номер заявки: ", system);
        if (id == -1 || id == -2) return; // Отмена или заявка не найдена - выход в меню

        // Получаем текущие данные заявки для частичного обновления
        Request oldReq;
        system.getRequestById(id, oldReq);

        system.findRequestById(id);
        std::cout << "\n--- Ввод новых данных ---\n";
        std::cout << "Нажмите Enter, чтобы оставить прежнее значение.\n";
        std::cout << "Введите 0 и нажмите Enter, чтобы отменить изменение и вернуться в главное меню.\n\n";

        std::string date, equipment, problem, responsible, prioStr;
        if (!readUpdateField("Дата (ДД.ММ.ГГГГ): ", FilterType::Date,
            [](const std::string& s, std::string& m) { return validateDate(s, m) == 0; }, date)) return;
        // Для текстовых полей обрезаем хвостовые пробелы, чтобы запись не отклонялась загрузчиком
        if (!readUpdateField("Оборудование: ", FilterType::TextWithSingleSpaces,
            [](const std::string&, std::string&) { return true; }, equipment, true)) return;
        if (!readUpdateField("Проблема: ", FilterType::TextWithCommas,
            [](const std::string&, std::string&) { return true; }, problem, true)) return;
        if (!readUpdateField("Приоритет (1-5): ", FilterType::DigitsOnly,
            [](const std::string& s, std::string& m) {
                if (isValidPriority(s)) return true;
                m = "Допустимые значения: 1-5.";
                return false;
            }, prioStr)) return;
        if (!readUpdateField("Ответственный (ФИО): ", FilterType::FullNameOnly,
            [](const std::string& s, std::string& m) {
                if (isValidFullName(s)) return true;
                m = "Неверный формат. Ожидается ровно 3 слова.";
                return false;
            }, responsible)) return;
        int finalPriority = prioStr.empty() ? oldReq.priority : std::stoi(prioStr);

        system.updateRequest(id, date, equipment, problem, finalPriority, responsible);
        if (!askQuestion("Изменить еще одну заявку?")) return;
    }
}

// handleDelete — обработчик удаления заявки
static void handleDelete(MaintenanceSystem& system) {
    while (true) {
        clearScreen();
        showAllRequests(system);
        std::cout << "Введите номер заявки для удаления и нажмите Enter.\n";
        std::cout << "Для возврата в главное меню введите 0 и нажмите Enter.\n\n";
        int id = readRequestId("Введите номер заявки: ", system);
        if (id == -1) return;
        if (id == -2) continue;

        system.findRequestById(id);
        std::cout << "\n";
        if (!askQuestion("Вы действительно хотите удалить эту заявку?")) {
            std::cout << "Операция отменена.\n";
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
        std::cout << "=== ПРИНЯТЬ ЗАЯВКУ В РАБОТУ ===\n\n";
        std::cout << "[ВНИМАНИЕ] Система автоматически выберет заявку с наивысшим приоритетом\n";
        std::cout << "из очереди НОВЫХ заявок и изменит её статус на АКТИВНУЮ.\n\n";
        showRequestsTable(system, "ТЕКУЩИЕ НОВЫЕ ЗАЯВКИ:\n", true, Status::New);
        if (!askQuestion("Принять следующую заявку в работу?")) {
            std::cout << "Операция отменена.\n";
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
        std::cout << "--- ПРОСМОТР ЗАЯВОК ПО СТАТУСУ ---\n\n";
        std::cout << "  1. Новые заявки\n";
        std::cout << "  2. Активные заявки\n";
        std::cout << "  3. Завершенные заявки\n";
        std::cout << "  0. Выход в главное меню\n\n";
        std::cout << "Выберите пункт: ";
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
        std::cout << "Введите номер заявки для поиска и нажмите Enter.\n";
        std::cout << "Для возврата в главное меню введите 0 и нажмите Enter.\n\n";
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
        std::cout << "--- ПРОСМОТР ЗАЯВОК ПО ПРИОРИТЕТУ ---\n\n";
        std::cout << "Введите приоритет (1-5) для просмотра заявок, соответствующих ему.\n";
        std::cout << "Для возврата в главное меню введите 0.\n\n";
        std::cout << "Введите приоритет: ";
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
        std::cout << "=== ЗАВЕРШЕНИЕ АКТИВНОЙ ЗАЯВКИ ===\n\n";
        std::cout << "[ИНФО] Ниже показаны только АКТИВНЫЕ заявки, которые можно завершить:\n\n";
        showRequestsTable(system, "АКТИВНЫЕ ЗАЯВКИ:\n", true, Status::Active);
        std::cout << "Введите номер заявки для завершения и нажмите Enter.\n";
        std::cout << "Для возврата в главное меню введите 0 и нажмите Enter.\n\n";
        int id = readRequestId("Введите номер заявки: ", system);
        if (id == -1) return;
        if (id == -2) continue;
        system.completeRequest(id);
        if (!askQuestion("Завершить еще одну заявку?")) return;
    }
}

// handleLoadFile — обработчик загрузки данных из файла
// Режим выбирается ДО любых изменений; конфликты ID удаляются только на этапе commit
static void handleLoadFile(MaintenanceSystem& system) {
    clearScreen();
    std::cout << "=== ЗАГРУЗКА ИЗ ТЕКСТОВОГО ФАЙЛА ===\n\n";

    // Получаем список файлов, содержащих хотя бы одну валидную заявку
    std::vector<std::string> files = getValidSaveFiles();
    if (files.empty()) {
        std::cout << "[ИНФО] В текущей директории нет файлов с корректными данными для загрузки.\n";
        waitForEnter("Для возврата в главное меню нажмите Enter...");
        return;
    }

    // Единая точка отмены загрузки (не изменяет данные)
    auto cancelLoad = []() {
        std::cout << "\nЗагрузка отменена.\n";
        waitForEnter();
        };

    printFileList(files, "Доступные файлы с корректными данными:");
    std::cout << "Введите номер файла для загрузки и нажмите Enter.\n";
    std::cout << "Для возврата в главное меню введите 0.\n\n";
    std::cout << "Ваш выбор: ";

    // Цикл ввода номера файла с повтором при неверном значении
    int choice = 0;
    while (true) {
        std::string input = readNumberInput("");
        if (input.empty() || input == "0") {
            cancelLoad();
            return;
        }
        choice = std::stoi(input);
        if (choice >= 1 && choice <= (int)files.size()) break;
        std::cout << "\n[ОШИБКА] Неверный номер файла.\n";
        std::cout << "  1. Повторить ввод\n";
        std::cout << "  0. Выйти в главное меню\n";
        std::cout << "Ваш выбор: ";
        if (readMenuDigit("01") == '0') {
            cancelLoad();
            return;
        }
        std::cout << "\nВведите номер файла для загрузки и нажмите Enter: ";
    }

    // Парсим выбранный файл в вектор заявок (без добавления в базу)
    std::vector<Request> fileRequests;
    int skippedLines = 0;
    if (!system.parseFileToRequests(files[choice - 1], fileRequests, skippedLines) || fileRequests.empty()) {
        std::cout << "\n[ОШИБКА] Не удалось прочитать файл.\n";
        waitForEnter();
        return;
    }

    // Сначала выбираем режим загрузки; отмена здесь ничего не удаляет
    std::cout << "\nВыберите действие:\n";
    std::cout << "[ВНИМАНИЕ] При выборе пункта 1 текущие данные в памяти будут утеряны.\n";
    std::cout << "  1. Заменить текущие данные данными из файла\n";
    std::cout << "  2. Объединить с текущими данными в памяти\n";
    std::cout << "  0. Отмена\n\n";
    std::cout << "Ваш выбор: ";
    char action = readMenuDigit("012");
    if (action == '0') {
        cancelLoad();
        return;
    }
    bool merge = (action == '2');

    // Конфликты ID актуальны только при объединении; спрашиваем до изменений
    bool replaceConflicts = false;
    if (merge) {
        std::vector<int> idConflicts = system.findImportIdConflicts(fileRequests, true);
        if (!idConflicts.empty()) {
            std::cout << "\n[ВНИМАНИЕ] Обнаружены заявки с одинаковыми ID в файле и в текущей базе:\n";
            for (int id : idConflicts) {
                std::cout << "  - Заявка #" << id << "\n";
            }
            std::cout << "\nID должен быть уникальным. Выберите действие:\n";
            std::cout << "  1. Заменить заявки в базе на заявки из файла\n";
            std::cout << "  0. Отменить загрузку\n\n";
            std::cout << "Ваш выбор: ";
            if (readMenuDigit("01") == '0') {
                cancelLoad();
                return;
            }
            replaceConflicts = true;
        }
    }

    // Commit: все изменения базы выполняются внутри загрузки после всех точек отмены
    std::string error;
    if (system.loadRequestsFromVector(fileRequests, merge, error, skippedLines, replaceConflicts)) {
        std::cout << "\n[УСПЕХ] " << error << "\n";
    }
    else {
        std::cout << "\n[ОШИБКА] " << error << "\n";
    }
    waitForEnter();
}

// handleSaveFile — обработчик сохранения данных в файл (перезапись или создание нового)
static void handleSaveFile(MaintenanceSystem& system) {
    clearScreen();
    std::cout << "=== СОХРАНЕНИЕ В ТЕКСТОВЫЙ ФАЙЛ ===\n\n";

    // Получаем все .txt файлы для возможности перезаписи существующего
    std::vector<std::string> files = getAllTxtFiles();
    printFileList(files, "Доступные файлы .txt в текущей директории:");
    std::cout << "Введите номер файла из списка для перезаписи, или введите новое имя файла (например, data) для создания.\n";
    std::cout << "Для возврата в главное меню введите 0 и нажмите Enter.\n\n";
    std::cout << "Ваш выбор или новое имя: ";

    // Посимвольный ввод: допускаются цифры, буквы, '_' и '-'
    std::string input;
    while (true) {
        unsigned char uc = static_cast<unsigned char>(readKey());
        if (uc == 13) {
            std::cout << "\n";
            break;
        }
        if (uc == 8) {
            backspace(input);
            continue;
        }
        if (isDigit(uc) || isLatinLetter(uc) || isCyrillicLetter(uc) || uc == '_' || uc == '-') {
            input += static_cast<char>(uc);
            std::cout << static_cast<char>(uc);
        }
    }

    if (input == "0" || input.empty()) {
        std::cout << "\nСохранение отменено.\n";
        waitForEnter();
        return;
    }

    // Определяем, является ли ввод числом (выбор из списка) или строкой (новое имя)
    // Ведущий ноль означает, что это имя файла, а не номер из списка
    bool isNumber = input[0] != '0' && std::all_of(input.begin(), input.end(),
        [](char c) { return isDigit(static_cast<unsigned char>(c)); });

    std::string finalFilename;
    if (isNumber) {
        int choice = std::stoi(input);
        // Если номер в диапазоне списка - перезаписываем существующий файл
        if (choice >= 1 && choice <= (int)files.size()) finalFilename = files[choice - 1];
        else finalFilename = normalizeFileName(input);
    }
    else {
        finalFilename = normalizeFileName(input); // Добавляем .txt к новому имени
    }

    // Перед перезаписью существующего файла показываем, сколько данных будет заменено
    if (fileExists(finalFilename)) {
        std::vector<Request> existing;
        int skippedExisting = 0;
        system.parseFileToRequests(finalFilename, existing, skippedExisting);
        std::cout << "\n[ВНИМАНИЕ] Файл \"" << finalFilename << "\" уже существует.\n";
        std::cout << "Корректных записей в файле: " << existing.size() << "\n";
        std::cout << "Записей в памяти программы: " << system.getRequestCount() << "\n";
        std::cout << "Перезапись полностью заменит содержимое файла данными из памяти.\n";
        std::cout << "Предыдущая версия файла будет сохранена как \"" << finalFilename << ".bak\".\n";
        std::cout << "  1. Перезаписать файл\n";
        std::cout << "  0. Отменить сохранение\n\n";
        std::cout << "Ваш выбор: ";
        if (readMenuDigit("01") == '0') {
            std::cout << "\nСохранение отменено.\n";
            waitForEnter();
            return;
        }
    }

    std::string error;
    if (system.saveToUserFile(finalFilename, error)) {
        std::cout << "\n[УСПЕХ] Заявки успешно сохранены в файл \"" << finalFilename << "\".\n";
    }
    else {
        std::cout << "\n[ОШИБКА] " << error << "\n";
    }
    waitForEnter();
}

// handleExit — обработчик выхода; сохранение выполняется явно с проверкой результата
static void handleExit(MaintenanceSystem& system, bool& running) {
    clearScreen();
    std::cout << "=== ЗАВЕРШЕНИЕ РАБОТЫ ПРОГРАММЫ ===\n\n";
    std::cout << "Пожалуйста, выберите действие:\n";
    std::cout << "[ВНИМАНИЕ] При выборе пункта 2 несохранённые изменения будут потеряны.\n";
    std::cout << "  1. Сохранить все изменения и выйти\n";
    std::cout << "  2. Выйти без сохранения\n";
    std::cout << "  0. Отмена, вернуться в программу\n\n";
    std::cout << "Ваш выбор: ";
    char choice = readMenuDigit("012");
    if (choice == '1') {
        // Сохраняем сразу и проверяем результат, а не полагаемся на деструктор
        std::string error;
        if (system.saveToUserFile("requests.txt", error)) {
            system.setSaveOnExit(false); // Повторное автосохранение не нужно
            std::cout << "\nДанные успешно сохранены. До свидания!\n";
            running = false;
        }
        else {
            std::cout << "\n[ОШИБКА] Не удалось сохранить данные. " << error << "\n";
            std::cout << "Попробуйте снова или выйдите без сохранения.\n";
            waitForEnter();
        }
    }
    else if (choice == '2') {
        system.setSaveOnExit(false);
        std::cout << "\nИзменения не сохранены. До свидания!\n";
        running = false;
    }
    else {
        std::cout << "\nВозврат в главное меню.\n";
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
            std::cout << "\n[ОШИБКА] Неверный выбор.\n";
            waitForEnter("Для продолжения нажмите Enter...");
        }
    }
}