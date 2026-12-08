
#include "order.h"

// ==========================================
// FILE PATHS
// ==========================================

const string BUYER_FILE = "../Data/buyers.txt";
const string PRODUCE_FILE = "../Data/produce.txt";
const string LOT_FILE = "../Data/lots.txt";
const string ORDER_FILE = "../Data/orders.txt";
const string DELIVERY_FILE = "../Data/deliveries.txt";

// ==========================================
// TERMINAL COLORS
// ==========================================

#define RESET       "\033[0m"
#define RED         "\033[31m"
#define GREEN       "\033[32m"
#define YELLOW      "\033[33m"
#define BLUE        "\033[34m"
#define MAGENTA     "\033[35m"
#define CYAN        "\033[36m"
#define WHITE       "\033[37m"
#define BOLD        "\033[1m"

#define TITLE       "\033[1;36m"
#define HEADER      "\033[1;34m"
#define SUCCESS     "\033[1;32m"
#define WARNING     "\033[1;33m"
#define ERROR       "\033[1;31m"

// ==========================================
// GLOBAL DATA
// ==========================================

vector<Order> orders;

// ==========================================
// STRING HELPERS
// ==========================================

string toLowerCase(string value) {
    transform(value.begin(), value.end(), value.begin(),
        [](unsigned char c) {
            return static_cast<char>(tolower(c));
        });

    return value;
}

string trim(string value) {
    size_t first = value.find_first_not_of(" \t\r\n");

    if (first == string::npos) {
        return "";
    }

    size_t last = value.find_last_not_of(" \t\r\n");

    return value.substr(first, last - first + 1);
}

// ==========================================
// STATUS COLOR
// ==========================================

string getStatusColor(string status) {
    status = toLowerCase(status);

    if (status == "pending")
        return YELLOW;

    if (status == "allocated")
        return CYAN;

    if (status == "cancelled")
        return RED;

    if (status == "dispatched")
        return BLUE;

    if (status == "delivered")
        return GREEN;

    if (status == "collected")
        return GREEN;

    if (status == "scheduled")
        return CYAN;

    return WHITE;
}

// ==========================================
// FILE READING - BUYERS
// ==========================================

vector<Buyer> loadBuyers() {
    vector<Buyer> buyers;

    ifstream file(BUYER_FILE);

    if (!file.is_open()) {
        cout << ERROR << "Unable to open " << BUYER_FILE
             << RESET << endl;
        return buyers;
    }

    string line;

    while (getline(file, line)) {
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

        if (!b.id.empty()) {
            buyers.push_back(b);
        }
    }

    file.close();

    return buyers;
}

// ==========================================
// FILE READING - PRODUCTS
// ==========================================

vector<Product> loadProducts() {
    vector<Product> products;

    ifstream file(PRODUCE_FILE);

    if (!file.is_open()) {
        cout << ERROR << "Unable to open " << PRODUCE_FILE
             << RESET << endl;
        return products;
    }

    string line;

    while (getline(file, line)) {
        stringstream ss(line);
        Product p;

        getline(ss, p.id, '|');
        getline(ss, p.name, '|');
        getline(ss, p.grade, '|');
        getline(ss, p.quantityInfo);

        p.id = trim(p.id);
        p.name = trim(p.name);
        p.grade = trim(p.grade);
        p.quantityInfo = trim(p.quantityInfo);

        if (!p.id.empty()) {
            products.push_back(p);
        }
    }

    file.close();

    return products;
}

// ==========================================
// FILE READING - LOTS
// ==========================================

vector<Lot> loadLots() {
    vector<Lot> lots;

    ifstream file(LOT_FILE);

    if (!file.is_open()) {
        cout << ERROR << "Unable to open " << LOT_FILE
             << RESET << endl;
        return lots;
    }

    string line;

    while (getline(file, line)) {
        stringstream ss(line);
        Lot l;

        if (ss >> l.lotId
               >> l.farmerId
               >> l.produceName
               >> l.quantity
               >> l.price
               >> l.shelfLife
               >> l.status) {

            lots.push_back(l);
        }
    }

    file.close();

    return lots;
}

// ==========================================
// SAVE LOTS
// ==========================================

