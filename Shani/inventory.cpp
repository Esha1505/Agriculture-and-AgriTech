#include <algorithm>
#include <cctype>
#include <cstdlib>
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

const string LOTS_FILE = "Data/lots.txt";
const string DELIVERY_FILE = "Data/deliveries.txt";

// Minimum column widths used by every stock table.
constexpr int MIN_LOT_ID_WIDTH = 12;
constexpr int MIN_GRADE_WIDTH = 12;
constexpr int MIN_QUANTITY_WIDTH = 15;
constexpr int MIN_PRIORITY_WIDTH = 15;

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

        cout << Color::paint("Invalid input! Enter a number.", Color::RED) << "\n";

        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
    }
}

// ==================================================
//                  SMALL UTILITIES
// ==================================================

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

// Pad text on the right so it fills the column
string padRight(const string& text, int width)
{
    if (static_cast<int>(text.size()) >= width)
    {
        return text;
    }

    return text + string(width - text.size(), ' ');
}

// Pad text on the left so it fills the column
string padLeft(const string& text, int width)
{
    if (static_cast<int>(text.size()) >= width)
    {
        return text;
    }

    return string(width - text.size(), ' ') + text;
}

// Print a banner style heading such as "===== TITLE ====="
void printSectionTitle(const string& title)
{
    cout << "\n" << Color::paint(title, Color::MAGENTA, Color::BOLD) << "\n";
}

// Print a label and a highlighted value on one line
void printValue(const string& label, const string& value)
{
    cout << label << Color::paint(value, Color::GREEN, Color::BOLD) << "\n";
}

// ==================================================
//                  TABLE FORMATTING
// ==================================================

// Column widths shared by a single table
struct ColumnWidths
{
    int lotID = MIN_LOT_ID_WIDTH;
    int grade = MIN_GRADE_WIDTH;
    int quantity = MIN_QUANTITY_WIDTH;
    int priority = MIN_PRIORITY_WIDTH;

    int totalWidth() const
    {
        return lotID + grade + quantity + priority;
    }
};

// Grow the default columns so no value can overflow its column
ColumnWidths measureColumns(const vector<Stock>& stocks)
{
    ColumnWidths widths;

    for (const Stock& stock : stocks)
    {
        const int lotIDWidth =
            static_cast<int>(to_string(stock.lotID).size()) + 2;
        const int gradeWidth =
            static_cast<int>(stock.grade.size()) + 2;
        const int quantityWidth =
            static_cast<int>(to_string(stock.quantity).size()) + 2;
        const int priorityWidth =
            static_cast<int>(to_string(stock.dispatchPriority).size()) + 2;

        widths.lotID = max(widths.lotID, lotIDWidth);
        widths.grade = max(widths.grade, gradeWidth);
        widths.quantity = max(widths.quantity, quantityWidth);
        widths.priority = max(widths.priority, priorityWidth);
    }

    return widths;
}

// Display table heading
void displayHeader(const ColumnWidths& widths)
{
    cout << "\n";

    cout << Color::paint(
                padRight("LOT ID", widths.lotID) +
                padRight("GRADE", widths.grade) +
                padLeft("QUANTITY", widths.quantity) +
                padLeft("PRIORITY", widths.priority),
                Color::CYAN,
                Color::BOLD)
         << "\n";

    cout << Color::paint(string(widths.totalWidth(), '-'), Color::GREY) << "\n";
}

// Display one stock row inside the given columns
void displayStock(const Stock& stock, const ColumnWidths& widths)
{
    const string lotID = padRight(to_string(stock.lotID), widths.lotID);
    const string grade = padRight(stock.grade, widths.grade);
    const string quantity = padLeft(to_string(stock.quantity), widths.quantity);
    const string priority =
        padLeft(to_string(stock.dispatchPriority), widths.priority);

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
    const char* quantityColour =
        stock.quantity == 0 ? Color::RED : Color::WHITE;

    cout << Color::paint(lotID, Color::WHITE)
         << Color::paint(grade, Color::CYAN)
         << Color::paint(quantity, quantityColour)
         << Color::paint(priority, priorityColour) << "\n";
}

