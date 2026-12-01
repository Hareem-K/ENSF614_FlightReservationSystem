# Flight Reservation System — ENSF 614

A standalone C++17 desktop application for customers, flight agents, and administrators. The project uses a Qt Widgets interface, a layered C++ core, and a local SQLite database. Payments are simulated.

## Current implementation and verification status

| Component | Status in this package |
|---|---|
| Domain classes, controllers, six SQLite repositories, database setup, and password verification | Implemented; compiled and tested in Linux against real SQLite 3.46.1 and OpenSSL 3.5.9. |
| Automated C++ integration tests | All 53 tests passed in the local C++ test executable. See [validation results](docs/VALIDATION.md) for the recorded run and its limits. |
| Qt Widgets interface | Source implemented. A Qt build and interactive GUI verification are still required. |
| Windows executable and deployment folder | Must be produced by the supplied Windows build workflow or a local Windows build. A tested Windows GUI executable is not included in this source package. |
| GitHub Actions workflow | Supplied for Linux and Windows builds, tests, and GUI startup checks. It has not been executed remotely as part of this delivery. |

The available development environment lacked Qt development headers and CMake, and its package mirror could not supply them. The core was compiled directly with the available C++ compiler. This does not establish that the Qt interface or Windows deployment has passed compilation or runtime testing.

**For a Windows beginner, start with [Windows setup and running instructions](docs/WINDOWS_SETUP.md).** The GitHub Actions route avoids installing a full compiler toolchain on your own computer, if your repository permits Actions and its dependency downloads succeed.

## What each role can do

| Role | Implemented workflows |
|---|---|
| Customer | Search by origin, destination, departure date, and airline; inspect flight details and schedules; book one seat; view booking history; modify eligible bookings; cancel bookings; simulate and retry payment; view/copy/save booking confirmations; update their own profile; receive a monthly promotion. |
| Flight agent | Search flights and view schedules; create and manage bookings for customers; simulate customer payments; view confirmations; create and update customer profiles. |
| Administrator | Add and update flights and schedules; remove eligible outdated flights; manage routes and aircraft. Referenced historical flights are archived where the model permits it. |

Authorization is enforced by controllers as well as by the available interface actions. Customers cannot access another customer's bookings or profile.

## Demo accounts

These are fictional demonstration accounts created by the supplied seed script.

| Role | Email | Password |
|---|---|---|
| Administrator | `admin@frs.example` | `AdminDemo!614` |
| Flight agent | `agent@frs.example` | `AgentDemo!614` |
| Customer — Aisha | `customer1@frs.example` | `CustomerDemo!614` |
| Customer — Lucas | `customer2@frs.example` | `CustomerDemo!614` |

Passwords are verified against salted PBKDF2-HMAC-SHA256 hashes. The demo password values above are intentionally documented for the course demonstration.

## First run after a successful GUI build

1. Run `FlightReservationSystem.exe` on Windows, or `FlightReservationSystem` on Linux, from its properly deployed application folder.
2. The application creates its own demonstration database on first normal launch, using the schema and seed embedded in the executable.
3. Sign in with one of the accounts above.
4. For a first customer test, leave the departure-date filter disabled, search for flights, select a result, and book an available numeric seat.
5. Open **Bookings**, choose the pending reservation, and simulate a successful or failed payment. A successful payment confirms the booking; a failed one can be retried.
6. Use the **Help** menu to see the actual database file location.

Seed flight dates are relative to the day a new database is initialized. Most sample departures are seven to thirteen days later; one completed and one cancelled flight are included for history and status demonstrations. Existing databases retain their dates and records when the application restarts.

## Where the database is stored

The default database is `flights.db` in Qt's per-user application-data location for organization `ENSF614` and application `FlightReservationSystem`. On Windows this will normally be below the user's local application-data directory. **Use the path displayed in Help as the authoritative location.**

The default file is not automatically the `database/flights.db` file in a source checkout. Each user/computer gets its own local database. To open a particular existing file, supply `--database`.

