#include <iostream>
#include <fstream>
#include <windows.h>
#include <string>
#include <ctime>

void logActivity(const std::string& message) {
    // Open the log file in append mode to add to the end of the file
    std::ofstream logFile("activity_log.txt", std::ios::app);
    
    if (!logFile.is_open()) {
        std::cerr << "Error opening log file!" << std::endl;
        return;
    }

    // Get current time for timestamp
    std::time_t now = std::time(NULL); // Use NULL instead of nullptr
    char timestamp[100];
    std::strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", std::localtime(&now));

    // Write the timestamp and the message to the log file
    logFile << "[" << timestamp << "] " << message << std::endl;

    // Close the file after writing
    logFile.close();
}

bool isFileOpenedRecently(const std::string& filePath) {
    WIN32_FILE_ATTRIBUTE_DATA fileInfo;
    if (GetFileAttributesEx(filePath.c_str(), GetFileExInfoStandard, &fileInfo)) {
        // Convert FILETIME to SYSTEMTIME
        FILETIME fileTime = fileInfo.ftLastAccessTime;
        SYSTEMTIME sysTime;
        FileTimeToSystemTime(&fileTime, &sysTime);

        SYSTEMTIME currentTime;
        GetSystemTime(&currentTime);

        // Compare times (can adjust the threshold as needed)
        if (sysTime.wYear == currentTime.wYear && 
            sysTime.wMonth == currentTime.wMonth && 
            sysTime.wDay == currentTime.wDay && 
            sysTime.wHour == currentTime.wHour && 
            sysTime.wMinute == currentTime.wMinute) {
            return true;
        }
    }
    return false;
}

int main() {
    std::string filePath = "test.cpp";

    if (isFileOpenedRecently(filePath)) {

        logActivity("The file has been opened recently.");

    } else {

        logActivity("The file has not been opened recently.");
    }

    return 0;
}
