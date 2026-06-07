#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commctrl.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <shellapi.h>

#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#define IDI_INSTALLER_ICON 101
#define IDR_APP_EXE 201
#define IDR_APP_ICON 202
#define IDR_UNINSTALL_SCRIPT 203

#define IDC_BACK 1001
#define IDC_NEXT 1002
#define IDC_CANCEL 1003
#define IDC_ACCEPT 1004
#define IDC_PATH_EDIT 1005
#define IDC_BROWSE 1006
#define IDC_PROGRESS 1007
#define IDC_LAUNCH 1008

namespace fs = std::filesystem;

HINSTANCE gInstance = NULL;
HWND gMainWindow = NULL;
HWND gBackButton = NULL;
HWND gNextButton = NULL;
HWND gCancelButton = NULL;
HWND gPathEdit = NULL;
HWND gProgress = NULL;
HWND gAcceptCheck = NULL;
HWND gLaunchCheck = NULL;
HFONT gFont = NULL;
HFONT gBoldFont = NULL;
HFONT gTitleFont = NULL;
HFONT gSmallFont = NULL;
int gPage = 0;
bool gInstalled = false;
std::string gInstallDir;
std::string gInstalledExePath;
std::vector<HWND> gPageControls;

std::string EnvValue(const char* name) {
    char buffer[MAX_PATH * 4] = {};
    DWORD size = GetEnvironmentVariableA(name, buffer, sizeof(buffer));
    return size == 0 || size >= sizeof(buffer) ? "" : std::string(buffer);
}

std::wstring ToWide(const std::string& text) {
    int count = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, NULL, 0);
    if (count <= 0) {
        count = MultiByteToWideChar(CP_ACP, 0, text.c_str(), -1, NULL, 0);
        std::wstring wide(count, L'\0');
        MultiByteToWideChar(CP_ACP, 0, text.c_str(), -1, wide.data(), count);
        wide.pop_back();
        return wide;
    }
    std::wstring wide(count, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.c_str(), -1, wide.data(), count);
    wide.pop_back();
    return wide;
}

std::string KnownFolderPath(int csidl) {
    char path[MAX_PATH * 4] = {};
    if (SUCCEEDED(SHGetFolderPathA(NULL, csidl, NULL, SHGFP_TYPE_CURRENT, path))) {
        return path;
    }
    return "";
}

std::string DefaultInstallDir() {
    std::string localAppData = EnvValue("LOCALAPPDATA");
    if (localAppData.empty()) return "C:\\Advanced Data Security Software for Windows";
    return localAppData + "\\Advanced Data Security Software for Windows";
}

std::string GetWindowTextString(HWND hwnd) {
    char buffer[MAX_PATH * 4] = {};
    GetWindowTextA(hwnd, buffer, sizeof(buffer));
    return buffer;
}

