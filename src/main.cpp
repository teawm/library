#include <cstdlib>
#include <iostream>
#include <pqxx/pqxx>
#include "repository.h"
#include "service.h"

#define green   "\033[1;32m"
#define blue    "\033[1;34m"
#define white   "\033[0;37m"
#define book    "\033[0;33m"
#define reader  "\033[1;31m"
#define gives   "\033[1;36m"
#define exit    "\033[1;35m"

namespace {
using namespace library;
std::string conninfoFromEnv() {
    if (const char* url = std::getenv("DATABASE_URL")) return url;
    auto env = [](const char* k, const char* d) { const char* v = std::getenv(k); return v ? v : d; };
    std::string s = std::string("host=") + env("PGHOST", "localhost") +
                    " port=" + env("PGPORT", "5432") +
                    " dbname=" + env("PGDATABASE", "library") +
                    " user=" + env("PGUSER", "postgres");
    if (const char* pw = std::getenv("PGPASSWORD")) s += std::string(" password=") + pw;
    return s;
}
std::string readLine(const std::string& prompt) {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) throw AppError("Ввод закрыт");
    return line;
}
int readInt(const std::string& prompt, int lo, int hi) {
    for (;;) {
        const std::string line = readLine(prompt);
        try {
            size_t pos = 0;
            const int v = std::stoi(line, &pos);
            if (pos == line.size() && v >= lo && v <= hi) return v;
        } catch (const std::exception&) {}
        std::cout << "Нужно целое число от " << lo << " до " << hi << ".\n";
    }
}
void printMenu() {
    std::cout << "\n" << green <<
                 "╔══════════════════════════[" <<                  blue                 << "Библиотека" <<                green                  << "]══════════════════════════╗\n"
                 "╠══════[" << book << "Книжки" << green << "]══════╦══════[" << reader << "Читатели" << green << "]══════╦══════[" << gives << "Выдачи" << green <<     "]══════╣\n"
                 "║ " << book << "1. список книг    " << green << " ║ " << reader << "5. список читателей " << green << " ║ " << gives << "8. список выдач   " << green <<     " ║\n"
                 "║ " << book << "2. добавить книгу " << green << " ║ " << reader << "6. добавить читателя" << green << " ║ " << gives << "9. выдать книгу   " << green <<     " ║\n"
                 "║ " << book << "3. изменить книгу " << green << " ║ " << reader << "7. удалить читателя " << green << " ║ " << gives << "10. вернуть книгу " << green <<     " ║\n"
                 "║ " << book << "4. удалить книгу  " << green << " ║ " << reader << "                    " << green << " ║ " << gives << "11. просрочки     " << green <<     " ║\n" 
                 "╚═" <<         "══════════════════" <<          "═╩═" <<           "════════════════════" <<          "═╩═" << "═════════[" << exit <<"0. Выход" << green << "]╝\n"
                 << white;
}
void handle(LibraryService& s, int c) {
    switch (c) {
        case 1:
            for (const auto& b : s.books())
                std::cout << "#" << b.id() << " | " << b.title() << " | " << b.author()
                          << " | " << b.year() << " | экз.: " << b.copies() << "\n";
            break;
        case 2: {
            const auto t = readLine("Название: "), a = readLine("Автор: ");
            const int y = readInt("Год (1450..2100): ", 1450, 2100);
            const int n = readInt("Экземпляров (1..1000): ", 1, 1000);
            std::cout << "Добавлена книга #" << s.addBook(t, a, y, n).id() << "\n";
            break;
        }
        case 3: {
            const int id = readInt("id книги: ", 1, 1000000);
            const auto t = readLine("Название: "), a = readLine("Автор: ");
            const int y = readInt("Год (1450..2100): ", 1450, 2100);
            const int n = readInt("Экземпляров (1..1000): ", 1, 1000);
            s.updateBook(id, t, a, y, n);
            std::cout << "Книга обновлена.\n";
            break;
        }
        case 4: s.removeBook(readInt("id книги: ", 1, 1000000)); std::cout << "Книга удалена.\n"; break;
        case 5:
            for (const auto& r : s.readers())
                std::cout << "#" << r.id() << " | " << r.name() << " | " << r.email() << "\n";
            break;
        case 6: {
            const auto n = readLine("Имя: "), e = readLine("Email: ");
            std::cout << "Добавлен читатель #" << s.addReader(n, e).id() << "\n";
            break;
        }
        case 7: s.removeReader(readInt("id читателя: ", 1, 1000000)); std::cout << "Читатель удалён.\n"; break;
        case 8:
            for (const auto& l : s.loans())
                std::cout << "#" << l.id() << " | книга #" << l.bookId() << " | читатель #" << l.readerId()
                          << " | " << l.loanDate() << " .. " << l.dueDate() << " | "
                          << (l.isReturned() ? "возврат " + *l.returnDate() : "на руках") << "\n";
            break;
        case 9: {
            const int b = readInt("id книги: ", 1, 1000000), r = readInt("id читателя: ", 1, 1000000);
            const int d = readInt("Срок в днях (1..365): ", 1, 365);
            std::cout << "Оформлена выдача #" << s.lend(b, r, d).id() << "\n";
            break;
        }
        case 10: s.giveBack(readInt("id выдачи: ", 1, 1000000)); std::cout << "Возврат оформлен.\n"; break;
        case 11:
            for (const auto& i : s.overdueReport())
                std::cout << "Выдача #" << i.loanId << " | " << i.bookTitle << " | " << i.readerName
                          << " | срок " << i.dueDate << "\n";
            break;
        default: break;
    }
}
}

int main() {
    using namespace library;
    try {
        pqxx::connection conn(conninfoFromEnv());
        PgStore store(conn);
        LibraryService service(store);
        for (;;) {
            printMenu();
            int choice = 0;
            try { choice = readInt("Пункт меню: ", 0, 11); }
            catch (const AppError&) { std::cout << "Ввод закрыт, выход.\n"; break; }
            if (choice == 0) break;
            try { handle(service, choice); }
            catch (const AppError& e) { std::cout << "Ошибка: " << e.what() << "\n"; }
        }
    } catch (const pqxx::broken_connection& e) {
        std::cerr << "Не удалось подключиться к PostgreSQL: " << e.what()
                  << "\nПроверьте PG*/DATABASE_URL и доступность сервера.\n";
        return 1;
    } catch (const std::exception& e) {
        std::cerr << "Ошибка: " << e.what() << "\n";
        return 1;
    }
    return 0;
}