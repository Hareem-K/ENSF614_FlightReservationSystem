# ENSF614_FlightReservationSystem

## Installation
### Install SQLite
Go to https://www.sqlite.org/download.html, search for the version compatible with your operating system, download an extract the .zip file. Move it to your desired application folder (e.g. C:\Program Files) and add the folder (e.g. C:\Program Files\sqlite) to your system variables.

Reopen your terminal to reload the newly set system variable (in VSCode: cmd + shift + p -> Developer: Reload Window) and execute `sqlite3 --version` to check that the installation was successful.

In the terminal, execute `sqlite3 database/flights.db`to create the database file.