bool RunHidden(const std::string& command) {
    STARTUPINFOA si = {};
    PROCESS_INFORMATION pi = {};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;

    std::vector<char> cmd(command.begin(), command.end());
    cmd.push_back('\0');
    if (!CreateProcessA(NULL, cmd.data(), NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) {
        return false;
    }

    WaitForSingleObject(pi.hProcess, 5000);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return true;
}

bool CreateShortcut(const std::string& shortcutPath,
                    const std::string& targetPath,
                    const std::string& workingDir,
                    const std::string& iconPath,
                    const std::string& description,
                    const std::string& arguments = "") {
    IShellLinkA* link = NULL;
    HRESULT hr = CoCreateInstance(CLSID_ShellLink, NULL, CLSCTX_INPROC_SERVER, IID_IShellLinkA, (void**)&link);
    if (FAILED(hr) || !link) return false;

    link->SetPath(targetPath.c_str());
    link->SetWorkingDirectory(workingDir.c_str());
    link->SetDescription(description.c_str());
    link->SetIconLocation(iconPath.c_str(), 0);
    if (!arguments.empty()) link->SetArguments(arguments.c_str());

    IPersistFile* persist = NULL;
    hr = link->QueryInterface(IID_IPersistFile, (void**)&persist);
    if (SUCCEEDED(hr) && persist) {
        std::wstring widePath = ToWide(shortcutPath);
        hr = persist->Save(widePath.c_str(), TRUE);
        persist->Release();
    }
    link->Release();
    return SUCCEEDED(hr);
}

void SetRegistryString(HKEY key, const char* name, const std::string& value) {
    RegSetValueExA(key, name, 0, REG_SZ, (const BYTE*)value.c_str(), (DWORD)value.size() + 1);
}

bool RegisterUninstallEntry(const std::string& installDir, const std::string& iconPath) {
    HKEY key = NULL;
    const char* subKey = "Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\DataSecurityApplication";
    if (RegCreateKeyExA(HKEY_CURRENT_USER, subKey, 0, NULL, 0, KEY_SET_VALUE, NULL, &key, NULL) != ERROR_SUCCESS) {
        return false;
    }

    std::string uninstall = "powershell.exe -NoProfile -ExecutionPolicy Bypass -File \"" + installDir + "\\Uninstall_DataSecurity.ps1\"";
    SetRegistryString(key, "DisplayName", "Advanced Data Security Software for Windows");
    SetRegistryString(key, "DisplayVersion", "1.0.0");
    SetRegistryString(key, "Publisher", "Badar Uz Zaman");
    SetRegistryString(key, "InstallLocation", installDir);
    SetRegistryString(key, "DisplayIcon", iconPath);
    SetRegistryString(key, "UninstallString", uninstall);
    RegCloseKey(key);
    return true;
}

bool WriteResourceFile(int resourceId, const std::string& to, std::string& error) {
    HRSRC resource = FindResourceA(NULL, MAKEINTRESOURCEA(resourceId), RT_RCDATA);
    if (!resource) {
        error = "Installer resource was not found.";
        return false;
    }

    HGLOBAL handle = LoadResource(NULL, resource);
    DWORD size = SizeofResource(NULL, resource);
    const void* data = LockResource(handle);
    if (!handle || !data || size == 0) {
        error = "Installer resource could not be opened.";
        return false;
    }

    std::ofstream out(to, std::ios::binary | std::ios::trunc);
    if (!out) {
        error = "Could not write: " + to;
        return false;
    }

    out.write((const char*)data, size);
    return out.good();
}

bool WriteRunFile(const std::string& installDir) {
    std::ofstream out(installDir + "\\Run_DataSecurity.bat", std::ios::trunc);
    if (!out) return false;
    out << "@echo off\n";
    out << "cd /d \"%~dp0\"\n";
    out << "start \"\" \"%~dp0DataSecurity.exe\"\n";
    return true;
}

bool InstallerResourcesReady() {
    return FindResourceA(NULL, MAKEINTRESOURCEA(IDR_APP_EXE), RT_RCDATA) &&
           FindResourceA(NULL, MAKEINTRESOURCEA(IDR_APP_ICON), RT_RCDATA) &&
           FindResourceA(NULL, MAKEINTRESOURCEA(IDR_UNINSTALL_SCRIPT), RT_RCDATA);
}

void SetControlFont(HWND hwnd, HFONT font = NULL) {
    SendMessageA(hwnd, WM_SETFONT, (WPARAM)(font ? font : gFont), TRUE);
}

HWND AddControl(const char* cls, const char* text, DWORD style, int x, int y, int w, int h, int id = 0, DWORD exStyle = 0) {
    HWND hwnd = CreateWindowExA(exStyle, cls, text, WS_CHILD | WS_VISIBLE | style,
                                x, y, w, h, gMainWindow ? gMainWindow : GetActiveWindow(), (HMENU)(INT_PTR)id, gInstance, NULL);
    SetControlFont(hwnd);
    gPageControls.push_back(hwnd);
    return hwnd;
}

HWND AddLabel(const char* text, int x, int y, int w, int h, HFONT font = NULL) {
    HWND hwnd = AddControl("STATIC", text, SS_LEFT, x, y, w, h);
    SetControlFont(hwnd, font);
    return hwnd;
}

HWND AddEdit(const char* text, int x, int y, int w, int h, int id) {
    return AddControl("EDIT", text, WS_BORDER | ES_AUTOHSCROLL, x, y, w, h, id, WS_EX_CLIENTEDGE);
}

HWND AddButton(const char* text, int x, int y, int w, int h, int id) {
    return AddControl("BUTTON", text, BS_PUSHBUTTON, x, y, w, h, id);
}

void ClearPage() {
    for (HWND hwnd : gPageControls) {
        DestroyWindow(hwnd);
    }
    gPageControls.clear();
    gPathEdit = NULL;
    gProgress = NULL;
    gAcceptCheck = NULL;
    gLaunchCheck = NULL;
}

void SetNavButtons() {
    EnableWindow(gBackButton, gPage > 0 && gPage < 4);
    EnableWindow(gCancelButton, gPage < 4);

    if (gPage == 2) {
        SetWindowTextA(gNextButton, "Install");
    } else if (gPage == 3) {
        SetWindowTextA(gNextButton, "Next >");
        EnableWindow(gNextButton, FALSE);
        return;
    } else if (gPage == 4) {
        SetWindowTextA(gNextButton, "Finish");
    } else {
        SetWindowTextA(gNextButton, "Next >");
    }

    if (gPage == 1) {
        bool accepted = gAcceptCheck && SendMessageA(gAcceptCheck, BM_GETCHECK, 0, 0) == BST_CHECKED;
        EnableWindow(gNextButton, accepted);
    } else {
        EnableWindow(gNextButton, TRUE);
    }
}

void DrawInstallerFrame(HWND hwnd) {
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hwnd, &ps);
    RECT client;
    GetClientRect(hwnd, &client);

    HBRUSH white = CreateSolidBrush(RGB(255, 255, 255));
    FillRect(hdc, &client, white);
    DeleteObject(white);

    RECT side = {0, 0, 165, client.bottom - 70};
    HBRUSH blue = CreateSolidBrush(RGB(26, 115, 217));
    FillRect(hdc, &side, blue);
    DeleteObject(blue);

    HICON icon = (HICON)LoadImageA(gInstance, MAKEINTRESOURCEA(IDI_INSTALLER_ICON), IMAGE_ICON, 76, 76, LR_DEFAULTCOLOR);
    if (icon) {
        DrawIconEx(hdc, 44, 50, icon, 76, 76, 0, NULL, DI_NORMAL);
        DestroyIcon(icon);
    }

    HFONT oldFont = (HFONT)SelectObject(hdc, gBoldFont);
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, RGB(255, 255, 255));
    RECT sideText = {20, 150, 145, 240};
    DrawTextA(hdc, "Data Security\nSetup", -1, &sideText, DT_CENTER | DT_WORDBREAK);
    SelectObject(hdc, oldFont);

    RECT bottom = {0, client.bottom - 70, client.right, client.bottom};
    HBRUSH bottomBrush = CreateSolidBrush(RGB(246, 248, 251));
    FillRect(hdc, &bottom, bottomBrush);
    DeleteObject(bottomBrush);

    HPEN line = CreatePen(PS_SOLID, 1, RGB(220, 226, 235));
    HPEN oldPen = (HPEN)SelectObject(hdc, line);
    MoveToEx(hdc, 0, client.bottom - 70, NULL);
    LineTo(hdc, client.right, client.bottom - 70);
    SelectObject(hdc, oldPen);
    DeleteObject(line);

    EndPaint(hwnd, &ps);
}

