
#include <iostream>
#include <iomanip>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <map>
#include <set>
#include <cmath>

using namespace std;

// Structures shared with order.cpp

struct Buyer {
    string id, name, phone, address;
};

struct Product {
    string id, name, grade;
};

struct Lot {
    int lotId = 0;
    string farmerId;
    string produceName;
    float quantity = 0.0f;
    float price = 0.0f;
    int shelf_life = 0;
    string status;
};

struct Order {
    string orderID, buyerID, produceID, grade;
    float quantity = 0.0f;
    int priority = 1;
    string status;
};

struct Delivery {
    string deliveryID, orderID, buyerID, produceID;
    int lotID = 0;
    float quantity = 0.0f;
    string status;
};

// Variables and functions defined in order.cpp

extern vector<Order> orders;

string toLowerCase(string value);

vector<Buyer> loadBuyers();
vector<Product> loadProducts();
vector<Lot> loadLots();
vector<Delivery> loadDeliveries();

// Console colors
#define RESET   "\033[0m"
#define TITLE   "\033[1;36m"
#define GREEN   "\033[1;32m"
#define CYAN    "\033[1;36m"
#define BOLD    "\033[1m"
#define WARNING "\033[1;33m"
#define SUCCESS "\033[1;32m"
#define ERROR   "\033[1;31m"

// ======================================================
// COMMON BORDERED TABLE FUNCTION — ADDED
// ======================================================

static void printReportBoxTable(
    const string& title,
    const vector<string>& headers,
    const vector<vector<string>>& rows,
    const vector<int>& widths
) {
    if (headers.size() != widths.size()) return;

    int totalWidth = 0;

    for (int w : widths)
        totalWidth += w + 3;

    if (!widths.empty())
        totalWidth++;

    auto printBorder = [&]() {
        cout << CYAN << "+";

        for (int w : widths)
            cout << string(w + 2, '-') << "+";

        cout << RESET << '\n';
    };

    auto printRow = [&](const vector<string>& cells, bool header) {
        cout << CYAN << "|";

        for (size_t i = 0; i < widths.size(); i++) {
            string value = (i < cells.size()) ? cells[i] : "";

            if (value.length() > static_cast<size_t>(widths[i]))
                value = value.substr(0, widths[i]);

            cout << RESET << " ";

            if (header)
                cout << BOLD << CYAN;

            cout << left << setw(widths[i]) << value
                 << RESET << " " << CYAN << "|";
        }

        cout << RESET << '\n';
    };

    printBorder();

    int titlePadding = max(
        0,
        totalWidth - 2 - static_cast<int>(title.length())
    );

    int leftPadding = titlePadding / 2;
    int rightPadding = titlePadding - leftPadding;

    cout << CYAN << "|" << RESET
         << string(leftPadding, ' ')
         << BOLD << CYAN << title << RESET
         << string(rightPadding, ' ')
         << CYAN << "|" << RESET << '\n';

    printBorder();
    printRow(headers, true);
    printBorder();

    for (const auto& row : rows)
        printRow(row, false);

    printBorder();
}

// ======================================================
// REPORT CONFIGURATION
// ======================================================

static const int GRAPH_WIDTH = 30;
static const float LOW_STOCK_LIMIT = 10.0f;
static const int EXPIRY_WARNING_DAYS = 3;

// ======================================================
// REPORT DATA STRUCTURES
// ======================================================

struct ProduceReport {
    string produceID;
    string produceName;

    float requestedQuantity = 0;
    float fulfilledQuantity = 0;
    int orderCount = 0;
    int pendingCount = 0;
    int allocatedCount = 0;
};

struct BuyerReport {
    string buyerID;
    string buyerName;

    int totalOrders = 0;
    int pendingOrders = 0;
    int allocatedOrders = 0;
    int cancelledOrders = 0;

    float requestedQuantity = 0;
    float fulfilledQuantity = 0;
};

struct StockReport {
    string produceName;

