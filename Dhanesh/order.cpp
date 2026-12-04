
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <queue>
#include <iomanip>
#include <algorithm>
#include <cctype>

using namespace std;

struct Order
{
    string orderID;
    string buyerID;
    string produceID;
    string grade;
    int quantity;
    int priority;       // 1 = Urgent, 0 = Normal
    string status;
};

struct Buyer
{
    string buyerID;
    string name;
    string location;
};

vector<Order> orders;
queue<string> fifoQueue;

// Priority Queue comparator
struct PriorityCompare
{
    bool operator()(const Order& a, const Order& b) const
    {
        if (a.priority != b.priority)
            return a.priority < b.priority;

        return a.orderID > b.orderID;
    }
};

priority_queue<Order, vector<Order>, PriorityCompare> priorityQueue;

void showOrderReports(const vector<Order>& orders);

// ==========================================
// CREATE REQUIRED FILES
// ==========================================

void createRequiredFiles()
{
    string filenames[] = {
        "buyers.txt",
        "produce.txt",
        "orders.txt",
        "deliveries.txt"
    };

    for (const string& filename : filenames)
    {
        ofstream file(filename, ios::app);

        if (!file)
            cout << "Unable to create " << filename << endl;
    }
}

// ==========================================
// TRIM INPUT
// ==========================================

string trim(string value)
{
    size_t start = value.find_first_not_of(" \t\r\n");

    if (start == string::npos)
        return "";

    size_t end = value.find_last_not_of(" \t\r\n");

    return value.substr(start, end - start + 1);
}

// ==========================================
// VALIDATE TEXT
// ==========================================

bool validText(const string& value)
{
    if (value.empty())
        return false;

    for (char ch : value)
    {
        if (ch == '|' || ch == ',')
            return false;
    }

    return true;
}

// ==========================================
// INPUT FUNCTIONS
// ==========================================

string readString(const string& message)
{
    string value;

    while (true)
    {
        cout << message;
        getline(cin, value);

        value = trim(value);

        if (validText(value))
            return value;

        cout << "Invalid input! Empty values and | or , are not allowed.\n";
    }
}

int readPositiveInteger(const string& message)
{
    string input;
    int value;
    char extra;

    while (true)
    {
        cout << message;
        getline(cin, input);

        stringstream ss(input);

        if (ss >> value && !(ss >> extra) && value > 0)
            return value;

        cout << "Invalid input! Enter a positive whole number.\n";
    }
}

int readMenuChoice(const string& message, int minimum, int maximum)
{
    string input;
    int choice;
    char extra;

    while (true)
    {
        cout << message;
        getline(cin, input);

        stringstream ss(input);

        if (ss >> choice &&
            !(ss >> extra) &&
            choice >= minimum &&
            choice <= maximum)
        {
            return choice;
        }

        cout << "Invalid choice! Enter "
             << minimum << " to " << maximum << ".\n";
    }
}

int readPriority()
{
    cout << "\nSelect Priority:\n";
    cout << "1. Urgent\n";
    cout << "2. Normal\n";

    int choice = readMenuChoice("Enter choice: ", 1, 2);

    return (choice == 1) ? 1 : 0;
}

// ==========================================
// LOAD BUYERS
// ==========================================

vector<Buyer> loadBuyers()
{
    vector<Buyer> buyers;

    ifstream file("buyers.txt");
    string line;

    while (getline(file, line))
    {
        if (trim(line).empty())
            continue;

        stringstream ss(line);
        Buyer buyer;

        if (getline(ss, buyer.buyerID, '|') &&
            getline(ss, buyer.name, '|') &&
            getline(ss, buyer.location))
        {
            buyer.buyerID = trim(buyer.buyerID);
            buyer.name = trim(buyer.name);
            buyer.location = trim(buyer.location);

            if (!buyer.buyerID.empty() &&
                !buyer.name.empty() &&
                !buyer.location.empty())
            {
                buyers.push_back(buyer);
            }
        }
    }

    return buyers;
}

// ==========================================
// GENERATE BUYER ID
// ==========================================

string generateBuyerID(const vector<Buyer>& buyers)
{
    int maximumID = 0;

    for (const Buyer& buyer : buyers)
    {
        if (buyer.buyerID.rfind("BUY", 0) == 0)
        {
            try
            {
                int number = stoi(buyer.buyerID.substr(3));
                maximumID = max(maximumID, number);
            }
            catch (...)
            {
                continue;
            }
        }
    }

    stringstream ss;
    ss << "BUY" << setw(3) << setfill('0') << maximumID + 1;

    return ss.str();
}

// ==========================================
// FIND OR REGISTER BUYER
// ==========================================

