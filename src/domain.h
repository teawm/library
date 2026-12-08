#pragma once
#include <ctime>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace library {
struct AppError : std::runtime_error { using std::runtime_error::runtime_error; };
struct ValidationError : AppError { using AppError::AppError; };
struct NotFoundError   : AppError { using AppError::AppError; };
struct ConflictError   : AppError { using AppError::AppError; };
struct StorageError    : AppError { using AppError::AppError; };

class Book {
public:
    Book(int id, std::string title, std::string author, int year, int copies)
        : id_(id), title_(std::move(title)), author_(std::move(author)), year_(year), copies_(copies) {
        if (title_.empty() || author_.empty()) throw ValidationError("Название и автор обязательны");
        if (year_ < 1450 || year_ > 2100)      throw ValidationError("Год издания вне 1450..2100");
        if (copies_ < 1)                       throw ValidationError("Экземпляров должно быть >= 1");
    }
    int id() const { return id_; }
    const std::string& title() const { return title_; }
    const std::string& author() const { return author_; }
    int year() const { return year_; }
    int copies() const { return copies_; }
    void assignId(int id) { if (id_ != 0) throw ValidationError("id уже назначен"); id_ = id; }
    void update(std::string t, std::string a, int y, int c) { *this = Book(id_, std::move(t), std::move(a), y, c); }
private:
    int id_; std::string title_, author_; int year_, copies_;
};

class Reader {
public:
    Reader(int id, std::string name, std::string email)
        : id_(id), name_(std::move(name)), email_(std::move(email)) {
        if (name_.empty()) throw ValidationError("Имя читателя обязательно");
        if (email_.size() < 5 || email_.find('@') == std::string::npos)
            throw ValidationError("Некорректный email: " + email_);
    }
    int id() const { return id_; }
    const std::string& name() const { return name_; }
    const std::string& email() const { return email_; }
    void assignId(int id) { if (id_ != 0) throw ValidationError("id уже назначен"); id_ = id; }
private:
    int id_; std::string name_, email_;
};

class Loan {
public:
    Loan(int id, int bookId, int readerId, std::string loanDate, std::string dueDate,
         std::optional<std::string> returnDate = std::nullopt)
        : id_(id), bookId_(bookId), readerId_(readerId), loanDate_(std::move(loanDate)),
          dueDate_(std::move(dueDate)), returnDate_(std::move(returnDate)) {
        if (dueDate_ < loanDate_) throw ValidationError("Срок возврата раньше даты выдачи");
        if (returnDate_ && *returnDate_ < loanDate_) throw ValidationError("Возврат раньше выдачи");
    }
    int id() const { return id_; }
    int bookId() const { return bookId_; }
    int readerId() const { return readerId_; }
    const std::string& loanDate() const { return loanDate_; }
    const std::string& dueDate() const { return dueDate_; }
    const std::optional<std::string>& returnDate() const { return returnDate_; }
    bool isReturned() const { return returnDate_.has_value(); }
    // ISO-строки фиксированной ширины сравниваются как даты.
    bool isOverdue(const std::string& today) const { return !isReturned() && dueDate_ < today; }
    void markReturned(const std::string& when) {
        if (isReturned()) throw ConflictError("Выдача уже закрыта");
        if (when < loanDate_) throw ValidationError("Возврат раньше выдачи");
        returnDate_ = when;
    }
    void assignId(int id) { if (id_ != 0) throw ValidationError("id уже назначен"); id_ = id; }
    static std::string today() {                      // POSIX; Windows: localtime_s
        std::time_t t = std::time(nullptr); std::tm tm{};
        localtime_r(&t, &tm);
        char buf[11]; std::strftime(buf, sizeof buf, "%Y-%m-%d", &tm); return buf;
    }
    static std::string addDays(const std::string& iso, int days) {   // POSIX; Windows: sscanf
        std::tm tm{}; strptime(iso.c_str(), "%Y-%m-%d", &tm);
        tm.tm_mday += days; std::mktime(&tm);           // нормализует переходы месяца/года
        char buf[11]; std::strftime(buf, sizeof buf, "%Y-%m-%d", &tm); return buf;
    }
private:
    int id_, bookId_, readerId_;
    std::string loanDate_, dueDate_;
    std::optional<std::string> returnDate_;
};

// Порт хранилища: сервис зависит от него, а не от libpqxx.
struct IStore {
    virtual ~IStore() = default;
    virtual Book addBook(const Book&) = 0;
    virtual std::optional<Book> book(int id) = 0;
    virtual std::vector<Book> books() = 0;
    virtual void updateBook(const Book&) = 0;
    virtual void removeBook(int id) = 0;
    virtual Reader addReader(const Reader&) = 0;
    virtual std::optional<Reader> reader(int id) = 0;
    virtual std::vector<Reader> readers() = 0;
    virtual void removeReader(int id) = 0;
    virtual Loan addLoan(const Loan&) = 0;
    virtual std::optional<Loan> loan(int id) = 0;
    virtual std::vector<Loan> loans() = 0;
    virtual std::vector<Loan> overdue(const std::string& today) = 0;
    virtual int activeByBook(int id) = 0;
    virtual int activeByReader(int id) = 0;
    virtual int anyByBook(int id) = 0;
    virtual int anyByReader(int id) = 0;
    virtual void closeLoan(int id, const std::string& date) = 0;
};
}