    float totalStock = 0;
    float collectedStock = 0;
    float pendingStock = 0;
    float scheduledStock = 0;

    int lotCount = 0;
};

// ======================================================
// COMMON DISPLAY FUNCTIONS
// ======================================================

static void reportTitle(const string& title) {
    cout << "\n" << TITLE
         << "\n============================================================\n"
         << "                 " << title << "\n"
         << "============================================================\n"
         << RESET;
}

static void reportLine() {
    cout << string(75, '-') << '\n';
}

static void printBar(
    const string& label,
    float value,
    float maximum,
    const string& unit = ""
) {
    int barLength = 0;

    if (maximum > 0 && value > 0) {
        barLength = static_cast<int>(
            (value / maximum) * GRAPH_WIDTH
        );

        if (barLength == 0)
            barLength = 1;
    }

    cout << left << setw(18) << label
         << " | ";

    cout << GREEN;

    for (int i = 0; i < barLength; i++)
        cout << "#";

    cout << RESET;

    cout << " " << fixed << setprecision(2)
         << value << unit << '\n';
}

static void printCountBar(
    const string& label,
    int value,
    int maximum
) {
    int barLength = 0;

    if (maximum > 0 && value > 0) {
        barLength = static_cast<int>(
            (static_cast<float>(value) / maximum)
            * GRAPH_WIDTH
        );

        if (barLength == 0)
            barLength = 1;
    }

    cout << left << setw(18) << label
         << " | ";

    cout << CYAN;

    for (int i = 0; i < barLength; i++)
        cout << "#";

    cout << RESET << " " << value << '\n';
}

static string getPriorityName(int priority) {
    if (priority == 1) return "High";
    if (priority == 2) return "Medium";
    if (priority == 3) return "Low";

    return "Unknown";
}

static float percentage(float part, float total) {
    if (total <= 0)
        return 0;

    return (part / total) * 100.0f;
}

// ======================================================
// REPORT DATA LOADING
// ======================================================

// Orders are already loaded into the global orders vector
// by loadOrders() in order.cpp.
//
// The following functions use the existing project loaders.

static vector<Buyer> getReportBuyers() {
    return loadBuyers();
}

static vector<Product> getReportProducts() {
    return loadProducts();
}

static vector<Lot> getReportLots() {
    return loadLots();
}

static vector<Delivery> getReportDeliveries() {
    return loadDeliveries();
}

// ======================================================
// LOOKUP FUNCTIONS
// ======================================================

static string getBuyerName(
    const string& buyerID,
    const vector<Buyer>& buyers
) {
    for (const Buyer& b : buyers) {
        if (toLowerCase(b.id) == toLowerCase(buyerID))
            return b.name;
    }

    return "Unknown";
}

static string getProduceName(
    const string& produceID,
    const vector<Product>& products
) {
    for (const Product& p : products) {
        if (toLowerCase(p.id) == toLowerCase(produceID))
            return p.name;
    }

    return "Unknown";
}

static bool hasDelivery(
    const string& orderID,
    const vector<Delivery>& deliveries
) {
    for (const Delivery& d : deliveries) {
        if (toLowerCase(d.orderID) == toLowerCase(orderID))
            return true;
    }

    return false;
}

// ======================================================
// BUILD STOCK REPORT
// ======================================================

static vector<StockReport> buildStockReport(
    const vector<Lot>& lots
) {
    map<string, StockReport> stockMap;

    for (const Lot& lot : lots) {
        string key = toLowerCase(lot.produceName);

        StockReport& s = stockMap[key];

        s.produceName = lot.produceName;
        s.totalStock += lot.quantity;
        s.lotCount++;

        string status = toLowerCase(lot.status);

        if (status == "collected")
            s.collectedStock += lot.quantity;
        else if (status == "pending")
            s.pendingStock += lot.quantity;
        else if (status == "scheduled")
            s.scheduledStock += lot.quantity;
    }

    vector<StockReport> result;

    for (const auto& entry : stockMap)
        result.push_back(entry.second);

    return result;
}

