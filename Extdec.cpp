#include <windows.h>   // For Windows API calls
#include <iostream>    // For displaying errors, if needed
#include <string>      // For working with strings

// Function to process files in a directory
void processFiles(const std::string& dirPath) {
    
    WIN32_FIND_DATA findFileData;
    HANDLE hFind = FindFirstFile((dirPath + "\\*").c_str(), &findFileData);

    if (hFind == INVALID_HANDLE_VALUE) {
        std::cerr << "Error opening directory: " << dirPath << std::endl;
        return;
    }

    do {
        const std::string fileName = findFileData.cFileName;

        // Skip "." and ".." directories
        if (fileName == "." || fileName == "..") continue;

        // Full path to the file or directory
        std::string fullPath = dirPath + "\\" + fileName;

        if (findFileData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            // Recursively process subdirectories
            processFiles(fullPath);  // Call this function recursively for directories
        } else {
            // Process file based on extension and rename it
            if (fullPath.find(".filejpg") != std::string::npos) {
                std::string newPath = fullPath.substr(0, fullPath.find(".filejpg")) + ".jpg";
                if (MoveFile(fullPath.c_str(), newPath.c_str()) == 0) {
                    std::cerr << "Error renaming file: " << fullPath << std::endl;
                }
            } else if (fullPath.find(".filejpeg") != std::string::npos) {
                std::string newPath = fullPath.substr(0, fullPath.find(".filejpeg")) + ".jpeg";
                if (MoveFile(fullPath.c_str(), newPath.c_str()) == 0) {
                    std::cerr << "Error renaming file: " << fullPath << std::endl;
                }
            } else if (fullPath.find(".filepng") != std::string::npos) {
                std::string newPath = fullPath.substr(0, fullPath.find(".filepng")) + ".png";
                if (MoveFile(fullPath.c_str(), newPath.c_str()) == 0) {
                    std::cerr << "Error renaming file: " << fullPath << std::endl;
                }
            } else if (fullPath.find(".filemp4") != std::string::npos) {
                std::string newPath = fullPath.substr(0, fullPath.find(".filemp4")) + ".mp4";
                if (MoveFile(fullPath.c_str(), newPath.c_str()) == 0) {
                    std::cerr << "Error renaming file: " << fullPath << std::endl;
                }
            }
            // Add more file types here as needed...
        }
    } while (FindNextFile(hFind, &findFileData) != 0);

    FindClose(hFind); // Close the directory handle
}

int main() {
    std::string directoryPath = "E:\\";  // Set the directory path you want to process

    // Process the directory and its subdirectories
    processFiles(directoryPath);

    return 0;
}

