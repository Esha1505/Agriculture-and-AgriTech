
#include "master_records.h"

void farmerMenu() {
    static LinkedList<Farmer> farmers;
    static bool initialized = false;

    if (!initialized) {
        farmers.load("farmers.txt");
        initialized = true;
    }

    int choice;

    do {
        cout << "\n========== FARMER MANAGEMENT ==========\n";
        cout << "1. Add Farmer\n";
        cout << "2. Display Farmers\n";
        cout << "3. Search Farmer\n";
        cout << "4. Update Farmer\n";
        cout << "5. Delete Farmer\n";
        cout << "0. Back to Main Menu\n";
        cout << "Enter choice: ";
        cin >> choice;
        cin.ignore(10000, '\n');

        Farmer f;
        string id;

        switch (choice) {

        case 1:
            cout << "Enter Farmer ID: ";
            getline(cin, f.id);

            if (f.id.empty() || farmers.exists(f.id)) {
                cout << "Invalid or duplicate Farmer ID!\n";
                break;
            }

            cout << "Enter Farmer Name: ";
            getline(cin, f.name);

            cout << "Enter Phone: ";
            getline(cin, f.phone);

            cout << "Enter Village/Location: ";
            getline(cin, f.village);

            if (f.name.empty() || f.phone.empty() ||
                f.village.empty()) {
                cout << "All fields are required!\n";
                break;
            }

            if (f.id.find('|') != string::npos ||
                f.name.find('|') != string::npos ||
                f.phone.find('|') != string::npos ||
                f.village.find('|') != string::npos) {
                cout << "The | character is not allowed!\n";
                break;
            }

            farmers.add(f);
            farmers.save("farmers.txt");

            cout << "Farmer added successfully!\n";
            break;

        case 2:
            cout << "\n--- FARMER RECORDS ---\n";
            farmers.display();
            break;

        case 3:
            cout << "Enter Farmer ID to search: ";
            getline(cin, id);

            if (!farmers.search(id))
                cout << "Farmer not found!\n";
            break;

        case 4:
            cout << "Enter Farmer ID to update: ";
            getline(cin, id);

            if (!farmers.exists(id)) {
                cout << "Farmer not found!\n";
                break;
            }

            f.id = id;

            cout << "Enter New Name: ";
            getline(cin, f.name);

            cout << "Enter New Phone: ";
            getline(cin, f.phone);

            cout << "Enter New Village: ";
            getline(cin, f.village);

            if (f.name.empty() || f.phone.empty() ||
                f.village.empty() ||
                f.name.find('|') != string::npos ||
                f.phone.find('|') != string::npos ||
                f.village.find('|') != string::npos) {
                cout << "Invalid field values!\n";
                break;
            }

            farmers.update(id, f);
            farmers.save("farmers.txt");

            cout << "Farmer updated successfully!\n";
            break;

        case 5:
            cout << "Enter Farmer ID to delete: ";
            getline(cin, id);

            if (farmers.remove(id)) {
                farmers.save("farmers.txt");
                cout << "Farmer deleted successfully!\n";
            } else {
                cout << "Farmer not found!\n";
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
// Framer File.
