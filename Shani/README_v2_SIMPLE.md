# Inventory v2 - Plain English Guide

This is a simple explanation of the updated inventory program (`inventory_v2.cpp`).
It is a **warehouse stock + sales + profit tracker** that runs in the terminal.

The program uses the team's shared top-level **`Data`** folder. It does **not**
keep its own copy of `lot.txt`, `produce.txt`, `sales.txt` or
`business_report.txt` inside the `Shani` folder.

---

## How to run it

Open PowerShell in the `Shani` folder and run:

```powershell
cd "C:\Users\Rahul\OneDrive\Documents\...\Agriculture-and-AgriTech\Shani"
.\inventory_v2.exe
```

If you change the code and need to rebuild:

```powershell
g++ -std=c++17 -O2 -static -s -o inventory_v2.exe inventory_v2.cpp
```

The program automatically finds the shared `Data` folder whether you run it
from the repo root, from `Shani`, or from a subfolder inside `Shani`.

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

Products come from the shared `Data/produce.txt` (`id|name|grade`). Every lot of
the same grade shares one product name, purchase price and selling price.

Inventory prices and renamed product labels are saved in
`Data/inventory_prices.txt` so the shared `produce.txt` keeps its team format
and is never overwritten by the inventory program.

### Option 6 submenu

1. View Product Catalog - stock, prices and margin per unit
2. Set Purchase Price - cost per unit for a grade
3. Set Selling Price - default price per unit for a grade
4. Increase / Decrease Selling Prices - change all prices by a percentage
5. Rename Product - e.g. change `Grade A` to `Apples`
6. Back to Main Menu

---

## What happens when you make a sale (Option 3)

Example: dispatch 10 units from Lot 1001.

1. You enter Lot ID and quantity.
2. It shows the lot summary and asks for the selling price:
   - press **Enter** to use the default selling price
   - type `22` to sell at Rs. 22.00 each
   - type `+5%` or `-10%` to adjust the default price
3. It shows a **Sale Confirmation** box with purchase cost, sales revenue and
   profit/loss.
4. You confirm with `Y`.

Then the program automatically:

- updates the quantity in `Data/lots.txt` (other team columns are preserved)
- saves the sale with invoice number `SLS-0001` in `Data/sales.txt`
- adds the dispatch line to `Data/deliveries.txt`
- adds an audit entry to `Data/transactions.txt`
- adds a lifetime snapshot to `Data/business_report.txt`

If saving the sale fails, the stock quantity is restored (rolled back).
If a selling or purchase price is not set yet, it asks for it and saves it
for next time. A sale below purchase price still works, but warns about loss.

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

---

## Sales history (Option 8)

- View all sales, newest first (with pages)
- Filter by date range
- Filter by Lot ID
- Filter by product name or grade
- View a full invoice for one sale
- View the transaction log (sales + price changes)

---

## Data files in the shared `Data` folder

| File | What it holds |
|------|---------------|
| `Data/lots.txt` | Team stock lots: `lotId farmerId produceName quantity price shelf_life status` (quantity is updated by inventory sales) |
| `Data/produce.txt` | Team product catalog: `id|name|grade` (read-only for inventory) |
| `Data/sales.txt` | One pipe-separated line per inventory sale with full financial details |
| `Data/deliveries.txt` | Dispatch log: `lotID quantity` |
| `Data/transactions.txt` | Audit log of every sale and price change |
| `Data/business_report.txt` | Running lifetime totals after each sale |
| `Data/inventory_prices.txt` | Inventory purchase/selling prices and display names per grade |

All are plain text, so you can open them in any editor or import them into Excel.
The program never deletes old sales history.

> Tip: back up the `Data` folder from time to time.

---

## Quick test flow

1. Run `.\inventory_v2.exe`
2. Press `1` to see current stock.
3. Press `6`, then `1` to see the product catalog.
4. Press `3`, sell a few units from a lot, confirm with `Y`.
5. Press `7`, then `1` for today's profit/loss report.
6. Press `8`, then `1` to see the saved sale.
7. Press `9` to exit.

---

## Other notes

- Currency is shown in Indian Rupees with Indian digit grouping.
- Use Windows Terminal or a UTF-8 console if a symbol looks garbled.
- Set `NO_COLOR=1` to disable colours.
- `Total Purchase Cost` in reports means cost of the goods **sold** in that
  period (not the cost of all stock in the warehouse).
