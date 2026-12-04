
#include "master_records.h"
#include <iomanip>

// Input validation for required fields
string getProduceField(string message) {
    string value;

    while (true) {
        cout << message;
        getline(cin, value);

        if (value.empty()) {
            cout << "Field cannot be empty. Enter again!\n";
        }
        else if (value.find('|') != string::npos) {
            cout << "Character | is not allowed. Enter again!\n";
        }
        else {
            return value;
        }
    }
}

// Automatic Produce ID generation
string generateProduceID(const LinkedList<Produce>& products) {
    int number = 1;
    string id;

    do {
        stringstream ss;
        ss << "P" << setw(3) << setfill('0') << number;
        id = ss.str();
        number++;
    } while (products.exists(id));

    return id;
}

// Display Produce in table format
void displayProduces(const LinkedList<Produce>& products) {
    cout << "\n";
    cout << "==============================================================\n";
    cout << "                     PRODUCE CATALOGUE\n";
    cout << "==============================================================\n";

    cout << left
         << setw(12) << "PRODUCE ID"
         << setw(22) << "CROP NAME"
         << setw(15) << "GRADE"
         << setw(15) << "UNIT" << "\n";

    cout << "--------------------------------------------------------------\n";

    bool found = false;

    products.forEach([&found](const Produce& p) {
        found = true;

        cout << left
             << setw(12) << p.id
             << setw(22) << p.crop
             << setw(15) << p.grade
             << setw(15) << p.unit << "\n";
    });

    if (!found)
        cout << "No produce records found.\n";

    cout << "==============================================================\n";
}

void produceMenu() {
    static LinkedList<Produce> products;
    static bool initialized = false;

    if (!initialized) {
        products.load("produce.txt");
        initialized = true;
    }

    int choice = -1;

    do {
        cout << "\n========== PRODUCE MANAGEMENT ==========\n";
        cout << "1. Add Produce\n";
        cout << "2. Display Produce\n";
        cout << "3. Search Produce\n";
        cout << "4. Update Produce\n";
        cout << "5. Delete Produce\n";
        cout << "0. Back to Main Menu\n";

        // Menu input validation
        while (true) {
            string input;

            cout << "Enter choice: ";
            getline(cin, input);

            stringstream ss(input);
            char extra;

            if ((ss >> choice) && !(ss >> extra) &&
                choice >= 0 && choice <= 5) {
                break;
            }

            cout << "Invalid choice! Enter a number from 0 to 5.\n";
        }

        Produce p;
        string id;

        switch (choice) {

        // ADD PRODUCE
        case 1:
            p.id = generateProduceID(products);

            cout << "\nGenerated Produce ID: " << p.id << "\n";

            p.crop = getProduceField("Enter Crop Name: ");
            p.grade = getProduceField("Enter Grade: ");
            p.unit = getProduceField("Enter Unit: ");

            products.add(p);
            products.save("produce.txt");

            cout << "\nProduce added successfully!\n";
            break;

        // DISPLAY PRODUCE
        case 2:
            displayProduces(products);
            break;

        // SEARCH PRODUCE
        case 3:
            id = getProduceField("Enter Produce ID to search: ");

            if (!products.search(id))
                cout << "Produce not found!\n";
            break;

        // UPDATE PRODUCE
        case 4:
            id = getProduceField("Enter Produce ID to update: ");

            if (!products.exists(id)) {
                cout << "Produce not found!\n";
                break;
            }

            p.id = id;

            cout << "\nEnter Updated Details:\n";

            p.crop = getProduceField("Enter New Crop Name: ");
            p.grade = getProduceField("Enter New Grade: ");
            p.unit = getProduceField("Enter New Unit: ");

            products.update(id, p);
            products.save("produce.txt");

            cout << "\nProduce updated successfully!\n";
            break;

        // DELETE PRODUCE
        case 5:
            id = getProduceField("Enter Produce ID to delete: ");

            if (products.remove(id)) {
                products.save("produce.txt");
                cout << "Produce deleted successfully!\n";
            }
            else {
                cout << "Produce not found!\n";
            }
            break;

        case 0:
            cout << "Returning to main menu...\n";
            break;
        }

    } while (choice != 0);
}
