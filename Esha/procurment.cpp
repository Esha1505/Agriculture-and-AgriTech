#include <iostream>          // use to take input and output (cin/cout)
#include <fstream>          // use for reading and writing files
#include <sstream>         // use to convert string into stream and extract data from it
#include <string>         // use to store text
#include <vector>        // use to create dynamic array
#include <queue>        // use to implement normal queue and priority queue
#include <stdexcept>   // For invalid_argument and exception
#include <limits>     // For numeric_limits
#include <iomanip>   // For formatted table output

using namespace std;

// ---------------------- Terminal UI helpers ----------------------
const string RESET  = "\033[0m";
const string BOLD   = "\033[1m";
const string CYAN   = "\033[36m";
const string GREEN  = "\033[32m";
const string YELLOW = "\033[33m";
const string RED    = "\033[31m";
const string BLUE   = "\033[34m";
const string PINK = "\033[95m";

void printLine(char symbol = '=', int width = 86)
{
    cout << CYAN << string(width, symbol) << RESET << '\n';
}

void printTitle(const string& title)
{
    cout << '\n';
    printLine('=', 86);
    cout << BOLD << CYAN << "                         " << title << RESET << '\n';
    printLine('=', 86);
}

void printSuccess(const string& message)
{
    cout << GREEN << "[SUCCESS] " << message << RESET << '\n';
}

void printWarning(const string& message)
{
    cout << YELLOW << "[NOTICE]  " << message << RESET << '\n';
}

void printError(const string& message)
{
    cerr << RED << "[ERROR]   " << message << RESET << '\n';
}

// ---------------------------------------------------------
// 1. Lot class : one batch of produce brought by a farmer
// ---------------------------------------------------------
class Lot 
{
public:
    int lotId;
    int farmerId;
    string produceName;
    float quantity;
    float price;
    int shelf_life;   // fewer days = more urgent
    string status;       // PENDING, SCHEDULED, COLLECTED

    // Constructor
    Lot() 
    {
        lotId = 0;
        farmerId = 0;
        quantity = 0;
        price = 0;
        shelf_life = 0;
        status = "PENDING";
    }

    void display() const
    {
        cout << left
             << setw(9)  << lotId
             << setw(11) << farmerId
             << setw(18) << produceName
             << right << setw(12) << fixed << setprecision(2) << quantity
             << setw(13) << price
             << setw(15) << shelf_life
             << "   " << left << setw(12) << status << right << '\n';
    }
};

// Rule for the priority queue: smaller shelf life comes out first
struct compare_lot {
    bool operator()(const Lot& a, const Lot& b) // operator() - it overloads the function call
    // compare lot a and lot b
    {
        return a.shelf_life > b.shelf_life;
    }
};

// ---------------------------------------------------------
// 2. Procurement class : manages all lots
// ---------------------------------------------------------
class Procurement {
private:
    vector<Lot> all_lots;                                  // generate dynamic array
    priority_queue<Lot, vector<Lot>, compare_lot> pq;      
    // priority_queue - create priority queue, Lot - stores lot object, vector<Lot> - dynamic array, compare_lot - comparing, pg - queue name.
    queue<Lot> pickup_queue;                               // creates normal queue
    int next;

    // ---- Farmer ID lookup (reads Data/farmer.txt) ----
    bool farmer_exits(int id) {
        ifstream file("Data/farmer.txt");  // read info from farmer.txt file.
        if (!file)     // if file not found
        {
            printWarning("farmer.txt was not found. Check the Data folder.");
            return false;
        }
        string line;
        while (getline(file, line))    // getline() - reads on line from 'file' and store it in 'line'.
        {
            if (line.empty()) continue;    // if file is empty then continue , don't give error.
            for (int i = 0; i < line.length(); i++) {   // checks for every character in the line.
                if (line[i] == '|') line[i] = ' ';     // if it found '|' then replace it with space.
            }
            stringstream ss(line);    // converts 'line' into 'string'
            int fid;
            if (ss >> fid && fid == id)   // extract farmerID(fid) from ss i.e 'line' from file, and match that fid with the id which user entered.
            {
                return true;
            }
        }
        return false;  // if id does not match
    }
    // ------------------------------------------------------------------------------------------------------------

