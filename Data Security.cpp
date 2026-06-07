#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shlobj.h>
#include <commdlg.h>
#include <dbt.h>
#include <shellapi.h>
#include <shlwapi.h>
#include <exdisp.h>
#include <bcrypt.h>
#include <wincrypt.h>

#include <algorithm>
#include <cctype>
#include <cstring>
#include <cstdlib>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <map>
#include <sstream>
#include <string>
#include <vector>

const char g_szClassName[] = "myWindowClass";
const char g_szChildClassName[] = "childWindowClass";
const char g_szLockInputClassName[] = "LockInputWindowClass";
const char g_szUnlockInputClassName[] = "UnlockInputWindowClass";
const char g_szHideInputClassName[] = "HideInputWindowClass";
const char g_szUnhideInputClassName[] = "UnhideInputWindowClass";
const char g_szUSB_childClassName[] = "UsbWindowClass";
const char g_szUSBLockInputClassName[] = "UsbLockInputWindowClass";
const char g_szUSBInputClassName[] = "UsbUnlockInputWindowClass";
const char g_szLogsClassName[] = "LogsWindowClass";
const char g_szAlertEmailClassName[] = "AlertEmailWindowClass";

#define IDI_APPICON 101
#define ID_BTN11 0
#define ID_BTN1 1
#define ID_BTN2 2
#define ID_TEXTBOX 100
#define ID_LOCK_MONITOR_TIMER 501

HWND hwndTextbox = NULL;
HWND hpassword = NULL;
HWND hcpassword = NULL;
HWND hAlertEmail = NULL;
HWND hSenderEmail = NULL;
HWND hSenderPassword = NULL;

namespace fs = std::filesystem;

struct ProcessStats {
    int encrypted = 0;
    int decrypted = 0;
    int skipped = 0;
    int failed = 0;
    std::vector<std::string> errors;
};

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
LRESULT CALLBACK ChildWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
LRESULT CALLBACK LockInputWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
LRESULT CALLBACK UnlockInputWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
LRESULT CALLBACK HideInputWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
LRESULT CALLBACK UnhideInputWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
LRESULT CALLBACK USB_childWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
LRESULT CALLBACK USBLockInputWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
LRESULT CALLBACK USBInputWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
LRESULT CALLBACK LogsWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
LRESULT CALLBACK AlertEmailWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);

HMENU CreateAppMenu();
void CreateChildWindow(HWND parentHwnd, int buttonId);
void CreateUSBWindow(HWND parentHwnd, int buttonId);
void CreateVisibilityWindow(HWND parentHwnd);
void CreateProtectionWindow(HWND parentHwnd);
void LockInput(HWND parent);
void UnlockInput(HWND parent);
void HideInput(HWND parent);
void UnhideInput(HWND parent);
void UsbLockInput(HWND parent);
void UsbInput(HWND parent);
void CreateLogsWindow(HWND parent);
void CreateAlertEmailWindow(HWND parent);
bool ValidateFolder(HWND owner, const std::string& path, bool allowAppFolder);
void StartLockMonitor();
int RunLockMonitor();
void CheckExplorerWindowsForLockedFolders(const std::vector<std::string>& lockedFolders, std::map<std::string, DWORD>& lastAlert, HWND owner = NULL);
bool RunHiddenCommand(const std::string& command, DWORD& exitCode);
void CreateCardButton(HWND parent, const char* text, int x, int y, int w, int h, int id);
void CreateNavButton(HWND parent, const char* text, int x, int y, int w, int h, int id);
void DrawDashboard(HWND hwnd);
bool DrawDashboardCard(const DRAWITEMSTRUCT* item);
bool DrawNavItem(const DRAWITEMSTRUCT* item);
std::string WideToUtf8(const wchar_t* text);

std::string AppDir() {
    char path[MAX_PATH * 4] = {};
    GetModuleFileNameA(NULL, path, sizeof(path));
    std::string full(path);
    size_t pos = full.find_last_of("\\/");
    return pos == std::string::npos ? "." : full.substr(0, pos);
}

std::string AppPath(const std::string& name) {
    return AppDir() + "\\" + name;
}

std::string DefaultAlertEmail() {
    return "ranabadarzaman065@gmail.com";
}

std::string NowText() {
    std::time_t now = std::time(NULL);
    std::tm localTime = {};
    localtime_s(&localTime, &now);
    char stamp[64] = {};
    std::strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M:%S", &localTime);
    return stamp;
}

std::string Trim(std::string text) {
    while (!text.empty() && (text.back() == ' ' || text.back() == '\t' || text.back() == '\r' || text.back() == '\n')) {
        text.pop_back();
    }
    size_t i = 0;
    while (i < text.size() && (text[i] == ' ' || text[i] == '\t' || text[i] == '\r' || text[i] == '\n')) {
        ++i;
    }
    return text.substr(i);
}

std::string ToLower(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) { return (char)std::tolower(c); });
    return text;
}

bool EndsWith(const std::string& text, const std::string& suffix) {
    if (text.size() < suffix.size()) return false;
    return ToLower(text.substr(text.size() - suffix.size())) == ToLower(suffix);
}

void LogEvent(const std::string& fileName, const std::string& message) {
    std::ofstream out(AppPath(fileName), std::ios::app);
    out << "[" << NowText() << "] " << message << "\n";
}

void LogAll(const std::string& message) {
    LogEvent("ActivityHistory.txt", message);
}

void SaveLastPath(const std::string& path) {
    std::ofstream out(AppPath("Pathe6"), std::ios::trunc);
    out << path;
}

bool DirectoryExists(const std::string& path) {
    DWORD attr = GetFileAttributesA(path.c_str());
    return attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY);
}

std::string GetWindowTextString(HWND control) {
    char buffer[4096] = {};
    GetWindowTextA(control, buffer, sizeof(buffer));
    return Trim(buffer);
}

std::string NormalizePathForCompare(std::string path) {
    std::replace(path.begin(), path.end(), '/', '\\');
    while (!path.empty() && path.back() == '\\') path.pop_back();
    return ToLower(path);
}

bool IsAppFolder(const std::string& path) {
    return NormalizePathForCompare(path) == NormalizePathForCompare(AppDir());
}

std::string LockedFoldersFile() {
    return AppPath("LockedFolders.txt");
}

bool IsSameOrChildPath(const std::string& parent, const std::string& child) {
    std::string p = NormalizePathForCompare(parent);
    std::string c = NormalizePathForCompare(child);
    if (p.empty() || c.empty()) return false;
    return c == p || c.rfind(p + "\\", 0) == 0;
}

std::vector<std::string> LoadLockedFolders() {
    std::vector<std::string> folders;
    std::ifstream in(LockedFoldersFile());
    std::string line;
    while (std::getline(in, line)) {
        line = Trim(line);
        if (!line.empty() && DirectoryExists(line)) {
            folders.push_back(line);
        }
    }
    return folders;
}

void SaveLockedFolders(const std::vector<std::string>& folders) {
    std::ofstream out(LockedFoldersFile(), std::ios::trunc);
    for (const std::string& folder : folders) {
        out << folder << "\n";
    }
}

void AddLockedFolder(const std::string& folder) {
    std::vector<std::string> folders = LoadLockedFolders();
    std::string target = NormalizePathForCompare(folder);
    for (const std::string& existing : folders) {
        if (NormalizePathForCompare(existing) == target) return;
    }
    folders.push_back(folder);
    SaveLockedFolders(folders);
}

void RemoveLockedFolder(const std::string& folder) {
    std::vector<std::string> folders = LoadLockedFolders();
    std::string target = NormalizePathForCompare(folder);
    folders.erase(std::remove_if(folders.begin(), folders.end(), [&](const std::string& existing) {
        return NormalizePathForCompare(existing) == target;
    }), folders.end());
    SaveLockedFolders(folders);
}

bool BrowseForFolder(HWND owner, std::string& outPath) {
    char displayName[MAX_PATH] = {};
    BROWSEINFOA bi = {};
    bi.hwndOwner = owner;
    bi.pszDisplayName = displayName;
    bi.lpszTitle = "Select folder or USB drive";
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;

    LPITEMIDLIST pidl = SHBrowseForFolderA(&bi);
    if (!pidl) return false;

    char path[MAX_PATH * 4] = {};
    bool ok = SHGetPathFromIDListA(pidl, path) != 0;
    CoTaskMemFree(pidl);
    if (ok) outPath = path;
    return ok;
}

std::vector<std::string> GetRemovableDrives() {
    std::vector<std::string> drives;
    char buffer[512] = {};
    DWORD len = GetLogicalDriveStringsA(sizeof(buffer) - 1, buffer);
    if (len == 0 || len > sizeof(buffer)) return drives;

    for (char* drive = buffer; *drive; drive += std::strlen(drive) + 1) {
        if (GetDriveTypeA(drive) == DRIVE_REMOVABLE) {
            drives.push_back(drive);
        }
    }
    return drives;
}

std::string DefaultUsbPath() {
    std::vector<std::string> drives = GetRemovableDrives();
    return drives.empty() ? "" : drives.front();
}

void SetPathEditToDefaultUsb(HWND edit) {
    std::string usb = DefaultUsbPath();
    if (!usb.empty()) {
        SetWindowTextA(edit, usb.c_str());
        SendMessageA(edit, EM_SETSEL, 0, 0);
        SaveLastPath(usb);
    }
}

std::string ReadFileText(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

std::string ReadAlertEmail() {
    std::string email = Trim(ReadFileText(AppPath("AlertEmail.txt")));
    return email.empty() ? DefaultAlertEmail() : email;
}

std::string ReadAlertSenderEmail() {
    std::string email = Trim(ReadFileText(AppPath("AlertSenderEmail.txt")));
    return email.empty() ? ReadAlertEmail() : email;
}

bool WriteFileText(const std::string& path, const std::string& text, bool binary = false) {
    std::ofstream out(path, (binary ? std::ios::binary : std::ios::out) | std::ios::trunc);
    if (!out) return false;
    out << text;
    return true;
}

bool ProtectLocalSecret(const std::string& plainText, std::string& protectedText) {
    DATA_BLOB dataIn = {};
    DATA_BLOB dataOut = {};
    dataIn.pbData = (BYTE*)plainText.data();
    dataIn.cbData = (DWORD)plainText.size();

    if (!CryptProtectData(&dataIn, L"Data Security SMTP Password", NULL, NULL, NULL, CRYPTPROTECT_UI_FORBIDDEN, &dataOut)) {
        return false;
    }

    protectedText.assign((char*)dataOut.pbData, dataOut.cbData);
    LocalFree(dataOut.pbData);
    return true;
}

bool UnprotectLocalSecret(const std::string& protectedText, std::string& plainText) {
    if (protectedText.empty()) return false;

    DATA_BLOB dataIn = {};
    DATA_BLOB dataOut = {};
    dataIn.pbData = (BYTE*)protectedText.data();
    dataIn.cbData = (DWORD)protectedText.size();

    if (!CryptUnprotectData(&dataIn, NULL, NULL, NULL, NULL, CRYPTPROTECT_UI_FORBIDDEN, &dataOut)) {
        return false;
    }

    plainText.assign((char*)dataOut.pbData, dataOut.cbData);
    LocalFree(dataOut.pbData);
    return true;
}

std::string ReadAlertSenderPassword() {
    std::string protectedText = ReadFileText(AppPath("AlertSenderPassword.dat"));
    if (protectedText.empty()) return "";

    std::string password;
    if (!UnprotectLocalSecret(protectedText, password)) {
        LogEvent("SecurityErrors.txt", "Saved Gmail app password could not be opened on this Windows account.");
        return "";
    }
    return password;
}

bool HasSavedSenderPassword() {
    return !ReadFileText(AppPath("AlertSenderPassword.dat")).empty();
}

bool LooksLikeEmail(const std::string& email) {
    size_t at = email.find('@');
    size_t dot = email.find('.', at == std::string::npos ? 0 : at);
    return at != std::string::npos && at > 0 && dot != std::string::npos && dot > at + 1 && dot + 1 < email.size();
}

bool SaveAlertEmail(HWND owner, const std::string& email) {
    if (!LooksLikeEmail(email)) {
        MessageBoxA(owner, "Please enter a valid email address.", "Alert Email Setup", MB_ICONWARNING | MB_OK);
        return false;
    }
    std::ofstream out(AppPath("AlertEmail.txt"), std::ios::trunc);
    out << email;
    LogEvent("ActivityHistory.txt", "Alert email updated: " + email);
    MessageBoxA(owner, "Alert email has been saved.", "Alert Email Setup", MB_ICONINFORMATION | MB_OK);
    return true;
}

bool SaveAlertEmailSettings(HWND owner, const std::string& recipient, const std::string& sender, const std::string& appPassword, bool showMessage) {
    if (!LooksLikeEmail(recipient)) {
        MessageBoxA(owner, "Please enter a valid recipient email address.", "Alert Email Setup", MB_ICONWARNING | MB_OK);
        return false;
    }
    if (!LooksLikeEmail(sender)) {
        MessageBoxA(owner, "Please enter a valid sender Gmail address.", "Alert Email Setup", MB_ICONWARNING | MB_OK);
        return false;
    }
    if (appPassword.empty() && !HasSavedSenderPassword()) {
        MessageBoxA(owner, "Please enter the Gmail App Password once so automatic alerts can be sent.", "Alert Email Setup", MB_ICONWARNING | MB_OK);
        return false;
    }

    if (!WriteFileText(AppPath("AlertEmail.txt"), recipient) || !WriteFileText(AppPath("AlertSenderEmail.txt"), sender)) {
        MessageBoxA(owner, "Email settings could not be saved.", "Alert Email Setup", MB_ICONERROR | MB_OK);
        return false;
    }

    if (!appPassword.empty()) {
        std::string protectedPassword;
        if (!ProtectLocalSecret(appPassword, protectedPassword) ||
            !WriteFileText(AppPath("AlertSenderPassword.dat"), protectedPassword, true)) {
            MessageBoxA(owner, "Gmail App Password could not be saved securely.", "Alert Email Setup", MB_ICONERROR | MB_OK);
            return false;
        }
    }

    LogEvent("ActivityHistory.txt", "Automatic email settings updated. Recipient: " + recipient + " | Sender: " + sender);
    if (showMessage) {
        MessageBoxA(owner, "Automatic alert email settings have been saved.", "Alert Email Setup", MB_ICONINFORMATION | MB_OK);
    }
    return true;
}

void OpenTextFile(HWND owner, const std::string& fileName) {
    std::string path = AppPath(fileName);
    std::ofstream ensure(path, std::ios::app);
    ensure.close();
    ShellExecuteA(owner, "open", "notepad.exe", path.c_str(), NULL, SW_SHOWNORMAL);
}

std::string UrlEncode(const std::string& input) {
    std::ostringstream encoded;
    encoded << std::uppercase << std::hex;
    for (unsigned char c : input) {
        if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) {
            encoded << c;
        } else if (c == ' ') {
            encoded << "%20";
        } else if (c == '\n') {
            encoded << "%0D%0A";
        } else {
            encoded << '%' << std::setw(2) << std::setfill('0') << (int)c;
        }
    }
    return encoded.str();
}