void saveLots(const vector<Lot>& lots) {
    ofstream file(LOT_FILE);

    if (!file.is_open()) {
        cout << ERROR << "Unable to save lots file!"
             << RESET << endl;
        return;
    }

    for (const Lot& l : lots) {
        file << l.lotId << " "
             << l.farmerId << " "
             << l.produceName << " "
             << fixed << setprecision(2) << l.quantity << " "
             << l.price << " "
             << l.shelfLife << " "
             << l.status << "\n";
    }

    file.close();
}

// ==========================================
// ORDER FILE OPERATIONS
// ==========================================

void loadOrders() {
    orders.clear();

    ifstream file(ORDER_FILE);

    if (!file.is_open()) {
        return;
    }

    string line;

    while (getline(file, line)) {
        stringstream ss(line);
        Order o;

        string quantityText;
        string priorityText;

        getline(ss, o.orderID, '|');
        getline(ss, o.buyerID, '|');
        getline(ss, o.produceID, '|');
        getline(ss, o.grade, '|');
        getline(ss, quantityText, '|');
        getline(ss, priorityText, '|');
        getline(ss, o.status);

        try {
            o.quantity = stof(quantityText);
            o.priority = stoi(priorityText);
        }
        catch (...) {
            continue;
        }

        o.orderID = trim(o.orderID);
        o.buyerID = trim(o.buyerID);
        o.produceID = trim(o.produceID);
        o.grade = trim(o.grade);
        o.status = trim(o.status);

        if (!o.orderID.empty()) {
            orders.push_back(o);
        }
    }

    file.close();
}

void saveOrders() {
    ofstream file(ORDER_FILE);

    if (!file.is_open()) {
        cout << ERROR << "Unable to save orders!"
             << RESET << endl;
        return;
    }

    for (const Order& o : orders) {
        file << o.orderID << "|"
             << o.buyerID << "|"
             << o.produceID << "|"
             << o.grade << "|"
             << fixed << setprecision(2) << o.quantity << "|"
             << o.priority << "|"
             << o.status << "\n";
    }

    file.close();
}

// ==========================================
// DELIVERY FILE OPERATIONS
// ==========================================

vector<Delivery> loadDeliveries() {
    vector<Delivery> deliveries;

    ifstream file(DELIVERY_FILE);

    if (!file.is_open()) {
        return deliveries;
    }

    string line;

    while (getline(file, line)) {
        stringstream ss(line);
        Delivery d;

        string lotText;
        string quantityText;

        getline(ss, d.deliveryID, '|');
        getline(ss, d.orderID, '|');
        getline(ss, d.buyerID, '|');
        getline(ss, d.produceID, '|');
        getline(ss, lotText, '|');
        getline(ss, quantityText, '|');
        getline(ss, d.status);

        try {
            d.lotID = stoi(lotText);
            d.quantity = stof(quantityText);
        }
        catch (...) {
            continue;
        }

        d.deliveryID = trim(d.deliveryID);
        d.orderID = trim(d.orderID);
        d.buyerID = trim(d.buyerID);
        d.produceID = trim(d.produceID);
        d.status = trim(d.status);

        deliveries.push_back(d);
    }

    file.close();

    return deliveries;
}

void saveDelivery(const Delivery& d) {
    ofstream file(DELIVERY_FILE, ios::app);

    if (!file.is_open()) {
        cout << ERROR << "Unable to save delivery!"
             << RESET << endl;
        return;
    }

    file << d.deliveryID << "|"
         << d.orderID << "|"
         << d.buyerID << "|"
         << d.produceID << "|"
         << d.lotID << "|"
         << fixed << setprecision(2) << d.quantity << "|"
         << d.status << "\n";

    file.close();
}

void saveAllDeliveries(const vector<Delivery>& deliveries) {
    ofstream file(DELIVERY_FILE);

    if (!file.is_open()) {
        cout << ERROR << "Unable to update deliveries.txt!"
             << RESET << endl;
        return;
    }

    for (const Delivery& d : deliveries) {
        file << d.deliveryID << "|"
             << d.orderID << "|"
             << d.buyerID << "|"
             << d.produceID << "|"
             << d.lotID << "|"
             << fixed << setprecision(2) << d.quantity << "|"
             << d.status << "\n";
    }

    file.close();
}

// ==========================================
// ID GENERATION
// ==========================================

