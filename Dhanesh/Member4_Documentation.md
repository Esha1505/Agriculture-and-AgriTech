# Member 4 – Buyer Order, Distribution & Reports

## 1. Purpose

The Member 4 module handles buyer order management, order processing, distribution, delivery management, and report generation.

It allows users to:
- Place new buyer orders.
- Validate buyer and produce details.
- Display and search orders.
- Display orders according to priority.
- Cancel pending orders.
- Allocate available stock from produce lots.
- Generate delivery records.
- Manage delivery status.
- Generate order, stock, buyer, and delivery reports.

## 2. Project Folder Structure

```text
Agriculture-and-AgriTech-main/
│
├── Data/
│   ├── farmer.txt
│   ├── buyer.txt
│   ├── produce.txt
│   ├── lots.txt
│   ├── orders.txt
│   └── delivery.txt
│
└── Dhanesh/
    ├── order.h
    ├── order.cpp
    ├── report.cpp
    └── member4.exe
```

**Important:** The `Data` folder contains the shared files used by all group members. The Member 4 executable should be run from the `Dhanesh` folder because the program uses relative paths such as `../Data/buyer.txt`.

## 3. Files in the Member 4 Module

| File | Purpose |
|---|---|
| `order.h` | Contains shared structure declarations and function declarations. |
| `order.cpp` | Contains buyer order management and distribution logic. |
| `report.cpp` | Contains report generation and report display logic. |
| `member4.exe` | Compiled executable file. |

## 4. Compile and Run

Open the terminal inside the `Dhanesh` folder.

**Compile:**

```bash
g++ -std=c++17 order.cpp report.cpp -o member4.exe
```

**Run:**

```bash
./member4.exe
```

For Windows PowerShell:

```powershell
.\member4.exe
```

If the source file is named `reports.cpp`, use:

```bash
g++ -std=c++17 order.cpp reports.cpp -o member4.exe
```

## 5. Menu Features

The Member 4 module provides the following menu:

```text
====================================
       BUYER ORDER MANAGEMENT
====================================
1. Place New Order
2. Display All Orders
3. Display Priority List
4. Search Order
5. Cancel Order
6. Distribution Management
7. Order Reports
8. Delivery Management
9. Display All Produce Lots
0. Save and Exit
```

### 5.1 Place New Order

- Accepts buyer ID, produce ID, grade, quantity, and priority.
- Automatically generates a unique order ID.
- Validates buyer ID using `buyer.txt`.
- Validates produce ID using `produce.txt`.
- Checks input values and asks the user to enter valid information again if the input is incorrect.
- Saves the order in `orders.txt`.

### 5.2 Display All Orders

Displays all stored buyer orders, including:
- Order ID
- Buyer ID
- Produce ID
- Grade
- Quantity
- Priority
- Status

### 5.3 Display Priority List

Displays pending orders according to priority.

Priority levels:

| Priority | Meaning |
|---|---|
| 1 | High |
| 2 | Medium |
| 3 | Low |

Orders with higher priority are displayed before orders with lower priority. Orders with the same priority retain their original order.

### 5.4 Search Order

Allows the user to search for a particular order using its order ID.

### 5.5 Cancel Order

Allows the user to cancel an order that has not yet been allocated.

### 5.6 Distribution Management

- Checks pending orders.
- Checks available stock from `lots.txt`.
- Uses only lots with `COLLECTED` status.
- Selects an eligible lot based on the shortest remaining shelf life.
- Allocates stock when sufficient quantity is available in one lot.
- Updates the lot quantity after allocation.
- Updates the order status.
- Generates a delivery record.

**Note:** The current allocation logic does not combine quantities from multiple lots to fulfil one order.

### 5.7 Order Reports

Generates reports related to:
- Total orders.
- Pending orders.
- Allocated orders.
- Cancelled orders.
- Produce demand.
- Buyer fulfilment.
- Stock availability.
- Delivery performance.

### 5.8 Delivery Management

Allows the user to:
- Display delivery records.
- Search delivery records.
- Update delivery status.
- Track delivery progress.

Delivery status can be updated through the supported stages:

```text
Pending → Dispatched → Delivered
```

### 5.9 Display All Produce Lots

Displays the available produce lot information, including lot ID, farmer ID, produce name, quantity, price, shelf life, and status.

## 6. Shared Data Files and Formats

The Member 4 module uses shared text files stored inside the `Data` folder.

### 6.1 buyer.txt

Stores buyer information.

Format:

```text
BuyerID|Name|Phone|Address
```

Example:

```text
B001|Rahul|9876543210|Mumbai
B002|Amit|9876543211|Thane
```

### 6.2 produce.txt

Stores produce information.

Format:

```text
ProduceID|ProduceName|Grade
```

Example:

```text
P001|Wheat|A
P002|Rice|A
P003|Tomato|B
```

### 6.3 lots.txt

Stores produce lot information created through the procurement module.

Format:

```text
LotID FarmerID ProduceName Quantity Price ShelfLife Status
```

Example:

```text
1001 A 20 2 100 5 COLLECTED
1002 B 30 1 150 3 COLLECTED
```

The actual number of fields and their order must match the shared lot structure used by the other members.

### 6.4 orders.txt

