# Windows setup and running guide

## Start here

The project contains C++ application source, a Qt Widgets interface, a final SQLite schema, and demonstration data. The C++ core has been compiled and tested in Linux. **The GUI and Windows executable have not yet been compiled or tested in the supplied development environment.**

You have two routes:

| Route | Use it when |
|---|---|
| **A. Build with GitHub Actions** | You want GitHub to install the dependencies and compile a Windows package. This is the easier first attempt if the team repository allows Actions. |
| **B. Build on your Windows computer** | You want to develop/debug locally, or Actions is unavailable. You will install Visual Studio, Qt, CMake, and vcpkg. |

The supplied Actions workflow has not already been run. A successful build still needs an interactive walkthrough of the application on Windows.

## A. Build with GitHub Actions

### 1. Put the project in the team repository

Extract the source package. Copy its **contents** into the repository's root folder. At that level you should see `CMakeLists.txt`, `vcpkg.json`, `src`, `include`, and `.github`.

The workflow must be at this exact repository path:

```text
.github/workflows/build.yml
```

Do not leave the entire project nested inside an extra download folder unless you also deliberately change the workflow's working directories. Commit and push the files using your normal Git or GitHub Desktop process.

Include the source, SQL, resources, tests, documentation, diagrams, scripts, and repository configuration. Do not commit the generated `build`/`dist` folders or your working database.

### 2. Run the workflow

1. Open the repository on GitHub and select **Actions**.
2. Select **Build and test C++ application**.
3. A push normally starts the workflow automatically. To start it manually, select **Run workflow**, choose the branch, and run it.
4. Wait for the Windows job to finish successfully. The workflow also builds and tests on Linux.
5. If a step fails, open that step and read its first error. A failed build does not provide a verified application package.

For the manual **Run workflow** button, the workflow must be on the repository's default branch and you need the appropriate repository access. If Actions or third-party actions are disabled by an organization, ask the repository administrator to enable the permitted workflow or use the local-build route. Dependency downloads and runner availability can also affect whether the build finishes.

See GitHub's official instructions for [manually running workflows](https://docs.github.com/en/actions/how-tos/manage-workflow-runs/manually-run-a-workflow).

### 3. Download and run the Windows package

1. Open the successful workflow run's summary.
2. Find **Artifacts** and download **FlightReservationSystem-Windows**. You must be signed in and have access to the repository.
3. Extract the entire downloaded ZIP into a normal folder, such as `C:\FRS-Demo\Application`.
4. Install the **Microsoft Visual C++ x64 Redistributable** compatible with the Visual Studio 2022 build if it is not already available. Use Microsoft's [official download page](https://learn.microsoft.com/en-us/cpp/windows/latest-supported-vc-redist?view=msvc-170).
5. Open the extracted folder and run `FlightReservationSystem.exe`.

Keep the executable, accompanying DLLs, and Qt plugin folders together. Copying only the `.exe` to another folder does not produce a complete deployment. The package helper deliberately leaves installation of Microsoft's redistributable to the recipient computer.

The workflow also publishes a separate **windows-login-preview** artifact containing a startup screenshot when that check succeeds. A screenshot proves that the login window opened in that run; it does not exercise every workflow.

