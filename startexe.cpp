#include <iostream>
#include <windows.h>

int main() {
    // Path to the executable you want to start
    const char* executablePath = "E:\\FileSecurity123\\HureraProject_FileSecurityV2.0\\Assemble\\AR_SMTP\\bin\\atta.exe";

    // Execute the program
    UINT result = WinExec(executablePath, SW_SHOW);

    if (result >= 31) {
        std::cout << "Process started successfully!" << std::endl;
    } else {
        std::cerr << "Failed to start process. Error: " << result << std::endl;
    }

    return 0;
}

