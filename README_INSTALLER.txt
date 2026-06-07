Advanced Data Security Software for Windows - Installer Package

Developer: Badar Uz Zaman
Supervisor: Dr. Zesshan Asaf

Final setup file:
DataSecurity_Setup.exe

What the installer does:
- Runs as a standalone wizard-style setup EXE.
- Shows Welcome, License Agreement, Destination Folder, Installing, and Finish pages.
- Installs DataSecurity.exe into the current Windows user's LocalAppData folder.
- Creates a Desktop shortcut.
- Creates a Start Menu shortcut.
- Adds an uninstall entry for this Windows user.
- Launches the application from the Finish page when the launch checkbox is selected.

Default install location:
%LOCALAPPDATA%\Advanced Data Security Software for Windows

Uninstall:
Use the Start Menu shortcut named "Uninstall Advanced Data Security Software" or Windows Settings > Apps.

Note:
PackageFiles is kept as a build/source folder. The final DataSecurity_Setup.exe already contains the required app files.
