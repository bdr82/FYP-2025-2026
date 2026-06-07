#include <windows.h>
#include <dbt.h>  // Include this header for device notifications
#include <iostream>
#include <fstream>
#include <ctime>

// Window procedure to handle device change events
LRESULT CALLBACK WndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    if (uMsg == WM_DEVICECHANGE) {
        if (wParam == DBT_DEVICEARRIVAL) {
            // USB device plugged in
            const char* executablePath = "E:\\FileSecurity123\\HureraProject_FileSecurityV2.0\\Assemble\\AR_SMTP\\bin\\att.exe";

            // Execute the program
            UINT result = WinExec(executablePath, SW_SHOW);

            if (result >= 31) {
                std::cout << "Process started successfully!" << std::endl;
            } else {
                std::cerr << "Failed to start process. Error: " << result << std::endl;
            }

            // Log the event in PluginHistory file
            std::string text = "USB Drive is Plugin in your System";

            std::time_t now = std::time(NULL);
            char timestamp[100];
            std::strftime(timestamp, sizeof(timestamp), "Dated:: %Y-%m-%d and Time:: %H:%M:%S", std::localtime(&now));

            std::ofstream outFile("PluginHistory", std::ios::app);
            if (outFile.is_open()) {
                outFile << "[" << timestamp << "] " << text << std::endl;
                outFile.close();
                std::cout << "String with timestamp has been appended to the file successfully." << std::endl;
            } else {
                std::cerr << "Error opening the file!" << std::endl;
            }
        }
        else if (wParam == DBT_DEVICEREMOVECOMPLETE) { // USB device removed
            const char* executablePath = "E:\\FileSecurity123\\HureraProject_FileSecurityV2.0\\Assemble\\AR_SMTP\\bin\\att1.exe";

            // Execute the program
            UINT result = WinExec(executablePath, SW_SHOW);

            if (result >= 31) {
                std::cout << "Process started successfully!" << std::endl;
            } else {
                std::cerr << "Failed to start process. Error: " << result << std::endl;
            }

            // Log the event in PluginHistory file
            std::string text = "USB Drive Has Been Removed From Your System";

            std::time_t now = std::time(NULL);
            char timestamp[100];
            std::strftime(timestamp, sizeof(timestamp), "Dated:: %Y-%m-%d and Time:: %H:%M:%S", std::localtime(&now));

            std::ofstream outFile("PluginHistory", std::ios::app);
            if (outFile.is_open()) {
                outFile << "[" << timestamp << "] " << text << std::endl;
                outFile.close();
                std::cout << "String with timestamp has been appended to the file successfully." << std::endl;
            } else {
                std::cerr << "Error opening the file!" << std::endl;
            }
        }
    }
    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

int APIENTRY WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
	 FreeConsole(); // This will hide the console window
	
    // Window class for listening to device change events
    WNDCLASS wc = {0};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = "USBDetectionClass";

    if (!RegisterClassA(&wc)) {
        std::cerr << "Window registration failed!" << std::endl;
        return 1;
    }

    // Create a hidden window
    HWND hwndWindow = CreateWindowExA(0, wc.lpszClassName, "USB Detection Window", 0, 0, 0, 0, 0, NULL, NULL, hInstance, NULL);
    if (!hwndWindow) {
        std::cerr << "Window creation failed!" << std::endl;
        return 1;
    }

    // Hide the window
    ShowWindow(hwndWindow, SW_HIDE);

    // Message loop to listen for USB device changes
    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return 0;
}

