
#include "order.h"

extern vector<Order> orders;

const string REPORT_LOT_FILE = "../Data/lots.txt";
const string REPORT_DELIVERY_FILE = "deliveries.txt";
const string REPORT_PRODUCE_FILE = "produce.txt";

// ==========================================
// LOAD LOTS FOR REPORTS
// ==========================================

vector<Lot> loadReportLots() {
    vector<Lot> lots;
    ifstream file(REPORT_LOT_FILE);

    if (!file.is_open()) {
        cout << "Unable to open lots file.\n";
        return lots;
    }

    Lot l;

    while (file >> l.lotId
                >> l.farmerId
                >> l.produceName
                >> l.quantity
                >> l.price
                >> l.shelfLife
                >> l.status) {
        lots.push_back(l);
    }

    file.close();
    return lots;
}

// ==========================================
// LOAD DELIVERIES FOR REPORTS
// ==========================================

vector<Delivery> loadReportDeliveries() {
    vector<Delivery> deliveries;
    ifstream file(REPORT_DELIVERY_FILE);

    if (!file.is_open()) {
        return deliveries;
    }

    string line;

    while (getline(file, line)) {
        stringstream ss(line);
        Delivery d;

        string lotText;
        string quantityText;

        getline(ss, d.deliveryID, '|');
        getline(ss, d.orderID, '|');
        getline(ss, d.buyerID, '|');
        getline(ss, d.produceID, '|');
        getline(ss, lotText, '|');
        getline(ss, quantityText, '|');
        getline(ss, d.status);

        try {
            d.lotID = stoi(lotText);
            d.quantity = stof(quantityText);
        }
        catch (...) {
            continue;
        }

        deliveries.push_back(d);
    }

    file.close();
    return deliveries;
}

// ==========================================
// ORDER SUMMARY REPORT
// ==========================================

void orderSummaryReport() {
    int total = static_cast<int>(orders.size());
    int pending = 0;
    int allocated = 0;
    int cancelled = 0;

    for (const Order& o : orders) {
        if (o.status == "Pending") {
            pending++;
        }
        else if (o.status == "Allocated") {
            allocated++;
        }
        else if (o.status == "Cancelled") {
            cancelled++;
        }
    }

    cout << "\n========== ORDER SUMMARY REPORT ==========\n";
    cout << "Total Orders      : " << total << endl;
    cout << "Pending Orders    : " << pending << endl;
    cout << "Allocated Orders  : " << allocated << endl;
    cout << "Cancelled Orders  : " << cancelled << endl;
}

// ==========================================
// ORDER STATUS REPORT
// ==========================================

void orderStatusReport() {
    cout << "\n========== ORDER STATUS REPORT ==========\n";

    if (orders.empty()) {
        cout << "No orders available.\n";
        return;
    }

    cout << left
         << setw(12) << "Order ID"
         << setw(12) << "Buyer ID"
         << setw(12) << "Produce ID"
         << setw(12) << "Quantity"
         << setw(15) << "Status"
         << endl;

    cout << string(63, '-') << endl;

    for (const Order& o : orders) {
        cout << left
             << setw(12) << o.orderID
             << setw(12) << o.buyerID
             << setw(12) << o.produceID
             << setw(12) << fixed << setprecision(2) << o.quantity
             << setw(15) << o.status
             << endl;
    }
}

// ==========================================
// DELIVERY REPORT
// ==========================================

void deliveryReport() {
    vector<Delivery> deliveries = loadReportDeliveries();

    cout << "\n========== DELIVERY REPORT ==========\n";

    if (deliveries.empty()) {
        cout << "No delivery records available.\n";
        return;
    }

    cout << left
         << setw(12) << "Delivery ID"
         << setw(12) << "Order ID"
         << setw(12) << "Buyer ID"
         << setw(12) << "Produce ID"
         << setw(10) << "Lot ID"
         << setw(12) << "Quantity"
         << setw(12) << "Status"
         << endl;

    cout << string(82, '-') << endl;

    for (const Delivery& d : deliveries) {
        cout << left
             << setw(12) << d.deliveryID
             << setw(12) << d.orderID
             << setw(12) << d.buyerID
             << setw(12) << d.produceID
             << setw(10) << d.lotID
             << setw(12) << fixed << setprecision(2) << d.quantity
             << setw(12) << d.status
             << endl;
    }
}

// ==========================================
// STOCK REPORT
// ==========================================

void stockReport() {
    vector<Lot> lots = loadReportLots();

    cout << "\n========== STOCK REPORT ==========\n";

    if (lots.empty()) {
        cout << "No lot records available.\n";
        return;
    }

    float totalStock = 0;
    float collectedStock = 0;
    float pendingStock = 0;
    float scheduledStock = 0;

    cout << left
         << setw(10) << "Lot ID"
         << setw(15) << "Produce"
         << setw(12) << "Quantity"
         << setw(12) << "Shelf Life"
         << setw(15) << "Status"
         << endl;

    cout << string(64, '-') << endl;

    for (const Lot& l : lots) {
        totalStock += l.quantity;

        if (l.status == "COLLECTED") {
            collectedStock += l.quantity;
        }
        else if (l.status == "PENDING") {
            pendingStock += l.quantity;
        }
        else if (l.status == "SCHEDULED") {
            scheduledStock += l.quantity;
        }

        cout << left
             << setw(10) << l.lotId
             << setw(15) << l.produceName
             << setw(12) << fixed << setprecision(2) << l.quantity
             << setw(12) << l.shelfLife
             << setw(15) << l.status
             << endl;
    }

    cout << "\nTotal Stock     : " << totalStock << endl;
    cout << "Collected Stock : " << collectedStock << endl;
    cout << "Pending Stock   : " << pendingStock << endl;
    cout << "Scheduled Stock : " << scheduledStock << endl;
}

// ==========================================
// MAIN REPORT MENU
// ==========================================

void showOrderReports() {
    int choice;
    string input;

    do {
        cout << "\n====================================\n";
        cout << "          ORDER REPORTS\n";
        cout << "====================================\n";
        cout << "1. Order Summary Report\n";
        cout << "2. Order Status Report\n";
        cout << "3. Delivery Report\n";
        cout << "4. Stock Report\n";
        cout << "0. Back to Main Menu\n";
        cout << "====================================\n";

        cout << "Enter your choice: ";
        getline(cin, input);

        try {
            size_t pos;
            choice = stoi(input, &pos);

            if (pos != input.size()) {
                throw invalid_argument("Invalid");
            }
        }
        catch (...) {
            cout << "Invalid choice! Try again.\n";
            continue;
        }

        switch (choice) {
            case 1:
                orderSummaryReport();
                break;

            case 2:
                orderStatusReport();
                break;

            case 3:
                deliveryReport();
                break;

            case 4:
                stockReport();
                break;

            case 0:
                cout << "Returning to main menu.\n";
                break;

            default:
                cout << "Invalid choice! Try again.\n";
        }

    } while (choice != 0);
}