// ======================================================
// BUILD PRODUCE DEMAND REPORT
// ======================================================

static vector<ProduceReport> buildProduceReport(
    const vector<Product>& products
) {
    map<string, ProduceReport> reportMap;

    for (const Product& p : products) {
        string key = toLowerCase(p.id);

        reportMap[key].produceID = p.id;
        reportMap[key].produceName = p.name;
    }

    for (const Order& o : orders) {
        string key = toLowerCase(o.produceID);

        ProduceReport& r = reportMap[key];

        r.produceID = o.produceID;

        if (r.produceName.empty())
            r.produceName = o.produceID;

        string status = toLowerCase(o.status);

        // Cancelled orders are excluded from active demand.
        if (status == "cancelled")
            continue;

        r.orderCount++;
        r.requestedQuantity += o.quantity;

        if (status == "pending")
            r.pendingCount++;

        else if (status == "allocated") {
            r.allocatedCount++;
            r.fulfilledQuantity += o.quantity;
        }
    }

    vector<ProduceReport> result;

    for (const auto& entry : reportMap)
        result.push_back(entry.second);

    return result;
}

// ======================================================
// BUILD BUYER REPORT
// ======================================================

static vector<BuyerReport> buildBuyerReport(
    const vector<Buyer>& buyers
) {
    map<string, BuyerReport> reportMap;

    for (const Buyer& b : buyers) {
        string key = toLowerCase(b.id);

        reportMap[key].buyerID = b.id;
        reportMap[key].buyerName = b.name;
    }

    for (const Order& o : orders) {
        string key = toLowerCase(o.buyerID);

        BuyerReport& r = reportMap[key];

        r.buyerID = o.buyerID;

        if (r.buyerName.empty())
            r.buyerName = o.buyerID;

        r.totalOrders++;

        string status = toLowerCase(o.status);

        if (status == "pending") {
            r.pendingOrders++;
            r.requestedQuantity += o.quantity;
        }
        else if (status == "allocated") {
            r.allocatedOrders++;
            r.requestedQuantity += o.quantity;
            r.fulfilledQuantity += o.quantity;
        }
        else if (status == "cancelled") {
            r.cancelledOrders++;
        }
    }

    vector<BuyerReport> result;

    for (const auto& entry : reportMap)
        result.push_back(entry.second);

    return result;
}

// ======================================================
// 1. OVERALL DASHBOARD
// ======================================================

static void overallDashboard() {
    vector<Lot> lots = getReportLots();
    vector<Delivery> deliveries = getReportDeliveries();

    int pending = 0;
    int allocated = 0;
    int cancelled = 0;

    float requestedQuantity = 0;
    float fulfilledQuantity = 0;
    float remainingStock = 0;
    float collectedStock = 0;

    for (const Order& o : orders) {
        string status = toLowerCase(o.status);

        if (status == "pending") {
            pending++;
            requestedQuantity += o.quantity;
        }
        else if (status == "allocated") {
            allocated++;
            requestedQuantity += o.quantity;
            fulfilledQuantity += o.quantity;
        }
        else if (status == "cancelled") {
            cancelled++;
        }
    }

    for (const Lot& l : lots) {
        remainingStock += l.quantity;

        if (toLowerCase(l.status) == "collected")
            collectedStock += l.quantity;
    }

    int deliveryPending = 0;
    int dispatched = 0;
    int delivered = 0;

    for (const Delivery& d : deliveries) {
        string status = toLowerCase(d.status);

        if (status == "pending")
            deliveryPending++;
        else if (status == "dispatched")
            dispatched++;
        else if (status == "delivered")
            delivered++;
    }

    reportTitle("OVERALL MANAGEMENT DASHBOARD");

    cout << BOLD << "\nORDER OVERVIEW\n" << RESET;

    cout << "Total Orders          : " << orders.size() << '\n';
    cout << "Pending Orders        : " << pending << '\n';
    cout << "Allocated Orders      : " << allocated << '\n';
    cout << "Cancelled Orders      : " << cancelled << '\n';

    reportLine();

    cout << BOLD << "\nINVENTORY OVERVIEW\n" << RESET;

    cout << "Total Registered Lots : " << lots.size() << '\n';
    cout << "Remaining Stock       : "
         << fixed << setprecision(2)
         << remainingStock << " kg\n";

    cout << "Collected Stock       : "
         << collectedStock << " kg\n";

    reportLine();

    cout << BOLD << "\nDELIVERY OVERVIEW\n" << RESET;

    cout << "Total Deliveries      : " << deliveries.size() << '\n';
    cout << "Pending Deliveries    : " << deliveryPending << '\n';
    cout << "Dispatched Deliveries : " << dispatched << '\n';
    cout << "Delivered Deliveries  : " << delivered << '\n';

    reportLine();

    cout << BOLD << "\nPERFORMANCE INDICATORS\n" << RESET;

    cout << "Order Allocation Rate : "
         << percentage(allocated, orders.size())
         << "%\n";

    cout << "Delivery Completion  : "
         << percentage(delivered, deliveries.size())
         << "%\n";

    cout << "Quantity Fulfilment   : "
         << percentage(fulfilledQuantity, requestedQuantity)
         << "%\n";
}

