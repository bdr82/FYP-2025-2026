#include <iostream>
#include <fstream>
#include <cstring>  // To use strrchr
#include <windows.h>  // For SetFileAttributes (to hide the file)

// Function to copy files from source to destination (and hide them)
void copyFilesToUSB() {
    // Paths to the files you want to copy (replace with actual paths)
    const char* sourceFiles[] = {
        "E:\\FileSecurity123\\HureraProject_FileSecurityV2.0\\Assemble\\UsbStandAlone\\CryptoEnc.exe",
        "E:\\FileSecurity123\\HureraProject_FileSecurityV2.0\\Assemble\\UsbStandAlone\\CryptoDec.exe",
        "E:\\FileSecurity123\\HureraProject_FileSecurityV2.0\\Assemble\\UsbStandAlone\\url.bat",
        "E:\\FileSecurity123\\HureraProject_FileSecurityV2.0\\Assemble\\UsbStandAlone\\UsbControl.exe",
       // "C:\\path\\to\\file5.exe"
    };

    // Path to your USB drive (replace with your USB drive letter)
    const char* usbDrive = "I:\\";  // Change to your USB drive letter

    // Iterate over the source files
    for (int i = 0; i < 4; ++i) {
        const char* sourceFile = sourceFiles[i];
        
        // Open the source file for reading in binary mode
        std::ifstream src(sourceFile, std::ios::binary);
        if (!src) {
            std::cerr << "Error: Unable to open source file: " << sourceFile << std::endl;
            continue; // Skip to next file if this one fails to open
        }

        // Find the last backslash in the source file path to extract the file name
        const char* fileName = strrchr(sourceFile, '\\') + 1;

        // Form the destination path
        char destination[1024];
        snprintf(destination, sizeof(destination), "%s%s", usbDrive, fileName);

        // Open the destination file for writing in binary mode
        std::ofstream dest(destination, std::ios::binary);
        if (!dest) {
            std::cerr << "Error: Unable to open destination file: " << destination << std::endl;
            continue; // Skip to next file if this one fails to open
        }

        // Copy the content from source to destination
        dest << src.rdbuf();

        // Hide the copied file on the USB drive by setting the "hidden" attribute
        if (SetFileAttributes(destination, FILE_ATTRIBUTE_HIDDEN)) {
            std::cout << "Successfully copied and hidden: " << sourceFile << " to " << destination << std::endl;
        } else {
            std::cerr << "Error: Unable to hide the file: " << destination << std::endl;
        }
    }
}

int main() {
    // Call the user-defined function to copy files and hide them
    copyFilesToUSB();
    
    return 0;
}

