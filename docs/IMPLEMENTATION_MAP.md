# Implementation map

## Layers and source locations

| Layer | Classes | Source |
|---|---|---|
| Domain | User, Customer, FlightAgent, Admin, Airport, Aircraft, Route, Flight, Reservation, Payment, Promotion, CustomerPromotion | `include/frs/domain/Models.h`, `src/domain/Models.cpp` |
| Control | LoginController, FlightSearchController, ReservationManagementController, PaymentController, CustomerManagementController, FlightManagementController, PromotionController | `include/frs/controllers/Controllers.h`, `src/controllers/Controllers.cpp` |
| Repository contracts | UserRepository, FlightRepository, ReservationRepository, PaymentRepository, FlightCatalogRepository, PromotionRepository | `include/frs/repositories/Repositories.h` |
| SQLite implementations | Six corresponding SQLite...Repository classes | `include/frs/repositories/SQLiteRepositories.h`, `src/repositories/SQLiteRepositories.cpp` |
| Infrastructure | Database, Statement, PasswordHasher | `include/frs/infrastructure/`, `src/infrastructure/` |
| Presentation | LoginView, FlightSearchView, BookingView, ReservationView, PaymentView, CustomerManagementView, AdminView, PromotionView | `include/frs/ui/Views.h`, `src/ui/Views.cpp` |
| Application wiring | ApplicationServices, MainWindow, Session | `include/frs/ApplicationServices.h`, UI/controller headers, `src/main.cpp` |

Related classes are grouped by layer in headers and source files. The classes keep the names and responsibilities from the agreed design. Constructors, getters, records used for hydration, and framework/helper classes are implementation details rather than new booking entities.

## Design mechanisms used

- **Repository pattern:** controllers depend on abstract repository interfaces. Concrete SQLite repositories contain the SQL.
- **Dependency injection:** ApplicationServices constructs one database and passes repositories, the transaction manager and the session to controllers.
- **RAII:** Statement finalizes prepared statements; Database closes connections; Transaction rolls back unless committed.
- **Inheritance and polymorphism:** User is abstract, with Customer, FlightAgent and Admin implementations; repositories construct the correct concrete subtype.
- **Money value type:** Money stores integer cents and parses/prints decimal text without floating-point rounding.
- **Injectable clock and promotion selection:** controller tests can reproduce time/month boundaries and selection behavior without changing the database schema.

The Qt views call controller methods. They do not contain SQL or directly mutate database records. Controllers check the current session and customer ownership, including calls originating outside the UI. Database constraints are the final consistency guard.

## C++ adaptations of the conceptual class diagram

The supplied four-page diagram remains the agreed conceptual class model. C++ signatures use the following implementation adaptations:

| Diagram concept | Implementation form |
|---|---|
| Role returned as a string | `Role` enum, converted using `toString()` when stored or displayed |
| Money as Decimal | `Money` backed by `std::int64_t` cents |
| Search filter arguments | `FlightSearch` value object containing origin, destination, date and airline |
| Flight seat-availability operation | Receives the occupied-seat list from the repository; availability is never stored as a mutable flight counter |
| Payment simulation | An additional success/failure argument supports an explicit demonstration outcome in the UI |
| Payment retry/result operations | Receive method or timestamp values required to update the same persisted payment record |
| Monthly-promotion date/month arguments | The injected UTC clock supplies the date and month, preventing arbitrary UI-selected display months |
| Repository save operations | Return hydrated saved objects, including generated identifiers |
| Optional results and relationships | `std::optional` and smart pointers, as appropriate |
| UI display/read operations | Qt widget methods and event handlers implement the boundary responsibilities |

`FlightData`, `ReservationData`, `PaymentData`, `UserData`, `FlightSearch` and `ReservationHistory` carry values between layers; they are not additional database tables. Read-only joined flight fields supply airport labels, capacity and availability for the UI. The exact C++ interfaces are authoritative for compiling the implementation. Use this map when refreshing method-level UML before the final design-document submission.

## Requirement traceability

| Project requirement | Implementation | Verification status |
|---|---|---|
| 3.1 Search/view flights | FlightSearchController + FlightSearchView; filters, details, schedules and available seats | Core integration tests passed; GUI source reviewed |
| 3.2 Booking management | ReservationManagementController + BookingView/ReservationView; create, modify, cancel, confirmation export | Core tests passed; GUI execution pending |
| 3.3 Customer management | CustomerManagementController + CustomerManagementView | Role, profile and account tests passed; GUI execution pending |
| 3.4 Admin flight management | FlightManagementController + AdminView; routes and aircraft included | CRUD/authorization/history tests passed; GUI execution pending |
| 3.5 Simulated payments | PaymentController + PaymentView; success, failure and retry | Core end-to-end tests passed; GUI execution pending |
| 3.6 Local database | SQLite repositories and Database RAII wrapper | Compiled and tested against real SQLite 3.46.1 |
| 3.7 Monthly promotions | PromotionController + PromotionView | Customer/month/history tests passed; visible-dialog behavior needs GUI acceptance |

The monthly policy remains the previously documented interpretation: one offer at the customer's first login during a UTC calendar month, including a first login after day 1. No background scheduler is introduced.

## Scope boundaries

This implementation retains one customer, one flight and one numbered seat per reservation; one mutable payment record per reservation; and informational promotions. Payment processing is simulated. Group bookings, real card processing, refunds and discount redemption are outside this model.

The source implements the application workflows. The remaining release gate is compiling and running the desktop GUI on a configured Qt environment, including Windows packaging and the manual checks in `MANUAL_TESTS.md`. This source package alone is not the required final compiled-GUI submission.
