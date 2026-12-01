// Buyer File.
#include "master_records.h"

void buyerMenu() {
    static LinkedList<Buyer> buyers;
    static bool initialized = false;

    if (!initialized) {
        buyers.load("buyers.txt");
        initialized = true;
    }

    int choice;

    do {
        cout << "\n========== BUYER MANAGEMENT ==========\n";
        cout << "1. Add Buyer\n";
        cout << "2. Display Buyers\n";
        cout << "3. Search Buyer\n";
        cout << "4. Update Buyer\n";
        cout << "5. Delete Buyer\n";
        cout << "0. Back to Main Menu\n";
        cout << "Enter choice: ";
        cin >> choice;
        cin.ignore(10000, '\n');

        Buyer b;
        string id;

        switch (choice) {

        case 1:
            cout << "Enter Buyer ID: ";
            getline(cin, b.id);

            if (b.id.empty() || buyers.exists(b.id)) {
                cout << "Invalid or duplicate Buyer ID!\n";
                break;
            }

            cout << "Enter Buyer Name: ";
            getline(cin, b.name);

            cout << "Enter Phone: ";
            getline(cin, b.phone);

            cout << "Enter Address: ";
            getline(cin, b.address);

            if (b.name.empty() || b.phone.empty() ||
                b.address.empty()) {
                cout << "All fields are required!\n";
                break;
            }

            if (b.id.find('|') != string::npos ||
                b.name.find('|') != string::npos ||
                b.phone.find('|') != string::npos ||
                b.address.find('|') != string::npos) {
                cout << "The | character is not allowed!\n";
                break;
            }

            buyers.add(b);
            buyers.save("buyers.txt");

            cout << "Buyer added successfully!\n";
            break;

        case 2:
            cout << "\n--- BUYER RECORDS ---\n";
            buyers.display();
            break;

        case 3:
            cout << "Enter Buyer ID to search: ";
            getline(cin, id);

            if (!buyers.search(id))
                cout << "Buyer not found!\n";
            break;

        case 4:
            cout << "Enter Buyer ID to update: ";
            getline(cin, id);

            if (!buyers.exists(id)) {
                cout << "Buyer not found!\n";
                break;
            }

            b.id = id;

            cout << "Enter New Name: ";
            getline(cin, b.name);

            cout << "Enter New Phone: ";
            getline(cin, b.phone);

            cout << "Enter New Address: ";
            getline(cin, b.address);

            if (b.name.empty() || b.phone.empty() ||
                b.address.empty() ||
                b.name.find('|') != string::npos ||
                b.phone.find('|') != string::npos ||
                b.address.find('|') != string::npos) {
                cout << "Invalid field values!\n";
                break;
            }

            buyers.update(id, b);
            buyers.save("buyers.txt");

            cout << "Buyer updated successfully!\n";
            break;

        case 5:
            cout << "Enter Buyer ID to delete: ";
            getline(cin, id);

            if (buyers.remove(id)) {
                buyers.save("buyers.txt");
                cout << "Buyer deleted successfully!\n";
            } else {
                cout << "Buyer not found!\n";
            }
            break;

        case 0:
            cout << "Returning to main menu...\n";
            break;

        default:
            cout << "Invalid choice!\n";
        }

    } while (choice != 0);
}