std::string CommandLineQuote(const std::string& value) {
    std::string quoted = "\"";
    int slashCount = 0;
    for (char c : value) {
        if (c == '\\') {
            ++slashCount;
        } else if (c == '"') {
            quoted.append(slashCount * 2 + 1, '\\');
            quoted.push_back('"');
            slashCount = 0;
        } else {
            quoted.append(slashCount, '\\');
            slashCount = 0;
            quoted.push_back(c);
        }
    }
    quoted.append(slashCount * 2, '\\');
    quoted.push_back('"');
    return quoted;
}

bool EnsureAlertEmailScript() {
    const std::string script =
        "param(\r\n"
        "    [string]$To,\r\n"
        "    [string]$From,\r\n"
        "    [string]$AppPassword,\r\n"
        "    [string]$SubjectFile,\r\n"
        "    [string]$BodyFile\r\n"
        ")\r\n"
        "$ErrorActionPreference = 'Stop'\r\n"
        "try {\r\n"
        "    [Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12\r\n"
        "    $subject = Get-Content -LiteralPath $SubjectFile -Raw\r\n"
        "    $body = Get-Content -LiteralPath $BodyFile -Raw\r\n"
        "    $securePassword = ConvertTo-SecureString $AppPassword -AsPlainText -Force\r\n"
        "    $credential = New-Object System.Management.Automation.PSCredential($From, $securePassword)\r\n"
        "    Send-MailMessage -To $To -From $From -Subject $subject -Body $body -SmtpServer 'smtp.gmail.com' -Port 587 -UseSsl -Credential $credential\r\n"
        "    exit 0\r\n"
        "} catch {\r\n"
        "    $_.Exception.Message | Out-File -FilePath (Join-Path $PSScriptRoot 'AlertEmailLastError.txt') -Encoding UTF8\r\n"
        "    exit 1\r\n"
        "}\r\n";

    return WriteFileText(AppPath("SendAlertEmail.ps1"), script);
}

bool SendConfiguredAlertEmail(HWND owner, const std::string& subject, const std::string& body) {
    std::string email = ReadAlertEmail();
    std::string sender = ReadAlertSenderEmail();
    std::string appPassword = ReadAlertSenderPassword();
    std::string fullBody = body + "\n\nTime: " + NowText() + "\nSystem: Advanced Data Security Software for Windows";
    LogEvent("SecurityAlerts.txt", subject + " | " + body);

    if (!LooksLikeEmail(email) || !LooksLikeEmail(sender) || appPassword.empty()) {
        LogEvent("AlertEmailLog.txt", subject + " | not sent | automatic email settings incomplete");
        LogEvent("SecurityErrors.txt", "Automatic email settings are incomplete. Open Alert Email Setup.");
        if (owner) {
            MessageBoxA(owner, "Automatic email settings are incomplete. Please save recipient email, sender Gmail, and Gmail App Password.", "Alert Email Setup", MB_ICONWARNING | MB_OK);
        }
        return false;
    }

    if (!EnsureAlertEmailScript()) {
        LogEvent("AlertEmailLog.txt", subject + " | not sent | email script could not be created");
        if (owner) {
            MessageBoxA(owner, "Email sender script could not be created.", "Alert Email Setup", MB_ICONERROR | MB_OK);
        }
        return false;
    }

    std::string ticket = std::to_string(GetCurrentProcessId()) + "_" + std::to_string(GetTickCount());
    std::string subjectFile = AppPath("AlertSubject_" + ticket + ".txt");
    std::string bodyFile = AppPath("AlertBody_" + ticket + ".txt");
    WriteFileText(subjectFile, subject);
    WriteFileText(bodyFile, fullBody);

    std::string command =
        "powershell.exe -NoProfile -ExecutionPolicy Bypass -File " + CommandLineQuote(AppPath("SendAlertEmail.ps1")) +
        " -To " + CommandLineQuote(email) +
        " -From " + CommandLineQuote(sender) +
        " -AppPassword " + CommandLineQuote(appPassword) +
        " -SubjectFile " + CommandLineQuote(subjectFile) +
        " -BodyFile " + CommandLineQuote(bodyFile);

    DWORD exitCode = 1;
    bool sent = RunHiddenCommand(command, exitCode);
    DeleteFileA(subjectFile.c_str());
    DeleteFileA(bodyFile.c_str());

    if (sent) {
        LogEvent("AlertEmailLog.txt", subject + " | sent to " + email + " from " + sender);
        if (owner) {
            MessageBoxA(owner, "Automatic email alert has been sent.", "Alert Email Setup", MB_ICONINFORMATION | MB_OK);
        }
        return true;
    }

    LogEvent("AlertEmailLog.txt", subject + " | failed | exit code: " + std::to_string(exitCode));
    LogEvent("SecurityErrors.txt", "Automatic email failed. Check Gmail App Password, internet, and SMTP access.");
    if (owner) {
        MessageBoxA(owner, "Automatic email could not be sent. Check Gmail App Password, internet connection, and Gmail SMTP access.", "Alert Email Setup", MB_ICONWARNING | MB_OK);
    }
    return false;
}

void CreateEmailReport(HWND owner) {
    std::ostringstream report;
    report << "Advanced Data Security Software for Windows Report\n";
    report << "Generated: " << NowText() << "\n\n";
    report << "Activity History:\n" << ReadFileText(AppPath("ActivityHistory.txt")) << "\n";
    report << "Lock/Unlock History:\n" << ReadFileText(AppPath("LockUnlockHistory.txt")) << "\n";
    report << "USB Plugin History:\n" << ReadFileText(AppPath("PluginHistory.txt")) << "\n";
    report << "Security Alerts:\n" << ReadFileText(AppPath("SecurityAlerts.txt")) << "\n";

    std::string reportPath = AppPath("SecurityEmailReport.txt");
    std::ofstream out(reportPath, std::ios::trunc);
    out << report.str();
    out.close();

    ShellExecuteA(owner, "open", "notepad.exe", reportPath.c_str(), NULL, SW_SHOWNORMAL);

    SendConfiguredAlertEmail(owner, "Data Security Report", report.str().substr(0, 5000));
}

void ClearLogs(HWND owner) {
    const char* files[] = {
        "ActivityHistory.txt",
        "LockUnlockHistory.txt",
        "PluginHistory.txt",
        "ProgramUsesHistory.txt",
        "SecurityAlerts.txt",
        "AlertEmailLog.txt",
        "SecurityEmailReport.txt",
        "SecurityErrors.txt"
    };
    for (const char* file : files) {
        std::ofstream clear(AppPath(file), std::ios::trunc);
    }
    MessageBoxA(owner, "History and logs have been cleared.", "Clear", MB_ICONINFORMATION | MB_OK);
}

void OpenProjectFolder(HWND owner) {
    ShellExecuteA(owner, "open", AppDir().c_str(), NULL, NULL, SW_SHOWNORMAL);
}

void ChangeFolderIcon(HWND owner) {
    std::string path;
    if (!BrowseForFolder(owner, path)) return;
    if (!ValidateFolder(owner, path, true)) return;

    std::string desktopIni = path + "\\desktop.ini";
    std::ofstream out(desktopIni, std::ios::trunc);
    if (!out) {
        MessageBoxA(owner, "desktop.ini could not be created. Please check folder permissions.", "Folder Icon", MB_ICONWARNING | MB_OK);
        return;
    }
    out << "[.ShellClassInfo]\n";
    out << "IconResource=%SystemRoot%\\System32\\SHELL32.dll,48\n";
    out << "ConfirmFileOp=0\n";
    out.close();

    SetFileAttributesA(desktopIni.c_str(), FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM);
    DWORD attr = GetFileAttributesA(path.c_str());
    if (attr != INVALID_FILE_ATTRIBUTES) {
        SetFileAttributesA(path.c_str(), attr | FILE_ATTRIBUTE_SYSTEM | FILE_ATTRIBUTE_READONLY);
    }

    SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, NULL, NULL);
    LogEvent("ActivityHistory.txt", "Folder icon changed: " + path);
    MessageBoxA(owner, "The folder icon has been changed. Refresh the folder if the icon does not update immediately.", "Folder Icon", MB_ICONINFORMATION | MB_OK);
}

void RestoreFolderIcon(HWND owner) {
    std::string path;
    if (!BrowseForFolder(owner, path)) return;
    if (!ValidateFolder(owner, path, true)) return;

    std::string desktopIni = path + "\\desktop.ini";
    SetFileAttributesA(desktopIni.c_str(), FILE_ATTRIBUTE_NORMAL);
    DeleteFileA(desktopIni.c_str());

    DWORD attr = GetFileAttributesA(path.c_str());
    if (attr != INVALID_FILE_ATTRIBUTES) {
        attr &= ~FILE_ATTRIBUTE_SYSTEM;
        attr &= ~FILE_ATTRIBUTE_READONLY;
        SetFileAttributesA(path.c_str(), attr);
    }

    SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, NULL, NULL);
    LogEvent("ActivityHistory.txt", "Folder icon restored: " + path);
    MessageBoxA(owner, "The folder icon has been restored.", "Folder Icon", MB_ICONINFORMATION | MB_OK);
}

bool ReadBinaryFile(const std::string& path, std::vector<unsigned char>& data, std::string& error) {
    std::ifstream in(path, std::ios::binary | std::ios::ate);
    if (!in) {
        error = "Unable to open file for reading: " + path;
        return false;
    }
    std::streamsize size = in.tellg();
    if (size < 0 || size > 1024LL * 1024LL * 1024LL) {
        error = "File is too large for this project build: " + path;
        return false;
    }
    in.seekg(0, std::ios::beg);
    data.resize((size_t)size);
    if (size > 0 && !in.read((char*)data.data(), size)) {
        error = "Unable to read complete file: " + path;
        return false;
    }
    return true;
}

bool WriteBinaryFile(const std::string& path, const std::vector<unsigned char>& data, std::string& error) {
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out) {
        error = "Unable to open file for writing: " + path;
        return false;
    }
    if (!data.empty()) {
        out.write((const char*)data.data(), (std::streamsize)data.size());
    }
    if (!out) {
        error = "Unable to write complete file: " + path;
        return false;
    }
    return true;
}

bool NtOk(NTSTATUS status) {
    return status >= 0;
}

bool GenerateRandom(unsigned char* data, ULONG size, std::string& error) {
    NTSTATUS status = BCryptGenRandom(NULL, data, size, BCRYPT_USE_SYSTEM_PREFERRED_RNG);
    if (!NtOk(status)) {
        error = "Windows random generator failed.";
        return false;
    }
    return true;
}

bool DeriveMaterial(const std::string& password, const unsigned char salt[16], unsigned char material[48], std::string& error) {
    BCRYPT_ALG_HANDLE hPrf = NULL;
    NTSTATUS status = BCryptOpenAlgorithmProvider(&hPrf, BCRYPT_SHA256_ALGORITHM, NULL, BCRYPT_ALG_HANDLE_HMAC_FLAG);
    if (!NtOk(status)) {
        error = "Unable to open SHA-256 provider.";
        return false;
    }

    status = BCryptDeriveKeyPBKDF2(
        hPrf,
        (PUCHAR)password.data(),
        (ULONG)password.size(),
        (PUCHAR)salt,
        16,
        150000,
        material,
        48,
        0);

    BCryptCloseAlgorithmProvider(hPrf, 0);
    if (!NtOk(status)) {
        error = "Unable to derive encryption key.";
        return false;
    }
    return true;
}

std::string ToHex(const unsigned char* data, size_t len) {
    std::ostringstream ss;
    ss << std::hex << std::setfill('0');
    for (size_t i = 0; i < len; ++i) {
        ss << std::setw(2) << (int)data[i];
    }
    return ss.str();
}

bool FromHex(const std::string& hex, unsigned char* data, size_t len) {
    if (hex.size() != len * 2) return false;
    for (size_t i = 0; i < len; ++i) {
        char part[3] = { hex[i * 2], hex[i * 2 + 1], 0 };
        char* end = NULL;
        long value = std::strtol(part, &end, 16);
        if (!end || *end != 0 || value < 0 || value > 255) return false;
        data[i] = (unsigned char)value;
    }
    return true;
}

std::string HideMarkerPath(const std::string& folder) {
    return folder + "\\.datasecurity_hide_status";
}

bool WriteHideMarker(const std::string& folder, const std::string& password, std::string& error) {
    unsigned char salt[16] = {};
    unsigned char material[48] = {};
    if (!GenerateRandom(salt, 16, error)) return false;
    if (!DeriveMaterial(password, salt, material, error)) return false;

    std::string marker = HideMarkerPath(folder);
    std::ofstream out(marker, std::ios::trunc);
    if (!out) {
        error = "Unable to write hide marker.";
        return false;
    }
    out << "DSHIDE01\n";
    out << ToHex(salt, 16) << "\n";
    out << ToHex(material + 32, 16) << "\n";
    out << NowText() << "\n";
    out.close();
    SetFileAttributesA(marker.c_str(), FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM);
    return true;
}