    // Rebuild both queues from the master list (used after loading from file)
    void rebuild_queue() 
    {
        pq = priority_queue<Lot, vector<Lot>, compare_lot>();
        pickup_queue = queue<Lot>();
        for (int i = 0; i < all_lots.size(); i++)   // goes through ever lot stored in vextor
        {
            if (all_lots[i].status == "PENDING") 
            pq.push(all_lots[i]);
            else if (all_lots[i].status == "SCHEDULED") 
            pickup_queue.push(all_lots[i]);
        }
    }

    // Update the status of a lot in the master list
    void setStatus(int lotId, string newStatus) {
        for (int i = 0; i < all_lots.size(); i++)   // goes through ever lot stored in vextor
        {
            if (all_lots[i].lotId == lotId)    // if user entered lotID matched with the stores lotID then true.
            {
                all_lots[i].status = newStatus;  // replace its status data with data which user has entered.
                return;
            }
        }
    }

public:
    Procurement() {
        next = 1;
        loadFromFile();  // it loads the previous data, that means the previous data is available when the program starts again.
    }

    // ------------------------ Add a new lot -------------------------------------
    void add_lot() {
        Lot l;          // creates lot object called as 'l'.
        printTitle("ADD A NEW PRODUCE LOT");
        cout << YELLOW << "Enter Farmer ID: " << RESET;
        cin >> l.farmerId;

        if (!farmer_exits(l.farmerId))   // if farmer ID not found in the file.
        {
            printError("Farmer ID not found. Please register the farmer first.");
            return;
        }

        cout << YELLOW << "Enter produce name (one word): " << RESET;
        cin >> l.produceName;
        do
        {
            try
            {
                cout << YELLOW << "Enter quantity (kg): " << RESET;
                cin >> l.quantity;

                if(cin.fail())
                {
                    throw invalid_argument("Invalid argument: Please enter number only!");
                }
                if (l.quantity <= 0)
                {
                    throw invalid_argument("Quantity must be greater than Zero!");
                }
                break;
            }
            catch(const exception& e)
            {
                printError(e.what());
                cin.clear();           // it cleans the cin
                cin.ignore(numeric_limits<streamsize>::max(), '\n');    // removes unwanted characters.
            }
        }
        while (true);
        
        do
        {
            try
            {
                cout << YELLOW << "Enter price per kg (Rs.): " << RESET;
                cin >> l.price;

                if (cin.fail())
                {
                    throw invalid_argument("Invalid argument: Please enter in number only!");
                }

                if (l.price <= 0)
                {
                    throw invalid_argument("Price has to be greater than Zero!");
                }
                break;
            }
            catch(const exception& e)
            {
                printError(e.what());
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
            }
            
        } while (true);
        
        do
        {
            try
            {
                cout << YELLOW << "Enter shelf life (days): " << RESET;
                cin >> l.shelf_life;

                if (cin.fail())
                {
                    throw invalid_argument("Invalid argument: Please enter in number only!");
                }

                if (l.shelf_life <= 0)
                {
                    throw invalid_argument("Shelf Life has to be greater than Zero!");
                }
                break;
            }
            catch(const exception& e)
            {
                printError(e.what());
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');

            }
            
        } while (true);
        
        

        l.lotId = next++;
        l.status = "PENDING";

        all_lots.push_back(l);   // push_back() - insert lot at the end of the vector
        pq.push(l);  // insert new lot into priority lsit
        saveToFile();   // save all lot details into lot.txt file.
        printLine('-', 86);
        printSuccess("Lot has been added successfully!");
        cout << BOLD << "  Generated Lot ID : " << l.lotId << RESET << '\n';
        cout << "  Status            : " << GREEN << "PENDING" << RESET << '\n';
        printLine('-', 86);
    }

    // ----------------------------------------------------------------------------------------------------------

    // -------------- Take most urgent lot from priority queue -> pickup queue -----------------------
    void schedulePickup() {
        if (pq.empty()) 
        {
            printWarning("There are no pending lots to schedule.");
            return;
        }
        Lot l = pq.top();       // return the highest-priority without removing it.
        pq.pop();              // remove the top element
        l.status = "SCHEDULED";
        setStatus(l.lotId, "SCHEDULED");     // update the corresponding from all_Lots
        pickup_queue.push(l);               // enter schedule lot in pickup_queue
        saveToFile();                      // update the file with the new status
        printSuccess("Pickup scheduled successfully.");
        cout << "  Lot ID     : " << l.lotId << '\n'
             << "  Produce    : " << l.produceName << '\n'
             << "  Shelf life : " << l.shelf_life << " day(s)\n";
    }

