/*
 * Personal Expense System
 * Progetto finale di Programmazione - C++98 + SQLite
 * Compatibile con la sintassi C++ di Dev-C++ 4.9.9.2.
 */

#include <iostream>
#include <iomanip>
#include <sstream>
#include <string>
#include <cctype>
#include "sqlite3.h"

using namespace std;

/* Rimuove gli spazi iniziali e finali da una stringa. */
void trim(string &value)
{
    string::size_type first = 0;
    string::size_type last = value.size();

    while (first < last && isspace((unsigned char)value[first]))
        ++first;
    while (last > first && isspace((unsigned char)value[last - 1]))
        --last;

    value = value.substr(first, last - first);
}

/* Esegue istruzioni SQL che non richiedono parametri. */
bool executeSQL(sqlite3 *db, const char *sql)
{
    char *errorMessage = 0;
    int result = sqlite3_exec(db, sql, 0, 0, &errorMessage);

    if (result != SQLITE_OK)
    {
        cout << "Errore database: ";
        if (errorMessage != 0)
            cout << errorMessage << endl;
        else
            cout << sqlite3_errmsg(db) << endl;
        if (errorMessage != 0)
            sqlite3_free(errorMessage);
        return false;
    }

    return true;
}

/* Crea le tabelle se non esistono e attiva le chiavi esterne. */
bool initializeDatabase(sqlite3 *db)
{
    const char *schema =
        "PRAGMA foreign_keys = ON;"
        "CREATE TABLE IF NOT EXISTS categories ("
        " id INTEGER PRIMARY KEY AUTOINCREMENT,"
        " name TEXT NOT NULL COLLATE NOCASE UNIQUE,"
        " CHECK(length(trim(name)) > 0)"
        ");"
        "CREATE TABLE IF NOT EXISTS expenses ("
        " id INTEGER PRIMARY KEY AUTOINCREMENT,"
        " expense_date TEXT NOT NULL,"
        " amount REAL NOT NULL CHECK(amount > 0),"
        " category_id INTEGER NOT NULL,"
        " description TEXT,"
        " CHECK(length(expense_date) = 10 AND "
        " expense_date GLOB '[0-9][0-9][0-9][0-9]-[0-9][0-9]-[0-9][0-9]'),"
        " FOREIGN KEY(category_id) REFERENCES categories(id) "
        " ON UPDATE CASCADE ON DELETE RESTRICT"
        ");"
        "CREATE TABLE IF NOT EXISTS budgets ("
        " id INTEGER PRIMARY KEY AUTOINCREMENT,"
        " month TEXT NOT NULL,"
        " category_id INTEGER NOT NULL,"
        " amount REAL NOT NULL CHECK(amount > 0),"
        " CHECK(length(month) = 7 AND "
        " month GLOB '[0-9][0-9][0-9][0-9]-[0-9][0-9]'),"
        " UNIQUE(month, category_id),"
        " FOREIGN KEY(category_id) REFERENCES categories(id) "
        " ON UPDATE CASCADE ON DELETE RESTRICT"
        ");"
        "CREATE INDEX IF NOT EXISTS idx_expenses_date "
        " ON expenses(expense_date);";

    return executeSQL(db, schema);
}

/* Legge una riga da tastiera. */
bool readLine(const string &prompt, string &value)
{
    cout << prompt;
    if (!getline(cin, value))
        return false;
    return true;
}

/* Converte una stringa in numero intero senza accettare caratteri extra. */
bool parseInteger(const string &text, int &value)
{
    istringstream input(text);
    char extra;

    if (!(input >> value))
        return false;
    if (input >> extra)
        return false;
    return true;
}

