
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <iomanip>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <limits>

using namespace std;

// ==========================================
// STRUCTURES — previously in order.h
// ==========================================

struct Buyer {
    string id;
    string name;
    string phone;
    string address;
};

struct Product {
    string id;
    string name;
    string grade;
};

struct Lot {
    int lotId = 0;
    string farmerId;
    string produceName;
    float quantity = 0.0f;
    float price = 0.0f;
    int shelf_life = 0;
    string status;
};

struct Order {
    string orderID;
    string buyerID;
    string produceID;
    string grade;
    float quantity = 0.0f;
    int priority = 1;
    string status;
};

struct Delivery {
    string deliveryID;
    string orderID;
    string buyerID;
    string produceID;
    int lotID = 0;
    float quantity = 0.0f;
    string status;
};

// Run this program from the Dhanesh folder.
const string BUYER_FILE    = "../Data/buyer.txt";
const string PRODUCE_FILE  = "../Data/produce.txt";
const string LOT_FILE      = "../Data/lots.txt";
const string ORDER_FILE    = "../Data/orders.txt";
const string DELIVERY_FILE = "../Data/delivery.txt";

// Terminal colors
#define RESET   "\033[0m"
#define RED     "\033[31m"
#define GREEN   "\033[32m"
#define YELLOW  "\033[33m"
#define BLUE    "\033[34m"
#define CYAN    "\033[36m"
#define WHITE   "\033[37m"
#define BOLD    "\033[1m"
#define TITLE   "\033[1;36m"
#define HEADER  "\033[1;34m"
#define SUCCESS "\033[1;32m"
#define WARNING "\033[1;33m"
#define ERROR   "\033[1;31m"

// ======================================================
// COMMON BORDERED TABLE FUNCTION — ADDED
// ======================================================

void printBoxTable(
    const string& title,
    const vector<string>& headers,
    const vector<vector<string>>& rows,
    const vector<int>& widths
) {
    if (headers.size() != widths.size()) return;

    int totalWidth = 0;
    for (int w : widths)
        totalWidth += w + 3;

    if (!widths.empty())
        totalWidth++;

    auto printBorder = [&]() {
        cout << CYAN << "+";
        for (int w : widths)
            cout << string(w + 2, '-') << "+";
        cout << RESET << '\n';
    };

    auto printRow = [&](const vector<string>& cells, bool header) {
        cout << CYAN << "|";

        for (size_t i = 0; i < widths.size(); i++) {
            string value = (i < cells.size()) ? cells[i] : "";

            if (value.length() > static_cast<size_t>(widths[i]))
                value = value.substr(0, widths[i]);

            cout << RESET << " ";

            if (header)
                cout << BOLD << CYAN;

            cout << left << setw(widths[i]) << value
                 << RESET << " " << CYAN << "|";
        }

        cout << RESET << '\n';
    };

    printBorder();

    int titlePadding = max(
        0,
        totalWidth - 2 - static_cast<int>(title.length())
    );

    int leftPadding = titlePadding / 2;
    int rightPadding = titlePadding - leftPadding;

    cout << CYAN << "|" << RESET
         << string(leftPadding, ' ')
         << BOLD << CYAN << title << RESET
         << string(rightPadding, ' ')
         << CYAN << "|" << RESET << '\n';

    printBorder();
    printRow(headers, true);
    printBorder();

    for (const auto& row : rows)
        printRow(row, false);

    printBorder();
}

vector<Order> orders;

// --------------------------------------------------
// STRING HELPERS
// --------------------------------------------------

string trim(string value) {
    size_t first = value.find_first_not_of(" \t\r\n");
    if (first == string::npos) return "";

    size_t last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1);
}

string toLowerCase(string value) {
    transform(value.begin(), value.end(), value.begin(),
        [](unsigned char c) {
            return static_cast<char>(tolower(c));
        });
    return value;
}

string getStatusColor(string status) {
    status = toLowerCase(status);

    if (status == "pending") return YELLOW;
    if (status == "allocated") return CYAN;
    if (status == "cancelled") return RED;
    if (status == "dispatched") return BLUE;
    if (status == "delivered") return GREEN;
    if (status == "collected") return GREEN;
    if (status == "scheduled") return CYAN;

    return WHITE;
}

