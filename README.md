# ENSF 614 - Flight Reservation System

## Final database and class-diagram baseline

This package implements the agreed class model in SQLite. Use its schema, sample data, and class diagram together as version 1 of the project design. The earlier team SQL is not an input to this database.

The package contains database utilities and a tested data model. The course GUI and its Java/C++ controllers remain application work to implement against this baseline.

## Open the database immediately

1. Extract the entire ZIP to a local folder on your PC.
2. Install [DB Browser for SQLite](https://sqlitebrowser.org/dl/) for your operating system.
3. Choose **Open Database** and open `database/flights.db` from the extracted folder.
4. Use **Database Structure** to inspect the model and **Browse Data** to inspect records.
5. Use **Execute SQL** to run individual examples from `database/queries.sql`.

The shipped database is already populated. Do not run setup again just to open it. SQLite uses a local file, so there is no separate database server, port, or database-engine login to configure. Demo application accounts are listed below. [1, 2]

The initial demo contains **9 application tables and 37 records**: 4 users, 5 airports, 3 aircraft, 4 routes, 8 flights, 6 reservations, 4 payments, and 3 promotions. `customer_promotions` starts empty so both demo customers can receive their first monthly promotion. These counts describe a fresh seed; normal application use changes them.

## Verify the shipped database

The utilities need Python 3.10 or newer with SQLite 3.37 or newer. They use Python's standard library; no `pip install` is needed. The SQLite minimum is required by the schema's `STRICT` tables. [3]

Open a terminal in the extracted package folder, the folder containing this README.

**Windows:**

```text
py tools/verify_database.py
py tools/check_demo_login.py --verify-demo-accounts
py -m unittest discover -s tests -v
```

**macOS or Linux:**

```text
python3 tools/verify_database.py
python3 tools/check_demo_login.py --verify-demo-accounts
python3 -m unittest discover -s tests -v
```

The tests use isolated databases. They are intended to verify the rules without changing your working database.

## Create the database from source

Use this when a GitHub clone does not include `database/flights.db`.

**Windows:**

```text
py tools/setup_database.py
py tools/verify_database.py
```

**macOS or Linux:**

```text
python3 tools/setup_database.py
python3 tools/verify_database.py
```

Setup creates `database/flights.db` using `database/schema.sql` and `database/seed.sql`. It refuses to overwrite an existing database. To make an additional fresh demo database, choose a new filename:

```text
py tools/setup_database.py --output database/flights_fresh.db
py tools/verify_database.py --database database/flights_fresh.db
```

On macOS/Linux, replace `py` with `python3`. Default paths are resolved from the package location; explicit relative `--output` and `--database` paths are resolved from the current terminal directory. Seed flight and promotion dates are relative to the UTC date on which setup runs. The scenarios and identifiers remain the same, while their dates roll forward when rebuilt.

## Demo application accounts

| Role | Email | Demo password |
| --- | --- | --- |
| Administrator | `admin@frs.example` | `AdminDemo!614` |
| Flight agent | `agent@frs.example` | `AgentDemo!614` |
| Customer | `customer1@frs.example` | `CustomerDemo!614` |
| Customer | `customer2@frs.example` | `CustomerDemo!614` |

These are deliberately published demonstration accounts. The database stores salted password hashes. `tools/check_demo_login.py` checks a supplied email/password against those hashes; it is a database utility, not the future GUI login screen. Run it without arguments for an interactive check.

## Model decisions

| Topic | Final rule |
| --- | --- |
| Reservation | One customer, one scheduled flight, and one named seat. |
| Seat labels | Numeric strings from `1` through aircraft capacity. |
| Seat allocation | `PENDING` and `CONFIRMED` reserve the seat; `CANCELLED` releases it. |
| Payment | At most one mutable payment record per reservation. Failed retries reuse that record. |
| Successful payment | The database trigger confirms the reservation in the successful payment operation; the application does not issue a separate confirmation update. |
| Modification | Pending bookings may reprice; confirmed flight changes require the same fare. |
| History | Cancellation preserves booking and payment records. |
| Promotion | One eligible randomly selected promotion per customer per calendar month. |
| Account mapping | `User`, `Customer`, `FlightAgent`, and `Admin` map to one `users` table with a role discriminator. |
| Money | One project currency, CAD. Domain decimal amounts are stored as integer CAD cents. |
| Percentages | Domain decimal percentages are stored as integer basis points; `2000` represents `20.00%`. |
| Timestamps | UTC text in `YYYY-MM-DD HH:MM:SS` format. |

See [the schema mapping](docs/SCHEMA_MAPPING.md) for the class-to-table and field mapping.

## Package contents

| Location | Purpose |
| --- | --- |
| `database/schema.sql` | Tables, indexes, views, and database rules. |
| `database/seed.sql` | Repeatable initial demonstration scenarios. |
| `database/flights.db` | Populated SQLite file included in the shared ZIP. |
| `database/queries.sql` | Queries for inspecting the model and sample data. |
| `tools/` | Setup, verification, login checking, and backup utilities. |
| `tests/test_database.py` | Acceptance tests for database behavior. |
| `diagrams/Flight_Reservation_System_Final.drawio` | Editable class diagram. |
| `diagrams/Flight_Reservation_System_Final.pdf` | PDF version of the class diagram. |
| `docs/TEAM_SETUP.md` | Complete teammate setup and sharing instructions. |
| `docs/SQLite_Team_Setup_Guide.pdf` | Portable PDF setup guide. |
| `docs/SCHEMA_MAPPING.md` | Implementation mapping and model rules. |

## Share with teammates

Send the complete finalized ZIP for a quick start, or share a GitHub repository containing the source files. Each teammate works with their own local database. Commit the schema, seed, tools, tests, diagrams, and documentation. The supplied `.gitignore` excludes working database files and SQLite sidecar files from normal commits.

For a snapshot of your current working data, use the backup utility and share the resulting file:

```text
py tools/backup_database.py --output database/flights_share.db
py tools/verify_database.py --database database/flights_share.db
```

The utility uses SQLite's backup mechanism and refuses to overwrite an existing destination. This produces a complete database snapshot rather than depending on a file copy while the application is writing. [4]

Full steps, platform differences, and troubleshooting are in [TEAM_SETUP.md](docs/TEAM_SETUP.md).

## Official references

1. DB Browser for SQLite: https://sqlitebrowser.org/ and https://sqlitebrowser.org/dl/
2. SQLite local-file architecture: https://www.sqlite.org/serverless.html
3. SQLite `STRICT` tables and version compatibility: https://www.sqlite.org/stricttables.html
4. SQLite backup mechanism: https://www.sqlite.org/backup.html

