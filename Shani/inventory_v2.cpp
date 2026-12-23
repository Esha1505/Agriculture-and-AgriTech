// ==================================================
//      AGRI INVENTORY & BUSINESS MANAGEMENT
//      Enhanced version of inventory.cpp
// ==================================================
//
// The original inventory.cpp is left completely untouched.
// This file keeps every existing feature and adds:
//   * Product selling price & profit margin management
//   * Automatic profit / loss calculation on every dispatch
//   * Daily / weekly / monthly / yearly / 5-year / lifetime reports
//   * Persistent sales, transaction and business report files
//
// Data files used (stored in the data folder):
//   Data/lots.txt             - stock lots (same format as before)
//   Data/deliveries.txt      - original dispatch log (same format as before)
//   Data/produce.txt         - grade, product name, purchase price, selling price
//   Data/sales.txt           - one line per sale with full financial details
//   Data/transactions.txt    - audit log of sales and price changes
//   Data/business_report.txt - running business snapshot after every sale
//
// Build:
//   g++ -std=c++17 inventory_v2.cpp -o inventory_v2.exe
//
// ==================================================

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <map>
#include <sstream>
#include <string>
#include <system_error>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

using namespace std;

// ==================================================
//                  CONSTANTS
// ==================================================

// The team shares one top-level "Data" folder. These paths are resolved
// automatically at startup whether the program is run from the repo root,
// from the Shani folder, or from a subfolder inside it.
string DATA_DIR = "../Data";
string LOTS_FILE = "../Data/lots.txt";
string DELIVERY_FILE = "../Data/deliveries.txt";
string PRODUCTS_FILE = "../Data/produce.txt";
string SALES_FILE = "../Data/sales.txt";
string TRANSACTIONS_FILE = "../Data/transactions.txt";
string REPORTS_FILE = "../Data/business_report.txt";

// Inventory-only price/name settings, kept beside the shared files so the
// shared produce.txt format (id|name|grade) stays compatible with the team.
string PRICES_FILE = "../Data/inventory_prices.txt";

void configureDataPaths()
{
    const vector<string> candidates = {
        "../Data", "../../Data", "Data",
        "../data", "../../data", "data"
    };

    for (const string& candidate : candidates)
    {
        error_code error;
        const bool isFolder = filesystem::is_directory(candidate, error);

        if (isFolder &&
            (filesystem::exists(candidate + "/lots.txt", error) ||
             filesystem::exists(candidate + "/lot.txt", error) ||
             filesystem::exists(candidate + "/produce.txt", error)))
        {
            DATA_DIR = candidate;
            break;
        }
    }

    LOTS_FILE = DATA_DIR + "/lots.txt";
    DELIVERY_FILE = DATA_DIR + "/deliveries.txt";
    PRODUCTS_FILE = DATA_DIR + "/produce.txt";
    SALES_FILE = DATA_DIR + "/sales.txt";
    TRANSACTIONS_FILE = DATA_DIR + "/transactions.txt";
    REPORTS_FILE = DATA_DIR + "/business_report.txt";
    PRICES_FILE = DATA_DIR + "/inventory_prices.txt";
}

// ==================================================
//                     COLOURS
// ==================================================

// ANSI escape codes. Modern Windows consoles (and Windows Terminal)
// support these once virtual terminal processing is switched on.
namespace Color
{
    const char* const RESET = "\033[0m";
    const char* const BOLD = "\033[1m";
    const char* const DIM = "\033[2m";
    const char* const RED = "\033[91m";
    const char* const GREEN = "\033[92m";
    const char* const YELLOW = "\033[93m";
    const char* const BLUE = "\033[94m";
    const char* const MAGENTA = "\033[95m";
    const char* const CYAN = "\033[96m";
    const char* const WHITE = "\033[97m";
    const char* const GREY = "\033[90m";

    // Turned off automatically when colours are not safe to use.
    bool enabled = true;

    void enable()
    {
        // Respect the NO_COLOR convention (https://no-color.org).
        if (getenv("NO_COLOR") != nullptr)
        {
            enabled = false;
            return;
        }

#ifdef _WIN32
        HANDLE output = GetStdHandle(STD_OUTPUT_HANDLE);
        DWORD mode = 0;

        if (output == INVALID_HANDLE_VALUE ||
            !GetConsoleMode(output, &mode) ||
            !SetConsoleMode(output, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING))
        {
            enabled = false;
        }
#endif
    }

    // Wrap text in colour codes, restoring the default style afterwards.
    string paint(const string& text, const char* colour, const char* style = "")
    {
        if (!enabled || colour == nullptr || *colour == '\0')
        {
            return text;
        }

        return string(colour) + style + text + RESET;
    }
}

// ==================================================
//                  DATA MODEL
// ==================================================

// Structure to store stock information
struct Stock
{
    int lotID;
    string grade;
    int quantity;
    int dispatchPriority;
};

// A product is identified by its grade. Every lot of that grade shares
// the same purchase price, selling price and display name.
struct Product
{
    string grade;
    string name;
    double purchasePrice = 0.0;
    double sellingPrice = 0.0;
};

// One completed sale (recorded when stock is dispatched)
struct Sale
{
    string invoice;
    string dateTime;
    time_t timestamp = 0;
    int lotID = 0;
    string grade;
    string product;
    int quantity = 0;
    double purchasePrice = 0.0;
    double sellingPrice = 0.0;
    double revenue = 0.0;
    double cost = 0.0;
    double profit = 0.0;   // revenue - cost (negative means loss)
};

// ==================================================
//                  SMALL UTILITIES
// ==================================================

string trim(const string& text)
{
    size_t start = 0;
    size_t end = text.size();

    while (start < end && isspace(static_cast<unsigned char>(text[start])))
    {
        ++start;
    }

    while (end > start && isspace(static_cast<unsigned char>(text[end - 1])))
    {
        --end;
    }

    return text.substr(start, end - start);
}

// Convert grade to uppercase
string normalizeGrade(string grade)
{
    for (char& ch : grade)
    {
        ch = toupper(static_cast<unsigned char>(ch));
    }

    return trim(grade);
}

// Keep text safe for pipe separated data files and table cells
string sanitizeText(string text)
{
    for (char& ch : text)
    {
        if (ch == '|' || ch == '\n' || ch == '\r')
        {
            ch = ' ';
        }
    }

    return trim(text);
}

bool parseDoubleValue(const string& text, double& value)
{
    const string cleaned = trim(text);

    if (cleaned.empty())
    {
        return false;
    }

    istringstream input(cleaned);
    double parsed = 0.0;
    input >> parsed;

    if (input.fail())
    {
        return false;
    }

    string extra;

    if (input >> extra)
    {
        return false;
    }

    value = parsed;
    return true;
}

bool parseIntValue(const string& text, int& value)
{
    const string cleaned = trim(text);

    if (cleaned.empty())
    {
        return false;
    }

    istringstream input(cleaned);
    int parsed = 0;
    input >> parsed;

    if (input.fail())
    {
        return false;
    }

    string extra;

    if (input >> extra)
    {
        return false;
    }

    value = parsed;
    return true;
}

// Round money to two decimal places
double round2(double value)
{
    return round(value * 100.0) / 100.0;
}

// Group a number the Indian way: 1,23,45,678
string groupIndian(long long value)
{
    const string digits = to_string(value);

    if (digits.size() <= 3)
    {
        return digits;
    }

    const string lastThree = digits.substr(digits.size() - 3);
    string rest = digits.substr(0, digits.size() - 3);
    string grouped;

    while (rest.size() > 2)
    {
        grouped = "," + rest.substr(rest.size() - 2) + grouped;
        rest = rest.substr(0, rest.size() - 2);
    }

    return rest + grouped + "," + lastThree;
}

// Format an amount as Indian Rupees, for example ₹1,23,456.78
string formatMoney(double amount)
{
    const double rounded = round2(amount);
    const bool negative = rounded < 0.0;
    const double absolute = fabs(rounded);

    long long rupees = static_cast<long long>(floor(absolute));
    int paise = static_cast<int>(llround((absolute - static_cast<double>(rupees)) * 100.0));

    if (paise >= 100)
    {
        ++rupees;
        paise = 0;
    }

    string text = "₹" + groupIndian(rupees) + ".";
    text += (paise < 10 ? "0" : "");
    text += to_string(paise);

    return negative ? "-" + text : text;
}

// Percentage with two decimals
string formatPercent(double value)
{
    ostringstream output;
    output << fixed << setprecision(2) << value << " %";
    return output.str();
}

// Margin as a percentage of cost, or N/A when the cost is unknown
string formatMargin(double net, double cost)
{
    if (cost <= 0.004)
    {
        return "N/A";
    }

    return formatPercent(net / cost * 100.0);
}

// ==================================================
//                  TEXT FORMATTING
// ==================================================

// Count the characters a console actually prints, ignoring ANSI colour codes.
// UTF-8 characters (such as ₹) count as one character, which keeps every
// table column perfectly aligned even when the text is coloured.
int visibleLength(const string& text)
{
    int count = 0;

    for (size_t i = 0; i < text.size(); )
    {
        // Skip an escape sequence such as "\033[1m".
        if (static_cast<unsigned char>(text[i]) == 0x1B &&
            i + 1 < text.size() && text[i + 1] == '[')
        {
            size_t j = i + 2;

            while (j < text.size() &&
                   !(text[j] >= '@' && text[j] <= '~'))
            {
                ++j;
            }

            i = (j < text.size()) ? j + 1 : text.size();
            continue;
        }

        // Skip UTF-8 continuation bytes: one code point, one column.
        if ((static_cast<unsigned char>(text[i]) & 0xC0) == 0x80)
        {
            ++i;
            continue;
        }

        ++count;
        ++i;
    }

    return count;
}

// Pad text on the right so it fills the column
string padRight(const string& text, int width)
{
    const int length = visibleLength(text);

    if (length >= width)
    {
        return text;
    }

    return text + string(width - length, ' ');
}

// Pad text on the left so it fills the column
string padLeft(const string& text, int width)
{
    const int length = visibleLength(text);

    if (length >= width)
    {
        return text;
    }

    return string(width - length, ' ') + text;
}

// Build a string of "count" copies of one character
string repeat(char value, int count)
{
    return string(count > 0 ? count : 0, value);
}

// Centre text inside a given width
string centre(const string& text, int width)
{
    const int length = visibleLength(text);

    if (length >= width)
    {
        return text;
    }

    const int space = width - length;
    const int left = space / 2;

    return repeat(' ', left) + text + repeat(' ', space - left);
}

// Print a label and a highlighted value on one line
void printValue(const string& label, const string& value)
{
    cout << label << Color::paint(value, Color::GREEN, Color::BOLD) << "\n";
}

// ==================================================
//                  BOX TABLES
// ==================================================

// One cell of a box table
struct Cell
{
    string text;
    const char* colour = nullptr;   // nullptr = print the text uncoloured
    const char* style = "";
    bool rightAlign = false;
};

// A complete box table with an optional title and header row
struct Table
{
    string title;
    vector<string> headers;
    vector<vector<Cell>> rows;
    string emptyMessage;

    // Draw a horizontal line after every data row (a full grid).
    // Set to false for simple list style boxes such as the menu.
    bool rowLines = true;
};

// Draw one full border line.
// With junctions it becomes a real grid:  +--------+-------+--------+
// Without them it is one long rule:      +--------------------------+
string tableBorder(const vector<int>& widths, bool junctions)
{
    string line(1, '+');

    for (size_t c = 0; c < widths.size(); ++c)
    {
        line += repeat('-', widths[c] + 2);

        if (junctions)
        {
            line += '+';
        }
    }

    if (!junctions)
    {
        // The '+' positions are simply filled with dashes so the rule
        // still spans the exact same width as the grid lines.
        line += repeat('-', static_cast<int>(widths.size()) - 1);
        line += '+';
    }

    return Color::paint(line, Color::MAGENTA, Color::BOLD);
}

// Print one row of cells, each surrounded by vertical bars
void printTableRow(const vector<int>& widths, const vector<Cell>& cells)
{
    const string bar = Color::paint("|", Color::MAGENTA, Color::BOLD);

    string line = bar;

    for (size_t c = 0; c < widths.size(); ++c)
    {
        Cell cell;

        if (c < cells.size())
        {
            cell = cells[c];
        }

        const string text = cell.rightAlign
                                ? padLeft(cell.text, widths[c])
                                : padRight(cell.text, widths[c]);

        line += ' ';
        line += Color::paint(text, cell.colour, cell.style);
        line += ' ';
        line += bar;
    }

    cout << line << "\n";
}

// Draw a whole table: borders, title, header and every data row
void drawTable(const Table& table)
{
    int columns = static_cast<int>(table.headers.size());

    for (const vector<Cell>& row : table.rows)
    {
        columns = max(columns, static_cast<int>(row.size()));
    }

    if (columns == 0)
    {
        return;
    }

    vector<int> widths(static_cast<size_t>(columns), 0);

    for (size_t c = 0; c < table.headers.size(); ++c)
    {
        widths[c] = visibleLength(table.headers[c]);
    }

    for (const vector<Cell>& row : table.rows)
    {
        for (size_t c = 0; c < row.size() && c < widths.size(); ++c)
        {
            widths[c] = max(widths[c], visibleLength(row[c].text));
        }
    }

    // Total printed width of the table, borders included
    auto totalWidth = [&]()
    {
        int width = 1 + columns;

        for (int value : widths)
        {
            width += value + 2;
        }

        return width;
    };

    // Widen the last column when the title does not fit yet
    if (!table.title.empty())
    {
        const int needed = visibleLength(table.title) + 4;

        if (needed > totalWidth())
        {
            widths[columns - 1] += needed - totalWidth();
        }
    }

    const string bar = Color::paint("|", Color::MAGENTA, Color::BOLD);
    const int innerWidth = totalWidth() - 2;

    cout << "\n";
    cout << tableBorder(widths, false) << "\n";

    // Title row: centred and highlighted. The lines around it stay
    // continuous because the title spans every column.
    if (!table.title.empty())
    {
        cout << bar
             << Color::paint(centre(table.title, innerWidth), Color::WHITE, Color::BOLD)
             << bar << "\n";
        cout << tableBorder(widths, false) << "\n";
    }

    // Header row
    if (!table.headers.empty())
    {
        vector<Cell> headerCells;

        for (const string& header : table.headers)
        {
            headerCells.push_back(Cell{ header, Color::WHITE, Color::BOLD });
        }

        printTableRow(widths, headerCells);
        cout << tableBorder(widths, true) << "\n";
    }

    // Data rows (or a single centred message when there is nothing to show)
    if (table.rows.empty() && !table.emptyMessage.empty())
    {
        cout << bar
             << Color::paint(centre(table.emptyMessage, innerWidth), Color::YELLOW)
             << bar << "\n";
        cout << tableBorder(widths, table.rowLines) << "\n";
        return;
    }

    // Every row is followed by a full grid line, so the table has both
    // vertical column separators and horizontal row separators.
    for (const vector<Cell>& row : table.rows)
    {
        printTableRow(widths, row);

        if (table.rowLines)
        {
            cout << tableBorder(widths, true) << "\n";
        }
    }

    // Without row lines only the closing border under the last row is drawn
    if (!table.rowLines && !table.rows.empty())
    {
        cout << tableBorder(widths, false) << "\n";
    }
}

