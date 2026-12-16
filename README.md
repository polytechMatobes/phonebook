# Телефонный справочник

## Task 0: структура кода

```mermaid
classDiagram
    ConsoleUI --> PhoneBook
    MainWindow --> PhoneBook
    PhoneBook --> IContactStorage
    PhoneBook ..> Validator
    IContactStorage <|.. FileStorage
    IContactStorage <|.. DbStorage
    PhoneBook o-- Contact
    Contact *-- PhoneNumber
    Contact *-- Date
```

| Класс | Назначение | Этап |
|---|---|---|
| `Date` | дата, високосные годы, сравнение | 1 |
| `PhoneNumber` | номер и его тип | 1 |
| `Contact` | данные одного человека | 1 |
| `Validator` | нормализация и проверка ввода | 1 |
| `IContactStorage` | интерфейс хранилища | 1 |
| `FileStorage` | хранение в файле | 1 |
| `PhoneBook` | добавление, правка, удаление, поиск, сортировка | 1 |
| `ConsoleUI` | консольное меню | 1 |
| `MainWindow` | главное окно с таблицей | 2 |
| `ContactDialog` | диалог добавления и редактирования | 2 |
| `ContactTableModel` | модель для `QTableView` | 2 |
| `DbStorage` | хранение в PostgreSQL | 2 |

## Принципы
- Ядро (`include/phonebook`) не зависит от Qt. Строки в UTF-8.
- Интерфейс и хранилище не знают друг о друге, связь через `PhoneBook`.
- Хранилище выбирается конфигурационным файлом (task 2).

## Task 1: консольная версия без Qt

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
./build/phonebook            
```

**Файл:** одна строка на контакт, поля через `|`
(`id|фамилия|имя|отчество|адрес|дата|email|телефоны`), спецсимволы экранируются.
Запись идёт через временный файл. Повреждённый файл не перезаписывается.

**Правила ввода**
- Телефоны хранятся в виде `+7XXXXXXXXXX`.
- В домене email разрешены точки.
- Поиск без учёта регистра, заполненные поля объединяются по «И».
