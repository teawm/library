#pragma once
#include <pqxx/pqxx>
#include "domain.h"

namespace library {
class PgStore final : public IStore {
public:
    explicit PgStore(pqxx::connection& c) : conn_(c) {}
    Book addBook(const Book&) override;
    std::optional<Book> book(int id) override;
    std::vector<Book> books() override;
    void updateBook(const Book&) override;
    void removeBook(int id) override;
    Reader addReader(const Reader&) override;
    std::optional<Reader> reader(int id) override;
    std::vector<Reader> readers() override;
    void removeReader(int id) override;
    Loan addLoan(const Loan&) override;
    std::optional<Loan> loan(int id) override;
    std::vector<Loan> loans() override;
    std::vector<Loan> overdue(const std::string& today) override;
    int activeByBook(int id) override;
    int activeByReader(int id) override;
    int anyByBook(int id) override;
    int anyByReader(int id) override;
    void closeLoan(int id, const std::string& date) override;
private:
    pqxx::connection& conn_;
};
}