void ShowPage(int page);

std::string BrowseInstallFolder(HWND owner, const std::string& current) {
    BROWSEINFOA bi = {};
    bi.hwndOwner = owner;
    bi.lpszTitle = "Select installation folder";
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;

    LPITEMIDLIST pidl = SHBrowseForFolderA(&bi);
    if (!pidl) return current;

    char path[MAX_PATH * 4] = {};
    bool ok = SHGetPathFromIDListA(pidl, path) != 0;
    CoTaskMemFree(pidl);
    return ok ? std::string(path) : current;
}

void SetProgress(int value, const char* message) {
    if (gProgress) {
        SendMessageA(gProgress, PBM_SETPOS, value, 0);
    }
    if (!gPageControls.empty()) {
        HWND status = gPageControls.back();
        SetWindowTextA(status, message);
    }
    UpdateWindow(gMainWindow);

    MSG msg;
    while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    Sleep(220);
}

bool PerformInstall(const std::string& installDir, std::string& error) {
    std::string desktopDir = KnownFolderPath(CSIDL_DESKTOPDIRECTORY);
    std::string programsDir = KnownFolderPath(CSIDL_PROGRAMS);
    std::string startMenuDir = programsDir + "\\Advanced Data Security Software for Windows";

    SetProgress(10, "Preparing installation folder...");
    try {
        fs::create_directories(installDir);
        if (!programsDir.empty()) fs::create_directories(startMenuDir);
    } catch (...) {
        error = "Install folders could not be created.";
        return false;
    }

    SetProgress(25, "Closing old running copy if needed...");
    RunHidden("taskkill /IM DataSecurity.exe /F");

    SetProgress(45, "Copying application files...");
    if (!WriteResourceFile(IDR_APP_EXE, installDir + "\\DataSecurity.exe", error) ||
        !WriteResourceFile(IDR_APP_ICON, installDir + "\\DataSecurity.ico", error) ||
        !WriteResourceFile(IDR_UNINSTALL_SCRIPT, installDir + "\\Uninstall_DataSecurity.ps1", error)) {
        return false;
    }
    WriteRunFile(installDir);

    std::string exePath = installDir + "\\DataSecurity.exe";
    std::string iconPath = installDir + "\\DataSecurity.ico";

    SetProgress(65, "Creating desktop and Start Menu shortcuts...");
    if (!desktopDir.empty()) {
        CreateShortcut(desktopDir + "\\Advanced Data Security Software for Windows.lnk", exePath, installDir, iconPath,
                       "Advanced Data Security Software for Windows");
    }
    if (!programsDir.empty()) {
        CreateShortcut(startMenuDir + "\\Advanced Data Security Software for Windows.lnk", exePath, installDir, iconPath,
                       "Advanced Data Security Software for Windows");
        CreateShortcut(startMenuDir + "\\Uninstall Advanced Data Security Software.lnk",
                       "powershell.exe", installDir, iconPath,
                       "Uninstall Advanced Data Security Software for Windows",
                       "-NoProfile -ExecutionPolicy Bypass -File \"" + installDir + "\\Uninstall_DataSecurity.ps1\"");
    }

    SetProgress(85, "Registering uninstall information...");
    RegisterUninstallEntry(installDir, iconPath);

    gInstalledExePath = exePath;
    SetProgress(100, "Installation completed successfully.");
    return true;
}

