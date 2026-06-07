# Advanced Data Security Software for Windows

Advanced Data Security Software for Windows is a C/C++ Windows desktop project developed by Badar Uz Zaman. The application provides folder security, USB security, password-based encryption/decryption, delete protection, activity logging, security alerts, and email reporting.

## Main Features

- Folder lock and unlock
- Folder hide and unhide
- USB lock and unlock
- Password-based file encryption and decryption
- Locked-folder access popup alert
- Delete protection using Windows access rules
- Activity logs and security alert logs
- Automatic USB plug/remove email alerts
- Email report generation
- Windows installer setup package

## Project Details

- Project: Advanced Data Security Software for Windows
- Developer: Badar Uz Zaman
- Supervisor: Dr. Zesshan Asaf
- Platform: Windows
- Languages: C/C++, PowerShell, Windows batch/shell scripting

## Build Requirements

- Windows OS
- MSYS2 MinGW-w64 C++ compiler
- PowerShell

## Build

Run the build script from the project folder:

```bash
./build_project.sh
```

The main executable will be generated as:

```text
DataSecurity.exe
```

## Run

Double-click:

```text
DataSecurity.exe
```

or use:

```text
Run_DataSecurity.bat
```

## Installer

The installer package is available in:

```text
Program Installer/DataSecurity_Setup.exe
```

After installation, the application can be launched from the desktop shortcut.

## Diagrams

The `diagram` folder contains:

- Context Diagram
- Level 0 DFD
- Level 1 DFD
- ER / Logical Data Diagram
- Architecture Diagram

## Security Note

Runtime logs, saved email settings, saved app passwords, locked folder paths, and local test data are excluded from GitHub using `.gitignore`.
