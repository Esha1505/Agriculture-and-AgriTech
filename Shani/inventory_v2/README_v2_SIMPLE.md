# Inventory v2 — Plain English Guide

This is a simple explanation of the updated program (`inventory_v2.cpp`).
The original `inventory.cpp` and `inventory.exe` are still there and untouched.

---

## What is this program?

It is a **warehouse stock + sales + profit tracker** that runs in the terminal.

Before, it could only keep track of stock lots and dispatch quantities.
Now it also knows:

- what each product **costs you** (purchase price)
- what you **sell it for** (selling price)
- **how much profit or loss** you made on every sale
- your **sales history** and **profit/loss reports** by day, week, month, year, etc.

Everything is stored in plain `.txt` files inside the `data` folder. No database needed.

---

## How to run it

Open PowerShell in the `inventory_v2` folder and run:

```powershell
cd "C:\Users\Rahul\OneDrive\Desktop\MCA NOTES\newinventory\inventory_v2"
.\inventory_v2.exe
```

If you ever change the code and need to rebuild:

```powershell
g++ -std=c++17 -O2 -static -s -o inventory_v2.exe inventory_v2.cpp
```

> Run it from this folder. The program reads/writes the data files inside `data/`, which is resolved relative to the folder you are currently in.

---

## Main menu (what each option does)

| # | Option | What it does |
|---|--------|--------------|
| 1 | Display Available Stock | Shows all lots with grade, quantity and priority, plus total units |
| 2 | Track Stock by Lot ID / Grade | Search for a specific lot or all lots of a grade |
| 3 | Dispatch Stock | **Make a sale**: reduces stock, calculates profit/loss, saves invoice |
| 4 | Identify Low Stock Lots | Lists lots that are running low |
| 5 | Sort Stock by Quantity / Priority | Shows stock sorted using a min-heap (lowest first) |
| 6 | Manage Product Selling Prices | View catalog, set purchase/selling price, change prices by %, rename products |
| 7 | View Profit and Loss Reports | Daily / weekly / monthly / yearly / 5-year / lifetime / custom / compare |
| 8 | View Sales History | View invoices, filter by date/lot/product, view transaction log |
| 9 | Exit | Close the program |

---

## Products and prices

A **product is identified by its grade** (`A`, `B`, `C`, ...).
Every lot with the same grade shares the same product name and prices.

Your current `data/produce.txt` looks like this:

```text
# grade|name|purchase_price|selling_price
A|Grade A|12.50|18.00
B|Grade B|9.75|14.25
C|Grade C|6.00|9.50
```

Meaning:

- Grade A: costs ₹12.50, sells for ₹18.00 → ₹5.50 profit per unit
- Grade B: costs ₹9.75, sells for ₹14.25 → ₹4.50 profit per unit
- Grade C: costs ₹6.00, sells for ₹9.50 → ₹3.50 profit per unit

You can edit `data/produce.txt` directly in Notepad/VS Code, or use option **6**.
If you add a new grade to `data/lot.txt`, the program creates a product entry for it
automatically with 0.00 prices, and you set the prices in option 6.

### Option 6 submenu

1. View Product Catalog — stock, prices and margin per unit
2. Set Purchase Price — cost per unit for a grade
3. Set Selling Price — default price per unit for a grade
4. Increase / Decrease Selling Prices — change all prices by a percentage
5. Rename Product — e.g. change `Grade A` to `Apples`
6. Back to Main Menu

---

## What happens when you make a sale (Option 3)

Example: dispatch 10 units from Lot 1001 (Grade A, has 200 in stock).

1. You enter Lot ID and quantity.
2. It shows the lot summary and asks for the selling price:
   - press **Enter** → uses the default selling price (₹18.00)
   - type `22` → sell at ₹22.00 each
   - type `+5%` → 5% above default (₹18.90)
   - type `-10%` → 10% below default (₹16.20)
3. It shows a **Sale Confirmation** box:
   - Purchase cost = 10 × ₹12.50 = ₹125.00
   - Sales revenue = 10 × ₹18.00 = ₹180.00
   - Profit = ₹55.00
4. You confirm with `Y`.

Then the program automatically:

- reduces the lot quantity in `data/lot.txt`
- saves the sale with invoice number `SLS-0001` in `data/sales.txt`
- adds the original dispatch line to `data/deliveries.txt`
- adds an audit entry to `data/transactions.txt`
- adds a lifetime snapshot to `data/business_report.txt`

If saving the sale fails, the stock quantity is restored (rolled back).
If a selling or purchase price is not set yet, it asks for it and saves it
for next time. A sale with selling price below purchase price still works,
but it warns you that it is a loss.

---

## Profit & Loss reports (Option 7)

Choose a period: today, last 7 days, this month, this year, last 5 years,
lifetime, a custom date range, or compare all periods.

Each report shows:

- number of invoices and total units sold
- total purchase cost (cost of goods **sold** in that period)
- total sales revenue
- total profit and total loss
- net profit/loss and overall margin %
- best-performing products and worst-performing products
- a trend by day/month/year when the period covers more than one

Reports use the actual date & time saved in `data/sales.txt`, so they stay correct
even if you edit the file.

---

## Sales history (Option 8)

- View all sales, newest first (with pages)
- Filter by date range
- Filter by Lot ID
- Filter by product name or grade
- View a full invoice for one sale
- View the transaction log (sales + price changes)

---

## Data files in the `data` folder

| File | What it holds |
|------|---------------|
| `data/lot.txt` | Stock lots: `lotID grade quantity priority` (same format as before) |
| `data/deliveries.txt` | Original dispatch log: `lotID quantity` (same format as before) |
| `data/produce.txt` | Product catalog: `grade|name|purchase_price|selling_price` |
| `data/sales.txt` | One line per sale: invoice, time, lot, prices, revenue, cost, profit |
| `data/transactions.txt` | Audit log of every sale and price change |
| `data/business_report.txt` | Running lifetime totals after each sale |

All are pipe-separated plain text, so you can open them in any editor or
import them into Excel. The program never deletes old sales history.

> Tip: back up this whole folder from time to time.
> Right now `data/sales.txt`, `data/transactions.txt` and `data/business_report.txt`
> contain only their header lines because no sale has been made yet.

---

## Quick test flow

1. Run `.\inventory_v2.exe`
2. Press `1` to see current stock.
3. Press `6`, then `1` to see the product catalog with your prices.
4. Press `3`, sell a few units from a lot, confirm with `Y`.
5. Press `7`, then `1` for today's profit/loss report.
6. Press `8`, then `1` to see the saved sale.
7. Press `9` to exit.

---

## Other notes

- Currency is shown in Indian Rupees (₹) with Indian digit grouping.
- Use Windows Terminal or a UTF-8 console if ₹ looks garbled.
- Set `NO_COLOR=1` to disable colours.
- `Total Purchase Cost` in reports means cost of the goods **sold** in that
  period (not the cost of all stock in the warehouse).
- For more technical details, see `README_v2.md`.
