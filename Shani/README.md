# newinventory

Two C++ console programs: stock inventory and farm produce lots with profit/loss reporting.

## 1. Produce lots + profit & loss

```powershell
cd "C:\Users\Rahul\OneDrive\Desktop\MCA NOTES\newinventory"
g++ -std=c++17 produce_v2.cpp -o produce_v2.exe
.\produce_v2.exe
```

Main options:

- `1` — add a produce lot (quantity, cost price, selling price, shelf life)
- `2` — record a sale at any price you choose
- `3` — schedule the most urgent pickup
- `4` — view all registered produce lots
- `5` — view pickup queue
- `6` — collect next lot
- `7` — search a lot
- `8` — update a lot
- `9` — delete a lot
- `10` — profit & loss reports
- `11` — exit

### Selling at your own price

A lot keeps a **cost price** and a **default selling price**. When recording a
sale you can sell at any price:

- press **Enter** to use the lot's default price
- type a price such as `22` or `18` (below cost is allowed — it is shown as a loss)
- type an adjustment such as `+10%` or `-5%` of the default price

Before saving, the program shows cost, revenue and the resulting profit/loss,
warns when you sell below cost, and asks for confirmation.

### Profit & loss reports (`10`)

1. Overall (since the business started)
2. Last 6 months
3. Last 1 year
4. Last 5 years
5. Last 10 years
6. This week
7. This month
8. This year
9. Compare all periods (6M / 1Y / 5Y / 10Y / overall in one table)
10. Monthly breakdown
11. Weekly breakdown
12. Yearly breakdown
13. Set business start date
14. Back

The business start date is taken from `business_start.txt` when present,
otherwise from the first recorded sale. Option 13 sets or resets it, so the
"overall" report can start from the real opening day of the business.

Data files:

- `produce_lots.txt` — stock with cost and sale prices
- `sales_history.txt` — every sale, used by the profit/loss reports
- `business_start.txt` — optional start date of the business (`YYYY-MM-DD`)

The included history is demo data. Empty `sales_history.txt` to start from zero.

## 2. Stock inventory

```powershell
cd "C:\Users\Rahul\OneDrive\Desktop\MCA NOTES\newinventory"
g++ -std=c++17 inventory.cpp -o inventory.exe
.\inventory.exe
```

Options: display stock, track by lot/grade, dispatch stock, low-stock report, sort, **sell stock at your own price**, exit.

Selling at your own price (`6`): choose a lot, enter quantity and the price you want
per unit (e.g. cost 20 sold at 22 for a profit or at 18 for a loss). The receipt shows
total cost, revenue and profit/loss, the lot's remaining quantity is reduced, and the
sale is appended to `data/sales.txt`. If the lot has no cost price yet, you are
asked for it once. Selling below cost is allowed and flagged as a loss.

Data files (all inside the `data` folder): `data/lot.txt` (the lots file; it stores the
lotID, grade, quantity and priority, and can optionally include `costPrice salePrice`
after the original four columns), `data/produce.txt`, `data/sales.txt`,
`data/deliveries.txt` (created when needed) and `data/business_report.txt`.

## Requirements

- g++ with C++17 (tested with g++ 16.2, MinGW)
- Windows Terminal or a console with ANSI colour support (colours disable safely otherwise)
