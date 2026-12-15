# PRODIGY DB
### Small Engine. Powerful Data.

A small, dependency-free C++20 relational database project for learning how SQL processing and persistent storage fit together. It builds directly in VS Code with CMake and a C++ compiler.

## Implemented in this starter release
- SQL statement splitting that respects quoted strings; tokenizer with line/column diagnostics.
- `CREATE DATABASE`, `SHOW DATABASES`, `USE`, `DROP DATABASE`.
- `CREATE TABLE`, `DROP TABLE`, `SHOW TABLES`, `DESCRIBE`.
- `INSERT` with optional column list; `SELECT *` or selected columns; basic `WHERE` comparisons; `UPDATE`; `DELETE`.
- `NOT NULL`, `PRIMARY KEY`, `UNIQUE`, and `DEFAULT` column constraints.
- Persistent, versioned, checksummed table files (custom text encoding; no external database).
- Interactive multi-line SQL shell, SQL script mode, `--database`, `HELP`, `VERSION`, `STATUS`, `CLEAR`, `EXIT`.
- CTest smoke test.

## Build in VS Code

Install a C++20 compiler (MSVC Build Tools on Windows, or GCC/Clang), CMake 3.20+, and the VS Code **C/C++** and **CMake Tools** extensions.

Open this folder in VS Code, then use **CMake: Configure** and **CMake: Build** from the Command Palette. Or use the terminal:

### Windows (PowerShell)
```powershell
cmake -S . -B build
cmake --build build --config Release
.\build\Release\prodigy.exe
```
If your generator puts the executable directly in `build`, run `.\build\prodigy.exe`.

### Linux / macOS
```bash
cmake -S . -B build
cmake --build build -j
./build/prodigy
```

Run a script:
```bash
./build/prodigy --file examples/university.sql
```
On Windows use `.\build\Release\prodigy.exe --file examples\university.sql`.

## Quick start
```sql
CREATE DATABASE university;
USE university;
CREATE TABLE students (
  id INTEGER PRIMARY KEY,
  name TEXT NOT NULL,
  branch TEXT DEFAULT 'Undeclared',
  cgpa DOUBLE
);
INSERT INTO students VALUES (1, 'Utkarsh', 'IT', 9.2);
SELECT * FROM students;
```

Data is stored under `./data/<database>/`. The active database is selected with `USE` or `--database`.

## Architecture
```mermaid
flowchart TD
  A[SQL input] --> B[Statement splitter and tokenizer]
  B --> C[SQL command dispatcher]
  C --> D[Relational operations]
  D --> E[Schema and constraint validation]
  E --> F[Custom persistent table files]
  F --> G[Checksummed reload on startup]
```

## Important scope and limitations
This is a working educational baseline, not the full feature set of a production RDBMS and not a replacement for SQLite/PostgreSQL. It does **not** yet implement a B+ tree, page buffer/LRU, WAL, crash-atomic transactions, MVCC/isolation, joins, GROUP BY/aggregates, ORDER BY, LIMIT/OFFSET, subqueries, or a cost-based query planner. `WHERE` currently supports one simple comparison predicate. Files are rewritten atomically via a temporary file where supported, but this is not a WAL durability guarantee. Treat the engine as a learning project and back up its `data/` directory.

## Tests
```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```
