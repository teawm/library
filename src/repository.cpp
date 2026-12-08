#include "repository.h"

namespace library {
namespace {
template <class F>
auto guard(F&& f) -> decltype(f()) {
    try { return f(); }
    catch (const pqxx::broken_connection& e) { throw StorageError(std::string("Нет соединения с PostgreSQL: ") + e.what()); }
    catch (const pqxx::sql_error& e)         { throw StorageError(std::string("Ошибка SQL: ") + e.what()); }
    catch (const pqxx::usage_error& e)       { throw StorageError(std::string("Ошибка клиента БД: ") + e.what()); }
}
Book bookRow(const pqxx::row& r) {
    return Book(r["id"].as<int>(), r["title"].as<std::string>(), r["author"].as<std::string>(),
                r["year"].as<int>(), r["copies"].as<int>());
}
Reader readerRow(const pqxx::row& r) {
    return Reader(r["id"].as<int>(), r["name"].as<std::string>(), r["email"].as<std::string>());
}
Loan loanRow(const pqxx::row& r) {
    std::optional<std::string> ret;
    if (!r["return_date"].is_null()) ret = r["return_date"].as<std::string>();
    return Loan(r["id"].as<int>(), r["book_id"].as<int>(), r["reader_id"].as<int>(),
                r["loan_date"].as<std::string>(), r["due_date"].as<std::string>(), ret);
}
const char* kBooks = "SELECT id,title,author,year,copies FROM books";
const char* kLoans = "SELECT id,book_id,reader_id,loan_date,due_date,return_date FROM loans";

std::vector<Loan> loansQuery(pqxx::connection& c, const std::string& sql, const std::string& p = "") {
    pqxx::nontransaction nx(c);
    const pqxx::result r = p.empty() ? nx.exec(sql) : nx.exec_params(sql, p);
    std::vector<Loan> out;
    for (const auto& row : r) out.push_back(loanRow(row));
    return out;
}
int countQuery(pqxx::connection& c, const char* sql, int id) {
    pqxx::nontransaction nx(c);
    return nx.exec_params(sql, id)[0][0].as<int>();
}
}  // namespace

Book PgStore::addBook(const Book& b) {
    return guard([&] {
        pqxx::work tx(conn_);
        auto r = tx.exec_params("INSERT INTO books(title,author,year,copies) VALUES($1,$2,$3,$4) RETURNING id",
                                b.title(), b.author(), b.year(), b.copies());
        tx.commit();
        Book saved = b; saved.assignId(r[0][0].as<int>()); return saved;
    });
}
std::optional<Book> PgStore::book(int id) {
    return guard([&]() -> std::optional<Book> {
        pqxx::nontransaction nx(conn_);
        auto r = nx.exec_params(std::string(kBooks) + " WHERE id=$1", id);
        return r.empty() ? std::nullopt : std::optional<Book>(bookRow(r[0]));
    });
}
std::vector<Book> PgStore::books() {
    return guard([&] {
        pqxx::nontransaction nx(conn_);
        std::vector<Book> out;
        for (const auto& row : nx.exec(std::string(kBooks) + " ORDER BY id")) out.push_back(bookRow(row));
        return out;
    });
}
void PgStore::updateBook(const Book& b) {
    guard([&] {
        pqxx::work tx(conn_);
        auto r = tx.exec_params("UPDATE books SET title=$2,author=$3,year=$4,copies=$5 WHERE id=$1",
                                b.id(), b.title(), b.author(), b.year(), b.copies());
        if (r.affected_rows() == 0) throw NotFoundError("Книга не найдена");
        tx.commit();
    });
}
void PgStore::removeBook(int id) {
    guard([&] {
        pqxx::work tx(conn_);
        if (tx.exec_params("DELETE FROM books WHERE id=$1", id).affected_rows() == 0)
            throw NotFoundError("Книга не найдена");
        tx.commit();
    });
}
Reader PgStore::addReader(const Reader& rd) {
    return guard([&] {
        pqxx::work tx(conn_);
        auto r = tx.exec_params("INSERT INTO readers(name,email) VALUES($1,$2) RETURNING id", rd.name(), rd.email());
        tx.commit();
        Reader saved = rd; saved.assignId(r[0][0].as<int>()); return saved;
    });
}
std::optional<Reader> PgStore::reader(int id) {
    return guard([&]() -> std::optional<Reader> {
        pqxx::nontransaction nx(conn_);
        auto r = nx.exec_params("SELECT id,name,email FROM readers WHERE id=$1", id);
        return r.empty() ? std::nullopt : std::optional<Reader>(readerRow(r[0]));
    });
}
std::vector<Reader> PgStore::readers() {
    return guard([&] {
        pqxx::nontransaction nx(conn_);
        std::vector<Reader> out;
        for (const auto& row : nx.exec("SELECT id,name,email FROM readers ORDER BY id")) out.push_back(readerRow(row));
        return out;
    });
}
void PgStore::removeReader(int id) {
    guard([&] {
        pqxx::work tx(conn_);
        if (tx.exec_params("DELETE FROM readers WHERE id=$1", id).affected_rows() == 0)
            throw NotFoundError("Читатель не найден");
        tx.commit();
    });
}
Loan PgStore::addLoan(const Loan& l) {
    return guard([&] {
        pqxx::work tx(conn_);
        auto r = tx.exec_params("INSERT INTO loans(book_id,reader_id,loan_date,due_date) "
                                "VALUES($1,$2,$3::date,$4::date) RETURNING id",
                                l.bookId(), l.readerId(), l.loanDate(), l.dueDate());
        tx.commit();
        Loan saved = l; saved.assignId(r[0][0].as<int>()); return saved;
    });
}
std::optional<Loan> PgStore::loan(int id) {
    return guard([&]() -> std::optional<Loan> {
        pqxx::nontransaction nx(conn_);
        auto r = nx.exec_params(std::string(kLoans) + " WHERE id=$1", id);
        return r.empty() ? std::nullopt : std::optional<Loan>(loanRow(r[0]));
    });
}
std::vector<Loan> PgStore::loans() {
    return guard([&] { return loansQuery(conn_, std::string(kLoans) + " ORDER BY id"); });
}
std::vector<Loan> PgStore::overdue(const std::string& today) {
    return guard([&] {
        return loansQuery(conn_, std::string(kLoans) +
                          " WHERE return_date IS NULL AND due_date < $1::date ORDER BY id", today);
    });
}
int PgStore::activeByBook(int id) {
    return guard([&] { return countQuery(conn_, "SELECT count(*) FROM loans WHERE book_id=$1 AND return_date IS NULL", id); });
}
int PgStore::activeByReader(int id) {
    return guard([&] { return countQuery(conn_, "SELECT count(*) FROM loans WHERE reader_id=$1 AND return_date IS NULL", id); });
}
int PgStore::anyByBook(int id) {
    return guard([&] { return countQuery(conn_, "SELECT count(*) FROM loans WHERE book_id=$1", id); });
}
int PgStore::anyByReader(int id) {
    return guard([&] { return countQuery(conn_, "SELECT count(*) FROM loans WHERE reader_id=$1", id); });
}
void PgStore::closeLoan(int id, const std::string& date) {
    guard([&] {
        pqxx::work tx(conn_);
        auto r = tx.exec_params("UPDATE loans SET return_date=$2::date WHERE id=$1 AND return_date IS NULL", id, date);
        if (r.affected_rows() == 0) throw ConflictError("Выдача не найдена или уже закрыта");
        tx.commit();
    });
}
}  // namespace library