// --------------------------------------------------
// FILE LOADING
// --------------------------------------------------

vector<Buyer> loadBuyers() {
    vector<Buyer> buyers;
    ifstream file(BUYER_FILE);

    if (!file) {
        cout << ERROR << "Unable to open " << BUYER_FILE
             << RESET << '\n';
        return buyers;
    }

    string line;

    while (getline(file, line)) {
        if (trim(line).empty()) continue;

        stringstream ss(line);
        Buyer b;

        getline(ss, b.id, '|');
        getline(ss, b.name, '|');
        getline(ss, b.phone, '|');
        getline(ss, b.address);

        b.id = trim(b.id);
        b.name = trim(b.name);
        b.phone = trim(b.phone);
        b.address = trim(b.address);

        if (!b.id.empty()) buyers.push_back(b);
    }

    return buyers;
}

// Product file is read-only for Member 4.
// Any fourth field in an older produce.txt is ignored.
vector<Product> loadProducts() {
    vector<Product> products;
    ifstream file(PRODUCE_FILE);

    if (!file) {
        cout << ERROR << "Unable to open " << PRODUCE_FILE
             << RESET << '\n';
        return products;
    }

    string line;

    while (getline(file, line)) {
        if (trim(line).empty()) continue;

        stringstream ss(line);
        Product p;

        getline(ss, p.id, '|');
        getline(ss, p.name, '|');
        getline(ss, p.grade, '|');

        p.id = trim(p.id);
        p.name = trim(p.name);
        p.grade = trim(p.grade);

        if (!p.id.empty() && !p.name.empty()) {
            products.push_back(p);
        }
    }

    return products;
}

// This parser matches Member 2's exact seven-field format:
// lotId farmerId produceName quantity price shelf_life status
vector<Lot> loadLots() {
    vector<Lot> lots;
    ifstream file(LOT_FILE);

    if (!file) {
        cout << ERROR << "Unable to open " << LOT_FILE
             << RESET << '\n';
        return lots;
    }

    string line;

    while (getline(file, line)) {
        if (trim(line).empty()) continue;

        stringstream ss(line);
        Lot l;

        if (ss >> l.lotId
               >> l.farmerId
               >> l.produceName
               >> l.quantity
               >> l.price
               >> l.shelf_life
               >> l.status) {
            lots.push_back(l);
        }
        else {
            cout << WARNING
                 << "Skipping invalid lot record: "
                 << line << RESET << '\n';
        }
    }

    return lots;
}

vector<Delivery> loadDeliveries() {
    vector<Delivery> deliveries;
    ifstream file(DELIVERY_FILE);

    if (!file) {
        cout << ERROR << "Unable to open " << DELIVERY_FILE
             << RESET << '\n';
        return deliveries;
    }

    string line;

    while (getline(file, line)) {
        if (trim(line).empty()) continue;

        stringstream ss(line);
        Delivery d;
        string lotText, quantityText;

        getline(ss, d.deliveryID, '|');
        getline(ss, d.orderID, '|');
        getline(ss, d.buyerID, '|');
        getline(ss, d.produceID, '|');
        getline(ss, lotText, '|');
        getline(ss, quantityText, '|');
        getline(ss, d.status);

        try {
            d.lotID = stoi(trim(lotText));
            d.quantity = stof(trim(quantityText));
        }
        catch (...) {
            cout << WARNING
                 << "Skipping invalid delivery record."
                 << RESET << '\n';
            continue;
        }

        d.deliveryID = trim(d.deliveryID);
        d.orderID = trim(d.orderID);
        d.buyerID = trim(d.buyerID);
        d.produceID = trim(d.produceID);
        d.status = trim(d.status);

        if (!d.deliveryID.empty()) deliveries.push_back(d);
    }

    return deliveries;
}

// --------------------------------------------------
// FILE SAVING
// --------------------------------------------------

bool saveLots(const vector<Lot>& lots) {
    ofstream file(LOT_FILE);

    if (!file) {
        cout << ERROR << "Unable to save " << LOT_FILE
             << RESET << '\n';
        return false;
    }

    for (const Lot& l : lots) {
        file << l.lotId << " "
             << l.farmerId << " "
             << l.produceName << " "
             << fixed << setprecision(2) << l.quantity << " "
             << l.price << " "
             << l.shelf_life << " "
             << l.status << '\n';
    }

    file.close();
    return static_cast<bool>(file);
}