string generateOrderID() {
    int highest = 0;

    for (const Order& o : orders) {
        if (o.orderID.size() > 3 &&
            o.orderID.substr(0, 3) == "ORD") {

            try {
                highest = max(
                    highest,
                    stoi(o.orderID.substr(3))
                );
            }
            catch (...) {}
        }
    }

    stringstream ss;

    ss << "ORD"
       << setw(3) << setfill('0')
       << highest + 1;

    return ss.str();
}

string generateDeliveryID() {
    vector<Delivery> deliveries = loadDeliveries();

    int highest = 0;

    for (const Delivery& d : deliveries) {
        if (d.deliveryID.size() > 3 &&
            d.deliveryID.substr(0, 3) == "DLV") {

            try {
                highest = max(
                    highest,
                    stoi(d.deliveryID.substr(3))
                );
            }
            catch (...) {}
        }
    }

    stringstream ss;

    ss << "DLV"
       << setw(3) << setfill('0')
       << highest + 1;

    return ss.str();
}

// ==========================================
// FIND RECORDS
// ==========================================

bool buyerExists(
    const string& id,
    const vector<Buyer>& buyers
) {
    for (const Buyer& b : buyers) {
        if (toLowerCase(b.id) == toLowerCase(id)) {
            return true;
        }
    }

    return false;
}

Product* findProduct(
    const string& id,
    vector<Product>& products
) {
    for (Product& p : products) {
        if (toLowerCase(p.id) == toLowerCase(id)) {
            return &p;
        }
    }

    return nullptr;
}

bool orderExists(const string& id) {
    for (const Order& o : orders) {
        if (toLowerCase(o.orderID) == toLowerCase(id)) {
            return true;
        }
    }

    return false;
}

// ==========================================
// INPUT VALIDATION
// ==========================================

string getNonEmptyInput(string message) {
    string value;

    while (true) {
        cout << message;
        getline(cin, value);

        value = trim(value);

        if (!value.empty()) {
            return value;
        }

        cout << WARNING
             << "Input cannot be empty. Try again.\n"
             << RESET;
    }
}

float getPositiveQuantity() {
    string input;

    while (true) {
        cout << "Enter Quantity: ";
        getline(cin, input);

        try {
            size_t pos;
            float value = stof(input, &pos);

            if (pos == input.size() &&
                value > 0 &&
                std::isfinite(value)) {

                return value;
            }
        }
        catch (...) {}

        cout << ERROR
             << "Invalid quantity! Enter a number greater than zero.\n"
             << RESET;
    }
}

int getPriority() {
    string input;

    while (true) {
        cout << "Enter Priority (1 = High, 2 = Medium, 3 = Low): ";
        getline(cin, input);

        if (input == "1" ||
            input == "2" ||
            input == "3") {

            return stoi(input);
        }

        cout << ERROR
             << "Invalid priority! Enter 1, 2 or 3.\n"
             << RESET;
    }
}

// ==========================================
// PLACE NEW ORDER
// ==========================================

