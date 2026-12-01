"""Verify email/password hashes in the database; this is not the GUI application."""
from __future__ import annotations

import argparse
import getpass
import sqlite3
import sys
from auth import verify_password
from common import connect_existing, database_path

DEMO_ACCOUNTS = [
    ('admin@frs.example', 'AdminDemo!614', 'ADMIN'),
    ('agent@frs.example', 'AgentDemo!614', 'FLIGHT_AGENT'),
    ('customer1@frs.example', 'CustomerDemo!614', 'CUSTOMER'),
    ('customer2@frs.example', 'CustomerDemo!614', 'CUSTOMER'),
]


def authenticate(connection, email: str, password: str):
    user = connection.execute('SELECT * FROM users WHERE email=? COLLATE NOCASE', (email.strip(),)).fetchone()
    return user if user is not None and verify_password(password, user['password_hash']) else None


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--database', help='Existing database file; default is database/flights.db.')
    parser.add_argument('--verify-demo-accounts', action='store_true', help='Check all four documented seed accounts without prompting.')
    args = parser.parse_args()
    try:
        with connect_existing(args.database, readonly=True) as connection:
            print(f'Database: {database_path(args.database)}')
            if args.verify_demo_accounts:
                passed = True
                for email, password, expected_role in DEMO_ACCOUNTS:
                    user = authenticate(connection, email, password)
                    ok = user is not None and user['role'] == expected_role
                    print(f'{"PASS" if ok else "FAIL"}: {email} ({expected_role})')
                    passed = passed and ok
                return 0 if passed else 1
            email = input('Email: ')
            password = getpass.getpass('Password (hidden while typing): ')
            user = authenticate(connection, email, password)
            if user is None:
                print('Login check failed: incorrect email or password.')
                return 1
            print(f'Login check passed: {user["name"]}; role={user["role"]}; userId={user["user_id"]}')
            print('For customers, this same userId is the reservation/customer-promotion customerId.')
        connection.close()
        return 0
    except (OSError, RuntimeError, sqlite3.Error, EOFError) as exc:
        print(f'Login check stopped: {exc}', file=sys.stderr)
        return 1


if __name__ == '__main__':
    raise SystemExit(main())