bool VerifyHideMarker(const std::string& folder, const std::string& password, std::string& error) {
    std::string marker = HideMarkerPath(folder);
    std::ifstream in(marker);
    if (!in) {
        error = "Hide marker was not found. Hide this folder using the Hide Folder button first.";
        return false;
    }

    std::string magic;
    std::string saltHex;
    std::string verifierHex;
    std::getline(in, magic);
    std::getline(in, saltHex);
    std::getline(in, verifierHex);
    if (magic != "DSHIDE01") {
        error = "Hide marker format is invalid.";
        return false;
    }

    unsigned char salt[16] = {};
    unsigned char verifier[16] = {};
    unsigned char material[48] = {};
    if (!FromHex(Trim(saltHex), salt, 16) || !FromHex(Trim(verifierHex), verifier, 16)) {
        error = "Hide marker is corrupted.";
        return false;
    }
    if (!DeriveMaterial(password, salt, material, error)) return false;
    if (std::memcmp(verifier, material + 32, 16) != 0) {
        error = "Hide/Unhide password is wrong.";
        return false;
    }
    return true;
}

bool AesCrypt(bool encrypt, const std::vector<unsigned char>& input, std::vector<unsigned char>& output,
              const unsigned char key[32], const unsigned char iv[16], std::string& error) {
    BCRYPT_ALG_HANDLE hAlg = NULL;
    BCRYPT_KEY_HANDLE hKey = NULL;
    std::vector<unsigned char> keyObject;
    DWORD objectLength = 0;
    DWORD resultLength = 0;

    NTSTATUS status = BCryptOpenAlgorithmProvider(&hAlg, BCRYPT_AES_ALGORITHM, NULL, 0);
    if (!NtOk(status)) {
        error = "Unable to open AES provider.";
        return false;
    }

    status = BCryptSetProperty(hAlg, BCRYPT_CHAINING_MODE, (PUCHAR)BCRYPT_CHAIN_MODE_CBC, sizeof(BCRYPT_CHAIN_MODE_CBC), 0);
    if (!NtOk(status)) {
        BCryptCloseAlgorithmProvider(hAlg, 0);
        error = "Unable to set AES-CBC mode.";
        return false;
    }

    status = BCryptGetProperty(hAlg, BCRYPT_OBJECT_LENGTH, (PUCHAR)&objectLength, sizeof(objectLength), &resultLength, 0);
    if (!NtOk(status)) {
        BCryptCloseAlgorithmProvider(hAlg, 0);
        error = "Unable to get AES key object size.";
        return false;
    }

    keyObject.resize(objectLength);
    status = BCryptGenerateSymmetricKey(hAlg, &hKey, keyObject.data(), objectLength, (PUCHAR)key, 32, 0);
    if (!NtOk(status)) {
        BCryptCloseAlgorithmProvider(hAlg, 0);
        error = "Unable to create AES key.";
        return false;
    }

    ULONG outputLength = 0;
    unsigned char ivCopy[16] = {};
    std::memcpy(ivCopy, iv, 16);
    PUCHAR inputPtr = input.empty() ? NULL : (PUCHAR)input.data();
    ULONG inputLen = (ULONG)input.size();

    if (encrypt) {
        status = BCryptEncrypt(hKey, inputPtr, inputLen, NULL, ivCopy, 16, NULL, 0, &outputLength, BCRYPT_BLOCK_PADDING);
    } else {
        status = BCryptDecrypt(hKey, inputPtr, inputLen, NULL, ivCopy, 16, NULL, 0, &outputLength, BCRYPT_BLOCK_PADDING);
    }

    if (!NtOk(status)) {
        BCryptDestroyKey(hKey);
        BCryptCloseAlgorithmProvider(hAlg, 0);
        error = encrypt ? "AES encryption size check failed." : "AES decryption size check failed.";
        return false;
    }

    output.resize(outputLength);
    std::memcpy(ivCopy, iv, 16);
    if (encrypt) {
        status = BCryptEncrypt(hKey, inputPtr, inputLen, NULL, ivCopy, 16, output.data(), outputLength, &outputLength, BCRYPT_BLOCK_PADDING);
    } else {
        status = BCryptDecrypt(hKey, inputPtr, inputLen, NULL, ivCopy, 16, output.data(), outputLength, &outputLength, BCRYPT_BLOCK_PADDING);
    }

    BCryptDestroyKey(hKey);
    BCryptCloseAlgorithmProvider(hAlg, 0);

    if (!NtOk(status)) {
        error = encrypt ? "AES encryption failed." : "Wrong password or corrupted encrypted file.";
        return false;
    }
    output.resize(outputLength);
    return true;
}

bool EncryptOneFile(const std::string& path, const std::string& password, std::string& error) {
    if (EndsWith(path, ".dsenc")) {
        error = "Already encrypted: " + path;
        return false;
    }

    std::vector<unsigned char> plain;
    if (!ReadBinaryFile(path, plain, error)) return false;

    unsigned char salt[16] = {};
    unsigned char iv[16] = {};
    unsigned char material[48] = {};
    if (!GenerateRandom(salt, 16, error)) return false;
    if (!GenerateRandom(iv, 16, error)) return false;
    if (!DeriveMaterial(password, salt, material, error)) return false;

    std::vector<unsigned char> cipher;
    if (!AesCrypt(true, plain, cipher, material, iv, error)) return false;

    std::vector<unsigned char> out;
    const unsigned char magic[8] = {'D', 'S', 'E', 'N', 'C', '0', '1', 0};
    out.insert(out.end(), magic, magic + 8);
    out.insert(out.end(), salt, salt + 16);
    out.insert(out.end(), iv, iv + 16);
    out.insert(out.end(), material + 32, material + 48);
    out.insert(out.end(), cipher.begin(), cipher.end());

    std::string encryptedPath = path + ".dsenc";
    if (GetFileAttributesA(encryptedPath.c_str()) != INVALID_FILE_ATTRIBUTES) {
        error = "Encrypted output already exists: " + encryptedPath;
        return false;
    }

    std::string tempPath = path + ".dstmp";
    if (!WriteBinaryFile(tempPath, out, error)) return false;

    SetFileAttributesA(path.c_str(), FILE_ATTRIBUTE_NORMAL);
    if (!DeleteFileA(path.c_str())) {
        DeleteFileA(tempPath.c_str());
        error = "Unable to replace original file: " + path;
        return false;
    }
    if (!MoveFileA(tempPath.c_str(), encryptedPath.c_str())) {
        error = "Unable to create encrypted file: " + encryptedPath;
        return false;
    }
    return true;
}

bool DecryptOneFile(const std::string& path, const std::string& password, std::string& error) {
    if (!EndsWith(path, ".dsenc")) {
        error = "Not encrypted by this app: " + path;
        return false;
    }

    std::vector<unsigned char> blob;
    if (!ReadBinaryFile(path, blob, error)) return false;
    if (blob.size() < 56) {
        error = "Encrypted file is incomplete: " + path;
        return false;
    }

    const unsigned char magic[8] = {'D', 'S', 'E', 'N', 'C', '0', '1', 0};
    if (!std::equal(magic, magic + 8, blob.begin())) {
        error = "Unknown encrypted file format: " + path;
        return false;
    }

    unsigned char salt[16] = {};
    unsigned char iv[16] = {};
    unsigned char verifier[16] = {};
    std::memcpy(salt, blob.data() + 8, 16);
    std::memcpy(iv, blob.data() + 24, 16);
    std::memcpy(verifier, blob.data() + 40, 16);

    unsigned char material[48] = {};
    if (!DeriveMaterial(password, salt, material, error)) return false;
    if (std::memcmp(verifier, material + 32, 16) != 0) {
        error = "Wrong password for: " + path;
        return false;
    }

    std::vector<unsigned char> cipher(blob.begin() + 56, blob.end());
    std::vector<unsigned char> plain;
    if (!AesCrypt(false, cipher, plain, material, iv, error)) return false;

    std::string originalPath = path.substr(0, path.size() - 6);
    if (GetFileAttributesA(originalPath.c_str()) != INVALID_FILE_ATTRIBUTES) {
        error = "Original output already exists: " + originalPath;
        return false;
    }

    std::string tempPath = originalPath + ".dstmp";
    if (!WriteBinaryFile(tempPath, plain, error)) return false;

    SetFileAttributesA(path.c_str(), FILE_ATTRIBUTE_NORMAL);
    if (!DeleteFileA(path.c_str())) {
        DeleteFileA(tempPath.c_str());
        error = "Unable to remove encrypted file: " + path;
        return false;
    }
    if (!MoveFileA(tempPath.c_str(), originalPath.c_str())) {
        error = "Unable to restore original file: " + originalPath;
        return false;
    }
    return true;
}

bool ShouldSkipFile(const fs::path& path) {
    std::string name = ToLower(path.filename().string());
    if (name == ".datasecurity_status") return true;
    if (EndsWith(name, ".dstmp")) return true;
    return false;
}

ProcessStats ProcessDirectory(const std::string& folder, const std::string& password, bool encrypt) {
    ProcessStats stats;
    std::error_code ec;

    for (fs::recursive_directory_iterator it(folder, fs::directory_options::skip_permission_denied, ec), end; it != end; it.increment(ec)) {
        if (ec) {
            stats.failed++;
            stats.errors.push_back("Directory access issue: " + ec.message());
            ec.clear();
            continue;
        }
        if (!it->is_regular_file(ec)) continue;
        fs::path filePath = it->path();
        if (ShouldSkipFile(filePath)) {
            stats.skipped++;
            continue;
        }

        std::string file = filePath.string();
        std::string error;
        if (encrypt) {
            if (EndsWith(file, ".dsenc")) {
                stats.skipped++;
                continue;
            }
            if (EncryptOneFile(file, password, error)) {
                stats.encrypted++;
            } else {
                stats.failed++;
                stats.errors.push_back(error);
            }
        } else {
            if (!EndsWith(file, ".dsenc")) {
                stats.skipped++;
                continue;
            }
            if (DecryptOneFile(file, password, error)) {
                stats.decrypted++;
            } else {
                stats.failed++;
                stats.errors.push_back(error);
            }
        }
    }
    return stats;
}

void WriteErrors(const ProcessStats& stats) {
    if (stats.errors.empty()) return;
    std::ofstream out(AppPath("SecurityErrors.txt"), std::ios::app);
    out << "[" << NowText() << "] Errors:\n";
    int count = 0;
    for (const std::string& err : stats.errors) {
        out << " - " << err << "\n";
        if (++count >= 30) break;
    }
}

void MarkLockedFolder(const std::string& folder, const std::string& mode, bool hideFolder) {
    std::ofstream marker(folder + "\\.datasecurity_status", std::ios::trunc);
    marker << "mode=" << mode << "\nlocked_at=" << NowText() << "\n";
    marker.close();
    SetFileAttributesA((folder + "\\.datasecurity_status").c_str(), FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM);

    if (hideFolder) {
        DWORD attr = GetFileAttributesA(folder.c_str());
        if (attr != INVALID_FILE_ATTRIBUTES) {
            SetFileAttributesA(folder.c_str(), attr | FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM);
        }
    }
}

void UnmarkLockedFolder(const std::string& folder, bool clearHidden) {
    std::string marker = folder + "\\.datasecurity_status";
    SetFileAttributesA(marker.c_str(), FILE_ATTRIBUTE_NORMAL);
    DeleteFileA(marker.c_str());

    if (clearHidden) {
        DWORD attr = GetFileAttributesA(folder.c_str());
        if (attr != INVALID_FILE_ATTRIBUTES) {
            attr &= ~FILE_ATTRIBUTE_HIDDEN;
            attr &= ~FILE_ATTRIBUTE_SYSTEM;
            SetFileAttributesA(folder.c_str(), attr);
        }
    }
}

std::string SummaryText(const ProcessStats& stats, bool encrypt) {
    std::ostringstream ss;
    if (encrypt) {
        ss << "Lock complete.\nEncrypted files: " << stats.encrypted;
    } else {
        ss << "Unlock complete.\nDecrypted files: " << stats.decrypted;
    }
    ss << "\nSkipped files: " << stats.skipped;
    ss << "\nFailed files: " << stats.failed;
    if (stats.failed > 0) {
        ss << "\n\nDetails have been saved in SecurityErrors.txt.";
    }
    return ss.str();
}

bool ValidatePassword(HWND owner, const std::string& password, const std::string& confirm, bool needConfirm) {
    if (password.empty()) {
        MessageBoxA(owner, "Password cannot be empty.", "Password", MB_ICONWARNING | MB_OK);
        return false;
    }
    if (password.size() < 4) {
        MessageBoxA(owner, "Password must be at least 4 characters long.", "Password", MB_ICONWARNING | MB_OK);
        return false;
    }
    if (needConfirm && password != confirm) {
        MessageBoxA(owner, "Password and confirm password do not match.", "Password", MB_ICONWARNING | MB_OK);
        return false;
    }
    return true;
}

bool ValidateFolder(HWND owner, const std::string& path, bool allowAppFolder) {
    if (path.empty() || !DirectoryExists(path)) {
        MessageBoxA(owner, "Please select a valid folder or USB path.", "Path", MB_ICONWARNING | MB_OK);
        return false;
    }
    if (!allowAppFolder && IsAppFolder(path)) {
        MessageBoxA(owner, "Do not lock the application folder itself. Please select another folder or USB drive.", "Path", MB_ICONWARNING | MB_OK);
        return false;
    }
    return true;
}

void LockSelectedFolder(HWND owner, bool usbMode) {
    std::string path = GetWindowTextString(hwndTextbox);
    std::string password = GetWindowTextString(hpassword);
    std::string confirm = GetWindowTextString(hcpassword);
    if (!ValidateFolder(owner, path, false)) return;
    if (!ValidatePassword(owner, password, confirm, true)) return;

    SaveLastPath(path);
    LogAll(std::string("Lock started: ") + path);
    ProcessStats stats = ProcessDirectory(path, password, true);
    WriteErrors(stats);
    MarkLockedFolder(path, usbMode ? "usb" : "folder", false);
    AddLockedFolder(path);
    StartLockMonitor();

    std::string mode = usbMode ? "USB locked: " : "Folder locked: ";
    LogEvent("LockUnlockHistory.txt", mode + path + " | encrypted=" + std::to_string(stats.encrypted) + " failed=" + std::to_string(stats.failed));
    MessageBoxA(owner, SummaryText(stats, true).c_str(), usbMode ? "USB Lock" : "Folder Lock", MB_ICONINFORMATION | MB_OK);
}

