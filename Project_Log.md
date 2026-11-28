# GreAgriculture and AgriTechenHarvest - Project Log

**Team:** M1 = Yesha 1, M2 = Esha 2, M3 = Shani 3, M4 = Dhanesh 4
### <b>Rules:</b> Everyone runs git pull before adding a row, and git push right after, so you don't get merge conflicts.

**23-11-2026 (all 4 present)**
- Decided: to research about the project and analysis the problem statement.
- Decided: to use github collaboration.
- Decided: task to each members.
## Planning:
| Date  | Who | Module        | Work Done                  | Status     | Next Step            |
|-------|-----|---------------|----------------------------|------------|----------------------|
| 11-23 | All | Planning      | Read problem statement     | Done       | Split modules        |
| 11-23 | All | Planning      | Divided work among 4       | Done       | Create folders       |
| 11-25 | M2  | Setup         | Created GitHub repo        | Dpne       | Add teammates        |
| 11-26 | M1  | Setup         | Cloned repo, tested build  | Done       | Plan Buyer and Farmer|
| 11-26 | M2  | Setup         | Tested Build               | Done       | Plan Procurement     |
| 11-26 | M3  | Setup         | Cloned repo, tested build  | done       | Plan Inventory       |
| 11-26 | M4  | Setup         | Cloned repo, tested build  | done       | Plan Orders          |
|-------|-----|---------------|----------------------------|------------|----------------------|

## Work Log
| Date  | Who | Module       | Work Done              | Status     | Next Step          |
|-------|-----|--------------|------------------------|------------|--------------------|
| 11-20 | M1  | Farmer,Buyer | Add/search/delete list | Working    | Save farmers.txt   |
| 11-21 | M2  | Procurement  | Priority queue, pickup | Done       | Need Farmer lookup |
| 11-22 | M3  | Inventory    | Hash table for stock   | Working    | Test collisions    |
| 11-23 | M4  | Orders       | Order queue (FIFO)     | Working    | Needs checkStock() |
| 11-24 | All | main.cpp     | Integrated all modules | Blocked    | Fix linker error   |

## Meeting Log

**26-11-2026 (all 4 present)**
- Decided: IDs are `string`, auto-generated in each module
- Decided: data files use `|` as the delimiter     //Ask---------
- Action: Member 1 shares `farmer.cpp` and `buyer.cpp` by Monday
- Action: Member 2 shares `procurment.cpp` by Monday
- Action: Member 3 shares `Inventory.h` by Monday
- Action: Member 4 shares `order.cpp` by Monday

| Date  | Who | Module       | Work Done                   | Status     | Next Step          |
|-------|-----|--------------|-----------------------------|------------|--------------------|
| 11-26 | M1  | Farmer,Buyer | Added file save/load        | Working    | Test with main.cpp |
| 11-26 | M2  | Procurement  | Save/load lots to file      | Done       | Connect Farmer ID  |
| 11-26 | M3  | Inventory    | Save/load stock to file     | Working    | Share Inventory.h  |
| 11-26 | M4  | Orders       | Save/load orders to file    | Working    | Link to Inventory  |

**26-11-2026 (all 4 present)**
- All 4 decided - to do `file-handling` by Friday.