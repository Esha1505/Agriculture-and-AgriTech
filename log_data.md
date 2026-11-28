| Date  | Who | Module        | Work Done                  | Status  | Next Step            |
|-------|-----|---------------|----------------------------|---------|----------------------|
|                             <!-- PHASE 1: Planning -->                                    |
|-------|-----|---------------|----------------------------|---------|----------------------|
| 11-16 | All | Planning      | Read problem statement     | Done    | Split modules        |
| 11-16 | All | Planning      | Divided work among 4       | Done    | Create folders       |
| 11-17 | M1  | Setup         | Created GitHub repo        | Done    | Add teammates        |
| 11-17 | M2  | Setup         | Cloned repo, tested build  | Done    | Plan Procurement     |
| 11-17 | M3  | Setup         | Cloned repo, tested build  | Done    | Plan Inventory       |
| 11-17 | M4  | Setup         | Cloned repo, tested build  | Done    | Plan Orders          |
| 11-18 | All | Design        | Create file for modules    | Done    | Start Programming    |
|-------|-----|---------------|----------------------------|---------|----------------------|
|                           <!-- PHASE 2: Core modules -->                                  |
|-------|-----|---------------|----------------------------|---------|----------------------|
| 11-19 | M1  | Farmer        | Farmer struct, linked list | Done    | Add search/delete    |
| 11-20 | M1  | Farmer,Buyer  | Add/search/delete records  | Done    | Add file save        |
| 11-19 | M2  | Procurement   | Lot struct, priority queue | Done    | Pickup scheduling    |
| 11-21 | M2  | Procurement   | Lot pickup queue           | Done    | Need Farmer ID       |
| 11-20 | M3  | Inventory     | Produce struct,            | Done    | Stock update         |
| 11-22 | M3  | Inventory     | Stock add/remove/check     | Done    | Test collisions      |
| 11-21 | M4  | Orders        | Order struct, FIFO queue   | Done    | Place/cancel order   |
| 11-23 | M4  | Orders        | Place and cancel order     | Done    | Needs checkStock()   |
|-------|-----|---------------|----------------------------|---------|----------------------|
|                          <!-- PHASE 3: File handling -->                                  |
|-------|-----|---------------|----------------------------|---------|----------------------|
| 11-24 | M1  | Farmer,Buyer  | Added file save/load       | Done    | Test with main.cpp   |
| 11-24 | M2  | Procurement   | Save/load lots to file     | Done    | Connect Farmer ID    |
| 11-25 | M3  | Inventory     | Save/load stock to file    | Done    | Share Inventory.h    |
| 11-25 | M4  | Orders        | Save/load orders to file   | Done    | Link to Inventory    |
|-------|-----|---------------|----------------------------|---------|----------------------|
|                               <!-- PHASE 4: Integration -->                               |
|-------|-----|---------------|----------------------------|---------|----------------------|
| 11-26 | All | main.cpp      | Combined menu and modules  | Working | Fix linker errors    |
| 11-27 | M2  | Procurement   | Linked Farmer ID lookup    | Planned | Test with M1         |
| 11-27 | M4  | Orders        | Linked checkStock()        | Planned | Test with M3         |
| 11-28 | M3  | Logger        | Added Logger.h to modules  | Planned | Test system.log      |
| 11-29 | All | Integration   | Full menu runs end to end  | Planned | Start testing        |
|-------|-----|---------------|----------------------------|---------|----------------------|
|                            <!-- PHASE 5: Testing and fixes -->                            |
|-------|-----|---------------|----------------------------|---------|----------------------|
| 11-30 | M1  | Testing       | Test Farmer/Buyer cases    | Planned | Fix bugs found       |
| 12-01 | M2  | Testing       | Test lot pickup order      | Planned | Fix bugs found       |
| 12-02 | M3  | Testing       | Test stock edge cases      | Planned | Fix bugs found       |
| 12-03 | M4  | Testing       | Test order flow            | Planned | Fix bugs found       |
| 12-04 | All | Testing       | Full system test, 4 people | Planned | Final fixes          |
| 12-05 | All | Bug fixes     | Fixed remaining bugs       | Planned | Start reports        |
|-------|-----|---------------|----------------------------|---------|----------------------|
|                            <!-- PHASE 6: Reports and submission -->                       |
|-------|-----|---------------|----------------------------|---------|----------------------|
| 12-06 | M4  | Reports       | Added summary reports      | Planned | Check totals         |
| 12-07 | M1  | Docs          | Wrote project description  | Planned | Add screenshots      |
| 12-08 | M2  | Docs          | Wrote module explanation   | Planned | Add flowcharts       |
| 12-09 | M3  | Docs          | Wrote DSA justification    | Planned | Add complexity table |
| 12-10 | M4  | Docs          | Wrote testing section      | Planned | Compile final report |
| 12-11 | All | Final         | Reviewed code and report   | Planned | Prepare viva         |
| 12-12 | All | Submission    | Submitted project          | Planned | Done                 |
|-------|-----|---------------|----------------------------|---------|----------------------|