CREATE DATABASE university;
USE university;
CREATE TABLE students (
  id INTEGER PRIMARY KEY,
  name TEXT NOT NULL,
  branch TEXT DEFAULT 'Undeclared',
  cgpa DOUBLE
);
INSERT INTO students VALUES (1, 'Utkarsh', 'IT', 9.2);
INSERT INTO students (id, name, cgpa) VALUES (2, 'Aarav', 8.7);
SELECT * FROM students;
SELECT name, cgpa FROM students WHERE cgpa >= 9;
