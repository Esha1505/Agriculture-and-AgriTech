#ifndef PROCUREMENT_H
#define PROCUREMENT_H

#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <queue>
#include <stdexcept>
#include <limits>
#include <iomanip>

using namespace std;

// Terminal UI constants
extern const string RESET, BOLD, CYAN, GREEN, YELLOW, RED, BLUE;

// Terminal UI helper function declarations
void printLine(char symbol = '=', int width = 86);
void printTitle(const string& title);
void printSuccess(const string& message);
void printWarning(const string& message);
void printError(const string& message);

class Lot
{
public:
    int lotId;
    string farmerId;
    string produceName;
    float quantity;
    float price;
    int shelf_life;
    string status;

    Lot();
    void display() const;
};

struct compare_lot
{
    bool operator()(const Lot& a, const Lot& b);
};

class DoublyLinkedList
{
private:
    struct Node
    {
        Lot data;
        Node* prev;
        Node* next;
        Node(const Lot& value);
    };

    Node* head;
    Node* tail;
    int count;

public:
    DoublyLinkedList();
    void push_back(const Lot& value);
    Lot& operator[](int index);
    const Lot& operator[](int index) const;
    int size() const;
    bool empty() const;
    void clear();
    ~DoublyLinkedList();
    DoublyLinkedList(const DoublyLinkedList&) = delete;
    DoublyLinkedList& operator=(const DoublyLinkedList&) = delete;
};

class Procurement
{
private:
    DoublyLinkedList all_lots;
    priority_queue<Lot, vector<Lot>, compare_lot> pq;
    queue<Lot> pickup_queue;
    int next;

    bool farmer_exits(string id);
    void rebuild_queue();
    void setStatus(int lotId, string newStatus);

public:
    Procurement();
    void add_lot();
    void schedulePickup();
    void collectNextLot();
    void show_all_lots();
    void show_pickup_queue();
    void saveToFile();
    void loadFromFile();
};

void procurementMenu();

#endif
