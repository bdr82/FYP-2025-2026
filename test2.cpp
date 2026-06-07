#include <iostream>
#include <fstream>
#include <string>
#include <windows.h>

using namespace std;

void showMessage(const string& message, const string& title) {
    MessageBox(NULL, message.c_str(), title.c_str(), MB_ICONINFORMATION | MB_OK);
}

// Function to delete a non-empty directory recursively
bool deleteDirectoryRecursively(const string& dirPath) {
    string searchPath = dirPath + "\\*";
    WIN32_FIND_DATA findData;
    HANDLE hFind = FindFirstFile(searchPath.c_str(), &findData);

    if (hFind == INVALID_HANDLE_VALUE) {
        return false; // Could not open directory
    }

    do {
        const string fileOrDir = dirPath + "\\" + findData.cFileName;
        
        if (findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            // Skip . and .. directories
            if (strcmp(findData.cFileName, ".") != 0 && strcmp(findData.cFileName, "..") != 0) {
                // Recursively delete subdirectories
                if (!deleteDirectoryRecursively(fileOrDir)) {
                    FindClose(hFind);
                    return false;
                }
            }
        } else {
            // Delete file
            if (!DeleteFile(fileOrDir.c_str())) {
                FindClose(hFind);
                return false;
            }
        }
    } while (FindNextFile(hFind, &findData));

    FindClose(hFind);

    // Now that all contents are deleted, remove the empty directory
    return RemoveDirectory(dirPath.c_str());
}

// Function to delete the Enc folder or file
void deleteFileOrFolder(const string& path) {
    DWORD dwAttrib = GetFileAttributes(path.c_str());

    if (dwAttrib == INVALID_FILE_ATTRIBUTES) {
        cout << "Error: File or folder not found at: " << path << endl;
        return;
    }

    if (dwAttrib & FILE_ATTRIBUTE_DIRECTORY) {
        // If it's a directory, call deleteDirectoryRecursively
        if (deleteDirectoryRecursively(path)) {
            cout << "Folder deleted successfully: " << path << endl;
        } else {
            cout << "Failed to delete folder: " << path << endl;
        }
    } else {
        // If it's a file, delete it
        if (DeleteFile(path.c_str())) {
            cout << "File deleted successfully: " << path << endl;
        } else {
            cout << "Failed to delete file: " << path << endl;
        }
    }
}

int main() {
    string path;
    ifstream file("Pathe6");

    if (file.is_open()) {
        getline(file, path);
        file.close();
    } else {
        cout << "Unable to open file Pathe6" << endl;
        return 1;
    }

    // Ensure the path ends with a backslash (for Windows paths)
    if (path[path.length() - 1] != '\\') {
        path += '\\';
    }

    string encPath = path + "Enc";  // Enc folder or file

    // Delete the Enc folder or file if it exists
    deleteFileOrFolder(encPath);

    return 0;
}

