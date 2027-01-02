# Student Record Management System (C)

A console-based Student Record Management System written in portable **ISO C99**. It supports full CRUD operations, search, sorting, summary statistics, CSV export, and persistent plain-text file storage (`students.txt`).

## Features

- **Add Student** — Validates unique Roll No, age, semester, marks (0–100), email, and phone number.
- **View All Students** — Displays records in a formatted ASCII table with automatically computed letter grades (`A+`, `A`, `B`, `C`, `D`, `F`).
- **Search Student** — Look up by exact Roll No, or case-insensitive keyword search on Name or Department.
- **Update Student** — Quickly update just a student's **Name** or **CGPA (0.0–10.0)**, or edit all fields (press Enter to keep current values). CGPA maps directly to marks (`marks = CGPA × 10`) so grades, statistics, and `students.txt` stay in sync.
- **Delete Student** — Displays the matching record and asks for confirmation before deleting.
- **Sort Students** — Sort ascending or descending by Roll No, Name, or Marks.
- **Summary Statistics** — Shows total students, average/highest/lowest marks, pass rate, and grade distribution.
- **Export to CSV** — Exports all records (with proper CSV quoting) to `students.csv` or a custom filename.
- **Persistent Storage** — Automatically loads from `students.txt` on startup and saves on exit (and after every change).

## Project Structure

```text
student_management/
├── main.c       # Interactive CLI menu and user workflows
├── student.h    # Data structures, constants, and function declarations
├── student.c    # Storage, sorting, validation, display, and statistics logic
├── Makefile     # Cross-platform build file (Windows & Linux/macOS)
└── README.md
```

## Build & Run

### Windows (MinGW GCC)

If `gcc` is not in your `PATH`, add `C:\MinGW\bin` to the current PowerShell session first:

```powershell
$env:PATH = "C:\MinGW\bin;$env:PATH"
cd c:\Users\gurup\Projects\student_management
gcc -std=c99 -Wall -Wextra -Wpedantic -O2 main.c student.c -o student_manager.exe
.\student_manager.exe
```

Or with `mingw32-make`:

```powershell
$env:PATH = "C:\MinGW\bin;$env:PATH"
mingw32-make
.\student_manager.exe
```

### Linux / macOS

```bash
make
./student_manager
```

## Grade Scale

| Marks Range | Grade |
|-------------|-------|
| 90 – 100    | A+    |
| 80 – 89.99  | A     |
| 70 – 79.99  | B     |
| 60 – 69.99  | C     |
| 50 – 59.99  | D     |
| 0 – 49.99   | F     |

## Data Files

- `students.txt` — Human-readable, pipe-delimited database created automatically in the working directory. Records load on startup and save on exit (as well as after every add/update/delete/sort). Special characters (`\`, `|`, newlines) are backslash-escaped automatically.
  ```text
  # roll_no|name|age|department|semester|marks|email|phone
  101|Aarav Sharma|20|CSE|4|92.50|aarav@uni.edu|9876543210
  ```
- `students.csv` — Generated on demand via menu option **8. Export to CSV**.
