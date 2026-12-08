#pragma once
#include <string>
#include <vector>
#include "domain.h"   // только порт IStore, никакого libpqxx

namespace library {
struct OverdueItem { int loanId; std::string bookTitle, readerName, dueDate; };

class LibraryService {
public:
    static constexpr int kMaxActive = 3;
    explicit LibraryService(IStore& store) : store_(store) {}

    Book addBook(std::string t, std::string a, int y, int c) {
        return store_.addBook(Book(0, std::move(t), std::move(a), y, c));
    }
    void updateBook(int id, std::string t, std::string a, int y, int c) {
        Book b = requireBook(id);
        b.update(std::move(t), std::move(a), y, c);
        store_.updateBook(b);
    }
    void removeBook(int id) {
        requireBook(id);
        if (store_.anyByBook(id) > 0) throw ConflictError("По книге есть выдачи в истории");
        store_.removeBook(id);
    }
    std::vector<Book> books() { return store_.books(); }

    Reader addReader(std::string n, std::string e) { return store_.addReader(Reader(0, std::move(n), std::move(e))); }
    void removeReader(int id) {
        requireReader(id);
        if (store_.anyByReader(id) > 0) throw ConflictError("У читателя есть выдачи в истории");
        store_.removeReader(id);
    }
    std::vector<Reader> readers() { return store_.readers(); }

    Loan lend(int bookId, int readerId, int days = 14) {
        if (days < 1 || days > 365) throw ValidationError("Срок выдачи: 1..365 дней");
        const Book b = requireBook(bookId);
        requireReader(readerId);
        if (store_.activeByBook(bookId) >= b.copies()) throw ConflictError("Свободных экземпляров нет");
        if (store_.activeByReader(readerId) >= kMaxActive) throw ConflictError("Лимит активных выдач читателя");
        const auto today = Loan::today();
        return store_.addLoan(Loan(0, bookId, readerId, today, Loan::addDays(today, days)));
    }
    void giveBack(int loanId) {
        auto l = store_.loan(loanId);
        if (!l) throw NotFoundError("Выдача не найдена");
        l->markReturned(Loan::today());
        store_.closeLoan(loanId, *l->returnDate());
    }
    std::vector<Loan> loans() { return store_.loans(); }

    std::vector<OverdueItem> overdueReport() {
        std::vector<OverdueItem> out;
        for (const auto& l : store_.overdue(Loan::today())) {
            auto b = store_.book(l.bookId());
            auto r = store_.reader(l.readerId());
            out.push_back({l.id(), b ? b->title() : "?", r ? r->name() : "?", l.dueDate()});
        }
        return out;
    }
private:
    Book requireBook(int id) {
        auto b = store_.book(id);
        if (!b) throw NotFoundError("Книга не найдена");
        return *b;
    }
    Reader requireReader(int id) {
        auto r = store_.reader(id);
        if (!r) throw NotFoundError("Читатель не найден");
        return *r;
    }
    IStore& store_;
};
}