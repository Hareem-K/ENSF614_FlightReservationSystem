# SQLite Team Setup and Sharing Guide

## 1. What the team is receiving

This is the version 1 database and class-diagram baseline for the ENSF 614 Flight Reservation System. The SQLite schema implements the class model supplied with this package. Every team member should use this same release when implementing the application.

The package includes a ready-to-open database, SQL source files, setup and verification tools, acceptance tests, an editable draw.io diagram, and a PDF class diagram. It does not include the final course GUI. The Python scripts are small database utilities and do not determine whether the GUI is written in Java or C++.

Choose the appropriate starting point:

| What you received | What to do |
| --- | --- |
| Complete ZIP containing `database/flights.db` | Extract it and open the included database. Setup has already been performed. |
| GitHub clone with SQL and tools but no database file | Run the setup command in Section 4. |
| A database snapshot from a teammate | Save it under a distinct local name, open it, and verify it before using it. |

## 2. Required software

**For visually inspecting the supplied database:** install [DB Browser for SQLite](https://sqlitebrowser.org/dl/). Use the installer appropriate for Windows, macOS, or your Linux distribution. The application provides table browsing and an SQL editor. [1]

**For creating, verifying, testing, or backing up through the included utilities:** use Python 3.10 or newer whose bundled SQLite library is version 3.37 or newer. The schema uses SQLite `STRICT` tables, which require SQLite 3.37 or later. The setup tool checks compatibility. No Python packages need to be installed separately. [2]

Python installers are available from https://www.python.org/downloads/. Install a current supported Python release if the commands below are unavailable or report an old SQLite library.

SQLite uses a local database file. It does not require a separate database-server installation, hostname, network port, or engine username/password. The demo application credentials in Section 6 are rows used by the future login workflow. [3]

## 3. Windows quick start: open the included database

1. Download the complete finalized ZIP.
2. Right-click the ZIP and choose **Extract All**. Extract all files into a local working folder, such as `Documents\ENSF614_Final`.
3. Open the extracted folder. Locate the folder containing `README.md`, `database`, `tools`, `tests`, and `diagrams`.
4. Launch DB Browser for SQLite.
5. Choose **Open Database** and select `database\flights.db` in that extracted folder.
6. Open **Database Structure** to inspect the tables and views. Use **Browse Data** and its table selector to see records.
7. Use **Execute SQL** to run a query, for example:

```sql
SELECT * FROM flight_availability;
```

The `flight_availability` view shows the derived availability for flights. Flight status and departure time must also be considered by the application's search and booking workflow.

For other examples, open `database/queries.sql` and run one numbered query at a time. The file contains inspection queries; it is not the schema-creation script.

The included database has already been initialized. Do not rerun `schema.sql` or `seed.sql` on it. Open the actual `.db` file, rather than a DB Browser project file or an SQL source file.

## 4. Build a fresh database from source

Use these steps when the database file is absent, such as after cloning the repository from GitHub.

### Windows

Open PowerShell or Command Prompt in the package folder containing `README.md`.

```text
py --version
py -c "import sqlite3; print(sqlite3.sqlite_version)"
py tools/setup_database.py
py tools/verify_database.py
```

If your Python installation uses `python` instead of the Windows `py` command, use that command consistently. Confirm that it launches the intended Python installation.

### macOS and Linux

Open Terminal in the package folder containing `README.md`.

```text
python3 --version
python3 -c "import sqlite3; print(sqlite3.sqlite_version)"
python3 tools/setup_database.py
python3 tools/verify_database.py
```

Setup builds `database/flights.db` from the supplied schema and seed. An existing database is preserved: the tool stops instead of overwriting it.

To create a separate fresh copy for an experiment:

```text
py tools/setup_database.py --output database/flights_fresh.db
py tools/verify_database.py --database database/flights_fresh.db
```

Replace `py` with `python3` on macOS/Linux. Keep the existing working database until the team has finished with its data.

Default file locations are resolved from the package directory. An explicit relative `--output` or `--database` path is resolved from the terminal's current directory. Running commands from the README folder keeps those examples unambiguous. Use quotes around paths containing spaces.

### Seed date policy

The schema and demonstration scenarios are repeatable. Flight and promotion dates are computed relative to SQLite's UTC date when setup runs so that a newly built demonstration remains useful. The prebuilt database is a snapshot from its creation date. Rebuilding on a later date preserves the scenario structure and identifiers, but produces later demonstration dates.

Monthly promotion display history starts empty, so each demo customer can receive the first eligible promotion for their calendar month. Treat the supplied SQL as the source of the demo scenario; a working database may subsequently have different records after teammates test booking, payment, and promotion operations.

## 5. Verify the database and run the acceptance tests

For the default database on Windows:

```text
py tools/verify_database.py
py tools/check_demo_login.py --verify-demo-accounts
py -m unittest discover -s tests -v
```

For macOS/Linux:

```text
python3 tools/verify_database.py
python3 tools/check_demo_login.py --verify-demo-accounts
python3 -m unittest discover -s tests -v
```

Verification checks the schema version, expected table set, integrity, foreign-key relationships, and relevant persisted data invariants. The login check verifies the supplied demo passwords against the stored hashes. Acceptance tests exercise the database rules using isolated test databases.

A fresh database has **9 application tables and 37 sample records**:

| Table | Initial records |
| --- | ---: |
| `users` | 4 |
| `airports` | 5 |
| `aircraft` | 3 |
| `routes` | 4 |
| `flights` | 8 |
| `reservations` | 6 |
| `payments` | 4 |
| `promotions` | 3 |
| `customer_promotions` | 0 |

These are initial demo counts, not permanent limits. The database uses 16 triggers plus table constraints and indexes to enforce its rules. After legitimate application use, row counts can change while verification still passes.

To inspect the connected file and schema version in DB Browser:

```sql
PRAGMA database_list;
PRAGMA user_version;
PRAGMA integrity_check;
PRAGMA foreign_key_check;
```

The database path should be the file you intended to open. The schema version should be `1`. A clean integrity check returns `ok`; a clean foreign-key data check returns no result rows.

## 6. Demo login accounts

| Role | Email | Password |
| --- | --- | --- |
| Administrator | `admin@frs.example` | `AdminDemo!614` |
| Flight agent | `agent@frs.example` | `AgentDemo!614` |
| Customer | `customer1@frs.example` | `CustomerDemo!614` |
| Customer | `customer2@frs.example` | `CustomerDemo!614` |

These are intentionally shared course-demo credentials. Their password hashes are stored in `users.password_hash`. The hash format and application mapping are documented in `docs/SCHEMA_MAPPING.md`.

To try an account interactively:

```text
py tools/check_demo_login.py
```

Enter an email and its password when prompted. For another database file:

```text
py tools/check_demo_login.py --database database/flights_fresh.db
```

The utility checks database credentials. Role-specific screens and actions will be supplied by the future GUI and controllers.

## 7. Design rules every teammate must follow

| Area | Agreed rule |
| --- | --- |
| User roles | `User` and its three role subclasses are persisted in the `users` table using `role`. |
| Login | Email and password; use the supplied hashing format when implementing verification. |
| Reservation | Exactly one customer, one dated flight, and one seat. |
| Seat label | Canonical numeric string from `1` through the assigned aircraft's capacity. |
| Availability | Seats in `PENDING` or `CONFIRMED` reservations are allocated; cancellation releases them. |
| Payment record | Zero or one record per reservation. A failed retry reuses the same payment ID. |
| Payment success | The database trigger confirms the reservation as part of the same operation; no separate application confirmation update is needed. |
| Modification | Pending reservations may change fare; confirmed flight changes require an equal fare. |
| Cancellation | Preserve reservation/payment history. A cancelled reservation cannot be paid or modified. |
| Promotion | At most one display per customer per year/month; display an eligible offer before recording it. |
| Money | Use CAD as the project currency. Store integer CAD cents and convert deliberately to/from the domain decimal representation. |
| Percentage | Store integer basis points; for example, `2000` is `20.00%`. |
| Timestamps | Store UTC using `YYYY-MM-DD HH:MM:SS`; show the time basis clearly in the GUI. |

The schema uses constraints and triggers for critical consistency checks. Controllers still handle the authenticated user's permissions, input feedback, random promotion selection, screen flow, and the remaining application workflow. They should use transactions and parameterized SQL.

Match the included utilities' connection configuration on every application connection, before starting a transaction:

```sql
PRAGMA foreign_keys = ON;
PRAGMA recursive_triggers = ON;
PRAGMA busy_timeout = 5000;
```

The timeout is 5,000 milliseconds. These settings apply to the current connection. In particular, running the foreign-key statement during setup does not permanently enable enforcement for every future application connection. [4]

For payment success, update the existing payment record from `PENDING` to `SUCCESSFUL` with its result timestamp and transaction reference. The database trigger makes the matching reservation `CONFIRMED` in that operation. The application should read the resulting reservation and generate its confirmation; it should not independently perform a second confirmation update.

The class-diagram files are `diagrams/Flight_Reservation_System_Final.drawio` and `diagrams/Flight_Reservation_System_Final.pdf`. Use `docs/SCHEMA_MAPPING.md` when implementing the class-to-table conversions.

## 8. Share the finalized package with the team

### Simple handoff: share the ZIP

Share the complete finalized ZIP through the team's usual file-sharing channel. Each teammate should extract the entire package into their own local folder and follow Section 3. Sharing only the `.db` file gives them data, but leaves out the reproducible schema, tools, tests, and agreed diagram.

All teammates begin from the same release. After extraction, their local edits are independent: changing one PC's database does not automatically update another PC's database.

### Ongoing development: use GitHub for source

Keep these items in the repository:

- `database/schema.sql`, `database/seed.sql`, and `database/queries.sql`.
- The setup, verification, credential-check, and backup utilities in `tools/`.
- The acceptance tests in `tests/`.
- The editable class diagram and its PDF in `diagrams/`.
- The README and documentation in `docs/`.
- The supplied `.gitignore`.

Each teammate clones or updates the repository, then runs setup if their local database does not exist. Commit agreed schema/seed changes together with corresponding diagram, mapping, and test changes. A changed SQL file does not automatically migrate an existing `.db` file.

The working database and SQLite journal/WAL sidecar files are excluded by the supplied `.gitignore`. Distribute an intentional, version-labelled database snapshot in a release ZIP when a common data snapshot is useful. Do not use one actively edited file on a shared drive as every teammate's development database.

## 9. Share a snapshot of your current data

Use the backup utility when a teammate needs your current records:

```text
py tools/backup_database.py --output database/flights_share.db
py tools/verify_database.py --database database/flights_share.db
```

For a nondefault source:

```text
py tools/backup_database.py --database database/flights_fresh.db --output database/flights_share_v2.db
py tools/verify_database.py --database database/flights_share_v2.db
```

Use `python3` on macOS/Linux. The backup utility creates a consistent SQLite snapshot and refuses to overwrite an existing destination. SQLite's backup mechanism captures committed database content without relying on copying only the main file while another process is writing. [5]

Share the resulting snapshot with its schema version and the matching source release. The recipient should save it under a new local filename, verify it, and point their application or DB Browser to that file. Preserve any existing local database until its records are no longer needed.

## 10. Start a clean demo without losing work

Create a new file with `--output`, verify it, and open that new file. This is the easiest way to repeat first-run promotion and booking demonstrations without erasing an existing working database.

```text
py tools/setup_database.py --output database/flights_demo2.db
py tools/verify_database.py --database database/flights_demo2.db
```

The fresh file follows the initial seed scenario. If you want to preserve particular records from an older schema, plan an explicit migration; rerunning the creation scripts is not a migration.

## 11. Common setup problems

| Symptom | What to check |
| --- | --- |
| `py` or `python3` is not found | Install Python or use the command provided by your existing installation. Reopen the terminal after installation. |
| Python exists but SQLite is too old | Check the two version commands in Section 4. Use a current Python build with SQLite 3.37 or newer. |
| Setup says the database already exists | Open or verify that file. For a fresh scenario, choose a new `--output` filename. |
| `no such table` or an empty database | Check `PRAGMA database_list;`. The app may be pointing to a different, accidentally created file. |
| DB Browser reports a locked database | Finish or revert unsaved edits, close other writers, then retry. Use the backup utility for a shareable snapshot. |
| A seat insert is rejected | Check the numeric seat label, capacity, flight state, and whether another active reservation holds it. |
| A payment update is rejected | Check its reservation, amount, current status, and the allowed retry sequence in the schema mapping. |
| Promotion appears only once | That is expected for a customer/month already recorded in `customer_promotions`. A different customer has an independent display record. |
| A teammate's changes do not appear on my PC | Local database files are independent. Update shared source files or deliberately exchange a snapshot. |

## 12. Handoff checklist

- Every teammate has the same source release and final class diagram.
- Each person can open their own local database in DB Browser.
- Verification succeeds on each working database.
- Demo credentials can be verified using the provided utility.
- Acceptance tests pass in the development environment.
- Application code uses the correct database path and enables foreign keys for every connection.
- Database changes, diagram changes, and tests are reviewed together before adopting a new baseline.

## Official references

1. DB Browser for SQLite: https://sqlitebrowser.org/ and https://sqlitebrowser.org/dl/
2. SQLite `STRICT` tables: https://www.sqlite.org/stricttables.html
3. SQLite local-file architecture: https://www.sqlite.org/serverless.html
4. SQLite foreign-key connection setting: https://www.sqlite.org/foreignkeys.html
5. SQLite backup mechanism: https://www.sqlite.org/backup.html
