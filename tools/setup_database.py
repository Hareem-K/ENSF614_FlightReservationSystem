"""Create a fresh database from schema + demo seed; never overwrite a file."""
from __future__ import annotations

import argparse
import os
import sqlite3
import sys
from pathlib import Path

from common import ROOT, audit_database, configure_connection, database_path, require_runtime, row_counts


def build_database(output: str | Path | None = None, seed: bool = True) -> Path:
    require_runtime()
    target = database_path(output)
    schema = (ROOT / 'database/schema.sql').read_text(encoding='utf-8')
    seed_sql = (ROOT / 'database/seed.sql').read_text(encoding='utf-8') if seed else ''
    target.parent.mkdir(parents=True, exist_ok=True)
    try:
        # Atomic exclusive creation: an existing file is never overwritten.
        descriptor = os.open(target, os.O_CREAT | os.O_EXCL | os.O_WRONLY, 0o600)
    except FileExistsError:
        raise FileExistsError(
            f'Already exists: {target}\n'
            'No changes were made. Verify the existing file, or choose a new --output path.'
        ) from None
    os.close(descriptor)
    connection = None
    try:
        connection = configure_connection(sqlite3.connect(target))
        connection.executescript('BEGIN IMMEDIATE;\n' + schema + '\n' + seed_sql + '\nCOMMIT;')
        problems = audit_database(connection)
        if problems:
            raise RuntimeError('\n'.join(problems))
        connection.close()
        connection = None
        return target
    except Exception:
        if connection is not None:
            if connection.in_transaction:
                connection.rollback()
            connection.close()
        # Only the newly claimed file is removed after unsuccessful setup.
        target.unlink(missing_ok=True)
        raise


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', help='New database path; default is database/flights.db in this package.')
    parser.add_argument('--schema-only', action='store_true', help='Create tables/rules without demonstration records.')
    args = parser.parse_args()
    try:
        target = build_database(args.output, seed=not args.schema_only)
        connection = configure_connection(sqlite3.connect(target))
        print(f'Created: {target}')
        print(f'SQLite: {sqlite3.sqlite_version}; schema version: 1')
        for name, count in row_counts(connection).items():
            print(f'  {name}: {count}')
        connection.close()
        print('Integrity and foreign-key checks: PASS')
        print('Open this file with DB Browser for SQLite, or run tools/verify_database.py.')
        return 0
    except (OSError, RuntimeError, sqlite3.Error) as exc:
        print(f'Setup stopped: {exc}', file=sys.stderr)
        return 1


if __name__ == '__main__':
    raise SystemExit(main())