GitHub documents artifact downloads [here](https://docs.github.com/en/actions/how-tos/manage-workflow-runs/download-workflow-artifacts).

## B. Build on your Windows computer

### 1. Install matching development tools

Use a 64-bit Windows development setup with these components:

| Component | Select/install |
|---|---|
| Visual Studio 2022 | **Desktop development with C++**, MSVC v143, a Windows SDK, and CMake tools. Visual Studio Build Tools with the equivalent components is also suitable. |
| CMake | Version 3.21 or newer; it must be accessible in the terminal used below. |
| Qt | The Qt 6.8.3 **MSVC 2022 64-bit** desktop kit used by the workflow. Example kit folder: `C:\Qt\6.8.3\msvc2022_64`. |
| Git | Needed to obtain vcpkg and work with the team repository. |
| vcpkg | A bootstrapped checkout. The project manifest installs `sqlite3` and `openssl` using the `x64-windows` triplet. |

Use the MSVC Qt kit, MSVC compiler, and x64 vcpkg libraries together. A MinGW Qt kit does not match this MSVC build recipe. The CMake project can use Qt 5.15 or newer, but the provided Windows helper expects a Qt 6 kit.

Obtain Qt from its official installer/download service and Visual Studio from Microsoft. These installation steps require internet access; they are not bundled inside the source ZIP.

### 2. Prepare vcpkg

If you do not already have a bootstrapped vcpkg checkout, run the following in a developer PowerShell terminal. Change the folder if needed; do not clone over an existing checkout.

```powershell
git clone https://github.com/microsoft/vcpkg C:\dev\vcpkg
& "C:\dev\vcpkg\bootstrap-vcpkg.bat"
```

The `VcpkgRoot` used below is the checkout directory, `C:\dev\vcpkg`, not its `installed` subfolder. You do not need to install SQLite or OpenSSL separately with ad-hoc commands: CMake's vcpkg integration reads `vcpkg.json` during configuration. Downloading only `sqlite3.exe` does not provide the C++ development dependency needed by this build.

### 3. Open the project folder

Open **Developer PowerShell for VS 2022**, then change to the extracted project's root:

```powershell
Set-Location "C:\Projects\FlightReservationSystem"
cmake --version
```

Use your actual project path. `CMakeLists.txt` should be in the current folder.

### 4. Build and run the integration tests

Run the supplied helper with paths matching your installations:

```powershell
.\scripts\build_windows.ps1 -QtRoot "C:\Qt\6.8.3\msvc2022_64" -VcpkgRoot "C:\dev\vcpkg"
```

The helper configures an x64 Visual Studio 2022 build, compiles Release targets, and runs CTest. Its default build directory is `build`; the application executable is expected at:

```text
build\Release\FlightReservationSystem.exe
```

To use a different build directory, add `-BuildDir "build-windows"` and pass the same directory to the packaging helper. A fresh build directory is appropriate when changing compilers or Qt kits.

If your PowerShell policy prevents running the helper, use the equivalent commands below or follow your organization's script policy:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 "-DCMAKE_PREFIX_PATH=C:/Qt/6.8.3/msvc2022_64" "-DCMAKE_TOOLCHAIN_FILE=C:/dev/vcpkg/scripts/buildsystems/vcpkg.cmake" -DVCPKG_TARGET_TRIPLET=x64-windows
cmake --build build --config Release --parallel 2
ctest --test-dir build -C Release --output-on-failure
```

Stop at a failed configuration, build, or test command and resolve that error before continuing. The toolchain path must be set during the initial CMake configuration; see Microsoft's [vcpkg/CMake documentation](https://learn.microsoft.com/en-us/vcpkg/users/buildsystems/cmake-integration).

### 5. Create a complete application folder

After the Release build and tests succeed:

```powershell
.\scripts\package_windows.ps1 -QtRoot "C:\Qt\6.8.3\msvc2022_64"
```

The default output is:

```text
dist\FlightReservationSystem
```

The helper copies the GUI and maintenance executables and available dependency DLLs, then runs Qt's `windeployqt` to collect Qt libraries and plugins. It refuses to overwrite an existing output folder. For another package, choose a new name:

```powershell
.\scripts\package_windows.ps1 -QtRoot "C:\Qt\6.8.3\msvc2022_64" -BuildDir "build" -OutputDir "dist\FlightReservationSystem-v2"
```

Open the resulting folder and run its `FlightReservationSystem.exe`. Test that complete folder on Windows before sharing it. To give it to teammates, ZIP the **whole folder**, including its DLLs, plugins, and documentation. Recipients need the appropriate Microsoft Visual C++ x64 Redistributable; they do not need your compiler to run a correctly deployed build.

Qt's [Windows deployment guide](https://doc.qt.io/qt-6/windows-deployment.html) explains `windeployqt` and external dependency requirements.

## Sign in and try the application

| Account | Email | Password |
|---|---|---|
| Administrator | `admin@frs.example` | `AdminDemo!614` |
| Flight agent | `agent@frs.example` | `AgentDemo!614` |
| Customer 1 | `customer1@frs.example` | `CustomerDemo!614` |
| Customer 2 | `customer2@frs.example` | `CustomerDemo!614` |

For an initial customer walkthrough:

1. Sign in as Customer 1. An eligible monthly promotion is shown once for that customer/month.
2. Search with the departure-date filter disabled so the freshly seeded upcoming flights are visible.
3. Select a flight, choose an available numeric seat, and create a booking.
4. In **Bookings**, open payment simulation. Try a failed result, then retry successfully.
5. Open the booking confirmation; use its copy or save action.
6. Modify an eligible booking, then cancel it and observe that the record remains in history.
7. Close and reopen the application and confirm your records persist.
8. Log out and sign in as the agent and administrator to check their respective customer/catalogue screens.

Times are shown in UTC and prices in CAD. Payment simulation does not collect real card details or send real money.

## Find, inspect, or change the database

On a normal first run, the application creates `flights.db` in its per-user application-data folder, using its embedded schema and seed. Open **Help** to see the exact active database path. Two different computers do not automatically share their database contents.

To inspect tables visually, close the application and open that exact `.db` file in a SQLite database viewer if you use one. `schema.sql` is the table-definition script; it is not the live database file.

You can create a separate demonstration database without modifying your current one. Run these commands from the deployed application folder:

```powershell
.\frs_db_tool.exe init "C:\FRS-Demo\presentation.db"
.\frs_db_tool.exe verify "C:\FRS-Demo\presentation.db"
.\frs_db_tool.exe list-flights "C:\FRS-Demo\presentation.db"
.\FlightReservationSystem.exe --database "C:\FRS-Demo\presentation.db"
```

The destination for `init` must not already exist. For another fresh run, choose another filename. Existing database data is never refreshed automatically from `seed.sql`.

The GUI also supports:

```powershell
.\FlightReservationSystem.exe --init "C:\FRS-Demo\second_demo.db"
.\FlightReservationSystem.exe --database "C:\FRS-Demo\second_demo.db" --verify
```

If you edit `schema.sql` or `seed.sql`, rerun CMake configuration and rebuild to refresh the embedded scripts. Those changes affect newly initialized databases; they do not migrate an existing database.

## Common problems

| Symptom | What to check |
|---|---|
| No **Run workflow** button | Confirm the workflow is on the default branch, includes `workflow_dispatch`, and you have permission to run it. |
| GitHub run fails and no Windows artifact appears | Open the failed step. Check Actions permissions, dependency downloads, compiler errors, and test results. No Windows build has been pre-verified for this source delivery. |
| CMake cannot find Qt | `QtRoot` must identify the installed desktop kit, such as `C:\Qt\6.8.3\msvc2022_64`, not `C:\Qt` or the Qt Creator application folder. |
| CMake cannot find SQLite/OpenSSL | Use the bootstrapped vcpkg checkout and its CMake toolchain at first configuration. Check that dependency installation completed. |
| Compiler or library architecture mismatch | Keep Visual Studio/MSVC, Qt MSVC x64, and `x64-windows` dependencies aligned. Configure a fresh build directory after changing kits. |
| `Qt6Widgets.dll`, `sqlite3.dll`, or an OpenSSL DLL is missing | Run from the complete deployed folder. Recheck packaging and all copied dependencies. |
| A Qt platform-plugin error appears | Preserve the `platforms` plugin folder created by `windeployqt`; use a build and deployment tool from the same Qt kit. |
| A Visual C++ runtime DLL is missing | Install Microsoft's official x64 Redistributable compatible with the build. |
| The application rejects an old database | Use the finalized schema-v1 database created by this package. An earlier team schema with different tables/fields is not automatically migrated. |
| `init` says the database already exists | Choose a new filename. This is the deliberate overwrite protection. |
| Search has no results | Clear filters or check the selected UTC date. Seed departures are relative to database initialization; they can become past flights as time passes. |
| A promotion does not appear again | Each customer sees at most one promotion per year/month. Verify the customer account and active database; the record persists after restarting. |

## Before the team presents

Keep the successful build/test logs and verify the actual Windows application manually. Exercise all roles and the booking/payment lifecycle, then test the packaged folder on a teammate's computer. A passing login startup screenshot alone is not complete GUI acceptance evidence. See the source package's `docs/VALIDATION.md` for what was verified before this handoff.