void loadOrders() {
    orders.clear();
    ifstream file(ORDER_FILE);

    if (!file) return;

    string line;

    while (getline(file, line)) {
        if (trim(line).empty()) continue;

        stringstream ss(line);
        Order o;
        string quantityText, priorityText;

        getline(ss, o.orderID, '|');
        getline(ss, o.buyerID, '|');
        getline(ss, o.produceID, '|');
        getline(ss, o.grade, '|');
        getline(ss, quantityText, '|');
        getline(ss, priorityText, '|');
        getline(ss, o.status);

        try {
            o.quantity = stof(trim(quantityText));
            o.priority = stoi(trim(priorityText));
        }
        catch (...) {
            continue;
        }

        o.orderID = trim(o.orderID);
        o.buyerID = trim(o.buyerID);
        o.produceID = trim(o.produceID);
        o.grade = trim(o.grade);
        o.status = trim(o.status);

        if (!o.orderID.empty()) orders.push_back(o);
    }
}

bool saveOrders() {
    ofstream file(ORDER_FILE);

    if (!file) {
        cout << ERROR << "Unable to save " << ORDER_FILE
             << RESET << '\n';
        return false;
    }

    for (const Order& o : orders) {
        file << o.orderID << "|"
             << o.buyerID << "|"
             << o.produceID << "|"
             << o.grade << "|"
             << fixed << setprecision(2) << o.quantity << "|"
             << o.priority << "|"
             << o.status << '\n';
    }

    file.close();
    return static_cast<bool>(file);
}

bool saveDelivery(const Delivery& d) {
    ofstream file(DELIVERY_FILE, ios::app);

    if (!file) {
        cout << ERROR << "Unable to append to "
             << DELIVERY_FILE << RESET << '\n';
        return false;
    }

    file << d.deliveryID << "|"
         << d.orderID << "|"
         << d.buyerID << "|"
         << d.produceID << "|"
         << d.lotID << "|"
         << fixed << setprecision(2) << d.quantity << "|"
         << d.status << '\n';

    file.close();
    return static_cast<bool>(file);
}

bool saveAllDeliveries(const vector<Delivery>& deliveries) {
    ofstream file(DELIVERY_FILE);

    if (!file) {
        cout << ERROR << "Unable to update "
             << DELIVERY_FILE << RESET << '\n';
        return false;
    }

    for (const Delivery& d : deliveries) {
        file << d.deliveryID << "|"
             << d.orderID << "|"
             << d.buyerID << "|"
             << d.produceID << "|"
             << d.lotID << "|"
             << fixed << setprecision(2) << d.quantity << "|"
             << d.status << '\n';
    }

    file.close();
    return static_cast<bool>(file);
}

// --------------------------------------------------
// ID GENERATION
// --------------------------------------------------

string generateOrderID() {
    int highest = 0;

    for (const Order& o : orders) {
        if (o.orderID.rfind("ORD", 0) == 0) {
            try {
                highest = max(highest, stoi(o.orderID.substr(3)));
            }
            catch (...) {}
        }
    }

    stringstream ss;
    ss << "ORD" << setw(3) << setfill('0') << highest + 1;
    return ss.str();
}

string generateDeliveryID() {
    vector<Delivery> deliveries = loadDeliveries();
    int highest = 0;

    for (const Delivery& d : deliveries) {
        if (d.deliveryID.rfind("DLV", 0) == 0) {
            try {
                highest = max(highest, stoi(d.deliveryID.substr(3)));
            }
            catch (...) {}
        }
    }

    stringstream ss;
    ss << "DLV" << setw(3) << setfill('0') << highest + 1;
    return ss.str();
}

// --------------------------------------------------
// SEARCH HELPERS
// --------------------------------------------------

bool buyerExists(const string& id, const vector<Buyer>& buyers) {
    for (const Buyer& b : buyers) {
        if (toLowerCase(b.id) == toLowerCase(id)) return true;
    }
    return false;
}