void placeOrder() {
    cout << "\n" << TITLE
         << "========== PLACE NEW ORDER ==========\n"
         << RESET;

    vector<Buyer> buyers = loadBuyers();
    vector<Product> products = loadProducts();

    if (buyers.empty()) {
        cout << WARNING
             << "No buyers found. Add buyers first.\n"
             << RESET;
        return;
    }

    if (products.empty()) {
        cout << WARNING
             << "No produce records found. Add produce first.\n"
             << RESET;
        return;
    }

    // Display buyers in table format.

    cout << "\n" << TITLE
         << "================ AVAILABLE BUYERS ================\n"
         << RESET;

    cout << HEADER
         << left
         << setw(12) << "Buyer ID"
         << setw(25) << "Buyer Name"
         << setw(15) << "Phone"
         << setw(20) << "Address"
         << RESET << endl;

    cout << BLUE << string(72, '-') << RESET << endl;

    for (const Buyer& b : buyers) {
        cout << CYAN
             << left
             << setw(12) << b.id
             << setw(25) << b.name
             << setw(15) << b.phone
             << setw(20) << b.address
             << RESET << endl;
    }

    cout << BLUE << string(72, '-') << RESET << endl;

    string buyerID;

    while (true) {
        buyerID = getNonEmptyInput("\nEnter Buyer ID: ");

        if (buyerExists(buyerID, buyers)) {
            break;
        }

        cout << ERROR
             << "Invalid Buyer ID! Please enter an existing ID.\n"
             << RESET;
    }

    // Display products in table format.

    cout << "\n" << TITLE
         << "================ AVAILABLE PRODUCE ================\n"
         << RESET;

    cout << HEADER
         << left
         << setw(12) << "Produce ID"
         << setw(20) << "Produce Name"
         << setw(12) << "Grade"
         << setw(15) << "Quantity"
         << RESET << endl;

    cout << BLUE << string(59, '-') << RESET << endl;

    for (const Product& p : products) {
        cout << GREEN
             << left
             << setw(12) << p.id
             << setw(20) << p.name
             << setw(12) << p.grade
             << setw(15) << p.quantityInfo
             << RESET << endl;
    }

    cout << BLUE << string(59, '-') << RESET << endl;

    Product* selectedProduct = nullptr;
    string produceID;

    while (selectedProduct == nullptr) {
        produceID = getNonEmptyInput("\nEnter Produce ID: ");

        selectedProduct = findProduct(produceID, products);

        if (selectedProduct == nullptr) {
            cout << ERROR
                 << "Invalid Produce ID! Try again.\n"
                 << RESET;
        }
    }

    float quantity = getPositiveQuantity();
    int priority = getPriority();

    Order o;

    o.orderID = generateOrderID();
    o.buyerID = buyerID;
    o.produceID = selectedProduct->id;
    o.grade = selectedProduct->grade;
    o.quantity = quantity;
    o.priority = priority;
    o.status = "Pending";

    orders.push_back(o);

    saveOrders();

    cout << "\n" << SUCCESS << BOLD
         << "Order placed successfully!\n"
         << RESET;

    cout << CYAN
         << "Generated Order ID: " << o.orderID << endl
         << "Buyer ID: " << o.buyerID << endl
         << "Produce: " << selectedProduct->name << endl
         << "Quantity: " << o.quantity << endl
         << "Status: "
         << getStatusColor(o.status) << o.status
         << RESET << endl;
}

// ==========================================
// DISPLAY ALL ORDERS
// ==========================================

void displayOrders() {
    cout << "\n" << TITLE
         << "================ ALL BUYER ORDERS ================\n"
         << RESET;

    if (orders.empty()) {
        cout << WARNING << "No orders available.\n" << RESET;
        return;
    }

    cout << HEADER
         << left
         << setw(12) << "Order ID"
         << setw(12) << "Buyer ID"
         << setw(12) << "Produce ID"
         << setw(10) << "Grade"
         << setw(12) << "Quantity"
         << setw(10) << "Priority"
         << setw(15) << "Status"
         << RESET << endl;

    cout << BLUE << string(83, '-') << RESET << endl;

    for (const Order& o : orders) {
        cout << CYAN
             << left
             << setw(12) << o.orderID
             << setw(12) << o.buyerID
             << setw(12) << o.produceID
             << setw(10) << o.grade
             << setw(12) << fixed << setprecision(2) << o.quantity
             << setw(10) << o.priority
             << RESET;

        cout << getStatusColor(o.status)
             << left << setw(15) << o.status
             << RESET << endl;
    }

    cout << BLUE << string(83, '-') << RESET << endl;
}

// ==========================================
// SEARCH ORDER
// ==========================================

void searchOrder() {
    cout << "\n" << TITLE
         << "========== SEARCH ORDER ==========\n"
         << RESET;

    string id = getNonEmptyInput("Enter Order ID: ");

    for (const Order& o : orders) {
        if (toLowerCase(o.orderID) == toLowerCase(id)) {

            cout << "\n" << SUCCESS << BOLD
                 << "              ORDER FOUND\n"
                 << RESET;

            cout << CYAN
                 << "+------------+------------+------------+-------+----------+----------+-------------+\n"
                 << RESET;

            cout << HEADER << BOLD
                 << left
                 << "| " << setw(10) << "Order ID"
                 << "| " << setw(10) << "Buyer ID"
                 << "| " << setw(10) << "Produce ID"
                 << "| " << setw(5) << "Grade"
                 << "| " << setw(8) << "Quantity"
                 << "| " << setw(8) << "Priority"
                 << "| " << setw(11) << "Status"
                 << "|\n"
                 << RESET;

            cout << CYAN
                 << "+------------+------------+------------+-------+----------+----------+-------------+\n"
                 << RESET;

            cout << left
                 << "| " << setw(10) << o.orderID
                 << "| " << setw(10) << o.buyerID
                 << "| " << setw(10) << o.produceID
                 << "| " << setw(5) << o.grade
                 << "| " << setw(8) << fixed << setprecision(2) << o.quantity
                 << "| " << setw(8) << o.priority
                 << "| " << getStatusColor(o.status)
                 << setw(11) << o.status << RESET
                 << "|\n";

            cout << CYAN
                 << "+------------+------------+------------+-------+----------+----------+-------------+\n"
                 << RESET;

            return;
        }
    }

    cout << ERROR << "\nOrder not found!\n" << RESET;
}