To keep a backup, close the application before copying its database file. To try a fresh demonstration without overwriting existing work, initialize a different filename and open that file explicitly.

### GUI command-line options

Run these examples in PowerShell from the deployed application folder:

```powershell
.\FlightReservationSystem.exe --database "C:\FRS-Demo\flights.db"
.\FlightReservationSystem.exe --init "C:\FRS-Demo\new_demo.db"
.\FlightReservationSystem.exe --database "C:\FRS-Demo\new_demo.db" --verify
```

`--init` creates a new database and exits. It refuses to overwrite an existing file. `--database` opens an existing file and refuses to create an empty file at a mistyped path. `--verify` checks the selected/default database and exits; it does not initialize a missing default database.

The build workflow uses the following brief login-window check:

```powershell
.\FlightReservationSystem.exe --database "C:\FRS-Demo\new_demo.db" --smoke-test --screenshot "login.png"
```

This opens the login window briefly, optionally saves a PNG, and exits. It is a startup check, not a replacement for exercising all screens.

### C++ database maintenance tool

`frs_db_tool` is a separate compiled C++ utility. It does not require Python, a database server, or the GUI. On Windows, run it with the DLLs supplied by the deployment folder:

```powershell
.\frs_db_tool.exe init "C:\FRS-Demo\another_demo.db"
.\frs_db_tool.exe verify "C:\FRS-Demo\another_demo.db"
.\frs_db_tool.exe list-flights "C:\FRS-Demo\another_demo.db"
```

The Linux executable uses the same arguments without the `.exe` suffix. A compiled Linux maintenance utility, where supplied, is not a Windows executable or a GUI application.

## Build requirements

| Dependency | Requirement |
|---|---|
| Compiler | C++17; the Windows recipe uses Visual Studio 2022 MSVC x64. |
| CMake | 3.21 or newer. |
| Qt | Qt 6 preferred; the CMake project also supports Qt 5.15 or newer. The supplied Windows script and workflow use Qt 6, with workflow version 6.8.3. |
| SQLite | 3.37 or newer, including the development package for a normal CMake build. |
| OpenSSL | Development package providing `OpenSSL::Crypto`. |

The Windows setup guide covers Qt, Visual Studio, and vcpkg. `vcpkg.json` declares SQLite and OpenSSL; Qt is supplied separately by the chosen desktop kit.

