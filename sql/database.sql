-- =============================================================
-- PERSONAL EXPENSE SYSTEM - Script SQL completo
-- Database relazionale SQLite
-- =============================================================

PRAGMA foreign_keys = ON;

-- Tabella delle categorie.
CREATE TABLE IF NOT EXISTS categories (
    id   INTEGER PRIMARY KEY AUTOINCREMENT,
    name TEXT NOT NULL COLLATE NOCASE UNIQUE,
    CHECK (length(trim(name)) > 0)
);

-- Tabella delle spese: ogni spesa appartiene a una categoria.
CREATE TABLE IF NOT EXISTS expenses (
    id           INTEGER PRIMARY KEY AUTOINCREMENT,
    expense_date TEXT NOT NULL,
    amount       REAL NOT NULL CHECK (amount > 0),
    category_id  INTEGER NOT NULL,
    description  TEXT,
    CHECK (
        length(expense_date) = 10
        AND expense_date GLOB '[0-9][0-9][0-9][0-9]-[0-9][0-9]-[0-9][0-9]'
    ),
    FOREIGN KEY (category_id)
        REFERENCES categories(id)
        ON UPDATE CASCADE ON DELETE RESTRICT
);

-- Tabella dei budget: una sola soglia per mese e categoria.
CREATE TABLE IF NOT EXISTS budgets (
    id          INTEGER PRIMARY KEY AUTOINCREMENT,
    month       TEXT NOT NULL,
    category_id INTEGER NOT NULL,
    amount      REAL NOT NULL CHECK (amount > 0),
    CHECK (
        length(month) = 7
        AND month GLOB '[0-9][0-9][0-9][0-9]-[0-9][0-9]'
    ),
    UNIQUE (month, category_id),
    FOREIGN KEY (category_id)
        REFERENCES categories(id)
        ON UPDATE CASCADE ON DELETE RESTRICT
);

-- Indice per rendere piu' efficienti le ricerche cronologiche.
CREATE INDEX IF NOT EXISTS idx_expenses_date
    ON expenses(expense_date);

-- =============================================================
-- DATI DI ESEMPIO
-- INSERT OR IGNORE rende lo script ri-eseguibile senza duplicare
-- le righe con gli stessi identificativi.
-- =============================================================

INSERT OR IGNORE INTO categories(id, name) VALUES
    (1, 'Alimentari'),
    (2, 'Trasporti'),
    (3, 'Casa');

INSERT OR IGNORE INTO expenses(id, expense_date, amount, category_id, description)
SELECT 1, '2025-01-15', 25.00, id, 'Pranzo'
FROM categories WHERE name = 'Alimentari';

INSERT OR IGNORE INTO expenses(id, expense_date, amount, category_id, description)
SELECT 2, '2025-01-18', 295.50, id, 'Spesa supermercato'
FROM categories WHERE name = 'Alimentari';

INSERT OR IGNORE INTO expenses(id, expense_date, amount, category_id, description)
SELECT 3, '2025-01-20', 120.00, id, 'Abbonamento trasporti'
FROM categories WHERE name = 'Trasporti';

INSERT OR IGNORE INTO expenses(id, expense_date, amount, category_id, description)
SELECT 4, '2025-01-22', 80.00, id, 'Bolletta'
FROM categories WHERE name = 'Casa';

INSERT OR IGNORE INTO budgets(id, month, category_id, amount)
SELECT 1, '2025-01', id, 300.00
FROM categories WHERE name = 'Alimentari';

INSERT OR IGNORE INTO budgets(id, month, category_id, amount)
SELECT 2, '2025-01', id, 150.00
FROM categories WHERE name = 'Trasporti';

INSERT OR IGNORE INTO budgets(id, month, category_id, amount)
SELECT 3, '2025-01', id, 100.00
FROM categories WHERE name = 'Casa';

-- Fine script.