/* Accetta importi con punto o virgola decimale. */
bool parsePositiveAmount(string text, double &amount)
{
    string::size_type i;
    for (i = 0; i < text.size(); ++i)
    {
        if (text[i] == ',')
            text[i] = '.';
    }

    istringstream input(text);
    double value;
    char extra;

    if (!(input >> value))
        return false;
    if (input >> extra)
        return false;
    if (value <= 0.0 || value != value || value > 1000000000.0)
        return false;

    amount = value;
    return true;
}

bool isLeapYear(int year)
{
    return ((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0));
}

/* Verifica il formato e la validita' del calendario per YYYY-MM-DD. */
bool validDate(const string &date)
{
    int year, month, day;
    int daysInMonth[12] = {31, 28, 31, 30, 31, 30,
                           31, 31, 30, 31, 30, 31};
    int i;

    if (date.size() != 10 || date[4] != '-' || date[7] != '-')
        return false;

    for (i = 0; i < 10; ++i)
    {
        if (i != 4 && i != 7 && !isdigit((unsigned char)date[i]))
            return false;
    }

    year = (date[0] - '0') * 1000 + (date[1] - '0') * 100 +
           (date[2] - '0') * 10 + (date[3] - '0');
    month = (date[5] - '0') * 10 + (date[6] - '0');
    day = (date[8] - '0') * 10 + (date[9] - '0');

    if (year < 1900 || month < 1 || month > 12)
        return false;
    if (isLeapYear(year))
        daysInMonth[1] = 29;
    if (day < 1 || day > daysInMonth[month - 1])
        return false;

    return true;
}

/* Verifica il formato YYYY-MM. */
bool validMonth(const string &month)
{
    int i;
    if (month.size() != 7 || month[4] != '-')
        return false;
    for (i = 0; i < 7; ++i)
    {
        if (i != 4 && !isdigit((unsigned char)month[i]))
            return false;
    }
    int year = (month[0] - '0') * 1000 + (month[1] - '0') * 100 +
               (month[2] - '0') * 10 + (month[3] - '0');
    int number = (month[5] - '0') * 10 + (month[6] - '0');
    return (year >= 1900 && number >= 1 && number <= 12);
}

/* Restituisce 1 se trovata, 0 se assente, -1 in caso di errore SQL. */
int findCategoryId(sqlite3 *db, const string &name, int &categoryId)
{
    sqlite3_stmt *statement = 0;
    const char *sql = "SELECT id FROM categories WHERE name = ? COLLATE NOCASE;";
    int result = sqlite3_prepare_v2(db, sql, -1, &statement, 0);

    if (result != SQLITE_OK)
    {
        cout << "Errore SQL: " << sqlite3_errmsg(db) << endl;
        return -1;
    }

    sqlite3_bind_text(statement, 1, name.c_str(), -1, SQLITE_TRANSIENT);
    result = sqlite3_step(statement);

    if (result == SQLITE_ROW)
    {
        categoryId = sqlite3_column_int(statement, 0);
        sqlite3_finalize(statement);
        return 1;
    }

    sqlite3_finalize(statement);
    if (result == SQLITE_DONE)
        return 0;

    cout << "Errore SQL: " << sqlite3_errmsg(db) << endl;
    return -1;
}

void waitEnter()
{
    string ignored;
    cout << endl << "Premi INVIO per continuare...";
    getline(cin, ignored);
}

void showCategories(sqlite3 *db)
{
    sqlite3_stmt *statement = 0;
    const char *sql = "SELECT id, name FROM categories ORDER BY name;";
    int result = sqlite3_prepare_v2(db, sql, -1, &statement, 0);
    bool any = false;

    if (result != SQLITE_OK)
    {
        cout << "Errore SQL: " << sqlite3_errmsg(db) << endl;
        return;
    }

    cout << endl << "CATEGORIE DISPONIBILI" << endl;
    cout << "---------------------" << endl;

    while ((result = sqlite3_step(statement)) == SQLITE_ROW)
    {
        any = true;
        cout << sqlite3_column_int(statement, 0) << ". "
             << reinterpret_cast<const char *>(sqlite3_column_text(statement, 1))
             << endl;
    }

    if (!any)
        cout << "Nessuna categoria disponibile." << endl;

    if (result != SQLITE_DONE)
        cout << "Errore SQL: " << sqlite3_errmsg(db) << endl;

    sqlite3_finalize(statement);
}