void ShowWelcomePage() {
    AddLabel("Welcome to the Data Security Setup Wizard", 195, 42, 455, 55, gTitleFont);
    AddLabel("Advanced Data Security Software for Windows", 195, 118, 430, 32, gBoldFont);
    AddLabel("Developed by Badar Uz Zaman.", 195, 154, 430, 30);
    AddLabel("This setup wizard will install the software on your computer.", 195, 198, 430, 36);
    AddLabel("It will create a desktop shortcut and Start Menu shortcut after installation.", 195, 246, 430, 45);
    AddLabel("Click Next to continue.", 195, 300, 430, 35, gBoldFont);
}

void ShowLicensePage() {
    AddLabel("License Agreement", 195, 42, 455, 38, gTitleFont);
    AddLabel("Please read the following agreement before continuing.", 195, 86, 430, 24);

    const char* terms =
        "Advanced Data Security Software for Windows\r\n\r\n"
        "Developer: Badar Uz Zaman\r\n"
        "Supervisor: Dr. Zesshan Asaf\r\n\r\n"
        "This software is prepared as a Final Year Project. It provides folder security, USB security, "
        "activity logging, email alerts, and delete-protection features for Windows systems.\r\n\r\n"
        "Use this software only on your own computer or on systems where you have permission.";

    HWND edit = AddControl("EDIT", terms, WS_BORDER | ES_MULTILINE | ES_READONLY | WS_VSCROLL | ES_AUTOVSCROLL,
                           195, 120, 430, 175, 0, WS_EX_CLIENTEDGE);
    SendMessageA(edit, EM_SETSEL, 0, 0);

    gAcceptCheck = AddControl("BUTTON", "I accept the agreement", BS_AUTOCHECKBOX,
                              195, 315, 250, 25, IDC_ACCEPT);
    SendMessageA(gAcceptCheck, BM_SETCHECK, BST_UNCHECKED, 0);
}

