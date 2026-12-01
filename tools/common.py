"""Shared paths and SQLite connection policy. Python standard library only."""
from __future__ import annotations

import sqlite3
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DEFAULT_DATABASE = ROOT / 'database' / 'flights.db'
SCHEMA_VERSION = 1
MIN_SQLITE = (3, 37, 0)
TABLES = (
    'users', 'airports', 'aircraft', 'routes', 'flights',
    'reservations', 'payments', 'promotions', 'customer_promotions',
)


def require_runtime() -> None:
    if sys.version_info < (3, 10):
        raise RuntimeError('Use Python 3.10 or newer for these helper scripts.')
    if sqlite3.sqlite_version_info < MIN_SQLITE:
        raise RuntimeError(
            f'SQLite {sqlite3.sqlite_version} is too old. This schema uses STRICT '
            'tables and needs SQLite 3.37.0 or newer. Install a current Python '
            'build, or open the supplied database using a current DB Browser for SQLite.'
        )


def database_path(value: str | Path | None = None) -> Path:
    return (Path(value).expanduser() if value is not None else DEFAULT_DATABASE).resolve()


def configure_connection(connection: sqlite3.Connection) -> sqlite3.Connection:
    # Configure BEFORE beginning a transaction. Settings are connection-specific.
    connection.execute('PRAGMA foreign_keys = ON')
    connection.execute('PRAGMA recursive_triggers = ON')
    connection.execute('PRAGMA busy_timeout = 5000')
    if connection.execute('PRAGMA foreign_keys').fetchone()[0] != 1:
        raise RuntimeError('Foreign-key enforcement was not enabled.')
    connection.row_factory = sqlite3.Row
    return connection


def connect_existing(value: str | Path | None = None, readonly: bool = False) -> sqlite3.Connection:
    require_runtime()
    path = database_path(value)
    if not path.is_file():
        raise FileNotFoundError(
            f'Database not found: {path}\n'
            'Run tools/setup_database.py once, or pass --database with an existing file.'
        )
    # mode=rw/ro refuses accidental creation of an empty database at a wrong path.
    mode = 'ro' if readonly else 'rw'
    connection = sqlite3.connect(path.as_uri() + '?mode=' + mode, uri=True, timeout=5)
    return configure_connection(connection)


def row_counts(connection: sqlite3.Connection) -> dict[str, int]:
    return {name: connection.execute(f'SELECT COUNT(*) FROM "{name}"').fetchone()[0]
            for name in TABLES}


def audit_database(connection: sqlite3.Connection) -> list[str]:
    """Check persisted invariants without changing application records."""
    errors: list[str] = []
    if connection.execute('PRAGMA user_version').fetchone()[0] != SCHEMA_VERSION:
        errors.append(f'Expected schema user_version={SCHEMA_VERSION}.')
    actual = {r[0] for r in connection.execute(
        "SELECT name FROM sqlite_schema WHERE type='table' AND name NOT LIKE 'sqlite_%'"
    )}
    if actual != set(TABLES):
        errors.append(f'Application tables differ: expected {sorted(TABLES)}, found {sorted(actual)}.')
        return errors
    integrity = [r[0] for r in connection.execute('PRAGMA integrity_check')]
    if integrity != ['ok']:
        errors.append('Integrity check failed: ' + '; '.join(integrity))
    fk = connection.execute('PRAGMA foreign_key_check').fetchall()
    if fk:
        errors.append(f'Foreign-key violations: {[tuple(r) for r in fk]}')
    checks = [
        ('noncustomer reservation owner', '''
            SELECT COUNT(*) FROM reservations r JOIN users u ON u.user_id=r.customer_id
            WHERE u.role <> 'CUSTOMER' '''),
        ('noncustomer promotion owner', '''
            SELECT COUNT(*) FROM customer_promotions c JOIN users u ON u.user_id=c.customer_id
            WHERE u.role <> 'CUSTOMER' '''),
        ('duplicate active flight/seat', '''
            SELECT COUNT(*) FROM (
                SELECT flight_id,seat_number FROM reservations
                WHERE status IN ('PENDING','CONFIRMED')
                GROUP BY flight_id,seat_number HAVING COUNT(*)>1) '''),
        ('active seat outside aircraft capacity', '''
            SELECT COUNT(*) FROM reservations r
            JOIN flights f ON f.flight_id=r.flight_id
            JOIN aircraft a ON a.aircraft_id=f.aircraft_id
            WHERE r.status IN ('PENDING','CONFIRMED') AND
                (CAST(r.seat_number AS INTEGER)<1 OR CAST(r.seat_number AS INTEGER)>a.capacity) '''),
        ('confirmed reservation without matching successful payment', '''
            SELECT COUNT(*) FROM reservations r
            LEFT JOIN payments p ON p.reservation_id=r.reservation_id
            WHERE r.status='CONFIRMED' AND
                (p.payment_id IS NULL OR p.status<>'SUCCESSFUL' OR p.amount_cents<>r.total_amount_cents) '''),
        ('successful payment without a consistent reservation', '''
            SELECT COUNT(*) FROM payments p JOIN reservations r ON r.reservation_id=p.reservation_id
            WHERE p.status='SUCCESSFUL' AND
                (r.status NOT IN ('CONFIRMED','CANCELLED') OR p.amount_cents<>r.total_amount_cents) '''),
        ('pending reservation/payment amount mismatch', '''
            SELECT COUNT(*) FROM payments p JOIN reservations r ON r.reservation_id=p.reservation_id
            WHERE r.status='PENDING' AND p.amount_cents<>r.total_amount_cents '''),
        ('duplicate payment record', '''
            SELECT COUNT(*) FROM (SELECT reservation_id FROM payments
            GROUP BY reservation_id HAVING COUNT(*)>1) '''),
        ('duplicate customer/month promotion', '''
            SELECT COUNT(*) FROM (SELECT customer_id,display_month FROM customer_promotions
            GROUP BY customer_id,display_month HAVING COUNT(*)>1) '''),
        ('promotion display outside validity or wrong month', '''
            SELECT COUNT(*) FROM customer_promotions c
            JOIN promotions p ON p.promotion_id=c.promotion_id
            WHERE substr(c.shown_at,1,7)<>c.display_month
               OR date(c.shown_at) NOT BETWEEN p.start_date AND p.end_date '''),
    ]
    for description, sql in checks:
        count = connection.execute(sql).fetchone()[0]
        if count:
            errors.append(f'{description}: {count} row(s).')
    return errors
