CREATE TABLE IF NOT EXISTS books (
    id     SERIAL PRIMARY KEY,
    title  TEXT NOT NULL CHECK (length(trim(title)) > 0),
    author TEXT NOT NULL CHECK (length(trim(author)) > 0),
    year   INT  NOT NULL CHECK (year BETWEEN 1450 AND 2100),
    copies INT  NOT NULL CHECK (copies >= 1)
);
CREATE TABLE IF NOT EXISTS readers (
    id    SERIAL PRIMARY KEY,
    name  TEXT NOT NULL CHECK (length(trim(name)) > 0),
    email TEXT NOT NULL UNIQUE CHECK (position('@' in email) > 1)
);
CREATE TABLE IF NOT EXISTS loans (
    id          SERIAL PRIMARY KEY,
    book_id     INT  NOT NULL REFERENCES books(id)   ON DELETE RESTRICT,
    reader_id   INT  NOT NULL REFERENCES readers(id) ON DELETE RESTRICT,
    loan_date   DATE NOT NULL,
    due_date    DATE NOT NULL,
    return_date DATE,
    CHECK (due_date >= loan_date),
    CHECK (return_date IS NULL OR return_date >= loan_date)
);
CREATE INDEX IF NOT EXISTS loans_active_book_idx   ON loans(book_id)   WHERE return_date IS NULL;
CREATE INDEX IF NOT EXISTS loans_active_reader_idx ON loans(reader_id) WHERE return_date IS NULL;