string registerOrFindBuyer()
{
    cout << "\n========== BUYER DETAILS ==========\n";

    string name = readString("Enter Buyer Name: ");
    string location = readString("Enter Buyer Location: ");

    vector<Buyer> buyers = loadBuyers();

    // Check existing buyer
    for (const Buyer& buyer : buyers)
    {
        if (buyer.name == name &&
            buyer.location == location)
        {
            cout << "\nExisting buyer found!\n";
            cout << "Buyer ID: " << buyer.buyerID << endl;

            return buyer.buyerID;
        }
    }

    // Generate new Buyer ID
    Buyer newBuyer;

    newBuyer.buyerID = generateBuyerID(buyers);
    newBuyer.name = name;
    newBuyer.location = location;

    ofstream file("buyers.txt", ios::app);

    if (!file)
    {
        cout << "Error saving buyer details!\n";
        return "";
    }

    file << newBuyer.buyerID << "|"
         << newBuyer.name << "|"
         << newBuyer.location << "\n";

    file.close();

    cout << "\nBuyer registered successfully!\n";
    cout << "Generated Buyer ID: "
         << newBuyer.buyerID << endl;

    return newBuyer.buyerID;
}

// ==========================================
// VALIDATE PRODUCE ID
// ==========================================

bool validateProduceID(const string& id)
{
    ifstream file("produce.txt");

    if (!file)
        return false;

    string line;

    while (getline(file, line))
    {
        size_t separator = line.find_first_of("|,");

        string existingID = (separator == string::npos)
                                ? trim(line)
                                : trim(line.substr(0, separator));

        if (existingID == id)
            return true;
    }

    return false;
}

// ==========================================
// GENERATE ORDER ID
// ==========================================

string generateOrderID()
{
    int maximumID = 0;

    for (const Order& order : orders)
    {
        if (order.orderID.rfind("ORD", 0) == 0)
        {
            try
            {
                maximumID = max(
                    maximumID,
                    stoi(order.orderID.substr(3))
                );
            }
            catch (...)
            {
                continue;
            }
        }
    }

    stringstream ss;
    ss << "ORD" << setw(3) << setfill('0') << maximumID + 1;

    return ss.str();
}

// ==========================================
// REBUILD QUEUES
// ==========================================

void rebuildQueues()
{
    fifoQueue = queue<string>();

    priorityQueue =
        priority_queue<Order, vector<Order>, PriorityCompare>();

    for (const Order& order : orders)
    {
        if (order.status == "Pending")
        {
            fifoQueue.push(order.orderID);
            priorityQueue.push(order);
        }
    }
}

// ==========================================
// SAVE ORDERS
// ==========================================

void saveOrders()
{
    ofstream file("orders.txt");

    if (!file)
    {
        cout << "Error saving orders!\n";
        return;
    }

    for (const Order& order : orders)
    {
        file << order.orderID << "|"
             << order.buyerID << "|"
             << order.produceID << "|"
             << order.grade << "|"
             << order.quantity << "|"
             << order.priority << "|"
             << order.status << "\n";
    }
}

// ==========================================
// LOAD ORDERS
// ==========================================

void loadOrders()
{
    orders.clear();

    ifstream file("orders.txt");
    string line;

    while (getline(file, line))
    {
        if (trim(line).empty())
            continue;

        stringstream ss(line);
        Order order;

        string quantity, priority;

        if (!getline(ss, order.orderID, '|')) continue;
        if (!getline(ss, order.buyerID, '|')) continue;
        if (!getline(ss, order.produceID, '|')) continue;
        if (!getline(ss, order.grade, '|')) continue;
        if (!getline(ss, quantity, '|')) continue;
        if (!getline(ss, priority, '|')) continue;
        if (!getline(ss, order.status)) continue;

        try
        {
            size_t pos1, pos2;

            order.quantity = stoi(quantity, &pos1);
            order.priority = stoi(priority, &pos2);

            if (pos1 != quantity.size() ||
                pos2 != priority.size() ||
                order.quantity <= 0 ||
                (order.priority != 0 && order.priority != 1))
                continue;
        }
        catch (...)
        {
            continue;
        }

        order.orderID = trim(order.orderID);
        order.buyerID = trim(order.buyerID);
        order.produceID = trim(order.produceID);
        order.grade = trim(order.grade);
        order.status = trim(order.status);

        if (order.status != "Pending" &&
            order.status != "Cancelled")
            continue;

        orders.push_back(order);
    }

    rebuildQueues();
}

// ==========================================
// PLACE NEW ORDER
// ==========================================

void placeOrder()
{
    cout << "\n========== PLACE NEW ORDER ==========\n";

    Order newOrder;

    // Automatically find or register buyer
    newOrder.buyerID = registerOrFindBuyer();

    if (newOrder.buyerID.empty())
    {
        cout << "Order cancelled because buyer registration failed.\n";
        return;
    }

    // Validate Produce ID
    while (true)
    {
        newOrder.produceID = readString("Enter Produce ID: ");

        if (validateProduceID(newOrder.produceID))
        {
            cout << "Produce verified successfully!\n";
            break;
        }

        cout << "Invalid Produce ID! Please try again.\n";
    }

    newOrder.quantity =
        readPositiveInteger("Enter Quantity: ");

    newOrder.grade =
        readString("Enter Grade: ");

    newOrder.priority = readPriority();

    newOrder.orderID = generateOrderID();
    newOrder.status = "Pending";

    orders.push_back(newOrder);

    rebuildQueues();
    saveOrders();

    cout << "\n====================================\n";
    cout << "       ORDER PLACED SUCCESSFULLY\n";
    cout << "====================================\n";

    cout << "Buyer ID: " << newOrder.buyerID << endl;
    cout << "Order ID: " << newOrder.orderID << endl;
    cout << "Produce ID: " << newOrder.produceID << endl;
    cout << "Quantity: " << newOrder.quantity << endl;
    cout << "Grade: " << newOrder.grade << endl;

    cout << "Priority: "
         << (newOrder.priority == 1 ? "Urgent" : "Normal")
         << endl;

    cout << "Status: " << newOrder.status << endl;
}

