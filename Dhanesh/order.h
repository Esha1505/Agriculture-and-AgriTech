
#ifndef ORDER_H
#define ORDER_H

#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <string>
#include <vector>
#include <queue>
#include <algorithm>
#include <functional>
#include <cctype>
#include <stdexcept>
#include <cmath>

using namespace std;

// ==========================================
// DATA STRUCTURES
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
    string quantityInfo;
};

struct Lot {
    int lotId;
    int farmerId;
    string produceName;
    float quantity;
    float price;
    int shelfLife;
    string status;
};

struct Order {
    string orderID;
    string buyerID;
    string produceID;
    string grade;
    float quantity;
    int priority;
    string status;
};

struct Delivery {
    string deliveryID;
    string orderID;
    string buyerID;
    string produceID;
    int lotID;
    float quantity;
    string status;
};

// ==========================================
// GLOBAL DATA
// ==========================================

extern vector<Order> orders;

// ==========================================
// FUNCTION DECLARATIONS
// ==========================================

string toLowerCase(string value);
string trim(string value);
string getStatusColor(string status);

vector<Buyer> loadBuyers();
vector<Product> loadProducts();
vector<Lot> loadLots();

void saveLots(const vector<Lot>& lots);

void loadOrders();
void saveOrders();

vector<Delivery> loadDeliveries();
void saveDelivery(const Delivery& d);
void saveAllDeliveries(const vector<Delivery>& deliveries);

string generateOrderID();
string generateDeliveryID();

bool buyerExists(const string& id, const vector<Buyer>& buyers);
Product* findProduct(const string& id, vector<Product>& products);
bool orderExists(const string& id);

string getNonEmptyInput(string message);
float getPositiveQuantity();
int getPriority();

void placeOrder();
void displayOrders();
void searchOrder();
void cancelOrder();
void displayPriorityList();
void processDistribution();

void displayAllDeliveries(const vector<Delivery>& deliveries);
void updateDeliveryStatus(string deliveryID, string oldStatus, string newStatus);
void manageDeliveries();

void showOrderReports();

#endif
