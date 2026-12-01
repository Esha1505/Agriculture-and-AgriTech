
#include "master_records.h"

void produceMenu() {
    static LinkedList<Produce> products;
    static bool initialized = false;

    if (!initialized) {
        products.load("produce.txt");
        initialized = true;
    }

    int choice;

    do {
        cout << "\n========== PRODUCE MANAGEMENT ==========\n";
        cout << "1. Add Produce\n";
        cout << "2. Display Produce\n";
        cout << "3. Search Produce\n";
        cout << "4. Update Produce\n";
        cout << "5. Delete Produce\n";
        cout << "0. Back to Main Menu\n";
        cout << "Enter choice: ";
        cin >> choice;
        cin.ignore(10000, '\n');

        Produce p;
        string id;

        switch (choice) {

        case 1:
            cout << "Enter Produce ID: ";
            getline(cin, p.id);

            if (p.id.empty() || products.exists(p.id)) {
                cout << "Invalid or duplicate Produce ID!\n";
                break;
            }

            cout << "Enter Crop Name: ";
            getline(cin, p.crop);

            cout << "Enter Grade: ";
            getline(cin, p.grade);

            cout << "Enter Unit: ";
            getline(cin, p.unit);

            if (p.crop.empty() || p.grade.empty() ||
                p.unit.empty()) {
                cout << "All fields are required!\n";
                break;
            }

            if (p.id.find('|') != string::npos ||
                p.crop.find('|') != string::npos ||
                p.grade.find('|') != string::npos ||
                p.unit.find('|') != string::npos) {
                cout << "The | character is not allowed!\n";
                break;
            }

            products.add(p);
            products.save("produce.txt");

            cout << "Produce added successfully!\n";
            break;

        case 2:
            cout << "\n--- PRODUCE CATALOGUE ---\n";
            products.display();
            break;

        case 3:
            cout << "Enter Produce ID to search: ";
            getline(cin, id);

            if (!products.search(id))
                cout << "Produce not found!\n";
            break;

        case 4:
            cout << "Enter Produce ID to update: ";
            getline(cin, id);

            if (!products.exists(id)) {
                cout << "Produce not found!\n";
                break;
            }

            p.id = id;

            cout << "Enter New Crop Name: ";
            getline(cin, p.crop);

            cout << "Enter New Grade: ";
            getline(cin, p.grade);

            cout << "Enter New Unit: ";
            getline(cin, p.unit);

            if (p.crop.empty() || p.grade.empty() ||
                p.unit.empty() ||
                p.crop.find('|') != string::npos ||
                p.grade.find('|') != string::npos ||
                p.unit.find('|') != string::npos) {
                cout << "Invalid field values!\n";
                break;
            }

            products.update(id, p);
            products.save("produce.txt");

            cout << "Produce updated successfully!\n";
            break;

        case 5:
            cout << "Enter Produce ID to delete: ";
            getline(cin, id);

            if (products.remove(id)) {
                products.save("produce.txt");
                cout << "Produce deleted successfully!\n";
            } else {
                cout << "Produce not found!\n";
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
// Produce File.