// ======================================================
// 2. ORDER STATUS ANALYSIS
// ======================================================

static void orderStatusReport() {
    int pending = 0;
    int allocated = 0;
    int cancelled = 0;

    for (const Order& o : orders) {
        string status = toLowerCase(o.status);

        if (status == "pending")
            pending++;
        else if (status == "allocated")
            allocated++;
        else if (status == "cancelled")
            cancelled++;
    }

    int maximum = max(pending, max(allocated, cancelled));

    reportTitle("ORDER STATUS ANALYSIS");

    cout << "\nTotal Orders: " << orders.size() << "\n\n";

    printCountBar("Pending", pending, maximum);
    printCountBar("Allocated", allocated, maximum);
    printCountBar("Cancelled", cancelled, maximum);

    reportLine();

    cout << "Pending Percentage   : "
         << percentage(pending, orders.size()) << "%\n";

    cout << "Allocated Percentage : "
         << percentage(allocated, orders.size()) << "%\n";

    cout << "Cancelled Percentage : "
         << percentage(cancelled, orders.size()) << "%\n";
}

// ======================================================
// 3. STOCK AVAILABILITY REPORT
// ======================================================

static void stockReport() {
    vector<Lot> lots = getReportLots();

    reportTitle("STOCK AVAILABILITY REPORT");

    if (lots.empty()) {
        cout << WARNING << "No lot records available.\n" << RESET;
        return;
    }

    vector<StockReport> stock = buildStockReport(lots);

    float maximum = 0;
    float totalStock = 0;
    float collected = 0;
    float pending = 0;
    float scheduled = 0;

    for (const StockReport& s : stock) {
        maximum = max(maximum, s.totalStock);

        totalStock += s.totalStock;
        collected += s.collectedStock;
        pending += s.pendingStock;
        scheduled += s.scheduledStock;
    }

    cout << "\nPRODUCE-WISE REMAINING STOCK\n\n";

    for (const StockReport& s : stock) {
        printBar(
            s.produceName,
            s.totalStock,
            maximum,
            " kg"
        );
    }

    reportLine();

    cout << "\nSTOCK SUMMARY\n";

    cout << "Total Remaining Stock : "
         << totalStock << " kg\n";

    cout << "Collected Stock       : "
         << collected << " kg\n";

    cout << "Pending Lot Stock     : "
         << pending << " kg\n";

    cout << "Scheduled Lot Stock   : "
         << scheduled << " kg\n";

    cout << "\nDETAILED LOT INFORMATION\n\n";

    vector<vector<string>> lotRows;

    for (const Lot& l : lots) {
        ostringstream quantity;
        quantity << fixed << setprecision(2)
                 << l.quantity << " kg";

        lotRows.push_back({
            to_string(l.lotId),
            l.produceName,
            quantity.str(),
            to_string(l.shelf_life),
            l.status
        });
    }

    printReportBoxTable(
        "DETAILED LOT INFORMATION",
        {"Lot ID", "Produce", "Remaining", "Shelf Life", "Status"},
        lotRows,
        {10, 16, 14, 12, 15}
    );
}

