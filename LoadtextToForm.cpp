#include <windows.h>
#include <fstream>
#include <string>
#include <sstream>



#define ID_EDIT_BOX 1
#define ID_BUTTON_CLOSE 2  // Define an ID for the Close button

// Global variables
HINSTANCE hInst;
HWND hWndEdit, hWndCloseButton;

// Function prototypes
LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
void LoadFileDataToWindow(HWND hWndEdit, const char* filename);
void ScrollToEnd(HWND hWndEdit);

// WinMain: Entry point of the application
int APIENTRY WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
	 FreeConsole(); // This will hide the console window
   
    WNDCLASSEX wcex;
    HWND hWnd;
    MSG msg;

    // Register the window class
    wcex.cbSize = sizeof(WNDCLASSEX);
    wcex.style = CS_HREDRAW | CS_VREDRAW;
    wcex.lpfnWndProc = WndProc; // Window Procedure
    wcex.cbClsExtra = 0;
    wcex.cbWndExtra = 0;
    wcex.hInstance = hInstance;
    wcex.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wcex.hCursor = LoadCursor(NULL, IDC_ARROW);
    wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wcex.lpszMenuName = NULL;
    wcex.lpszClassName = "TextFileLoaderClass";
    wcex.hIconSm = LoadIcon(NULL, IDI_APPLICATION);

    if (!RegisterClassEx(&wcex))
    {
        MessageBox(NULL, "Window class registration failed!", "Error", MB_ICONERROR);
        return 0;
    }

    // Create the main window with increased size (800x600)
    hWnd = CreateWindowEx(
        0,
        "TextFileLoaderClass",
        "Text File Loader",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 800, 600,  // Increased window size to 800x600
        NULL,
        NULL,
        hInstance,
        NULL
    );

    if (!hWnd)
    {
        MessageBox(NULL, "Window creation failed!", "Error", MB_ICONERROR);
        return 0;
    }

    // Show and update the window
    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    // Enter the message loop
    while (GetMessage(&msg, NULL, 0, 0) > 0)
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return msg.wParam;
}

// Window Procedure - Handles messages sent to the window
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
        case WM_CREATE:
        {
            // Create an Edit control to display the file content (removing ES_READONLY to allow editing)
            hWndEdit = CreateWindowEx(
                WS_EX_CLIENTEDGE,
                "EDIT", "", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_MULTILINE | ES_AUTOVSCROLL | ES_AUTOHSCROLL | WS_VSCROLL,  // Removed ES_READONLY to allow editing
                10, 10, 760, 450,  // Increased size of the EDIT control to fit in the larger window
                hWnd, (HMENU)ID_EDIT_BOX, hInst, NULL
            );
            // Load the content of a text file into the edit box
            LoadFileDataToWindow(hWndEdit, "History");

            // Create the Close button
            hWndCloseButton = CreateWindow(
                "BUTTON", "Close", WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON,
                350, 480, 100, 30,  // Positioned the Close button at a suitable location in the larger window
                hWnd, (HMENU)ID_BUTTON_CLOSE, hInst, NULL
            );
            break;
        }
        
        case WM_COMMAND:
            // Check if the Close button was clicked
            if (LOWORD(wParam) == ID_BUTTON_CLOSE)
            {
                // Close the application
                PostMessage(hWnd, WM_CLOSE, 0, 0);
            }
            break;

        case WM_DESTROY:
            PostQuitMessage(0);
            break;

        default:
            return DefWindowProc(hWnd, message, wParam, lParam);
    }

    return 0;
}

// Function to load data from a text file into the Edit control
void LoadFileDataToWindow(HWND hWndEdit, const char* filename)
{
    std::ifstream file(filename, std::ios::in | std::ios::binary);  // Open file in binary mode
    if (!file.is_open())
    {
        MessageBox(hWndEdit, "Failed to open the file.", "Error", MB_ICONERROR);
        return;
    }

    // Read the entire content of the file into a stringstream (buffer)
    std::stringstream buffer;
    buffer << file.rdbuf();  // Read file content into the buffer
    std::string fileContents = buffer.str();  // Get the file content as a string

    // Ensure that we have enough content to scroll
    if (fileContents.empty()) {
        MessageBox(hWndEdit, "File is empty.", "Info", MB_ICONINFORMATION);
    }

    // Convert the string to a wide string (UTF-16)
    int length = fileContents.length();
    wchar_t* wideStr = new wchar_t[length + 1];  // Allocate space for wide string
    mbstowcs(wideStr, fileContents.c_str(), length + 1);  // Convert multibyte string to wide string

    // Set the file content into the Edit control
    SetWindowTextW(hWndEdit, wideStr);  // Use SetWindowTextW for wide-character strings

    // Scroll to the end of the content after it's loaded
    ScrollToEnd(hWndEdit);

    // Cleanup
    delete[] wideStr;
    file.close();  // Close the file after reading
}

// Function to scroll to the end of the content in the Edit control
void ScrollToEnd(HWND hWndEdit)
{
    // Get the length of the text in the Edit control
    DWORD dwSize = GetWindowTextLength(hWndEdit);

    // Set the caret position to the end of the text
    SendMessage(hWndEdit, EM_SETSEL, dwSize, dwSize);

    // Scroll to the end by sending the EM_SCROLL message
    SendMessage(hWndEdit, EM_SCROLLCARET, 0, 0);
}

