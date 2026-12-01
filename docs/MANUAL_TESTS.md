# Desktop acceptance checklist

Run these checks after the Qt GUI is built. They have not been executed in the source-generation environment. Use a fresh database to keep the demonstration repeatable; the C++ integration tests already exercise the underlying controller/database behavior.

Create a separate demo file with `frs_db_tool init demo-check.db`, then launch the GUI with `--database demo-check.db`. All example account passwords are in the README.

| Check | Steps | Expected result |
|---|---|---|
| Startup | Start the application with no arguments on a first run | Login window appears; a fresh local database is created automatically |
| Invalid login | Enter a wrong password | A clear error appears; protected tabs remain unavailable |
| Customer workspace | Log in as customer1 | Search, bookings and own profile are available; admin/customer-management privileges are absent |
| Monthly promotion | Acknowledge the first offer, log out, log in again | Offer appears once for this customer/month; a different customer gets their own first offer |
| Flight search | Filter YYC to YVR, a seed flight's departure date, and Prairie Demo Air | Results match all filters; times are marked UTC and fares CAD |
| Schedule | Open a past day's schedule | Historical flights can be viewed, but cannot be booked |
| Booking | Select an available flight, choose a numbered seat, save | A pending booking appears and the seat count decreases |
| Payment failure/retry | Simulate failure; retry with success | The same booking becomes confirmed after success; one payment record is retained |
| Confirmation | Open a confirmed booking's confirmation, copy and save it | Correct customer, flight, seat, times and amount appear in the exported text |
| Modification | Move an unpaid booking to another flight; move a paid booking to a same-fare flight | Valid changes persist; a different-fare paid move is rejected |
| Cancellation | Cancel a future booking | It remains in history as cancelled and its seat becomes available |
| Past pending hold | Use a controlled test fixture with an unpaid past booking | Pending hold can be cancelled; a completed paid booking cannot be cancelled |
| Profile | Edit customer1's name/email, restart and sign in using the new email | Contact changes persist; the password remains valid |
| Agent workspace | Sign in as agent; add customer; book on their behalf | Customer selection works; their reservation appears under the correct owner |
| Administrator | Sign in as admin; add/update flight; add/edit unreferenced route and aircraft | Valid changes persist; customer booking controls are absent |
| Protected deletion | Try deleting a referenced route/aircraft or cancelling a flight with active bookings | Clear refusal; history and allocations remain intact |
| Outdated flight | Remove the seeded completed historical flight | It becomes archived while its confirmed booking history remains |
| Restart | Close and reopen the application | Reservations, payments, profiles and promotion history persist |
| Sign out | Sign out after viewing data; try navigating old screens | Login screen returns; protected old content is discarded |
| Packaging | Run the packaged folder on a second Windows PC | Program starts with its DLLs/plugins present; first-run database is writable |

Record the build/commit, Windows version, Qt version, pass/fail result and any screenshot when performing final acceptance. The GitHub workflow's login screenshot is only a startup check; it does not replace these user-flow checks.
