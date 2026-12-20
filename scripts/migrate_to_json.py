"""Split earlier TicketBooking data into one JSON file per collection."""

import argparse
import contextlib
import fcntl
from getpass import getpass
import json
import os
from pathlib import Path
import sqlite3
import tempfile


PREVIOUS_FILENAMES = {
    "users": "tk.json",
    "movies": "phim.json",
    "cinemas": "rap.json",
    "theaters": "phong.json",
    "showings": "suat_chieu.json",
    "bookings": "dat_ve.json",
}


def read_previous_data(directory):
    previous = {key: directory / name for key, name in PREVIOUS_FILENAMES.items()}
    if any(path.exists() for path in previous.values()):
        if not all(path.is_file() for path in previous.values()):
            raise ValueError("The earlier JSON data is missing one or more files.")
        return {key: json.loads(path.read_text(encoding="utf-8")) for key, path in previous.items()}

    combined = directory / "tickets.json"
    if combined.is_file():
        return json.loads(combined.read_text(encoding="utf-8"))
    legacy = directory / "tickets.sqlite3"
    if legacy.is_file():
        return read_legacy(legacy)
    raise FileNotFoundError(f"No earlier ticket data in {directory}")


def read_legacy(source):
    with contextlib.closing(sqlite3.connect(f"{source.resolve().as_uri()}?mode=ro", uri=True)) as db:
        db.row_factory = sqlite3.Row
        db.execute("BEGIN")
        if db.execute("PRAGMA foreign_key_check").fetchone() is not None:
            raise ValueError("The old database contains broken references.")

        data = {table: [dict(row) for row in db.execute(f"SELECT * FROM {table} ORDER BY id")]
                for table in PREVIOUS_FILENAMES}
        bookings = {booking["id"]: booking for booking in data["bookings"]}
        for booking in bookings.values():
            booking["seats"] = []
        for row in db.execute("SELECT booking_id, seat FROM booked_seats ORDER BY booking_id, seat"):
            bookings[row["booking_id"]]["seats"].append(row["seat"])
    return data


def upgrade_passwords(users):
    for user in users:
        if "password" not in user:
            while True:
                password = getpass(f"New password for {user['username']}: ")
                if 6 <= len(password) <= 32 and not any(
                    char.isspace() or ord(char) < 32 or ord(char) == 127 for char in password
                ):
                    user["password"] = password
                    break
                print("Use 6–32 characters without spaces or control characters.")
        user.pop("salt", None)
        user.pop("password_hash", None)


def write_json(path, rows):
    fd = os.open(path, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600)
    with os.fdopen(fd, "w", encoding="utf-8") as file:
        json.dump(rows, file, ensure_ascii=False, indent=2)
        file.write("\n")
        file.flush()
        os.fsync(file.fileno())


def reset_passwords(directory):
    destination = directory / "users.json"
    lock_fd = os.open(directory / ".tickets.lock", os.O_CREAT | os.O_RDWR, 0o600)
    with os.fdopen(lock_fd, "rb") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        users = json.loads(destination.read_text(encoding="utf-8"))
        if not isinstance(users, list):
            raise ValueError("Expected a user array.")
        upgrade_passwords(users)
        with tempfile.TemporaryDirectory(dir=directory, prefix=".tickets-passwords.") as staging:
            path = Path(staging) / destination.name
            write_json(path, users)
            os.replace(path, destination)


def migrate(directory):
    destinations = {key: directory / f"{key}.json" for key in PREVIOUS_FILENAMES}
    lock_fd = os.open(directory / ".tickets.lock", os.O_CREAT | os.O_RDWR, 0o600)
    with os.fdopen(lock_fd, "rb") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        for destination in destinations.values():
            if destination.exists() or destination.is_symlink():
                raise FileExistsError(f"Ticket data already exists at {destination}")

        data = read_previous_data(directory)
        if not isinstance(data, dict) or any(not isinstance(data.get(key), list) for key in destinations):
            raise ValueError("The earlier ticket data is missing one or more collections.")
        upgrade_passwords(data["users"])

        with tempfile.TemporaryDirectory(dir=directory, prefix=".tickets-migration.") as staging:
            for key, destination in destinations.items():
                path = Path(staging) / destination.name
                write_json(path, data[key])

            published = []
            try:
                for destination in destinations.values():
                    os.link(Path(staging) / destination.name, destination)
                    published.append(destination)
            except OSError:
                for destination in published:
                    destination.unlink()
                raise
    return data


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--data-dir", type=Path, default=Path("data"), help="Directory containing earlier ticket data")
    parser.add_argument("--reset-passwords", action="store_true", help="Set passwords for accounts from the previous format")
    args = parser.parse_args()
    try:
        if args.reset_passwords:
            reset_passwords(args.data_dir)
            print("Updated account passwords.")
            return
        data = migrate(args.data_dir)
    except (OSError, ValueError, sqlite3.Error) as error:
        parser.exit(1, f"{error}\n")
    counts = ", ".join(f"{len(data[key])} {key}" for key in ("users", "movies", "showings", "bookings"))
    print(f"Created JSON files in {args.data_dir} ({counts})")


if __name__ == "__main__":
    main()