void UnlockSelectedFolder(HWND owner, bool usbMode) {
    std::string path = GetWindowTextString(hwndTextbox);
    std::string password = GetWindowTextString(hcpassword);
    if (!ValidateFolder(owner, path, true)) return;
    if (!ValidatePassword(owner, password, "", false)) return;

    SaveLastPath(path);
    LogAll(std::string("Unlock started: ") + path);
    ProcessStats stats = ProcessDirectory(path, password, false);
    WriteErrors(stats);
    if (stats.failed == 0) {
        UnmarkLockedFolder(path, false);
        RemoveLockedFolder(path);
    }

    std::string mode = usbMode ? "USB unlocked: " : "Folder unlocked: ";
    LogEvent("LockUnlockHistory.txt", mode + path + " | decrypted=" + std::to_string(stats.decrypted) + " failed=" + std::to_string(stats.failed));
    if (stats.failed > 0) {
        LogEvent("SecurityAlerts.txt", "Unlock failed or partially failed for: " + path);
    }
    MessageBoxA(owner, SummaryText(stats, false).c_str(), usbMode ? "USB Unlock" : "Folder Unlock", MB_ICONINFORMATION | MB_OK);
}

void HideSelectedFolder(HWND owner) {
    std::string path = GetWindowTextString(hwndTextbox);
    std::string password = GetWindowTextString(hpassword);
    std::string confirm = GetWindowTextString(hcpassword);
    if (!ValidateFolder(owner, path, false)) return;
    if (!ValidatePassword(owner, password, confirm, true)) return;

    std::string error;
    if (!WriteHideMarker(path, password, error)) {
        LogEvent("SecurityErrors.txt", "Hide failed: " + path + " | " + error);
        MessageBoxA(owner, error.c_str(), "Hide Folder", MB_ICONWARNING | MB_OK);
        return;
    }

    DWORD attr = GetFileAttributesA(path.c_str());
    if (attr == INVALID_FILE_ATTRIBUTES || !SetFileAttributesA(path.c_str(), attr | FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM)) {
        MessageBoxA(owner, "The folder could not be hidden. Please check permissions.", "Hide Folder", MB_ICONWARNING | MB_OK);
        return;
    }

    SaveLastPath(path);
    LogEvent("LockUnlockHistory.txt", "Folder hidden: " + path);
    LogAll("Folder hidden: " + path);
    MessageBoxA(owner, "The folder has been hidden. Use the same path and password to unhide it.", "Hide Folder", MB_ICONINFORMATION | MB_OK);
}

void UnhideSelectedFolder(HWND owner) {
    std::string path = GetWindowTextString(hwndTextbox);
    std::string password = GetWindowTextString(hcpassword);
    if (!ValidateFolder(owner, path, true)) return;
    if (!ValidatePassword(owner, password, "", false)) return;

    std::string error;
    if (!VerifyHideMarker(path, password, error)) {
        LogEvent("SecurityAlerts.txt", "Unhide failed: " + path + " | " + error);
        MessageBoxA(owner, error.c_str(), "Unhide Folder", MB_ICONWARNING | MB_OK);
        return;
    }

    DWORD attr = GetFileAttributesA(path.c_str());
    if (attr != INVALID_FILE_ATTRIBUTES) {
        attr &= ~FILE_ATTRIBUTE_HIDDEN;
        attr &= ~FILE_ATTRIBUTE_SYSTEM;
        SetFileAttributesA(path.c_str(), attr);
    }

    std::string marker = HideMarkerPath(path);
    SetFileAttributesA(marker.c_str(), FILE_ATTRIBUTE_NORMAL);
    DeleteFileA(marker.c_str());

    SaveLastPath(path);
    LogEvent("LockUnlockHistory.txt", "Folder unhidden: " + path);
    LogAll("Folder unhidden: " + path);
    MessageBoxA(owner, "The folder is visible again.", "Unhide Folder", MB_ICONINFORMATION | MB_OK);
}

bool RunHiddenCommand(const std::string& command, DWORD& exitCode) {
    STARTUPINFOA si = {};
    PROCESS_INFORMATION pi = {};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;

    std::vector<char> buffer(command.begin(), command.end());
    buffer.push_back('\0');
    if (!CreateProcessA(NULL, buffer.data(), NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, AppDir().c_str(), &si, &pi)) {
        exitCode = GetLastError();
        return false;
    }

    WaitForSingleObject(pi.hProcess, INFINITE);
    GetExitCodeProcess(pi.hProcess, &exitCode);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return exitCode == 0;
}

std::string CurrentWindowsUser() {
    char user[256] = {};
    DWORD size = sizeof(user);
    if (GetUserNameA(user, &size) && user[0]) return user;
    return "%USERNAME%";
}

void SetReadOnlyRecursive(HWND owner, bool enable) {
    std::string path;
    if (!BrowseForFolder(owner, path)) return;
    if (!DirectoryExists(path)) return;

    int count = 0;
    std::error_code ec;
    for (fs::recursive_directory_iterator it(path, fs::directory_options::skip_permission_denied, ec), end; it != end; it.increment(ec)) {
        if (ec) {
            ec.clear();
            continue;
        }
        std::string item = it->path().string();
        DWORD attr = GetFileAttributesA(item.c_str());
        if (attr == INVALID_FILE_ATTRIBUTES) continue;
        if (enable) attr |= FILE_ATTRIBUTE_READONLY;
        else attr &= ~FILE_ATTRIBUTE_READONLY;
        if (SetFileAttributesA(item.c_str(), attr)) count++;
    }

    DWORD aclExit = 0;
    std::string user = CurrentWindowsUser();
    std::string command = enable
        ? "cmd.exe /c icacls \"" + path + "\" /deny \"" + user + "\":(DE,DC) /T /C"
        : "cmd.exe /c icacls \"" + path + "\" /remove:d \"" + user + "\" /T /C";
    bool aclOk = RunHiddenCommand(command, aclExit);

    LogEvent("ActivityHistory.txt", std::string(enable ? "Delete protection enabled: " : "Delete protection disabled: ") + path);
    std::ostringstream msg;
    msg << (enable ? "Delete protection has been enabled." : "Delete protection has been disabled.") << "\nProcessed items: " << count;
    if (!aclOk) {
        msg << "\nAccess rule status: Windows ACL command returned code " << aclExit << ".";
        LogEvent("SecurityErrors.txt", "Delete protection ACL command returned code " + std::to_string(aclExit) + " for: " + path);
    }
    MessageBoxA(owner, msg.str().c_str(), "Protection", MB_ICONINFORMATION | MB_OK);
}

void HandleUsbDeviceChange(WPARAM wp) {
    if (wp == DBT_DEVICEARRIVAL) {
        LogEvent("PluginHistory.txt", "USB drive plugged in.");
        LogAll("USB drive plugged in.");
        SendConfiguredAlertEmail(NULL, "USB Drive Plugged In", "USB Drive is plugged in your PC.");
    } else if (wp == DBT_DEVICEREMOVECOMPLETE) {
        LogEvent("PluginHistory.txt", "USB drive removed.");
        LogAll("USB drive removed.");
        SendConfiguredAlertEmail(NULL, "USB Drive Removed", "USB Drive is removed from your PC.");
    }
}

HWND CreateEdit(HWND parent, const char* text, int x, int y, int w, int h, int id, bool password = false) {
    DWORD style = WS_VISIBLE | WS_CHILD | WS_BORDER | ES_AUTOHSCROLL;
    if (password) style |= ES_PASSWORD;
    return CreateWindowA("EDIT", text, style, x, y, w, h, parent, (HMENU)(INT_PTR)id, GetModuleHandleA(NULL), NULL);
}

void CreateLabel(HWND parent, const char* text, int x, int y, int w, int h) {
    CreateWindowA("STATIC", text, WS_CHILD | WS_VISIBLE, x, y, w, h, parent, NULL, GetModuleHandleA(NULL), NULL);
}

void CreateButton(HWND parent, const char* text, int x, int y, int w, int h, int id) {
    CreateWindowA("BUTTON", text, WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON, x, y, w, h, parent, (HMENU)(INT_PTR)id, GetModuleHandleA(NULL), NULL);
}

void CreateCardButton(HWND parent, const char* text, int x, int y, int w, int h, int id) {
    CreateWindowA("BUTTON", text, WS_VISIBLE | WS_CHILD | BS_OWNERDRAW, x, y, w, h, parent, (HMENU)(INT_PTR)id, GetModuleHandleA(NULL), NULL);
}

void CreateNavButton(HWND parent, const char* text, int x, int y, int w, int h, int id) {
    CreateWindowA("BUTTON", text, WS_VISIBLE | WS_CHILD | BS_OWNERDRAW, x, y, w, h, parent, (HMENU)(INT_PTR)id, GetModuleHandleA(NULL), NULL);
}

void FillRectColor(HDC hdc, const RECT& rect, COLORREF color) {
    HBRUSH brush = CreateSolidBrush(color);
    FillRect(hdc, &rect, brush);
    DeleteObject(brush);
}

void DrawCenteredText(HDC hdc, const RECT& rect, const char* text, int size, COLORREF color, bool bold = false) {
    HFONT font = CreateFontA(size, 0, 0, 0, bold ? FW_BOLD : FW_NORMAL, FALSE, FALSE, FALSE,
                            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                            DEFAULT_PITCH | FF_SWISS, "Segoe UI");
    HFONT oldFont = (HFONT)SelectObject(hdc, font);
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, color);
    DrawTextA(hdc, text, -1, (RECT*)&rect, DT_CENTER | DT_VCENTER | DT_WORDBREAK);
    SelectObject(hdc, oldFont);
    DeleteObject(font);
}

COLORREF NavColorForId(int id) {
    switch (id) {
    case 201: return RGB(245, 135, 36);
    case 202: return RGB(30, 137, 230);
    case 203: return RGB(62, 176, 117);
    case 204: return RGB(255, 151, 30);
    case 205: return RGB(37, 137, 210);
    case 206: return RGB(98, 70, 200);
    case 207: return RGB(222, 68, 68);
    case 208: return RGB(20, 184, 166);
    case 209: return RGB(100, 116, 139);
    case 210: return RGB(16, 163, 127);
    case 211: return RGB(239, 68, 68);
    default: return RGB(24, 126, 202);
    }
}

void DrawNavIcon(HDC hdc, int id, const RECT& box) {
    int cx = (box.left + box.right) / 2;
    int cy = (box.top + box.bottom) / 2;
    COLORREF iconColor = NavColorForId(id);
    HBRUSH brush = CreateSolidBrush(iconColor);
    HPEN pen = CreatePen(PS_SOLID, 2, iconColor);
    HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, brush);
    HPEN oldPen = (HPEN)SelectObject(hdc, pen);

    if (id == 201) {
        POINT roof[3] = {{cx - 12, cy - 2}, {cx, cy - 14}, {cx + 12, cy - 2}};
        Polygon(hdc, roof, 3);
        Rectangle(hdc, cx - 9, cy - 1, cx + 9, cy + 12);
    } else if (id == 202) {
        RoundRect(hdc, cx - 13, cy - 5, cx + 14, cy + 12, 4, 4);
        Rectangle(hdc, cx - 12, cy - 12, cx - 1, cy - 5);
    } else if (id == 203) {
        RoundRect(hdc, cx - 7, cy - 14, cx + 7, cy + 14, 5, 5);
        Rectangle(hdc, cx - 3, cy - 19, cx + 3, cy - 13);
    } else if (id == 204) {
        POINT shield[5] = {{cx, cy - 17}, {cx + 14, cy - 9}, {cx + 10, cy + 12}, {cx, cy + 18}, {cx - 10, cy + 12}};
        Polygon(hdc, shield, 5);
    } else if (id == 205) {
        RoundRect(hdc, cx - 11, cy - 16, cx + 11, cy + 16, 3, 3);
        HPEN whitePen = CreatePen(PS_SOLID, 2, RGB(255, 255, 255));
        SelectObject(hdc, whitePen);
        MoveToEx(hdc, cx - 6, cy - 4, NULL);
        LineTo(hdc, cx + 6, cy - 4);
        MoveToEx(hdc, cx - 6, cy + 5, NULL);
        LineTo(hdc, cx + 6, cy + 5);
        DeleteObject(whitePen);
    } else if (id == 206) {
        RoundRect(hdc, cx - 15, cy - 11, cx + 15, cy + 11, 3, 3);
        HPEN whitePen = CreatePen(PS_SOLID, 2, RGB(255, 255, 255));
        SelectObject(hdc, whitePen);
        MoveToEx(hdc, cx - 13, cy - 8, NULL);
        LineTo(hdc, cx, cy + 2);
        LineTo(hdc, cx + 13, cy - 8);
        DeleteObject(whitePen);
    } else if (id == 207) {
        POINT tri[3] = {{cx, cy - 16}, {cx + 15, cy + 13}, {cx - 15, cy + 13}};
        Polygon(hdc, tri, 3);
        HPEN whitePen = CreatePen(PS_SOLID, 2, RGB(255, 255, 255));
        SelectObject(hdc, whitePen);
        MoveToEx(hdc, cx, cy - 5, NULL);
        LineTo(hdc, cx, cy + 5);
        Ellipse(hdc, cx - 1, cy + 8, cx + 2, cy + 11);
        DeleteObject(whitePen);
    } else if (id == 208) {
        Ellipse(hdc, cx - 7, cy - 15, cx + 7, cy - 1);
        RoundRect(hdc, cx - 15, cy + 2, cx + 15, cy + 17, 8, 8);
    } else if (id == 209) {
        Rectangle(hdc, cx - 11, cy - 8, cx + 11, cy + 14);
        Rectangle(hdc, cx - 14, cy - 13, cx + 14, cy - 8);
        MoveToEx(hdc, cx - 5, cy - 17, NULL);
        LineTo(hdc, cx + 5, cy - 17);
    } else if (id == 210) {
        RoundRect(hdc, cx - 15, cy - 11, cx + 15, cy + 11, 3, 3);
        HPEN whitePen = CreatePen(PS_SOLID, 2, RGB(255, 255, 255));
        SelectObject(hdc, whitePen);
        MoveToEx(hdc, cx - 13, cy - 8, NULL);
        LineTo(hdc, cx, cy + 2);
        LineTo(hdc, cx + 13, cy - 8);
        DeleteObject(whitePen);
        HBRUSH redBrush = CreateSolidBrush(RGB(239, 68, 68));
        SelectObject(hdc, redBrush);
        Ellipse(hdc, cx + 7, cy - 16, cx + 18, cy - 5);
        DeleteObject(redBrush);
    } else if (id == 211) {
        HPEN thickPen = CreatePen(PS_SOLID, 4, iconColor);
        SelectObject(hdc, thickPen);
        Arc(hdc, cx - 14, cy - 14, cx + 14, cy + 14, cx - 10, cy - 9, cx + 10, cy - 9);
        MoveToEx(hdc, cx, cy - 17, NULL);
        LineTo(hdc, cx, cy - 3);
        DeleteObject(thickPen);
    }

    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(brush);
    DeleteObject(pen);
}