Product* findProduct(const string& id, vector<Product>& products) {
    for (Product& p : products) {
        if (toLowerCase(p.id) == toLowerCase(id)) return &p;
    }
    return nullptr;
}

// --------------------------------------------------
// INPUT VALIDATION
// --------------------------------------------------

string getNonEmptyInput(const string& message) {
    string value;

    while (true) {
        cout << message;
        getline(cin, value);
        value = trim(value);

        if (!value.empty()) return value;

        cout << WARNING << "Input cannot be empty. Try again.\n"
             << RESET;
    }
}

float getPositiveQuantity() {
    string input;

    while (true) {
        cout << "Enter Quantity (kg): ";
        getline(cin, input);

        try {
            size_t pos;
            float value = stof(input, &pos);

            if (pos == input.size() &&
                isfinite(value) && value > 0) {
                return value;
            }
        }
        catch (...) {}

        cout << ERROR
             << "Enter a valid quantity greater than zero.\n"
             << RESET;
    }
}

int getPriority() {
    string input;

    while (true) {
        cout << "Enter Priority (1 = High, 2 = Medium, 3 = Low): ";
        getline(cin, input);

        if (input == "1" || input == "2" || input == "3") {
            return stoi(input);
        }

        cout << ERROR << "Enter 1, 2 or 3.\n" << RESET;
    }
}

// --------------------------------------------------
// PLACE ORDER
// --------------------------------------------------

void placeOrder() {
    cout << "\n" << TITLE
         << "========== PLACE NEW ORDER ==========\n" << RESET;

    vector<Buyer> buyers = loadBuyers();
    vector<Product> products = loadProducts();

    if (buyers.empty()) {
        cout << WARNING << "No buyers found. Add buyers first.\n"
             << RESET;
        return;
    }

    if (products.empty()) {
        cout << WARNING << "No produce records found.\n"
             << RESET;
        return;
    }

    // Bordered buyer table
    vector<vector<string>> buyerRows;

    for (const Buyer& b : buyers) {
        buyerRows.push_back({
            b.id, b.name, b.phone, b.address
        });
    }

    printBoxTable(
        "REGISTERED BUYERS",
        {"Buyer ID", "Buyer Name", "Phone", "Address"},
        buyerRows,
        {12, 25, 15, 24}
    );

    string buyerID;

    while (true) {
        buyerID = getNonEmptyInput("\nEnter Buyer ID: ");

        if (buyerExists(buyerID, buyers)) break;

        cout << ERROR << "Invalid Buyer ID. Try again.\n"
             << RESET;
    }

    // Bordered produce table
    vector<vector<string>> productRows;

    for (const Product& p : products) {
        productRows.push_back({
            p.id, p.name, p.grade
        });
    }

    printBoxTable(
        "AVAILABLE PRODUCE",
        {"Product ID", "Product Name", "Grade"},
        productRows,
        {14, 22, 12}
    );

    Product* selectedProduct = nullptr;

    while (!selectedProduct) {
        string id = getNonEmptyInput("\nEnter Produce ID: ");
        selectedProduct = findProduct(id, products);

        if (!selectedProduct) {
            cout << ERROR << "Invalid Produce ID. Try again.\n"
                 << RESET;
        }
    }

    Order o;
    o.orderID = generateOrderID();
    o.buyerID = buyerID;
    o.produceID = selectedProduct->id;
    o.grade = selectedProduct->grade;
    o.quantity = getPositiveQuantity();
    o.priority = getPriority();
    o.status = "Pending";

    orders.push_back(o);

    if (!saveOrders()) {
        orders.pop_back();
        cout << ERROR << "Order could not be saved.\n" << RESET;
        return;
    }

    cout << SUCCESS << "\nOrder placed successfully!\n"
         << "Order ID: " << o.orderID
         << "\nProduce: " << selectedProduct->name
         << "\nQuantity: " << fixed << setprecision(2)
         << o.quantity << " kg"
         << "\nStatus: " << o.status << RESET << '\n';
}

// --------------------------------------------------
// DISPLAY ORDERS
// --------------------------------------------------