// ==========================================
// CANCEL ORDER
// ==========================================

void cancelOrder() {
    cout << "\n" << TITLE
         << "========== CANCEL ORDER ==========\n"
         << RESET;

    string id = getNonEmptyInput("Enter Order ID: ");

    for (Order& o : orders) {
        if (toLowerCase(o.orderID) == toLowerCase(id)) {

            if (toLowerCase(o.status) != "pending") {
                cout << WARNING
                     << "Only pending orders can be cancelled.\n"
                     << RESET;
                return;
            }

            o.status = "Cancelled";

            saveOrders();

            cout << SUCCESS
                 << "Order " << o.orderID
                 << " cancelled successfully.\n"
                 << RESET;

            return;
        }
    }

    cout << ERROR << "Order not found!\n" << RESET;
}

// ==========================================
// DISPLAY PRIORITY LIST
// ==========================================

void displayPriorityList() {
    cout << "\n" << TITLE
         << "================ PRIORITY LIST ================\n"
         << RESET;

    if (orders.empty()) {
        cout << WARNING << "No orders available.\n" << RESET;
        return;
    }

    priority_queue<
        pair<int, int>,
        vector<pair<int, int>>,
        greater<pair<int, int>>
    > pq;

    for (int i = 0; i < static_cast<int>(orders.size()); i++) {
        if (toLowerCase(orders[i].status) == "pending") {
            pq.push({orders[i].priority, i});
        }
    }

    if (pq.empty()) {
        cout << SUCCESS << "No pending orders.\n" << RESET;
        return;
    }

    cout << HEADER
         << left
         << setw(12) << "Order ID"
         << setw(12) << "Buyer ID"
         << setw(12) << "Produce ID"
         << setw(12) << "Quantity"
         << setw(12) << "Priority"
         << RESET << endl;

    cout << BLUE << string(60, '-') << RESET << endl;

    while (!pq.empty()) {
        int index = pq.top().second;
        pq.pop();

        const Order& o = orders[index];

        string priorityText;

        if (o.priority == 1)
            priorityText = "HIGH";
        else if (o.priority == 2)
            priorityText = "MEDIUM";
        else
            priorityText = "LOW";

        cout << CYAN
             << left
             << setw(12) << o.orderID
             << setw(12) << o.buyerID
             << setw(12) << o.produceID
             << setw(12) << fixed << setprecision(2) << o.quantity
             << RESET;

        if (o.priority == 1)
            cout << RED;
        else if (o.priority == 2)
            cout << YELLOW;
        else
            cout << GREEN;

        cout << left << setw(12) << priorityText
             << RESET << endl;
    }

    cout << BLUE << string(60, '-') << RESET << endl;
}

// ==========================================
// PROCESS DISTRIBUTION
// ==========================================

