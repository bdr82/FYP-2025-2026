#include <windows.h>
#include <iostream>
#include <string>
#include <Aclapi.h>

using namespace std;

// Function to check if the given path is a directory
bool IsDirectory(const string& path) {
    DWORD dwFileType = GetFileAttributes(path.c_str());
    return (dwFileType != INVALID_FILE_ATTRIBUTES) && (dwFileType & FILE_ATTRIBUTE_DIRECTORY);
}

// Function to enable firewall (lock the folder/file)
void EnableFirewall(const string& path) {
    // Check if path is a directory or file
    bool isDirectory = IsDirectory(path);

    // Set file/folder attribute to read-only
    if (!SetFileAttributes(path.c_str(), FILE_ATTRIBUTE_READONLY)) {
        cout << "Error setting read-only attribute." << endl;
        return;
    }

    if (isDirectory) {
        cout << "Folder is locked (firewall enabled)." << endl;
    } else {
        cout << "File is locked (firewall enabled)." << endl;
    }

    // Set file/folder permissions to deny access
    PACL pOldDACL = NULL;
    PSECURITY_DESCRIPTOR pSD = NULL;

    // Use const_cast<char*> to change the const char* to LPSTR
    if (GetNamedSecurityInfoA(const_cast<char*>(path.c_str()), SE_FILE_OBJECT, DACL_SECURITY_INFORMATION,
        NULL, NULL, &pOldDACL, NULL, &pSD) == ERROR_SUCCESS) {

        EXPLICIT_ACCESS ea;
        ZeroMemory(&ea, sizeof(EXPLICIT_ACCESS));

        // Deny delete and read access
        ea.grfAccessPermissions = DELETE | FILE_READ_DATA;  // Deny delete and read
        ea.grfAccessMode = DENY_ACCESS;  // Deny access mode
        ea.grfInheritance = NO_INHERITANCE;
        ea.Trustee.TrusteeForm = TRUSTEE_IS_NAME;
        ea.Trustee.ptstrName = (LPTSTR)"Everyone";  // Deny for Everyone

        PACL pNewDACL = NULL;
        if (SetEntriesInAclA(1, &ea, pOldDACL, &pNewDACL) == ERROR_SUCCESS) {
            if (SetNamedSecurityInfoA(const_cast<char*>(path.c_str()), SE_FILE_OBJECT,
                DACL_SECURITY_INFORMATION, NULL, NULL, pNewDACL, NULL) == ERROR_SUCCESS) {
                cout << "Firewall enabled (permissions locked)." << endl;
                return;
            }
        }
    }

    cout << "Failed to enable firewall (lock permissions)." << endl;
}

// Function to disable firewall (unlock the folder/file)
void DisableFirewall(const string& path) {
    // Check if path is a directory or file
    bool isDirectory = IsDirectory(path);

    // Remove read-only attribute
    if (!SetFileAttributes(path.c_str(), FILE_ATTRIBUTE_NORMAL)) {
        cout << "Error removing read-only attribute." << endl;
        return;
    }

    // Reset permissions to allow full access
    // We need to reset the DACL so the file/folder becomes accessible again.
    EXPLICIT_ACCESS ea;
    ZeroMemory(&ea, sizeof(EXPLICIT_ACCESS));

    // Grant full access permissions
    ea.grfAccessPermissions = FILE_ALL_ACCESS;
    ea.grfAccessMode = GRANT_ACCESS;
    ea.grfInheritance = NO_INHERITANCE;
    ea.Trustee.TrusteeForm = TRUSTEE_IS_NAME;
    ea.Trustee.ptstrName = (LPTSTR)"Everyone";  // Grant for Everyone

    PACL pOldDACL = NULL;
    PSECURITY_DESCRIPTOR pSD = NULL;

    // Get the current DACL
    if (GetNamedSecurityInfoA(const_cast<char*>(path.c_str()), SE_FILE_OBJECT, DACL_SECURITY_INFORMATION,
        NULL, NULL, &pOldDACL, NULL, &pSD) == ERROR_SUCCESS) {

        PACL pNewDACL = NULL;
        // Modify the ACL to grant access
        if (SetEntriesInAclA(1, &ea, pOldDACL, &pNewDACL) == ERROR_SUCCESS) {
            // Apply the modified ACL to the file/folder
            if (SetNamedSecurityInfoA(const_cast<char*>(path.c_str()), SE_FILE_OBJECT,
                DACL_SECURITY_INFORMATION, NULL, NULL, pNewDACL, NULL) == ERROR_SUCCESS) {
                cout << "Firewall disabled (permissions reset)." << endl;
                return;
            }
        }
    }

    cout << "Failed to disable firewall (unlock permissions)." << endl;
}

int main() {
    string path;
    int choice;

    cout << "Enter the full path to the file/folder (e.g., C:\\Assemble\\history.txt): ";
    getline(cin, path);

    cout << "Choose an option: \n1. Enable Firewall (Lock Folder/File)\n2. Disable Firewall (Unlock Folder/File)\n";
    cin >> choice;

    if (choice == 1) {
        EnableFirewall(path);
    } else if (choice == 2) {
        DisableFirewall(path);
    } else {
        cout << "Invalid choice." << endl;
    }

    return 0;
}

