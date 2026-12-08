# Библиотека

Слои по файлам: 
- `domain.h` — сущности и порт IStore; 
- `repository.*` — SQL (libpqxx);
- `service.h` — бизнес-правила; 
- `main.cpp` — меню и сборка объектов; 
- `tests/tests.cpp` — тесты домена.

## Зависимости
sudo apt install g++ cmake libpqxx-dev postgresql

## Сборка и запуск
    cmake -S . -B build && cmake --build build -j
    createdb library && psql -d library -f sql/init.sql
    export PGDATABASE=library PGUSER=postgres PGPASSWORD=secret
    ./build/library

## Тесты
    ctest --test-dir build --output-on-failure

## Правила домена
нет свободных экземпляров -> выдача запрещена; не более 3 активных выдач на читателя;
возврат один раз и не раньше выдачи; удаление книги/читателя с историей выдач запрещено.
