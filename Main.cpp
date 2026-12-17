#include "System.h"
#include "Interface.h"

// main - точка входа в программу
int main() {
    setupConsole();           // Настройка кодировки консоли для кириллицы
    MaintenanceSystem system; // Создание системы (автоматически загружает requests.txt)
    runMainLoop(system);      // Запуск главного цикла обработки меню
    return 0;
}