// Build one menu line, for example "   2.  Track Stock"
string optionLine(int number, const string& label)
{
    const string numberText = to_string(number) + ".";

    return "  " + Color::paint(padLeft(numberText, 2), Color::YELLOW, Color::BOLD) +
           "  " + Color::paint(label, Color::WHITE);
}

// Draw a box holding a numbered list of menu options
void drawOptionsBox(const string& title, const vector<string>& labels)
{
    Table table;
    table.title = title;
    table.rowLines = false;   // a menu reads better without a line per option

    for (size_t i = 0; i < labels.size(); ++i)
    {
        table.rows.push_back({ Cell{ optionLine(static_cast<int>(i) + 1, labels[i]) } });
    }

    drawTable(table);
}

// ==================================================
//                  INPUT HELPERS
// ==================================================

// Defined later in the date section.
bool parseDateOnly(const string& text, time_t& result);

// Read a whole line. A closed pipe or Ctrl+Z exits politely.
string readLineRaw()
{
    string line;

    if (!getline(cin, line))
    {
        cout << "\n";
        exit(0);
    }

    return line;
}

// Read integer input safely
int readInt(const string& message)
{
    int value;

    while (true)
    {
        cout << Color::paint(message, Color::CYAN, Color::BOLD);

        if (cin >> value)
        {
            // Consume the rest of the line so later getline() calls work.
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            return value;
        }

        // End of input (a closed pipe or Ctrl+Z): stop asking forever.
        if (cin.eof())
        {
            cout << "\n";
            exit(0);
        }

        cout << Color::paint("Invalid input! Enter a number.", Color::RED) << "\n";

        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

// Read a line of text, optionally allowing an empty line
string readText(const string& message, bool allowEmpty)
{
    while (true)
    {
        cout << Color::paint(message, Color::CYAN, Color::BOLD);
        const string text = trim(readLineRaw());

        if (!text.empty() || allowEmpty)
        {
            return text;
        }

        cout << Color::paint("Input cannot be empty.", Color::RED) << "\n";
    }
}

// Read a number, optionally allowing negative values
double readNumber(const string& message, bool allowNegative)
{
    while (true)
    {
        cout << Color::paint(message, Color::CYAN, Color::BOLD);
        const string text = trim(readLineRaw());
        double value = 0.0;

        if (!text.empty() && parseDoubleValue(text, value) &&
            (allowNegative || value >= 0.0))
        {
            return value;
        }

        cout << Color::paint("Invalid number. Try again.", Color::RED) << "\n";
    }
}

// Read a price. Blank uses the default (when one exists), and a value
// such as +5% or -5% adjusts the default price by that percentage.
bool readAmount(const string& message, double base, bool hasBase, double& value)
{
    while (true)
    {
        cout << Color::paint(message, Color::CYAN, Color::BOLD);
        string text = trim(readLineRaw());

        if (text.empty())
        {
            if (hasBase)
            {
                value = base;
                return true;
            }

            // No default exists, so an empty line means "cancel".
            return false;
        }

        bool percent = false;

        if (text.back() == '%')
        {
            percent = true;
            text.pop_back();
            text = trim(text);
        }

        // Remove commas and currency symbols so "₹1,200" also works.
        string cleaned;

        for (char ch : text)
        {
            if (ch == ',' || ch == ' ' || ch == '\t')
            {
                continue;
            }

            if (static_cast<unsigned char>(ch) >= 0x80)
            {
                continue;   // drop the multi-byte ₹ symbol
            }

            cleaned += ch;
        }

        double number = 0.0;

        if (!parseDoubleValue(cleaned, number))
        {
            cout << Color::paint("Invalid amount. Enter 22, 18.50, +5% or -5%.",
                                 Color::RED) << "\n";
            continue;
        }

        if (percent)
        {
            if (!hasBase)
            {
                cout << Color::paint("A percentage needs a starting price.",
                                     Color::RED) << "\n";
                continue;
            }

            const double adjusted = round2(base * (1.0 + number / 100.0));

            if (adjusted < 0.0)
            {
                cout << Color::paint("The adjusted price cannot be negative.",
                                     Color::RED) << "\n";
                continue;
            }

            value = adjusted;
            return true;
        }

        if (number < 0.0)
        {
            cout << Color::paint("Amount cannot be negative.", Color::RED) << "\n";
            continue;
        }

        value = round2(number);
        return true;
    }
}

// Ask a yes/no question
bool confirm(const string& message)
{
    while (true)
    {
        cout << Color::paint(message + " (Y/N): ", Color::YELLOW, Color::BOLD);
        const string text = trim(readLineRaw());

        if (!text.empty())
        {
            const char answer = static_cast<char>(
                toupper(static_cast<unsigned char>(text[0])));

            if (answer == 'Y')
            {
                return true;
            }

            if (answer == 'N')
            {
                return false;
            }
        }

        cout << Color::paint("Please enter Y or N.", Color::RED) << "\n";
    }
}

// Read a date in YYYY-MM-DD form
time_t readDate(const string& message, time_t fallback, bool hasFallback)
{
    while (true)
    {
        cout << Color::paint(message, Color::CYAN, Color::BOLD);
        const string text = trim(readLineRaw());

        if (text.empty() && hasFallback)
        {
            return fallback;
        }

        time_t value = 0;

        if (parseDateOnly(text, value))
        {
            return value;
        }

        cout << Color::paint("Invalid date. Use YYYY-MM-DD (for example 2026-12-14).",
                             Color::RED) << "\n";
    }
}

// ==================================================
//                  DATE & TIME
// ==================================================

const char* MONTH_NAMES[] = {
    "Jan", "Feb", "Mar", "Apr", "May", "Jun",
    "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
};

string formatDateTime(time_t moment)
{
    tm local = *localtime(&moment);
    char buffer[32];

    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &local);
    return string(buffer);
}

string nowDateTime()
{
    return formatDateTime(time(nullptr));
}

// Friendly date: 14 Dec 2026
string formatDateLabel(time_t moment)
{
    const tm local = *localtime(&moment);

    return to_string(local.tm_mday) + " " +
           MONTH_NAMES[local.tm_mon] + " " +
           to_string(local.tm_year + 1900);
}

// Friendly month: Dec 2026
string formatMonthLabel(time_t moment)
{
    const tm local = *localtime(&moment);

    return string(MONTH_NAMES[local.tm_mon]) + " " +
           to_string(local.tm_year + 1900);
}

bool parseDateOnly(const string& text, time_t& result)
{
    tm value{};
    istringstream input(trim(text));
    input >> get_time(&value, "%Y-%m-%d");

    if (input.fail())
    {
        return false;
    }

    string extra;

    if (input >> extra)
    {
        return false;
    }

    const int year = value.tm_year;
    const int month = value.tm_mon;
    const int day = value.tm_mday;

    value.tm_hour = 0;
    value.tm_min = 0;
    value.tm_sec = 0;
    value.tm_isdst = -1;

    const time_t parsed = mktime(&value);

    if (parsed == static_cast<time_t>(-1))
    {
        return false;
    }

    // mktime silently normalises 31 February into March, so verify.
    const tm check = *localtime(&parsed);

    if (check.tm_year != year || check.tm_mon != month || check.tm_mday != day)
    {
        return false;
    }

    result = parsed;
    return true;
}

bool parseDateTime(const string& text, time_t& result)
{
    tm value{};
    istringstream input(trim(text));
    input >> get_time(&value, "%Y-%m-%d %H:%M:%S");

    if (input.fail())
    {
        return false;
    }

    string extra;

    if (input >> extra)
    {
        return false;
    }

    value.tm_isdst = -1;
    const time_t parsed = mktime(&value);

    if (parsed == static_cast<time_t>(-1))
    {
        return false;
    }

    result = parsed;
    return true;
}

time_t startOfDay(time_t moment)
{
    tm value = *localtime(&moment);
    value.tm_hour = 0;
    value.tm_min = 0;
    value.tm_sec = 0;
    value.tm_isdst = -1;
    return mktime(&value);
}

time_t addDays(time_t moment, int days)
{
    tm value = *localtime(&moment);
    value.tm_mday += days;
    value.tm_isdst = -1;
    return mktime(&value);
}

time_t startOfMonth(time_t moment)
{
    tm value = *localtime(&moment);
    value.tm_mday = 1;
    value.tm_hour = 0;
    value.tm_min = 0;
    value.tm_sec = 0;
    value.tm_isdst = -1;
    return mktime(&value);
}

time_t startOfYear(time_t moment)
{
    tm value = *localtime(&moment);
    value.tm_mon = 0;
    value.tm_mday = 1;
    value.tm_hour = 0;
    value.tm_min = 0;
    value.tm_sec = 0;
    value.tm_isdst = -1;
    return mktime(&value);
}

time_t startOfYearYearsAgo(time_t moment, int yearsBack)
{
    tm value = *localtime(&moment);
    value.tm_year -= yearsBack;
    value.tm_mon = 0;
    value.tm_mday = 1;
    value.tm_hour = 0;
    value.tm_min = 0;
    value.tm_sec = 0;
    value.tm_isdst = -1;
    return mktime(&value);
}

string dateKey(time_t moment)
{
    tm value = *localtime(&moment);
    char buffer[16];

    strftime(buffer, sizeof(buffer), "%Y-%m-%d", &value);
    return string(buffer);
}

string monthKey(time_t moment)
{
    tm value = *localtime(&moment);
    char buffer[16];

    strftime(buffer, sizeof(buffer), "%Y-%m", &value);
    return string(buffer);
}

string yearKey(time_t moment)
{
    tm value = *localtime(&moment);
    char buffer[16];

    strftime(buffer, sizeof(buffer), "%Y", &value);
    return string(buffer);
}

// ==================================================
//                  FILE HELPERS
// ==================================================

vector<string> splitFields(const string& line, char delimiter)
{
    vector<string> fields;
    string field;
    istringstream input(line);

    while (getline(input, field, delimiter))
    {
        fields.push_back(field);
    }

    return fields;
}

// Make sure the data directory exists before reading or writing files
bool ensureDataFolder()
{
    error_code error;
    filesystem::create_directories(DATA_DIR, error);
    return !error;
}

// Create a file with a header line when it is missing or empty
bool ensureHeader(const string& path, const string& header)
{
    ensureDataFolder();

    error_code error;
    bool needsHeader = !filesystem::exists(path);

    if (!needsHeader)
    {
        const uintmax_t size = filesystem::file_size(path, error);
        needsHeader = error ? true : size == 0;
    }

    if (!needsHeader)
    {
        return true;
    }

    ofstream file(path, ios::app);

    if (!file)
    {
        return false;
    }

    file << header << "\n";
    file.flush();

    const bool saved = static_cast<bool>(file);
    file.close();
    return saved;
}

// Find stock using Lot ID
int findLotIndex(const vector<Stock>& inventory, int lotID)
{
    for (size_t i = 0; i < inventory.size(); ++i)
    {
        if (inventory[i].lotID == lotID)
        {
            return static_cast<int>(i);
        }
    }

    return -1;
}

int findProductIndex(const vector<Product>& products, const string& grade)
{
    const string key = normalizeGrade(grade);

    for (size_t i = 0; i < products.size(); ++i)
    {
        if (products[i].grade == key)
        {
            return static_cast<int>(i);
        }
    }

    return -1;
}

// ==================================================
//                  INVENTORY FILES
// ==================================================

string lowerCopy(string text)
{
    for (char& ch : text)
    {
        ch = static_cast<char>(tolower(static_cast<unsigned char>(ch)));
    }
    return text;
}

// Find the grade/category of a produce name from the shared Data/produce.txt
// format (id|name|grade). Falls back to grade A when the name is not listed.
string gradeForProduceName(const string& produceName)
{
    ifstream file(PRODUCTS_FILE);
    string line;
    const string wanted = lowerCopy(trim(produceName));

    while (getline(file, line))
    {
        const string cleaned = trim(line);

        if (cleaned.empty() || cleaned[0] == '#')
        {
            continue;
        }

        const vector<string> fields = splitFields(cleaned, '|');

        if (fields.size() >= 3)
        {
            const string name = trim(fields[1]);
            const string grade = normalizeGrade(trim(fields[2]));

            if (lowerCopy(name) == wanted && !grade.empty())
            {
                return grade;
            }
        }
    }

    return "A";
}

// Load stock from the shared Data folder.
// Supports both the team's lots.txt format:
//   lotId farmerId produceName quantity price shelf_life status
// and the original inventory format:
//   lotId grade quantity priority
bool loadInventory(vector<Stock>& inventory)
{
    const filesystem::path lotsPath =
        filesystem::absolute(filesystem::path(LOTS_FILE));

    cout << "Reading stock file from:\n"
         << Color::paint(lotsPath.string(), Color::BLUE) << "\n";

    ifstream file(lotsPath);

    if (!file)
    {
        cout << Color::paint("Error: stock file not found at " + lotsPath.string(),
                             Color::RED) << "\n";
        return false;
    }

    string line;

    while (getline(file, line))
    {
        if (trim(line).empty())
        {
            continue;
        }

        istringstream counter(line);
        vector<string> tokens;
        string token;

        while (counter >> token)
        {
            tokens.push_back(token);
        }

        Stock stock;
        bool parsed = false;

        if (tokens.size() == 4)
        {
            istringstream input(line);

            if (!(input >> stock.lotID
                        >> stock.grade
                        >> stock.quantity
                        >> stock.dispatchPriority))
            {
                cout << Color::paint("Invalid stock record skipped: " + line, Color::YELLOW) << "\n";
                continue;
            }

            parsed = true;
        }
        else if (tokens.size() >= 7)
        {
            int lotId = 0;
            int farmerId = 0;
            string produceName;
            double quantity = 0.0;
            double price = 0.0;
            int shelfLife = 0;
            string status;

            istringstream input(line);

            if (!(input >> lotId >> farmerId >> produceName
                        >> quantity >> price >> shelfLife >> status))
            {
                cout << Color::paint("Invalid stock record skipped: " + line, Color::YELLOW) << "\n";
                continue;
            }

            stock.lotID = lotId;
            stock.grade = normalizeGrade(gradeForProduceName(produceName));
            stock.quantity = static_cast<int>(quantity + 0.5);
            stock.dispatchPriority = shelfLife <= 5 ? 1 : (shelfLife <= 12 ? 2 : 3);
            parsed = true;
        }

        if (!parsed)
        {
            cout << Color::paint("Invalid stock record skipped: " + line, Color::YELLOW) << "\n";
            continue;
        }

        // Validate stock information
        if (stock.lotID <= 0 ||
            stock.quantity < 0 ||
            stock.dispatchPriority < 1 ||
            stock.dispatchPriority > 3)
        {
            cout << Color::paint("Invalid stock data skipped.", Color::YELLOW) << "\n";
            continue;
        }

        // Check duplicate Lot ID
        if (findLotIndex(inventory, stock.lotID) != -1)
        {
            cout << Color::paint("Duplicate Lot ID skipped: " +
                                 to_string(stock.lotID), Color::YELLOW) << "\n";
            continue;
        }

        stock.grade = normalizeGrade(stock.grade);

        inventory.push_back(stock);
    }

    file.close();

    cout << "\n";
    printValue("Total lots loaded: ", to_string(inventory.size()));

    return true;
}

// Save updated stock back into the shared Data/lots.txt (or lot.txt).
// Existing team columns (farmerId, produceName, price, shelf_life, status)
// are preserved; only the quantity column is updated.
bool saveInventory(const vector<Stock>& inventory)
{
    const filesystem::path lotsPath =
        filesystem::absolute(filesystem::path(LOTS_FILE));

    cout << "\nSaving stock file to:\n"
         << Color::paint(lotsPath.string(), Color::BLUE) << "\n";

    vector<string> existingLines;
    {
        ifstream reader(lotsPath);
        string line;

        while (getline(reader, line))
        {
            existingLines.push_back(line);
        }
    }

    ofstream file(lotsPath, ios::out | ios::trunc);

    if (!file.is_open())
    {
        cout << Color::paint("Error: Unable to open " + lotsPath.string() + " for writing!", Color::RED) << "\n";
        cout << Color::paint("Check whether the folder is writable or the file is open elsewhere.",
                             Color::RED) << "\n";
        return false;
    }

    vector<int> writtenIDs;

    for (const string& line : existingLines)
    {
        istringstream splitter(line);
        vector<string> tokens;
        string token;

        while (splitter >> token)
        {
            tokens.push_back(token);
        }

        int lotId = 0;

        if (!tokens.empty() && parseIntValue(tokens[0], lotId))
        {
            const int index = findLotIndex(inventory, lotId);

            if (index != -1)
            {
                const Stock& stock = inventory[index];
                writtenIDs.push_back(stock.lotID);

                if (tokens.size() >= 7)
                {
                    // Shared lots.txt format: update only the quantity (4th column).
                    ostringstream quantityText;
                    quantityText << fixed << setprecision(2)
                                 << static_cast<double>(stock.quantity);
                    tokens[3] = quantityText.str();

                    for (size_t i = 0; i < tokens.size(); ++i)
                    {
                        if (i > 0) file << " ";
                        file << tokens[i];
                    }
                    file << "\n";
                }
                else
                {
                    // Original inventory format.
                    file << stock.lotID << " "
                         << stock.grade << " "
                         << stock.quantity << " "
                         << stock.dispatchPriority << "\n";
                }

                if (!file)
                {
                    cout << Color::paint("Error: A stock record could not be written!", Color::RED) << "\n";
                    file.close();
                    return false;
                }
                continue;
            }
        }

        // Keep any untouched/comments/blank lines as they are.
        if (!trim(line).empty())
        {
            file << line << "\n";
        }
    }

    // Any lot that was not already present in the file is appended.
    for (const Stock& stock : inventory)
    {
        bool alreadyWritten = false;

        for (int id : writtenIDs)
        {
            if (id == stock.lotID)
            {
                alreadyWritten = true;
                break;
            }
        }

        if (alreadyWritten)
        {
            continue;
        }

        file << stock.lotID << " "
             << stock.grade << " "
             << stock.quantity << " "
             << stock.dispatchPriority << "\n";

        if (!file)
        {
            cout << Color::paint("Error: A stock record could not be written!", Color::RED) << "\n";
            file.close();
            return false;
        }
    }

    file.flush();

    if (!file)
    {
        cout << Color::paint("Error: Saving stock data failed!", Color::RED) << "\n";
        file.close();
        return false;
    }

    file.close();

    if (file.fail())
    {
        cout << Color::paint("Error: Could not close the stock file properly!", Color::RED) << "\n";
        return false;
    }

    cout << Color::paint("Stock saved successfully!", Color::GREEN, Color::BOLD) << "\n";
    return true;
}

// Append one dispatch entry to Data/deliveries.txt (original behaviour)
bool saveDispatchRecord(int lotID, int quantity)
{
    ofstream file(DELIVERY_FILE, ios::app);

    if (!file)
    {
        return false;
    }

    file << lotID << " " << quantity << "\n";
    file.flush();

    const bool saved = static_cast<bool>(file);

    file.close();

    return saved;
}

// ==================================================
//                  PRODUCT CATALOG
// ==================================================

bool saveProducts(const vector<Product>& products)
{
    // Prices and display names are stored in the inventory price file so the
    // shared Data/produce.txt (id|name|grade) stays untouched for the team.
    ofstream file(PRICES_FILE, ios::out | ios::trunc);

    if (!file)
    {
        cout << Color::paint("Error: Unable to open " + PRICES_FILE + " for writing!",
                             Color::RED) << "\n";
        return false;
    }

    file << "# grade|name|purchase_price|selling_price\n";

    for (const Product& product : products)
    {
        // Never let a pipe inside a name break the data file.
        string name = product.name;

        for (char& ch : name)
        {
            if (ch == '|' || ch == '\n' || ch == '\r')
            {
                ch = ' ';
            }
        }

        file << product.grade << "|"
             << trim(name) << "|"
             << fixed << setprecision(2) << product.purchasePrice << "|"
             << fixed << setprecision(2) << product.sellingPrice << "\n";

        if (!file)
        {
            cout << Color::paint("Error: A product record could not be written!",
                                 Color::RED) << "\n";
            file.close();
            return false;
        }
    }

    file.flush();

    if (!file)
    {
        cout << Color::paint("Error: Saving products failed!", Color::RED) << "\n";
        file.close();
        return false;
    }

    file.close();
    return true;
}

bool loadProducts(vector<Product>& products)
{
    products.clear();

    ifstream file(PRODUCTS_FILE);

    if (!file)
    {
        cout << Color::paint("\nproduce.txt not found. A new catalog will be created "
                             "from the stock grades.", Color::YELLOW) << "\n";
    }
    else
    {
        string line;
        int skipped = 0;

        while (getline(file, line))
        {
            const string cleaned = trim(line);

            if (cleaned.empty() || cleaned[0] == '#')
            {
                continue;
            }

            const vector<string> fields = splitFields(cleaned, '|');

            Product product;

            if (fields.size() >= 4 &&
                parseDoubleValue(fields[2], product.purchasePrice) &&
                parseDoubleValue(fields[3], product.sellingPrice))
            {
                // Original inventory format: grade|name|purchase|selling
                product.grade = normalizeGrade(fields[0]);
                product.name = sanitizeText(fields[1]);
            }
            else if (fields.size() >= 3)
            {
                // Shared team format: id|name|grade (prices come later)
                product.grade = normalizeGrade(fields[2]);
                product.name = sanitizeText(fields[1]);
                product.purchasePrice = 0.0;
                product.sellingPrice = 0.0;
            }
            else
            {
                ++skipped;
                continue;
            }

            if (product.grade.empty() ||
                product.purchasePrice < 0.0 ||
                product.sellingPrice < 0.0)
            {
                ++skipped;
                continue;
            }

            if (findProductIndex(products, product.grade) != -1)
            {
                // Shared catalog can have several produce names per grade.
                // Inventory works per grade, so keep the first one.
                continue;
            }

            if (product.name.empty())
            {
                product.name = "Grade " + product.grade;
            }

            products.push_back(product);
        }

        file.close();

        if (skipped > 0)
        {
            cout << Color::paint("Warning: " + to_string(skipped) +
                                 " invalid product record(s) skipped.", Color::YELLOW) << "\n";
        }
    }

    // Overlay inventory prices / renamed products saved earlier.
    ifstream prices(PRICES_FILE);
    string priceLine;
    int priceSkipped = 0;

    while (getline(prices, priceLine))
    {
        const string cleaned = trim(priceLine);

        if (cleaned.empty() || cleaned[0] == '#')
        {
            continue;
        }

        const vector<string> fields = splitFields(cleaned, '|');

        if (fields.size() < 4)
        {
            ++priceSkipped;
            continue;
        }

        Product saved;
        saved.grade = normalizeGrade(fields[0]);
        saved.name = sanitizeText(fields[1]);

        if (saved.grade.empty() ||
            !parseDoubleValue(fields[2], saved.purchasePrice) ||
            !parseDoubleValue(fields[3], saved.sellingPrice) ||
            saved.purchasePrice < 0.0 ||
            saved.sellingPrice < 0.0)
        {
            ++priceSkipped;
            continue;
        }

        if (saved.name.empty())
        {
            saved.name = "Grade " + saved.grade;
        }

        const int existing = findProductIndex(products, saved.grade);

        if (existing == -1)
        {
            products.push_back(saved);
        }
        else
        {
            products[existing].name = saved.name;
            products[existing].purchasePrice = saved.purchasePrice;
            products[existing].sellingPrice = saved.sellingPrice;
        }
    }

    cout << "\n";
    printValue("Products in catalog: ", to_string(products.size()));

    if (priceSkipped > 0)
    {
        cout << Color::paint("Warning: " + to_string(priceSkipped) +
                             " invalid price record(s) skipped.", Color::YELLOW) << "\n";
    }

    return true;
}

// Create catalog entries for grades found in Data/lots.txt
bool ensureProductCatalog(vector<Product>& products, const vector<Stock>& inventory)
{
    bool added = false;

    for (const Stock& stock : inventory)
    {
        if (findProductIndex(products, stock.grade) != -1)
        {
            continue;
        }

        Product product;
        product.grade = stock.grade;
        product.name = "Grade " + stock.grade;
        product.purchasePrice = 0.0;
        product.sellingPrice = 0.0;

        products.push_back(product);
        added = true;

        cout << Color::paint("New product entry created for grade " +
                             stock.grade + ". Set its prices in option 6.",
                             Color::YELLOW) << "\n";
    }

    if (added)
    {
        if (!saveProducts(products))
        {
            cout << Color::paint("Warning: Data/inventory_prices.txt could not be updated.",
                                 Color::RED) << "\n";
        }
        else
        {
            cout << Color::paint("Data/inventory_prices.txt updated with the new grades.",
                                 Color::GREEN) << "\n";
        }
    }

    return added;
}

// Draw the product catalog with live stock quantities
void displayProductTable(const vector<Product>& products,
                         const vector<Stock>& inventory,
                         const string& title)
{
    Table table;
    table.title = title;
    table.headers = { "GRADE", "PRODUCT", "STOCK", "PURCHASE", "SELLING", "MARGIN/UNIT", "MARGIN %" };
    table.emptyMessage = "No products in the catalog.";

    for (const Product& product : products)
    {
        int stockQuantity = 0;

        for (const Stock& stock : inventory)
        {
            if (stock.grade == product.grade)
            {
                stockQuantity += stock.quantity;
            }
        }

        const bool costKnown = product.purchasePrice > 0.0;
        const double margin = round2(product.sellingPrice - product.purchasePrice);
        const char* marginColour = margin >= 0.0 ? Color::GREEN : Color::RED;

        table.rows.push_back({
            Cell{ product.grade, Color::WHITE, "", false },
            Cell{ product.name, Color::CYAN, "", false },
            Cell{ to_string(stockQuantity), Color::WHITE, "", true },
            Cell{ costKnown ? formatMoney(product.purchasePrice) : "Not set",
                  costKnown ? Color::YELLOW : Color::RED,
                  "", true },
            Cell{ product.sellingPrice > 0.0 ? formatMoney(product.sellingPrice) : "Not set",
                  product.sellingPrice > 0.0 ? Color::CYAN : Color::RED,
                  "", true },
            Cell{ costKnown && product.sellingPrice > 0.0 ? formatMoney(margin) : "-",
                  marginColour, Color::BOLD, true },
            Cell{ costKnown && product.sellingPrice > 0.0
                      ? formatMargin(margin, product.purchasePrice)
                      : "-",
                  marginColour, "", true }
        });
    }

    drawTable(table);
}

// ==================================================
//                  SALES STORAGE
// ==================================================

string nextInvoiceID(const vector<Sale>& sales)
{
    int highest = 0;

    for (const Sale& sale : sales)
    {
        if (sale.invoice.rfind("SLS-", 0) == 0)
        {
            int number = 0;

            if (parseIntValue(sale.invoice.substr(4), number))
            {
                highest = max(highest, number);
            }
        }
    }

    ostringstream output;
    output << "SLS-" << setw(4) << setfill('0') << (highest + 1);
    return output.str();
}

bool loadSales(vector<Sale>& sales)
{
    sales.clear();

    ifstream file(SALES_FILE);

    if (!file)
    {
        cout << Color::paint("\nNo Data/sales.txt yet. A new sales history will be created.",
                             Color::YELLOW) << "\n";
        return true;
    }

    string line;
    int skipped = 0;

    while (getline(file, line))
    {
        const string cleaned = trim(line);

        if (cleaned.empty() || cleaned[0] == '#')
        {
            continue;
        }

        // Lines written by other modules (space separated) are not inventory
        // invoices; ignore them quietly.
        if (cleaned.find('|') == string::npos)
        {
            continue;
        }

        const vector<string> fields = splitFields(cleaned, '|');

        if (fields.size() < 11)
        {
            ++skipped;
            continue;
        }

        Sale sale;
        sale.invoice = trim(fields[0]);
        sale.dateTime = trim(fields[1]);
        sale.grade = normalizeGrade(fields[3]);
        sale.product = sanitizeText(fields[4]);

        int lotID = 0;
        int quantity = 0;
        double purchasePrice = 0.0;
        double sellingPrice = 0.0;

        if (sale.invoice.empty() ||
            sale.grade.empty() ||
            !parseIntValue(fields[2], lotID) ||
            !parseIntValue(fields[5], quantity) ||
            !parseDoubleValue(fields[6], purchasePrice) ||
            !parseDoubleValue(fields[7], sellingPrice) ||
            !parseDateTime(sale.dateTime, sale.timestamp) ||
            lotID <= 0 ||
            quantity <= 0 ||
            purchasePrice < 0.0 ||
            sellingPrice < 0.0)
        {
            ++skipped;
            continue;
        }

        sale.lotID = lotID;
        sale.quantity = quantity;
        sale.purchasePrice = purchasePrice;
        sale.sellingPrice = sellingPrice;

        // Recalculate from the recorded unit prices so reports are exact.
        sale.revenue = round2(quantity * sellingPrice);
        sale.cost = round2(quantity * purchasePrice);
        sale.profit = round2(sale.revenue - sale.cost);

        if (sale.product.empty())
        {
            sale.product = "Grade " + sale.grade;
        }

        sales.push_back(sale);
    }

    file.close();

    cout << "\n";
    printValue("Sales invoices loaded: ", to_string(sales.size()));

    if (skipped > 0)
    {
        cout << Color::paint("Warning: " + to_string(skipped) +
                             " invalid sale record(s) skipped.", Color::YELLOW) << "\n";
    }

    return true;
}

bool appendSale(const Sale& sale)
{
    ensureHeader(SALES_FILE,
                 "# invoice|datetime|lot|grade|product|quantity|purchase_price|selling_price|revenue|cost|profit");

    ofstream file(SALES_FILE, ios::app);

    if (!file)
    {
        cout << Color::paint("Error: Unable to open Data/sales.txt for writing!", Color::RED) << "\n";
        return false;
    }

    file << sale.invoice << "|"
         << sale.dateTime << "|"
         << sale.lotID << "|"
         << sale.grade << "|"
         << sanitizeText(sale.product) << "|"
         << sale.quantity << "|"
         << fixed << setprecision(2) << sale.purchasePrice << "|"
         << fixed << setprecision(2) << sale.sellingPrice << "|"
         << fixed << setprecision(2) << sale.revenue << "|"
         << fixed << setprecision(2) << sale.cost << "|"
         << fixed << setprecision(2) << sale.profit << "\n";

    file.flush();

    const bool saved = static_cast<bool>(file);
    file.close();

    if (!saved)
    {
        cout << Color::paint("Error: The sale could not be written to Data/sales.txt!",
                             Color::RED) << "\n";
    }

    return saved;
}

int countRecords(const string& path)
{
    ifstream file(path);

    if (!file)
    {
        return 0;
    }

    string line;
    int count = 0;

    while (getline(file, line))
    {
        const string cleaned = trim(line);

        if (!cleaned.empty() && cleaned[0] != '#')
        {
            ++count;
        }
    }

    return count;
}

string nextTransactionID()
{
    ostringstream output;
    output << "TXN-" << setw(6) << setfill('0')
           << (countRecords(TRANSACTIONS_FILE) + 1);
    return output.str();
}

bool appendTransaction(const string& type,
                       const string& reference,
                       const string& description)
{
    ensureHeader(TRANSACTIONS_FILE,
                 "# txn_id|datetime|type|reference|description");

    ofstream file(TRANSACTIONS_FILE, ios::app);

    if (!file)
    {
        return false;
    }

    file << nextTransactionID() << "|"
         << nowDateTime() << "|"
         << sanitizeText(type) << "|"
         << sanitizeText(reference) << "|"
         << sanitizeText(description) << "\n";

    file.flush();

    const bool saved = static_cast<bool>(file);
    file.close();
    return saved;
}

// Append a running business snapshot after each sale
bool appendBusinessSnapshot(const Sale& sale, const vector<Sale>& sales)
{
    ensureHeader(REPORTS_FILE,
                 "# datetime|event|invoice|quantity|revenue|cost|net_transaction|lifetime_revenue|lifetime_cost|lifetime_net");

    double lifetimeRevenue = 0.0;
    double lifetimeCost = 0.0;

    for (const Sale& entry : sales)
    {
        lifetimeRevenue += entry.revenue;
        lifetimeCost += entry.cost;
    }

    ofstream file(REPORTS_FILE, ios::app);

    if (!file)
    {
        return false;
    }

    file << nowDateTime() << "|SALE|"
         << sale.invoice << "|"
         << sale.quantity << "|"
         << fixed << setprecision(2)
         << sale.revenue << "|"
         << sale.cost << "|"
         << sale.profit << "|"
         << lifetimeRevenue << "|"
         << lifetimeCost << "|"
         << (lifetimeRevenue - lifetimeCost) << "\n";

    file.flush();

    const bool saved = static_cast<bool>(file);
    file.close();
    return saved;
}

// ==================================================
//                  STOCK TABLE
// ==================================================

// Display every stock row inside a titled box table
void displayStockTable(const vector<Stock>& stocks, const string& title)
{
    Table table;
    table.title = title;
    table.headers = { "LOT ID", "GRADE", "QUANTITY", "PRIORITY" };
    table.emptyMessage = "No stock records to display.";

    for (const Stock& stock : stocks)
    {
        // Priority colours: 1 = urgent, 2 = medium, 3 = normal.
        const char* priorityColour = Color::GREEN;

        if (stock.dispatchPriority == 1)
        {
            priorityColour = Color::RED;
        }
        else if (stock.dispatchPriority == 2)
        {
            priorityColour = Color::YELLOW;
        }

        // Empty lots are highlighted so they are easy to spot.
        const char* quantityColour = stock.quantity == 0 ? Color::RED : Color::WHITE;

        table.rows.push_back({
            Cell{ to_string(stock.lotID), Color::WHITE, "", false },
            Cell{ stock.grade, Color::CYAN, "", false },
            Cell{ to_string(stock.quantity), quantityColour, "", true },
            Cell{ to_string(stock.dispatchPriority), priorityColour, "", true }
        });
    }

    drawTable(table);
}

// ==================================================
//                     MIN HEAP
// ==================================================

enum class SortMode
{
    QUANTITY,
    DISPATCH_PRIORITY
};

class MinHeap
{
    vector<Stock> heap;
    SortMode mode;

    // Compare two stock records
    bool higherPriority(const Stock& a, const Stock& b) const
    {
        if (mode == SortMode::QUANTITY)
        {
            if (a.quantity != b.quantity)
            {
                return a.quantity < b.quantity;
            }

            if (a.dispatchPriority != b.dispatchPriority)
            {
                return a.dispatchPriority < b.dispatchPriority;
            }
        }
        else
        {
            if (a.dispatchPriority != b.dispatchPriority)
            {
                return a.dispatchPriority < b.dispatchPriority;
            }

            if (a.quantity != b.quantity)
            {
                return a.quantity < b.quantity;
            }
        }

        return a.lotID < b.lotID;
    }

    // Maintain Min Heap property
    void heapifyDown(int index)
    {
        const int left = 2 * index + 1;
        const int right = 2 * index + 2;

        int smallest = index;

        if (left < static_cast<int>(heap.size()) &&
            higherPriority(heap[left], heap[smallest]))
        {
            smallest = left;
        }

        if (right < static_cast<int>(heap.size()) &&
            higherPriority(heap[right], heap[smallest]))
        {
            smallest = right;
        }

        if (smallest != index)
        {
            swap(heap[index], heap[smallest]);
            heapifyDown(smallest);
        }
    }

public:

    // Constructor
    explicit MinHeap(SortMode selectedMode) : mode(selectedMode)
    {
    }

    // Insert stock into Min Heap
    void push(const Stock& value)
    {
        heap.push_back(value);

        int index = static_cast<int>(heap.size()) - 1;

        while (index > 0)
        {
            const int parent = (index - 1) / 2;

            if (!higherPriority(heap[index], heap[parent]))
            {
                break;
            }

            swap(heap[index], heap[parent]);
            index = parent;
        }
    }

    // Remove minimum element
    Stock pop()
    {
        const Stock minimum = heap[0];

        heap[0] = heap.back();
        heap.pop_back();

        if (!heap.empty())
        {
            heapifyDown(0);
        }

        return minimum;
    }

    // Check whether heap is empty
    bool empty() const
    {
        return heap.empty();
    }
};

// ==================================================
//              DISPLAY AVAILABLE STOCK
// ==================================================

void showInventory(const vector<Stock>& inventory)
{
    if (inventory.empty())
    {
        cout << Color::paint("\nNo stock available.", Color::YELLOW) << "\n";
        return;
    }

    displayStockTable(inventory, "AVAILABLE WAREHOUSE STOCK");

    int totalStock = 0;

    for (const Stock& stock : inventory)
    {
        totalStock += stock.quantity;
    }

    cout << "\n";
    printValue("Total Available Units: ", to_string(totalStock));
}

// ==================================================
//                    TRACK STOCK
// ==================================================

void trackByLotID(const vector<Stock>& inventory)
{
    const int lotID = readInt("\nEnter Lot ID: ");

    const int index = findLotIndex(inventory, lotID);

    if (index == -1)
    {
        cout << Color::paint("\nLot ID not found!", Color::RED) << "\n";
        return;
    }

    displayStockTable({ inventory[index] }, "STOCK DETAILS");
}

void trackByGrade(const vector<Stock>& inventory)
{
    const string grade = normalizeGrade(readText("\nEnter Grade: ", false));

    vector<Stock> matches;
    int totalQuantity = 0;

    for (const Stock& stock : inventory)
    {
        if (stock.grade == grade)
        {
            matches.push_back(stock);
            totalQuantity += stock.quantity;
        }
    }

    displayStockTable(matches, "STOCK BY GRADE " + grade);

    if (matches.empty())
    {
        cout << Color::paint("\nNo stock found for this grade!", Color::YELLOW) << "\n";
        return;
    }

    cout << "\n";
    printValue("Total Available Quantity: ", to_string(totalQuantity));
}

void trackStock(const vector<Stock>& inventory)
{
    drawOptionsBox("TRACK STOCK", { "Search by Lot ID", "Search by Grade" });

    const int choice = readInt("\nEnter your choice: ");

    switch (choice)
    {
        case 1:
            trackByLotID(inventory);
            break;

        case 2:
            trackByGrade(inventory);
            break;

        default:
            cout << Color::paint("\nInvalid choice!", Color::RED) << "\n";
    }
}

// ==================================================
//                  LOW STOCK LOTS
// ==================================================

void showLowStock(const vector<Stock>& inventory)
{
    const int limit = readInt("\nEnter low-stock limit: ");

    if (limit < 0)
    {
        cout << Color::paint("\nLimit cannot be negative!", Color::RED) << "\n";
        return;
    }

    MinHeap minHeap(SortMode::QUANTITY);

    // Insert all stock into Min Heap
    for (const Stock& stock : inventory)
    {
        minHeap.push(stock);
    }

    vector<Stock> lowStockLots;

    while (!minHeap.empty())
    {
        Stock stock = minHeap.pop();

        if (stock.quantity > limit)
        {
            break;
        }

        lowStockLots.push_back(stock);
    }

    displayStockTable(lowStockLots, "LOW STOCK LOTS (LIMIT " + to_string(limit) + ")");

    if (lowStockLots.empty())
    {
        cout << Color::paint("No low-stock lots found.", Color::YELLOW) << "\n";
    }
}

// ==================================================
//                    SORT STOCK
// ==================================================

void sortStock(const vector<Stock>& inventory)
{
    drawOptionsBox("SORT STOCK", { "Sort by Quantity", "Sort by Dispatch Priority" });

    const int choice = readInt("\nEnter your choice: ");

    SortMode mode;

    switch (choice)
    {
        case 1:
            mode = SortMode::QUANTITY;
            break;

        case 2:
            mode = SortMode::DISPATCH_PRIORITY;
            break;

        default:
            cout << Color::paint("\nInvalid choice!", Color::RED) << "\n";
            return;
    }

    MinHeap minHeap(mode);

    // Insert all stock into Min Heap
    for (const Stock& stock : inventory)
    {
        minHeap.push(stock);
    }

    // Remove minimum elements one by one
    vector<Stock> sorted;

    while (!minHeap.empty())
    {
        sorted.push_back(minHeap.pop());
    }

    displayStockTable(sorted,
                      mode == SortMode::QUANTITY
                          ? "SORTED BY QUANTITY"
                          : "SORTED BY DISPATCH PRIORITY");
}

// ==================================================
//                DISPATCH & SALE
// ==================================================

void dispatchStock(vector<Stock>& inventory,
                   vector<Product>& products,
                   vector<Sale>& sales)
{
    if (inventory.empty())
    {
        cout << Color::paint("\nNo stock available to dispatch.", Color::YELLOW) << "\n";
        return;
    }

    const int lotID = readInt("\nEnter Lot ID: ");
    const int quantity = readInt("Enter dispatch quantity: ");

    // Check valid quantity
    if (quantity <= 0)
    {
        cout << Color::paint("\nQuantity must be greater than zero!", Color::RED) << "\n";
        return;
    }

    // Find requested lot
    const int index = findLotIndex(inventory, lotID);

    if (index == -1)
    {
        cout << Color::paint("\nLot ID not found!", Color::RED) << "\n";
        return;
    }

    // Prevent negative stock
    if (quantity > inventory[index].quantity)
    {
        cout << Color::paint("\nInsufficient stock! Dispatch rejected.", Color::RED) << "\n";
        printValue("Available Quantity: ", to_string(inventory[index].quantity));
        return;
    }

    Stock& lot = inventory[index];

    // Find (or create) the product entry for this grade
    int productIndex = findProductIndex(products, lot.grade);

    if (productIndex == -1)
    {
        Product product;
        product.grade = lot.grade;
        product.name = "Grade " + lot.grade;
        products.push_back(product);
        productIndex = static_cast<int>(products.size()) - 1;
        saveProducts(products);
    }

    Product& product = products[productIndex];

    // Show lot and price information before asking for the sale price
    Table lotInfo;
    lotInfo.title = "LOT & PRICING SUMMARY";
    lotInfo.headers = { "FIELD", "DETAILS" };
    lotInfo.rows = {
        { Cell{ "Lot ID", Color::WHITE }, Cell{ to_string(lot.lotID), Color::WHITE, "", true } },
        { Cell{ "Grade", Color::WHITE }, Cell{ lot.grade, Color::CYAN, "", true } },
        { Cell{ "Product", Color::WHITE }, Cell{ product.name, Color::CYAN } },
        { Cell{ "Available Quantity", Color::WHITE }, Cell{ to_string(lot.quantity), Color::YELLOW, Color::BOLD, true } },
        { Cell{ "Purchase Price / Unit", Color::WHITE },
          Cell{ product.purchasePrice > 0.0 ? formatMoney(product.purchasePrice) : "Not set",
                product.purchasePrice > 0.0 ? Color::YELLOW : Color::RED,
                "", true } },
        { Cell{ "Default Selling Price", Color::WHITE },
          Cell{ product.sellingPrice > 0.0 ? formatMoney(product.sellingPrice) : "Not set",
                product.sellingPrice > 0.0 ? Color::CYAN : Color::RED,
                "", true } }
    };

    drawTable(lotInfo);

    // A sale cannot be costed without a purchase price
    if (product.purchasePrice <= 0.0)
    {
        cout << "\n" << Color::paint("The purchase price for this product is not set.",
                                     Color::YELLOW) << "\n";

        double purchasePrice = 0.0;

        if (!readAmount("Enter purchase price per unit (₹): ",
                        0.0, false, purchasePrice) ||
            purchasePrice <= 0.0)
        {
            cout << Color::paint("\nDispatch cancelled. Purchase price is required.",
                                 Color::RED) << "\n";
            return;
        }

        product.purchasePrice = purchasePrice;

        if (!saveProducts(products))
        {
            cout << Color::paint("Warning: The purchase price could not be saved.",
                                 Color::YELLOW) << "\n";
        }
        else
        {
            ostringstream description;
            description << "Grade " << product.grade << " (" << product.name
                        << ") ; purchase price set to " << fixed
                        << setprecision(2) << purchasePrice;
            appendTransaction("PRICE_UPDATE", product.grade, description.str());
        }
    }

    // Ask for the selling price. Blank = default, percentages accepted.
    double sellingPrice = 0.0;

    if (product.sellingPrice > 0.0)
    {
        const string prompt =
            "Enter selling price per unit [blank = " +
            formatMoney(product.sellingPrice) + ", or +5% / -5%]: ";

        if (!readAmount(prompt, product.sellingPrice, true, sellingPrice))
        {
            cout << Color::paint("\nDispatch cancelled.", Color::YELLOW) << "\n";
            return;
        }
    }
    else
    {
        cout << "\n" << Color::paint("No selling price is set for this product.",
                                     Color::YELLOW) << "\n";

        if (!readAmount("Enter selling price per unit (₹): ",
                        0.0, false, sellingPrice))
        {
            cout << Color::paint("\nDispatch cancelled.", Color::YELLOW) << "\n";
            return;
        }
    }

    if (sellingPrice <= 0.0)
    {
        cout << Color::paint("\nSelling price must be greater than zero!",
                             Color::RED) << "\n";
        return;
    }

    // If the catalog had no selling price yet, remember this one for the
    // next sale so the product is fully configured from now on.
    if (product.sellingPrice <= 0.0)
    {
        product.sellingPrice = sellingPrice;

        if (!saveProducts(products))
        {
            cout << Color::paint("Warning: The selling price could not be saved.",
                                 Color::YELLOW) << "\n";
        }
        else
        {
            ostringstream description;
            description << "Grade " << product.grade << " (" << product.name
                        << ") ; selling price set to " << fixed
                        << setprecision(2) << sellingPrice;
            appendTransaction("PRICE_UPDATE", product.grade, description.str());
        }
    }

    // Automatic financial calculations
    const double cost = round2(quantity * product.purchasePrice);
    const double revenue = round2(quantity * sellingPrice);
    const double profit = round2(revenue - cost);
    const double profitPerUnit = round2(sellingPrice - product.purchasePrice);
    const char* profitColour = profit >= 0.0 ? Color::GREEN : Color::RED;

    Table preview;
    preview.title = "SALE CONFIRMATION";
    preview.headers = { "FIELD", "DETAILS" };
    preview.rows = {
        { Cell{ "Lot ID", Color::WHITE }, Cell{ to_string(lotID), Color::WHITE, "", true } },
        { Cell{ "Product", Color::WHITE }, Cell{ product.name + " (" + lot.grade + ")", Color::CYAN } },
        { Cell{ "Quantity", Color::WHITE }, Cell{ to_string(quantity), Color::YELLOW, Color::BOLD, true } },
        { Cell{ "Purchase Price / Unit", Color::WHITE }, Cell{ formatMoney(product.purchasePrice), Color::YELLOW, "", true } },
        { Cell{ "Selling Price / Unit", Color::WHITE }, Cell{ formatMoney(sellingPrice), Color::CYAN, "", true } },
        { Cell{ "Total Purchase Cost", Color::WHITE }, Cell{ formatMoney(cost), Color::YELLOW, "", true } },
        { Cell{ "Total Sales Revenue", Color::WHITE }, Cell{ formatMoney(revenue), Color::CYAN, "", true } },
        { Cell{ "Profit / Loss per Unit", Color::WHITE }, Cell{ formatMoney(profitPerUnit), profitColour, Color::BOLD, true } },
        { Cell{ "Total Profit / Loss", Color::WHITE }, Cell{ formatMoney(profit), profitColour, Color::BOLD, true } }
    };

    drawTable(preview);

    if (profit < 0.0)
    {
        cout << "\n" << Color::paint("Warning: this sale is below the purchase price.",
                                     Color::YELLOW, Color::BOLD) << "\n";
    }

    if (!confirm("\nConfirm dispatch and record this sale?"))
    {
        cout << Color::paint("\nDispatch cancelled. No changes were made.",
                             Color::YELLOW) << "\n";
        return;
    }

    // Store previous quantity so a failed save can be rolled back
    const int oldQuantity = lot.quantity;

    // Update remaining stock
    lot.quantity -= quantity;

    // Save updated stock into Data/lots.txt
    if (!saveInventory(inventory))
    {
        lot.quantity = oldQuantity;

        cout << Color::paint("\nStock update failed!", Color::RED) << "\n";
        cout << Color::paint("Dispatch cancelled.", Color::RED) << "\n";
        return;
    }

    // Build the sale record
    Sale sale;
    sale.invoice = nextInvoiceID(sales);
    sale.dateTime = nowDateTime();

    if (!parseDateTime(sale.dateTime, sale.timestamp))
    {
        sale.timestamp = time(nullptr);
    }

    sale.lotID = lotID;
    sale.grade = lot.grade;
    sale.product = product.name;
    sale.quantity = quantity;
    sale.purchasePrice = product.purchasePrice;
    sale.sellingPrice = sellingPrice;
    sale.revenue = revenue;
    sale.cost = cost;
    sale.profit = profit;

    // Save the sale first. If this fails, restore the stock.
    if (!appendSale(sale))
    {
        lot.quantity = oldQuantity;

        if (!saveInventory(inventory))
        {
            cout << Color::paint("Critical: Data/lots.txt could not be restored. "
                                 "Please check the file manually.", Color::RED) << "\n";
        }

        cout << Color::paint("\nSale could not be saved. Dispatch cancelled.",
                             Color::RED) << "\n";
        return;
    }

    sales.push_back(sale);

    // Keep the original dispatch history file in its original format
    const bool historySaved = saveDispatchRecord(lotID, quantity);

    // Audit log and running business report
    ostringstream saleDescription;
    saleDescription << "Lot " << lotID
                    << " ; Grade " << lot.grade
                    << " ; Qty " << quantity
                    << " ; Cost/unit " << fixed << setprecision(2) << product.purchasePrice
                    << " ; Price/unit " << fixed << setprecision(2) << sellingPrice
                    << " ; Revenue " << fixed << setprecision(2) << revenue
                    << " ; Profit " << fixed << setprecision(2) << profit;

    const bool transactionSaved =
        appendTransaction("SALE", sale.invoice, saleDescription.str());
    const bool snapshotSaved = appendBusinessSnapshot(sale, sales);

    // Show a receipt style box for the completed dispatch
    Table receipt;
    receipt.title = "DISPATCH & SALE COMPLETED";
    receipt.headers = { "FIELD", "DETAILS" };
    receipt.rows = {
        { Cell{ "Invoice Number", Color::WHITE }, Cell{ sale.invoice, Color::GREEN, Color::BOLD } },
        { Cell{ "Date & Time", Color::WHITE }, Cell{ sale.dateTime, Color::WHITE } },
        { Cell{ "Lot ID", Color::WHITE }, Cell{ to_string(lotID), Color::WHITE, "", true } },
        { Cell{ "Product", Color::WHITE }, Cell{ product.name + " (" + lot.grade + ")", Color::CYAN } },
        { Cell{ "Dispatched Quantity", Color::WHITE }, Cell{ to_string(quantity), Color::YELLOW, Color::BOLD, true } },
        { Cell{ "Remaining Quantity", Color::WHITE }, Cell{ to_string(lot.quantity), Color::CYAN, Color::BOLD, true } },
        { Cell{ "Purchase Price / Unit", Color::WHITE }, Cell{ formatMoney(sale.purchasePrice), Color::YELLOW, "", true } },
        { Cell{ "Selling Price / Unit", Color::WHITE }, Cell{ formatMoney(sale.sellingPrice), Color::CYAN, "", true } },
        { Cell{ "Purchase Cost", Color::WHITE }, Cell{ formatMoney(sale.cost), Color::YELLOW, "", true } },
        { Cell{ "Sales Revenue", Color::WHITE }, Cell{ formatMoney(sale.revenue), Color::CYAN, "", true } },
        { Cell{ "Profit / Loss per Unit", Color::WHITE }, Cell{ formatMoney(profitPerUnit), profitColour, Color::BOLD, true } },
        { Cell{ "Total Profit / Loss", Color::WHITE }, Cell{ formatMoney(sale.profit), profitColour, Color::BOLD, true } },
        { Cell{ "Data/lots.txt", Color::WHITE }, Cell{ "Updated", Color::GREEN, Color::BOLD } },
        { Cell{ "Data/sales.txt", Color::WHITE }, Cell{ "Updated", Color::GREEN, Color::BOLD } },
        { Cell{ "Data/deliveries.txt", Color::WHITE },
          Cell{ historySaved ? "Updated" : "Not saved",
                historySaved ? Color::GREEN : Color::YELLOW, Color::BOLD } },
        { Cell{ "Data/transactions.txt", Color::WHITE },
          Cell{ transactionSaved ? "Updated" : "Not saved",
                transactionSaved ? Color::GREEN : Color::YELLOW, Color::BOLD } },
        { Cell{ "Data/business_report.txt", Color::WHITE },
          Cell{ snapshotSaved ? "Updated" : "Not saved",
                snapshotSaved ? Color::GREEN : Color::YELLOW, Color::BOLD } }
    };

    drawTable(receipt);

    if (profit >= 0.0)
    {
        cout << "\n" << Color::paint("Stock dispatched successfully! Profit recorded: " +
                                     formatMoney(profit), Color::GREEN, Color::BOLD) << "\n";
    }
    else
    {
        cout << "\n" << Color::paint("Stock dispatched with a loss of " +
                                     formatMoney(fabs(profit)), Color::RED, Color::BOLD) << "\n";
    }

    if (!historySaved)
    {
        cout << Color::paint("Warning: Dispatch history could not be saved.", Color::YELLOW) << "\n";
    }

    if (!transactionSaved || !snapshotSaved)
    {
        cout << Color::paint("Warning: Some business log files could not be updated.",
                             Color::YELLOW) << "\n";
    }
}

// ==================================================
//              PRODUCT PRICE MANAGEMENT
// ==================================================

void editProductPrice(vector<Product>& products,
                      const vector<Stock>& inventory,
                      bool editPurchasePrice)
{
    if (products.empty())
    {
        cout << Color::paint("\nNo products available. Load stock first.",
                             Color::YELLOW) << "\n";
        return;
    }

    displayProductTable(products, inventory,
                        editPurchasePrice
                            ? "SET PURCHASE PRICE - PRODUCT CATALOG"
                            : "SET SELLING PRICE - PRODUCT CATALOG");

    const string grade = normalizeGrade(readText("\nEnter Grade: ", false));
    const int index = findProductIndex(products, grade);

    if (index == -1)
    {
        cout << Color::paint("\nProduct not found in the catalog!", Color::RED) << "\n";
        return;
    }

    Product& product = products[index];
    const double current = editPurchasePrice
                               ? product.purchasePrice
                               : product.sellingPrice;

    cout << "\n";
    cout << Color::paint("Product: ", Color::WHITE)
         << Color::paint(product.name + " (" + product.grade + ")", Color::CYAN) << "\n";
    cout << Color::paint("Current value: ", Color::WHITE)
         << Color::paint(current > 0.0 ? formatMoney(current) : "Not set",
                         Color::YELLOW, Color::BOLD) << "\n";

    const string prompt = editPurchasePrice
                              ? "Enter new purchase price per unit (blank keeps current, +5% / -5% allowed): "
                              : "Enter new selling price per unit (blank keeps current, +5% / -5% allowed): ";

    double newValue = 0.0;

    if (!readAmount(prompt, current, current > 0.0, newValue))
    {
        cout << Color::paint("\nNo change made.", Color::YELLOW) << "\n";
        return;
    }

    if (newValue <= 0.0)
    {
        cout << Color::paint("\nPrice must be greater than zero!", Color::RED) << "\n";
        return;
    }

    if (fabs(newValue - current) < 0.005)
    {
        cout << Color::paint("\nNo change made.", Color::YELLOW) << "\n";
        return;
    }

    const double oldValue = current;

    if (editPurchasePrice)
    {
        product.purchasePrice = newValue;
    }
    else
    {
        product.sellingPrice = newValue;
    }

    if (!saveProducts(products))
    {
        if (editPurchasePrice)
        {
            product.purchasePrice = oldValue;
        }
        else
        {
            product.sellingPrice = oldValue;
        }

        cout << Color::paint("\nCould not save Data/inventory_prices.txt. Change reverted.",
                             Color::RED) << "\n";
        return;
    }

    ostringstream description;
    description << "Grade " << product.grade << " (" << product.name << ") ; "
                << (editPurchasePrice ? "purchase" : "selling")
                << " price " << fixed << setprecision(2) << oldValue
                << " -> " << fixed << setprecision(2) << newValue;

    appendTransaction("PRICE_UPDATE", product.grade, description.str());

    const double margin = round2(product.sellingPrice - product.purchasePrice);
    const char* marginColour = margin >= 0.0 ? Color::GREEN : Color::RED;

    cout << "\n" << Color::paint("Price updated successfully!", Color::GREEN, Color::BOLD) << "\n";
    printValue("Purchase Price: ", formatMoney(product.purchasePrice));
    printValue("Selling Price: ", formatMoney(product.sellingPrice));

    if (product.purchasePrice > 0.0 && product.sellingPrice > 0.0)
    {
        cout << "Margin per Unit: "
             << Color::paint(formatMoney(margin), marginColour, Color::BOLD) << "\n";
        cout << "Margin Percentage: "
             << Color::paint(formatMargin(margin, product.purchasePrice),
                             marginColour, Color::BOLD) << "\n";

        if (margin < 0.0)
        {
            cout << Color::paint("Note: the selling price is below the purchase price.",
                                 Color::YELLOW) << "\n";
        }
    }
}

void adjustSellingPrices(vector<Product>& products,
                         const vector<Stock>& inventory)
{
    if (products.empty())
    {
        cout << Color::paint("\nNo products available. Load stock first.",
                             Color::YELLOW) << "\n";
        return;
    }

    drawOptionsBox("ADJUST SELLING PRICES",
                   { "Apply to All Products", "Apply to One Grade" });

    const int scope = readInt("\nEnter your choice: ");

    int targetIndex = -1;

    if (scope == 2)
    {
        displayProductTable(products, inventory, "SELECT A PRODUCT");
        const string grade = normalizeGrade(readText("\nEnter Grade: ", false));
        targetIndex = findProductIndex(products, grade);

        if (targetIndex == -1)
        {
            cout << Color::paint("\nProduct not found in the catalog!", Color::RED) << "\n";
            return;
        }
    }
    else if (scope != 1)
    {
        cout << Color::paint("\nInvalid choice!", Color::RED) << "\n";
        return;
    }

    const double percent =
        readNumber("\nEnter percentage change (for example 5 to increase, -5 to decrease): ",
                   true);

    if (percent <= -100.0)
    {
        cout << Color::paint("\nPercentage must be greater than -100%.", Color::RED) << "\n";
        return;
    }

    if (fabs(percent) < 0.0001)
    {
        cout << Color::paint("\nNo change made.", Color::YELLOW) << "\n";
        return;
    }

    // Preview the new prices before applying them
    Table preview;
    preview.title = "SELLING PRICE CHANGE PREVIEW";
    preview.headers = { "GRADE", "PRODUCT", "CURRENT", "NEW", "CHANGE" };

    for (size_t i = 0; i < products.size(); ++i)
    {
        if (targetIndex != -1 && static_cast<int>(i) != targetIndex)
        {
            continue;
        }

        const Product& product = products[i];
        const double newPrice = round2(product.sellingPrice * (1.0 + percent / 100.0));
        const double change = round2(newPrice - product.sellingPrice);
        const char* changeColour = change >= 0.0 ? Color::GREEN : Color::RED;

        preview.rows.push_back({
            Cell{ product.grade, Color::WHITE, "", false },
            Cell{ product.name, Color::CYAN, "", false },
            Cell{ product.sellingPrice > 0.0 ? formatMoney(product.sellingPrice) : "Not set",
                  Color::YELLOW, "", true },
            Cell{ newPrice > 0.0 ? formatMoney(newPrice) : "Not set",
                  Color::CYAN, "", true },
            Cell{ formatMoney(change), changeColour, "", true }
        });
    }

    drawTable(preview);

    if (!confirm("\nApply this selling price change?"))
    {
        cout << Color::paint("\nPrice change cancelled.", Color::YELLOW) << "\n";
        return;
    }

    // Keep a backup so a file failure can restore every price
    const vector<Product> backup = products;

    for (size_t i = 0; i < products.size(); ++i)
    {
        if (targetIndex != -1 && static_cast<int>(i) != targetIndex)
        {
            continue;
        }

        products[i].sellingPrice =
            round2(products[i].sellingPrice * (1.0 + percent / 100.0));
    }

    if (!saveProducts(products))
    {
        products = backup;
        cout << Color::paint("\nCould not save Data/inventory_prices.txt. No prices were changed.",
                             Color::RED) << "\n";
        return;
    }

    ostringstream description;
    description << (targetIndex != -1
                        ? "Grade " + products[targetIndex].grade + " ; "
                        : "All products ; ")
                << "selling prices adjusted by " << fixed << setprecision(2)
                << percent << "%";

    appendTransaction("PRICE_UPDATE",
                      targetIndex != -1 ? products[targetIndex].grade : "ALL",
                      description.str());

    cout << "\n" << Color::paint("Selling prices updated successfully!",
                                 Color::GREEN, Color::BOLD) << "\n";

    displayProductTable(products, inventory, "UPDATED PRODUCT CATALOG");
}

void renameProduct(vector<Product>& products, const vector<Stock>& inventory)
{
    if (products.empty())
    {
        cout << Color::paint("\nNo products available. Load stock first.",
                             Color::YELLOW) << "\n";
        return;
    }

    displayProductTable(products, inventory, "PRODUCT CATALOG");

    const string grade = normalizeGrade(readText("\nEnter Grade: ", false));
    const int index = findProductIndex(products, grade);

    if (index == -1)
    {
        cout << Color::paint("\nProduct not found in the catalog!", Color::RED) << "\n";
        return;
    }

    Product& product = products[index];

    cout << "\n" << Color::paint("Current name: ", Color::WHITE)
         << Color::paint(product.name, Color::CYAN) << "\n";

    string newName = sanitizeText(readText("Enter new product name: ", false));

    if (newName.empty())
    {
        cout << Color::paint("\nName cannot be empty!", Color::RED) << "\n";
        return;
    }

    const string oldName = product.name;
    product.name = newName;

    if (!saveProducts(products))
    {
        product.name = oldName;
        cout << Color::paint("\nCould not save Data/inventory_prices.txt. Name reverted.",
                             Color::RED) << "\n";
        return;
    }

    appendTransaction("PRODUCT_UPDATE", product.grade,
                      "Grade " + product.grade + " renamed from " +
                          oldName + " to " + newName);

    cout << "\n" << Color::paint("Product renamed successfully!", Color::GREEN, Color::BOLD) << "\n";
    printValue("Product: ", newName + " (" + product.grade + ")");
}

void managePricesMenu(vector<Product>& products, const vector<Stock>& inventory)
{
    while (true)
    {
        drawOptionsBox("MANAGE PRODUCT SELLING PRICES",
                       { "View Product Catalog",
                         "Set Purchase Price",
                         "Set Selling Price",
                         "Increase / Decrease Selling Prices",
                         "Rename Product",
                         "Back to Main Menu" });

        const int choice = readInt("\nEnter your choice: ");

        switch (choice)
        {
            case 1:
                displayProductTable(products, inventory, "PRODUCT CATALOG & PROFIT MARGINS");

                if (!products.empty())
                {
                    cout << "\n" << Color::paint(
                        "Margin = selling price - purchase price, calculated per unit.",
                        Color::GREY) << "\n";
                }
                break;

            case 2:
                editProductPrice(products, inventory, true);
                break;

            case 3:
                editProductPrice(products, inventory, false);
                break;

            case 4:
                adjustSellingPrices(products, inventory);
                break;

            case 5:
                renameProduct(products, inventory);
                break;

            case 6:
                return;

            default:
                cout << Color::paint("\nInvalid choice!", Color::RED) << "\n";
        }
    }
}

// ==================================================
//              PROFIT & LOSS ENGINE
// ==================================================

struct Totals
{
    int invoices = 0;
    long long quantity = 0;
    double revenue = 0.0;
    double cost = 0.0;

    double net() const
    {
        return revenue - cost;
    }
};

struct ProductStats
{
    string grade;
    string name;
    Totals totals;
    double profitOnly = 0.0;
    double lossOnly = 0.0;
};

struct Summary
{
    Totals totals;
    map<string, ProductStats> products;
    double profitOnly = 0.0;
    double lossOnly = 0.0;
};

void addSaleToTotals(Totals& totals, const Sale& sale)
{
    ++totals.invoices;
    totals.quantity += sale.quantity;
    totals.revenue += sale.revenue;
    totals.cost += sale.cost;
}

Summary buildSummary(const vector<Sale>& sales, time_t start, time_t end)
{
    Summary summary;

    for (const Sale& sale : sales)
    {
        if (sale.timestamp < start || sale.timestamp >= end)
        {
            continue;
        }

        addSaleToTotals(summary.totals, sale);

        ProductStats& product = summary.products[sale.grade];
        product.grade = sale.grade;
        product.name = sale.product;
        addSaleToTotals(product.totals, sale);

        if (sale.profit > 0.004)
        {
            summary.profitOnly += sale.profit;
            product.profitOnly += sale.profit;
        }
        else if (sale.profit < -0.004)
        {
            summary.lossOnly += -sale.profit;
            product.lossOnly += -sale.profit;
        }
    }

    return summary;
}

struct ReportPeriod
{
    string title;
    string rangeText;
    string trendMode;   // "day", "month", "year" or empty
    time_t start = 0;
    time_t end = 0;
};

ReportPeriod makeDailyPeriod()
{
    const time_t now = time(nullptr);
    const time_t today = startOfDay(now);

    ReportPeriod period;
    period.title = "TODAY - " + formatDateLabel(now);
    period.rangeText = formatDateLabel(now);
    period.trendMode = "";
    period.start = today;
    period.end = addDays(today, 1);
    return period;
}

ReportPeriod makeWeeklyPeriod()
{
    const time_t now = time(nullptr);
    const time_t today = startOfDay(now);
    const time_t start = addDays(today, -6);

    ReportPeriod period;
    period.title = "LAST 7 DAYS";
    period.rangeText = formatDateLabel(start) + " to " + formatDateLabel(today);
    period.trendMode = "day";
    period.start = start;
    period.end = addDays(today, 1);
    return period;
}

ReportPeriod makeMonthlyPeriod()
{
    const time_t now = time(nullptr);
    const time_t today = startOfDay(now);

    ReportPeriod period;
    period.title = "THIS MONTH - " + formatMonthLabel(now);
    period.rangeText = formatDateLabel(startOfMonth(now)) + " to " +
                       formatDateLabel(today);
    period.trendMode = "day";
    period.start = startOfMonth(now);
    period.end = addDays(today, 1);
    return period;
}

ReportPeriod makeYearlyPeriod()
{
    const time_t now = time(nullptr);
    const time_t today = startOfDay(now);
    const time_t start = startOfYear(now);

    ReportPeriod period;
    period.title = "THIS YEAR - " + yearKey(now);
    period.rangeText = formatDateLabel(start) + " to " + formatDateLabel(today);
    period.trendMode = "month";
    period.start = start;
    period.end = addDays(today, 1);
    return period;
}

ReportPeriod makeFiveYearPeriod()
{
    const time_t now = time(nullptr);
    const time_t today = startOfDay(now);
    const time_t start = startOfYearYearsAgo(now, 4);

    ReportPeriod period;
    period.title = "LAST 5 YEARS (" + yearKey(start) + " - " + yearKey(now) + ")";
    period.rangeText = formatDateLabel(start) + " to " + formatDateLabel(today);
    period.trendMode = "year";
    period.start = start;
    period.end = addDays(today, 1);
    return period;
}

ReportPeriod makeLifetimePeriod(const vector<Sale>& sales)
{
    const time_t now = time(nullptr);
    const time_t today = startOfDay(now);

    time_t earliest = today;
    bool found = false;

    for (const Sale& sale : sales)
    {
        if (!found || sale.timestamp < earliest)
        {
            earliest = sale.timestamp;
            found = true;
        }
    }

    ReportPeriod period;
    period.title = found
                       ? "LIFETIME - SINCE " + formatDateLabel(earliest)
                       : "LIFETIME";
    period.rangeText = found
                           ? formatDateLabel(earliest) + " to " + formatDateLabel(today)
                           : "No sales recorded yet";
    period.trendMode = "year";
    period.start = found ? startOfDay(earliest) : today;
    period.end = addDays(today, 1);
    return period;
}

// Show the best and worst products inside one report
void showProductPerformance(const Summary& summary)
{
    if (summary.products.empty())
    {
        return;
    }

    vector<ProductStats> stats;

    for (const auto& entry : summary.products)
    {
        stats.push_back(entry.second);
    }

    // Best performers first
    vector<ProductStats> best = stats;
    sort(best.begin(), best.end(),
         [](const ProductStats& a, const ProductStats& b)
         {
             if (fabs(a.totals.net() - b.totals.net()) > 0.004)
             {
                 return a.totals.net() > b.totals.net();
             }

             return a.totals.revenue > b.totals.revenue;
         });

    if (best.size() > 5)
    {
        best.resize(5);
    }

    Table bestTable;
    bestTable.title = "BEST-PERFORMING PRODUCTS";
    bestTable.headers = { "PRODUCT", "GRADE", "QTY SOLD", "REVENUE", "NET P/L", "MARGIN" };
    bestTable.emptyMessage = "No product sales in this period.";

    for (const ProductStats& product : best)
    {
        const double net = product.totals.net();
        const char* netColour = net >= 0.0 ? Color::GREEN : Color::RED;

        bestTable.rows.push_back({
            Cell{ product.name, Color::CYAN, "", false },
            Cell{ product.grade, Color::WHITE, "", false },
            Cell{ to_string(product.totals.quantity), Color::WHITE, "", true },
            Cell{ formatMoney(product.totals.revenue), Color::CYAN, "", true },
            Cell{ formatMoney(net), netColour, Color::BOLD, true },
            Cell{ formatMargin(net, product.totals.cost), netColour, "", true }
        });
    }

    drawTable(bestTable);

    // Products that had at least one loss-making sale
    vector<ProductStats> worst;

    for (const ProductStats& product : stats)
    {
        if (product.lossOnly > 0.004)
        {
            worst.push_back(product);
        }
    }

    sort(worst.begin(), worst.end(),
         [](const ProductStats& a, const ProductStats& b)
         {
             return a.lossOnly > b.lossOnly;
         });

    if (worst.size() > 5)
    {
        worst.resize(5);
    }

    if (worst.empty())
    {
        cout << "\n" << Color::paint(
            "No loss-making products in this period. Every sale was profitable.",
            Color::GREEN, Color::BOLD) << "\n";
        return;
    }

    Table worstTable;
    worstTable.title = "HIGHEST LOSS-MAKING PRODUCTS";
    worstTable.headers = { "PRODUCT", "GRADE", "QTY SOLD", "REVENUE", "LOSS INCURRED", "NET P/L" };

    for (const ProductStats& product : worst)
    {
        const double net = product.totals.net();
        const char* netColour = net >= 0.0 ? Color::GREEN : Color::RED;

        worstTable.rows.push_back({
            Cell{ product.name, Color::CYAN, "", false },
            Cell{ product.grade, Color::WHITE, "", false },
            Cell{ to_string(product.totals.quantity), Color::WHITE, "", true },
            Cell{ formatMoney(product.totals.revenue), Color::CYAN, "", true },
            Cell{ formatMoney(product.lossOnly), Color::RED, Color::BOLD, true },
            Cell{ formatMoney(net), netColour, Color::BOLD, true }
        });
    }

    drawTable(worstTable);
}

// Show a day / month / year trend inside a report
void showTrend(const vector<Sale>& sales, const ReportPeriod& period)
{
    if (period.trendMode.empty())
    {
        return;
    }

    map<string, Totals> buckets;
    map<string, string> labels;

    for (const Sale& sale : sales)
    {
        if (sale.timestamp < period.start || sale.timestamp >= period.end)
        {
            continue;
        }

        string key;
        string label;

        if (period.trendMode == "day")
        {
            key = dateKey(sale.timestamp);
            label = formatDateLabel(sale.timestamp);
        }
        else if (period.trendMode == "month")
        {
            key = monthKey(sale.timestamp);
            label = formatMonthLabel(sale.timestamp);
        }
        else
        {
            key = yearKey(sale.timestamp);
            label = key;
        }

        addSaleToTotals(buckets[key], sale);
        labels[key] = label;
    }

    // A single bucket is already shown in the main summary.
    if (buckets.size() < 2)
    {
        return;
    }

    Table table;
    table.title = "PERIOD TREND";
    table.headers = { "PERIOD", "INVOICES", "QTY", "REVENUE", "COST", "NET P/L" };

    for (const auto& entry : buckets)
    {
        const Totals& totals = entry.second;
        const double net = totals.net();
        const char* netColour = net >= 0.0 ? Color::GREEN : Color::RED;

        table.rows.push_back({
            Cell{ labels[entry.first], Color::WHITE, "", false },
            Cell{ to_string(totals.invoices), Color::WHITE, "", true },
            Cell{ to_string(totals.quantity), Color::WHITE, "", true },
            Cell{ formatMoney(totals.revenue), Color::CYAN, "", true },
            Cell{ formatMoney(totals.cost), Color::YELLOW, "", true },
            Cell{ formatMoney(net), netColour, Color::BOLD, true }
        });
    }

    drawTable(table);
}

// Display one profit & loss report
void showReport(const vector<Sale>& sales, const ReportPeriod& period)
{
    const Summary summary = buildSummary(sales, period.start, period.end);

    Table table;
    table.title = "PROFIT & LOSS REPORT";
    table.headers = { "METRIC", "VALUE" };

    table.rows.push_back({
        Cell{ "Report Period", Color::WHITE, Color::BOLD },
        Cell{ period.title, Color::CYAN, Color::BOLD }
    });

    table.rows.push_back({
        Cell{ "Date Range", Color::WHITE },
        Cell{ period.rangeText, Color::WHITE }
    });

    if (summary.totals.invoices == 0)
    {
        table.rows.push_back({
            Cell{ "Result", Color::WHITE },
            Cell{ "No sales recorded in this period.", Color::YELLOW, Color::BOLD }
        });

        drawTable(table);
        return;
    }

    const Totals& totals = summary.totals;
    const double net = totals.net();
    const char* netColour = net >= 0.0 ? Color::GREEN : Color::RED;

    table.rows.push_back({
        Cell{ "Total Invoices", Color::WHITE },
        Cell{ to_string(totals.invoices), Color::WHITE, "", true }
    });

    table.rows.push_back({
        Cell{ "Total Quantity Sold", Color::WHITE },
        Cell{ to_string(totals.quantity), Color::WHITE, "", true }
    });

    table.rows.push_back({
        Cell{ "Total Purchase Cost", Color::WHITE },
        Cell{ formatMoney(totals.cost), Color::YELLOW, "", true }
    });

    table.rows.push_back({
        Cell{ "Total Sales Revenue", Color::WHITE },
        Cell{ formatMoney(totals.revenue), Color::CYAN, "", true }
    });

    table.rows.push_back({
        Cell{ "Total Profit", Color::WHITE },
        Cell{ formatMoney(summary.profitOnly), Color::GREEN, "", true }
    });

    table.rows.push_back({
        Cell{ "Total Loss", Color::WHITE },
        Cell{ formatMoney(summary.lossOnly), Color::RED, "", true }
    });

    table.rows.push_back({
        Cell{ "NET PROFIT / LOSS", Color::WHITE, Color::BOLD },
        Cell{ formatMoney(net), netColour, Color::BOLD, true }
    });

    table.rows.push_back({
        Cell{ "Overall Profit Margin", Color::WHITE },
        Cell{ formatMargin(net, totals.cost), netColour, "", true }
    });

    drawTable(table);

    cout << "\n" << Color::paint(
        "Note: Total Purchase Cost is the cost of the goods sold in this period (COGS).",
        Color::GREY) << "\n";

    showProductPerformance(summary);
    showTrend(sales, period);
}

void compareAllPeriods(const vector<Sale>& sales)
{
    vector<ReportPeriod> periods = {
        makeDailyPeriod(),
        makeWeeklyPeriod(),
        makeMonthlyPeriod(),
        makeYearlyPeriod(),
        makeFiveYearPeriod(),
        makeLifetimePeriod(sales)
    };

    Table table;
    table.title = "BUSINESS PERFORMANCE - ALL PERIODS";
    table.headers = { "PERIOD", "INVOICES", "QTY", "REVENUE", "COST", "NET P/L" };

    for (const ReportPeriod& period : periods)
    {
        const Summary summary = buildSummary(sales, period.start, period.end);
        const double net = summary.totals.net();
        const char* netColour = net >= 0.0 ? Color::GREEN : Color::RED;

        table.rows.push_back({
            Cell{ period.title, Color::WHITE, "", false },
            Cell{ to_string(summary.totals.invoices), Color::WHITE, "", true },
            Cell{ to_string(summary.totals.quantity), Color::WHITE, "", true },
            Cell{ formatMoney(summary.totals.revenue), Color::CYAN, "", true },
            Cell{ formatMoney(summary.totals.cost), Color::YELLOW, "", true },
            Cell{ formatMoney(net), netColour, Color::BOLD, true }
        });
    }

    drawTable(table);
}

void showReportsMenu(const vector<Sale>& sales)
{
    while (true)
    {
        drawOptionsBox("PROFIT & LOSS REPORTS",
                       { "Daily Report (Today)",
                         "Weekly Report (Last 7 Days)",
                         "Monthly Report (This Month)",
                         "Yearly Report (This Year)",
                         "Last 5 Years",
                         "Lifetime Report (Since Business Start)",
                         "Custom Date Range",
                         "Compare All Periods",
                         "Back to Main Menu" });

        const int choice = readInt("\nEnter your choice: ");

        switch (choice)
        {
            case 1:
                showReport(sales, makeDailyPeriod());
                break;

            case 2:
                showReport(sales, makeWeeklyPeriod());
                break;

            case 3:
                showReport(sales, makeMonthlyPeriod());
                break;

            case 4:
                showReport(sales, makeYearlyPeriod());
                break;

            case 5:
                showReport(sales, makeFiveYearPeriod());
                break;

            case 6:
                showReport(sales, makeLifetimePeriod(sales));
                break;

            case 7:
            {
                const time_t today = startOfDay(time(nullptr));
                const time_t start = readDate(
                    "\nEnter start date (YYYY-MM-DD, blank = today): ", today, true);
                const time_t end = readDate(
                    "Enter end date (YYYY-MM-DD, blank = today): ", today, true);

                if (start > end)
                {
                    cout << Color::paint("\nStart date cannot be after the end date.",
                                         Color::RED) << "\n";
                    break;
                }

                ReportPeriod period;
                period.title = "CUSTOM RANGE";
                period.rangeText = formatDateLabel(start) + " to " + formatDateLabel(end);
                period.start = start;
                period.end = addDays(end, 1);

                const long long days = static_cast<long long>((end - start) / 86400) + 1;

                if (days > 730)
                {
                    period.trendMode = "year";
                }
                else if (days > 62)
                {
                    period.trendMode = "month";
                }
                else
                {
                    period.trendMode = "day";
                }

                showReport(sales, period);
                break;
            }

            case 8:
                compareAllPeriods(sales);
                break;

            case 9:
                return;

            default:
                cout << Color::paint("\nInvalid choice!", Color::RED) << "\n";
        }
    }
}

// ==================================================
//                  SALES HISTORY
// ==================================================

void displaySalesTable(const vector<Sale>& sales, const string& title)
{
    Table table;
    table.title = title;
    table.headers = { "INVOICE", "DATE & TIME", "LOT", "PRODUCT", "QTY", "BUY/UNIT", "SELL/UNIT", "REVENUE", "P/L" };
    table.emptyMessage = "No sales match this view.";

    for (const Sale& sale : sales)
    {
        const char* profitColour = sale.profit >= 0.0 ? Color::GREEN : Color::RED;
        const string dateText =
            sale.dateTime.size() >= 16 ? sale.dateTime.substr(0, 16) : sale.dateTime;

        table.rows.push_back({
            Cell{ sale.invoice, Color::WHITE, "", false },
            Cell{ dateText, Color::GREY, "", false },
            Cell{ to_string(sale.lotID), Color::WHITE, "", true },
            Cell{ sale.product + " (" + sale.grade + ")", Color::CYAN, "", false },
            Cell{ to_string(sale.quantity), Color::WHITE, "", true },
            Cell{ formatMoney(sale.purchasePrice), Color::YELLOW, "", true },
            Cell{ formatMoney(sale.sellingPrice), Color::CYAN, "", true },
            Cell{ formatMoney(sale.revenue), Color::WHITE, "", true },
            Cell{ formatMoney(sale.profit), profitColour, Color::BOLD, true }
        });
    }

    drawTable(table);
}

void paginateSales(const vector<Sale>& ordered, const string& title)
{
    if (ordered.empty())
    {
        cout << Color::paint("\nNo sales found for this view.", Color::YELLOW) << "\n";
        return;
    }

    const size_t pageSize = 8;
    const size_t pageCount = (ordered.size() + pageSize - 1) / pageSize;
    size_t page = 0;

    // Totals for the complete filtered view (not just the visible page)
    Totals viewTotals;

    for (const Sale& sale : ordered)
    {
        addSaleToTotals(viewTotals, sale);
    }

    const double viewNet = viewTotals.net();

    cout << "\n" << Color::paint("View total: ", Color::GREY, Color::BOLD)
         << Color::paint(to_string(viewTotals.invoices) + " invoice(s)", Color::WHITE)
         << Color::paint("  |  ", Color::GREY)
         << Color::paint("Qty " + to_string(viewTotals.quantity), Color::WHITE)
         << Color::paint("  |  ", Color::GREY)
         << Color::paint("Revenue " + formatMoney(viewTotals.revenue), Color::CYAN)
         << Color::paint("  |  ", Color::GREY)
         << Color::paint("Net " + formatMoney(viewNet),
                         viewNet >= 0.0 ? Color::GREEN : Color::RED,
                         Color::BOLD)
         << "\n";

    while (true)
    {
        const size_t begin = page * pageSize;
        const size_t end = min(ordered.size(), begin + pageSize);

        vector<Sale> pageSales(ordered.begin() + static_cast<ptrdiff_t>(begin),
                               ordered.begin() + static_cast<ptrdiff_t>(end));

        displaySalesTable(pageSales,
                          title + " (PAGE " + to_string(page + 1) +
                              " OF " + to_string(pageCount) + ")");

        cout << "\n" << Color::paint(
            "Showing invoices " + to_string(begin + 1) + " - " +
                to_string(end) + " of " + to_string(ordered.size()),
            Color::GREY) << "\n";

        if (end >= ordered.size())
        {
            return;
        }

        cout << Color::paint("\nPress Enter for the next page, or type Q to return: ",
                             Color::CYAN, Color::BOLD);

        const string input = trim(readLineRaw());

        if (!input.empty() &&
            toupper(static_cast<unsigned char>(input[0])) == 'Q')
        {
            return;
        }

        ++page;
    }
}

void showAllSales(const vector<Sale>& sales)
{
    if (sales.empty())
    {
        cout << Color::paint("\nNo sales have been recorded yet.", Color::YELLOW) << "\n";
        return;
    }

    vector<Sale> newestFirst(sales.rbegin(), sales.rend());
    paginateSales(newestFirst, "ALL SALES - NEWEST FIRST");
}

void filterSalesByDate(const vector<Sale>& sales)
{
    const time_t today = startOfDay(time(nullptr));
    const time_t start = readDate(
        "\nEnter start date (YYYY-MM-DD, blank = today): ", today, true);
    const time_t end = readDate(
        "Enter end date (YYYY-MM-DD, blank = today): ", today, true);

    if (start > end)
    {
        cout << Color::paint("\nStart date cannot be after the end date.",
                             Color::RED) << "\n";
        return;
    }

    const time_t endExclusive = addDays(end, 1);
    vector<Sale> matches;

    for (const Sale& sale : sales)
    {
        if (sale.timestamp >= start && sale.timestamp < endExclusive)
        {
            matches.push_back(sale);
        }
    }

    cout << "\n";
    printValue("Matching invoices: ", to_string(matches.size()));

    vector<Sale> newestFirst(matches.rbegin(), matches.rend());
    paginateSales(newestFirst,
                  "SALES FROM " + formatDateLabel(start) + " TO " + formatDateLabel(end));
}

void filterSalesByLot(const vector<Sale>& sales)
{
    const int lotID = readInt("\nEnter Lot ID: ");
    vector<Sale> matches;

    for (const Sale& sale : sales)
    {
        if (sale.lotID == lotID)
        {
            matches.push_back(sale);
        }
    }

    cout << "\n";
    printValue("Matching invoices: ", to_string(matches.size()));

    vector<Sale> newestFirst(matches.rbegin(), matches.rend());
    paginateSales(newestFirst, "SALES FOR LOT " + to_string(lotID));
}

bool containsIgnoreCase(const string& text, const string& pattern)
{
    string haystack = text;
    string needle = pattern;

    for (char& ch : haystack)
    {
        ch = toupper(static_cast<unsigned char>(ch));
    }

    for (char& ch : needle)
    {
        ch = toupper(static_cast<unsigned char>(ch));
    }

    return haystack.find(needle) != string::npos;
}

void filterSalesByProduct(const vector<Sale>& sales)
{
    const string query = readText("\nEnter product name or grade: ", false);
    const string gradeQuery = normalizeGrade(query);

    // If the text exactly matches a grade used in the history, treat it as
    // a grade filter. Otherwise search the product name and grade text.
    bool gradeExists = false;

    for (const Sale& sale : sales)
    {
        if (sale.grade == gradeQuery)
        {
            gradeExists = true;
            break;
        }
    }

    vector<Sale> matches;

    for (const Sale& sale : sales)
    {
        const bool match = gradeExists
                               ? sale.grade == gradeQuery
                               : containsIgnoreCase(sale.product, query) ||
                                     containsIgnoreCase(sale.grade, query);

        if (match)
        {
            matches.push_back(sale);
        }
    }

    cout << "\n";
    printValue("Matching invoices: ", to_string(matches.size()));

    vector<Sale> newestFirst(matches.rbegin(), matches.rend());
    paginateSales(newestFirst, "SALES FOR '" + query + "'");
}

void showSaleDetails(const vector<Sale>& sales)
{
    string input = trim(readText(
        "\nEnter invoice number (for example SLS-0001): ", false));

    string invoice = normalizeGrade(input);
    string suffix = invoice;

    if (invoice.rfind("SLS-", 0) == 0)
    {
        suffix = invoice.substr(4);
    }

    int number = 0;

    if (parseIntValue(suffix, number))
    {
        ostringstream formatted;
        formatted << "SLS-" << setw(4) << setfill('0') << number;
        invoice = formatted.str();
    }
    else
    {
        invoice = "SLS-" + suffix;
    }

    const Sale* found = nullptr;

    for (const Sale& sale : sales)
    {
        if (normalizeGrade(sale.invoice) == invoice)
        {
            found = &sale;
            break;
        }
    }

    if (found == nullptr)
    {
        cout << Color::paint("\nInvoice not found!", Color::RED) << "\n";
        return;
    }

    const Sale& sale = *found;
    const double perUnit = round2(sale.sellingPrice - sale.purchasePrice);
    const char* profitColour = sale.profit >= 0.0 ? Color::GREEN : Color::RED;

    Table table;
    table.title = "INVOICE DETAILS - " + sale.invoice;
    table.headers = { "FIELD", "DETAILS" };
    table.rows = {
        { Cell{ "Invoice", Color::WHITE }, Cell{ sale.invoice, Color::GREEN, Color::BOLD } },
        { Cell{ "Date & Time", Color::WHITE }, Cell{ sale.dateTime, Color::WHITE } },
        { Cell{ "Lot ID", Color::WHITE }, Cell{ to_string(sale.lotID), Color::WHITE, "", true } },
        { Cell{ "Product", Color::WHITE }, Cell{ sale.product + " (" + sale.grade + ")", Color::CYAN } },
        { Cell{ "Quantity Sold", Color::WHITE }, Cell{ to_string(sale.quantity), Color::YELLOW, Color::BOLD, true } },
        { Cell{ "Purchase Price / Unit", Color::WHITE }, Cell{ formatMoney(sale.purchasePrice), Color::YELLOW, "", true } },
        { Cell{ "Selling Price / Unit", Color::WHITE }, Cell{ formatMoney(sale.sellingPrice), Color::CYAN, "", true } },
        { Cell{ "Total Purchase Cost", Color::WHITE }, Cell{ formatMoney(sale.cost), Color::YELLOW, "", true } },
        { Cell{ "Total Sales Revenue", Color::WHITE }, Cell{ formatMoney(sale.revenue), Color::CYAN, "", true } },
        { Cell{ "Profit / Loss per Unit", Color::WHITE }, Cell{ formatMoney(perUnit), profitColour, Color::BOLD, true } },
        { Cell{ "Total Profit / Loss", Color::WHITE }, Cell{ formatMoney(sale.profit), profitColour, Color::BOLD, true } }
    };

    drawTable(table);
}

// Shorten long text for compact tables without splitting UTF-8 characters
string shortenText(const string& text, int limit)
{
    if (visibleLength(text) <= limit)
    {
        return text;
    }

    string shortened;
    int count = 0;

    for (size_t i = 0; i < text.size() && count < limit - 3; )
    {
        const unsigned char ch = static_cast<unsigned char>(text[i]);
        size_t length = 1;

        if ((ch & 0xE0) == 0xC0)
        {
            length = 2;
        }
        else if ((ch & 0xF0) == 0xE0)
        {
            length = 3;
        }
        else if ((ch & 0xF8) == 0xF0)
        {
            length = 4;
        }

        if (i + length > text.size())
        {
            break;
        }

        shortened += text.substr(i, length);
        i += length;
        ++count;
    }

    return shortened + "...";
}

void showTransactionLog()
{
    ifstream file(TRANSACTIONS_FILE);

    if (!file)
    {
        cout << Color::paint("\nNo Data/transactions.txt found yet.", Color::YELLOW) << "\n";
        return;
    }

    struct Entry
    {
        string id;
        string dateTime;
        string type;
        string reference;
        string details;
    };

    vector<Entry> entries;
    string line;

    while (getline(file, line))
    {
        const string cleaned = trim(line);

        if (cleaned.empty() || cleaned[0] == '#')
        {
            continue;
        }

        const vector<string> fields = splitFields(cleaned, '|');

        if (fields.size() < 5)
        {
            continue;
        }

        entries.push_back(Entry{
            trim(fields[0]),
            trim(fields[1]),
            trim(fields[2]),
            trim(fields[3]),
            trim(fields[4])
        });
    }

    file.close();

    if (entries.empty())
    {
        cout << Color::paint("\nThe transaction log is empty.", Color::YELLOW) << "\n";
        return;
    }

    const size_t pageSize = 10;
    const size_t pageCount = (entries.size() + pageSize - 1) / pageSize;
    size_t page = 0;

    while (true)
    {
        const size_t begin = page * pageSize;
        const size_t end = min(entries.size(), begin + pageSize);

        Table table;
        table.title = "TRANSACTION LOG (PAGE " + to_string(page + 1) +
                      " OF " + to_string(pageCount) + ")";
        table.headers = { "TXN ID", "DATE", "TYPE", "REFERENCE", "DETAILS" };

        for (size_t i = begin; i < end; ++i)
        {
            const Entry& entry = entries[i];
            const char* typeColour = Color::WHITE;
            string shortType = entry.type;

            if (entry.type == "SALE")
            {
                typeColour = Color::GREEN;
            }
            else if (entry.type == "PRICE_UPDATE")
            {
                typeColour = Color::YELLOW;
                shortType = "PRICE";
            }
            else if (entry.type == "PRODUCT_UPDATE" ||
                     entry.type == "PRODUCT_ADD")
            {
                typeColour = Color::CYAN;
                shortType = "PRODUCT";
            }

            const string dateText = entry.dateTime.size() >= 10
                                        ? entry.dateTime.substr(0, 10)
                                        : entry.dateTime;

            table.rows.push_back({
                Cell{ entry.id, Color::WHITE, "", false },
                Cell{ dateText, Color::GREY, "", false },
                Cell{ shortType, typeColour, Color::BOLD, false },
                Cell{ entry.reference, Color::WHITE, "", false },
                Cell{ shortenText(entry.details, 55), Color::WHITE, "", false }
            });
        }

        drawTable(table);

        if (end >= entries.size())
        {
            return;
        }

        cout << Color::paint("\nPress Enter for the next page, or type Q to return: ",
                             Color::CYAN, Color::BOLD);

        const string input = trim(readLineRaw());

        if (!input.empty() &&
            toupper(static_cast<unsigned char>(input[0])) == 'Q')
        {
            return;
        }

        ++page;
    }
}

void showSalesHistoryMenu(const vector<Sale>& sales)
{
    while (true)
    {
        drawOptionsBox("SALES HISTORY",
                       { "View All Sales",
                         "Filter by Date Range",
                         "Filter by Lot ID",
                         "Filter by Product / Grade",
                         "View Invoice Details",
                         "View Transaction Log",
                         "Back to Main Menu" });

        const int choice = readInt("\nEnter your choice: ");

        switch (choice)
        {
            case 1:
                showAllSales(sales);
                break;

            case 2:
                filterSalesByDate(sales);
                break;

            case 3:
                filterSalesByLot(sales);
                break;

            case 4:
                filterSalesByProduct(sales);
                break;

            case 5:
                showSaleDetails(sales);
                break;

            case 6:
                showTransactionLog();
                break;

            case 7:
                return;

            default:
                cout << Color::paint("\nInvalid choice!", Color::RED) << "\n";
        }
    }
}

// ==================================================
//                    MAIN FUNCTION
// ==================================================

// A compact performance line shown under the main menu
void showTodaySnapshot(const vector<Sale>& sales)
{
    const ReportPeriod period = makeDailyPeriod();
    const Summary summary = buildSummary(sales, period.start, period.end);
    const Totals& totals = summary.totals;

    cout << "\n" << Color::paint("TODAY: ", Color::GREY, Color::BOLD);

    if (totals.invoices == 0)
    {
        cout << Color::paint("No sales recorded yet.", Color::GREY) << "\n";
        return;
    }

    const double net = totals.net();

    cout << Color::paint(to_string(totals.invoices) + " invoice(s)", Color::WHITE)
         << Color::paint("  |  ", Color::GREY)
         << Color::paint("Qty " + to_string(totals.quantity), Color::WHITE)
         << Color::paint("  |  ", Color::GREY)
         << Color::paint("Revenue " + formatMoney(totals.revenue), Color::CYAN)
         << Color::paint("  |  ", Color::GREY)
         << Color::paint("Net " + formatMoney(net),
                         net >= 0.0 ? Color::GREEN : Color::RED,
                         Color::BOLD)
         << "\n";
}

void showMenu()
{
    drawOptionsBox("INVENTORY & BUSINESS MANAGEMENT",
                   { "Display Available Stock",
                     "Track Stock by Lot ID / Grade",
                     "Dispatch Stock",
                     "Identify Low Stock Lots",
                     "Sort Stock by Quantity / Priority",
                     "Manage Product Selling Prices",
                     "View Profit and Loss Reports",
                     "View Sales History",
                     "Exit" });
}

int main()
{
    configureDataPaths();
    ensureDataFolder();

#ifdef _WIN32
    // Make sure the ₹ symbol is printed correctly.
    SetConsoleOutputCP(CP_UTF8);
#endif

    Color::enable();

    cout << "\n"
         << Color::paint("  AGRI INVENTORY & BUSINESS MANAGEMENT SYSTEM  ",
                         Color::CYAN, Color::BOLD)
         << "\n\n";

    cout << "Program working folder:\n"
         << Color::paint(filesystem::current_path().string(), Color::BLUE) << "\n";

    vector<Stock> inventory;
    vector<Product> products;
    vector<Sale> sales;

    // Load current stock from Data/lots.txt
    if (!loadInventory(inventory))
    {
        return 1;
    }

    // Do not load and deduct deliveries again.
    // Data/lots.txt already stores the remaining quantities.

    loadProducts(products);
    ensureProductCatalog(products, inventory);
    loadSales(sales);

    int productsWithoutPrices = 0;

    for (const Product& product : products)
    {
        if (product.purchasePrice <= 0.0 || product.sellingPrice <= 0.0)
        {
            ++productsWithoutPrices;
        }
    }

    if (productsWithoutPrices > 0)
    {
        cout << "\n" << Color::paint(
            "Price setup needed: " + to_string(productsWithoutPrices) +
                " product(s) do not have both prices yet.",
            Color::YELLOW, Color::BOLD) << "\n";
        cout << Color::paint(
            "Use option 6 to set purchase and selling prices.", Color::YELLOW) << "\n";
    }

    // Make sure the new data files exist even before the first sale.
    ensureHeader(SALES_FILE,
                 "# invoice|datetime|lot|grade|product|quantity|purchase_price|selling_price|revenue|cost|profit");
    ensureHeader(TRANSACTIONS_FILE,
                 "# txn_id|datetime|type|reference|description");
    ensureHeader(REPORTS_FILE,
                 "# datetime|event|invoice|quantity|revenue|cost|net_transaction|lifetime_revenue|lifetime_cost|lifetime_net");

    int choice;

    do
    {
        showMenu();
        showTodaySnapshot(sales);

        choice = readInt("\nSelect an option (1-9): ");

        switch (choice)
        {
            case 1:
                showInventory(inventory);
                break;

            case 2:
                trackStock(inventory);
                break;

            case 3:
                dispatchStock(inventory, products, sales);
                break;

            case 4:
                showLowStock(inventory);
                break;

            case 5:
                sortStock(inventory);
                break;

            case 6:
                managePricesMenu(products, inventory);
                break;

            case 7:
                showReportsMenu(sales);
                break;

            case 8:
                showSalesHistoryMenu(sales);
                break;

            case 9:
                cout << "\n" << Color::paint(
                    "Thank you for using the Inventory & Business Management System!",
                    Color::GREEN, Color::BOLD) << "\n";
                break;

            default:
                cout << Color::paint("\nInvalid choice! Try again.", Color::RED) << "\n";
        }

    } while (choice != 9);

    return 0;
}
