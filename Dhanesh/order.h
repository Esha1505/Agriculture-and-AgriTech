
#ifndef ORDER_H
#define ORDER_H

#include <iostream>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <string>
#include <vector>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <limits>

using namespace std;

struct Buyer {
    string id, name, phone, address;
};

struct Product {
    string id, name, grade;
};

// These fields and types match Member 2's Lot class.
struct Lot {
    int lotId = 0;
    string farmerId;
    string produceName;
    float quantity = 0;
    float price = 0;
    int shelf_life = 0;
    string status;
};

struct Order {
    string orderID, buyerID, produceID, grade;
    float quantity = 0;
    int priority = 1;
    string status;
};

struct Delivery {
    string deliveryID, orderID, buyerID, produceID;
    int lotID = 0;
    float quantity = 0;
    string status;
};

extern vector<Order> orders;

extern const string BUYER_FILE;
extern const string PRODUCE_FILE;
extern const string LOT_FILE;
extern const string ORDER_FILE;
extern const string DELIVERY_FILE;

string toLowerCase(string value);
string trim(string value);
string getStatusColor(string status);

vector<Buyer> loadBuyers();
vector<Product> loadProducts();
vector<Lot> loadLots();
vector<Delivery> loadDeliveries();

bool saveLots(const vector<Lot>& lots);
bool saveOrders();
bool saveDelivery(const Delivery& delivery);
bool saveAllDeliveries(const vector<Delivery>& deliveries);

void loadOrders();

string generateOrderID();
string generateDeliveryID();

bool buyerExists(const string& id, const vector<Buyer>& buyers);
Product* findProduct(const string& id, vector<Product>& products);

string getNonEmptyInput(const string& message);
float getPositiveQuantity();
int getPriority();

void placeOrder();
void displayOrders();
void searchOrder();
void cancelOrder();
void displayPriorityList();
void processDistribution();

void displayAllDeliveries(const vector<Delivery>& deliveries);
void updateDeliveryStatus(
    string deliveryID,
    string oldStatus,
    string newStatus
);
void manageDeliveries();

void showOrderReports();

#endif
