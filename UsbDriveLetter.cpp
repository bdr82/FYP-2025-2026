#include <windows.h>
#include <iostream>
#include <fstream>

using namespace std;

void detectUSBDrive() {
    char drive[4] = "A:\\";
    ofstream outFile("usb_drives.txt", ios::app); // Open file for appending

    if (!outFile) {
        cout << "Error opening file!" << endl;
        return;
    }

    cout << "Monitoring for USB Drive Insertion...\n";

    while (true) {
        // Loop through all possible drive letters (A to Z)
        for (char letter = 'A'; letter <= 'Z'; ++letter) {
            drive[0] = letter; // Change the drive letter in the string

            // Check if the drive is a removable drive (USB drive)
            if (GetDriveType(drive) == DRIVE_REMOVABLE) {
                cout << "USB Drive detected at: " << drive << endl;

                // Store the detected USB drive path into the file
                outFile << "USB Drive detected at: " << drive << endl;
                exit(1);
            }
        }

        // Wait for 2 seconds before checking again
        Sleep(2000); // 2000 ms = 2 seconds
    }

    outFile.close();  // Close the file after the program ends
}

int main() {
    detectUSBDrive();  // Call the detectUSBDrive function
    return 0;
}

