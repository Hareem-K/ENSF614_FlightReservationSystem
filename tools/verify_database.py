"""Read-only integrity and model-invariant checks for an existing database."""
from __future__ import annotations

import argparse
import sqlite3
import sys
from common import audit_database, connect_existing, database_path, row_counts


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--database', help='Existing .db file; defaults to database/flights.db in this package.')
    args = parser.parse_args()
    try:
        with connect_existing(args.database, readonly=True) as connection:
            print(f'Database: {database_path(args.database)}')
            print(f'SQLite: {sqlite3.sqlite_version}')
            print(f'Schema version: {connection.execute("PRAGMA user_version").fetchone()[0]}')
            print('Foreign keys: ON; recursive triggers: ON for this connection')
            problems = audit_database(connection)
            if problems:
                for problem in problems:
                    print('FAIL:', problem)
                return 1
            for name, count in row_counts(connection).items():
                print(f'  {name}: {count}')
            print('PASS: integrity, foreign keys, cardinalities and persisted business rules.')
            print('This checks database state; GUI permissions, display and random selection remain application behavior.')
        connection.close()
        return 0
    except (OSError, RuntimeError, sqlite3.Error) as exc:
        print(f'Verification stopped: {exc}', file=sys.stderr)
        return 1


if __name__ == '__main__':
    raise SystemExit(main())
