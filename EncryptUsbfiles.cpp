#include <iostream>
#include <fstream>
#include <string>
#include <windows.h>

using namespace std;

void encryptUSBFiles() {
    string path;
    ifstream file("Pathe6");

    if (file.is_open()) {
        getline(file, path);
        file.close();
    } else {
        cout << "Unable to open file Pathe6" << endl;
        return;
    }

    // Check if the folder "Enc" exists
    string encPath = path + "\\Enc";
    if (GetFileAttributes(encPath.c_str()) != INVALID_FILE_ATTRIBUTES) {
        // Folder exists, show already encrypted message
        MessageBox(NULL, "USB Files are already Encrypted", "Error..!", MB_ICONINFORMATION | MB_OK);
        return;
    }

    // Call the external encryption tool (crypt.exe)
    string command = "crypt.exe -d -p 12345 -R " + path;
    system(command.c_str());

    // Create the Enc folder
    if (CreateDirectory(encPath.c_str(), NULL)) {
        // Hide and set system attribute for Enc folder
        SetFileAttributes(encPath.c_str(), FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM);
    }

    // Create the Encmsg.vbs file with the encryption success message
    ofstream vbsFile("Encmsg.vbs");
    if (vbsFile.is_open()) {
        vbsFile << "x=msgbox(\"Files Encrypted and Locked Successfully\",64,\"Success\")" << endl;
        vbsFile.close();
        system("start Encmsg.vbs");
    } else {
        cout << "Unable to create Encmsg.vbs" << endl;
    }

    // Clear the contents of Pathe6
    ofstream pathFile("Pathe6", ios::trunc);
    pathFile.close();
}

int main() {
    encryptUSBFiles();
    return 0;
}