Stores buyer order information.

Format:

```text
OrderID|BuyerID|ProduceID|Grade|Quantity|Priority|Status
```

Example:

```text
ORD001|B001|P001|A|2.00|1|Pending
ORD002|B002|P002|A|5.00|2|Allocated
```

### 6.5 delivery.txt

Stores delivery information.

Format:

```text
DeliveryID|OrderID|BuyerID|ProduceID|LotID|Quantity|Status
```

Example:

```text
D001|ORD002|B002|P002|1002|5.00|Pending
```

**Important:** File names, field order, and delimiters must remain consistent across all group members.

## 7. Function and Structure Overview

### order.h

Contains the shared structures and function declarations required by the Member 4 module.

### order.cpp

Handles:
- Buyer order creation.
- Buyer and produce validation.
- Order ID generation.
- Order searching and cancellation.
- Order display.
- Priority list generation.
- Stock allocation.
- Distribution management.
- Delivery record creation and management.
- Produce lot display.

### report.cpp

Handles:
- Order summary reports.
- Produce demand reports.
- Buyer fulfilment reports.
- Stock reports.
- Delivery reports.
- Text-based report graphs and summaries.

## 8. How Other Members Can Use the Member 4 Module

Other group members should follow these integration rules:

1. Keep all shared text files inside the `Data` folder.
2. Do not change the shared file names without informing the other members.
3. Maintain the same field order and delimiters in shared files.
4. Member 1 should maintain buyer and produce records.
5. Member 2 should maintain procurement and lot records.
6. Member 3 should maintain inventory-related functionality.
7. Member 4 reads buyer, produce, and lot information and manages orders and deliveries.

The Member 4 module reads shared data using relative paths such as:

```cpp
../Data/buyer.txt
../Data/produce.txt
../Data/lots.txt
../Data/orders.txt
../Data/delivery.txt
```

## 9. Important Integration Rules

- Buyer IDs must already exist in `buyer.txt`.
- Produce IDs must already exist in `produce.txt`.
- Order IDs are generated automatically.
- Delivery IDs are generated automatically.
- Orders are saved in `orders.txt`.
- Delivery records are saved in `delivery.txt`.
- Stock quantity is updated in `lots.txt`.
- Only collected lots are eligible for allocation.
- The allocation process uses the available lot information.
- Other members should not manually change the file structure without coordinating with the group.
- The Member 4 module should be executed from its project folder so the relative file paths work correctly.

## 10. Reports

The Member 4 module provides reports to help understand order processing, stock availability, buyer fulfilment, and delivery performance.

The report module includes:
1. Order summary report.
2. Pending order report.
3. Allocated order report.
4. Cancelled order report.
5. Produce demand report.
6. Buyer fulfilment report.
7. Stock availability report.
8. Delivery performance report.

Reports are displayed in the terminal using text-based summaries, tables, and bar-style graphs.

### Report table formatting

The Member 4 module uses bordered ASCII tables to display structured records in the terminal. The same table layout is used across order management, delivery management, stock information, produce demand, buyer fulfilment, and delivery performance.

Tables include:
- Clearly separated columns and rows.
- Bordered headings and table titles.
- Aligned values for easier reading.
- Consistent formatting across the order and report modules.

The text-based bar graphs, report calculations, summaries, and menu operations remain unchanged.

## 11. Troubleshooting

### Unable to open buyer.txt

**Possible reasons:**
- The file does not exist.
- The file name is incorrect.
- The program is being executed from the wrong directory.

**Solution:**
- Check that `buyer.txt` exists inside the `Data` folder.
- Check that the file name matches exactly.
- Run the executable from the `Dhanesh` folder.

### Unable to open produce.txt

Check whether `produce.txt` exists inside the `Data` folder and contains valid produce records.

### Unable to open lots.txt

Check whether Member 2 has created the lot file and whether its format matches the shared structure.

### Orders are not being allocated

Check:
- Whether the order is pending.
- Whether a matching produce lot exists.
- Whether the lot status is `COLLECTED`.
- Whether one eligible lot has sufficient quantity.

### Delivery records are not displayed

Check whether `delivery.txt` exists and contains correctly formatted delivery records.

### Program cannot find data files

Make sure the executable is being run from the correct directory:

```text
Agriculture-and-AgriTech-main/Dhanesh/
```

## 12. Before Changing Code

Before modifying the Member 4 module:
- Keep a backup of the existing source files.
- Do not change shared data formats without discussing with the group.
- Test order creation, cancellation, allocation, and delivery management after making changes.
- Verify that the other members' modules can still read the shared files.
- Recompile the program after modifying source files.

## 13. Ownership and Contact

**Module:** Buyer Order Management, Distribution and Reports  
**Member:** Member 4  
**Language:** C++  
**Data Storage:** Text files  
**Core Data Structures:** Queue and Priority Queue  

---

**Two important checks before you submit this documentation:**

1. Confirm whether your actual report source file is `report.cpp` or `reports.cpp`, and use that exact name throughout.
2. The `lots.txt` example above is illustrative. Your actual lot file must follow Member 2's exact field order and format. Do not replace the shared format with the illustrative example.

Everything else can remain as written, provided it matches the functions currently implemented in your source code.
