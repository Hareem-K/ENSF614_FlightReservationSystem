"""Create a consistent SQLite backup snapshot at a NEW path; never overwrite."""
from __future__ import annotations

import argparse
import os
import sqlite3
import sys
from common import audit_database, configure_connection, connect_existing, database_path


def backup_database(source=None, output=None):
    if output is None:
        raise ValueError('Choose a new snapshot filename with --output.')
    target = database_path(output)
    origin = database_path(source)
    if target == origin:
        raise ValueError('The backup path must differ from the source database.')
    reader = connect_existing(origin, readonly=True)
    writer = None
    claimed = False
    try:
        target.parent.mkdir(parents=True, exist_ok=True)
        descriptor = os.open(target, os.O_CREAT | os.O_EXCL | os.O_WRONLY, 0o600)
        os.close(descriptor)
        claimed = True
        writer = configure_connection(sqlite3.connect(target))
        reader.backup(writer)
        problems = audit_database(writer)
        if problems:
            raise RuntimeError('Backup verification failed: ' + '; '.join(problems))
        writer.close(); writer = None
        return target
    except Exception:
        if writer is not None:
            writer.close()
        if claimed:
            target.unlink(missing_ok=True)
        raise
    finally:
        reader.close()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--database', help='Source file; default is database/flights.db.')
    parser.add_argument('--output', required=True, help='NEW snapshot path; existing files are never replaced.')
    args = parser.parse_args()
    try:
        result = backup_database(args.database, args.output)
        print(f'Created and verified snapshot: {result}')
        print('Share this snapshot as a copy; each teammate opens their own local file.')
        return 0
    except (ValueError, OSError, RuntimeError, sqlite3.Error) as exc:
        print(f'Backup stopped: {exc}', file=sys.stderr)
        return 1


if __name__ == '__main__':
    raise SystemExit(main())
