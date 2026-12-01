"""Portable demo password format; can be implemented by the future Java/C++ GUI.

Format: pbkdf2_sha256$iterations$base64(salt)$base64(derived_key)
Password encoding: UTF-8. Salt: 16 random bytes. Key: 32 bytes.
"""
from __future__ import annotations

import base64
import binascii
import hashlib
import hmac
import secrets

ITERATIONS = 600_000


def hash_password(password: str, iterations: int = ITERATIONS) -> str:
    if not password:
        raise ValueError('A password must not be empty.')
    salt = secrets.token_bytes(16)
    key = hashlib.pbkdf2_hmac('sha256', password.encode('utf-8'), salt, iterations, dklen=32)
    return '$'.join(['pbkdf2_sha256', str(iterations),
                     base64.b64encode(salt).decode('ascii'),
                     base64.b64encode(key).decode('ascii')])


def verify_password(password: str, encoded: str) -> bool:
    try:
        algorithm, rounds, salt_text, key_text = encoded.split('$')
        iterations = int(rounds)
        if algorithm != 'pbkdf2_sha256' or not 100_000 <= iterations <= 2_000_000:
            return False
        salt = base64.b64decode(salt_text, validate=True)
        expected = base64.b64decode(key_text, validate=True)
        if len(salt) != 16 or len(expected) != 32:
            return False
        actual = hashlib.pbkdf2_hmac('sha256', password.encode('utf-8'), salt, iterations, dklen=32)
        return hmac.compare_digest(actual, expected)
    except (ValueError, TypeError, binascii.Error, OverflowError):
        return False