void processDistribution() {
    cout << "\n" << TITLE
         << "========== DISTRIBUTION MANAGEMENT ==========\n"
         << RESET;

    vector<Lot> lots = loadLots();
    vector<Product> products = loadProducts();

    if (lots.empty()) {
        cout << WARNING << "No lots available.\n" << RESET;
        return;
    }

    int allocatedCount = 0;

    // Process pending orders in their insertion order.

    for (Order& o : orders) {
        if (toLowerCase(o.status) != "pending") {
            continue;
        }

        Product* product = findProduct(o.produceID, products);

        if (product == nullptr) {
            cout << ERROR
                 << "\nCannot fulfil " << o.orderID << ".\n"
                 << "The produce record could not be found.\n"
                 << "This order and later orders remain pending.\n"
                 << RESET;
            break;
        }

        vector<int> eligibleLots;

        for (int i = 0; i < static_cast<int>(lots.size()); i++) {

            if (lots[i].quantity >= o.quantity &&
                toLowerCase(lots[i].produceName) ==
                    toLowerCase(product->name) &&
                toLowerCase(lots[i].status) == "collected") {

                eligibleLots.push_back(i);
            }
        }

        if (eligibleLots.empty()) {
            cout << WARNING
                 << "\nCannot fulfil " << o.orderID << ".\n"
                 << "No single collected lot has enough "
                 << product->name << " stock.\n"
                 << "This order and later orders remain pending.\n"
                 << RESET;
            break;
        }

        // Select the eligible lot with the shortest shelf life.

        int selectedIndex = eligibleLots[0];

        for (int index : eligibleLots) {
            if (lots[index].shelfLife <
                lots[selectedIndex].shelfLife) {

                selectedIndex = index;
            }
        }

        Lot& selectedLot = lots[selectedIndex];

        // Deduct stock.

        selectedLot.quantity -= o.quantity;

        // Update order status.

        o.status = "Allocated";

        // Generate delivery record.

        Delivery d;

        d.deliveryID = generateDeliveryID();
        d.orderID = o.orderID;
        d.buyerID = o.buyerID;
        d.produceID = o.produceID;
        d.lotID = selectedLot.lotId;
        d.quantity = o.quantity;
        d.status = "Pending";

        saveDelivery(d);

        cout << "\n" << SUCCESS
             << "Order allocated successfully!\n"
             << RESET;

        cout << CYAN
             << "Order ID: " << o.orderID << endl
             << "Delivery ID: " << d.deliveryID << endl
             << "Lot ID: " << selectedLot.lotId << endl
             << "Allocated Quantity: " << o.quantity << endl
             << "Remaining Lot Stock: " << selectedLot.quantity << endl
             << RESET;

        allocatedCount++;
    }

    saveLots(lots);
    saveOrders();

    if (allocatedCount > 0) {
        cout << SUCCESS
             << "\nTotal orders allocated: "
             << allocatedCount << endl
             << RESET;
    }
    else {
        cout << WARNING
             << "\nNo orders were allocated.\n"
             << RESET;
    }
}

// ==========================================
// DISPLAY ALL DELIVERIES
// ==========================================

void displayAllDeliveries(const vector<Delivery>& deliveries) {
    cout << "\n" << TITLE
         << "================ ALL DELIVERIES ================\n"
         << RESET;

    if (deliveries.empty()) {
        cout << WARNING
             << "No delivery records found.\n"
             << RESET;
        return;
    }

    cout << HEADER
         << left
         << setw(12) << "Delivery ID"
         << setw(12) << "Order ID"
         << setw(12) << "Buyer ID"
         << setw(12) << "Produce ID"
         << setw(10) << "Lot ID"
         << setw(12) << "Quantity"
         << setw(15) << "Status"
         << RESET << endl;

    cout << BLUE << string(85, '-') << RESET << endl;

    for (const Delivery& d : deliveries) {
        cout << CYAN
             << left
             << setw(12) << d.deliveryID
             << setw(12) << d.orderID
             << setw(12) << d.buyerID
             << setw(12) << d.produceID
             << setw(10) << d.lotID
             << setw(12) << fixed << setprecision(2) << d.quantity
             << RESET;

        cout << getStatusColor(d.status)
             << left << setw(15) << d.status
             << RESET << endl;
    }

    cout << BLUE << string(85, '-') << RESET << endl;
}

// ==========================================
// UPDATE DELIVERY STATUS
// ==========================================

void updateDeliveryStatus(
    string deliveryID,
    string oldStatus,
    string newStatus
) {
    vector<Delivery> deliveries = loadDeliveries();

    for (Delivery& d : deliveries) {

        if (toLowerCase(d.deliveryID) ==
            toLowerCase(deliveryID)) {

            if (toLowerCase(d.status) !=
                toLowerCase(oldStatus)) {

                cout << WARNING
                     << "\nCannot update this delivery.\n"
                     << "Current Status: " << d.status << endl
                     << "Required Status: " << oldStatus << endl
                     << RESET;

                return;
            }

            d.status = newStatus;

            saveAllDeliveries(deliveries);

            cout << SUCCESS
                 << "\nDelivery status updated successfully!\n"
                 << RESET;

            cout << CYAN
                 << "Delivery ID: " << d.deliveryID << endl
                 << "Previous Status: " << oldStatus << endl
                 << "New Status: " << newStatus << endl
                 << RESET;

            return;
        }
    }

    cout << ERROR << "\nDelivery ID not found!\n" << RESET;
}

