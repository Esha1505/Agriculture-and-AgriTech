
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <iomanip>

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

// ================= PRODUCT STRUCTURE =================

struct Product {
    string id, name, grade;
};

ostream& operator<<(ostream& out, const Product& p) {
    return out << p.id << "|" << p.name << "|" << p.grade;
}

istream& operator>>(istream& in, Product& p) {
    if (!getline(in, p.id, '|') ||
        !getline(in, p.name, '|') ||
        !getline(in, p.grade)) {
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

// ================= PRODUCT FUNCTIONS =================

string getProductField(string message) {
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

string generateProductID(const LinkedList<Product>& products) {
    int maxID = 0;

    products.forEach([&](const Product& p) {
        if (p.id.length() > 1 && p.id[0] == 'P') {
            try {
                int number = stoi(p.id.substr(1));
                if (number > maxID)
                    maxID = number;
            }
            catch (...) {}
        }
    });

    string number = to_string(++maxID);

    while (number.length() < 3)
        number = "0" + number;

    return "P" + number;
}


void displayProducts(const LinkedList<Product>& products) {
    if (products.count() == 0) {
        cout << Color::YELLOW
             << "\nNo product records found.\n"
             << Color::RESET;
        return;
    }

    const string line =
        "+------------+--------------------------+------------------+";

    cout << Color::GREEN << Color::BOLD;
    cout << "\n" << line << '\n';
    cout << "|                    ALL REGISTERED PRODUCTS                     |\n";
    cout << line << '\n';
    cout << Color::CYAN;

    cout << left
         << "| " << setw(11) << "PRODUCT ID"
         << "| " << setw(25) << "PRODUCT NAME"
         << "| " << setw(17) << "GRADE" << "|\n";

    cout << Color::GREEN << line << '\n'
         << Color::RESET;

    products.forEach([](const Product& p) {
        cout << Color::WHITE
             << "| " << left << setw(11) << p.id
             << "| " << setw(25) << p.name
             << "| " << setw(17) << p.grade << "|\n"
             << Color::RESET;
    });

    cout << Color::GREEN << line << '\n'
         << Color::RESET;
}


// ================= PRODUCT MENU =================

void productMenu() {
    static LinkedList<Product> products;
    static bool loaded = false;

    if (!loaded) {
        products.load("../Data/produce.txt");
        loaded = true;
    }

    string choice;

    while (true) {
        cout << Color::BLUE << Color::BOLD;
        cout << "\n========== PRODUCT MANAGEMENT ==========\n";
        cout << Color::RESET;

        cout << "1. Add Product\n";
        cout << "2. Display Products\n";
        cout << "3. Search Product\n";
        cout << "4. Update Product\n";
        cout << "5. Delete Product\n";
        cout << "6. Back to Main Menu\n";

        cout << Color::CYAN << "Enter your choice: " << Color::RESET;
        getline(cin, choice);

        if (choice == "1") {
            Product p;

            p.id = generateProductID(products);

            cout << Color::GREEN
                 << "\nGenerated Product ID: " << p.id << '\n'
                 << Color::RESET;

            p.name = getProductField("Enter product name: ");
            p.grade = getProductField("Enter product grade: ");

            if (products.add(p)) {
                products.save("../Data/produce.txt");

                cout << Color::GREEN
                     << "\nProduct added and saved successfully!\n"
                     << Color::RESET;
            }
            else {
                cout << Color::RED
                     << "\nProduct ID already exists.\n"
                     << Color::RESET;
            }
        }

        else if (choice == "2") {
            displayProducts(products);
        }

        else if (choice == "3") {
            string id = getProductField("Enter Product ID to search: ");
            Product* found = products.search(id);

            if (found != nullptr) {
                cout << Color::GREEN << "\nProduct Found\n"
                     << Color::RESET;
                cout << "Product ID   : " << found->id << '\n';
                cout << "Product Name : " << found->name << '\n';
                cout << "Grade        : " << found->grade << '\n';
            }
            else {
                cout << Color::RED << "\nProduct not found.\n"
                     << Color::RESET;
            }
        }

        else if (choice == "4") {
            string id = getProductField("Enter Product ID to update: ");
            Product* found = products.search(id);

            if (found == nullptr) {
                cout << Color::RED << "\nProduct not found.\n"
                     << Color::RESET;
                continue;
            }

            Product updated;
            updated.id = id;

            updated.name = getProductField("Enter new product name: ");
            updated.grade = getProductField("Enter new product grade: ");

            products.update(id, updated);
            products.save("../Data/produce.txt");

            cout << Color::GREEN
                 << "\nProduct updated successfully!\n"
                 << Color::RESET;
        }

        else if (choice == "5") {
            string id = getProductField("Enter Product ID to delete: ");

            if (products.remove(id)) {
                products.save("../Data/produce.txt");

                cout << Color::GREEN
                     << "\nProduct deleted successfully!\n"
                     << Color::RESET;
            }
            else {
                cout << Color::RED
                     << "\nProduct not found.\n"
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
