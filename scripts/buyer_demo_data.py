"""Create the data set used by docs/BUYER_DEMO.md in a new directory.

usage: python3 scripts/buyer_demo_data.py DIRECTORY

Writes DIRECTORY/data/*.json. Start the server from DIRECTORY afterwards. Nothing is
written if any of these files already exists. The passwords are demo values only.
"""

import json
from pathlib import Path
import sys


DATA = {
    "users": [
        {"id": 1, "username": "admin", "role": "ADMIN", "password": "Admin1234"},
        {"id": 2, "username": "user1", "role": "MANAGER", "password": "Manager1234"},
        {"id": 3, "username": "user", "role": "BUYER", "password": "Buyer1234"},
        {"id": 4, "username": "user2", "role": "BUYER", "password": "Buyer1234"},
        {"id": 5, "username": "user3", "role": "BUYER", "password": "Buyer1234"},
    ],
    "cinemas": [
        {"id": 1, "name": "CGV1", "location": "Hanoi"},
        {"id": 2, "name": "CGV2", "location": "HCM"},
        {"id": 3, "name": "CGV Vincom", "location": "Hanoi"},
        {"id": 4, "name": "Lotte Cinema Da Nang", "location": "Da Nang"},
        {"id": 5, "name": "Galaxy Hai Phong", "location": "Hai Phong"},
        {"id": 6, "name": "CGV Can Tho", "location": "Can Tho"},
    ],
    "theaters": [
        {"id": 1, "cinema_id": 1, "name": "Phong1", "rows": 20, "columns": 20},
        {"id": 2, "cinema_id": 2, "name": "Phong2", "rows": 4, "columns": 8},
        {"id": 3, "cinema_id": 3, "name": "Phong VIP", "rows": 5, "columns": 8},
        {"id": 4, "cinema_id": 4, "name": "Phong1", "rows": 6, "columns": 10},
        {"id": 5, "cinema_id": 5, "name": "Phong1", "rows": 4, "columns": 6},
        {"id": 6, "cinema_id": 6, "name": "Phong1", "rows": 5, "columns": 10},
    ],
    "movies": [
        {"id": 1, "title": "P1", "genre": "hanh dong", "description": "", "duration": 210},
        {"id": 2, "title": "Avatar", "genre": "vien tuong", "description": "", "duration": 162},
        {"id": 3, "title": "The Dark Knight", "genre": "hanh dong", "description": "", "duration": 152},
        {"id": 4, "title": "Inside Out", "genre": "hoat hinh", "description": "", "duration": 95},
        {"id": 5, "title": "The Conjuring", "genre": "kinh di", "description": "", "duration": 112},
    ],
    # Showing 1 is in the past on purpose: it demonstrates SHOWING_STARTED.
    "showings": [
        {"id": 1, "movie_id": 1, "theater_id": 1, "starts_at": "1999-12-29 20:30"},
        {"id": 2, "movie_id": 1, "theater_id": 3, "starts_at": "2030-01-15 18:00"},
        {"id": 3, "movie_id": 2, "theater_id": 2, "starts_at": "2030-01-15 19:30"},
        {"id": 4, "movie_id": 3, "theater_id": 4, "starts_at": "2030-01-15 18:00"},
        {"id": 5, "movie_id": 4, "theater_id": 5, "starts_at": "2030-01-16 16:00"},
        {"id": 6, "movie_id": 5, "theater_id": 6, "starts_at": "2030-01-16 20:30"},
    ],
    "bookings": [
        {"id": 1, "user_id": 3, "showing_id": 1, "created_at": "1999-12-28 09:00:00",
         "status": "CONFIRMED", "seats": ["A1", "A2", "A3", "A4"]},
    ],
}


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__.strip())
    data = Path(sys.argv[1]) / "data"
    existing = [name for name in DATA if (data / f"{name}.json").exists()]
    if existing:
        sys.exit(f"{data} already holds {', '.join(existing)}. Choose a new directory.")
    data.mkdir(parents=True, exist_ok=True)
    for name, rows in DATA.items():
        (data / f"{name}.json").write_text(json.dumps(rows, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(f"Buyer demo data is ready in {data}")


if __name__ == "__main__":
    main()