// ======================================================
// 4. PRODUCE-WISE DEMAND ANALYSIS
// ======================================================

static void produceDemandReport() {
    vector<Product> products = getReportProducts();

    vector<ProduceReport> report =
        buildProduceReport(products);

    reportTitle("PRODUCE-WISE DEMAND ANALYSIS");

    if (report.empty()) {
        cout << WARNING << "No produce or order records found.\n"
             << RESET;
        return;
    }

    float maximumDemand = 0;
    float totalDemand = 0;

    int highestIndex = -1;

    for (int i = 0; i < static_cast<int>(report.size()); i++) {
        totalDemand += report[i].requestedQuantity;

        if (report[i].requestedQuantity > maximumDemand) {
            maximumDemand = report[i].requestedQuantity;
            highestIndex = i;
        }
    }

    cout << "\nDEMAND GRAPH (kg)\n\n";

    for (const ProduceReport& r : report) {
        printBar(
            r.produceName,
            r.requestedQuantity,
            maximumDemand,
            " kg"
        );
    }

    reportLine();

    cout << "\nDEMAND DETAILS\n\n";

    vector<vector<string>> demandRows;

    for (const ProduceReport& r : report) {
        ostringstream demand;
        demand << fixed << setprecision(2)
               << r.requestedQuantity;

        demandRows.push_back({
            r.produceID,
            r.produceName,
            to_string(r.orderCount),
            demand.str(),
            to_string(r.allocatedCount),
            to_string(r.pendingCount)
        });
    }

    printReportBoxTable(
        "PRODUCE DEMAND DETAILS",
        {"Produce ID", "Produce", "Orders",
         "Demand (kg)", "Fulfilled", "Pending"},
        demandRows,
        {14, 17, 12, 15, 14, 12}
    );

    reportLine();

    cout << "Total Active Demand: "
         << totalDemand << " kg\n";

    if (highestIndex != -1) {
        cout << SUCCESS
             << "Highest Demand Produce: "
             << report[highestIndex].produceName
             << " (" << report[highestIndex].requestedQuantity
             << " kg)\n"
             << RESET;
    }
}

// ======================================================
// 5. BUYER FULFILMENT REPORT
// ======================================================

static void buyerFulfilmentReport() {
    vector<Buyer> buyers = getReportBuyers();

    vector<BuyerReport> report =
        buildBuyerReport(buyers);

    reportTitle("BUYER FULFILMENT REPORT");

    if (report.empty()) {
        cout << WARNING << "No buyer records found.\n" << RESET;
        return;
    }

    vector<vector<string>> buyerRows;

    float totalRequested = 0;
    float totalFulfilled = 0;

    int mostActiveIndex = -1;
    int maximumOrders = 0;

    for (int i = 0; i < static_cast<int>(report.size()); i++) {
        const BuyerReport& b = report[i];

        totalRequested += b.requestedQuantity;
        totalFulfilled += b.fulfilledQuantity;

        if (b.totalOrders > maximumOrders) {
            maximumOrders = b.totalOrders;
            mostActiveIndex = i;
        }

        ostringstream requested, fulfilled;

        requested << fixed << setprecision(2)
                  << b.requestedQuantity;

        fulfilled << fixed << setprecision(2)
                  << b.fulfilledQuantity;

        buyerRows.push_back({
            b.buyerID,
            b.buyerName,
            to_string(b.totalOrders),
            to_string(b.pendingOrders),
            to_string(b.allocatedOrders),
            requested.str(),
            fulfilled.str()
        });
    }

    printReportBoxTable(
        "BUYER FULFILMENT DETAILS",
        {"Buyer ID", "Buyer Name", "Orders", "Pending",
         "Allocated", "Requested", "Fulfilled"},
        buyerRows,
        {12, 20, 10, 10, 12, 14, 14}
    );

    reportLine();

    cout << "Total Requested Quantity : "
         << totalRequested << " kg\n";

    cout << "Total Fulfilled Quantity : "
         << totalFulfilled << " kg\n";

    cout << "Overall Fulfilment       : "
         << percentage(totalFulfilled, totalRequested)
         << "%\n";

    if (mostActiveIndex != -1) {
        cout << SUCCESS
             << "Most Active Buyer       : "
             << report[mostActiveIndex].buyerName
             << " (" << maximumOrders << " orders)\n"
             << RESET;
    }
}

