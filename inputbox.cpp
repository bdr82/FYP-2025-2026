#include <windows.h>
#include <string>

// Global variables for controls
HWND hEdit1, hEdit2, hButtonSubmit, hButtonClear;

// Window Procedure
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg)
    {
    case WM_CREATE:
        // Create the first input box
        hEdit1 = CreateWindowEx(0, "EDIT", "",
            WS_CHILD | WS_VISIBLE | WS_BORDER,
            50, 50, 200, 25,
            hwnd, (HMENU)1, GetModuleHandle(NULL), NULL);

        // Create the second input box
        hEdit2 = CreateWindowEx(0, "EDIT", "",
            WS_CHILD | WS_VISIBLE | WS_BORDER,
            50, 100, 200, 25,
            hwnd, (HMENU)2, GetModuleHandle(NULL), NULL);

        // Create the Submit button
        hButtonSubmit = CreateWindow("BUTTON", "Submit",
            WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON,
            50, 150, 75, 30,
            hwnd, (HMENU)3, GetModuleHandle(NULL), NULL);

        // Create the Clear button
        hButtonClear = CreateWindow("BUTTON", "Clear",
            WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON,
            175, 150, 75, 30,
            hwnd, (HMENU)4, GetModuleHandle(NULL), NULL);
        break;

    case WM_COMMAND:
        // Handle button clicks
        if (LOWORD(wp) == 3) // Submit button
        {
            char text1[256], text2[256];
            GetWindowText(hEdit1, text1, 256);
            GetWindowText(hEdit2, text2, 256);
            MessageBox(hwnd, std::string("Input 1: " + std::string(text1) + "\nInput 2: " + std::string(text2)).c_str(), "Submitted Data", MB_OK);
        }
        else if (LOWORD(wp) == 4) // Clear button
        {
            SetWindowText(hEdit1, "");
            SetWindowText(hEdit2, "");
        }
        break;

    case WM_DESTROY:
        PostQuitMessage(0);
        break;

    default:
        return DefWindowProc(hwnd, msg, wp, lp);
    }
    return 0;
}

// WinMain function - entry point of the application
int APIENTRY WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    WNDCLASS wc = {0};
    wc.lpfnWndProc = WndProc;      // Window procedure
    wc.hInstance = hInstance;
    wc.lpszClassName = "MyWin32App";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);

    if (!RegisterClass(&wc))
    {
        MessageBox(NULL, "Window Class Registration Failed!", "Error", MB_ICONEXCLAMATION | MB_OK);
        return 0;
    }

    // Create the window
    HWND hwnd = CreateWindowEx(0, "MyWin32App", "Win32 Form with Input Boxes and Buttons",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 300, 250,
        NULL, NULL, hInstance, NULL);

    if (!hwnd)
    {
        MessageBox(NULL, "Window Creation Failed!", "Error", MB_ICONEXCLAMATION | MB_OK);
        return 0;
    }

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    // Message loop
    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return (int)msg.wParam;
}