    // ------------------------------------------------------------------------------------------------------

    // ------------------ Collect the lot at the front of the pickup queue ---------------------------
    void collectNextLot() {
        if (pickup_queue.empty()) {
            printWarning("There are no lots waiting in the pickup queue.");
            return;
        }

        Lot l = pickup_queue.front();        // return the first element of the normal queue
        pickup_queue.pop();                 // remove the first element
        setStatus(l.lotId, "COLLECTED");
        saveToFile();
        printSuccess("Lot collected successfully!");
        cout << "  Lot ID   : " << l.lotId << '\n'
             << "  Produce  : " << l.produceName << '\n'
             << "  Quantity : " << l.quantity << " kg\n"
             << "  Farmer   : " << l.farmerId << '\n';
    }

    // ------------------------------------------------------------------------------------------------------

    // ---------------------------------- Display ---------------------------------------
    void show_all_lots()
{
    if (all_lots.empty())
    {
        printTitle("ALL REGISTERED PRODUCE LOTS");
        printWarning("No lots have been recorded yet.");
        return;
    }

    const int width = 86;

    // TOP BORDER
    cout << CYAN << "+" << string(width, '-') << "+" << RESET << '\n';

    // TABLE TITLE (CENTERED)
    string title = "ALL REGISTERED PRODUCE LOTS";
    int leftSpace = (width - title.length()) / 2;
    int rightSpace = width - title.length() - leftSpace;

    cout << CYAN << "|" << RESET
         << string(leftSpace, ' ')
         << BOLD << CYAN << title << RESET
         << string(rightSpace, ' ')
         << CYAN << "|" << RESET << '\n';

    // HEADER BORDER
    cout << CYAN << "+" << string(width, '-') << "+" << RESET << '\n';

    // COLUMN HEADINGS
    cout << CYAN << BOLD << "|"
         << left
         << setw(8)  << " LOT ID" << "|"
         << setw(12) << " FARMER ID" << "|"
         << setw(12) << " PRODUCE" << "|"
         << right
         << setw(10) << "QUANTITY" << "|"
         << setw(12) << "PRICE (Rs.)" << "|"
         << setw(12) << "SHELF (days)" << "|"
         << left
         << setw(12) << " STATUS" << "|"
         << RESET << '\n';

    // ROW SEPARATOR
    cout << CYAN << "+" << string(width, '-') << "+" << RESET << '\n';

    // DISPLAY ALL LOTS
    for (int i = 0; i < all_lots.size(); i++)
    {
        cout << CYAN << "|" << RESET;

        cout << left
             << setw(8) << (" " + to_string(all_lots[i].lotId))
             << CYAN << "|" << RESET

             << setw(12) << (" " + to_string(all_lots[i].farmerId))
             << CYAN << "|" << RESET

             << setw(12) << (" " + all_lots[i].produceName)
             << CYAN << "|" << RESET

             << right << fixed << setprecision(2)
             << setw(10) << all_lots[i].quantity
             << CYAN << "|" << RESET

             << setw(12) << all_lots[i].price
             << CYAN << "|" << RESET

             << setw(12) << all_lots[i].shelf_life
             << CYAN << "|" << RESET;

        // STATUS COLOR
        string statusColor = CYAN;

        if (all_lots[i].status == "COLLECTED")
            statusColor = GREEN;
        else if (all_lots[i].status == "PENDING")
            statusColor = YELLOW;
        else if (all_lots[i].status == "SCHEDULED")
            statusColor = BLUE;

        cout << left << statusColor
             << setw(12) << (" " + all_lots[i].status)
             << RESET << CYAN << "|" << RESET << '\n';
    }

    // BOTTOM BORDER
    cout << CYAN << "+" << string(width, '-') << "+" << RESET << '\n';

    // TOTAL LOTS
    cout << BOLD << " Total lots: "
         << GREEN << all_lots.size()
         << RESET << '\n';
}
    // ---------------------------------------------------------------------------------------
    