// ==========================================
// DISPLAY ALL ORDERS
// ==========================================

void displayOrders()
{
    cout << "\n========== ALL BUYER ORDERS ==========\n";

    if (orders.empty())
    {
        cout << "No orders available.\n";
        return;
    }

    cout << left
         << setw(12) << "Order ID"
         << setw(12) << "Buyer ID"
         << setw(12) << "Produce ID"
         << setw(10) << "Quantity"
         << setw(12) << "Grade"
         << setw(12) << "Priority"
         << setw(12) << "Status" << endl;

    cout << string(82, '-') << endl;

    for (const Order& order : orders)
    {
        cout << left
             << setw(12) << order.orderID
             << setw(12) << order.buyerID
             << setw(12) << order.produceID
             << setw(10) << order.quantity
             << setw(12) << order.grade
             << setw(12)
             << (order.priority == 1 ? "Urgent" : "Normal")
             << setw(12) << order.status << endl;
    }
}

// ==========================================
// DISPLAY PRIORITY LIST
// ==========================================

void displayPriorityList()
{
    cout << "\n========== PRIORITY LIST ==========\n";

    if (priorityQueue.empty())
    {
        cout << "No pending orders available.\n";
        return;
    }

    auto temp = priorityQueue;

    cout << left
         << setw(12) << "Order ID"
         << setw(12) << "Buyer ID"
         << setw(12) << "Produce ID"
         << setw(12) << "Quantity"
         << setw(12) << "Priority" << endl;

    cout << string(60, '-') << endl;

    while (!temp.empty())
    {
        Order order = temp.top();
        temp.pop();

        cout << left
             << setw(12) << order.orderID
             << setw(12) << order.buyerID
             << setw(12) << order.produceID
             << setw(12) << order.quantity
             << setw(12)
             << (order.priority == 1 ? "Urgent" : "Normal")
             << endl;
    }
}

// ==========================================
// SEARCH ORDER
// ==========================================

void searchOrder()
{
    cout << "\n========== SEARCH ORDER ==========\n";

    string id = readString("Enter Order ID: ");

    for (const Order& order : orders)
    {
        if (order.orderID == id)
        {
            cout << "\nOrder Found!\n";
            cout << "Order ID: " << order.orderID << endl;
            cout << "Buyer ID: " << order.buyerID << endl;
            cout << "Produce ID: " << order.produceID << endl;
            cout << "Quantity: " << order.quantity << endl;
            cout << "Grade: " << order.grade << endl;
            cout << "Priority: "
                 << (order.priority == 1 ? "Urgent" : "Normal")
                 << endl;
            cout << "Status: " << order.status << endl;

            return;
        }
    }

    cout << "Order not found!\n";
}

// ==========================================
// CANCEL ORDER
// ==========================================

void cancelOrder()
{
    cout << "\n========== CANCEL ORDER ==========\n";

    string id = readString("Enter Order ID to cancel: ");

    for (Order& order : orders)
    {
        if (order.orderID == id)
        {
            if (order.status == "Cancelled")
            {
                cout << "Order already cancelled.\n";
                return;
            }

            order.status = "Cancelled";

            saveOrders();
            rebuildQueues();

            cout << "Order cancelled successfully!\n";
            return;
        }
    }

    cout << "Order ID not found!\n";
}

// ==========================================
// MAIN MENU
// ==========================================

void displayMenu()
{
    cout << "\n====================================\n";
    cout << "       BUYER ORDER MANAGEMENT\n";
    cout << "====================================\n";
    cout << "1. Place New Order\n";
    cout << "2. Display All Orders\n";
    cout << "3. Display Priority List\n";
    cout << "4. Search Order\n";
    cout << "5. Cancel Order\n";
    cout << "6. Order Reports\n";
    cout << "0. Save and Exit\n";
    cout << "====================================\n";
}

int main()
{
    createRequiredFiles();
    loadOrders();

    int choice;

    do
    {
        displayMenu();

        choice = readMenuChoice("Enter your choice: ", 0, 6);

        switch (choice)
        {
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
                showOrderReports(orders);
                break;

            case 0:
                saveOrders();
                cout << "Orders saved successfully.\n";
                cout << "Exiting...\n";
                break;
        }

    } while (choice != 0);

    return 0;
}
