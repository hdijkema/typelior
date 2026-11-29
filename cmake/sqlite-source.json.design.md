# SQLite source provenance

Pin unmodified SQLite 3.54.1 amalgamation from the official 2026 archive. Record the
upstream SHA3-256 of that archive and SHA256 of sqlite3.c/h/ext.h. Recovery.cmake
checks the two compiled inputs. Provisioned source remains under shared dependencies;
build configuration never downloads or modifies it. SQLite's public-domain notice
is retained in LICENSES/sqlite.txt. Updating source/version requires requalification.