bool DrawNavItem(const DRAWITEMSTRUCT* item) {
    if (!item || item->CtlType != ODT_BUTTON) return false;
    int id = (int)item->CtlID;
    if (id < 201 || id > 211) return false;

    RECT r = item->rcItem;
    HDC hdc = item->hDC;
    bool selected = id == 201;
    bool pressed = (item->itemState & ODS_SELECTED) != 0;
    COLORREF bg = selected ? RGB(225, 232, 240) : RGB(238, 244, 250);
    if (pressed) bg = RGB(218, 228, 240);

    HBRUSH brush = CreateSolidBrush(bg);
    HPEN pen = CreatePen(PS_SOLID, 1, bg);
    HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, brush);
    HPEN oldPen = (HPEN)SelectObject(hdc, pen);
    RoundRect(hdc, r.left + 6, r.top + 3, r.right - 6, r.bottom - 3, 10, 10);
    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(brush);
    DeleteObject(pen);

    if (selected) {
        RECT bar = { r.left + 8, r.top + 12, r.left + 12, r.bottom - 12 };
        FillRectColor(hdc, bar, RGB(21, 126, 251));
    }

    RECT iconBox = { r.left + 24, r.top + 8, r.left + 54, r.bottom - 8 };
    DrawNavIcon(hdc, id, iconBox);

    char label[128] = {};
    GetWindowTextA(item->hwndItem, label, sizeof(label));
    RECT textBox = { r.left + 66, r.top + 4, r.right - 10, r.bottom - 4 };
    HFONT font = CreateFontA(18, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                            DEFAULT_PITCH | FF_SWISS, "Segoe UI");
    HFONT oldFont = (HFONT)SelectObject(hdc, font);
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(31, 41, 55));
    DrawTextA(hdc, label, -1, &textBox, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    SelectObject(hdc, oldFont);
    DeleteObject(font);
    return true;
}

void DrawDashboardIcon(HDC hdc, int id, int cx, int cy, int iconSize = 64) {
    auto S = [&](int value) { return MulDiv(value, iconSize, 64); };
    auto W = [&](int value) { return std::max(1, S(value)); };

    auto drawFolder = [&](COLORREF color) {
        HBRUSH brush = CreateSolidBrush(color);
        HPEN pen = CreatePen(PS_SOLID, W(2), color);
        HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, brush);
        HPEN oldPen = (HPEN)SelectObject(hdc, pen);
        RoundRect(hdc, cx - S(25), cy - S(6), cx + S(25), cy + S(24), S(7), S(7));
        Rectangle(hdc, cx - S(23), cy - S(17), cx - S(2), cy - S(5));
        SelectObject(hdc, oldBrush);
        SelectObject(hdc, oldPen);
        DeleteObject(brush);
        DeleteObject(pen);
    };

    auto drawSmallLock = [&](bool openLock) {
        int lx = cx + S(14);
        int ly = cy + S(5);
        HPEN shacklePen = CreatePen(PS_SOLID, W(3), RGB(255, 255, 255));
        HPEN oldPen = (HPEN)SelectObject(hdc, shacklePen);
        if (openLock) {
            Arc(hdc, lx - S(13), ly - S(18), lx + S(4), ly + S(2), lx - S(12), ly - S(8), lx + S(4), ly - S(8));
        } else {
            Arc(hdc, lx - S(9), ly - S(18), lx + S(9), ly + S(2), lx - S(9), ly - S(8), lx + S(9), ly - S(8));
        }
        SelectObject(hdc, oldPen);
        DeleteObject(shacklePen);

        HBRUSH whiteBrush = CreateSolidBrush(RGB(255, 255, 255));
        HPEN whitePen = CreatePen(PS_SOLID, W(1), RGB(255, 255, 255));
        HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, whiteBrush);
        oldPen = (HPEN)SelectObject(hdc, whitePen);
        RoundRect(hdc, lx - S(12), ly - S(3), lx + S(12), ly + S(17), S(5), S(5));
        SelectObject(hdc, oldBrush);
        SelectObject(hdc, oldPen);
        DeleteObject(whiteBrush);
        DeleteObject(whitePen);
    };

    auto drawUsb = [&](COLORREF color) {
        HBRUSH brush = CreateSolidBrush(color);
        HPEN pen = CreatePen(PS_SOLID, W(2), color);
        HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, brush);
        HPEN oldPen = (HPEN)SelectObject(hdc, pen);
        RoundRect(hdc, cx - S(14), cy - S(22), cx + S(14), cy + S(25), S(8), S(8));
        Rectangle(hdc, cx - S(6), cy - S(31), cx + S(6), cy - S(21));
        SelectObject(hdc, oldBrush);
        SelectObject(hdc, oldPen);
        DeleteObject(brush);
        DeleteObject(pen);

        HPEN whitePen = CreatePen(PS_SOLID, W(2), RGB(255, 255, 255));
        oldPen = (HPEN)SelectObject(hdc, whitePen);
        MoveToEx(hdc, cx - S(6), cy - S(11), NULL);
        LineTo(hdc, cx + S(6), cy - S(11));
        SelectObject(hdc, oldPen);
        DeleteObject(whitePen);
    };

    auto drawEye = [&](COLORREF color, bool slash) {
        HBRUSH brush = CreateSolidBrush(color);
        HPEN pen = CreatePen(PS_SOLID, W(2), color);
        HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, brush);
        HPEN oldPen = (HPEN)SelectObject(hdc, pen);
        Ellipse(hdc, cx - S(30), cy - S(17), cx + S(30), cy + S(17));
        SelectObject(hdc, oldBrush);
        SelectObject(hdc, oldPen);
        DeleteObject(brush);
        DeleteObject(pen);

        HBRUSH whiteBrush = CreateSolidBrush(RGB(255, 255, 255));
        oldBrush = (HBRUSH)SelectObject(hdc, whiteBrush);
        Ellipse(hdc, cx - S(10), cy - S(10), cx + S(10), cy + S(10));
        SelectObject(hdc, oldBrush);
        DeleteObject(whiteBrush);

        if (slash) {
            HPEN slashPen = CreatePen(PS_SOLID, W(4), RGB(255, 255, 255));
            oldPen = (HPEN)SelectObject(hdc, slashPen);
            MoveToEx(hdc, cx - S(22), cy + S(17), NULL);
            LineTo(hdc, cx + S(24), cy - S(19));
            SelectObject(hdc, oldPen);
            DeleteObject(slashPen);
        }
    };

    auto drawShield = [&](COLORREF color, bool cross) {
        HBRUSH brush = CreateSolidBrush(color);
        HPEN pen = CreatePen(PS_SOLID, W(2), color);
        HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, brush);
        HPEN oldPen = (HPEN)SelectObject(hdc, pen);
        POINT points[5] = {
            {cx, cy - S(30)}, {cx + S(25), cy - S(16)}, {cx + S(18), cy + S(24)},
            {cx, cy + S(33)}, {cx - S(18), cy + S(24)}
        };
        Polygon(hdc, points, 5);
        SelectObject(hdc, oldBrush);
        SelectObject(hdc, oldPen);
        DeleteObject(brush);
        DeleteObject(pen);

        HPEN whitePen = CreatePen(PS_SOLID, W(4), RGB(255, 255, 255));
        oldPen = (HPEN)SelectObject(hdc, whitePen);
        if (cross) {
            MoveToEx(hdc, cx - S(9), cy - S(4), NULL);
            LineTo(hdc, cx + S(9), cy + S(14));
            MoveToEx(hdc, cx + S(9), cy - S(4), NULL);
            LineTo(hdc, cx - S(9), cy + S(14));
        } else {
            MoveToEx(hdc, cx - S(9), cy + S(2), NULL);
            LineTo(hdc, cx - S(1), cy + S(11));
            LineTo(hdc, cx + S(13), cy - S(10));
        }
        SelectObject(hdc, oldPen);
        DeleteObject(whitePen);
    };

    auto drawDocument = [&](COLORREF color) {
        HBRUSH brush = CreateSolidBrush(color);
        HPEN pen = CreatePen(PS_SOLID, W(2), color);
        HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, brush);
        HPEN oldPen = (HPEN)SelectObject(hdc, pen);
        RoundRect(hdc, cx - S(20), cy - S(29), cx + S(20), cy + S(29), S(5), S(5));
        SelectObject(hdc, oldBrush);
        SelectObject(hdc, oldPen);
        DeleteObject(brush);
        DeleteObject(pen);

        HPEN whitePen = CreatePen(PS_SOLID, W(3), RGB(255, 255, 255));
        oldPen = (HPEN)SelectObject(hdc, whitePen);
        MoveToEx(hdc, cx - S(10), cy - S(5), NULL);
        LineTo(hdc, cx + S(10), cy - S(5));
        MoveToEx(hdc, cx - S(10), cy + S(7), NULL);
        LineTo(hdc, cx + S(10), cy + S(7));
        SelectObject(hdc, oldPen);
        DeleteObject(whitePen);
    };

    auto drawEnvelope = [&](COLORREF color, bool alertDot) {
        HBRUSH brush = CreateSolidBrush(color);
        HPEN pen = CreatePen(PS_SOLID, W(2), color);
        HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, brush);
        HPEN oldPen = (HPEN)SelectObject(hdc, pen);
        RoundRect(hdc, cx - S(30), cy - S(20), cx + S(30), cy + S(20), S(6), S(6));
        SelectObject(hdc, oldBrush);
        SelectObject(hdc, oldPen);
        DeleteObject(brush);
        DeleteObject(pen);

        HPEN whitePen = CreatePen(PS_SOLID, W(3), RGB(255, 255, 255));
        oldPen = (HPEN)SelectObject(hdc, whitePen);
        MoveToEx(hdc, cx - S(26), cy - S(14), NULL);
        LineTo(hdc, cx, cy + S(4));
        LineTo(hdc, cx + S(26), cy - S(14));
        SelectObject(hdc, oldPen);
        DeleteObject(whitePen);

        if (alertDot) {
            HBRUSH redBrush = CreateSolidBrush(RGB(239, 68, 68));
            oldBrush = (HBRUSH)SelectObject(hdc, redBrush);
            Ellipse(hdc, cx + S(16), cy - S(30), cx + S(34), cy - S(12));
            SelectObject(hdc, oldBrush);
            DeleteObject(redBrush);
        }
    };

    auto drawTrash = [&](COLORREF color) {
        HBRUSH brush = CreateSolidBrush(color);
        HPEN pen = CreatePen(PS_SOLID, W(2), color);
        HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, brush);
        HPEN oldPen = (HPEN)SelectObject(hdc, pen);
        Rectangle(hdc, cx - S(15), cy - S(10), cx + S(15), cy + S(24));
        Rectangle(hdc, cx - S(19), cy - S(18), cx + S(19), cy - S(10));
        Rectangle(hdc, cx - S(8), cy - S(24), cx + S(8), cy - S(18));
        SelectObject(hdc, oldBrush);
        SelectObject(hdc, oldPen);
        DeleteObject(brush);
        DeleteObject(pen);
    };

    auto drawPower = [&](COLORREF color) {
        HPEN pen = CreatePen(PS_SOLID, W(5), color);
        HPEN oldPen = (HPEN)SelectObject(hdc, pen);
        Arc(hdc, cx - S(24), cy - S(24), cx + S(24), cy + S(24), cx - S(18), cy - S(14), cx + S(18), cy - S(14));
        MoveToEx(hdc, cx, cy - S(28), NULL);
        LineTo(hdc, cx, cy - S(2));
        SelectObject(hdc, oldPen);
        DeleteObject(pen);
    };

    if (id == 1 || id == 11 || id == 12 || id == 41 || id == 42) {
        drawUsb(RGB(62, 176, 117));
        if (id == 11 || id == 41) drawSmallLock(false);
        if (id == 12 || id == 42) drawSmallLock(true);
    } else if (id == 2 || id == 21 || id == 22) {
        drawFolder(RGB(30, 137, 230));
        if (id == 21) drawSmallLock(false);
        if (id == 22) drawSmallLock(true);
    } else if (id == 23) {
        drawEye(RGB(106, 72, 210), true);
    } else if (id == 24 || id == 5) {
        drawEye(RGB(20, 184, 166), false);
    } else if (id == 14) {
        drawFolder(RGB(20, 184, 166));
    } else if (id == 15) {
        drawPower(RGB(37, 137, 210));
    } else if (id == 6 || id == 106 || id == 108) {
        drawShield(id == 108 ? RGB(239, 68, 68) : RGB(255, 151, 30), id == 108);
    } else if (id == 9 || id == 17 || id == 506 || id == 602 || id == 603) {
        drawEnvelope(id == 17 || id == 603 ? RGB(16, 163, 127) : RGB(98, 70, 200), id == 17 || id == 603);
    } else if (id == 507) {
        drawTrash(RGB(100, 116, 139));
    } else if (id == 508 || id == 604) {
        drawPower(RGB(239, 68, 68));
    } else {
        drawDocument(RGB(37, 137, 210));
    }
}

