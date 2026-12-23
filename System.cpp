#include "System.h"
#include <windows.h>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <cstdio>

// isCyrillicLetter — проверяет, является ли символ кириллической буквой (Windows-1251 и DOS-866)
bool isCyrillicLetter(unsigned char c) {
    // Windows-1251: А-я (0xC0-0xFF), Ё (0xA8), ё (0xB8)
    if ((c >= 0xC0 && c <= 0xFF) || c == 0xA8 || c == 0xB8) return true;
    // DOS-866: А-я (0x80-0xAF), но исключаем 0x9D (символ №); Ё (0xF0), ё (0xF1)
    if ((c >= 0x80 && c <= 0x9C) || (c >= 0x9E && c <= 0xAF) || c == 0xF0 || c == 0xF1) return true;
    return false;
}

// isLatinLetter — проверяет, является ли символ латинской буквой
bool isLatinLetter(unsigned char c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

// isDigit — проверяет, является ли символ цифрой
bool isDigit(unsigned char c) {
    return c >= '0' && c <= '9';
}

// isSpecialChar — проверяет, является ли символ допустимым спецсимволом
bool isSpecialChar(unsigned char c) {
    return c == '-' || c == '_' || c == '.' || c == '/' ||
        c == '(' || c == ')' || c == ':' || c == ',' || c == '#';
}

// isLeapYear — проверяет, является ли год високосным
bool isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

// validateDate — валидирует дату в формате ДД.ММ.ГГГГ
int validateDate(const std::string& date, std::string& errorMsg) {
    if (date.length() != 10) {
        errorMsg = "Неверный формат. Ожидается строго ДД.ММ.ГГГГ";
        return 1;
    }
    if (date[2] != '.' || date[5] != '.') {
        errorMsg = "Неверный формат. Ожидается строго ДД.ММ.ГГГГ";
        return 1;
    }
    // Все позиции кроме разделителей должны быть цифрами (защита stoi от мусора)
    for (int i = 0; i < 10; i++) {
        if (i == 2 || i == 5) continue;
        if (!isDigit(static_cast<unsigned char>(date[i]))) {
            errorMsg = "Неверный формат. Ожидается строго ДД.ММ.ГГГГ";
            return 1;
        }
    }
    int day = std::stoi(date.substr(0, 2));
    int month = std::stoi(date.substr(3, 2));
    int year = std::stoi(date.substr(6, 4));
    if (year < 1926 || year > 2026) {
        errorMsg = "Год вне допустимого диапазона (1926-2026гг).";
        return 2;
    }
    if (month < 1 || month > 12) {
        errorMsg = "Месяц вне допустимого диапазона (01-12).";
        return 2;
    }
    // Количество дней в каждом месяце (индекс 0 - заглушка для удобства индексации)
    int daysInMonth[] = { 0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    int maxDays = daysInMonth[month];
    // Корректировка для февраля в високосном году
    if (month == 2 && isLeapYear(year)) maxDays = 29;
    if (day < 1 || day > maxDays) {
        errorMsg = "День вне допустимого диапазона для указанного месяца.";
        return 2;
    }
    return 0;
}

// isValidTextWith — общая проверка текстового поля: непустое, без двойных/краевых пробелов
bool isValidTextWith(const std::string& text, bool (*charAllowed)(unsigned char)) {
    if (text.empty()) return false;
    bool lastWasSpace = true; // Запрещает пробел в начале
    for (char ch : text) {
        unsigned char c = static_cast<unsigned char>(ch);
        if (c == ' ') {
            if (lastWasSpace) return false; // Два пробела подряд - ошибка
            lastWasSpace = true;
        }
        else {
            if (!charAllowed(c)) return false; // Недопустимый символ
            lastWasSpace = false;
        }
    }
    return !lastWasSpace; // Запрещаем пробел в конце
}

// isValidEquipment — валидирует наименование оборудования
bool isValidEquipment(const std::string& equipment) {
    return isValidTextWith(equipment, [](unsigned char c) {
        return isLatinLetter(c) || isCyrillicLetter(c) || isDigit(c) || isSpecialChar(c);
        });
}

// isValidProblem — валидирует описание неисправности
bool isValidProblem(const std::string& problem) {
    return isValidTextWith(problem, [](unsigned char c) {
        return isCyrillicLetter(c) || isLatinLetter(c) ||
            c == ',' || c == '.' || c == '-' || c == '!' || c == '?';
        });
}

// isValidFullName — валидирует ФИО ответственного лица
bool isValidFullName(const std::string& fullName) {
    if (fullName.empty()) return false;
    int wordCount = 0;
    bool inWord = false;
    bool lastWasSpace = true;
    for (size_t i = 0; i < fullName.length(); i++) {
        unsigned char c = static_cast<unsigned char>(fullName[i]);
        if (c == ' ') {
            if (lastWasSpace) return false;
            lastWasSpace = true;
            inWord = false;
            continue;
        }
        if (isCyrillicLetter(c) || isLatinLetter(c)) {
            if (!inWord) { wordCount++; inWord = true; }
            lastWasSpace = false;
            continue;
        }
        // Дефис допускается только внутри слова, между буквами
        if (c == '-' && inWord && i + 1 < fullName.length()) {
            unsigned char nextC = static_cast<unsigned char>(fullName[i + 1]);
            if (nextC == ' ') return false;
            if (isCyrillicLetter(nextC) || isLatinLetter(nextC)) {
                continue;
            }
        }
        return false;
    }
    return wordCount == 3 && !lastWasSpace;
}

// isValidPriority — проверяет, что строка содержит одну цифру от 1 до 5
bool isValidPriority(const std::string& s) {
    return s.length() == 1 && s[0] >= '1' && s[0] <= '5';
}

// sameContent — сравнивает две заявки по содержимому (без учёта ID и статуса)
static bool sameContent(const Request& a, const Request& b) {
    return a.creationDate == b.creationDate &&
        a.equipmentName == b.equipmentName &&
        a.problemDescription == b.problemDescription &&
        a.priority == b.priority &&
        a.responsiblePerson == b.responsiblePerson;
}

// trimTrailingSpaces — убирает хвостовые пробелы (спасает записи, сохранённые со пробелом в конце)
static void trimTrailingSpaces(std::string& s) {
    while (!s.empty() && s.back() == ' ') s.pop_back();
}

// fileExists — проверяет наличие файла по имени
static bool fileExists(const std::string& filename) {
    std::ifstream file(filename);
    return file.good();
}

// parseRequestLine — разбирает одну строку файла в заявку и валидирует её поля
bool parseRequestLine(const std::string& line, Request& out) {
    std::istringstream iss(line);
    std::string token;
    std::vector<std::string> tokens;
    while (std::getline(iss, token, '|')) tokens.push_back(token);
    if (tokens.size() < 7) return false;
    try {
        out.id = std::stoi(tokens[0]);
        out.creationDate = tokens[1];
        out.equipmentName = tokens[2];
        out.problemDescription = tokens[3];
        out.priority = std::stoi(tokens[4]);
        out.responsiblePerson = tokens[5];
        out.status = Request::parseStatus(tokens[6]);
        if (out.priority < 1 || out.priority > 5) return false;
        // Обрезаем хвостовые пробелы, чтобы не отклонять целиком валидную запись
        trimTrailingSpaces(out.equipmentName);
        trimTrailingSpaces(out.problemDescription);
        // Проверяем все текстовые поля через строгие валидаторы
        if (!isValidEquipment(out.equipmentName) || !isValidProblem(out.problemDescription)
            || !isValidFullName(out.responsiblePerson)) return false;
    }
    catch (...) {
        return false; // Любая ошибка парсинга (в т.ч. переполнение stoi) - строка бракуется
    }
    return true;
}

PriorityQueue::PriorityQueue() : head(nullptr) {}
PriorityQueue::~PriorityQueue() { clear(); }

// clear — освобождает всю память, занятую узлами очереди
void PriorityQueue::clear() {
    while (head) {
        QueueNode* tmp = head;
        head = head->next;
        delete tmp;
    }
}

// isEmpty — проверяет, пуста ли очередь
bool PriorityQueue::isEmpty() const { return head == nullptr; }

// insert — вставляет заявку с сохранением сортировки по приоритету (убывание)
void PriorityQueue::insert(const Request& req) {
    QueueNode* newNode = new QueueNode(req);
    // Если очередь пуста или приоритет новой заявки выше первого элемента
    if (!head || req.priority > head->data.priority) {
        newNode->next = head;
        head = newNode;
        return;
    }
    // Ищем место вставки: после последнего элемента с приоритетом >= новому
    QueueNode* current = head;
    while (current->next && current->next->data.priority >= req.priority) {
        current = current->next;
    }
    newNode->next = current->next;
    current->next = newNode;
}

// extract — извлекает первый элемент из очереди (с наивысшим приоритетом)
bool PriorityQueue::extract(Request& outReq) {
    if (!head) return false;
    QueueNode* toDelete = head;
    outReq = head->data;
    head = head->next;
    delete toDelete;
    return true;
}

// removeById — удаляет заявку по её уникальному ID
bool PriorityQueue::removeById(int id) {
    // Проход через указатель-на-указатель: единообразно обрабатывает голову и середину
    for (QueueNode** pp = &head; *pp; pp = &(*pp)->next) {
        if ((*pp)->data.id == id) {
            QueueNode* toDelete = *pp;
            *pp = toDelete->next;
            delete toDelete;
            return true;
        }
    }
    return false;
}

// findById — ищет узел с заявкой по её ID
QueueNode* PriorityQueue::findById(int id) const {
    for (QueueNode* p = head; p; p = p->next) {
        if (p->data.id == id) return p;
    }
    return nullptr;
}

// findNodeInAllQueues — ищет заявку по ID во всех трёх очередях
static QueueNode* findNodeInAllQueues(const PriorityQueue& q1, const PriorityQueue& q2,
    const PriorityQueue& q3, int id) {
    QueueNode* node = q1.findById(id);
    if (!node) node = q2.findById(id);
    if (!node) node = q3.findById(id);
    return node;
}

// Конструктор — инициализирует систему и загружает данные из файла
MaintenanceSystem::MaintenanceSystem() : nextId(1), saveOnExit(true) { loadFromFile("requests.txt"); }
// Деструктор — автоматически сохраняет данные при выходе
MaintenanceSystem::~MaintenanceSystem() { if (saveOnExit) saveToFile("requests.txt"); }

// setSaveOnExit — устанавливает флаг сохранения данных при выходе
void MaintenanceSystem::setSaveOnExit(bool val) { saveOnExit = val; }

// clearAll — полностью очищает все очереди и сбрасывает счётчик ID
void MaintenanceSystem::clearAll() {
    newQueue.clear();
    activeQueue.clear();
    completedQueue.clear();
    nextId = 1;
}

// findQueueByRequestId — находит очередь, в которой содержится заявка с заданным ID
PriorityQueue* MaintenanceSystem::findQueueByRequestId(int id) {
    if (newQueue.findById(id)) return &newQueue;
    if (activeQueue.findById(id)) return &activeQueue;
    if (completedQueue.findById(id)) return &completedQueue;
    return nullptr;
}

// addRequest — вставляет готовую заявку по статусу; пропускает запись с уже существующим ID
void MaintenanceSystem::addRequest(const Request& req) {
    if (requestExists(req.id)) return; // Защита от дублирования ID при загрузке
    if (req.status == Status::New) newQueue.insert(req);
    else if (req.status == Status::Active) activeQueue.insert(req);
    else completedQueue.insert(req);
    if (req.id >= nextId) nextId = req.id + 1;
}

// writeQueueTo — записывает содержимое очереди в поток
void MaintenanceSystem::writeQueueTo(std::ostream& out, const PriorityQueue& q) const {
    for (QueueNode* p = q.head; p; p = p->next) {
        const Request& r = p->data;
        out << r.id << "|" << r.creationDate << "|"
            << r.equipmentName << "|" << r.problemDescription << "|"
            << r.priority << "|" << r.responsiblePerson << "|"
            << r.getStatusString() << "\n";
    }
}

// createRequest — создаёт новую заявку и добавляет её в очередь новых
int MaintenanceSystem::createRequest(const std::string& date, const std::string& equipment,
    const std::string& problem, int priority, const std::string& responsible) {
    int newId = nextId++;
    Request req(newId, date, equipment, problem, priority, responsible);
    newQueue.insert(req);
    return newId;
}

// updateRequest — обновляет данные существующей заявки (пустые строки = оставить прежнее)
bool MaintenanceSystem::updateRequest(int id, const std::string& date, const std::string& equipment,
    const std::string& problem, int priority, const std::string& responsible) {
    PriorityQueue* q = findQueueByRequestId(id);
    if (!q) {
        std::cout << "[ОШИБКА] Заявка #" << id << " не найдена в системе.\n";
        return false;
    }
    QueueNode* node = q->findById(id);
    Request oldReq = node->data;
    // Удаляем старую запись, чтобы вставить обновлённую с новым приоритетом
    q->removeById(id);

    if (!date.empty()) oldReq.creationDate = date;
    if (!equipment.empty()) oldReq.equipmentName = equipment;
    if (!problem.empty()) oldReq.problemDescription = problem;
    oldReq.priority = priority;
    if (!responsible.empty()) oldReq.responsiblePerson = responsible;

    q->insert(oldReq);
    std::cout << "\n[УСПЕХ] Данные заявки #" << id << " успешно обновлены.\n";
    return true;
}

// deleteRequest — удаляет заявку из системы по её ID
bool MaintenanceSystem::deleteRequest(int id) {
    PriorityQueue* q = findQueueByRequestId(id);
    if (!q) {
        std::cout << "[ОШИБКА] Заявка #" << id << " не найдена в системе.\n";
        return false;
    }
    q->removeById(id);
    std::cout << "\n[УСПЕХ] Заявка #" << id << " успешно удалена из системы.\n";
    return true;
}

// selectNextRequest — переводит заявку с наивысшим приоритетом из "Новая" в "Активная"
bool MaintenanceSystem::selectNextRequest() {
    if (newQueue.isEmpty()) {
        std::cout << "\n[ИНФО] В очереди нет новых заявок. Нечего принимать в работу.\n";
        return false;
    }
    Request req;
    newQueue.extract(req);
    req.status = Status::Active;
    activeQueue.insert(req);
    std::cout << "\n[УСПЕХ] Заявка #" << req.id << " принята в работу.\n";
    std::cout << "  Статус изменен: Новая -> Активная\n";
    return true;
}

// completeRequest — завершает активную заявку, переводя её в статус "Завершенная"
bool MaintenanceSystem::completeRequest(int id) {
    QueueNode* node = activeQueue.findById(id);
    if (!node) {
        std::cout << "[ОШИБКА] Завершить можно только заявку, находящуюся в статусе 'Активная'.\n";
        return false;
    }
    Request req = node->data;
    activeQueue.removeById(id);
    req.status = Status::Completed;
    completedQueue.insert(req);
    std::cout << "\n[УСПЕХ] Заявка #" << id << " успешно завершена.\n";
    std::cout << "  Статус изменен: Активная -> Завершенная\n";
    return true;
}

// printRequestBlock — выводит полную информацию о заявке в виде блока
void MaintenanceSystem::printRequestBlock(const Request& r) const {
    std::cout << "Заявка #" << r.id << "\n";
    std::cout << "Статус:        " << r.getStatusString() << "\n";
    std::cout << "Дата:          " << r.creationDate << "\n";
    std::cout << "Оборудование:  " << r.equipmentName << "\n";
    std::cout << "Проблема:      " << r.problemDescription << "\n";
    std::cout << "Приоритет:     " << r.priority << " из 5\n";
    std::cout << "Ответственный: " << r.responsiblePerson << "\n";
    std::cout << "========================================\n";
}

// viewRequestsByStatus — выводит все заявки заданного статуса
void MaintenanceSystem::viewRequestsByStatus(Status status) const {
    const PriorityQueue* queues[] = { &newQueue, &activeQueue, &completedQueue };
    const char* titles[] = { "НОВЫЕ ЗАЯВКИ", "АКТИВНЫЕ ЗАЯВКИ", "ЗАВЕРШЕННЫЕ ЗАЯВКИ" };
    int idx = static_cast<int>(status);
    std::cout << "\n=== " << titles[idx] << " ===\n\n";
    bool found = false;
    for (QueueNode* p = queues[idx]->head; p; p = p->next) {
        printRequestBlock(p->data);
        found = true;
    }
    if (!found) std::cout << "(Список пуст)\n\n";
}

// getRequestById — копирует данные заявки по её ID во выходной параметр
bool MaintenanceSystem::getRequestById(int id, Request& out) const {
    QueueNode* node = findNodeInAllQueues(newQueue, activeQueue, completedQueue, id);
    if (!node) return false;
    out = node->data;
    return true;
}

// findRequestById — находит и выводит информацию о заявке по её ID
void MaintenanceSystem::findRequestById(int id) const {
    Request req;
    if (!getRequestById(id, req)) {
        std::cout << "\n[ОШИБКА] Заявка #" << id << " не найдена в системе.\n";
        return;
    }
    std::cout << "\n";
    printRequestBlock(req);
}

// viewRequestsByPriority — выводит заявки с заданным приоритетом из всех очередей
void MaintenanceSystem::viewRequestsByPriority(int priority) const {
    if (priority < 1 || priority > 5) {
        std::cout << "[ОШИБКА] Приоритет должен быть в диапазоне от 1 до 5.\n";
        return;
    }
    std::cout << "\n=== ЗАЯВКИ С ПРИОРИТЕТОМ " << priority << " ===\n\n";
    bool found = false;
    const PriorityQueue* queues[] = { &newQueue, &activeQueue, &completedQueue };
    for (const auto* q : queues) {
        for (QueueNode* p = q->head; p; p = p->next) {
            if (p->data.priority == priority) {
                printRequestBlock(p->data);
                found = true;
            }
        }
    }
    if (!found) std::cout << "(Заявки с указанным приоритетом не найдены)\n\n";
}

// getAllRequests — возвращает вектор всех заявок из всех очередей
std::vector<Request> MaintenanceSystem::getAllRequests() const {
    std::vector<Request> result;
    const PriorityQueue* queues[] = { &newQueue, &activeQueue, &completedQueue };
    for (const auto* q : queues) {
        for (QueueNode* p = q->head; p; p = p->next) {
            result.push_back(p->data);
        }
    }
    return result;
}

// getRequestCount — возвращает общее количество заявок во всех очередях
size_t MaintenanceSystem::getRequestCount() const {
    size_t count = 0;
    const PriorityQueue* queues[] = { &newQueue, &activeQueue, &completedQueue };
    for (const auto* q : queues) {
        for (QueueNode* p = q->head; p; p = p->next) count++;
    }
    return count;
}

// requestExists — проверяет, существует ли заявка с заданным ID в системе
bool MaintenanceSystem::requestExists(int id) const {
    return findNodeInAllQueues(newQueue, activeQueue, completedQueue, id) != nullptr;
}

// findDuplicateRequestId — ищет заявку-дубликат по содержимому (без учёта статуса)
int MaintenanceSystem::findDuplicateRequestId(const Request& req) const {
    const PriorityQueue* queues[] = { &newQueue, &activeQueue, &completedQueue };
    for (const auto* q : queues) {
        for (QueueNode* p = q->head; p; p = p->next) {
            if (sameContent(p->data, req)) return p->data.id;
        }
    }
    return -1;
}

// parseFileToRequests — парсит файл и извлекает валидные заявки в вектор
bool MaintenanceSystem::parseFileToRequests(const std::string& filename, std::vector<Request>& outRequests, int& skippedLines) const {
    std::ifstream file(filename);
    if (!file.is_open()) return false;
    skippedLines = 0;
    outRequests.clear();
    std::string line;
    while (std::getline(file, line)) {
        if (line.empty()) continue;
        Request req;
        if (parseRequestLine(line, req)) outRequests.push_back(req);
        else skippedLines++;
    }
    return true;
}

// findIdConflicts — находит ID из файла, которые уже существуют в текущей базе
std::vector<int> MaintenanceSystem::findIdConflicts(const std::vector<Request>& fileRequests) const {
    std::vector<int> conflicts;
    for (const auto& req : fileRequests) {
        if (requestExists(req.id)) conflicts.push_back(req.id);
    }
    return conflicts;
}

// removeImportDuplicates — шаг A: дубликаты внутри файла (ID или содержимое); шаг B: дубликаты с базой при merge
std::vector<Request> MaintenanceSystem::removeImportDuplicates(const std::vector<Request>& fileRequests, bool merge,
    int& duplicatesInFile, int& duplicatesWithBase) const {
    duplicatesInFile = 0;
    duplicatesWithBase = 0;
    std::vector<Request> unique;
    for (const auto& req : fileRequests) {
        bool isDup = std::any_of(unique.begin(), unique.end(),
            [&](const Request& existing) {
                return existing.id == req.id || sameContent(existing, req);
            });
        if (isDup) duplicatesInFile++;
        else unique.push_back(req);
    }
    if (merge) {
        std::vector<Request> finalRequests;
        for (const auto& req : unique) {
            if (findDuplicateRequestId(req) != -1) duplicatesWithBase++;
            else finalRequests.push_back(req);
        }
        unique = finalRequests;
    }
    return unique;
}

// findImportIdConflicts — конфликты ID только для тех заявок файла, которые пройдут дедупликацию
std::vector<int> MaintenanceSystem::findImportIdConflicts(const std::vector<Request>& fileRequests, bool merge) const {
    int dupInFile = 0, dupWithBase = 0;
    std::vector<Request> unique = removeImportDuplicates(fileRequests, merge, dupInFile, dupWithBase);
    return findIdConflicts(unique);
}

// loadRequestsFromVector — загружает заявки; конфликтующие ID базы удаляются только на этапе commit
bool MaintenanceSystem::loadRequestsFromVector(const std::vector<Request>& fileRequests, bool merge, std::string& error,
    int skippedLines, bool replaceConflictingIds) {
    int duplicatesInFile = 0, duplicatesWithBase = 0;
    std::vector<Request> unique = removeImportDuplicates(fileRequests, merge, duplicatesInFile, duplicatesWithBase);

    // Удаляем конфликтующие записи базы непосредственно перед вставкой (после всех точек отмены)
    if (merge && replaceConflictingIds) {
        for (const auto& req : unique) {
            PriorityQueue* q = findQueueByRequestId(req.id);
            if (q) q->removeById(req.id);
        }
    }

    // Если режим замены - очищаем текущую базу
    if (!merge) clearAll();

    // Добавляем уникальные заявки в соответствующие очереди
    for (const auto& req : unique) addRequest(req);

    int loaded = (int)unique.size();
    if (loaded == 0 && !merge) {
        error = "В файле нет корректных записей.";
        return false;
    }

    // Формируем итоговое сообщение с полной статистикой
    error = "Загружено записей: " + std::to_string(loaded);
    if (skippedLines > 0) error += ", пропущено поврежденных: " + std::to_string(skippedLines);
    if (duplicatesInFile > 0) error += ", повторяющихся ID внутри файла: " + std::to_string(duplicatesInFile);
    if (duplicatesWithBase > 0) error += ", дубликатов с текущей базой: " + std::to_string(duplicatesWithBase);
    return true;
}

// saveToUserFile — безопасное сохранение: сначала временный файл и проверка, затем замена с резервной копией
bool MaintenanceSystem::saveToUserFile(const std::string& filename, std::string& error) const {
    // Шаг 1: формируем полное содержимое в памяти, целевой файл пока не трогаем
    std::ostringstream buffer;
    writeQueueTo(buffer, newQueue);
    writeQueueTo(buffer, activeQueue);
    writeQueueTo(buffer, completedQueue);
    std::string data = buffer.str();

    // Шаг 2: записываем данные во временный файл и проверяем состояние потока
    std::string tempName = filename + ".tmp";
    {
        std::ofstream temp(tempName);
        if (!temp.is_open()) {
            error = "Не удалось создать временный файл \"" + tempName + "\".";
            return false;
        }
        temp.write(data.data(), static_cast<std::streamsize>(data.size()));
        temp.flush();
        if (!temp.good()) {
            temp.close();
            std::remove(tempName.c_str());
            error = "Ошибка записи во временный файл. Исходный файл не изменён.";
            return false;
        }
        temp.close();
        if (temp.fail()) {
            std::remove(tempName.c_str());
            error = "Ошибка закрытия временного файла. Исходный файл не изменён.";
            return false;
        }
    }

    // Шаг 3: обратная проверка записанного - количество заявок должно совпасть
    std::vector<Request> written;
    int skippedWritten = 0;
    if (!parseFileToRequests(tempName, written, skippedWritten) ||
        skippedWritten > 0 || written.size() != getRequestCount()) {
        std::remove(tempName.c_str());
        error = "Проверка записанных данных не пройдена. Исходный файл не изменён.";
        return false;
    }

    // Шаг 4: резервная копия существующего файла, чтобы данные нельзя было потерять
    std::string backupName = filename + ".bak";
    bool hadOriginal = fileExists(filename);
    if (hadOriginal) {
        std::remove(backupName.c_str());
        if (std::rename(filename.c_str(), backupName.c_str()) != 0) {
            std::remove(tempName.c_str());
            error = "Не удалось создать резервную копию файла (возможно, файл занят). Исходный файл не изменён.";
            return false;
        }
    }

    // Шаг 5: временный файл занимает место целевого; при неудаче возвращаем исходный
    if (std::rename(tempName.c_str(), filename.c_str()) != 0) {
        std::remove(tempName.c_str());
        if (hadOriginal && std::rename(backupName.c_str(), filename.c_str()) != 0) {
            error = "Не удалось заменить файл. Исходные данные сохранены в \"" + backupName + "\".";
            return false;
        }
        error = "Не удалось заменить файл. Исходный файл восстановлен.";
        return false;
    }

    error.clear();
    return true;
}

// saveToFile — автосохранение с проверкой результата, чтобы не терять данные молча
void MaintenanceSystem::saveToFile(const std::string& filename) const {
    std::string error;
    if (!saveToUserFile(filename, error)) {
        std::cout << "\n[ОШИБКА] Автосохранение не выполнено: " << error << "\n";
    }
}

// loadFromFile — загружает данные из файла при старте (дубли ID пропускаются через addRequest)
void MaintenanceSystem::loadFromFile(const std::string& filename) {
    std::vector<Request> requests;
    int skipped = 0;
    if (!parseFileToRequests(filename, requests, skipped)) return;
    for (const auto& req : requests) addRequest(req);
}

// hasAtLeastOneValidLine — проверяет, содержит ли файл хотя бы одну валидную заявку
static bool hasAtLeastOneValidLine(const std::string& filename) {
    std::ifstream file(filename);
    if (!file.is_open()) return false;
    std::string line;
    while (std::getline(file, line)) {
        if (line.empty()) continue;
        Request req;
        if (parseRequestLine(line, req)) return true; // Достаточно первой валидной строки
    }
    return false;
}

// getTxtFiles — возвращает отсортированный список .txt файлов в текущей директории
std::vector<std::string> getTxtFiles(bool onlyValid) {
    std::vector<std::string> files;
    WIN32_FIND_DATAA findData;
    HANDLE hFind = FindFirstFileA("*.txt", &findData);
    if (hFind != INVALID_HANDLE_VALUE) {
        do {
            if (findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
            std::string fname = findData.cFileName;
            if (!onlyValid || hasAtLeastOneValidLine(fname)) files.push_back(fname);
        } while (FindNextFileA(hFind, &findData));
        FindClose(hFind);
    }
    std::sort(files.begin(), files.end());
    return files;
}

// getValidSaveFiles — возвращает список .txt файлов с валидными данными
std::vector<std::string> getValidSaveFiles() { return getTxtFiles(true); }

// getAllTxtFiles — возвращает список всех .txt файлов
std::vector<std::string> getAllTxtFiles() { return getTxtFiles(false); }