    // ---------------------------------- displays the lots waiting for pickup -------------------------
    void show_pickup_queue()
    {
        printTitle("PICKUP QUEUE - FIRST IN, FIRST OUT");
        if (pickup_queue.empty()) {
            printWarning("Pickup queue is currently empty.");
            return;
        }

        cout << BOLD << left
             << setw(9)  << "LOT ID"
             << setw(11) << "FARMER ID"
             << setw(18) << "PRODUCE"
             << right << setw(12) << "QUANTITY"
             << setw(13) << "PRICE (Rs.)"
             << setw(15) << "SHELF (days)"
             << "   " << left << setw(12) << "STATUS" << RESET << '\n';
        printLine('-', 86);

        queue<Lot> temp = pickup_queue;   // Copy so the real queue is not emptied.
        int position = 1;
        while (!temp.empty()) {
            cout << CYAN << "#" << position++ << " " << RESET;
            temp.front().display();
            temp.pop();
        }
        printLine('-', 86);
    }
    // -----------------------------------------------------------------------------------------------------

    // ------------------------------ File handling ---------------------------------------
    // Format per line: lotId farmerId produceName quantity price shelfLife status
    void saveToFile() {
        ofstream file("Data/lots.txt");          // used to write the 'lots.txt' file.
        if (!file) {
            printError("Could not open Data/lots.txt for writing.");
            return;
        }
        for (int i = 0; i < all_lots.size(); i++) {
            file << all_lots[i].lotId << " "
                 << all_lots[i].farmerId << " "
                 << all_lots[i].produceName << " "
                 << all_lots[i].quantity << " "
                 << all_lots[i].price << " "
                 << all_lots[i].shelf_life << " "
                 << all_lots[i].status << endl;
        }
        file.close();
    }

    // ---------------------------------------------------------------------------------------------

    // --------------------------- open file for reading ---------------------------------------
    void loadFromFile() {
        ifstream file("Data/lots.txt");        // reading file
        if (!file) return;               // first run: no file yet

        all_lots.clear();         // remove all existing elemt from the vector
        Lot l;
        while (file >> l.lotId >> l.farmerId >> l.produceName
                    >> l.quantity >> l.price
                    >> l.shelf_life >> l.status)    // it reads the data in same order in which it was saved.
                    {
            all_lots.push_back(l);             // stores the loaded lot in the vector array
            if (l.lotId >= next) 
                next = l.lotId + 1;
        }
        file.close();
        rebuild_queue();
    }
};

// ---------------------------------------------------------
// 3. Menu function (call this from main.cpp)
// ---------------------------------------------------------
void procurementMenu() {
    Procurement p;
    int choice;

    do {
        cout << '\n';
        printLine('=', 58);
        cout << BOLD << CYAN
             << "              FARM PROCUREMENT SYSTEM\n"
             << RESET;
        printLine('=', 58);

        cout << "  " << GREEN << "[1]" << RESET  << "  Add a new produce lot\n" ;
        cout << "  " << GREEN << "[2]" << RESET << "  Schedule next pickup (most urgent)\n";
        cout << "  " << GREEN << "[3]" << RESET << "  Collect next lot\n";
        cout << "  " << GREEN << "[4]" << RESET << "  View all registered lots\n";
        cout << "  " << GREEN << "[5]" << RESET << "  View pickup queue\n";
        cout << "  " << RED   << "[6]" << RESET << "  Back to main menu\n";
        printLine('-', 58);
        cout << YELLOW << "  Select an option (1-6): " << RESET;
        cin >> choice;

        if (cin.fail()) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            printError("Please enter a number from 1 to 6.");
            continue;
        }

        switch (choice) {
            case 1: p.add_lot(); break;
            case 2: p.schedulePickup(); break;
            case 3: p.collectNextLot(); break;
            case 4: p.show_all_lots(); break;
            case 5: p.show_pickup_queue(); break;
            case 6: printSuccess("Returning to the main menu..."); break;
            default: printError("Invalid option. Please select a number from 1 to 6.");
        }
    } while (choice != 6);
}

// ---------------------------------------------------------
// Standalone testing: compile with  g++ -DTEST_PROCUREMENT procurment.cpp
// ---------------------------------------------------------
#ifdef TEST_PROCUREMENT
int main() {
    procurementMenu();
    return 0;
}
#endif