void ShowDestinationPage() {
    AddLabel("Select Destination Location", 195, 42, 455, 38, gTitleFont);
    AddLabel("Setup will install Advanced Data Security Software for Windows into the following folder.", 195, 88, 430, 38);
    AddLabel("To continue, click Install. To choose a different folder, click Browse.", 195, 126, 430, 38);
    AddLabel("Destination Folder:", 195, 190, 220, 24, gBoldFont);
    gPathEdit = AddEdit(gInstallDir.c_str(), 195, 220, 330, 28, IDC_PATH_EDIT);
    AddButton("Browse...", 535, 219, 90, 30, IDC_BROWSE);
}

void ShowInstallingPage() {
    AddLabel("Installing", 195, 42, 455, 38, gTitleFont);
    AddLabel("Please wait while Setup installs Advanced Data Security Software for Windows.", 195, 90, 430, 30);
    gProgress = AddControl(PROGRESS_CLASSA, "", 0, 195, 150, 430, 28, IDC_PROGRESS);
    SendMessageA(gProgress, PBM_SETRANGE, 0, MAKELPARAM(0, 100));
    AddLabel("Starting installation...", 195, 195, 430, 28);
}

void ShowFinishPage() {
    AddLabel("Completing the Data Security Setup Wizard", 195, 42, 455, 55, gTitleFont);
    AddLabel("Advanced Data Security Software for Windows has been successfully installed.", 195, 115, 430, 45);
    AddLabel("A desktop shortcut has been created. You can also open the app from the Start Menu.", 195, 160, 430, 50);
    gLaunchCheck = AddControl("BUTTON", "Launch Advanced Data Security Software", BS_AUTOCHECKBOX,
                              195, 245, 300, 26, IDC_LAUNCH);
    SendMessageA(gLaunchCheck, BM_SETCHECK, BST_CHECKED, 0);
    AddLabel("Click Finish to close Setup.", 195, 305, 430, 28, gBoldFont);
}

void ShowPage(int page) {
    ClearPage();
    gPage = page;
    InvalidateRect(gMainWindow, NULL, TRUE);

    if (page == 0) ShowWelcomePage();
    if (page == 1) ShowLicensePage();
    if (page == 2) ShowDestinationPage();
    if (page == 3) ShowInstallingPage();
    if (page == 4) ShowFinishPage();
    SetNavButtons();
}

void StartInstallPage() {
    gInstallDir = GetWindowTextString(gPathEdit);
    if (gInstallDir.empty()) {
        MessageBoxA(gMainWindow, "Please select an installation folder.", "Data Security Setup", MB_ICONWARNING | MB_OK);
        return;
    }

    ShowPage(3);
    std::string error;
    bool ok = PerformInstall(gInstallDir, error);
    gInstalled = ok;
    if (!ok) {
        MessageBoxA(gMainWindow, error.c_str(), "Data Security Setup", MB_ICONERROR | MB_OK);
        ShowPage(2);
        return;
    }
    ShowPage(4);
}

