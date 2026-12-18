# EcoRide + NexVault

EcoRide is a C++ console app for renting electric scooters and cars. NexVault is the built-in bank that funds each rider’s wallet. The two apps share a clock, so you can demonstrate charging, overdue rides and debt collection without waiting in real time.

**[Current source](Update/Ecoride.cpp)** · **[Open the presentation locally](Update/EcoRide.html)** · [Demo logins](#demo-logins) · [Quick tour](#a-five-minute-tour) · [Saved files](#saved-files)

## Build and run

Use the **Update** folder for this version. You need a C++17 compiler such as GCC with `g++`. No third-party libraries are required.

From the folder containing this README, run these commands in PowerShell.

```powershell
cd Update
g++ -std=c++17 -Wall -Wextra -Wpedantic Ecoride.cpp -o Ecoride.exe
.\Ecoride.exe
```

On Linux or macOS, use `cd Update`, then `g++ -std=c++17 Ecoride.cpp -o ecoride` and `./ecoride`.

The app reads and writes files in the **working directory**. Launch it from the same directory each time. For a clean demo, copy just the compiled program into a new empty folder and run it there. When `vehicles.txt` is missing, the app creates demo data. Back up the whole set of saves before testing time jumps.

For the seven-slide presentation, open `Update/EcoRide.html` in a browser. Use the arrow keys to navigate and hover over topics for details.

## Demo logins

These are the defaults from `makeDemoData()`. Existing saves can have different IDs, PINs and balances.

| Person | EcoRide ID / PIN | NexVault ID / PIN | Role |
|---|---|---|---|
| Bilal | `2001` / `1111` | `1000` / `4321` | Rider, current account |
| Hina | `2003` / `2222` | `1002` / `5678` | Premium rider, savings account |
| Ayesha | `2002` / `0000` | — | EcoRide admin |
| Sara | — | `1001` / `5555` | Current account available for rider registration |

For NexVault admin access, choose the bank’s admin login. The demo IDs are `70189107`, `70188870`, `70188882` and `70189103`. All use password `3456`.

**Use fictional data only.** This classroom project stores PINs in plain text and includes demo credentials in the source. Reports are local text files. The app does not contact a bank or the police.

## A five-minute tour

1. Log in to EcoRide as Bilal. Open **Wallet** and add Rs.1,000 using his bank PIN `4321`.
2. Choose **Start ride** and select vehicle `3`, the Nissan Leaf. Choose **Drive** and enter `10` minutes.
3. **End ride** at Market Hub. Enter `60` for the remaining battery when prompted and choose a charging slot. At exactly ten billed minutes, the fare is Rs.150 less Rs.15 Eco-Drop, leaving Rs.865 in the wallet.
4. Open **Show vehicles**. The car should show `CHARGING` and gain one percentage point per elapsed minute. Street parking would keep the reported battery and skip the discount.
5. Log out and sign in as Ayesha. Inspect the fleet, run **Maintenance** to restore low-battery vehicle `5`, then check the rider list.

## Menus

| Menu | Options in program order |
|---|---|
| EcoRide rider | 1 Show vehicles · 2 Start ride · 3 Drive · 4 End ride · 5 Wallet · 6 Delete account · 7 Request Admin |
| EcoRide admin | 1 Show vehicles · 2 Show fleet · 3 Add vehicle · 4 Move clock forward · 5 Security sweep · 6 Change battery · 7 Show riders · 8 Upgrade to premium · 9 Manage rider · 10 Maintenance · 11 Vehicle Found |
| NexVault customer | 1 Balance · 2 Deposit · 3 Withdraw · 4 Transfer |
| NexVault admin | 1 Create account · 2 List accounts · 3 Delete account · 4 Change PIN |

- **Registration** requires a one-word name, a four-digit PIN and an existing bank ID and PIN. Each bank account can link to one rider.
- **Manage rider** lets an admin freeze or unfreeze a wallet, add or remove a blacklist entry and reset failed PIN attempts. Three consecutive wrong EcoRide PINs lock the account. Management is unavailable while the rider has a missing vehicle.
- **Request Admin** appends a one-line message, rider ID, name and time to `admin_requests.txt`. Suspended riders can also submit requests. The admin reviews the file manually.
- **Delete account** requires no active ride and exactly Rs.0 in the wallet. Refund any credit or pay any debt first. A bank admin can delete a linked bank account only after the rider account is deleted.

## Rules and prices

### Vehicles

| Type | Price | Range on a full battery | Eco-Drop discount |
|---|---|---|---|
| Scooter | Rs.6 per minute | 50 km | 15% |
| Car | Rs.15 per minute | 250 km | 10% |
| LuxuryCar | Rs.30 per minute | 350 km | 5% |

The range shown on screen is the full range multiplied by the current battery percentage.

### Hubs (parking and charging stations)

| ID | Name | Parking spots |
|---|---|---|
| 1 | University-Hub | 4 |
| 2 | Market-Hub | 3 |
| 3 | Station-Hub | 3 |
| 4 | Hospital | 4 |
| 5 | Central-Park | 0 (street parking only) |

### Riding and charging

A rider needs an unfrozen wallet with at least Rs.50 and no active ride. Enter `0` at vehicle selection to cancel. **Drive** advances the shared clock by 1–120 minutes. **End ride** asks for a location, parking choice and remaining battery between 0% and the pickup percentage.

| Status | What it means |
|---|---|
| `AVAILABLE` | Rentable at 15% battery or more. |
| `IN_TRANSIT` | Assigned to a rider until return or recovery. |
| `CHARGING` | Occupies a dock. Gains one percentage point per minute up to 100%. Rentable only **above 50%**, starting at 51%. |
| `MAINTENANCE` | Unavailable. Street returns below 15% enter this state. Admin maintenance restores all such vehicles to 100% and `AVAILABLE`. |
| `MISSING` | Flagged by a security sweep. Use **Vehicle Found** to close the ride. |

A charging slot earns Eco-Drop. Street parking uses no slot and earns no discount. **Change battery** lets the admin set a parked vehicle’s battery from 0% to 100%.

### Billing

```
base fare  = minutes x price per minute      (at least 1 minute)
Eco-Drop   = base fare x discount%           (only when docked at a charging station)
Premium    = 10% of what is left             (premium riders only)
total      = base fare - Eco-Drop - Premium
```

Example: a premium rider, a Car, 40 minutes, docked at a hub: 40 x 15 = 600, minus 10% Eco-Drop = 540, minus 10% premium = **Rs.486**. All money is whole rupees.

A finished ride is always charged, even if that makes the wallet negative.

### Wallet and bank

Wallet top-ups accept Rs.100–20,000 per transaction. Refunds to the linked bank accept Rs.1–1,000,000 up to the wallet balance. Both require the bank PIN. A frozen wallet blocks both operations.

NexVault deposits, withdrawals and transfers accept whole rupees from 1 to 1,000,000. Bank-to-bank transfers require two unfrozen current accounts. Savings accounts can still fund an EcoRide wallet.

## Security and recovery

The app uses real time plus a saved offset. **Move clock forward** adds 1–72 hours for everyone. Automatic security sweeps are scheduled every 12 simulated hours. Admins can also run a sweep immediately. Checks run when the program processes events, including startup and clock changes. There is no background service while the app is closed.

### Overdue ride

1. At a sweep, a ride lasting **24 hours or more** triggers a missing-vehicle report. The ride stays linked to the rider. The wallet freezes, the rider is blacklisted and NexVault access is blocked.
2. In **Vehicle Found**, enter the missing vehicle ID. The fare runs from the saved ride start to the recovery time. Premium discounts apply, with no Eco-Drop. Recovery ends billing even if every dock is full.
3. The vehicle returns at 0% battery. It starts charging at a randomly selected station with room. If none has room, it goes on the street near a random landmark in `MAINTENANCE`.
4. The wallet reopens for repayment. The rider can request review, but cannot rent again while blacklisted. The linked bank login stays blocked until the blacklist entry is removed.

### Negative wallet

The debt clock starts when the wallet first goes negative, independently of the ride start time.

| Time in debt | Action |
|---|---|
| Immediately | Both apps show a red warning. The rider enters `pending_debt_reports.txt`. |
| 24 hours | The app generates one debt complaint for this continuous period of debt. |
| 48 hours | The app tries to collect the full outstanding amount from the linked bank. Successful automatic collection freezes the wallet and blacklists the rider, blocking linked bank access. |
| Insufficient funds | The debt remains outstanding. Later checks retry collection. |

Voluntarily clearing the balance before automatic collection avoids the debt-related block. It does not clear a separate missing-vehicle suspension.

## Saved files

| File | Contents |
|---|---|
| `riders.txt` | Rider login, wallet, bank link, rental, security and debt details |
| `vehicles.txt` | Type, ID, model, battery, status, location and last charging update |
| `accounts.txt` | Bank account type, ID, name, PIN and balance |
| `admins.txt` | EcoRide admin ID, name, PIN and failed attempts |
| `clock.txt` | Clock offset in seconds and next scheduled sweep |
| `admin_requests.txt` | Messages submitted through Request Admin |
| `pending_debt_reports.txt` | Debt tracking records |
| `police_report_<riderID>.txt` | Missing-vehicle report |
| `debt_police_report_<riderID>_<timestamp>.txt` | Complaint for a particular debt period |

### Reading riders.txt

Open the file with a monospaced font and turn off word wrap. Column widths can change when longer values are saved. The program reads fields in order, separated by whitespace. Keep names to one word and preserve all 13 fields.

| Positions | Fields | Meaning |
|---|---|---|
| 1–4 | `Rider_ID Name PIN Bank_ID` | Rider identity, login and linked bank |
| 5–8 | `Wallet_Rs Frozen Blacklisted Premium` | Balance in rupees and three yes/no flags |
| 9–10 | `Vehicle_ID Ride_start` | Current rental and pickup time. Zero means no active ride. |
| 11 | `Failed_PIN_tries` | Consecutive incorrect PIN attempts |
| 12–13 | `Debt_since Complaint_filed` | Start of the negative balance and whether its debt complaint was filed |

Flags use `1` for yes and `0` for no. Timestamps are Unix seconds, with `0` meaning unset. In `vehicles.txt`, a positive hub ID means docked, a negative ID means parked nearby on the street, and zero means no recorded hub.

## How the code is organised

| Source sections | Responsibilities |
|---|---|
| 1–4 | Console display and classes |
| 5–8 | Shared data, input checks, lookups, file handling and demo records |
| 9–10 | Time, charging, debt checks and security sweeps |
| 11–13 | Rides, billing, wallet and admin requests |
| 14–18 | Fleet management, rider administration and EcoRide access |
| 19–21 | NexVault customers and administration |
| 22 | `main()` and app selection |

**Object-oriented concepts and where they appear**

| Concept | Where |
|---|---|
| Classes, constructors | every class |
| Inheritance | `Scooter`, `Car` from `Vehicle`; `LuxuryCar` from `Car` (multilevel); `Rider`, `Admin` from `User`; `SavingsAccount`, `CurrentAccount` from `Account` |
| Abstract classes, virtual functions, polymorphism | `Vehicle` (type name, price, range, discount) and `Account` (type name, `canTransfer`) |
| Composition | a `Rider` has a `Wallet` |
| Encapsulation | `Wallet` balance and frozen flag are private; the bank PIN in `Account` is private and checked only with `checkPin()` |
| Friend class | `AccountSaver` is the only class allowed to read the private bank PIN (to write `accounts.txt`) |
| Vectors | `fleet`, `accounts`, `riders`, `admins`, `hubs` |
| Pointers | `vector<Vehicle*>` and `vector<Account*>` so one list can hold different child types |
| File handling | `saveAll()` and `loadAll()` |

## Troubleshooting

- **Demo login fails** — Check the working directory and saved IDs. The demo table applies to a fresh run.
- **Changes are missing** — Rebuild and run the exact executable shown above from `Update`. Other builds may have different menus or saves.
- **A report hasn't appeared** — Check the working directory and which timer applies. An overdue ride requires a sweep. Debt uses `Debt_since`, which can start much later.
- **Columns appear shifted** — Disable wrapping and use a fixed-width font such as Consolas. Avoid inserting spaces inside names or model values.

## Authors

| Team member | Student ID |
|---|---|
| Ashan Ahmed Nauman | 70189107 |
| Muhammad Usman Afandi | 70188870 |
| Hasan Ahmed Ansari | 70188886 |
| Huma Gul | 70189380 |
| Mahnoor Sahi | 70189376 |