/* MODULO 1 - Gestione delle categorie. */
void manageCategories(sqlite3 *db)
{
    string name;
    int categoryId;
    int found;
    sqlite3_stmt *statement = 0;

    cout << endl << "--- GESTIONE CATEGORIE ---" << endl;
    showCategories(db);

    if (!readLine("Nome della nuova categoria: ", name))
        return;
    trim(name);

    if (name.empty())
    {
        cout << "Errore: il nome della categoria non puo' essere vuoto." << endl;
        return;
    }

    found = findCategoryId(db, name, categoryId);
    if (found == 1)
    {
        cout << "La categoria esiste gia'." << endl;
        return;
    }
    if (found == -1)
        return;

    if (sqlite3_prepare_v2(db,
            "INSERT INTO categories(name) VALUES(?);",
            -1, &statement, 0) != SQLITE_OK)
    {
        cout << "Errore SQL: " << sqlite3_errmsg(db) << endl;
        return;
    }

    sqlite3_bind_text(statement, 1, name.c_str(), -1, SQLITE_TRANSIENT);
    if (sqlite3_step(statement) == SQLITE_DONE)
        cout << "Categoria inserita correttamente." << endl;
    else
        cout << "Errore durante l'inserimento: " << sqlite3_errmsg(db) << endl;

    sqlite3_finalize(statement);
}