void displayOrders() {
    cout << "\n" << TITLE
         << "================ ALL BUYER ORDERS ================\n"
         << RESET;

    if (orders.empty()) {
        cout << WARNING << "No orders available.\n" << RESET;
        return;
    }

    vector<vector<string>> rows;

    for (const Order& o : orders) {
        ostringstream quantity;
        quantity << fixed << setprecision(2)
                 << o.quantity << " kg";

        rows.push_back({
            o.orderID,
            o.buyerID,
            o.produceID,
            o.grade,
            quantity.str(),
            to_string(o.priority),
            o.status
        });
    }

    printBoxTable(
        "ALL BUYER ORDERS",
        {"Order ID", "Buyer ID", "Product ID", "Grade",
         "Quantity", "Priority", "Status"},
        rows,
        {12, 12, 14, 10, 14, 10, 15}
    );
}

// --------------------------------------------------
// SEARCH ORDER
// --------------------------------------------------

void searchOrder() {
    string id = getNonEmptyInput("Enter Order ID: ");

    for (const Order& o : orders) {
        if (toLowerCase(o.orderID) == toLowerCase(id)) {
            cout << "\n" << SUCCESS << "ORDER FOUND\n" << RESET;
            cout << "Order ID : " << o.orderID << '\n'
                 << "Buyer ID : " << o.buyerID << '\n'
                 << "Product  : " << o.produceID << '\n'
                 << "Grade    : " << o.grade << '\n'
                 << "Quantity : " << fixed << setprecision(2)
                 << o.quantity << " kg\n"
                 << "Priority : " << o.priority << '\n'
                 << "Status   : " << o.status << '\n';
            return;
        }
    }

    cout << ERROR << "Order ID not found.\n" << RESET;
}

// --------------------------------------------------
// CANCEL ORDER
// --------------------------------------------------

void cancelOrder() {
    string id = getNonEmptyInput("Enter Order ID to cancel: ");

    for (Order& o : orders) {
        if (toLowerCase(o.orderID) == toLowerCase(id)) {
            if (toLowerCase(o.status) != "pending") {
                cout << WARNING
                     << "Only pending orders can be cancelled.\n"
                     << RESET;
                return;
            }

            o.status = "Cancelled";

            if (saveOrders()) {
                cout << SUCCESS << "Order cancelled successfully.\n"
                     << RESET;
            }
            return;
        }
    }

    cout << ERROR << "Order ID not found.\n" << RESET;
}

// --------------------------------------------------
// PRIORITY LIST
// --------------------------------------------------

void displayPriorityList() {
    vector<Order> pending;

    for (const Order& o : orders) {
        if (toLowerCase(o.status) == "pending") {
            pending.push_back(o);
        }
    }

    stable_sort(pending.begin(), pending.end(),
        [](const Order& a, const Order& b) {
            return a.priority < b.priority;
        });

    cout << "\n" << TITLE << "========== ORDER PRIORITY LIST ==========\n"
         << RESET;

    if (pending.empty()) {
        cout << WARNING << "No pending orders.\n" << RESET;
        return;
    }

    vector<vector<string>> rows;

    for (const Order& o : pending) {
        ostringstream quantity;
        quantity << fixed << setprecision(2)
                 << o.quantity << " kg";

        string priorityName =
            o.priority == 1 ? "High" :
            o.priority == 2 ? "Medium" : "Low";

        rows.push_back({
            o.orderID,
            o.buyerID,
            o.produceID,
            quantity.str(),
            priorityName
        });
    }

    printBoxTable(
        "PENDING ORDER PRIORITY",
        {"Order ID", "Buyer ID", "Product ID", "Quantity", "Priority"},
        rows,
        {12, 12, 14, 14, 14}
    );
}

// --------------------------------------------------
// LOT SOLD QUANTITY
// --------------------------------------------------

float getSoldForLot(
    int lotID,
    const vector<Delivery>& deliveries
) {
    float sold = 0;

    for (const Delivery& d : deliveries) {
        if (d.lotID == lotID) {
            sold += d.quantity;
        }
    }

    return sold;
}

// --------------------------------------------------
// DISTRIBUTION
// --------------------------------------------------

