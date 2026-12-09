
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <iomanip>
#include <cctype>

using namespace std;

// ================= COLORS =================

namespace Color {
    const string RESET = "\033[0m";
    const string RED = "\033[31m";
    const string GREEN = "\033[32m";
    const string YELLOW = "\033[33m";
    const string BLUE = "\033[34m";
    const string MAGENTA = "\033[35m";
    const string CYAN = "\033[36m";
    const string WHITE = "\033[37m";
    const string BOLD = "\033[1m";
}

// ================= FARMER STRUCTURE =================

struct Farmer {
    string id, name, phone, village;
};

ostream& operator<<(ostream& out, const Farmer& f) {
    return out << f.id << "|" << f.name << "|"
               << f.phone << "|" << f.village;
}

istream& operator>>(istream& in, Farmer& f) {
    if (!getline(in, f.id, '|') ||
        !getline(in, f.name, '|') ||
        !getline(in, f.phone, '|') ||
        !getline(in, f.village)) {
        in.setstate(ios::failbit);
    }
    return in;
}

// ================= LINKED LIST =================

template <class T>
class LinkedList {
private:
    struct Node {
        T data;
        Node* next;

        Node(const T& value) : data(value), next(nullptr) {}
    };

    Node* head;
    int total;

public:
    LinkedList() : head(nullptr), total(0) {}

    ~LinkedList() {
        clear();
    }

    void clear() {
        while (head != nullptr) {
            Node* temp = head;
            head = head->next;
            delete temp;
        }
        total = 0;
    }

    int count() const {
        return total;
    }

    bool exists(const string& id) const {
        Node* current = head;

        while (current != nullptr) {
            if (current->data.id == id)
                return true;

            current = current->next;
        }

        return false;
    }

    bool add(const T& value) {
        if (exists(value.id))
            return false;

        Node* newNode = new Node(value);

        if (head == nullptr) {
            head = newNode;
        }
        else {
            Node* current = head;

            while (current->next != nullptr)
                current = current->next;

            current->next = newNode;
        }

        total++;
        return true;
    }

    T* search(const string& id) {
        Node* current = head;

        while (current != nullptr) {
            if (current->data.id == id)
                return &current->data;

            current = current->next;
        }

        return nullptr;
    }

    bool update(const string& id, const T& updatedValue) {
        T* found = search(id);

        if (found == nullptr)
            return false;

        *found = updatedValue;
        return true;
    }

    bool remove(const string& id) {
        Node* current = head;
        Node* previous = nullptr;

        while (current != nullptr) {
            if (current->data.id == id) {
                if (previous == nullptr)
                    head = current->next;
                else
                    previous->next = current->next;

                delete current;
                total--;
                return true;
            }

            previous = current;
            current = current->next;
        }

        return false;
    }

    template <typename Function>
    void forEach(Function function) const {
        Node* current = head;

        while (current != nullptr) {
            function(current->data);
            current = current->next;
        }
    }

    void save(const string& filename) const {
        ofstream file(filename);

        if (!file.is_open()) {
            cout << Color::RED
                 << "Error: Cannot save " << filename
                 << Color::RESET << endl;
            return;
        }

        Node* current = head;

        while (current != nullptr) {
            file << current->data << '\n';
            current = current->next;
        }
    }

    void load(const string& filename) {
        ifstream file(filename);

        if (!file.is_open())
            return;

        clear();

        string line;

        while (getline(file, line)) {
            if (line.empty())
                continue;

            stringstream ss(line);
            T value;

            if (ss >> value)
                add(value);
        }
    }
};

// ================= FARMER FUNCTIONS =================

string getFarmerField(string message) {
    string value;

    while (true) {
        cout << Color::CYAN << message << Color::RESET;
        getline(cin, value);

        if (value.empty()) {
            cout << Color::RED
                 << "This field cannot be empty.\n"
                 << Color::RESET;
        }
        else if (value.find('|') != string::npos) {
            cout << Color::RED
                 << "The | symbol is not allowed.\n"
                 << Color::RESET;
        }
        else {
            return value;
        }
    }
}

string getFarmerPhone() {
    string phone;

    while (true) {
        cout << Color::CYAN
             << "Enter 10-digit phone number: "
             << Color::RESET;

        getline(cin, phone);

        bool valid = phone.length() == 10;

        for (char ch : phone) {
            if (!isdigit(static_cast<unsigned char>(ch))) {
                valid = false;
                break;
            }
        }

        if (valid)
            return phone;

        cout << Color::RED
             << "Invalid phone number. Enter exactly 10 digits.\n"
             << Color::RESET;
    }
}

string generateFarmerID(const LinkedList<Farmer>& farmers) {
    int maxID = 0;

    farmers.forEach([&](const Farmer& f) {
        if (f.id.length() > 1 && f.id[0] == 'F') {
            try {
                int number = stoi(f.id.substr(1));
                if (number > maxID)
                    maxID = number;
            }
            catch (...) {}
        }
    });

    string number = to_string(++maxID);

    while (number.length() < 3)
        number = "0" + number;

    return "F" + number;
}