bool DrawDashboardCard(const DRAWITEMSTRUCT* item) {
    if (!item || item->CtlType != ODT_BUTTON) return false;
    int id = (int)item->CtlID;

    RECT r = item->rcItem;
    HDC hdc = item->hDC;
    COLORREF bg = (item->itemState & ODS_SELECTED) ? RGB(238, 246, 255) : RGB(255, 255, 255);
    HBRUSH brush = CreateSolidBrush(bg);
    HPEN pen = CreatePen(PS_SOLID, 1, RGB(226, 232, 240));
    HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, brush);
    HPEN oldPen = (HPEN)SelectObject(hdc, pen);
    RoundRect(hdc, r.left + 2, r.top + 2, r.right - 2, r.bottom - 2, 18, 18);
    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(brush);
    DeleteObject(pen);

    int cx = (r.left + r.right) / 2;
    int height = r.bottom - r.top;
    if (height < 80) {
        char label[128] = {};
        GetWindowTextA(item->hwndItem, label, sizeof(label));
        RECT textRect = { r.left + 8, r.top + 6, r.right - 8, r.bottom - 6 };
        DrawCenteredText(hdc, textRect, label, 18, RGB(30, 41, 59), true);
        return true;
    }
    int iconSize = height >= 150 ? 70 : (height >= 110 ? 54 : 44);
    int iconY = height >= 150 ? r.top + 58 : (height >= 110 ? r.top + 38 : r.top + 30);
    DrawDashboardIcon(hdc, id, cx, iconY, iconSize);

    char label[128] = {};
    GetWindowTextA(item->hwndItem, label, sizeof(label));
    RECT textRect = height >= 150
        ? RECT{ r.left + 8, r.top + 112, r.right - 8, r.bottom - 14 }
        : height >= 110
        ? RECT{ r.left + 8, r.top + 72, r.right - 8, r.bottom - 8 }
        : RECT{ r.left + 8, r.top + 58, r.right - 8, r.bottom - 6 };
    DrawCenteredText(hdc, textRect, label, height >= 100 ? 18 : 16, RGB(30, 41, 59), true);
    return true;
}

void DrawDashboard(HWND hwnd) {
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hwnd, &ps);
    RECT client;
    GetClientRect(hwnd, &client);
    FillRectColor(hdc, client, RGB(247, 249, 252));

    RECT side = {0, 0, 285, client.bottom};
    FillRectColor(hdc, side, RGB(238, 244, 250));

    RECT brand = {24, 18, 255, 58};
    DrawCenteredText(hdc, brand, "Data Security", 24, RGB(30, 41, 59), true);
    RECT owner = {24, 55, 255, 84};
    DrawCenteredText(hdc, owner, "Badar Uz Zaman", 17, RGB(71, 85, 105), false);

    RECT title = {365, 42, 980, 82};
    DrawCenteredText(hdc, title, "Dashboard", 30, RGB(31, 41, 55), true);
    RECT subtitle = {365, 82, 1250, 110};
    DrawCenteredText(hdc, subtitle, "Advanced Data Security Software for Windows", 19, RGB(78, 91, 110), false);

    RECT panel = {345, 135, 1320, 600};
    HBRUSH white = CreateSolidBrush(RGB(255, 255, 255));
    HPEN border = CreatePen(PS_SOLID, 1, RGB(229, 234, 242));
    HBRUSH oldBrush = (HBRUSH)SelectObject(hdc, white);
    HPEN oldPen = (HPEN)SelectObject(hdc, border);
    RoundRect(hdc, panel.left, panel.top, panel.right, panel.bottom, 14, 14);
    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(white);
    DeleteObject(border);

    RECT status = {390, 650, 820, 685};
    const char* statusText = "System Status: Protected";
    HFONT statusFont = CreateFontA(18, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                  DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                                  DEFAULT_PITCH | FF_SWISS, "Segoe UI");
    HFONT oldStatusFont = (HFONT)SelectObject(hdc, statusFont);
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(51, 65, 85));
    SIZE statusSize = {};
    GetTextExtentPoint32A(hdc, statusText, (int)std::strlen(statusText), &statusSize);

    const int checkSize = 20;
    const int checkGap = 10;
    int statusGroupWidth = statusSize.cx + checkGap + checkSize;
    int statusX = status.left + ((status.right - status.left) - statusGroupWidth) / 2;
    int statusY = status.top + ((status.bottom - status.top) - statusSize.cy) / 2;
    TextOutA(hdc, statusX, statusY, statusText, (int)std::strlen(statusText));
    SelectObject(hdc, oldStatusFont);
    DeleteObject(statusFont);

    int checkLeft = statusX + statusSize.cx + checkGap;
    int checkTop = status.top + ((status.bottom - status.top) - checkSize) / 2;
    HBRUSH greenBrush = CreateSolidBrush(RGB(34, 197, 94));
    HPEN greenPen = CreatePen(PS_SOLID, 2, RGB(34, 197, 94));
    HBRUSH oldStatusBrush = (HBRUSH)SelectObject(hdc, greenBrush);
    HPEN oldStatusPen = (HPEN)SelectObject(hdc, greenPen);
    Ellipse(hdc, checkLeft, checkTop, checkLeft + checkSize, checkTop + checkSize);
    HPEN whiteCheckPen = CreatePen(PS_SOLID, 2, RGB(255, 255, 255));
    SelectObject(hdc, whiteCheckPen);
    MoveToEx(hdc, checkLeft + 5, checkTop + 11, NULL);
    LineTo(hdc, checkLeft + 9, checkTop + 15);
    LineTo(hdc, checkLeft + 15, checkTop + 6);
    SelectObject(hdc, oldStatusBrush);
    SelectObject(hdc, oldStatusPen);
    DeleteObject(whiteCheckPen);
    DeleteObject(greenBrush);
    DeleteObject(greenPen);
    RECT updated = {980, 650, 1285, 685};
    DrawCenteredText(hdc, updated, "Last Updated: 03:30 PM", 18, RGB(51, 65, 85), false);
    EndPaint(hwnd, &ps);
}

std::string WideToUtf8(const wchar_t* text) {
    if (!text) return "";
    int needed = WideCharToMultiByte(CP_UTF8, 0, text, -1, NULL, 0, NULL, NULL);
    if (needed <= 1) return "";
    std::string out((size_t)needed - 1, '\0');
    WideCharToMultiByte(CP_UTF8, 0, text, -1, out.data(), needed, NULL, NULL);
    return out;
}

std::vector<std::string> CommandLineArgs() {
    std::vector<std::string> args;
    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    if (!argv) return args;
    for (int i = 0; i < argc; ++i) {
        args.push_back(WideToUtf8(argv[i]));
    }
    LocalFree(argv);
    return args;
}

std::string BstrUrlToPath(BSTR url) {
    if (!url) return "";
    wchar_t pathW[MAX_PATH * 4] = {};
    DWORD size = (DWORD)(sizeof(pathW) / sizeof(pathW[0]));
    if (SUCCEEDED(PathCreateFromUrlW(url, pathW, &size, 0))) {
        return WideToUtf8(pathW);
    }
    return "";
}

void StartLockMonitor() {
    char exePath[MAX_PATH * 4] = {};
    GetModuleFileNameA(NULL, exePath, sizeof(exePath));

    std::string commandLine = "\"";
    commandLine += exePath;
    commandLine += "\" --monitor";

    STARTUPINFOA si = {};
    PROCESS_INFORMATION pi = {};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;

    std::string workingDir = AppDir();
    std::vector<char> buffer(commandLine.begin(), commandLine.end());
    buffer.push_back('\0');
    if (CreateProcessA(NULL, buffer.data(), NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, workingDir.c_str(), &si, &pi)) {
        LogEvent("ActivityHistory.txt", "Locked folder monitor started. PID=" + std::to_string(pi.dwProcessId));
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
    } else {
        LogEvent("SecurityErrors.txt", "Locked folder monitor failed to start. Error=" + std::to_string(GetLastError()));
    }
}

void CheckExplorerWindowsForLockedFolders(const std::vector<std::string>& lockedFolders, std::map<std::string, DWORD>& lastAlert, HWND owner) {
    IShellWindows* shellWindows = NULL;
    HRESULT hr = CoCreateInstance(CLSID_ShellWindows, NULL, CLSCTX_ALL, IID_IShellWindows, (void**)&shellWindows);
    if (FAILED(hr) || !shellWindows) return;

    long count = 0;
    shellWindows->get_Count(&count);
    for (long i = 0; i < count; ++i) {
        VARIANT index;
        VariantInit(&index);
        index.vt = VT_I4;
        index.lVal = i;

        IDispatch* dispatch = NULL;
        if (FAILED(shellWindows->Item(index, &dispatch)) || !dispatch) {
            VariantClear(&index);
            continue;
        }

        IWebBrowserApp* browser = NULL;
        if (SUCCEEDED(dispatch->QueryInterface(IID_IWebBrowserApp, (void**)&browser)) && browser) {
            BSTR url = NULL;
            if (SUCCEEDED(browser->get_LocationURL(&url)) && url) {
                std::string currentPath = BstrUrlToPath(url);
                SysFreeString(url);

                for (const std::string& locked : lockedFolders) {
                    if (IsSameOrChildPath(locked, currentPath)) {
                        DWORD now = GetTickCount();
                        std::string key = NormalizePathForCompare(locked);
                        if (!lastAlert.count(key) || now - lastAlert[key] > 5000) {
                            lastAlert[key] = now;
                            LogEvent("SecurityAlerts.txt", "Locked folder open attempt: " + locked);
                            SendConfiguredAlertEmail(NULL, "Locked Folder Access Attempt", "Someone tried to open a locked folder: " + locked);
                            MessageBoxA(owner,
                                        "This folder is locked.\n\nPlease unlock it from Advanced Data Security Software before opening it.",
                                        "Folder Locked",
                                        MB_OK | MB_ICONWARNING | MB_SETFOREGROUND | MB_TOPMOST);
                        }
                        browser->Quit();
                        break;
                    }
                }
            }
            browser->Release();
        }

        dispatch->Release();
        VariantClear(&index);
    }
    shellWindows->Release();
}

int RunLockMonitor() {
    FreeConsole();
    SetLastError(0);
    HANDLE mutex = CreateMutexA(NULL, TRUE, "DataSecurityLockedFolderMonitor");
    DWORD mutexStatus = GetLastError();
    if (!mutex || mutexStatus == ERROR_ALREADY_EXISTS) {
        if (mutex) CloseHandle(mutex);
        return 0;
    }

    CoInitialize(NULL);
    std::map<std::string, DWORD> lastAlert;
    while (true) {
        std::vector<std::string> lockedFolders = LoadLockedFolders();
        if (!lockedFolders.empty()) {
            CheckExplorerWindowsForLockedFolders(lockedFolders, lastAlert, NULL);
        }
        Sleep(1200);
    }

    CoUninitialize();
    CloseHandle(mutex);
    return 0;
}

