#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>
#include <system_error>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;

// ==================================================
//                  CONSTANTS
// ==================================================

const string DATA_DIR = "data";
const string LOTS_FILE = "data/lot.txt";
const string DELIVERY_FILE = "data/deliveries.txt";
const string SALES_FILE = "data/sales.txt";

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
    double costPrice = 0;   // buying cost per unit (0 = not set yet)
    double salePrice = 0;   // suggested selling price per unit (0 = not set)
};

// ==================================================
//                  INPUT HELPERS
// ==================================================

// Read integer input safely
int readInt(const string& message)
{
    int value;

    while (true)
    {
        cout << Color::paint(message, Color::CYAN, Color::BOLD);

        if (cin >> value)
        {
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

// Read decimal input safely
double readDouble(const string& message)
{
    double value;

    while (true)
    {
        cout << Color::paint(message, Color::CYAN, Color::BOLD);

        if (cin >> value)
        {
            return value;
        }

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

// ==================================================
//                  SMALL UTILITIES
// ==================================================

// Format an amount with two decimal places, e.g. 20.00
string money(double value)
{
    ostringstream output;
    output << fixed << setprecision(2) << value;
    return output.str();
}

// Format an amount with an explicit sign, e.g. +40.00 or -40.00
string signedMoney(double value)
{
    ostringstream output;
    output << fixed << setprecision(2);

    if (value > 0)
    {
        output << "+";
    }

    output << value;
    return output.str();
}

// Pick a colour for a profit/loss amount
const char* profitColour(double value)
{
    if (value > 0.000001)
    {
        return Color::GREEN;
    }

    if (value < -0.000001)
    {
        return Color::RED;
    }

    return Color::WHITE;
}

string profitLabel(double value)
{
    if (value > 0.000001)
    {
        return "PROFIT";
    }

    if (value < -0.000001)
    {
        return "LOSS";
    }

    return "BREAK EVEN";
}

// Convert grade to uppercase
string normalizeGrade(string grade)
{
    for (char& ch : grade)
    {
        ch = toupper(static_cast<unsigned char>(ch));
    }

    return grade;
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

// ==================================================
//                  TEXT FORMATTING
// ==================================================

// Count the characters a console actually prints, ignoring ANSI colour codes.
// This is what keeps every table column perfectly aligned even when the
// text inside a cell is coloured.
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
//                  STOCK TABLE
// ==================================================

// Display every stock row inside a titled box table
void displayStockTable(const vector<Stock>& stocks, const string& title)
{
    Table table;
    table.title = title;
    table.headers = { "LOT ID", "GRADE", "QUANTITY", "PRIORITY", "COST (Rs.)", "SALE (Rs.)" };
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
            Cell{ to_string(stock.dispatchPriority), priorityColour, "", true },
            Cell{ stock.costPrice > 0 ? money(stock.costPrice) : "-", Color::YELLOW, "", true },
            Cell{ stock.salePrice > 0 ? money(stock.salePrice) : "-", Color::CYAN, "", true }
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
//                   FILE HANDLING
// ==================================================

// Make sure the data directory exists before reading or writing files.
bool ensureDataFolder()
{
    error_code error;
    filesystem::create_directories(DATA_DIR, error);
    return !error;
}

// Load stock from data/lot.txt
bool loadInventory(vector<Stock>& inventory)
{
    ensureDataFolder();

    const filesystem::path lotsPath =
        filesystem::absolute(filesystem::path(LOTS_FILE));

    cout << "Reading stock file from:\n"
         << Color::paint(lotsPath.string(), Color::BLUE) << "\n";

    ifstream file(lotsPath);

    if (!file)
    {
        cout << Color::paint("Error: data/lot.txt file not found!", Color::RED) << "\n";
        return false;
    }

    string line;

    while (getline(file, line))
    {
        if (line.empty())
        {
            continue;
        }

        istringstream input(line);

        Stock stock;

        // Read all four required columns
        if (!(input >> stock.lotID
                    >> stock.grade
                    >> stock.quantity
                    >> stock.dispatchPriority))
        {
            cout << Color::paint("Invalid stock record skipped: " + line, Color::YELLOW) << "\n";
            continue;
        }

        // Optional extra columns: cost price and selling price.
        // Older data/lot.txt files contain only the four columns above.
        vector<string> priceFields;
        string extra;

        while (input >> extra)
        {
            priceFields.push_back(extra);
        }

        if (!priceFields.empty() && priceFields.size() != 2)
        {
            cout << Color::paint("Extra data found. Record skipped: " + line, Color::YELLOW) << "\n";
            continue;
        }

        if (priceFields.size() == 2)
        {
            try
            {
                stock.costPrice = stod(priceFields[0]);
                stock.salePrice = stod(priceFields[1]);
            }
            catch (...)
            {
                cout << Color::paint("Invalid price data skipped: " + line, Color::YELLOW) << "\n";
                continue;
            }
        }

        // Validate stock information
        if (stock.lotID <= 0 ||
            stock.quantity < 0 ||
            stock.dispatchPriority < 1 ||
            stock.dispatchPriority > 3 ||
            stock.costPrice < 0 ||
            stock.salePrice < 0)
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

// Save updated stock into data/lot.txt
bool saveInventory(const vector<Stock>& inventory)
{
    ensureDataFolder();

    // LOTS_FILE is relative to the program's current working directory.
    // Display the exact destination so you can open the correct data/lot.txt.
    const filesystem::path lotsPath =
        filesystem::absolute(filesystem::path(LOTS_FILE));

    cout << "\nSaving stock file to:\n"
         << Color::paint(lotsPath.string(), Color::BLUE) << "\n";

    ofstream file(lotsPath, ios::out | ios::trunc);

    if (!file.is_open())
    {
        cout << Color::paint("Error: Unable to open data/lot.txt for writing!", Color::RED) << "\n";
        cout << Color::paint("Check whether the folder is writable or the file is open elsewhere.",
                             Color::RED) << "\n";
        return false;
    }

    // Write every lot with its latest quantity, cost price and selling price.
    for (const Stock& stock : inventory)
    {
        file << stock.lotID << " "
             << stock.grade << " "
             << stock.quantity << " "
             << stock.dispatchPriority << " "
             << fixed << setprecision(2)
             << stock.costPrice << " "
             << stock.salePrice << "\n";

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
        cout << Color::paint("Error: Could not close data/lot.txt properly!", Color::RED) << "\n";
        return false;
    }

    cout << Color::paint("Stock saved successfully!", Color::GREEN, Color::BOLD) << "\n";
    return true;
}

// Append one dispatch entry to data/deliveries.txt
bool saveDispatchRecord(int lotID, int quantity)
{
    ensureDataFolder();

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

// Append one sale entry to data/sales.txt
bool saveSaleRecord(int lotID,
                    const string& grade,
                    int quantity,
                    double costPrice,
                    double salePrice)
{
    ensureDataFolder();

    ofstream file(SALES_FILE, ios::app);

    if (!file)
    {
        return false;
    }

    file << static_cast<long long>(time(nullptr)) << " "
         << lotID << " "
         << grade << " "
         << quantity << " "
         << fixed << setprecision(2)
         << costPrice << " "
         << salePrice << "\n";

    file.flush();

    const bool saved = static_cast<bool>(file);

    file.close();

    return saved;
}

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
    string grade;

    cout << "\n" << Color::paint("Enter Grade: ", Color::CYAN, Color::BOLD);
    cin >> grade;

    grade = normalizeGrade(grade);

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
//                  DISPATCH STOCK
// ==================================================

void dispatchStock(vector<Stock>& inventory)
{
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

    // Store previous quantity
    const int oldQuantity = inventory[index].quantity;

    // Update remaining stock
    inventory[index].quantity -= quantity;

    // Save updated stock into data/lot.txt
    if (!saveInventory(inventory))
    {
        // Restore old quantity if saving fails
        inventory[index].quantity = oldQuantity;

        cout << Color::paint("\nStock update failed!", Color::RED) << "\n";
        cout << Color::paint("Dispatch cancelled.", Color::RED) << "\n";
        return;
    }

    // Save dispatch history
    const bool historySaved = saveDispatchRecord(lotID, quantity);

    // Show a receipt style box for the completed dispatch
    Table receipt;
    receipt.title = "DISPATCH COMPLETED";
    receipt.headers = { "FIELD", "DETAILS" };
    receipt.rows = {
        { Cell{ "Lot ID", Color::WHITE }, Cell{ to_string(lotID), Color::GREEN, Color::BOLD } },
        { Cell{ "Dispatched Quantity", Color::WHITE }, Cell{ to_string(quantity), Color::YELLOW, Color::BOLD, true } },
        { Cell{ "Remaining Quantity", Color::WHITE }, Cell{ to_string(inventory[index].quantity), Color::CYAN, Color::BOLD, true } },
        { Cell{ "data/lot.txt", Color::WHITE }, Cell{ "Updated", Color::GREEN, Color::BOLD } },
        { Cell{ "data/deliveries.txt", Color::WHITE },
          Cell{ historySaved ? "Updated" : "Not saved",
                historySaved ? Color::GREEN : Color::YELLOW,
                Color::BOLD } }
    };

    drawTable(receipt);

    cout << "\n" << Color::paint("Stock dispatched successfully!", Color::GREEN, Color::BOLD) << "\n";

    if (!historySaved)
    {
        cout << Color::paint("Warning: Dispatch history could not be saved.", Color::YELLOW) << "\n";
    }
}

// ==================================================
//                  SELL STOCK
// ==================================================

// Sell part of a lot at whatever price you choose (cost 20 -> sell at 18 or 22).
void sellStock(vector<Stock>& inventory)
{
    const int lotID = readInt("\nEnter Lot ID to sell: ");
    const int index = findLotIndex(inventory, lotID);

    if (index == -1)
    {
        cout << Color::paint("\nLot ID not found!", Color::RED) << "\n";
        return;
    }

    Stock& stock = inventory[index];

    if (stock.quantity <= 0)
    {
        cout << Color::paint("\nNo stock left in this lot to sell!", Color::RED) << "\n";
        return;
    }

    displayStockTable({ stock }, "LOT SELECTED FOR SALE");

    cout << "\n";
    printValue("Available Quantity: ", to_string(stock.quantity));

    // Profit/loss needs a cost price. Ask for it the first time this lot is sold.
    if (stock.costPrice <= 0)
    {
        const double enteredCost = readDouble("Enter cost price per unit (Rs.): ");

        if (enteredCost <= 0)
        {
            cout << Color::paint("\nCost price must be greater than zero!", Color::RED) << "\n";
            return;
        }

        stock.costPrice = enteredCost;
    }
    else
    {
        printValue("Cost Price (Rs. per unit): ", money(stock.costPrice));
    }

    if (stock.salePrice > 0)
    {
        printValue("Suggested Selling Price (Rs. per unit): ", money(stock.salePrice));
    }

    const int quantity = readInt("Enter quantity to sell: ");

    if (quantity <= 0 || quantity > stock.quantity)
    {
        cout << Color::paint("\nInvalid quantity! Check the available stock.", Color::RED) << "\n";
        return;
    }

    const double sellingPrice = readDouble("Enter your selling price per unit (Rs.): ");

    if (sellingPrice <= 0)
    {
        cout << Color::paint("\nSelling price must be greater than zero!", Color::RED) << "\n";
        return;
    }

    // Work out the money before changing any stock
    const double totalCost = stock.costPrice * quantity;
    const double revenue = sellingPrice * quantity;
    const double profit = revenue - totalCost;
    const char* resultColour = profitColour(profit);

    // Store previous quantity so it can be restored if saving fails
    const int oldQuantity = stock.quantity;

    stock.quantity -= quantity;

    if (!saveInventory(inventory))
    {
        stock.quantity = oldQuantity;

        cout << Color::paint("\nStock update failed!", Color::RED) << "\n";
        cout << Color::paint("Sale cancelled.", Color::RED) << "\n";
        return;
    }

    const bool historySaved = saveSaleRecord(lotID, stock.grade, quantity,
                                             stock.costPrice, sellingPrice);

    Table receipt;
    receipt.title = "SALE COMPLETED";
    receipt.headers = { "FIELD", "DETAILS" };
    receipt.rows = {
        { Cell{ "Lot ID", Color::WHITE }, Cell{ to_string(lotID), Color::GREEN, Color::BOLD } },
        { Cell{ "Grade", Color::WHITE }, Cell{ stock.grade, Color::CYAN, Color::BOLD } },
        { Cell{ "Quantity Sold", Color::WHITE }, Cell{ to_string(quantity), Color::YELLOW, Color::BOLD, true } },
        { Cell{ "Cost Price / unit", Color::WHITE }, Cell{ "Rs. " + money(stock.costPrice), Color::WHITE, "", true } },
        { Cell{ "Your Selling Price / unit", Color::WHITE }, Cell{ "Rs. " + money(sellingPrice), Color::CYAN, Color::BOLD, true } },
        { Cell{ "Total Cost", Color::WHITE }, Cell{ "Rs. " + money(totalCost), Color::WHITE, "", true } },
        { Cell{ "Total Revenue", Color::WHITE }, Cell{ "Rs. " + money(revenue), Color::WHITE, "", true } },
        { Cell{ "Profit / Loss", Color::WHITE },
          Cell{ "Rs. " + signedMoney(profit) + " (" + profitLabel(profit) + ")", resultColour, Color::BOLD, true } },
        { Cell{ "Remaining Quantity", Color::WHITE }, Cell{ to_string(stock.quantity), Color::CYAN, Color::BOLD, true } },
        { Cell{ "data/lot.txt", Color::WHITE }, Cell{ "Updated", Color::GREEN, Color::BOLD } },
        { Cell{ SALES_FILE, Color::WHITE },
          Cell{ historySaved ? "Updated" : "Not saved",
                historySaved ? Color::GREEN : Color::YELLOW,
                Color::BOLD } }
    };

    drawTable(receipt);

    cout << "\n" << Color::paint("Sale recorded successfully!", Color::GREEN, Color::BOLD) << "\n";

    if (sellingPrice < stock.costPrice)
    {
        cout << Color::paint("Note: sold below cost price (loss per unit: Rs. " +
                             money(stock.costPrice - sellingPrice) + ").", Color::YELLOW) << "\n";
    }

    if (!historySaved)
    {
        cout << Color::paint("Warning: Sale history could not be saved.", Color::YELLOW) << "\n";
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
//                    MAIN FUNCTION
// ==================================================

void showMenu()
{
    drawOptionsBox("INVENTORY & STOCK MANAGEMENT",
                   { "Display Available Stock",
                     "Track Stock by Lot ID / Grade",
                     "Dispatch Stock",
                     "Identify Low Stock Lots",
                     "Sort Stock by Quantity / Priority",
                     "Sell Stock (choose your own price)",
                     "Exit" });
}

int main()
{
    Color::enable();

    cout << "Program working folder:\n"
         << Color::paint(filesystem::current_path().string(), Color::BLUE) << "\n";

    vector<Stock> inventory;

    // Load current stock from data/lot.txt
    if (!loadInventory(inventory))
    {
        return 1;
    }

    // Do not load and deduct deliveries again.
    // data/lot.txt already stores the remaining quantities.

    int choice;

    do
    {
        showMenu();

        choice = readInt("\nSelect an option (1-7): ");

        switch (choice)
        {
            case 1:
                showInventory(inventory);
                break;

            case 2:
                trackStock(inventory);
                break;

            case 3:
                dispatchStock(inventory);
                break;

            case 4:
                showLowStock(inventory);
                break;

            case 5:
                sortStock(inventory);
                break;

            case 6:
                sellStock(inventory);
                break;

            case 7:
                cout << "\n" << Color::paint("Thank you for using Inventory Management System!",
                                             Color::GREEN, Color::BOLD) << "\n";
                break;

            default:
                cout << Color::paint("\nInvalid choice! Try again.", Color::RED) << "\n";
        }

    } while (choice != 7);

    return 0;
}
