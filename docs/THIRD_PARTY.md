# Third-party dependencies

The application uses the following external libraries. The source package does not include their full SDKs. Preserve the applicable notices and licenses when distributing a built application.

| Dependency | Use | Official information |
|---|---|---|
| Qt Widgets, Core and Gui | Desktop presentation layer | https://www.qt.io/licensing/ and https://doc.qt.io/qt-6/licensing.html |
| SQLite 3.37 or newer | Embedded local database | https://sqlite.org/copyright.html |
| OpenSSL Crypto | PBKDF2-HMAC-SHA256, secure salt generation, constant-time password comparison | https://www.openssl.org/source/license.html |
| Microsoft Visual C++ runtime | Windows MSVC-built application runtime | https://learn.microsoft.com/en-us/cpp/windows/latest-supported-vc-redist |

The provided build links these dependencies as libraries. `windeployqt` prepares Qt runtime files; the package scripts also copy application dependency DLLs from the Release output. The Visual C++ Redistributable is installed separately on recipient PCs.

GitHub Actions uses `actions/checkout`, `actions/upload-artifact`, and the `jurplel/install-qt-action` installer. The workflow is supplied for the team's repository and was not executed remotely when this source package was prepared.

`include/frs/infrastructure/SQLiteApi.h` normally includes the installed SQLite header. Its fallback declares the small public SQLite C API subset used by this project for environments with the runtime library but no development header. It still calls the real SQLite engine; it contains no replacement database implementation.
