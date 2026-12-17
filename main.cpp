#include <iostream>
#include <string>

// #include "Dhanesh/order.cpp"
// #include "Dhanesh/reports.cpp"
// #include "Esha/procurment.cpp"
// #include "Shani/inventory.cpp"
// #include "Yesha/buyer.cpp"
// #include "Yesha/farmer.cpp"
// #include "Yesha/main.cpp"
// #include "Yesha/produce.cpp"

using namespace std;

void farmerMenu();
void buyerMenu();
void productMenu();
void procurementMenu();
void inventoryMenu();
void orderMenu();
void showOrderReports();
void loadOrders();

namespace UI {
    const string RESET = "\033[0m";
    const string CYAN = "\033[36m";
    const string YELLOW = "\033[33m";
    const string GREEN = "\033[32m";
    const string RED = "\033[31m";
    const string BOLD = "\033[1m";

    void line(char ch = '=', int width = 64) {
        cout << CYAN << string(width, ch) << RESET << '\n';
    }
    void header() {
        cout << '\n';
        line();
        cout << BOLD << CYAN
             << "             GREENHARVEST AGRITECH SYSTEM\n" << UI::RESET;
        line();
    }
}

int main() {
    string choice;
    while (true) {
        UI::header();
        cout << UI::YELLOW
             << "  MASTER DATA\n"
             << "  1. Farmer Management\n"
             << "  2. Buyer Management\n"
             << "  3. Product Management\n\n"
             << "  OPERATIONS\n"
             << "  4. Procurement & Lot Management\n"
             << "  5. Inventory & Stock Management\n"
             << "  6. Order & Distribution Management\n\n"
             << "  REPORTS\n"
             << "  7. Reports & Analytics\n\n"
             << "  0. Exit\n" << UI::RESET;
        UI::line('-');
        cout << UI::CYAN << "Enter your choice: " << UI::RESET;
        if (!getline(cin, choice)) break;

        if (choice == "1") farmerMenu();
        else if (choice == "2") buyerMenu();
        else if (choice == "3") productMenu();
        else if (choice == "4") procurementMenu();
        else if (choice == "5") inventoryMenu();
        else if (choice == "6") orderMenu();
        else if (choice == "7") { loadOrders(); showOrderReports(); }
        else if (choice == "0") {
            cout << UI::GREEN
                 << "\nThank you for using GreenHarvest Agritech System!\n"
                 << UI::RESET;
            break;
        } else {
            cout << UI::RED << "\nInvalid choice. Enter 0-7.\n" << UI::RESET;
        }
    }
    return 0;
}
