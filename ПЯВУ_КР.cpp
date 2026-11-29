#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <conio.h>
#include <windows.h>
#include <iomanip>
#include <algorithm>

using namespace std;

// Типы фильтрации пользовательского ввода
enum class FilterType { Date, DigitsOnly, TextWithSingleSpaces, TextWithCommas, FullNameOnly };
// Статусы заявки в системе
enum class Status { New, Active, Completed };

// ==================== ФУНКЦИИ ВАЛИДАЦИИ ====================

// isCyrillicLetter — проверяет, является ли символ кириллической буквой (Windows-1251 и DOS-866)
// c — символ для проверки
bool isCyrillicLetter(unsigned char c) {
    // Windows-1251: А-Я (0xC0-0xDF), а-я (0xE0-0xFF), Ё (0xA8), ё (0xB8)
    if (c >= 0xC0 && c <= 0xDF) return true;
    if (c >= 0xE0 && c <= 0xFF) return true;
    if (c == 0xA8 || c == 0xB8) return true;
    // DOS-866: А-П (0x80-0x8F), Р-Я (0x90-0x9F), но исключаем 0x9D (символ №)
    if (c >= 0x80 && c <= 0x8F) return true;
    if (c >= 0x90 && c <= 0x9C) return true;
    if (c == 0x9E || c == 0x9F) return true;
    if (c >= 0xA0 && c <= 0xAF) return true;
    if (c == 0xF0 || c == 0xF1) return true;
    return false;
}

