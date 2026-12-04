
#include "master_records.h"
#include <iomanip>
#include <cctype>

// Validate required fields
string getBuyerField(string message) {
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
string getBuyerPhone() {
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

// Generate Buyer ID automatically
string generateBuyerID(const LinkedList<Buyer>& buyers) {
    int number = 1;
    string id;

    do {
        stringstream ss;
        ss << "B" << setw(3) << setfill('0') << number;
        id = ss.str();
        number++;
    } while (buyers.exists(id));

    return id;
}

// Display Buyer records
void displayBuyers(const LinkedList<Buyer>& buyers) {
    cout << "\n";
    cout << "================================================================\n";
    cout << "                       BUYER RECORDS\n";
    cout << "================================================================\n";

    cout << left
         << setw(10) << "ID"
         << setw(20) << "NAME"
         << setw(16) << "PHONE"
         << setw(18) << "ADDRESS" << "\n";

    cout << "----------------------------------------------------------------\n";

    bool found = false;

    buyers.forEach([&found](const Buyer& b) {
        found = true;

        cout << left
             << setw(10) << b.id
             << setw(20) << b.name
             << setw(16) << b.phone
             << setw(18) << b.address << "\n";
    });

    if (!found)
        cout << "No buyer records found.\n";

    cout << "================================================================\n";
}

void buyerMenu() {
    static LinkedList<Buyer> buyers;
    static bool initialized = false;

    if (!initialized) {
        buyers.load("buyers.txt");
        initialized = true;
    }

    int choice = -1;

    do {
        cout << "\n========== BUYER MANAGEMENT ==========\n";
        cout << "1. Add Buyer\n";
        cout << "2. Display Buyers\n";
        cout << "3. Search Buyer\n";
        cout << "4. Update Buyer\n";
        cout << "5. Delete Buyer\n";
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

        Buyer b;
        string id;

        switch (choice) {

        // ADD BUYER
        case 1:
            b.id = generateBuyerID(buyers);

            cout << "\nGenerated Buyer ID: " << b.id << "\n";

            b.name = getBuyerField("Enter Buyer Name: ");
            b.phone = getBuyerPhone();
            b.address = getBuyerField("Enter Address: ");

            buyers.add(b);
            buyers.save("buyers.txt");

            cout << "Buyer added successfully!\n";
            break;

        // DISPLAY BUYERS
        case 2:
            displayBuyers(buyers);
            break;

        // SEARCH BUYER
        case 3:
            id = getBuyerField("Enter Buyer ID to search: ");

            if (!buyers.search(id))
                cout << "Buyer not found!\n";
            break;

        // UPDATE BUYER
        case 4:
            id = getBuyerField("Enter Buyer ID to update: ");

            if (!buyers.exists(id)) {
                cout << "Buyer not found!\n";
                break;
            }

            b.id = id;

            cout << "\nEnter Updated Details:\n";

            b.name = getBuyerField("Enter New Name: ");
            b.phone = getBuyerPhone();
            b.address = getBuyerField("Enter New Address: ");

            buyers.update(id, b);
            buyers.save("buyers.txt");

            cout << "Buyer updated successfully!\n";
            break;

        // DELETE BUYER
        case 5:
            id = getBuyerField("Enter Buyer ID to delete: ");

            if (buyers.remove(id)) {
                buyers.save("buyers.txt");
                cout << "Buyer deleted successfully!\n";
            }
            else {
                cout << "Buyer not found!\n";
            }
            break;

        case 0:
            cout << "Returning to main menu...\n";
            break;
        }

    } while (choice != 0);
}