LRESULT CALLBACK InstallerWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE:
        gMainWindow = hwnd;
        gBackButton = CreateWindowA("BUTTON", "< Back", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                    370, 390, 82, 28, hwnd, (HMENU)IDC_BACK, gInstance, NULL);
        gNextButton = CreateWindowA("BUTTON", "Next >", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                                    462, 390, 82, 28, hwnd, (HMENU)IDC_NEXT, gInstance, NULL);
        gCancelButton = CreateWindowA("BUTTON", "Cancel", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                      554, 390, 82, 28, hwnd, (HMENU)IDC_CANCEL, gInstance, NULL);
        SetControlFont(gBackButton);
        SetControlFont(gNextButton);
        SetControlFont(gCancelButton);
        ShowPage(0);
        break;
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case IDC_BACK:
            if (gPage > 0 && gPage < 4) ShowPage(gPage - 1);
            break;
        case IDC_NEXT:
            if (gPage == 0) {
                ShowPage(1);
            } else if (gPage == 1) {
                ShowPage(2);
            } else if (gPage == 2) {
                StartInstallPage();
            } else if (gPage == 4) {
                if (gLaunchCheck && SendMessageA(gLaunchCheck, BM_GETCHECK, 0, 0) == BST_CHECKED && !gInstalledExePath.empty()) {
                    ShellExecuteA(NULL, "open", gInstalledExePath.c_str(), NULL, gInstallDir.c_str(), SW_SHOWNORMAL);
                }
                DestroyWindow(hwnd);
            }
            break;
        case IDC_CANCEL:
            if (MessageBoxA(hwnd, "Setup is not complete. Are you sure you want to exit?", "Data Security Setup",
                            MB_ICONQUESTION | MB_YESNO) == IDYES) {
                DestroyWindow(hwnd);
            }
            break;
        case IDC_ACCEPT:
            SetNavButtons();
            break;
        case IDC_BROWSE: {
            std::string selected = BrowseInstallFolder(hwnd, GetWindowTextString(gPathEdit));
            SetWindowTextA(gPathEdit, selected.c_str());
            break;
        }
        }
        break;
    case WM_PAINT:
        DrawInstallerFrame(hwnd);
        break;
    case WM_CLOSE:
        if (gPage == 4 || MessageBoxA(hwnd, "Setup is not complete. Are you sure you want to exit?", "Data Security Setup",
                                      MB_ICONQUESTION | MB_YESNO) == IDYES) {
            DestroyWindow(hwnd);
        }
        break;
    case WM_DESTROY:
        PostQuitMessage(0);
        break;
    default:
        return DefWindowProcA(hwnd, msg, wp, lp);
    }
    return 0;
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE, LPSTR cmdLine, int nCmdShow) {
    gInstance = hInstance;
    CoInitialize(NULL);

    std::string args = cmdLine ? cmdLine : "";
    if (args.find("--check") != std::string::npos) {
        bool ok = InstallerResourcesReady();
        CoUninitialize();
        return ok ? 0 : 2;
    }

    INITCOMMONCONTROLSEX icc = {};
    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_PROGRESS_CLASS;
    InitCommonControlsEx(&icc);

    gInstallDir = DefaultInstallDir();
    gFont = CreateFontA(18, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                        DEFAULT_PITCH | FF_SWISS, "Segoe UI");
    gBoldFont = CreateFontA(18, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                            DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                            DEFAULT_PITCH | FF_SWISS, "Segoe UI");
    gTitleFont = CreateFontA(25, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                             DEFAULT_PITCH | FF_SWISS, "Segoe UI");
    gSmallFont = CreateFontA(15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                             DEFAULT_PITCH | FF_SWISS, "Segoe UI");

    WNDCLASSEXA wc = {};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = InstallerWndProc;
    wc.hInstance = hInstance;
    wc.hIcon = LoadIconA(hInstance, MAKEINTRESOURCEA(IDI_INSTALLER_ICON));
    wc.hIconSm = LoadIconA(hInstance, MAKEINTRESOURCEA(IDI_INSTALLER_ICON));
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = "DataSecuritySetupWizard";
    RegisterClassExA(&wc);

    gMainWindow = CreateWindowExA(WS_EX_DLGMODALFRAME, wc.lpszClassName, "Data Security Setup Wizard",
                                  WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN,
                                  CW_USEDEFAULT, CW_USEDEFAULT, 680, 470,
                                  NULL, NULL, hInstance, NULL);
    if (!gMainWindow) {
        MessageBoxA(NULL, "Setup window could not be created.", "Data Security Setup", MB_ICONERROR | MB_OK);
        CoUninitialize();
        return 1;
    }

    ShowWindow(gMainWindow, nCmdShow);
    UpdateWindow(gMainWindow);

    MSG msg;
    while (GetMessageA(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }

    DeleteObject(gFont);
    DeleteObject(gBoldFont);
    DeleteObject(gTitleFont);
    DeleteObject(gSmallFont);
    CoUninitialize();
    return 0;
}