// ======================================================
// 6. DELIVERY PERFORMANCE REPORT
// ======================================================

static void deliveryPerformanceReport() {
    vector<Delivery> deliveries = getReportDeliveries();

    reportTitle("DELIVERY PERFORMANCE REPORT");

    if (deliveries.empty()) {
        cout << WARNING << "No delivery records available.\n"
             << RESET;
        return;
    }

    int pending = 0;
    int dispatched = 0;
    int delivered = 0;

    float totalDeliveredQuantity = 0;

    for (const Delivery& d : deliveries) {
        string status = toLowerCase(d.status);

        if (status == "pending")
            pending++;
        else if (status == "dispatched")
            dispatched++;
        else if (status == "delivered") {
            delivered++;
            totalDeliveredQuantity += d.quantity;
        }
    }

    int maximum = max(pending, max(dispatched, delivered));

    cout << "\nDELIVERY STATUS GRAPH\n\n";

    printCountBar("Pending", pending, maximum);
    printCountBar("Dispatched", dispatched, maximum);
    printCountBar("Delivered", delivered, maximum);

    reportLine();

    cout << "Total Deliveries        : " << deliveries.size() << '\n';

    cout << "Pending Deliveries      : " << pending << '\n';

    cout << "Dispatched Deliveries   : " << dispatched << '\n';

    cout << "Delivered Deliveries    : " << delivered << '\n';

    cout << "Completion Percentage   : "
         << percentage(delivered, deliveries.size())
         << "%\n";

    cout << "Quantity Delivered      : "
         << fixed << setprecision(2)
         << totalDeliveredQuantity << " kg\n";

    cout << "\nDELIVERY RECORDS\n\n";

    vector<vector<string>> deliveryRows;

    for (const Delivery& d : deliveries) {
        ostringstream quantity;
        quantity << fixed << setprecision(2)
                 << d.quantity << " kg";

        deliveryRows.push_back({
            d.deliveryID,
            d.orderID,
            d.buyerID,
            d.produceID,
            quantity.str(),
            d.status
        });
    }

    printReportBoxTable(
        "DELIVERY RECORDS",
        {"Delivery ID", "Order ID", "Buyer ID",
         "Produce ID", "Quantity", "Status"},
        deliveryRows,
        {13, 13, 13, 13, 14, 15}
    );
}

// ======================================================
// 7. INVENTORY ALERTS
// ======================================================