int RunCommandLineIfRequested() {
    std::vector<std::string> args = CommandLineArgs();
    if (args.size() < 2) return -1;
    if (args[1] == "--monitor") return RunLockMonitor();
    if (args[1] != "--lock" && args[1] != "--unlock" && args[1] != "--hide" && args[1] != "--unhide") return -1;

    std::ofstream result(AppPath("cli_result.txt"), std::ios::trunc);
    if (args.size() < 4) {
        result << "Usage: DataSecurity.exe --lock|--unlock|--hide|--unhide <folder> <password>\n";
        return 2;
    }

    bool encrypt = args[1] == "--lock";
    std::string folder = args[2];
    std::string password = args[3];
    if (!DirectoryExists(folder)) {
        result << "Folder not found: " << folder << "\n";
        return 3;
    }

    if (args[1] == "--hide") {
        std::string error;
        if (!WriteHideMarker(folder, password, error)) {
            result << error << "\n";
            return 1;
        }
        DWORD attr = GetFileAttributesA(folder.c_str());
        SetFileAttributesA(folder.c_str(), attr | FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM);
        LogEvent("LockUnlockHistory.txt", "CLI folder hidden: " + folder);
        result << "Folder hidden.\n";
        return 0;
    }

    if (args[1] == "--unhide") {
        std::string error;
        if (!VerifyHideMarker(folder, password, error)) {
            result << error << "\n";
            return 1;
        }
        DWORD attr = GetFileAttributesA(folder.c_str());
        if (attr != INVALID_FILE_ATTRIBUTES) {
            attr &= ~FILE_ATTRIBUTE_HIDDEN;
            attr &= ~FILE_ATTRIBUTE_SYSTEM;
            SetFileAttributesA(folder.c_str(), attr);
        }
        std::string marker = HideMarkerPath(folder);
        SetFileAttributesA(marker.c_str(), FILE_ATTRIBUTE_NORMAL);
        DeleteFileA(marker.c_str());
        LogEvent("LockUnlockHistory.txt", "CLI folder unhidden: " + folder);
        result << "Folder unhidden.\n";
        return 0;
    }

    ProcessStats stats = ProcessDirectory(folder, password, encrypt);
    WriteErrors(stats);
    if (encrypt) {
        MarkLockedFolder(folder, "folder", false);
        AddLockedFolder(folder);
        StartLockMonitor();
        LogEvent("LockUnlockHistory.txt", "CLI folder locked: " + folder);
    } else {
        if (stats.failed == 0) {
            UnmarkLockedFolder(folder, false);
            RemoveLockedFolder(folder);
        }
        LogEvent("LockUnlockHistory.txt", "CLI folder unlocked: " + folder);
    }
    result << SummaryText(stats, encrypt) << "\n";
    return stats.failed == 0 ? 0 : 1;
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR, int nCmdShow) {
    int cliResult = RunCommandLineIfRequested();
    if (cliResult != -1) return cliResult;

    FreeConsole();
    CoInitialize(NULL);

    WNDCLASSEXA wc = {};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hIcon = LoadIconA(hInstance, MAKEINTRESOURCEA(IDI_APPICON));
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = g_szClassName;
    wc.hIconSm = LoadIconA(hInstance, MAKEINTRESOURCEA(IDI_APPICON));
    RegisterClassExA(&wc);

    WNDCLASSEXA childWc = wc;
    childWc.lpfnWndProc = ChildWndProc;
    childWc.lpszClassName = g_szChildClassName;
    RegisterClassExA(&childWc);

    WNDCLASSEXA usbWc = wc;
    usbWc.lpfnWndProc = USB_childWndProc;
    usbWc.lpszClassName = g_szUSB_childClassName;
    RegisterClassExA(&usbWc);

    WNDCLASSEXA logsWc = wc;
    logsWc.lpfnWndProc = LogsWndProc;
    logsWc.lpszClassName = g_szLogsClassName;
    RegisterClassExA(&logsWc);

    WNDCLASSEXA alertEmailWc = wc;
    alertEmailWc.lpfnWndProc = AlertEmailWndProc;
    alertEmailWc.lpszClassName = g_szAlertEmailClassName;
    RegisterClassExA(&alertEmailWc);

    WNDCLASSA lockWc = {};
    lockWc.lpfnWndProc = LockInputWndProc;
    lockWc.hInstance = hInstance;
    lockWc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    lockWc.lpszClassName = g_szLockInputClassName;
    RegisterClassA(&lockWc);

    WNDCLASSA unlockWc = lockWc;
    unlockWc.lpfnWndProc = UnlockInputWndProc;
    unlockWc.lpszClassName = g_szUnlockInputClassName;
    RegisterClassA(&unlockWc);

    WNDCLASSA hideWc = lockWc;
    hideWc.lpfnWndProc = HideInputWndProc;
    hideWc.lpszClassName = g_szHideInputClassName;
    RegisterClassA(&hideWc);

    WNDCLASSA unhideWc = lockWc;
    unhideWc.lpfnWndProc = UnhideInputWndProc;
    unhideWc.lpszClassName = g_szUnhideInputClassName;
    RegisterClassA(&unhideWc);

    WNDCLASSA usbLockWc = lockWc;
    usbLockWc.lpfnWndProc = USBLockInputWndProc;
    usbLockWc.lpszClassName = g_szUSBLockInputClassName;
    RegisterClassA(&usbLockWc);

    WNDCLASSA usbInputWc = lockWc;
    usbInputWc.lpfnWndProc = USBInputWndProc;
    usbInputWc.lpszClassName = g_szUSBInputClassName;
    RegisterClassA(&usbInputWc);

    HWND hwnd = CreateWindowExA(
        WS_EX_CLIENTEDGE, g_szClassName, "Advanced Data Security Software for Windows",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 1360, 760,
        NULL, NULL, hInstance, NULL);

    if (!hwnd) {
        MessageBoxA(NULL, "Window creation failed!", "Error", MB_ICONEXCLAMATION | MB_OK);
        return 0;
    }

    SetMenu(hwnd, NULL);

    CreateNavButton(hwnd, "Home", 16, 92, 250, 42, 201);
    CreateNavButton(hwnd, "Folder Security", 16, 140, 250, 42, 202);
    CreateNavButton(hwnd, "USB Security", 16, 188, 250, 42, 203);
    CreateNavButton(hwnd, "Delete Protection", 16, 236, 250, 42, 204);
    CreateNavButton(hwnd, "Activity Logs", 16, 284, 250, 42, 205);
    CreateNavButton(hwnd, "Email Report", 16, 332, 250, 42, 206);
    CreateNavButton(hwnd, "Security Alerts", 16, 380, 250, 42, 207);
    CreateNavButton(hwnd, "Contact Us", 16, 428, 250, 42, 208);
    CreateNavButton(hwnd, "Clear Logs", 16, 476, 250, 42, 209);
    CreateNavButton(hwnd, "Alert Email Setup", 16, 524, 250, 42, 210);
    CreateNavButton(hwnd, "Exit", 16, 572, 250, 42, 211);

    CreateCardButton(hwnd, "Folder Security", 405, 175, 230, 165, 2);
    CreateCardButton(hwnd, "USB Security", 720, 175, 230, 165, 1);
    CreateCardButton(hwnd, "Delete Protection", 1035, 175, 230, 165, 6);
    CreateCardButton(hwnd, "Activity Logs", 405, 390, 230, 165, 8);
    CreateCardButton(hwnd, "Email Report", 720, 390, 230, 165, 9);
    CreateCardButton(hwnd, "Alert Email Setup", 1035, 390, 230, 165, 17);

    LogEvent("ProgramUsesHistory.txt", "Program started.");
    if (!LoadLockedFolders().empty()) {
        StartLockMonitor();
    }
    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageA(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }

    LogEvent("ProgramUsesHistory.txt", "Program closed.");
    CoUninitialize();
    return (int)msg.wParam;
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE:
        SetTimer(hwnd, ID_LOCK_MONITOR_TIMER, 1000, NULL);
        break;
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case 1:
            CreateUSBWindow(hwnd, LOWORD(wp));
            break;
        case 2:
            CreateChildWindow(hwnd, LOWORD(wp));
            break;
        case 3:
            DestroyWindow(hwnd);
            break;
        case 4:
            CreateUSBWindow(hwnd, LOWORD(wp));
            break;
        case 5:
            CreateVisibilityWindow(hwnd);
            break;
        case 6:
            CreateProtectionWindow(hwnd);
            break;
        case 7:
            SetReadOnlyRecursive(hwnd, false);
            break;
        case 8:
            CreateLogsWindow(hwnd);
            break;
        case 9:
            CreateEmailReport(hwnd);
            break;
        case 10:
            OpenTextFile(hwnd, "SecurityAlerts.txt");
            break;
        case 14:
            ChangeFolderIcon(hwnd);
            break;
        case 15:
            RestoreFolderIcon(hwnd);
            break;
        case 16:
            OpenProjectFolder(hwnd);
            break;
        case 17:
            CreateAlertEmailWindow(hwnd);
            break;
        case 201:
            InvalidateRect(hwnd, NULL, TRUE);
            break;
        case 202:
            CreateChildWindow(hwnd, 2);
            break;
        case 203:
            CreateUSBWindow(hwnd, 1);
            break;
        case 204:
            CreateProtectionWindow(hwnd);
            break;
        case 205:
            CreateLogsWindow(hwnd);
            break;
        case 206:
            CreateEmailReport(hwnd);
            break;
        case 207:
            OpenTextFile(hwnd, "SecurityAlerts.txt");
            break;
        case 208:
            MessageBoxA(hwnd,
                        "Developer Contact\n\nName: Badar Uz Zaman\nEmail: ranabadarzaman065@gmail.com\nSupervisor: Dr. Zesshan Asaf\nProject: Advanced Data Security Software for Windows\nSupport: Folder security, USB protection, reports, and access control.",
                        "Contact Us",
                        MB_OK | MB_ICONINFORMATION);
            break;
        case 209:
            ClearLogs(hwnd);
            break;
        case 210:
            CreateAlertEmailWindow(hwnd);
            break;
        case 211:
            DestroyWindow(hwnd);
            break;
        case 105:
            CreateEmailReport(hwnd);
            break;
        case 106:
            SetReadOnlyRecursive(hwnd, true);
            break;
        case 108:
            SetReadOnlyRecursive(hwnd, false);
            break;
        case 109:
            OpenTextFile(hwnd, "PluginHistory.txt");
            break;
        case 110:
            OpenTextFile(hwnd, "LockUnlockHistory.txt");
            break;
        case 111:
            OpenTextFile(hwnd, "ProgramUsesHistory.txt");
            break;
        case 112:
            ClearLogs(hwnd);
            break;
        case 113:
            DestroyWindow(hwnd);
            break;
        case 102:
            MessageBoxA(hwnd, "Advanced Data Security Software for Windows", "Micro Info", MB_OK | MB_ICONINFORMATION);
            break;
        case 103:
            MessageBoxA(hwnd,
                        "Developer Contact\n\nName: Badar Uz Zaman\nEmail: ranabadarzaman065@gmail.com\nSupervisor: Dr. Zesshan Asaf\nProject: Advanced Data Security Software for Windows\nSupport: Folder security, USB protection, reports, and access control.",
                        "Contact Us",
                        MB_OK | MB_ICONINFORMATION);
            break;
        case 104:
            MessageBoxA(hwnd, "Folder/USB password encryption, logs, USB detection, and delete-protection controls.", "About", MB_OK | MB_ICONINFORMATION);
            break;
        }
        break;
    case WM_PAINT:
        DrawDashboard(hwnd);
        break;
    case WM_DRAWITEM:
        if (DrawNavItem((const DRAWITEMSTRUCT*)lp)) return TRUE;
        if (DrawDashboardCard((const DRAWITEMSTRUCT*)lp)) return TRUE;
        break;
    case WM_DEVICECHANGE:
        HandleUsbDeviceChange(wp);
        break;
    case WM_TIMER:
        if (wp == ID_LOCK_MONITOR_TIMER) {
            static std::map<std::string, DWORD> mainWindowLockAlerts;
            std::vector<std::string> lockedFolders = LoadLockedFolders();
            if (!lockedFolders.empty()) {
                CheckExplorerWindowsForLockedFolders(lockedFolders, mainWindowLockAlerts, hwnd);
            }
        }
        break;
    case WM_DESTROY:
        KillTimer(hwnd, ID_LOCK_MONITOR_TIMER);
        PostQuitMessage(0);
        break;
    default:
        return DefWindowProcA(hwnd, msg, wp, lp);
    }
    return 0;
}

void CreateChildWindow(HWND parentHwnd, int buttonId) {
    HWND hwndChild = CreateWindowExA(
        WS_EX_CLIENTEDGE, g_szChildClassName, "Lock & Unlock Folder",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 520, 380,
        parentHwnd, NULL, GetModuleHandleA(NULL), NULL);

    CreateLabel(hwndChild, "Folder Security", 32, 24, 220, 26);
    CreateCardButton(hwndChild, "Lock Folder", 45, 75, 185, 115, buttonId * 10 + 1);
    CreateCardButton(hwndChild, "Unlock Folder", 270, 75, 185, 115, buttonId * 10 + 2);
    CreateCardButton(hwndChild, "Hide Folder", 45, 215, 185, 115, buttonId * 10 + 3);
    CreateCardButton(hwndChild, "Unhide Folder", 270, 215, 185, 115, buttonId * 10 + 4);
    ShowWindow(hwndChild, SW_SHOWNORMAL);
    UpdateWindow(hwndChild);
}

void CreateVisibilityWindow(HWND parentHwnd) {
    HWND hwndChild = CreateWindowExA(
        WS_EX_CLIENTEDGE, g_szChildClassName, "Folder Visibility Control",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 520, 330,
        parentHwnd, NULL, GetModuleHandleA(NULL), NULL);

    CreateLabel(hwndChild, "Folder Visibility Control", 32, 24, 260, 26);
    CreateCardButton(hwndChild, "Hide Folder", 45, 75, 185, 95, 23);
    CreateCardButton(hwndChild, "Unhide Folder", 270, 75, 185, 95, 24);
    CreateCardButton(hwndChild, "Change Icon", 45, 190, 185, 95, 14);
    CreateCardButton(hwndChild, "Restore Icon", 270, 190, 185, 95, 15);
    ShowWindow(hwndChild, SW_SHOWNORMAL);
    UpdateWindow(hwndChild);
}

void CreateProtectionWindow(HWND parentHwnd) {
    HWND hwndChild = CreateWindowExA(
        WS_EX_CLIENTEDGE, g_szChildClassName, "Delete & Remove Protection",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 540, 335,
        parentHwnd, NULL, GetModuleHandleA(NULL), NULL);

    CreateLabel(hwndChild, "Delete & Remove Protection", 32, 24, 280, 26);
    CreateCardButton(hwndChild, "Enable Protection", 45, 75, 195, 105, 106);
    CreateCardButton(hwndChild, "Disable Protection", 285, 75, 195, 105, 108);
    CreateCardButton(hwndChild, "Activity Log", 45, 200, 195, 75, 501);
    CreateCardButton(hwndChild, "Close", 285, 200, 195, 75, 508);
    ShowWindow(hwndChild, SW_SHOWNORMAL);
    UpdateWindow(hwndChild);
}

void CreateUSBWindow(HWND parentHwnd, int buttonId) {
    std::string usb = DefaultUsbPath();
    if (usb.empty()) {
        MessageBoxA(parentHwnd, "No USB drive was detected. Plug in a USB drive, or use Browse in the next window to select a path.", "USB Mode", MB_ICONINFORMATION | MB_OK);
    }

    HWND hwndChild = CreateWindowExA(
        WS_EX_CLIENTEDGE, g_szUSB_childClassName, "Lock & Unlock USB",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 520, 310,
        parentHwnd, NULL, GetModuleHandleA(NULL), NULL);

    CreateLabel(hwndChild, "USB Security", 32, 24, 200, 26);
    CreateCardButton(hwndChild, "Lock USB", 55, 90, 185, 115, buttonId * 10 + 1);
    CreateCardButton(hwndChild, "Unlock USB", 280, 90, 185, 115, buttonId * 10 + 2);
    ShowWindow(hwndChild, SW_SHOWNORMAL);
    UpdateWindow(hwndChild);
}

LRESULT CALLBACK ChildWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case 21:
            LockInput(hwnd);
            break;
        case 22:
            UnlockInput(hwnd);
            break;
        case 23:
            HideInput(hwnd);
            break;
        case 24:
            UnhideInput(hwnd);
            break;
        case 14:
            ChangeFolderIcon(hwnd);
            break;
        case 15:
            RestoreFolderIcon(hwnd);
            break;
        case 106:
            SetReadOnlyRecursive(hwnd, true);
            break;
        case 108:
            SetReadOnlyRecursive(hwnd, false);
            break;
        case 501:
            OpenTextFile(hwnd, "ActivityHistory.txt");
            break;
        case 508:
            DestroyWindow(hwnd);
            break;
        }
        break;
    case WM_DRAWITEM:
        if (DrawDashboardCard((const DRAWITEMSTRUCT*)lp)) return TRUE;
        break;
    default:
        return DefWindowProcA(hwnd, msg, wp, lp);
    }
    return 0;
}

LRESULT CALLBACK USB_childWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case 11:
        case 41:
            UsbLockInput(hwnd);
            break;
        case 12:
        case 42:
            UsbInput(hwnd);
            break;
        }
        break;
    case WM_DRAWITEM:
        if (DrawDashboardCard((const DRAWITEMSTRUCT*)lp)) return TRUE;
        break;
    default:
        return DefWindowProcA(hwnd, msg, wp, lp);
    }
    return 0;
}

void LockInput(HWND parent) {
    HWND hwnd = CreateWindowExA(WS_EX_CLIENTEDGE, g_szLockInputClassName, "Lock Folder",
                                WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 760, 320,
                                parent, NULL, GetModuleHandleA(NULL), NULL);
    ShowWindow(hwnd, SW_SHOWNORMAL);
    UpdateWindow(hwnd);
}

void UnlockInput(HWND parent) {
    HWND hwnd = CreateWindowExA(WS_EX_CLIENTEDGE, g_szUnlockInputClassName, "Unlock Folder",
                                WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 760, 300,
                                parent, NULL, GetModuleHandleA(NULL), NULL);
    ShowWindow(hwnd, SW_SHOWNORMAL);
    UpdateWindow(hwnd);
}

