
#include "master_records.h"

int main() {
    int choice;

    do {
        cout << "\n====================================\n";
        cout << "       AGRICULTURE AND AGRITECH\n";
        cout << "       MASTER RECORD MANAGEMENT\n";
        cout << "====================================\n";

        cout << "1. Farmer Management\n";
        cout << "2. Buyer Management\n";
        cout << "3. Produce Management\n";
        cout << "0. Exit\n";

        cout << "Enter your choice: ";

        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(10000, '\n');
            cout << "Invalid input!\n";
            continue;
        }

        cin.ignore(10000, '\n');

        switch (choice) {
            case 1:
                farmerMenu();
                break;

            case 2:
                buyerMenu();
                break;

            case 3:
                produceMenu();
                break;

            case 0:
                cout << "Thank you!\n";
                break;

            default:
                cout << "Invalid choice!\n";
        }

    } while (choice != 0);

    return 0;
}