// ==========================================
// DELIVERY MANAGEMENT MENU
// ==========================================

void manageDeliveries() {
    int choice = -1;
    string input;

    do {
        cout << "\n" << TITLE
             << "====================================\n"
             << "        DELIVERY MANAGEMENT\n"
             << "====================================\n"
             << RESET;

        cout << "1. Display All Deliveries\n";
        cout << "2. Dispatch Delivery\n";
        cout << "3. Mark Delivery as Delivered\n";
        cout << "0. Back to Main Menu\n";

        cout << TITLE
             << "====================================\n"
             << RESET;

        cout << "Enter your choice: ";
        getline(cin, input);

        try {
            size_t pos;
            choice = stoi(input, &pos);

            if (pos != input.size()) {
                throw invalid_argument("Invalid");
            }
        }
        catch (...) {
            cout << ERROR
                 << "Invalid choice! Enter a valid menu number.\n"
                 << RESET;
            choice = -1;
            continue;
        }

        switch (choice) {

            case 1: {
                vector<Delivery> deliveries = loadDeliveries();
                displayAllDeliveries(deliveries);
                break;
            }

            case 2: {
                cout << "\n" << TITLE
                     << "========== DISPATCH DELIVERY ==========\n"
                     << RESET;

                vector<Delivery> deliveries = loadDeliveries();

                displayAllDeliveries(deliveries);

                if (deliveries.empty()) {
                    break;
                }

                string id = getNonEmptyInput(
                    "\nEnter Delivery ID to dispatch: "
                );

                updateDeliveryStatus(
                    id,
                    "Pending",
                    "Dispatched"
                );

                break;
            }

            case 3: {
                cout << "\n" << TITLE
                     << "========== COMPLETE DELIVERY ==========\n"
                     << RESET;

                vector<Delivery> deliveries = loadDeliveries();

                displayAllDeliveries(deliveries);

                if (deliveries.empty()) {
                    break;
                }

                string id = getNonEmptyInput(
                    "\nEnter Delivery ID to mark as delivered: "
                );

                updateDeliveryStatus(
                    id,
                    "Dispatched",
                    "Delivered"
                );

                break;
            }

            case 0:
                cout << SUCCESS
                     << "Returning to main menu.\n"
                     << RESET;
                break;

            default:
                cout << ERROR
                     << "Invalid choice! Try again.\n"
                     << RESET;
        }

    } while (choice != 0);
}

// ==========================================
// MAIN MENU
// ==========================================

int main() {
    loadOrders();

    int choice = -1;
    string input;

    do {
        cout << "\n" << TITLE
             << "====================================\n"
             << "       BUYER ORDER MANAGEMENT\n"
             << "====================================\n"
             << RESET;

        cout << "1. Place New Order\n";
        cout << "2. Display All Orders\n";
        cout << "3. Display Priority List\n";
        cout << "4. Search Order\n";
        cout << "5. Cancel Order\n";
        cout << "6. Distribution Management\n";
        cout << "7. Order Reports\n";
        cout << "8. Delivery Management\n";
        cout << "0. Save and Exit\n";

        cout << TITLE
             << "====================================\n"
             << RESET;

        cout << "Enter your choice: ";
        getline(cin, input);

        try {
            size_t pos;
            choice = stoi(input, &pos);

            if (pos != input.size()) {
                throw invalid_argument("Invalid");
            }
        }
        catch (...) {
            cout << ERROR
                 << "Invalid choice! Enter a menu number.\n"
                 << RESET;
            choice = -1;
            continue;
        }

        switch (choice) {

            case 1:
                placeOrder();
                break;

            case 2:
                displayOrders();
                break;

            case 3:
                displayPriorityList();
                break;

            case 4:
                searchOrder();
                break;

            case 5:
                cancelOrder();
                break;

            case 6:
                processDistribution();
                break;

            case 7:
                showOrderReports();
                break;

            case 8:
                manageDeliveries();
                break;

            case 0:
                saveOrders();

                cout << SUCCESS
                     << "Data saved successfully.\n"
                     << "Exiting Member 4 module.\n"
                     << RESET;
                break;

            default:
                cout << ERROR
                     << "Invalid choice! Try again.\n"
                     << RESET;
        }

    } while (choice != 0);

    return 0;
}
