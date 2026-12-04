
#include <iostream>
#include <vector>
#include <string>
#include <map>
#include <iomanip>

using namespace std;

struct Order
{
    string orderID;
    string buyerID;
    string produceID;
    string grade;
    int quantity;
    int priority;
    string status;
};

void showOrderReports(const vector<Order>& orders)
{
    cout << "\n====================================\n";
    cout << "             ORDER REPORTS\n";
    cout << "====================================\n";

    if (orders.empty())
    {
        cout << "No order records available.\n";
        return;
    }

    int totalOrders = 0;
    int pendingOrders = 0;
    int cancelledOrders = 0;
    int urgentOrders = 0;
    int normalOrders = 0;
    int totalQuantity = 0;
    int pendingQuantity = 0;

    map<string, int> buyerOrderCount;
    map<string, int> buyerQuantity;

    for (const Order& order : orders)
    {
        totalOrders++;
        totalQuantity += order.quantity;

        buyerOrderCount[order.buyerID]++;
        buyerQuantity[order.buyerID] += order.quantity;

        if (order.status == "Pending")
        {
            pendingOrders++;
            pendingQuantity += order.quantity;
        }
        else if (order.status == "Cancelled")
        {
            cancelledOrders++;
        }

        if (order.priority == 1)
            urgentOrders++;
        else
            normalOrders++;
    }

    cout << "\n========== GENERAL SUMMARY ==========\n";

    cout << left << setw(25) << "Total Orders:"
         << totalOrders << endl;

    cout << left << setw(25) << "Pending Orders:"
         << pendingOrders << endl;

    cout << left << setw(25) << "Cancelled Orders:"
         << cancelledOrders << endl;

    cout << left << setw(25) << "Urgent Orders:"
         << urgentOrders << endl;

    cout << left << setw(25) << "Normal Orders:"
         << normalOrders << endl;

    cout << left << setw(25) << "Total Quantity:"
         << totalQuantity << endl;

    cout << left << setw(25) << "Pending Quantity:"
         << pendingQuantity << endl;

    cout << "\n========== BUYER-WISE REPORT ==========\n";

    cout << left
         << setw(18) << "Buyer ID"
         << setw(18) << "Total Orders"
         << setw(18) << "Total Quantity"
         << endl;

    cout << string(54, '-') << endl;

    for (const auto& buyer : buyerOrderCount)
    {
        cout << left
             << setw(18) << buyer.first
             << setw(18) << buyer.second
             << setw(18) << buyerQuantity[buyer.first]
             << endl;
    }

    cout << "\n========== PENDING ORDERS ==========\n";

    if (pendingOrders == 0)
    {
        cout << "No pending orders.\n";
    }
    else
    {
        for (const Order& order : orders)
        {
            if (order.status == "Pending")
            {
                cout << "Order ID: " << order.orderID
                     << " | Buyer ID: " << order.buyerID
                     << " | Produce ID: " << order.produceID
                     << " | Quantity: " << order.quantity
                     << " | Priority: "
                     << (order.priority == 1 ? "Urgent" : "Normal")
                     << endl;
            }
        }
    }

    cout << "\n====================================\n";
    cout << "          END OF ORDER REPORT\n";
    cout << "====================================\n";
}