// Display a heading, separator and every row of a stock table
void displayStockTable(const vector<Stock>& stocks)
{
    const ColumnWidths widths = measureColumns(stocks);

    displayHeader(widths);

    for (const Stock& stock : stocks)
    {
        displayStock(stock, widths);
    }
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

// Load stock from lots.txt
bool loadInventory(vector<Stock>& inventory)
{
    const filesystem::path lotsPath =
        filesystem::absolute(filesystem::path(LOTS_FILE));

    cout << "Reading stock file from:\n"
         << Color::paint(lotsPath.string(), Color::BLUE) << "\n";

    ifstream file(lotsPath);

    if (!file)
    {
        cout << Color::paint("Error: lots.txt file not found!", Color::RED) << "\n";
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

        // Read all four columns
        if (!(input >> stock.lotID
                    >> stock.grade
                    >> stock.quantity
                    >> stock.dispatchPriority))
        {
            cout << Color::paint("Invalid stock record skipped: " + line, Color::YELLOW) << "\n";
            continue;
        }

        // Check for extra unexpected data
        string extra;

        if (input >> extra)
        {
            cout << Color::paint("Extra data found. Record skipped: " + line, Color::YELLOW) << "\n";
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

// Save updated stock into lots.txt
bool saveInventory(const vector<Stock>& inventory)
{
    // LOTS_FILE is relative to the program's current working directory.
    // Display the exact destination so you can open the correct lots.txt.
    const filesystem::path lotsPath =
        filesystem::absolute(filesystem::path(LOTS_FILE));

    cout << "\nSaving stock file to:\n"
         << Color::paint(lotsPath.string(), Color::BLUE) << "\n";

    ofstream file(lotsPath, ios::out | ios::trunc);

    if (!file.is_open())
    {
        cout << Color::paint("Error: Unable to open lots.txt for writing!", Color::RED) << "\n";
        cout << Color::paint("Check whether the folder is writable or the file is open elsewhere.",
                             Color::RED) << "\n";
        return false;
    }

    // Write every lot with its latest quantity.
    for (const Stock& stock : inventory)
    {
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
        cout << Color::paint("Error: Could not close lots.txt properly!", Color::RED) << "\n";
        return false;
    }

    cout << Color::paint("Stock saved successfully!", Color::GREEN, Color::BOLD) << "\n";
    return true;
}

// Append one dispatch entry to deliveries.txt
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
//              DISPLAY AVAILABLE STOCK
// ==================================================

void showInventory(const vector<Stock>& inventory)
{
    if (inventory.empty())
    {
        cout << Color::paint("\nNo stock available.", Color::YELLOW) << "\n";
        return;
    }

    printSectionTitle("========== AVAILABLE WAREHOUSE STOCK ==========");

    displayStockTable(inventory);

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

    printSectionTitle("Stock Details:");

    displayStockTable({ inventory[index] });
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

    printSectionTitle("========== STOCK BY GRADE " + grade + " ==========");

    displayStockTable(matches);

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
    printSectionTitle("========== TRACK STOCK ==========");
    cout << Color::paint("1.", Color::YELLOW, Color::BOLD) << " Search by Lot ID\n";
    cout << Color::paint("2.", Color::YELLOW, Color::BOLD) << " Search by Grade\n";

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

    // Save updated stock into lots.txt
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

    cout << "\n" << Color::paint("Stock dispatched successfully!", Color::GREEN, Color::BOLD) << "\n";
    cout << Color::paint("Lot ID: ", Color::WHITE) << lotID << "\n";
    cout << Color::paint("Dispatched Quantity: ", Color::WHITE) << quantity << "\n";
    cout << Color::paint("Remaining Quantity: ", Color::WHITE)
         << Color::paint(to_string(inventory[index].quantity), Color::YELLOW, Color::BOLD)
         << "\n";
    cout << "\n" << Color::paint("lots.txt updated successfully!", Color::GREEN) << "\n";

    if (historySaved)
    {
        cout << Color::paint("deliveries.txt updated successfully!", Color::GREEN) << "\n";
    }
    else
    {
        cout << Color::paint("Warning: Dispatch history could not be saved.", Color::YELLOW) << "\n";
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

    printSectionTitle("========== LOW STOCK LOTS ==========");

    displayStockTable(lowStockLots);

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
    printSectionTitle("========== SORT STOCK ==========");
    cout << Color::paint("1.", Color::YELLOW, Color::BOLD) << " Sort by Quantity\n";
    cout << Color::paint("2.", Color::YELLOW, Color::BOLD) << " Sort by Dispatch Priority\n";

    const int choice = readInt("\nEnter your choice: ");

    SortMode mode;

    switch (choice)
    {
        case 1:
            mode = SortMode::QUANTITY;
            printSectionTitle("========== SORTED BY QUANTITY ==========");
            break;

        case 2:
            mode = SortMode::DISPATCH_PRIORITY;
            printSectionTitle("========== SORTED BY DISPATCH PRIORITY ==========");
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

    displayStockTable(sorted);
}

// ==================================================
//                    MAIN FUNCTION
// ==================================================

void showMenu()
{
    const string rule = "============================================";

    cout << "\n\n";
    cout << Color::paint(rule, Color::CYAN) << "\n";
    cout << Color::paint("       INVENTORY & STOCK MANAGEMENT", Color::WHITE, Color::BOLD) << "\n";
    cout << Color::paint(rule, Color::CYAN) << "\n";
    cout << Color::paint("  1.", Color::YELLOW, Color::BOLD) << " Display Available Stock\n";
    cout << Color::paint("  2.", Color::YELLOW, Color::BOLD) << " Track Stock by Lot ID / Grade\n";
    cout << Color::paint("  3.", Color::YELLOW, Color::BOLD) << " Dispatch Stock\n";
    cout << Color::paint("  4.", Color::YELLOW, Color::BOLD) << " Identify Low Stock Lots\n";
    cout << Color::paint("  5.", Color::YELLOW, Color::BOLD) << " Sort Stock by Quantity / Priority\n";
    cout << Color::paint("  6.", Color::RED, Color::BOLD) << " Exit\n";
    cout << Color::paint(rule, Color::CYAN) << "\n";
}

void inventoryMenu()
{
    Color::enable();

    cout << "Program working folder:\n"
         << Color::paint(filesystem::current_path().string(), Color::BLUE) << "\n";

    vector<Stock> inventory;

    // Load current stock from lots.txt
    if (!loadInventory(inventory))
    {
        return;
    }

    // Do not load and deduct deliveries again.
    // lots.txt already stores the remaining quantities.

    int choice;

    do
    {
        showMenu();

        choice = readInt("Enter your choice: ");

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
                cout << "\n" << Color::paint("Thank you for using Inventory Management System!",
                                             Color::GREEN, Color::BOLD) << "\n";
                break;

            default:
                cout << Color::paint("\nInvalid choice! Try again.", Color::RED) << "\n";
        }

    } while (choice != 6);

    // return 0;
}
