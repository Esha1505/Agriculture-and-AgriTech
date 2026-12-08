#include "procurment.h"
#include <filesystem>

const string RESET  = "\033[0m";
const string BOLD   = "\033[1m";
const string CYAN   = "\033[36m";
const string GREEN  = "\033[32m";
const string YELLOW = "\033[33m";
const string RED    = "\033[31m";
const string BLUE   = "\033[34m";

void printLine(char symbol, int width)
{
    cout << CYAN << string(width, symbol) << RESET << '\n';
}

void printTitle(const string& title)
{
    cout << '\n';
    printLine('=', 86);
    cout << BOLD << CYAN << "                         "
         << title << RESET << '\n';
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

Lot::Lot()
{
        lotId = 0;
        farmerId = "";
        quantity = 0;
        price = 0;
        shelf_life = 0;
        status = "PENDING";
    }

void Lot::display() const
{
        cout << left
             << setw(9) << lotId
             << setw(11) << farmerId
             << setw(18) << produceName
             << right << setw(12) << fixed << setprecision(2)
             << quantity
             << setw(13) << price
             << setw(15) << shelf_life
             << "   " << left << setw(12) << status
             << right << '\n';
    }

bool compare_lot::operator()(const Lot& a, const Lot& b)
{
        return a.shelf_life > b.shelf_life;
    }

DoublyLinkedList::DoublyLinkedList()
{
        head = nullptr;
        tail = nullptr;
        count = 0;
    }

DoublyLinkedList::Node::Node(const Lot& value)
{
            data = value;
            prev = nullptr;
            next = nullptr;
        }

void DoublyLinkedList::push_back(const Lot& value)
{
        Node* newNode = new Node(value);

        if (head == nullptr)
        {
            head = newNode;
            tail = newNode;
        }
        else
        {
            tail->next = newNode;
            newNode->prev = tail;
            tail = newNode;
        }

        count++;
    }

Lot& DoublyLinkedList::operator[](int index)
{
        if (index < 0 || index >= count)
            throw out_of_range("Invalid linked list index");

        Node* current = head;

        for (int i = 0; i < index; i++)
            current = current->next;

        return current->data;
    }

const Lot& DoublyLinkedList::operator[](int index) const
{
        if (index < 0 || index >= count)
            throw out_of_range("Invalid linked list index");

        Node* current = head;

        for (int i = 0; i < index; i++)
            current = current->next;

        return current->data;
    }

int DoublyLinkedList::size() const
{
        return count;
    }

bool DoublyLinkedList::empty() const
{
        return head == nullptr;
    }

void DoublyLinkedList::clear()
{
        Node* current = head;

        while (current != nullptr)
        {
            Node* nextNode = current->next;
            delete current;
            current = nextNode;
        }

        head = nullptr;
        tail = nullptr;
        count = 0;
    }

DoublyLinkedList::~DoublyLinkedList()
{
        clear();
    }


bool Procurement::farmer_exits(string id)
{
    ifstream file("Data/farmer.txt");

    if (!file)
    {
        printError("Cannot open farmer.txt");
        return false;
    }

    string line;

    while (getline(file, line))
    {
        if (line.empty())
            continue;

        stringstream ss(line);

        int lotId;
        string fid;

        ss >> lotId >> fid;

        if (fid == id)
        {
            file.close();
            return true;
        }
    }

    file.close();
    return false;
}


void Procurement::rebuild_queue()
{
        pq = priority_queue<Lot, vector<Lot>, compare_lot>();

        pickup_queue = queue<Lot>();

        for (int i = 0; i < all_lots.size(); i++)
        {
            if (all_lots[i].status == "PENDING")
            {
                pq.push(all_lots[i]);
            }
            else if (all_lots[i].status == "SCHEDULED")
            {
                pickup_queue.push(all_lots[i]);
            }
        }
    }

void Procurement::setStatus(int lotId, string newStatus)
{
        for (int i = 0; i < all_lots.size(); i++)
        {
            if (all_lots[i].lotId == lotId)
            {
                all_lots[i].status = newStatus;
                return;
            }
        }
    }

Procurement::Procurement()
{
        next = 1;
        loadFromFile();
    }

void Procurement::add_lot()
{
        Lot l;

        printTitle("ADD A NEW PRODUCE LOT");

        // Farmer ID
        cout << YELLOW << "Enter Farmer ID: " << RESET;
        cin >> l.farmerId;

        if (!farmer_exits(l.farmerId))
        {
            printError(
                "Farmer ID not found. Please register the farmer first."
            );
            return;
        }

        // Produce name
        cout << YELLOW
             << "Enter produce name (one word): "
             << RESET;

        cin >> l.produceName;

        // Quantity validation
        while (true)
        {
            try
            {
                cout << YELLOW << "Enter quantity (kg): " << RESET;
                cin >> l.quantity;

                if (cin.fail())
                {
                    throw invalid_argument(
                        "Invalid argument: Please enter number only!"
                    );
                }

                if (l.quantity <= 0)
                {
                    throw invalid_argument(
                        "Quantity must be greater than Zero!"
                    );
                }

                break;
            }
            catch (const exception& e)
            {
                printError(e.what());

                cin.clear();

                cin.ignore(
                    numeric_limits<streamsize>::max(), '\n'
                );
            }
        }

        // Price validation
        while (true)
        {
            try
            {
                cout << YELLOW
                     << "Enter price per kg (Rs.): "
                     << RESET;

                cin >> l.price;

                if (cin.fail())
                {
                    throw invalid_argument(
                        "Invalid argument: Please enter number only!"
                    );
                }

                if (l.price <= 0)
                {
                    throw invalid_argument(
                        "Price has to be greater than Zero!"
                    );
                }

                break;
            }
            catch (const exception& e)
            {
                printError(e.what());

                cin.clear();

                cin.ignore(
                    numeric_limits<streamsize>::max(), '\n'
                );
            }
        }

        // Shelf life validation
        while (true)
        {
            try
            {
                cout << YELLOW
                     << "Enter shelf life (days): "
                     << RESET;

                cin >> l.shelf_life;

                if (cin.fail())
                {
                    throw invalid_argument(
                        "Invalid argument: Please enter number only!"
                    );
                }

                if (l.shelf_life <= 0)
                {
                    throw invalid_argument(
                        "Shelf Life has to be greater than Zero!"
                    );
                }

                break;
            }
            catch (const exception& e)
            {
                printError(e.what());

                cin.clear();

                cin.ignore(
                    numeric_limits<streamsize>::max(), '\n'
                );
            }
        }

        // Generate Lot ID
        l.lotId = next++;

        l.status = "PENDING";

        // Insert into vector
        all_lots.push_back(l);

        // Insert into priority queue
        pq.push(l);

        // Save data
        saveToFile();

        printLine('-', 86);

        printSuccess("Lot has been added successfully!");

        cout << BOLD
             << "  Generated Lot ID : "
             << l.lotId << RESET << '\n';

        cout << "  Farmer ID         : "
             << l.farmerId << '\n';

        cout << "  Status            : "
             << GREEN << "PENDING" << RESET << '\n';

        printLine('-', 86);
    }

void Procurement::schedulePickup()
{
        if (pq.empty())
        {
            printWarning(
                "There are no pending lots to schedule."
            );
            return;
        }

        Lot l = pq.top();

        pq.pop();

        l.status = "SCHEDULED";

        setStatus(l.lotId, "SCHEDULED");

        pickup_queue.push(l);

        saveToFile();

        printSuccess("Pickup scheduled successfully.");

        cout << "  Lot ID     : " << l.lotId << '\n'
             << "  Farmer ID  : " << l.farmerId << '\n'
             << "  Produce    : " << l.produceName << '\n'
             << "  Shelf life : " << l.shelf_life
             << " day(s)\n";
    }

void Procurement::collectNextLot()
{
        if (pickup_queue.empty())
        {
            printWarning(
                "There are no lots waiting in the pickup queue."
            );
            return;
        }

        Lot l = pickup_queue.front();

        pickup_queue.pop();

        setStatus(l.lotId, "COLLECTED");

        saveToFile();

        printSuccess("Lot collected successfully!");

        cout << "  Lot ID   : " << l.lotId << '\n'
             << "  Produce  : " << l.produceName << '\n'
             << "  Quantity : " << l.quantity << " kg\n"
             << "  Farmer   : " << l.farmerId << '\n';
    }

void Procurement::show_all_lots()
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

             << setw(12) << (" " + all_lots[i].farmerId)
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

void Procurement::show_pickup_queue()
{
        printTitle("PICKUP QUEUE - FIRST IN, FIRST OUT");

        if (pickup_queue.empty())
        {
            printWarning(
                "Pickup queue is currently empty."
            );
            return;
        }

        cout << BOLD << left
             << setw(9)  << "LOT ID"
             << setw(11) << "FARMER ID"
             << setw(18) << "PRODUCE"
             << right
             << setw(12) << "QUANTITY"
             << setw(13) << "PRICE (Rs.)"
             << setw(15) << "SHELF (days)"
             << "   "
             << left << setw(12) << "STATUS"
             << RESET << '\n';

        printLine('-', 86);

        queue<Lot> temp = pickup_queue;

        int position = 1;

        while (!temp.empty())
        {
            cout << CYAN << "#" << position++
                 << " " << RESET;

            temp.front().display();

            temp.pop();
        }

        printLine('-', 86);
    }

void Procurement::saveToFile()
{
        ofstream file("Data/lots.txt");

        if (!file)
        {
            printError(
                "Could not open Data/lots.txt for writing."
            );
            return;
        }

        for (int i = 0; i < all_lots.size(); i++)
        {
            file << all_lots[i].lotId << " "
                 << all_lots[i].farmerId << " "
                 << all_lots[i].produceName << " "
                 << all_lots[i].quantity << " "
                 << all_lots[i].price << " "
                 << all_lots[i].shelf_life << " "
                 << all_lots[i].status << '\n';
        }

        file.close();
    }

void Procurement::loadFromFile()
{
        ifstream file("Data/lots.txt");

        if (!file)
            return;

        all_lots.clear();

        Lot l;

        while (file >> l.lotId
                    >> l.farmerId
                    >> l.produceName
                    >> l.quantity
                    >> l.price
                    >> l.shelf_life
                    >> l.status)
        {
            all_lots.push_back(l);

            if (l.lotId >= next)
            {
                next = l.lotId + 1;
            }
        }

        file.close();

        rebuild_queue();
    }

void procurementMenu()
{
    Procurement p;

    int choice;

    do
    {
        cout << '\n';

        printLine('=', 80);

        cout << BOLD << CYAN
             << "              Farmer Produce Procurement & Distribution Management System\n"
             << RESET;

        printLine('=', 80);

        cout << "  " << GREEN << "[1]" << RESET
             << "  Add a new produce lot\n";

        cout << "  " << GREEN << "[2]" << RESET
             << "  Schedule next pickup (most urgent)\n";

        cout << "  " << GREEN << "[3]" << RESET
             << "  Collect next lot\n";

        cout << "  " << GREEN << "[4]" << RESET
             << "  View all registered lots\n";

        cout << "  " << GREEN << "[5]" << RESET
             << "  View pickup queue\n";

        cout << "  " << GREEN << "[6]" << RESET
             << "  Back to main menu\n";

        printLine('-', 58);

        cout << YELLOW
             << "  Select an option (1-6): "
             << RESET;

        cin >> choice;

        if (cin.fail())
        {
            cin.clear();

            cin.ignore(
                numeric_limits<streamsize>::max(), '\n'
            );

            printError(
                "Please enter a number from 1 to 6."
            );

            continue;
        }

        switch (choice)
        {
            case 1:
                p.add_lot();
                break;

            case 2:
                p.schedulePickup();
                break;

            case 3:
                p.collectNextLot();
                break;

            case 4:
                p.show_all_lots();
                break;

            case 5:
                p.show_pickup_queue();
                break;

            case 6:
                printSuccess(
                    "Returning to the main menu..."
                );
                break;

            default:
                printError(
                    "Invalid option. Please select a number from 1 to 6."
                );
        }

    } while (choice != 6);
}

#ifdef TEST_PROCUREMENT
int main()
{
    procurementMenu();
    return 0;
}
#endif