// isLatinLetter — проверяет, является ли символ латинской буквой
// c — символ для проверки
bool isLatinLetter(unsigned char c) {
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

// isDigit — проверяет, является ли символ цифрой
// c — символ для проверки
bool isDigit(unsigned char c) {
    return c >= '0' && c <= '9';
}

// isSpecialChar — проверяет, является ли символ допустимым спецсимволом
// c — символ для проверки
bool isSpecialChar(unsigned char c) {
    return c == '-' || c == '_' || c == '.' || c == '/' ||
        c == '(' || c == ')' || c == ':' || c == ',' || c == '#';
}

// isLeapYear — проверяет, является ли год високосным
// year — год для проверки
bool isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

// validateDate — валидирует дату в формате ДД.ММ.ГГГГ
// date — строка с датой, errorMsg — выходной параметр с текстом ошибки
// Возвращает 0 при успехе, 1 — неверный формат, 2 — недопустимое значение
int validateDate(const string& date, string& errorMsg) {
    if (date.length() != 10) {
        errorMsg = "Неверный формат. Ожидается строго ДД.ММ.ГГГГ";
        return 1;
    }
    if (date[2] != '.' || date[5] != '.') {
        errorMsg = "Неверный формат. Ожидается строго ДД.ММ.ГГГГ";
        return 1;
    }
    int day = stoi(date.substr(0, 2));
    int month = stoi(date.substr(3, 2));
    int year = stoi(date.substr(6, 4));
    if (year < 1926 || year > 2026) {
        errorMsg = "Год вне допустимого диапазона (1926-2026гг).";
        return 2;
    }
    if (month < 1 || month > 12) {
        errorMsg = "Месяц вне допустимого диапазона (01-12).";
        return 2;
    }
    // Количество дней в каждом месяце (индекс 0 — заглушка для удобства индексации)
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

// isValidEquipment — валидирует наименование оборудования
// Допускает буквы (рус/лат), цифры, спецсимволы; запрещает несколько пробелов подряд
// equipment — строка для проверки
bool isValidEquipment(const string& equipment) {
    if (equipment.empty()) return false;
    bool lastWasSpace = true; // Флаг: последний символ был пробелом (запрещает пробел в начале)
    for (size_t i = 0; i < equipment.length(); i++) {
        unsigned char c = static_cast<unsigned char>(equipment[i]);
        if (c == ' ') {
            if (lastWasSpace) return false; // Два пробела подряд — ошибка
            lastWasSpace = true;
            continue;
        }
        if (isLatinLetter(c) || isCyrillicLetter(c) || isDigit(c) || isSpecialChar(c)) {
            lastWasSpace = false;
            continue;
        }
        return false; // Недопустимый символ
    }
    return !lastWasSpace; // Запрещаем пробел в конце
}

// isValidProblem — валидирует описание неисправности
// Допускает буквы (рус/лат) и знаки препинания (, . - ! ?); запрещает цифры и спецсимволы
// problem — строка для проверки
bool isValidProblem(const string& problem) {
    if (problem.empty()) return false;
    bool lastWasSpace = true;
    for (size_t i = 0; i < problem.length(); i++) {
        unsigned char c = static_cast<unsigned char>(problem[i]);
        if (c == ' ') {
            if (lastWasSpace) return false;
            lastWasSpace = true;
            continue;
        }
        if (isCyrillicLetter(c) || isLatinLetter(c) || c == ',' || c == '.' || c == '-' || c == '!' || c == '?') {
            lastWasSpace = false;
            continue;
        }
        return false;
    }
    return !lastWasSpace;
}

// isValidFullName — валидирует ФИО ответственного лица
// Ожидается ровно 3 слова (Фамилия Имя Отчество), допускается дефис внутри слов
// fullName — строка для проверки
bool isValidFullName(const string& fullName) {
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
// s — строка для проверки
bool isValidPriority(const string& s) {
    return s.length() == 1 && s[0] >= '1' && s[0] <= '5';
}

// ==================== СТРУКТУРЫ ДАННЫХ ====================

// Request — структура, описывающая заявку на техническое обслуживание
struct Request {
    int id;                    // Уникальный идентификатор заявки
    string creationDate;       // Дата создания (ДД.ММ.ГГГГ)
    string equipmentName;      // Наименование оборудования
    string problemDescription; // Описание неисправности
    int priority;              // Приоритет (1-5, где 5 — наивысший)
    string responsiblePerson;  // ФИО ответственного лица
    Status status;             // Текущий статус заявки

    // Конструктор по умолчанию — создаёт пустую заявку со статусом "Новая"
    Request() : id(0), priority(1), status(Status::New) {}

    // Основной конструктор — создаёт заявку с заданными параметрами
    Request(int id, const string& date, const string& equipment,
        const string& problem, int priority, const string& responsible)
        : id(id), creationDate(date), equipmentName(equipment),
        problemDescription(problem), priority(priority),
        responsiblePerson(responsible), status(Status::New) {}

    // getStatusString — возвращает строковое представление статуса
    string getStatusString() const {
        switch (status) {
        case Status::New: return "Новая";
        case Status::Active: return "Активная";
        case Status::Completed: return "Завершенная";
        default: return "Неизвестно";
        }
    }

    // parseStatus — преобразует строку статуса в значение enum
    // str — строковое представление статуса
    static Status parseStatus(const string& str) {
        if (str == "Новая") return Status::New;
        if (str == "Активная") return Status::Active;
        if (str == "Завершенная") return Status::Completed;
        return Status::New;
    }
};

// QueueNode — узел односвязного списка (очереди с приоритетом)
struct QueueNode {
    Request data;      // Хранимая заявка
    QueueNode* next;   // Указатель на следующий узел
    QueueNode(const Request& req) : data(req), next(nullptr) {}
};

// PriorityQueue — очередь с приоритетом на односвязном списке
// Элементы с большим приоритетом располагаются ближе к началу очереди
class PriorityQueue {
public:
    QueueNode* head; // Указатель на первый элемент очереди

    PriorityQueue() : head(nullptr) {}
    ~PriorityQueue() { clear(); }

    // Запрет копирования для предотвращения двойного освобождения памяти
    PriorityQueue(const PriorityQueue&) = delete;
    PriorityQueue& operator=(const PriorityQueue&) = delete;

    // clear — освобождает всю память, занятую узлами очереди
    void clear() {
        while (head) {
            QueueNode* tmp = head;
            head = head->next;
            delete tmp;
        }
    }

    // isEmpty — проверяет, пуста ли очередь
    bool isEmpty() const { return head == nullptr; }

    // insert — вставляет заявку в очередь с сохранением сортировки по приоритету (убывание)
    // req — заявка для вставки
    void insert(const Request& req) {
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
    // outReq — выходной параметр, куда записывается извлечённая заявка
    // Возвращает true при успехе, false если очередь пуста
    bool extract(Request& outReq) {
        if (!head) return false;
        QueueNode* toDelete = head;
        outReq = head->data;
        head = head->next;
        delete toDelete;
        return true;
    }

    // removeById — удаляет заявку по её уникальному ID
    // id — идентификатор заявки для удаления
    // Возвращает true при успехе, false если заявка не найдена
    bool removeById(int id) {
        if (!head) return false;
        // Особый случай: удаляемый элемент — первый
        if (head->data.id == id) {
            QueueNode* tmp = head;
            head = head->next;
            delete tmp;
            return true;
        }
        // Ищем элемент, предшествующий удаляемому
        QueueNode* current = head;
        while (current->next && current->next->data.id != id) {
            current = current->next;
        }
        if (!current->next) return false; // Заявка не найдена
        QueueNode* toDelete = current->next;
        current->next = current->next->next;
        delete toDelete;
        return true;
    }

    // findById — ищет узел с заявкой по её ID
    // id — идентификатор искомой заявки
    // Возвращает указатель на узел или nullptr, если не найдено
    QueueNode* findById(int id) const {
        for (QueueNode* p = head; p; p = p->next) {
            if (p->data.id == id) return p;
        }
        return nullptr;
    }
};

// findNodeInAllQueues — ищет заявку по ID во всех трёх очередях (новые, активные, завершённые)
// q1, q2, q3 — очереди для поиска, id — идентификатор искомой заявки
// Возвращает указатель на найденный узел или nullptr
static QueueNode* findNodeInAllQueues(const PriorityQueue& q1, const PriorityQueue& q2,
    const PriorityQueue& q3, int id) {
    QueueNode* node = q1.findById(id);
    if (!node) node = q2.findById(id);
    if (!node) node = q3.findById(id);
    return node;
}

// MaintenanceSystem — система управления заявками на техническое обслуживание
// Хранит три очереди (новые, активные, завершённые) и предоставляет CRUD-операции
class MaintenanceSystem {
private:
    PriorityQueue newQueue;       // Очередь новых заявок
    PriorityQueue activeQueue;    // Очередь заявок в работе
    PriorityQueue completedQueue; // Очередь завершённых заявок
    int nextId;                   // Следующий свободный ID для новой заявки
    bool saveOnExit;              // Флаг: сохранять ли данные при выходе из программы

    // findQueueByRequestId — находит очередь, в которой содержится заявка с заданным ID
    // id — идентификатор заявки
    // Возвращает указатель на найденную очередь или nullptr
    PriorityQueue* findQueueByRequestId(int id) {
        if (newQueue.findById(id)) return &newQueue;
        if (activeQueue.findById(id)) return &activeQueue;
        if (completedQueue.findById(id)) return &completedQueue;
        return nullptr;
    }

    // writeQueueTo — записывает содержимое очереди в поток (для сохранения в файл)
    // out — выходной поток, q — очередь для записи
    void writeQueueTo(ostream& out, const PriorityQueue& q) const {
        for (QueueNode* p = q.head; p; p = p->next) {
            const Request& r = p->data;
            out << r.id << "|" << r.creationDate << "|"
                << r.equipmentName << "|" << r.problemDescription << "|"
                << r.priority << "|" << r.responsiblePerson << "|"
                << r.getStatusString() << "\n";
        }
    }

    // parseLine — парсит одну строку файла и добавляет заявку в соответствующую очередь
    // line — строка в формате "id|date|equipment|problem|priority|responsible|status"
    // Возвращает true при успехе, false если строка некорректна
    bool parseLine(const string& line) {
        istringstream iss(line);
        string token;
        vector<string> tokens;
        while (getline(iss, token, '|')) tokens.push_back(token);
        if (tokens.size() < 7) return false;
        try {
            Request req;
            req.id = stoi(tokens[0]);
            req.creationDate = tokens[1];
            req.equipmentName = tokens[2];
            req.problemDescription = tokens[3];
            req.priority = stoi(tokens[4]);
            req.responsiblePerson = tokens[5];
            req.status = Request::parseStatus(tokens[6]);
            if (req.priority < 1 || req.priority > 5) return false;
            // Проверяем все текстовые поля через строгие валидаторы
            if (!isValidEquipment(req.equipmentName) || !isValidProblem(req.problemDescription)
                || !isValidFullName(req.responsiblePerson)) return false;
            // Распределяем заявку по соответствующей очереди в зависимости от статуса
            if (req.status == Status::New) newQueue.insert(req);
            else if (req.status == Status::Active) activeQueue.insert(req);
            else completedQueue.insert(req);
            if (req.id >= nextId) nextId = req.id + 1;
        }
        catch (...) {
            return false; // Любая ошибка парсинга — строка бракуется
        }
        return true;
    }

public:
    // Конструктор — инициализирует систему и загружает данные из файла
    MaintenanceSystem() : nextId(1), saveOnExit(true) { loadFromFile("requests.txt"); }
    // Деструктор — автоматически сохраняет данные при выходе
    ~MaintenanceSystem() { if (saveOnExit) saveToFile("requests.txt"); }

    // Запрет копирования для корректной работы с динамической памятью
    MaintenanceSystem(const MaintenanceSystem&) = delete;
    MaintenanceSystem& operator=(const MaintenanceSystem&) = delete;

    // setSaveOnExit — устанавливает флаг сохранения данных при выходе
    void setSaveOnExit(bool val) { saveOnExit = val; }

    // clearAll — полностью очищает все очереди и сбрасывает счётчик ID
    void clearAll() {
        newQueue.clear();
        activeQueue.clear();
        completedQueue.clear();
        nextId = 1;
    }

    // createRequest — создаёт новую заявку и добавляет её в очередь новых
    // Возвращает присвоенный ID новой заявки
    int createRequest(const string& date, const string& equipment,
        const string& problem, int priority, const string& responsible) {
        int newId = nextId++;
        Request req(newId, date, equipment, problem, priority, responsible);
        newQueue.insert(req);
        return newId;
    }

    // updateRequest — обновляет данные существующей заявки
    // Пустые строки в параметрах означают "оставить прежнее значение"
    // Возвращает true при успехе, false если заявка не найдена
    bool updateRequest(int id, const string& date, const string& equipment,
        const string& problem, int priority, const string& responsible) {
        PriorityQueue* q = findQueueByRequestId(id);
        if (!q) {
            cout << "[ОШИБКА] Заявка #" << id << " не найдена в системе.\n";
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
        cout << "\n[УСПЕХ] Данные заявки #" << id << " успешно обновлены.\n";
        return true;
    }

    // deleteRequest — удаляет заявку из системы по её ID
    // Возвращает true при успехе, false если заявка не найдена
    bool deleteRequest(int id) {
        PriorityQueue* q = findQueueByRequestId(id);
        if (!q) {
            cout << "[ОШИБКА] Заявка #" << id << " не найдена в системе.\n";
            return false;
        }
        q->removeById(id);
        cout << "\n[УСПЕХ] Заявка #" << id << " успешно удалена из системы.\n";
        return true;
    }

    // selectNextRequest — переводит заявку с наивысшим приоритетом из "Новая" в "Активная"
    // Возвращает true при успехе, false если очередь новых пуста
    bool selectNextRequest() {
        if (newQueue.isEmpty()) {
            cout << "\n[ИНФО] В очереди нет новых заявок. Нечего принимать в работу.\n";
            return false;
        }
        Request req;
        newQueue.extract(req);
        req.status = Status::Active;
        activeQueue.insert(req);
        cout << "\n[УСПЕХ] Заявка #" << req.id << " принята в работу.\n";
        cout << "  Статус изменен: Новая -> Активная\n";
        return true;
    }

    // completeRequest — завершает активную заявку, переводя её в статус "Завершенная"
    // id — идентификатор заявки для завершения
    // Возвращает true при успехе, false если заявка не в статусе "Активная"
    bool completeRequest(int id) {
        QueueNode* node = activeQueue.findById(id);
        if (!node) {
            cout << "[ОШИБКА] Завершить можно только заявку, находящуюся в статусе 'Активная'.\n";
            return false;
        }
        Request req = node->data;
        activeQueue.removeById(id);
        req.status = Status::Completed;
        completedQueue.insert(req);
        cout << "\n[УСПЕХ] Заявка #" << id << " успешно завершена.\n";
        cout << "  Статус изменен: Активная -> Завершенная\n";
        return true;
    }

    // printRequestBlock — выводит полную информацию о заявке в виде блока
    // r — заявка для вывода
    void printRequestBlock(const Request& r) const {
        cout << "Заявка #" << r.id << "\n";
        cout << "Статус:        " << r.getStatusString() << "\n";
        cout << "Дата:          " << r.creationDate << "\n";
        cout << "Оборудование:  " << r.equipmentName << "\n";
        cout << "Проблема:      " << r.problemDescription << "\n";
        cout << "Приоритет:     " << r.priority << " из 5\n";
        cout << "Ответственный: " << r.responsiblePerson << "\n";
        cout << "========================================\n";
    }

    // viewRequestsByStatus — выводит все заявки заданного статуса
    // status — статус для фильтрации
    void viewRequestsByStatus(Status status) const {
        string title;
        const PriorityQueue* q = nullptr;
        switch (status) {
        case Status::New:       title = "НОВЫЕ ЗАЯВКИ";       q = &newQueue; break;
        case Status::Active:    title = "АКТИВНЫЕ ЗАЯВКИ";    q = &activeQueue; break;
        case Status::Completed: title = "ЗАВЕРШЕННЫЕ ЗАЯВКИ"; q = &completedQueue; break;
        }
        cout << "\n=== " << title << " ===\n\n";
        bool found = false;
        for (QueueNode* p = q->head; p; p = p->next) {
            printRequestBlock(p->data);
            found = true;
        }
        if (!found) cout << "(Список пуст)\n\n";
    }

    // findRequestById — находит и выводит информацию о заявке по её ID
    // Поиск ведётся во всех трёх очередях
    void findRequestById(int id) const {
        QueueNode* node = findNodeInAllQueues(newQueue, activeQueue, completedQueue, id);
        if (!node) {
            cout << "\n[ОШИБКА] Заявка #" << id << " не найдена в системе.\n";
            return;
        }
        cout << "\n";
        printRequestBlock(node->data);
    }

    // viewRequestsByPriority — выводит заявки с заданным приоритетом из всех очередей
    // priority — приоритет для фильтрации (1-5)
    void viewRequestsByPriority(int priority) const {
        if (priority < 1 || priority > 5) {
            cout << "[ОШИБКА] Приоритет должен быть в диапазоне от 1 до 5.\n";
            return;
        }
        cout << "\n=== ЗАЯВКИ С ПРИОРИТЕТОМ " << priority << " ===\n\n";
        bool found = false;
        // Проходим по всем трём очередям и собираем заявки с нужным приоритетом
        const PriorityQueue* queues[] = { &newQueue, &activeQueue, &completedQueue };
        for (const auto* q : queues) {
            for (QueueNode* p = q->head; p; p = p->next) {
                if (p->data.priority == priority) {
                    printRequestBlock(p->data);
                    found = true;
                }
            }
        }
        if (!found) cout << "(Заявки с указанным приоритетом не найдены)\n\n";
    }

    // getAllRequests — возвращает вектор всех заявок из всех очередей
    vector<Request> getAllRequests() const {
        vector<Request> result;
        const PriorityQueue* queues[] = { &newQueue, &activeQueue, &completedQueue };
        for (const auto* q : queues) {
            for (QueueNode* p = q->head; p; p = p->next) {
                result.push_back(p->data);
            }
        }
        return result;
    }

    // requestExists — проверяет, существует ли заявка с заданным ID в системе
    bool requestExists(int id) const {
        return findNodeInAllQueues(newQueue, activeQueue, completedQueue, id) != nullptr;
    }

    // findDuplicateRequestId — ищет заявку-дубликат по содержимому (без учёта статуса)
    // req — заявка для сравнения
    // Возвращает ID найденного дубликата или -1, если дубликата нет
    int findDuplicateRequestId(const Request& req) const {
        auto isSame = [&](const Request& other) {
            return other.creationDate == req.creationDate &&
                other.equipmentName == req.equipmentName &&
                other.problemDescription == req.problemDescription &&
                other.priority == req.priority &&
                other.responsiblePerson == req.responsiblePerson;
            // Статус намеренно не сравниваем — одинаковое содержимое = дубликат независимо от статуса
            };
        for (QueueNode* p = newQueue.head; p; p = p->next)
            if (isSame(p->data)) return p->data.id;
        for (QueueNode* p = activeQueue.head; p; p = p->next)
            if (isSame(p->data)) return p->data.id;
        for (QueueNode* p = completedQueue.head; p; p = p->next)
            if (isSame(p->data)) return p->data.id;
        return -1;
    }

    // getRequestStatusById — возвращает строковое представление статуса заявки по её ID
    // Используется для вывода в сообщении о найденном дубликате
    string getRequestStatusById(int id) const {
        QueueNode* node = findNodeInAllQueues(newQueue, activeQueue, completedQueue, id);
        return node ? node->data.getStatusString() : "Неизвестно";
    }

    // parseFileToRequests — парсит файл и извлекает валидные заявки в вектор
    // filename — путь к файлу, outRequests — выходной вектор заявок, skippedLines — количество пропущенных строк
    // Возвращает false, если файл не удалось открыть
    bool parseFileToRequests(const string& filename, vector<Request>& outRequests, int& skippedLines) const {
        ifstream file(filename);
        if (!file.is_open()) return false;
        skippedLines = 0;
        outRequests.clear();
        string line;
        while (getline(file, line)) {
            if (line.empty()) continue;
            istringstream iss(line);
            string token;
            vector<string> tokens;
            while (getline(iss, token, '|')) tokens.push_back(token);
            if (tokens.size() < 7) { skippedLines++; continue; }
            try {
                Request req;
                req.id = stoi(tokens[0]);
                req.creationDate = tokens[1];
                req.equipmentName = tokens[2];
                req.problemDescription = tokens[3];
                req.priority = stoi(tokens[4]);
                req.responsiblePerson = tokens[5];
                req.status = Request::parseStatus(tokens[6]);
                if (req.priority < 1 || req.priority > 5) { skippedLines++; continue; }
                if (!isValidEquipment(req.equipmentName) ||
                    !isValidProblem(req.problemDescription) ||
                    !isValidFullName(req.responsiblePerson)) {
                    skippedLines++; continue;
                }
                outRequests.push_back(req);
            }
            catch (...) {
                skippedLines++; // Ошибка преобразования типов
            }
        }
        return true;
    }

    // findIdConflicts — находит ID из файла, которые уже существуют в текущей базе
    // fileRequests — заявки из файла
    // Возвращает вектор конфликтующих ID
    vector<int> findIdConflicts(const vector<Request>& fileRequests) const {
        vector<int> conflicts;
        for (const auto& req : fileRequests) {
            if (requestExists(req.id)) conflicts.push_back(req.id);
        }
        return conflicts;
    }

    // loadRequestsFromVector — загружает заявки из вектора в систему с обработкой дубликатов
    // fileRequests — заявки для загрузки, merge — режим объединения (true) или замены (false)
    // error — выходная строка с результатом, skippedLines — количество пропущенных строк
    // duplicatesInFile, duplicatesWithBase — выходная статистика дубликатов
    bool loadRequestsFromVector(const vector<Request>& fileRequests, bool merge, string& error,
        int skippedLines, int& duplicatesInFile, int& duplicatesWithBase) {
        duplicatesInFile = 0;
        duplicatesWithBase = 0;

        // Шаг A: убираем дубликаты внутри файла (по содержимому, без учёта статуса)
        vector<Request> uniqueFileRequests;
        for (const auto& req : fileRequests) {
            bool isDup = false;
            for (const auto& existing : uniqueFileRequests) {
                if (existing.creationDate == req.creationDate &&
                    existing.equipmentName == req.equipmentName &&
                    existing.problemDescription == req.problemDescription &&
                    existing.priority == req.priority &&
                    existing.responsiblePerson == req.responsiblePerson) {
                    isDup = true;
                    break;
                }
            }
            if (isDup) duplicatesInFile++;
            else uniqueFileRequests.push_back(req);
        }

        // Шаг B: при объединении убираем дубликаты с текущей базой
        if (merge) {
            vector<Request> finalRequests;
            for (const auto& req : uniqueFileRequests) {
                if (findDuplicateRequestId(req) != -1) duplicatesWithBase++;
                else finalRequests.push_back(req);
            }
            uniqueFileRequests = finalRequests;
        }

        // Шаг C: если режим замены — очищаем текущую базу
        if (!merge) clearAll();

        // Шаг D: добавляем уникальные заявки в соответствующие очереди
        for (const auto& req : uniqueFileRequests) {
            if (req.status == Status::New) newQueue.insert(req);
            else if (req.status == Status::Active) activeQueue.insert(req);
            else completedQueue.insert(req);
            if (req.id >= nextId) nextId = req.id + 1;
        }

        int loaded = (int)uniqueFileRequests.size();
        if (loaded == 0 && !merge) {
            error = "В файле нет корректных записей.";
            return false;
        }

        // Формируем итоговое сообщение с полной статистикой
        error = "Загружено записей: " + to_string(loaded);
        if (skippedLines > 0) error += ", пропущено поврежденных: " + to_string(skippedLines);
        if (duplicatesInFile > 0) error += ", повторяющихся ID внутри файла: " + to_string(duplicatesInFile);
        if (duplicatesWithBase > 0) error += ", дубликатов с текущей базой: " + to_string(duplicatesWithBase);
        return true;
    }

    // saveToFile — сохраняет все очереди в файл (используется при автозагрузке/автосохранении)
    void saveToFile(const string& filename) const {
        ofstream file(filename);
        if (!file.is_open()) return;
        writeQueueTo(file, newQueue);
        writeQueueTo(file, activeQueue);
        writeQueueTo(file, completedQueue);
    }

    // saveToUserFile — сохраняет данные в файл, выбранный пользователем
    // filename — имя файла, error — выходное сообщение об ошибке
    bool saveToUserFile(const string& filename, string& error) const {
        ofstream file(filename);
        if (!file.is_open()) {
            error = "Не удалось открыть файл \"" + filename + "\" для записи.";
            return false;
        }
        writeQueueTo(file, newQueue);
        writeQueueTo(file, activeQueue);
        writeQueueTo(file, completedQueue);
        error.clear();
        return true;
    }

    // loadFromFile — загружает данные из файла при старте программы
    void loadFromFile(const string& filename) {
        ifstream file(filename);
        if (!file.is_open()) return;
        string line;
        while (getline(file, line)) {
            if (line.empty()) continue;
            parseLine(line);
        }
    }
};

// ==================== УТИЛИТЫ ИНТЕРФЕЙСА ====================

// clearScreen — очищает консоль
void clearScreen() { system("cls"); }

// setupConsole — настраивает кодировку консоли для корректного отображения кириллицы
void setupConsole() {
    SetConsoleOutputCP(1251);
    SetConsoleCP(1251);
    system("chcp 1251 > nul");
}

// waitForEnter — ожидает нажатия Enter с выводом приглашения
// prompt — текст приглашения (по умолчанию "Для продолжения нажмите Enter...")
void waitForEnter(const string& prompt = "Для продолжения нажмите Enter...") {
    cout << "\n" << prompt;
    while (_getch() != 13) {}
    cout << "\n";
}

// readMenuDigit — считывает одну цифру из разрешённого набора без ожидания Enter
// allowed — строка с допустимыми символами (например, "0123")
// Возвращает считанный символ
char readMenuDigit(const string& allowed) {
    while (true) {
        int key = _getch();
        // Обработка расширенных клавиш (стрелки, F-клавиши)
        if (key == 0 || key == 224) {
            if (_kbhit()) { _getch(); continue; }
        }
        unsigned char c = static_cast<unsigned char>(key);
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
// prompt — приглашение перед вводом
// Возвращает считанную строку
string readNumberInput(const string& prompt) {
    cout << prompt;
    string result = "";
    while (true) {
        int key = _getch();
        if (key == 0 || key == 224) {
            if (_kbhit()) { _getch(); continue; }
        }
        unsigned char uc = static_cast<unsigned char>(key);
        if (uc == 13) { cout << "\n"; return result; }
        if (uc == 8) {
            if (!result.empty()) { result.pop_back(); cout << "\b \b"; }
            continue;
        }
        if (isDigit(uc)) { result += static_cast<char>(uc); cout << static_cast<char>(uc); }
    }
}

// readMenuChoice — считывает выбор пункта главного меню (0-9 или 10)
// Обрабатывает ввод по цифрам, Enter подтверждает выбор
// Возвращает номер выбранного пункта
int readMenuChoice() {
    string result = "";
    while (true) {
        int key = _getch();
        if (key == 0 || key == 224) {
            if (_kbhit()) { _getch(); continue; }
        }
        unsigned char uc = static_cast<unsigned char>(key);
        if (uc == 13) {
            // Допускаем: одиночная цифра или "10"
            if (result == "10" || (result.length() == 1 && result[0] >= '0' && result[0] <= '9')) {
                cout << "\n";
                return stoi(result);
            }
            continue;
        }
        if (uc == 8) {
            if (!result.empty()) { result.pop_back(); cout << "\b \b"; }
            continue;
        }
        if (isDigit(uc)) {
            char c = static_cast<char>(uc);
            // Первая цифра — любая, вторая — только '0' после '1' (для ввода "10")
            if (result.empty() && c >= '0' && c <= '9') { result += c; cout << c; }
            else if (result == "1" && c == '0') { result += c; cout << c; }
        }
    }
}

// hasAtLeastOneValidLine — проверяет, содержит ли файл хотя бы одну валидную заявку
// Используется для фильтрации списка файлов при загрузке
bool hasAtLeastOneValidLine(const string& filename) {
    vector<Request> reqs;
    int skipped;
    return MaintenanceSystem{}.parseFileToRequests(filename, reqs, skipped) && !reqs.empty();
}

// getValidSaveFiles — возвращает отсортированный список .txt файлов с валидными данными
vector<string> getValidSaveFiles() {
    vector<string> files;
    WIN32_FIND_DATAA findData;
    HANDLE hFind = FindFirstFileA("*.txt", &findData);
    if (hFind != INVALID_HANDLE_VALUE) {
        do {
            if (!(findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
                string fname = findData.cFileName;
                if (hasAtLeastOneValidLine(fname)) files.push_back(fname);
            }
        } while (FindNextFileA(hFind, &findData));
        FindClose(hFind);
    }
    sort(files.begin(), files.end());
    return files;
}

// getAllTxtFiles — возвращает отсортированный список всех .txt файлов в текущей директории
vector<string> getAllTxtFiles() {
    vector<string> files;
    WIN32_FIND_DATAA findData;
    HANDLE hFind = FindFirstFileA("*.txt", &findData);
    if (hFind != INVALID_HANDLE_VALUE) {
        do {
            if (!(findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
                files.push_back(findData.cFileName);
        } while (FindNextFileA(hFind, &findData));
        FindClose(hFind);
    }
    sort(files.begin(), files.end());
    return files;
}

// normalizeFileName — добавляет расширение .txt к имени файла, если его нет
// name — исходное имя файла
string normalizeFileName(const string& name) {
    if (name.length() < 4 || name.substr(name.length() - 4) != ".txt")
        return name + ".txt";
    return name;
}

// ==================== ФИЛЬТРОВАННЫЙ ВВОД ====================

// readFilteredInput — считывает строку с клавиатуры с фильтрацией по заданному типу
// prompt — приглашение перед вводом, type — тип фильтрации
// Возвращает отфильтрованную введённую строку
string readFilteredInput(const string& prompt, FilterType type) {
    cout << prompt;
    string result = "";
    while (true) {
        int key = _getch();
        if (key == 0 || key == 224) {
            if (_kbhit()) { _getch(); continue; }
        }
        unsigned char uc = static_cast<unsigned char>(key);

        if (uc == 13) { cout << "\n"; return result; }
        if (uc == 8) {
            if (!result.empty()) { result.pop_back(); cout << "\b \b"; }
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
            if (uc == '0' && result.empty()) { cout << "0\n"; return "0"; }
            if (uc == ' ') allow = !result.empty() && result.back() != ' ';
            else allow = isCyrillicLetter(uc) || isLatinLetter(uc) ||
                uc == ',' || uc == '.' || uc == '-' || uc == '!' || uc == '?';
        }
        else if (type == FilterType::FullNameOnly) {
            if (uc == '0' && result.empty()) { cout << "0\n"; return "0"; }
            // Пробел запрещён после пробела или дефиса
            if (uc == ' ') allow = !result.empty() && result.back() != ' ' && result.back() != '-';
            // Дефис запрещён в начале и после пробела/дефиса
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

        if (allow) { result += static_cast<char>(finalChar); cout << static_cast<char>(finalChar); }
    }
}

// askQuestion — задаёт вопрос с вариантами ответа "да/нет"
// question — текст вопроса
// Возвращает true если пользователь выбрал "да"
bool askQuestion(const string& question) {
    cout << question << " (1 - да, 0 - нет): ";
    return readMenuDigit("01") == '1';
}

// ==================== ФУНКЦИИ ВВОДА С ПОДСКАЗКАМИ ====================

// readDate — запрашивает у пользователя дату с валидацией и повтором при ошибке
// header — заголовок экрана
// Возвращает пустую строку при отмене (ввод "0")
string readDate(const string& header) {
    string result, errorMsg;
    while (true) {
        clearScreen();
        cout << header << "\n\n";
        cout << "--- ВВОД ДАТЫ ---\n\n";
        if (!errorMsg.empty()) cout << "[ОШИБКА] " << errorMsg << "\n\n";
        cout << "Правила ввода:\n";
        cout << "  - Формат: ДД.ММ.ГГГГ (1926-2026гг).\n";
        cout << "  - Для возврата в главное меню введите 0 и нажмите Enter.\n\n";
        cout << "Введите дату создания: ";
        result = readFilteredInput("", FilterType::Date);
        if (result == "0") return "";
        if (validateDate(result, errorMsg) == 0) return result;
    }
}

// readEquipment — запрашивает наименование оборудования с валидацией
// header — заголовок экрана
string readEquipment(const string& header) {
    string result;
    while (true) {
        clearScreen();
        cout << header << "\n\n";
        cout << "--- ВВОД НАИМЕНОВАНИЯ ОБОРУДОВАНИЯ ---\n\n";
        cout << "Правила ввода:\n";
        cout << "  - Разрешены русские и латинские буквы, цифры, спецсимволы.\n";
        cout << "  - Для возврата в главное меню введите 0 и нажмите Enter.\n\n";
        cout << "Введите наименование: ";
        result = readFilteredInput("", FilterType::TextWithSingleSpaces);
        if (result == "0") return "";
        if (result.empty()) {
            cout << "\n[ОШИБКА] Поле не может быть пустым.\n";
            cout << "Попробуйте ввести еще раз.\n\n";
            waitForEnter();
            continue;
        }
        if (isValidEquipment(result)) return result;
        cout << "\n[ОШИБКА] Обнаружены недопустимые символы.\n";
        cout << "Попробуйте ввести еще раз.\n\n";
        waitForEnter();
    }
}

// readProblem — запрашивает описание неисправности с валидацией
// Автоматически удаляет пробелы в конце строки перед проверкой
// header — заголовок экрана
string readProblem(const string& header) {
    string result;
    while (true) {
        clearScreen();
        cout << header << "\n\n";
        cout << "--- ВВОД ОПИСАНИЯ НЕИСПРАВНОСТИ ---\n\n";
        cout << "Правила ввода:\n";
        cout << "  - Разрешены буквы и знаки препинания.\n";
        cout << "  - Для возврата в главное меню введите 0.\n\n";
        cout << "Введите описание: ";
        result = readFilteredInput("", FilterType::TextWithCommas);
        if (result == "0") return "";
        // Убираем пробелы в конце — пользователь мог случайно поставить
        while (!result.empty() && result.back() == ' ') result.pop_back();
        if (result.empty()) {
            cout << "\n[ОШИБКА] Поле не может быть пустым.\n";
            cout << "Попробуйте ввести еще раз.\n\n";
            waitForEnter();
            continue;
        }
        if (isValidProblem(result)) return result;
        cout << "\n[ОШИБКА] Обнаружены недопустимые символы (например, цифры).\n";
        cout << "Попробуйте ввести еще раз.\n\n";
        waitForEnter();
    }
}

// readFullName — запрашивает ФИО ответственного лица с валидацией и автокапитализацией
// header — заголовок экрана
string readFullName(const string& header) {
    string result, errorMsg;
    while (true) {
        clearScreen();
        cout << header << "\n\n";
        cout << "--- ВВОД ФИО ОТВЕТСТВЕННОГО ЛИЦА ---\n\n";
        if (!errorMsg.empty()) cout << "[ОШИБКА] " << errorMsg << "\n\n";
        cout << "Правила ввода:\n";
        cout << "  - Формат: Фамилия Имя Отчество.\n";
        cout << "  - Для возврата в главное меню введите 0.\n\n";
        cout << "Введите ФИО: ";
        result = readFilteredInput("", FilterType::FullNameOnly);
        if (result == "0") return "";
        if (result.empty()) { errorMsg = "Поле не может быть пустым."; continue; }
        if (isValidFullName(result)) return result;
        errorMsg = "Неверный формат. Ожидается ровно 3 слова (Фамилия Имя Отчество).";
    }
}

// ==================== ВСПОМОГАТЕЛЬНЫЕ ФУНКЦИИ ДЛЯ МЕНЮ ====================

// printFileList — выводит нумерованный список файлов с заголовком
// files — список файлов, header — текст заголовка
void printFileList(const vector<string>& files, const string& header) {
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
// prompt — приглашение ввода, system — ссылка на систему заявок
// Возвращает: ID заявки при успехе, -1 при отмене (ввод "0"), -2 если заявка не найдена
int readRequestId(const string& prompt, MaintenanceSystem& system) {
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
// system — система заявок, title — заголовок таблицы
// useFilter — применять ли фильтр, filter — статус для фильтрации
void showRequestsTable(const MaintenanceSystem& system, const string& title, bool useFilter, Status filter) {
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
void showAllRequests(const MaintenanceSystem& system) {
    showRequestsTable(system, "ТЕКУЩИЙ СПИСОК ЗАЯВОК:\n", false, Status::New);
}

// ==================== МЕНЮ И ОБРАБОТЧИКИ ====================

// showMainMenu — выводит главное меню программы
void showMainMenu() {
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

// handleCreate — обработчик создания новой заявки
// Проверяет на абсолютный дубликат перед созданием
void handleCreate(MaintenanceSystem& system) {
    string header = "=== СОЗДАНИЕ НОВОЙ ЗАЯВКИ ===";
    while (true) {
        string date = readDate(header); if (date.empty()) return;
        string equipment = readEquipment(header); if (equipment.empty()) return;
        string problem = readProblem(header); if (problem.empty()) return;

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

        string responsible = readFullName(header); if (responsible.empty()) return;

        // Проверяем на абсолютный дубликат перед созданием (по всем статусам)
        Request tempReq(0, date, equipment, problem, priority, responsible);
        int duplicateId = system.findDuplicateRequestId(tempReq);
        if (duplicateId != -1) {
            clearScreen();
            cout << "[ОШИБКА] Такая заявка уже существует в системе (Заявка #" << duplicateId << ")!\n\n";
            cout << "Совпадающие поля:\n";
            cout << "  Дата:          " << date << "\n";
            cout << "  Оборудование:  " << equipment << "\n";
            cout << "  Проблема:      " << problem << "\n";
            cout << "  Приоритет:     " << priority << "\n";
            cout << "  Ответственный: " << responsible << "\n";
            cout << "  Статус дубликата: " << system.getRequestStatusById(duplicateId) << "\n\n";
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

// handleUpdate — обработчик изменения существующей заявки
// Пустой ввод оставляет прежнее значение поля
void handleUpdate(MaintenanceSystem& system) {
    while (true) {
        clearScreen();
        showAllRequests(system);
        cout << "Введите номер заявки для изменения и нажмите Enter.\n";
        cout << "Для возврата в главное меню введите 0 и нажмите Enter.\n\n";
        cout << "Введите номер заявки: ";
        string idStr = readNumberInput("");
        if (idStr == "0" || idStr.empty()) return;
        int id = stoi(idStr);
        if (!system.requestExists(id)) {
            cout << "[ОШИБКА] Заявка #" << id << " не найдена.\n";
            waitForEnter();
            return;
        }

        // Получаем текущие данные заявки для отображения и частичного обновления
        Request oldReq;
        for (const auto& req : system.getAllRequests()) {
            if (req.id == id) { oldReq = req; break; }
        }

        system.findRequestById(id);
        cout << "\n--- Ввод новых данных ---\n";
        cout << "Нажмите Enter, чтобы оставить прежнее значение.\n";
        cout << "Введите 0 и нажмите Enter, чтобы отменить изменение и вернуться в главное меню.\n\n";

        string date, equipment, problem, responsible;
        int finalPriority = oldReq.priority;

        cout << "Дата (ДД.ММ.ГГГГ): ";
        date = readFilteredInput("", FilterType::Date);
        if (date == "0") return;
        if (!date.empty()) {
            string err;
            if (validateDate(date, err) != 0) {
                cout << "\n[ОШИБКА] " << err << "\n";
                waitForEnter();
                return;
            }
        }

        cout << "Оборудование: ";
        equipment = readFilteredInput("", FilterType::TextWithSingleSpaces);
        if (equipment == "0") return;

        cout << "Проблема: ";
        problem = readFilteredInput("", FilterType::TextWithCommas);
        if (problem == "0") return;

        cout << "Приоритет (1-5): ";
        string prioStr = readFilteredInput("", FilterType::DigitsOnly);
        if (prioStr == "0") return;
        if (!prioStr.empty()) {
            if (!isValidPriority(prioStr)) {
                cout << "\n[ОШИБКА] Допустимые значения: 1-5.\n";
                waitForEnter();
                return;
            }
            finalPriority = stoi(prioStr);
        }

        cout << "Ответственный (ФИО): ";
        responsible = readFilteredInput("", FilterType::FullNameOnly);
        if (responsible == "0") return;
        if (!responsible.empty() && !isValidFullName(responsible)) {
            cout << "\n[ОШИБКА] Неверный формат. Ожидается ровно 3 слова.\n";
            waitForEnter();
            return;
        }

        system.updateRequest(id, date, equipment, problem, finalPriority, responsible);
        if (!askQuestion("Изменить еще одну заявку?")) return;
    }
}

// handleDelete — обработчик удаления заявки
void handleDelete(MaintenanceSystem& system) {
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

// handleSelectNext — обработчик принятия заявки в работу
// Автоматически выбирает заявку с наивысшим приоритетом из новых
void handleSelectNext(MaintenanceSystem& system) {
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
void handleViewByStatus(MaintenanceSystem& system) {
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
        if (statusChoice == '1') system.viewRequestsByStatus(Status::New);
        else if (statusChoice == '2') system.viewRequestsByStatus(Status::Active);
        else if (statusChoice == '3') system.viewRequestsByStatus(Status::Completed);
        if (!askQuestion("Посмотреть заявки с другим статусом?")) return;
    }
}

// handleSearch — обработчик поиска заявки по номеру
void handleSearch(MaintenanceSystem& system) {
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
void handleViewByPriority(MaintenanceSystem& system) {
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
void handleComplete(MaintenanceSystem& system) {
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

// handleLoadFile — обработчик загрузки данных из файла
// Включает проверку конфликтов ID и выбор режима (замена/объединение)
void handleLoadFile(MaintenanceSystem& system) {
    clearScreen();
    cout << "=== ЗАГРУЗКА ИЗ ТЕКСТОВОГО ФАЙЛА ===\n\n";

    // Получаем список файлов, содержащих хотя бы одну валидную заявку
    vector<string> files = getValidSaveFiles();
    if (files.empty()) {
        cout << "[ИНФО] В текущей директории нет файлов с корректными данными для загрузки.\n";
        waitForEnter("Для возврата в главное меню нажмите Enter...");
        return;
    }

    printFileList(files, "Доступные файлы с корректными данными:");
    cout << "Введите номер файла для загрузки и нажмите Enter.\n";
    cout << "Для возврата в главное меню введите 0.\n\n";
    cout << "Ваш выбор: ";

    string input = readNumberInput("");
    if (input.empty() || input == "0") {  // Отмена загрузки
        cout << "\nЗагрузка отменена.\n";
        waitForEnter();
        return;
    }

    int choice = stoi(input);
    // Цикл повторного ввода при неверном номере файла
    while (choice < 1 || choice >(int)files.size()) {
        cout << "\n[ОШИБКА] Неверный номер файла.\n";
        cout << "  1. Повторить ввод\n";
        cout << "  0. Выйти в главное меню\n";
        cout << "Ваш выбор: ";
        if (readMenuDigit("01") == '0') {
            cout << "\nЗагрузка отменена.\n";
            waitForEnter();
            return;
        }
        cout << "\nВведите номер файла для загрузки и нажмите Enter: ";
        input = readNumberInput("");
        if (input.empty() || input == "0") {
            cout << "\nЗагрузка отменена.\n";
            waitForEnter();
            return;
        }
        choice = stoi(input);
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
        if (readMenuDigit("01") == '0') {  // Пользователь отказался от замены
            cout << "\nЗагрузка отменена.\n";
            waitForEnter();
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
        cout << "\nЗагрузка отменена.\n";
        waitForEnter();
        return;
    }

    // Загружаем заявки с обработкой дубликатов (action == '2' означает режим объединения)
    string error;
    int duplicatesInFile = 0, duplicatesWithBase = 0;
    if (system.loadRequestsFromVector(fileRequests, action == '2', error, skippedLines, duplicatesInFile, duplicatesWithBase)) {
        cout << "\n[УСПЕХ] " << error << "\n";
    }
    else {
        cout << "\n[ОШИБКА] " << error << "\n";
    }
    waitForEnter();
}

// handleSaveFile — обработчик сохранения данных в файл
// Позволяет выбрать существующий файл для перезаписи или создать новый
void handleSaveFile(MaintenanceSystem& system) {
    clearScreen();
    cout << "=== СОХРАНЕНИЕ В ТЕКСТОВЫЙ ФАЙЛ ===\n\n";

    // Получаем все .txt файлы для возможности перезаписи существующего
    vector<string> files = getAllTxtFiles();
    printFileList(files, "Доступные файлы .txt в текущей директории:");
    cout << "Введите номер файла из списка для перезаписи, или введите новое имя файла (например, data) для создания.\n";
    cout << "Для возврата в главное меню введите 0 и нажмите Enter.\n\n";
    cout << "Ваш выбор или новое имя: ";

    // Посимвольный ввод: допускаются цифры, буквы, '_' и '-'
    string input = "";
    while (true) {
        int key = _getch();
        if (key == 0 || key == 224) {  // Игнорируем функциональные клавиши
            if (_kbhit()) { _getch(); continue; }
        }
        unsigned char uc = static_cast<unsigned char>(key);
        if (uc == 13) {  // Enter — завершение ввода
            cout << "\n";
            break;
        }
        if (uc == 8) {  // Backspace — удаление последнего символа
            if (!input.empty()) {
                input.pop_back();
                cout << "\b \b";
            }
            continue;
        }
        if (isDigit(uc) || isLatinLetter(uc) || isCyrillicLetter(uc) || uc == '_' || uc == '-') {
            input += static_cast<char>(uc);
            cout << static_cast<char>(uc);
        }
    }

    if (input == "0" || input.empty()) {  // Отмена сохранения
        cout << "\nСохранение отменено.\n";
        waitForEnter();
        return;
    }

    string finalFilename = input;
    // Определяем, является ли ввод числом (выбор из списка) или строкой (новое имя)
    // Ведущий ноль означает, что это имя файла, а не номер из списка
    bool isNumber = !input.empty() && input[0] != '0';
    for (char c : input) {
        if (!isDigit(static_cast<unsigned char>(c))) {
            isNumber = false;  // Встретили нецифровой символ — это имя файла
            break;
        }
    }

    if (isNumber) {
        int choice = stoi(input);
        // Если номер в диапазоне списка — перезаписываем существующий файл
        if (choice >= 1 && choice <= (int)files.size()) finalFilename = files[choice - 1];
        else finalFilename = normalizeFileName(input);  // Иначе создаём файл с числовым именем
    }
    else {
        finalFilename = normalizeFileName(input);  // Добавляем .txt к новому имени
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
void handleExit(MaintenanceSystem& system, bool& running) {
    clearScreen();
    cout << "=== ЗАВЕРШЕНИЕ РАБОТЫ ПРОГРАММЫ ===\n\n";
    cout << "Пожалуйста, выберите действие:\n";
    cout << "[ВНИМАНИЕ] При выборе пункта 2 несохранённые изменения будут потеряны.\n";
    cout << "  1. Сохранить все изменения и выйти\n";
    cout << "  2. Выйти без сохранения\n";
    cout << "  0. Отмена, вернуться в программу\n\n";
    cout << "Ваш выбор: ";
    char choice = readMenuDigit("012");
    if (choice == '1') {  // Сохранить и выйти
        system.setSaveOnExit(true);
        cout << "\nДанные успешно сохранены. До свидания!\n";
        running = false;
    }
    else if (choice == '2') {  // Выйти без сохранения
        system.setSaveOnExit(false);
        cout << "\nИзменения не сохранены. До свидания!\n";
        running = false;
    }
    else {  // Отмена — возврат в главное меню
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
        default:  // Недостижимо при корректной работе readMenuChoice, но оставлено для безопасности
            cout << "\n[ОШИБКА] Неверный выбор.\n";
            waitForEnter("Для продолжения нажмите Enter...");
        }
    }
}

// main — точка входа в программу
int main() {
    setupConsole();           // Настройка кодировки консоли для кириллицы
    MaintenanceSystem system; // Создание системы (автоматически загружает requests.txt)
    runMainLoop(system);      // Запуск главного цикла обработки меню
    return 0;
}