/* MODULO 2 - Inserimento di una spesa. */
void insertExpense(sqlite3 *db)
{
    string date, amountText, categoryName, description;
    double amount;
    int categoryId;
    int found;
    sqlite3_stmt *statement = 0;

    cout << endl << "--- INSERIMENTO SPESA ---" << endl;

    if (!readLine("Data (YYYY-MM-DD): ", date))
        return;
    trim(date);
    if (!validDate(date))
    {
        cout << "Errore: data non valida. Usare il formato YYYY-MM-DD." << endl;
        return;
    }

    if (!readLine("Importo: ", amountText))
        return;
    trim(amountText);
    if (!parsePositiveAmount(amountText, amount))
    {
        cout << "Errore: l'importo deve essere maggiore di zero." << endl;
        return;
    }

    if (!readLine("Nome della categoria: ", categoryName))
        return;
    trim(categoryName);
    if (categoryName.empty())
    {
        cout << "Errore: la categoria non esiste." << endl;
        return;
    }

    found = findCategoryId(db, categoryName, categoryId);
    if (found == 0)
    {
        cout << "Errore: la categoria non esiste." << endl;
        return;
    }
    if (found == -1)
        return;

    if (!readLine("Descrizione (facoltativa): ", description))
        return;
    trim(description);

    if (sqlite3_prepare_v2(db,
            "INSERT INTO expenses(expense_date, amount, category_id, description) "
            "VALUES(?, ?, ?, ?);",
            -1, &statement, 0) != SQLITE_OK)
    {
        cout << "Errore SQL: " << sqlite3_errmsg(db) << endl;
        return;
    }

    sqlite3_bind_text(statement, 1, date.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_double(statement, 2, amount);
    sqlite3_bind_int(statement, 3, categoryId);
    if (description.empty())
        sqlite3_bind_null(statement, 4);
    else
        sqlite3_bind_text(statement, 4, description.c_str(), -1, SQLITE_TRANSIENT);

    if (sqlite3_step(statement) == SQLITE_DONE)
        cout << "Spesa inserita correttamente." << endl;
    else
        cout << "Errore durante l'inserimento: " << sqlite3_errmsg(db) << endl;

    sqlite3_finalize(statement);
}

/* MODULO 3 - Definizione o aggiornamento del budget mensile. */
void setMonthlyBudget(sqlite3 *db)
{
    string month, categoryName, amountText;
    double amount;
    int categoryId;
    int found;
    int result;
    int budgetId = 0;
    sqlite3_stmt *statement = 0;

    cout << endl << "--- BUDGET MENSILE ---" << endl;

    if (!readLine("Mese (YYYY-MM): ", month))
        return;
    trim(month);
    if (!validMonth(month))
    {
        cout << "Errore: mese non valido. Usare il formato YYYY-MM." << endl;
        return;
    }

    if (!readLine("Nome della categoria: ", categoryName))
        return;
    trim(categoryName);

    found = findCategoryId(db, categoryName, categoryId);
    if (found == 0)
    {
        cout << "Errore: la categoria non esiste." << endl;
        return;
    }
    if (found == -1)
        return;

    if (!readLine("Importo del budget: ", amountText))
        return;
    trim(amountText);
    if (!parsePositiveAmount(amountText, amount))
    {
        cout << "Errore: il budget deve essere maggiore di zero." << endl;
        return;
    }

    result = sqlite3_prepare_v2(db,
        "SELECT id FROM budgets WHERE month = ? AND category_id = ?;",
        -1, &statement, 0);
    if (result != SQLITE_OK)
    {
        cout << "Errore SQL: " << sqlite3_errmsg(db) << endl;
        return;
    }

    sqlite3_bind_text(statement, 1, month.c_str(), -1, SQLITE_TRANSIENT);
    sqlite3_bind_int(statement, 2, categoryId);
    result = sqlite3_step(statement);

    if (result == SQLITE_ROW)
        budgetId = sqlite3_column_int(statement, 0);
    else if (result != SQLITE_DONE)
    {
        cout << "Errore SQL: " << sqlite3_errmsg(db) << endl;
        sqlite3_finalize(statement);
        return;
    }
    sqlite3_finalize(statement);
    statement = 0;

    if (budgetId != 0)
    {
        result = sqlite3_prepare_v2(db,
            "UPDATE budgets SET amount = ? WHERE id = ?;",
            -1, &statement, 0);
        if (result == SQLITE_OK)
        {
            sqlite3_bind_double(statement, 1, amount);
            sqlite3_bind_int(statement, 2, budgetId);
        }
    }
    else
    {
        result = sqlite3_prepare_v2(db,
            "INSERT INTO budgets(month, category_id, amount) VALUES(?, ?, ?);",
            -1, &statement, 0);
        if (result == SQLITE_OK)
        {
            sqlite3_bind_text(statement, 1, month.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_int(statement, 2, categoryId);
            sqlite3_bind_double(statement, 3, amount);
        }
    }

    if (result != SQLITE_OK)
    {
        cout << "Errore SQL: " << sqlite3_errmsg(db) << endl;
        return;
    }

    if (sqlite3_step(statement) == SQLITE_DONE)
        cout << "Budget mensile salvato correttamente." << endl;
    else
        cout << "Errore durante il salvataggio: " << sqlite3_errmsg(db) << endl;

    sqlite3_finalize(statement);
}

/* REPORT 1 - Totale delle spese per categoria. */
void reportByCategory(sqlite3 *db)
{
    sqlite3_stmt *statement = 0;
    const char *sql =
        "SELECT c.name, COALESCE(SUM(e.amount), 0) "
        "FROM categories c "
        "LEFT JOIN expenses e ON e.category_id = c.id "
        "GROUP BY c.id, c.name "
        "ORDER BY c.name;";
    int result = sqlite3_prepare_v2(db, sql, -1, &statement, 0);
    bool any = false;

    cout << endl << "TOTALE SPESE PER CATEGORIA" << endl;
    cout << left << setw(24) << "Categoria" << right << setw(16) << "Totale speso" << endl;
    cout << "----------------------------------------" << endl;

    if (result != SQLITE_OK)
    {
        cout << "Errore SQL: " << sqlite3_errmsg(db) << endl;
        return;
    }

    while ((result = sqlite3_step(statement)) == SQLITE_ROW)
    {
        any = true;
        cout << left << setw(24)
             << reinterpret_cast<const char *>(sqlite3_column_text(statement, 0))
             << right << setw(16) << fixed << setprecision(2)
             << sqlite3_column_double(statement, 1) << endl;
    }

    if (!any)
        cout << "Non sono presenti categorie." << endl;
    if (result != SQLITE_DONE)
        cout << "Errore SQL: " << sqlite3_errmsg(db) << endl;

    sqlite3_finalize(statement);
}

/* REPORT 2 - Confronto tra spese mensili e budget. */
void reportBudget(sqlite3 *db)
{
    sqlite3_stmt *statement = 0;
    const char *sql =
        "SELECT b.month, c.name, b.amount, COALESCE(SUM(e.amount), 0) "
        "FROM budgets b "
        "INNER JOIN categories c ON c.id = b.category_id "
        "LEFT JOIN expenses e ON e.category_id = b.category_id "
        " AND substr(e.expense_date, 1, 7) = b.month "
        "GROUP BY b.id, b.month, c.name, b.amount "
        "ORDER BY b.month, c.name;";
    int result = sqlite3_prepare_v2(db, sql, -1, &statement, 0);
    bool any = false;

    cout << endl << "SPESE MENSILI VS BUDGET" << endl;
    cout << "-----------------------------------------------" << endl;

    if (result != SQLITE_OK)
    {
        cout << "Errore SQL: " << sqlite3_errmsg(db) << endl;
        return;
    }

    while ((result = sqlite3_step(statement)) == SQLITE_ROW)
    {
        double budget = sqlite3_column_double(statement, 2);
        double spent = sqlite3_column_double(statement, 3);
        any = true;

        cout << "Mese: " << reinterpret_cast<const char *>(sqlite3_column_text(statement, 0)) << endl;
        cout << "Categoria: " << reinterpret_cast<const char *>(sqlite3_column_text(statement, 1)) << endl;
        cout << "Budget: " << fixed << setprecision(2) << budget << endl;
        cout << "Speso: " << fixed << setprecision(2) << spent << endl;
        if (spent > budget)
            cout << "Stato: SUPERAMENTO BUDGET" << endl;
        else
            cout << "Stato: ENTRO IL BUDGET" << endl;
        cout << "-----------------------------------------------" << endl;
    }

    if (!any)
        cout << "Nessun budget definito." << endl;
    if (result != SQLITE_DONE)
        cout << "Errore SQL: " << sqlite3_errmsg(db) << endl;

    sqlite3_finalize(statement);
}

/* REPORT 3 - Elenco completo delle spese ordinato per data. */
void reportAllExpenses(sqlite3 *db)
{
    sqlite3_stmt *statement = 0;
    const char *sql =
        "SELECT e.expense_date, c.name, e.amount, "
        "COALESCE(e.description, '') "
        "FROM expenses e "
        "INNER JOIN categories c ON c.id = e.category_id "
        "ORDER BY e.expense_date, e.id;";
    int result = sqlite3_prepare_v2(db, sql, -1, &statement, 0);
    bool any = false;

    cout << endl << "ELENCO COMPLETO DELLE SPESE" << endl;
    cout << left << setw(13) << "Data"
         << setw(20) << "Categoria"
         << right << setw(12) << "Importo"
         << "  Descrizione" << endl;
    cout << "--------------------------------------------------------------------------" << endl;

    if (result != SQLITE_OK)
    {
        cout << "Errore SQL: " << sqlite3_errmsg(db) << endl;
        return;
    }

    while ((result = sqlite3_step(statement)) == SQLITE_ROW)
    {
        const char *date = reinterpret_cast<const char *>(sqlite3_column_text(statement, 0));
        const char *category = reinterpret_cast<const char *>(sqlite3_column_text(statement, 1));
        const char *description = reinterpret_cast<const char *>(sqlite3_column_text(statement, 3));
        any = true;

        cout << left << setw(13) << date
             << setw(20) << category
             << right << setw(12) << fixed << setprecision(2)
             << sqlite3_column_double(statement, 2)
             << "  " << (description != 0 ? description : "") << endl;
    }

    if (!any)
        cout << "Non sono presenti spese registrate." << endl;
    if (result != SQLITE_DONE)
        cout << "Errore SQL: " << sqlite3_errmsg(db) << endl;

    sqlite3_finalize(statement);
}

/* MODULO 4 - Sottomenu dei report, gestito con switch. */
void showReports(sqlite3 *db)
{
    int choice;
    string line;

    while (true)
    {
        cout << endl;
        cout << "-------------------------" << endl;
        cout << "       MENU REPORT       " << endl;
        cout << "-------------------------" << endl;
        cout << "1. Totale spese per categoria" << endl;
        cout << "2. Spese mensili vs budget" << endl;
        cout << "3. Elenco completo delle spese" << endl;
        cout << "4. Ritorna al menu principale" << endl;
        cout << "-------------------------" << endl;

        if (!getline(cin, line))
            return;
        if (!parseInteger(line, choice))
            choice = 0;

        switch (choice)
        {
            case 1:
                reportByCategory(db);
                waitEnter();
                break;
            case 2:
                reportBudget(db);
                waitEnter();
                break;
            case 3:
                reportAllExpenses(db);
                waitEnter();
                break;
            case 4:
                return;
            default:
                cout << "Scelta non valida. Riprovare." << endl;
                waitEnter();
                break;
        }
    }
}

int main()
{
    sqlite3 *database = 0;
    int result;
    int choice;
    string line;

    cout << "==========================================" << endl;
    cout << " SISTEMA DI GESTIONE DELLE SPESE PERSONALI" << endl;
    cout << "==========================================" << endl;
    cout << "Benvenuto nel sistema di gestione del budget!" << endl;

    result = sqlite3_open("spese.db", &database);
    if (result != SQLITE_OK)
    {
        cout << "Impossibile aprire il database: "
             << (database != 0 ? sqlite3_errmsg(database) : "errore sconosciuto")
             << endl;
        if (database != 0)
            sqlite3_close(database);
        return 1;
    }

    sqlite3_busy_timeout(database, 5000);
    if (!initializeDatabase(database))
    {
        sqlite3_close(database);
        return 1;
    }

    cout << "Database collegato correttamente (spese.db)." << endl;

    do
    {
        cout << endl;
        cout << "-------------------------" << endl;
        cout << "  SISTEMA SPESE PERSONALI" << endl;
        cout << "-------------------------" << endl;
        cout << "1. Gestione Categorie" << endl;
        cout << "2. Inserisci Spesa" << endl;
        cout << "3. Definisci Budget Mensile" << endl;
        cout << "4. Visualizza Report" << endl;
        cout << "5. Esci" << endl;
        cout << "-------------------------" << endl;
        cout << "Inserisci la tua scelta: ";

        if (!getline(cin, line))
            choice = 5;
        else if (!parseInteger(line, choice))
            choice = 0;

        switch (choice)
        {
            case 1:
                manageCategories(database);
                waitEnter();
                break;
            case 2:
                insertExpense(database);
                waitEnter();
                break;
            case 3:
                setMonthlyBudget(database);
                waitEnter();
                break;
            case 4:
                showReports(database);
                break;
            case 5:
                cout << "Chiusura del programma. Arrivederci!" << endl;
                break;
            default:
                cout << "Scelta non valida. Riprovare." << endl;
                waitEnter();
                break;
        }
    }
    while (choice != 5);

    sqlite3_close(database);
    return 0;
}