static void inventoryAlertsReport() {
    vector<Lot> lots = getReportLots();

    reportTitle("INVENTORY ALERTS");

    if (lots.empty()) {
        cout << WARNING << "No lot records available.\n" << RESET;
        return;
    }

    int lowStock = 0;
    int zeroStock = 0;
    int expiryWarning = 0;
    int pendingCollection = 0;

    cout << "\nLOW STOCK ALERTS\n\n";

    bool found = false;

    for (const Lot& l : lots) {
        if (toLowerCase(l.status) == "collected" &&
            l.quantity > 0 &&
            l.quantity <= LOW_STOCK_LIMIT) {

            found = true;
            lowStock++;

            cout << WARNING
                 << "Lot " << l.lotId
                 << " | " << l.produceName
                 << " | Remaining: " << l.quantity << " kg\n"
                 << RESET;
        }
    }

    if (!found)
        cout << SUCCESS << "No low-stock collected lots.\n" << RESET;

    reportLine();

    cout << "\nZERO STOCK LOTS\n\n";

    found = false;

    for (const Lot& l : lots) {
        if (l.quantity <= 0) {
            found = true;
            zeroStock++;

            cout << ERROR
                 << "Lot " << l.lotId
                 << " | " << l.produceName
                 << " | Quantity: " << l.quantity << " kg\n"
                 << RESET;
        }
    }

    if (!found)
        cout << SUCCESS << "No zero-stock lots.\n" << RESET;

    reportLine();

    cout << "\nSHELF LIFE ALERTS\n\n";

    found = false;

    for (const Lot& l : lots) {
        if (toLowerCase(l.status) == "collected" &&
            l.quantity > 0 &&
            l.shelf_life <= EXPIRY_WARNING_DAYS) {

            found = true;
            expiryWarning++;

            cout << WARNING
                 << "Lot " << l.lotId
                 << " | " << l.produceName
                 << " | Shelf life: " << l.shelf_life
                 << " days\n"
                 << RESET;
        }
    }

    if (!found)
        cout << SUCCESS << "No lots nearing the shelf-life limit.\n"
             << RESET;

    reportLine();

    cout << "\nPENDING COLLECTION LOTS\n\n";

    found = false;

    for (const Lot& l : lots) {
        if (toLowerCase(l.status) == "pending") {
            found = true;
            pendingCollection++;

            cout << WARNING
                 << "Lot " << l.lotId
                 << " | " << l.produceName
                 << " | Quantity: " << l.quantity << " kg\n"
                 << RESET;
        }
    }

    if (!found)
        cout << SUCCESS << "No pending collection lots.\n" << RESET;

    reportLine();

    cout << "\nALERT SUMMARY\n";

    cout << "Low Stock Lots          : " << lowStock << '\n';
    cout << "Zero Stock Lots         : " << zeroStock << '\n';
    cout << "Shelf Life Warnings     : " << expiryWarning << '\n';
    cout << "Pending Collection Lots : " << pendingCollection << '\n';

    cout << "\nNote: Shelf-life warnings use the shelf_life value stored "
         << "in lots.txt.\n";
    cout << "They are not calendar-based expiry predictions.\n";
}

// ======================================================
// 8. COMPLETE MANAGEMENT REPORT
// ======================================================

