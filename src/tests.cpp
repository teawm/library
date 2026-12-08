#include <iostream>
#include "domain.h"

using namespace library;
static int checks = 0, failed = 0;

#define CHECK(cond)                                              \
    do                                                           \
    {                                                            \
        ++checks;                                                \
        if (!(cond))                                             \
        {                                                        \
            ++failed;                                            \
            std::cerr << "FAIL " << __LINE__ << ": " #cond "\n"; \
        }                                                        \
    } while (0)

#define CHECK_THROWS(expr, Ex)                                       \
    do                                                               \
    {                                                                \
        ++checks;                                                    \
        bool ok = false;                                             \
        try                                                          \
        {                                                            \
            expr;                                                    \
        }                                                            \
        catch (const Ex &)                                           \
        {                                                            \
            ok = true;                                               \
        }                                                            \
        catch (...)                                                  \
        {                                                            \
        }                                                            \
        if (!ok)                                                     \
        {                                                            \
            ++failed;                                                \
            std::cerr << "FAIL " << __LINE__ << ": ждали " #Ex "\n"; \
        }                                                            \
    } while (0)

int main()
{
    CHECK_THROWS(Book(0, "", "А", 2000, 1), ValidationError);
    CHECK_THROWS(Book(0, "Т", "А", 2000, 0), ValidationError);
    Book b(1, "Т", "А", 2000, 2);
    b.update("Т2", "А2", 2001, 3);
    CHECK(b.title() == "Т2" && b.copies() == 3);
    CHECK_THROWS(b.update("Т", "А", 1200, 1), ValidationError);
    CHECK(b.title() == "Т2");
    CHECK_THROWS(Reader(0, "Иван", "bad"), ValidationError);

    Loan l(1, 1, 1, "2026-01-01", "2026-01-15");
    CHECK(l.isOverdue("2026-01-16") && !l.isOverdue("2026-01-15"));
    l.markReturned("2026-01-20");
    CHECK(l.isReturned() && !l.isOverdue("2026-02-01"));
    CHECK_THROWS(l.markReturned("2026-01-21"), ConflictError);
    CHECK_THROWS(Loan(2, 1, 1, "2026-01-10", "2026-01-01"), ValidationError);
    CHECK(Loan::addDays("2026-01-31", 1) == "2026-02-01");
    CHECK(Loan::addDays("2024-02-28", 1) == "2024-02-29");
    CHECK(Loan::today().size() == 10);

    std::cout << "Проверок: " << checks << ", провалено: " << failed << "\n";
    return failed ? 1 : 0;
}