void processDistribution() {
    cout << "\n" << TITLE
         << "========== DISTRIBUTION MANAGEMENT ==========\n"
         << RESET;

    vector<Lot> lots = loadLots();
    vector<Product> products = loadProducts();
    vector<Delivery> deliveries = loadDeliveries();

    if (lots.empty()) {
        cout << WARNING << "No lot records found.\n" << RESET;
        return;
    }

    int allocatedCount = 0;

    // STEP 1: Collect all pending orders.
    vector<Order*> pendingOrders;

    for (Order& o : orders) {
        if (toLowerCase(o.status) == "pending") {
            pendingOrders.push_back(&o);
        }
    }

    if (pendingOrders.empty()) {
        cout << WARNING << "No pending orders available.\n"
             << RESET;
        return;
    }

    // STEP 2: Sort pending orders by priority.
    // Priority 1 = High, 2 = Medium, 3 = Low.
    // stable_sort preserves insertion order for equal priorities.

    stable_sort(
        pendingOrders.begin(),
        pendingOrders.end(),
        [](const Order* a, const Order* b) {
            return a->priority < b->priority;
        }
    );

    // STEP 3: Process orders according to priority.

    for (Order* orderPtr : pendingOrders) {

        Order& o = *orderPtr;

        Product* product = findProduct(o.produceID, products);

        if (product == nullptr) {
            cout << ERROR
                 << "Product record missing for "
                 << o.orderID << ". Stopping allocation.\n"
                 << RESET;
            break;
        }

        // STEP 4: Prevent duplicate delivery.

        bool alreadyHasDelivery = false;

        for (const Delivery& d : deliveries) {
            if (toLowerCase(d.orderID) ==
                toLowerCase(o.orderID)) {

                alreadyHasDelivery = true;
                break;
            }
        }

        if (alreadyHasDelivery) {
            cout << WARNING
                 << "A delivery already exists for "
                 << o.orderID
                 << ". Order was not allocated again.\n"
                 << RESET;
            continue;
        }

        // STEP 5: Find an eligible collected lot.

        int selectedIndex = -1;

        for (int i = 0; i < static_cast<int>(lots.size()); i++) {

            Lot& lot = lots[i];

            if (toLowerCase(lot.status) != "collected")
                continue;

            if (toLowerCase(lot.produceName) !=
                toLowerCase(product->name))
                continue;

            if (lot.quantity < o.quantity)
                continue;

            // Select the lot with the shortest shelf life.

            if (selectedIndex == -1 ||
                lot.shelf_life <
                lots[selectedIndex].shelf_life) {

                selectedIndex = i;
            }
        }

        // STEP 6: Handle insufficient stock.

        if (selectedIndex == -1) {

            cout << WARNING
                 << "\nCannot fulfil " << o.orderID
                 << ": no single collected lot has enough "
                 << product->name << " stock.\n"
                 << "This order and later orders remain pending.\n"
                 << RESET;

            continue;
        }

        // STEP 7: Select the lot.

        Lot& selectedLot = lots[selectedIndex];

        // STEP 8: Create delivery record.

        Delivery d;

        d.deliveryID = generateDeliveryID();
        d.orderID = o.orderID;
        d.buyerID = o.buyerID;
        d.produceID = o.produceID;
        d.lotID = selectedLot.lotId;
        d.quantity = o.quantity;
        d.status = "Pending";

        // Save delivery before deducting stock.

        if (!saveDelivery(d)) {

            cout << ERROR
                 << "Delivery record could not be saved.\n"
                 << "Stock was not deducted.\n"
                 << RESET;

            break;
        }

        // STEP 9: Deduct stock from lots.txt data.

        selectedLot.quantity -= o.quantity;

        // STEP 10: Update order status.

        o.status = "Allocated";

        // Update delivery list to prevent duplicate allocation.

        deliveries.push_back(d);

        allocatedCount++;

        // STEP 11: Display allocation details.

        cout << SUCCESS
             << "\nOrder allocated successfully!\n"
             << RESET;

        cout << CYAN
             << "Order ID: " << o.orderID << '\n'
             << "Delivery ID: " << d.deliveryID << '\n'
             << "Lot ID: " << selectedLot.lotId << '\n'
             << "Allocated: " << fixed << setprecision(2)
             << o.quantity << " kg\n"
             << "Remaining lot stock: "
             << selectedLot.quantity << " kg\n"
             << RESET;
    }

    // STEP 12: Save updated stock and orders.

    bool lotsSaved = saveLots(lots);
    bool ordersSaved = saveOrders();

    if (!lotsSaved || !ordersSaved) {

        cout << ERROR
             << "\nWarning: One or more files could not be saved.\n"
             << "Check your data files before running distribution again.\n"
             << RESET;

        return;
    }

    // STEP 13: Display final result.

    if (allocatedCount > 0) {

        cout << SUCCESS
             << "\nTotal orders allocated: "
             << allocatedCount
             << RESET << '\n';
    }
    else {

        cout << WARNING
             << "\nNo orders were allocated.\n"
             << RESET;
    }
}

