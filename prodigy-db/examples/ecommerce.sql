CREATE DATABASE shop;
USE shop;
CREATE TABLE products (id INTEGER PRIMARY KEY, title TEXT NOT NULL, price DOUBLE, category TEXT);
INSERT INTO products VALUES (1, 'Keyboard', 1499, 'Accessories');
INSERT INTO products VALUES (2, 'Monitor', 8999, 'Displays');
SELECT * FROM products;
