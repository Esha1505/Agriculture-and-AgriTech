
#include "master_records.h"
#include <iomanip>
#include <cctype>

// Validate required fields
string getFarmerField(string message) {
    string value;

    while (true) {
        cout << message;
        getline(cin, value);

        if (value.empty()) {
            cout << "Field cannot be empty! Try again.\n";
        }
        else if (value.find('|') != string::npos) {
            cout << "Character | is not allowed! Try again.\n";
        }
        else {
            return value;
        }
    }
}

// Validate phone number
string getFarmerPhone() {
    string phone;

    while (true) {
        cout << "Enter Phone Number: ";
        getline(cin, phone);

        bool valid = phone.length() == 10;

        for (char ch : phone) {
            if (!isdigit(static_cast<unsigned char>(ch))) {
                valid = false;
                break;
            }
        }

        if (valid)
            return phone;

        cout << "Invalid phone! Enter exactly 10 digits.\n";
    }
}

// Generate Farmer ID automatically
string generateFarmerID(const LinkedList<Farmer>& farmers) {
    int number = 1;
    string id;

    do {
        stringstream ss;
        ss << "F" << setw(3) << setfill('0') << number;
        id = ss.str();
        number++;
    } while (farmers.exists(id));

    return id;
}

// Display Farmer records
void displayFarmers(const LinkedList<Farmer>& farmers) {
    cout << "\n";
    cout << "================================================================\n";
    cout << "                      FARMER RECORDS\n";
    cout << "================================================================\n";

    cout << left
         << setw(10) << "ID"
         << setw(20) << "NAME"
         << setw(16) << "PHONE"
         << setw(18) << "VILLAGE" << "\n";

    cout << "----------------------------------------------------------------\n";

    bool found = false;

    farmers.forEach([&found](const Farmer& f) {
        found = true;

        cout << left
             << setw(10) << f.id
             << setw(20) << f.name
             << setw(16) << f.phone
             << setw(18) << f.village << "\n";
    });

    if (!found)
        cout << "No farmer records found.\n";

    cout << "================================================================\n";
}

void farmerMenu() {
    static LinkedList<Farmer> farmers;
    static bool initialized = false;

    if (!initialized) {
        farmers.load("farmers.txt");
        initialized = true;
    }

    int choice = -1;

    do {
        cout << "\n========== FARMER MANAGEMENT ==========\n";
        cout << "1. Add Farmer\n";
        cout << "2. Display Farmers\n";
        cout << "3. Search Farmer\n";
        cout << "4. Update Farmer\n";
        cout << "5. Delete Farmer\n";
        cout << "0. Back to Main Menu\n";

        // Menu validation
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

            cout << "Invalid choice! Enter 0 to 5.\n";
        }

        Farmer f;
        string id;

        switch (choice) {

        // ADD FARMER
        case 1:
            f.id = generateFarmerID(farmers);

            cout << "\nGenerated Farmer ID: " << f.id << "\n";

            f.name = getFarmerField("Enter Farmer Name: ");
            f.phone = getFarmerPhone();
            f.village = getFarmerField("Enter Village/Location: ");

            farmers.add(f);
            farmers.save("farmers.txt");

            cout << "Farmer added successfully!\n";
            break;

        // DISPLAY FARMERS
        case 2:
            displayFarmers(farmers);
            break;

        // SEARCH FARMER
        case 3:
            id = getFarmerField("Enter Farmer ID to search: ");

            if (!farmers.search(id))
                cout << "Farmer not found!\n";
            break;

        // UPDATE FARMER
        case 4:
            id = getFarmerField("Enter Farmer ID to update: ");

            if (!farmers.exists(id)) {
                cout << "Farmer not found!\n";
                break;
            }

            f.id = id;

            cout << "\nEnter Updated Details:\n";

            f.name = getFarmerField("Enter New Name: ");
            f.phone = getFarmerPhone();
            f.village = getFarmerField("Enter New Village: ");

            farmers.update(id, f);
            farmers.save("farmers.txt");

            cout << "Farmer updated successfully!\n";
            break;

        // DELETE FARMER
        case 5:
            id = getFarmerField("Enter Farmer ID to delete: ");

            if (farmers.remove(id)) {
                farmers.save("farmers.txt");
                cout << "Farmer deleted successfully!\n";
            }
            else {
                cout << "Farmer not found!\n";
            }
            break;

        case 0:
            cout << "Returning to main menu...\n";
            break;
        }

    } while (choice != 0);
}
