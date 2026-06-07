#include <iostream>
#include <fstream>
#include <string>
#include <ctime>

int main() {
    // Define the string you want to store in the file
    std::string text = "This is the string that I want to store in the file with timestamp.";

    // Get current date and time
    std::time_t now = std::time(NULL);  // Use NULL instead of nullptr
    char timestamp[100];
    std::strftime(timestamp, sizeof(timestamp), "Dated:: %Y-%m-%d and Time:: %H:%M:%S", std::localtime(&now));

    // Open the file in append mode (this ensures new text is added, not replaced)
    std::ofstream outFile("output.txt", std::ios::app); // Open in append mode

    // Check if the file was successfully opened
    if (outFile.is_open()) {
        // Write the timestamp and the string to the file
        outFile << "[" << timestamp << "] " << text << std::endl;

        // Close the file after writing
        outFile.close();

        std::cout << "String with timestamp has been appended to the file successfully." << std::endl;
    } else {
        std::cerr << "Error opening the file!" << std::endl;
    }

    return 0;
}