static void completeManagementReport() {
    reportTitle("COMPLETE MANAGEMENT REPORT");

    cout << "\n"
         << BOLD << "SECTION 1: ORDER SUMMARY\n" << RESET;

    int pending = 0;
    int allocated = 0;
    int cancelled = 0;

    float activeDemand = 0;
    float fulfilledQuantity = 0;

    for (const Order& o : orders) {
        string status = toLowerCase(o.status);

        if (status == "pending") {
            pending++;
            activeDemand += o.quantity;
        }
        else if (status == "allocated") {
            allocated++;
            activeDemand += o.quantity;
            fulfilledQuantity += o.quantity;
        }
        else if (status == "cancelled") {
            cancelled++;
        }
    }

    cout << "Total Orders     : " << orders.size() << '\n';
    cout << "Pending          : " << pending << '\n';
    cout << "Allocated        : " << allocated << '\n';
    cout << "Cancelled        : " << cancelled << '\n';

    reportLine();

    cout << "\n"
         << BOLD << "SECTION 2: INVENTORY SUMMARY\n" << RESET;

    vector<Lot> lots = getReportLots();

    float totalStock = 0;
    float collectedStock = 0;

    for (const Lot& l : lots) {
        totalStock += l.quantity;

        if (toLowerCase(l.status) == "collected")
            collectedStock += l.quantity;
    }

    cout << "Total Lots       : " << lots.size() << '\n';

    cout << "Remaining Stock  : "
         << fixed << setprecision(2)
         << totalStock << " kg\n";

    cout << "Collected Stock  : "
         << collectedStock << " kg\n";

    reportLine();

    cout << "\n"
         << BOLD << "SECTION 3: DELIVERY SUMMARY\n" << RESET;

    vector<Delivery> deliveries = getReportDeliveries();

    int delivered = 0;
    int dispatched = 0;
    int deliveryPending = 0;

    for (const Delivery& d : deliveries) {
        string status = toLowerCase(d.status);

        if (status == "delivered")
            delivered++;
        else if (status == "dispatched")
            dispatched++;
        else if (status == "pending")
            deliveryPending++;
    }

    cout << "Total Deliveries : " << deliveries.size() << '\n';
    cout << "Delivered        : " << delivered << '\n';
    cout << "Dispatched       : " << dispatched << '\n';
    cout << "Pending          : " << deliveryPending << '\n';

    reportLine();

    cout << "\n"
         << BOLD << "SECTION 4: PERFORMANCE SUMMARY\n" << RESET;

    cout << "Order Allocation Rate : "
         << percentage(allocated, orders.size())
         << "%\n";

    cout << "Quantity Fulfilment   : "
         << percentage(fulfilledQuantity, activeDemand)
         << "%\n";

    cout << "Delivery Completion   : "
         << percentage(delivered, deliveries.size())
         << "%\n";

    reportLine();

    cout << "\n"
         << BOLD << "SECTION 5: MANAGEMENT OBSERVATIONS\n" << RESET;

    if (pending > 0) {
        cout << WARNING
             << "- There are " << pending
             << " pending orders requiring attention.\n"
             << RESET;
    }
    else {
        cout << SUCCESS
             << "- No pending orders.\n"
             << RESET;
    }

    if (deliveryPending > 0) {
        cout << WARNING
             << "- " << deliveryPending
             << " deliveries are awaiting dispatch or completion.\n"
             << RESET;
    }

    if (collectedStock <= 0) {
        cout << ERROR
             << "- No collected stock is currently available.\n"
             << RESET;
    }

    if (orders.empty()) {
        cout << WARNING
             << "- No order data is available for performance analysis.\n"
             << RESET;
    }

    if (pending == 0 && deliveryPending == 0 &&
        collectedStock > 0) {
        cout << SUCCESS
             << "- No immediate order or delivery backlog detected.\n"
             << RESET;
    }

    cout << "\nEnd of Management Report.\n";
}

// ======================================================
// REPORT MENU
// ======================================================

void showOrderReports() {
    int choice = -1;

    do {
        cout << "\n" << TITLE
             << "================================================\n"
             << "              MANAGEMENT REPORTS\n"
             << "================================================\n"
             << RESET
             << "1. Overall Dashboard\n"
             << "2. Order Status Analysis\n"
             << "3. Stock Availability Report\n"
             << "4. Produce-wise Demand Analysis\n"
             << "5. Buyer Fulfilment Report\n"
             << "6. Delivery Performance Report\n"
             << "7. Inventory Alerts\n"
             << "8. Complete Management Report\n"
             << "0. Back to Main Menu\n"
             << "================================================\n"
             << "Enter your choice: ";

        string input;
        getline(cin, input);

        try {
            size_t pos;
            choice = stoi(input, &pos);

            if (pos != input.size())
                throw invalid_argument("Invalid choice");
        }
        catch (...) {
            choice = -1;
        }

        switch (choice) {
            case 1:
                overallDashboard();
                break;

            case 2:
                orderStatusReport();
                break;

            case 3:
                stockReport();
                break;

            case 4:
                produceDemandReport();
                break;

            case 5:
                buyerFulfilmentReport();
                break;

            case 6:
                deliveryPerformanceReport();
                break;

            case 7:
                inventoryAlertsReport();
                break;

            case 8:
                completeManagementReport();
                break;

            case 0:
                cout << SUCCESS
                     << "Returning to main menu.\n"
                     << RESET;
                break;

            default:
                cout << ERROR
                     << "Invalid choice. Enter 0-8.\n"
                     << RESET;
        }

    } while (choice != 0);
}