On a system where the required compiler and development packages are already installed:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel 2
ctest --test-dir build --output-on-failure
```

If Qt is installed in a custom location, supply its kit directory with `-DCMAKE_PREFIX_PATH`. For Visual Studio's multi-configuration generator, use `--config Release` when building and `-C Release` when running CTest; see the Windows guide for exact commands.

To build only the core, maintenance utility, and tests on a computer without Qt:

```sh
cmake -S . -B build-core -DFRS_BUILD_GUI=OFF -DCMAKE_BUILD_TYPE=Release
cmake --build build-core --parallel 2
ctest --test-dir build-core --output-on-failure
```

The core-only build does not create the GUI required by the project brief.

CTest registers the integration executable as one test target; that executable runs the 53 individual test cases. GUI startup checks are separate workflow steps. A manual walkthrough remains necessary for screen layout and interactive behavior.

## Architecture and source layout

| Path | Purpose |
|---|---|
| `include/frs/domain/`, `src/domain/` | Domain objects, statuses, money, and validation helpers. |
| `include/frs/controllers/`, `src/controllers/` | Login, search, bookings, payments, customers, administration, and promotions. |
| `include/frs/repositories/`, `src/repositories/` | Six repository interfaces and concrete SQLite implementations. |
| `include/frs/infrastructure/`, `src/infrastructure/` | SQLite connection/statement RAII, transactions, integrity checks, and password hashing. |
| `include/frs/ui/`, `src/ui/` | Qt Widgets boundaries and the main application window. |
| `include/frs/ApplicationServices.h` | Constructs and connects repositories, controllers, shared session, and database. |
| `src/main.cpp` | GUI startup, per-user database, and command-line options. |
| `src/cli.cpp` | C++ database maintenance utility. |
| `database/` | Final schema, demonstration seed, and useful SQL queries. |
| `resources/EmbeddedSql.h.in` | Embeds the schema and seed during CMake configuration. |
| `tests/integration_tests.cpp` | Automated tests using isolated temporary databases. |
| `diagrams/` | Editable draw.io class diagram, PDF, and domain preview. |
| `docs/` | Windows setup, schema mapping, validation results, and third-party information. |
| `scripts/` | Windows build and deployment helpers. |
| `.github/workflows/build.yml` | Linux/Windows builds, tests, startup checks, and artifact packaging. |

The database uses the finalized class model: user subclasses are stored in one `users` table distinguished by role, each reservation represents one seat, and each reservation has at most one mutable simulated payment record. See [schema mapping](docs/SCHEMA_MAPPING.md) for field mappings.

## Model rules and scope

- All displayed/stored timestamps use UTC. Money is CAD, stored as integer cents. Percentage values use integer basis points.
- Seats use canonical numeric labels from `1` through aircraft capacity. A reservation belongs to one customer and one dated flight.
- Pending and confirmed reservations hold seats. Cancelling a reservation releases its seat and preserves its history.
- New reservations and new payment records start pending. Payment success and reservation confirmation are committed atomically.
- A failed payment retry reuses the same payment record. Successful payments are immutable; separate attempt history is not modeled.
- A pending booking can be repriced when modified. A confirmed booking can move to another flight only at the same fare. A seat-only change on its existing flight preserves the paid total.
- Monthly promotions are selected randomly from eligible offers on the customer's first eligible login that month, then recorded once per customer and year/month. Opening later than day one is supported. Promotion validity and display history are separate.
- The project does not process real payments, issue refunds, redeem promotion discounts, model multi-leg itineraries, or synchronize databases across computers.
- Database IDs are generated by SQLite. Foreign keys, triggers, uniqueness constraints, and controller transactions protect the model's invariants.

## What the team should commit to GitHub

Commit the project contents at the repository root, so `CMakeLists.txt` and `.github/workflows/build.yml` are in their expected locations. Include `include/`, `src/`, `resources/`, `database/*.sql`, `tests/`, `docs/`, `diagrams/`, `scripts/`, `vcpkg.json`, and the supplied repository configuration files.

Build outputs, local databases, SQLite journal/WAL files, per-user IDE settings, and downloaded dependency folders should remain outside source control. Each teammate can initialize a fresh local database from the same embedded schema and seed.

After the source is pushed, inspect the **Build and test C++ application** workflow. A Windows application download is available only after its Windows build and packaging steps succeed. The expected artifact name is **FlightReservationSystem-Windows**. This workflow has not already been run for you.

Before the final course demonstration, complete a GUI walkthrough on the target Windows machine: sign in as all three roles; book, pay, retry, modify, and cancel; verify persistence after restarting; check monthly promotion suppression; and test the complete deployed folder on a second Windows computer. Keep the resulting build/test evidence with the team's submission material.

## Supporting documents

- [Windows setup and running guide](docs/WINDOWS_SETUP.md)
- [Recorded validation and remaining checks](docs/VALIDATION.md)
- [Schema-to-class mapping](docs/SCHEMA_MAPPING.md)
- [Implementation mapping](docs/IMPLEMENTATION_MAP.md)
- [Manual GUI acceptance checks](docs/MANUAL_TESTS.md)
- [Third-party dependencies](docs/THIRD_PARTY.md)
- [Editable class diagram](diagrams/Flight_Reservation_System_Final.drawio)

Official setup references: [GitHub workflow artifacts](https://docs.github.com/en/actions/how-tos/manage-workflow-runs/download-workflow-artifacts), [vcpkg CMake integration](https://learn.microsoft.com/en-us/vcpkg/users/buildsystems/cmake-integration), and [Qt Windows deployment](https://doc.qt.io/qt-6/windows-deployment.html).
