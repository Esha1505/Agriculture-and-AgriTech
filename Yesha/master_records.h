
#ifndef MASTER_RECORDS_H
#define MASTER_RECORDS_H

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
using namespace std;

// Farmer record
struct Farmer {
    string id, name, phone, village;
};

// Buyer record
struct Buyer {
    string id, name, phone, address;
};

// Produce record
struct Produce {
    string id, crop, grade, unit;
};

// File storage operators
inline ostream& operator<<(ostream& out, const Farmer& f) {
    return out << f.id << "|" << f.name << "|"
               << f.phone << "|" << f.village;
}

inline istream& operator>>(istream& in, Farmer& f) {
    if (!getline(in, f.id, '|') ||
        !getline(in, f.name, '|') ||
        !getline(in, f.phone, '|') ||
        !getline(in, f.village)) {

        in.setstate(ios::failbit);
    }

    return in;
}

inline ostream& operator<<(ostream& out, const Buyer& b) {
    return out << b.id << "|" << b.name << "|"
               << b.phone << "|" << b.address;
}

inline istream& operator>>(istream& in, Buyer& b) {
    if (!getline(in, b.id, '|') ||
        !getline(in, b.name, '|') ||
        !getline(in, b.phone, '|') ||
        !getline(in, b.address)) {

        in.setstate(ios::failbit);
    }

    return in;
}

inline ostream& operator<<(ostream& out, const Produce& p) {
    return out << p.id << "|" << p.crop << "|"
               << p.grade << "|" << p.unit;
}

inline istream& operator>>(istream& in, Produce& p) {
    if (!getline(in, p.id, '|') ||
        !getline(in, p.crop, '|') ||
        !getline(in, p.grade, '|') ||
        !getline(in, p.unit)) {

        in.setstate(ios::failbit);
    }

    return in;
}

// Generic Singly Linked List
template <class T>
class LinkedList {
private:
    struct Node {
        T data;
        Node* next;

        Node(const T& value) {
            data = value;
            next = nullptr;
        }
    };

    Node* head;

public:
    LinkedList() {
        head = nullptr;
    }

    ~LinkedList() {
        clear();
    }

    // Prevent accidental shallow copies
    LinkedList(const LinkedList&) = delete;
    LinkedList& operator=(const LinkedList&) = delete;

    void clear() {
        while (head != nullptr) {
            Node* temp = head;
            head = head->next;
            delete temp;
        }
    }

    bool exists(const string& id) const {
        Node* temp = head;

        while (temp != nullptr) {
            if (temp->data.id == id)
                return true;

            temp = temp->next;
        }

        return false;
    }

    // Add record
    bool add(const T& value) {
        if (exists(value.id))
            return false;

        Node* newNode = new Node(value);

        if (head == nullptr) {
            head = newNode;
        } else {
            Node* temp = head;

            while (temp->next != nullptr)
                temp = temp->next;

            temp->next = newNode;
        }

        return true;
    }

    // Search record
    bool search(const string& id) const {
        Node* temp = head;

        while (temp != nullptr) {
            if (temp->data.id == id) {
                cout << temp->data << endl;
                return true;
            }

            temp = temp->next;
        }

        return false;
    }

    // Update record
    bool update(const string& id, const T& updated) {
        Node* temp = head;

        while (temp != nullptr) {
            if (temp->data.id == id) {
                temp->data = updated;
                return true;
            }

            temp = temp->next;
        }

        return false;
    }

    // Delete record
    bool remove(const string& id) {
        if (head == nullptr)
            return false;

        if (head->data.id == id) {
            Node* temp = head;
            head = head->next;
            delete temp;
            return true;
        }

        Node* current = head;

        while (current->next != nullptr) {
            if (current->next->data.id == id) {
                Node* temp = current->next;
                current->next = temp->next;
                delete temp;
                return true;
            }

            current = current->next;
        }

        return false;
    }

    // Display all records
    void display() const {
        if (head == nullptr) {
            cout << "No records found.\n";
            return;
        }

        Node* temp = head;

        while (temp != nullptr) {
            cout << temp->data << endl;
            temp = temp->next;
        }
    }
    // Display records using custom formatting
template <typename Function>
void forEach(Function action) const {
    Node* temp = head;

    while (temp != nullptr) {
        action(temp->data);
        temp = temp->next;
    }
}

    // Save records into file
    void save(const string& filename) const {
        ofstream file(filename);

        if (!file) {
            cout << "Unable to open " << filename << endl;
            return;
        }

        Node* temp = head;

        while (temp != nullptr) {
            file << temp->data << '\n';
            temp = temp->next;
        }

        file.close();
    }

    // Load records from file
    void load(const string& filename) {
        clear();

        ifstream file(filename);

        if (!file)
            return;

        string line;

        while (getline(file, line)) {
            stringstream ss(line);
            T value;

            if (ss >> value) {
                if (!value.id.empty() && !exists(value.id))
                    add(value);
            }
        }

        file.close();
    }
};

// Module menu declarations
void farmerMenu();
void buyerMenu();
void produceMenu();

#endif