void HideInput(HWND parent) {
    HWND hwnd = CreateWindowExA(WS_EX_CLIENTEDGE, g_szHideInputClassName, "Hide Folder",
                                WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 760, 320,
                                parent, NULL, GetModuleHandleA(NULL), NULL);
    ShowWindow(hwnd, SW_SHOWNORMAL);
    UpdateWindow(hwnd);
}

void UnhideInput(HWND parent) {
    HWND hwnd = CreateWindowExA(WS_EX_CLIENTEDGE, g_szUnhideInputClassName, "Unhide Folder",
                                WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 760, 300,
                                parent, NULL, GetModuleHandleA(NULL), NULL);
    ShowWindow(hwnd, SW_SHOWNORMAL);
    UpdateWindow(hwnd);
}

void UsbLockInput(HWND parent) {
    HWND hwnd = CreateWindowExA(WS_EX_CLIENTEDGE, g_szUSBLockInputClassName, "Lock USB",
                                WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 760, 320,
                                parent, NULL, GetModuleHandleA(NULL), NULL);
    ShowWindow(hwnd, SW_SHOWNORMAL);
    UpdateWindow(hwnd);
}

void UsbInput(HWND parent) {
    HWND hwnd = CreateWindowExA(WS_EX_CLIENTEDGE, g_szUSBInputClassName, "Unlock USB",
                                WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 760, 300,
                                parent, NULL, GetModuleHandleA(NULL), NULL);
    ShowWindow(hwnd, SW_SHOWNORMAL);
    UpdateWindow(hwnd);
}

void CreateLockControls(HWND hwnd, bool usbMode) {
    CreateLabel(hwnd, usbMode ? "USB Path::" : "Path::", 24, 32, 110, 22);
    hwndTextbox = CreateEdit(hwnd, "", 145, 32, 470, 24, ID_TEXTBOX);
    CreateButton(hwnd, "Browse", 630, 31, 95, 27, ID_BTN11);
    if (usbMode) SetPathEditToDefaultUsb(hwndTextbox);

    CreateLabel(hwnd, "Password::", 24, 88, 145, 22);
    hpassword = CreateEdit(hwnd, "", 185, 88, 280, 24, 201, true);
    CreateLabel(hwnd, "Confirm Password::", 24, 142, 155, 22);
    hcpassword = CreateEdit(hwnd, "", 185, 142, 280, 24, 202, true);
    CreateButton(hwnd, "Exit", 445, 225, 90, 34, ID_BTN2);
    CreateButton(hwnd, usbMode ? "Lock USB" : "Lock Folder", 555, 225, 130, 34, ID_BTN1);
}

void CreateUnlockControls(HWND hwnd, bool usbMode) {
    CreateLabel(hwnd, usbMode ? "USB Path::" : "Path::", 24, 32, 110, 22);
    hwndTextbox = CreateEdit(hwnd, "", 145, 32, 470, 24, ID_TEXTBOX);
    CreateButton(hwnd, "Browse", 630, 31, 95, 27, ID_BTN11);
    if (usbMode) SetPathEditToDefaultUsb(hwndTextbox);

    CreateLabel(hwnd, "Unlock Password::", 24, 112, 155, 22);
    hcpassword = CreateEdit(hwnd, "", 185, 112, 280, 24, 203, true);
    hpassword = hcpassword;
    CreateButton(hwnd, "Exit", 445, 210, 90, 34, ID_BTN2);
    CreateButton(hwnd, usbMode ? "Unlock USB" : "Unlock Folder", 555, 210, 130, 34, ID_BTN1);
}

void CreateHideControls(HWND hwnd) {
    CreateLabel(hwnd, "Path::", 24, 32, 110, 22);
    hwndTextbox = CreateEdit(hwnd, "", 145, 32, 470, 24, ID_TEXTBOX);
    CreateButton(hwnd, "Browse", 630, 31, 95, 27, ID_BTN11);

    CreateLabel(hwnd, "Hide Password::", 24, 88, 145, 22);
    hpassword = CreateEdit(hwnd, "", 185, 88, 280, 24, 301, true);
    CreateLabel(hwnd, "Confirm Password::", 24, 142, 155, 22);
    hcpassword = CreateEdit(hwnd, "", 185, 142, 280, 24, 302, true);
    CreateButton(hwnd, "Exit", 445, 225, 90, 34, ID_BTN2);
    CreateButton(hwnd, "Hide Folder", 555, 225, 130, 34, ID_BTN1);
}

void CreateUnhideControls(HWND hwnd) {
    CreateLabel(hwnd, "Path::", 24, 32, 110, 22);
    hwndTextbox = CreateEdit(hwnd, "", 145, 32, 470, 24, ID_TEXTBOX);
    CreateButton(hwnd, "Browse", 630, 31, 95, 27, ID_BTN11);

    CreateLabel(hwnd, "Unhide Password::", 24, 112, 155, 22);
    hcpassword = CreateEdit(hwnd, "", 185, 112, 280, 24, 303, true);
    hpassword = hcpassword;
    CreateButton(hwnd, "Exit", 445, 210, 90, 34, ID_BTN2);
    CreateButton(hwnd, "Unhide Folder", 555, 210, 130, 34, ID_BTN1);
}

void HandleBrowse(HWND hwnd) {
    std::string path;
    if (BrowseForFolder(hwnd, path)) {
        SetWindowTextA(hwndTextbox, path.c_str());
        SendMessageA(hwndTextbox, EM_SETSEL, 0, 0);
        SaveLastPath(path);
    }
}

LRESULT CALLBACK LockInputWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE:
        CreateLockControls(hwnd, false);
        break;
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case ID_BTN11:
            HandleBrowse(hwnd);
            break;
        case ID_BTN1:
            LockSelectedFolder(hwnd, false);
            break;
        case ID_BTN2:
            DestroyWindow(hwnd);
            break;
        }
        break;
    default:
        return DefWindowProcA(hwnd, msg, wp, lp);
    }
    return 0;
}

LRESULT CALLBACK UnlockInputWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE:
        CreateUnlockControls(hwnd, false);
        break;
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case ID_BTN11:
            HandleBrowse(hwnd);
            break;
        case ID_BTN1:
            UnlockSelectedFolder(hwnd, false);
            break;
        case ID_BTN2:
            DestroyWindow(hwnd);
            break;
        }
        break;
    default:
        return DefWindowProcA(hwnd, msg, wp, lp);
    }
    return 0;
}

LRESULT CALLBACK HideInputWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE:
        CreateHideControls(hwnd);
        break;
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case ID_BTN11:
            HandleBrowse(hwnd);
            break;
        case ID_BTN1:
            HideSelectedFolder(hwnd);
            break;
        case ID_BTN2:
            DestroyWindow(hwnd);
            break;
        }
        break;
    default:
        return DefWindowProcA(hwnd, msg, wp, lp);
    }
    return 0;
}

LRESULT CALLBACK UnhideInputWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE:
        CreateUnhideControls(hwnd);
        break;
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case ID_BTN11:
            HandleBrowse(hwnd);
            break;
        case ID_BTN1:
            UnhideSelectedFolder(hwnd);
            break;
        case ID_BTN2:
            DestroyWindow(hwnd);
            break;
        }
        break;
    default:
        return DefWindowProcA(hwnd, msg, wp, lp);
    }
    return 0;
}

LRESULT CALLBACK USBLockInputWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE:
        CreateLockControls(hwnd, true);
        break;
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case ID_BTN11:
            HandleBrowse(hwnd);
            break;
        case ID_BTN1:
            LockSelectedFolder(hwnd, true);
            break;
        case ID_BTN2:
            DestroyWindow(hwnd);
            break;
        }
        break;
    default:
        return DefWindowProcA(hwnd, msg, wp, lp);
    }
    return 0;
}

LRESULT CALLBACK USBInputWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE:
        CreateUnlockControls(hwnd, true);
        break;
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case ID_BTN11:
            HandleBrowse(hwnd);
            break;
        case ID_BTN1:
            UnlockSelectedFolder(hwnd, true);
            break;
        case ID_BTN2:
            DestroyWindow(hwnd);
            break;
        }
        break;
    default:
        return DefWindowProcA(hwnd, msg, wp, lp);
    }
    return 0;
}

void CreateLogsWindow(HWND parent) {
    HWND hwnd = CreateWindowExA(
        WS_EX_CLIENTEDGE, g_szLogsClassName, "Activity Logs & Reports",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 650, 430,
        parent, NULL, GetModuleHandleA(NULL), NULL);
    ShowWindow(hwnd, SW_SHOWNORMAL);
    UpdateWindow(hwnd);
}

void CreateAlertEmailWindow(HWND parent) {
    HWND hwnd = CreateWindowExA(
        WS_EX_CLIENTEDGE, g_szAlertEmailClassName, "Alert Email Setup",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 650, 390,
        parent, NULL, GetModuleHandleA(NULL), NULL);
    ShowWindow(hwnd, SW_SHOWNORMAL);
    UpdateWindow(hwnd);
}

LRESULT CALLBACK AlertEmailWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE:
        CreateLabel(hwnd, "Automatic Alert Email Setup", 32, 24, 320, 26);
        CreateLabel(hwnd, "Recipient Email:", 32, 74, 150, 22);
        hAlertEmail = CreateEdit(hwnd, ReadAlertEmail().c_str(), 190, 72, 395, 24, 601, false);
        CreateLabel(hwnd, "Sender Gmail:", 32, 116, 150, 22);
        hSenderEmail = CreateEdit(hwnd, ReadAlertSenderEmail().c_str(), 190, 114, 395, 24, 605, false);
        CreateLabel(hwnd, "Gmail App Password:", 32, 158, 165, 22);
        hSenderPassword = CreateEdit(hwnd, "", 190, 156, 395, 24, 606, true);
        CreateLabel(hwnd, HasSavedSenderPassword() ? "Saved password: Yes" : "Saved password: No", 190, 190, 220, 22);
        CreateLabel(hwnd, "Use Gmail App Password, not the normal Gmail password.", 190, 216, 395, 22);
        CreateCardButton(hwnd, "Save Settings", 55, 270, 165, 55, 602);
        CreateCardButton(hwnd, "Test Auto Email", 245, 270, 165, 55, 603);
        CreateCardButton(hwnd, "Close", 435, 270, 165, 55, 604);
        break;
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case 602:
            if (SaveAlertEmailSettings(hwnd, GetWindowTextString(hAlertEmail), GetWindowTextString(hSenderEmail), GetWindowTextString(hSenderPassword), true)) {
                SetWindowTextA(hSenderPassword, "");
            }
            break;
        case 603:
            if (SaveAlertEmailSettings(hwnd, GetWindowTextString(hAlertEmail), GetWindowTextString(hSenderEmail), GetWindowTextString(hSenderPassword), false)) {
                SetWindowTextA(hSenderPassword, "");
                SendConfiguredAlertEmail(hwnd, "Data Security Test Alert", "This is a test alert from Advanced Data Security Software for Windows.");
            }
            break;
        case 604:
            DestroyWindow(hwnd);
            break;
        }
        break;
    case WM_DRAWITEM:
        if (DrawDashboardCard((const DRAWITEMSTRUCT*)lp)) return TRUE;
        break;
    default:
        return DefWindowProcA(hwnd, msg, wp, lp);
    }
    return 0;
}

LRESULT CALLBACK LogsWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE:
        CreateLabel(hwnd, "Activity Logs & Reports", 32, 24, 260, 26);
        CreateCardButton(hwnd, "Activity History", 35, 70, 175, 85, 501);
        CreateCardButton(hwnd, "Lock / Unlock History", 230, 70, 175, 85, 502);
        CreateCardButton(hwnd, "USB Plugin History", 425, 70, 175, 85, 503);
        CreateCardButton(hwnd, "Program Uses History", 35, 175, 175, 85, 504);
        CreateCardButton(hwnd, "Security Alerts", 230, 175, 175, 85, 505);
        CreateCardButton(hwnd, "Email Report", 425, 175, 175, 85, 506);
        CreateCardButton(hwnd, "Clear Logs", 135, 285, 175, 70, 507);
        CreateCardButton(hwnd, "Close", 335, 285, 175, 70, 508);
        break;
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case 501:
            OpenTextFile(hwnd, "ActivityHistory.txt");
            break;
        case 502:
            OpenTextFile(hwnd, "LockUnlockHistory.txt");
            break;
        case 503:
            OpenTextFile(hwnd, "PluginHistory.txt");
            break;
        case 504:
            OpenTextFile(hwnd, "ProgramUsesHistory.txt");
            break;
        case 505:
            OpenTextFile(hwnd, "SecurityAlerts.txt");
            break;
        case 506:
            CreateEmailReport(hwnd);
            break;
        case 507:
            ClearLogs(hwnd);
            break;
        case 508:
            DestroyWindow(hwnd);
            break;
        }
        break;
    case WM_DRAWITEM:
        if (DrawDashboardCard((const DRAWITEMSTRUCT*)lp)) return TRUE;
        break;
    default:
        return DefWindowProcA(hwnd, msg, wp, lp);
    }
    return 0;
}

HMENU CreateAppMenu() {
    HMENU hMenu = CreateMenu();
    HMENU hFileMenu = CreatePopupMenu();
    HMENU hMicroMenu = CreatePopupMenu();

    AppendMenuA(hFileMenu, MF_STRING, 105, "Email Reporting");
    AppendMenuA(hFileMenu, MF_STRING, 106, "Enable Delete Protection");
    AppendMenuA(hFileMenu, MF_STRING, 108, "Disable Delete Protection");
    AppendMenuA(hFileMenu, MF_STRING, 109, "Usb Plugin History");
    AppendMenuA(hFileMenu, MF_STRING, 110, "Lock & Unlock History");
    AppendMenuA(hFileMenu, MF_STRING, 111, "Program Uses History");
    AppendMenuA(hFileMenu, MF_STRING, 112, "clear");
    AppendMenuA(hFileMenu, MF_STRING, 113, "Exit");

    AppendMenuA(hMicroMenu, MF_STRING, 102, "Micro Info");

    AppendMenuA(hMenu, MF_POPUP, (UINT_PTR)hFileMenu, "File");
    AppendMenuA(hMenu, MF_POPUP, (UINT_PTR)hMicroMenu, "Micro");
    AppendMenuA(hMenu, MF_STRING, 103, "Contact");
    AppendMenuA(hMenu, MF_STRING, 104, "About");
    return hMenu;
}
