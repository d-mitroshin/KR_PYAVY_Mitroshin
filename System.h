#pragma once
#include <iostream>
#include <string>
#include <vector>

using namespace std;

// Типы фильтрации пользовательского ввода
enum class FilterType { Date, DigitsOnly, TextWithSingleSpaces, TextWithCommas, FullNameOnly };
// Статусы заявки в системе
enum class Status { New, Active, Completed };

// ==================== ФУНКЦИИ ВАЛИДАЦИИ ====================

// isCyrillicLetter — проверяет, является ли символ кириллической буквой (Windows-1251 и DOS-866)
bool isCyrillicLetter(unsigned char c);
// isLatinLetter — проверяет, является ли символ латинской буквой
bool isLatinLetter(unsigned char c);
// isDigit — проверяет, является ли символ цифрой
bool isDigit(unsigned char c);
// isSpecialChar — проверяет, является ли символ допустимым спецсимволом
bool isSpecialChar(unsigned char c);
// isLeapYear — проверяет, является ли год високосным
bool isLeapYear(int year);
// validateDate — валидирует дату в формате ДД.ММ.ГГГГ (0 успех, 1 формат, 2 значение)
int validateDate(const string& date, string& errorMsg);
// isValidTextWith — общая проверка текстового поля по предикату допустимости символов
bool isValidTextWith(const string& text, bool (*charAllowed)(unsigned char));
// isValidEquipment — валидирует наименование оборудования
bool isValidEquipment(const string& equipment);
// isValidProblem — валидирует описание неисправности
bool isValidProblem(const string& problem);
// isValidFullName — валидирует ФИО (ровно 3 слова, дефис внутри слов)
bool isValidFullName(const string& fullName);
// isValidPriority — проверяет, что строка содержит одну цифру от 1 до 5
bool isValidPriority(const string& s);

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
    static Status parseStatus(const string& str) {
        if (str == "Новая") return Status::New;
        if (str == "Активная") return Status::Active;
        if (str == "Завершенная") return Status::Completed;
        return Status::New;
    }
};

// parseRequestLine — разбирает одну строку файла в заявку и валидирует её поля
bool parseRequestLine(const string& line, Request& out);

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

    PriorityQueue();
    ~PriorityQueue();

    // Запрет копирования для предотвращения двойного освобождения памяти
    PriorityQueue(const PriorityQueue&) = delete;
    PriorityQueue& operator=(const PriorityQueue&) = delete;

    void clear();                          // Освобождает всю память очереди
    bool isEmpty() const;                  // Проверяет, пуста ли очередь
    void insert(const Request& req);       // Вставляет с сортировкой по приоритету
    bool extract(Request& outReq);         // Извлекает первый (наивысший приоритет)
    bool removeById(int id);               // Удаляет заявку по ID
    QueueNode* findById(int id) const;     // Ищет узел по ID
};

// MaintenanceSystem — система управления заявками на техническое обслуживание
// Хранит три очереди (новые, активные, завершённые) и предоставляет CRUD-операции
class MaintenanceSystem {
private:
    PriorityQueue newQueue;       // Очередь новых заявок
    PriorityQueue activeQueue;    // Очередь заявок в работе
    PriorityQueue completedQueue; // Очередь завершённых заявок
    int nextId;                   // Следующий свободный ID для новой заявки
    bool saveOnExit;              // Флаг: сохранять ли данные при выходе

    PriorityQueue* findQueueByRequestId(int id);          // Очередь, содержащая заявку
    void addRequest(const Request& req);                  // Вставка готовой заявки по статусу
    void writeQueueTo(ostream& out, const PriorityQueue& q) const; // Запись очереди в поток

public:
    MaintenanceSystem();
    ~MaintenanceSystem();

    // Запрет копирования для корректной работы с динамической памятью
    MaintenanceSystem(const MaintenanceSystem&) = delete;
    MaintenanceSystem& operator=(const MaintenanceSystem&) = delete;

    void setSaveOnExit(bool val);
    void clearAll();
    int createRequest(const string& date, const string& equipment,
        const string& problem, int priority, const string& responsible);
    bool updateRequest(int id, const string& date, const string& equipment,
        const string& problem, int priority, const string& responsible);
    bool deleteRequest(int id);
    bool selectNextRequest();
    bool completeRequest(int id);
    void printRequestBlock(const Request& r) const;
    void viewRequestsByStatus(Status status) const;
    bool getRequestById(int id, Request& out) const;
    void findRequestById(int id) const;
    void viewRequestsByPriority(int priority) const;
    vector<Request> getAllRequests() const;
    bool requestExists(int id) const;
    int findDuplicateRequestId(const Request& req) const;
    bool parseFileToRequests(const string& filename, vector<Request>& outRequests, int& skippedLines) const;
    vector<int> findIdConflicts(const vector<Request>& fileRequests) const;
    bool loadRequestsFromVector(const vector<Request>& fileRequests, bool merge, string& error, int skippedLines);
    bool saveToUserFile(const string& filename, string& error) const;
    void saveToFile(const string& filename) const;
    void loadFromFile(const string& filename);
};

// ==================== ФАЙЛОВЫЕ ОПЕРАЦИИ ====================

// getTxtFiles — возвращает отсортированный список .txt файлов (onlyValid — только с валидными заявками)
vector<string> getTxtFiles(bool onlyValid);
// getValidSaveFiles — список .txt файлов с валидными данными
vector<string> getValidSaveFiles();
// getAllTxtFiles — список всех .txt файлов
vector<string> getAllTxtFiles();