// --------------------------------------------------
// LOT TABLE - SAME STYLE AS MEMBER 2 SCREENSHOT
// --------------------------------------------------

void displayLotTable() {
    vector<Lot> lots = loadLots();
    vector<Delivery> deliveries = loadDeliveries();

    cout << "\n" << TITLE
         << "================ ALL REGISTERED PRODUCE LOTS ================\n"
         << RESET;

    if (lots.empty()) {
        cout << WARNING << "No lot records found.\n" << RESET;
        return;
    }

    const int width = 108;

    cout << CYAN << "+" << string(width, '-') << "+" << RESET << '\n';

    string heading = "ALL REGISTERED PRODUCE LOTS";
    int leftPad = (width - static_cast<int>(heading.size())) / 2;
    int rightPad = width - static_cast<int>(heading.size()) - leftPad;

    cout << CYAN << "|" << RESET
         << string(leftPad, ' ')
         << BOLD << CYAN << heading << RESET
         << string(rightPad, ' ')
         << CYAN << "|" << RESET << '\n';

    cout << CYAN << "+" << string(width, '-') << "+" << RESET << '\n';

    cout << CYAN << BOLD
         << "|" << left << setw(9) << " LOT ID"
         << "|" << setw(12) << " FARMER ID"
         << "|" << setw(14) << " PRODUCT"
         << "|" << right << setw(12) << " QUANTITY"
         << "|" << setw(12) << " SOLD (kg)"
         << "|" << setw(13) << " PRICE (Rs.)"
         << "|" << setw(13) << " SHELF (days)"
         << "|" << left << setw(13) << " STATUS"
         << "|" << RESET << '\n';

    cout << CYAN << "+" << string(width, '-') << "+" << RESET << '\n';

    for (const Lot& l : lots) {
        float sold = getSoldForLot(l.lotId, deliveries);
        float originalQuantity = l.quantity + sold;

        string statusColor = getStatusColor(l.status);

        cout << CYAN << "|" << RESET
             << left << setw(9) << (" " + to_string(l.lotId))
             << CYAN << "|" << RESET
             << setw(12) << (" " + l.farmerId)
             << CYAN << "|" << RESET
             << setw(14) << (" " + l.produceName)
             << CYAN << "|" << RESET
             << right << fixed << setprecision(2)
             << setw(11) << originalQuantity << " kg"
             << CYAN << "|" << RESET
             << setw(12) << sold
             << CYAN << "|" << RESET
             << setw(13) << l.price
             << CYAN << "|" << RESET
             << setw(13) << l.shelf_life
             << CYAN << "|" << RESET
             << left << statusColor
             << setw(13) << (" " + l.status)
             << RESET << CYAN << "|" << RESET << '\n';
    }

    cout << CYAN << "+" << string(width, '-') << "+" << RESET << '\n';
    cout << BOLD << " Total lots: " << lots.size() << RESET << '\n';
}

// --------------------------------------------------
// DELIVERIES
// --------------------------------------------------

void displayAllDeliveries(const vector<Delivery>& deliveries) {
    cout << "\n" << TITLE << "================ ALL DELIVERIES ================\n"
         << RESET;

    if (deliveries.empty()) {
        cout << WARNING << "No delivery records found.\n" << RESET;
        return;
    }

    vector<vector<string>> rows;

    for (const Delivery& d : deliveries) {
        ostringstream quantity;
        quantity << fixed << setprecision(2)
                 << d.quantity << " kg";

        rows.push_back({
            d.deliveryID,
            d.orderID,
            d.buyerID,
            d.produceID,
            to_string(d.lotID),
            quantity.str(),
            d.status
        });
    }

    printBoxTable(
        "ALL DELIVERY RECORDS",
        {"Delivery ID", "Order ID", "Buyer ID", "Product ID",
         "Lot ID", "Quantity", "Status"},
        rows,
        {13, 12, 12, 14, 10, 14, 15}
    );
}

