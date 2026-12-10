#pragma once

class MaintenanceSystem;

// setupConsole Ч настраивает кодировку консоли дл€ корректного отображени€ кириллицы
void setupConsole();

// runMainLoop Ч главный цикл программы, отображает меню и вызывает обработчики
void runMainLoop(MaintenanceSystem& system);