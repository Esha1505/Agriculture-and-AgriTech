
#include <iostream>
#include <string>

using namespace std;

// Menu function declarations
void farmerMenu();
void buyerMenu();
void productMenu();

int main() {
    string choice;

    while (true) {
        cout << "\033[36m\033[1m";
        cout << "\n============================================\n";
        cout << "       AGRICULTURE AND AGRITECH SYSTEM\n";
        cout << "============================================\n";
        cout << "\033[0m";

        cout << "\033[33m";
        cout << "1. Farmer Management\n";
        cout << "2. Buyer Management\n";
        cout << "3. Product Management\n";
        cout << "4. Exit\n";
        cout << "\033[0m";

        cout << "\033[36mEnter your choice: \033[0m";
        getline(cin, choice);

        if (choice == "1") {
            farmerMenu();
        }
        else if (choice == "2") {
            buyerMenu();
        }
        else if (choice == "3") {
            productMenu();
        }
        else if (choice == "4") {
            cout << "\033[32m"
                 << "\nThank you for using the system!\n"
                 << "\033[0m";
            break;
        }
        else {
            cout << "\033[31m"
                 << "\nInvalid choice. Please try again.\n"
                 << "\033[0m";
        }
    }

    return 0;
}