void displayFarmers(const LinkedList<Farmer>& farmers) {
    if (farmers.count() == 0) {
        cout << Color::YELLOW
             << "\nNo farmer records found.\n"
             << Color::RESET;
        return;
    }

    const string line =
        "+----------+----------------------+---------------+-------------------------+";

    cout << Color::GREEN << Color::BOLD;
    cout << "\n" << line << '\n';
    cout << "|                         ALL REGISTERED FARMERS                         |\n";
    cout << line << '\n';
    cout << Color::CYAN;

    cout << left
         << "| " << setw(9) << "FARMER ID"
         << "| " << setw(21) << "NAME"
         << "| " << setw(14) << "PHONE"
         << "| " << setw(24) << "VILLAGE" << "|\n";

    cout << Color::GREEN << line << '\n'
         << Color::RESET;

    farmers.forEach([](const Farmer& f) {
        cout << Color::WHITE
             << "| " << left << setw(9) << f.id
             << "| " << setw(21) << f.name
             << "| " << setw(14) << f.phone
             << "| " << setw(24) << f.village << "|\n"
             << Color::RESET;
    });

    cout << Color::GREEN << line << '\n'
         << Color::RESET;
}

// ================= FARMER MENU =================

void farmerMenu() {
    static LinkedList<Farmer> farmers;
    static bool loaded = false;

    if (!loaded) {
        farmers.load("../Data/farmer.txt");
        loaded = true;
    }

    string choice;

    while (true) {
        cout << Color::BLUE << Color::BOLD;
        cout << "\n========== FARMER MANAGEMENT ==========\n";
        cout << Color::RESET;

        cout << "1. Add Farmer\n";
        cout << "2. Display Farmers\n";
        cout << "3. Search Farmer\n";
        cout << "4. Update Farmer\n";
        cout << "5. Delete Farmer\n";
        cout << "6. Back to Main Menu\n";

        cout << Color::CYAN << "Enter your choice: " << Color::RESET;
        getline(cin, choice);

        if (choice == "1") {
            Farmer f;

            f.id = generateFarmerID(farmers);

            cout << Color::GREEN
                 << "\nGenerated Farmer ID: " << f.id << '\n'
                 << Color::RESET;

            f.name = getFarmerField("Enter farmer name: ");
            f.phone = getFarmerPhone();
            f.village = getFarmerField("Enter village: ");

            if (farmers.add(f)) {
                farmers.save("../Data/farmer.txt");

                cout << Color::GREEN
                     << "\nFarmer added and saved successfully!\n"
                     << Color::RESET;
            }
            else {
                cout << Color::RED
                     << "\nFarmer ID already exists.\n"
                     << Color::RESET;
            }
        }

        else if (choice == "2") {
            displayFarmers(farmers);
        }

        else if (choice == "3") {
            string id = getFarmerField("Enter Farmer ID to search: ");
            Farmer* found = farmers.search(id);

            if (found != nullptr) {
                cout << Color::GREEN << "\nFarmer Found\n"
                     << Color::RESET;
                cout << "Farmer ID : " << found->id << '\n';
                cout << "Name      : " << found->name << '\n';
                cout << "Phone     : " << found->phone << '\n';
                cout << "Village   : " << found->village << '\n';
            }
            else {
                cout << Color::RED << "\nFarmer not found.\n"
                     << Color::RESET;
            }
        }

        else if (choice == "4") {
            string id = getFarmerField("Enter Farmer ID to update: ");
            Farmer* found = farmers.search(id);

            if (found == nullptr) {
                cout << Color::RED << "\nFarmer not found.\n"
                     << Color::RESET;
                continue;
            }

            Farmer updated;
            updated.id = id;
            updated.name = getFarmerField("Enter new name: ");
            updated.phone = getFarmerPhone();
            updated.village = getFarmerField("Enter new village: ");

            farmers.update(id, updated);
            farmers.save("../Data/farmer.txt");

            cout << Color::GREEN
                 << "\nFarmer updated successfully!\n"
                 << Color::RESET;
        }

        else if (choice == "5") {
            string id = getFarmerField("Enter Farmer ID to delete: ");

            if (farmers.remove(id)) {
                farmers.save("../Data/farmer.txt");

                cout << Color::GREEN
                     << "\nFarmer deleted successfully!\n"
                     << Color::RESET;
            }
            else {
                cout << Color::RED << "\nFarmer not found.\n"
                     << Color::RESET;
            }
        }

        else if (choice == "6") {
            break;
        }

        else {
            cout << Color::RED
                 << "\nInvalid choice. Try again.\n"
                 << Color::RESET;
        }
    }
}