void updateDeliveryStatus(
    string deliveryID,
    string oldStatus,
    string newStatus
) {
    vector<Delivery> deliveries = loadDeliveries();

    for (Delivery& d : deliveries) {
        if (toLowerCase(d.deliveryID) == toLowerCase(deliveryID)) {
            if (toLowerCase(d.status) != toLowerCase(oldStatus)) {
                cout << WARNING << "Delivery must be "
                     << oldStatus << " before this action.\n"
                     << RESET;
                return;
            }

            d.status = newStatus;

            if (saveAllDeliveries(deliveries)) {
                cout << SUCCESS << "Delivery status updated to "
                     << newStatus << ".\n" << RESET;
            }
            return;
        }
    }

    cout << ERROR << "Delivery ID not found.\n" << RESET;
}

void manageDeliveries() {
    int choice;
    string id;

    do {
        cout << "\n" << TITLE
             << "====================================\n"
             << "        DELIVERY MANAGEMENT\n"
             << "====================================\n"
             << RESET
             << "1. Display All Deliveries\n"
             << "2. Dispatch Delivery\n"
             << "3. Mark Delivery as Delivered\n"
             << "4. Display All Product Lots\n"
             << "0. Back to Main Menu\n"
             << "====================================\n"
             << "Enter your choice: ";

        string input;
        getline(cin, input);

        try {
            size_t pos;
            choice = stoi(input, &pos);
            if (pos != input.size()) throw invalid_argument("invalid");
        }
        catch (...) {
            choice = -1;
        }

        switch (choice) {
            case 1:
                displayAllDeliveries(loadDeliveries());
                break;

            case 2:
                id = getNonEmptyInput("Enter Delivery ID to dispatch: ");
                updateDeliveryStatus(id, "Pending", "Dispatched");
                break;

            case 3:
                id = getNonEmptyInput("Enter Delivery ID: ");
                updateDeliveryStatus(id, "Dispatched", "Delivered");
                break;

            case 4:
                displayLotTable();
                break;

            case 0:
                break;

            default:
                cout << ERROR << "Invalid option. Try again.\n"
                     << RESET;
        }

    } while (choice != 0);
}

// --------------------------------------------------
// MAIN MENU
// --------------------------------------------------

void showOrderReports();

void orderMenu() {
    loadOrders();

    int choice = -1;

    do {
        cout << "\n" << TITLE
             << "====================================\n"
             << "       BUYER ORDER MANAGEMENT\n"
             << "====================================\n"
             << RESET
             << "1. Place New Order\n"
             << "2. Display All Orders\n"
             << "3. Display Priority List\n"
             << "4. Search Order\n"
             << "5. Cancel Order\n"
             << "6. Distribution Management\n"
             << "7. Order Reports\n"
             << "8. Delivery Management\n"
             << "9. Display All Product Lots\n"
             << "0. Save and Exit\n"
             << "====================================\n"
             << "Enter your choice: ";

        string input;
        getline(cin, input);

        try {
            size_t pos;
            choice = stoi(input, &pos);
            if (pos != input.size()) throw invalid_argument("invalid");
        }
        catch (...) {
            choice = -1;
        }

        switch (choice) {
            case 1: placeOrder(); break;
            case 2: displayOrders(); break;
            case 3: displayPriorityList(); break;
            case 4: searchOrder(); break;
            case 5: cancelOrder(); break;
            case 6: processDistribution(); break;
            case 7: showOrderReports(); break;
            case 8: manageDeliveries(); break;
            case 9: displayLotTable(); break;

            case 0:
                if (saveOrders()) {
                    cout << SUCCESS
                         << "Orders saved. Exiting Member 4 module.\n"
                         << RESET;
                }
                break;

            default:
                cout << ERROR << "Invalid choice. Enter 0-9.\n"
                     << RESET;
        }

    } while (choice != 0);

    // return 0;
}
