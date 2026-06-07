#include <iostream>
#include <windows.h>
#include <shlobj.h> // For SHBrowseForFolder

int main() {
    // Function to select folder using SHBrowseForFolder
    BROWSEINFO bi = {0};
    bi.lpszTitle = "Select a Folder";
    bi.ulFlags = BIF_USENEWUI;
    LPITEMIDLIST pidl = SHBrowseForFolder(&bi);

    if (pidl != NULL) {
        // Get the folder path from the selected folder
        char path[MAX_PATH];
        if (SHGetPathFromIDList(pidl, path)) {
            std::cout << "Selected folder: " << path << std::endl;
        }
    } else {
        std::cout << "No folder selected." << std::endl;
    }

    return 0;
}

