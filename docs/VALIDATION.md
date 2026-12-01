# Implementation validation

Prepared: 1 December 2026.

## Verified in this environment

- C++17 domain, repositories, controllers and password handling compiled with `g++`, `-Wall -Wextra -Wpedantic`.
- **53 C++ integration tests passed, 0 failed**, using the actual SQLite 3.46.1 engine and OpenSSL Crypto 3.5.9.
- C++ database utility compiled and successfully initialized a fresh database, verified it, and listed its flights.
- The core tests cover role/ownership restrictions, search, seat collisions, creation, modification, cancellation, payment failure/retry/confirmation, profile/customer management, administrator catalog operations, monthly promotions, persistence, initialization safety and schema/invariant checks.
- A forced confirmation failure was tested to ensure the entire payment transaction rolls back.
- The schema and seed remain the finalized version 1 model. Tests use fresh isolated files, including paths containing spaces.

See `CORE_TEST_RESULTS.txt` for the test output and `IMPLEMENTATION_MAP.md` for the requirement-to-code mapping.

## Reviewed, but not compiled or executed here

- Qt Widgets presentation source and its controller calls.
- CMake and Windows dependency/build/package scripts.
- GitHub Actions configuration for Linux and Windows builds, core tests, and a GUI startup screenshot.

This environment has the Qt runtime but lacks Qt development headers/tools and CMake. Its configured dependency download mirror was blocked by network policy. No restriction was bypassed. Consequently, **the Windows GUI executable has not been built, and desktop GUI acceptance has not been performed here**. The core's successful compilation and tests do not establish that the GUI build is complete.

The supplied workflow has not been run on the team's GitHub repository. A green workflow run will establish the build/test/startup checks it actually executes; complete `MANUAL_TESTS.md` before marking the application ready for submission.

## Required final release gate

1. Build the Qt desktop application in the team's Windows environment or using the supplied GitHub Actions workflow.
2. Run core tests and the manual GUI checks.
3. Test the deployed application folder on a second PC.
4. Submit the compiled GUI application with its runtime dependencies and the separate source ZIP, as required by the project brief.

The Linux maintenance utility is not a substitute for the required compiled desktop GUI.
