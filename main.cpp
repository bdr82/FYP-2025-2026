#include <windows.h>
#include <string>

const char g_szClassName[] = "MainWindowClass";
const char g_szChildClassName[] = "ChildWindowClass";
const char g_szInputClassName[] = "InputWindowClass";

// Forward declarations of window functions
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
LRESULT CALLBACK ChildWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
LRESULT CALLBACK InputWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);

HWND hwndChildButton1, hwndChildButton2;
HWND hwndInputBox1, hwndInputBox2;

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    // Register main window class
    WNDCLASS wc = {};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = g_szClassName;
    RegisterClass(&wc);

    // Register child window class
    WNDCLASS wcChild = {};
    wcChild.lpfnWndProc = ChildWndProc;
    wcChild.hInstance = hInstance;
    wcChild.lpszClassName = g_szChildClassName;
    RegisterClass(&wcChild);

    // Register input window class
    WNDCLASS wcInput = {};
    wcInput.lpfnWndProc = InputWndProc;
    wcInput.hInstance = hInstance;
    wcInput.lpszClassName = g_szInputClassName;
    RegisterClass(&wcInput);

    // Create the main window
    HWND hwnd = CreateWindowEx(
        0, g_szClassName, "Main Window", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 400, 300, NULL, NULL, hInstance, NULL);

    if (hwnd == NULL) {
        return 0;
    }

    // Show the main window
    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    // Main message loop
    MSG msg = {};
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return msg.wParam;
}

// Main Window Procedure
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_CREATE: {
            // Create buttons in the main window
            CreateWindow("BUTTON", "Open Child Window 1", WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON,
                         50, 50, 200, 40, hwnd, (HMENU) 1, ((LPCREATESTRUCT)lp)->hInstance, NULL);
            CreateWindow("BUTTON", "Open Child Window 2", WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON,
                         50, 100, 200, 40, hwnd, (HMENU) 2, ((LPCREATESTRUCT)lp)->hInstance, NULL);
            break;
        }

        case WM_COMMAND: {
            if (LOWORD(wp) == 1) {
                // Open child window 1
                HWND hwndChild = CreateWindowEx(
                    0, g_szChildClassName, "Child Window 1", WS_OVERLAPPEDWINDOW,
                    CW_USEDEFAULT, CW_USEDEFAULT, 400, 300, NULL, NULL, ((LPCREATESTRUCT)lp)->hInstance, NULL);
                ShowWindow(hwndChild, SW_SHOWNORMAL);
                UpdateWindow(hwndChild);
            } else if (LOWORD(wp) == 2) {
                // Open child window 2
                HWND hwndChild = CreateWindowEx(
                    0, g_szChildClassName, "Child Window 2", WS_OVERLAPPEDWINDOW,
                    CW_USEDEFAULT, CW_USEDEFAULT, 400, 300, NULL, NULL, ((LPCREATESTRUCT)lp)->hInstance, NULL);
                ShowWindow(hwndChild, SW_SHOWNORMAL);
                UpdateWindow(hwndChild);
            }
            break;
        }

        case WM_DESTROY:
            PostQuitMessage(0);
            break;

        default:
            return DefWindowProc(hwnd, msg, wp, lp);
    }
    return 0;
}

// Child Window Procedure
LRESULT CALLBACK ChildWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_CREATE: {
            // Create buttons in the child window
            CreateWindow("BUTTON", "Open Input Window 1", WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON,
                         50, 50, 200, 40, hwnd, (HMENU) 1, ((LPCREATESTRUCT)lp)->hInstance, NULL);
            CreateWindow("BUTTON", "Open Input Window 2", WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON,
                         50, 100, 200, 40, hwnd, (HMENU) 2, ((LPCREATESTRUCT)lp)->hInstance, NULL);
            break;
        }

        case WM_COMMAND: {
            if (LOWORD(wp) == 1 || LOWORD(wp) == 2) {
                // Open input window with 2 textboxes
                HWND hwndInput = CreateWindowEx(
                    0, g_szInputClassName, "Input Window", WS_OVERLAPPEDWINDOW,
                    CW_USEDEFAULT, CW_USEDEFAULT, 400, 300, NULL, NULL, ((LPCREATESTRUCT)lp)->hInstance, NULL);
                ShowWindow(hwndInput, SW_SHOWNORMAL);
                UpdateWindow(hwndInput);
            }
            break;
        }

        case WM_DESTROY:
            PostQuitMessage(0);
            break;

        default:
            return DefWindowProc(hwnd, msg, wp, lp);
    }
    return 0;
}

// Input Window Procedure (with input boxes)
LRESULT CALLBACK InputWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_CREATE: {
            // Create two input textboxes
            hwndInputBox1 = CreateWindow("EDIT", "", WS_CHILD | WS_VISIBLE | WS_BORDER,
                                         50, 50, 200, 25, hwnd, NULL, ((LPCREATESTRUCT)lp)->hInstance, NULL);
            hwndInputBox2 = CreateWindow("EDIT", "", WS_CHILD | WS_VISIBLE | WS_BORDER,
                                         50, 100, 200, 25, hwnd, NULL, ((LPCREATESTRUCT)lp)->hInstance, NULL);
            break;
        }

        case WM_DESTROY:
            PostQuitMessage(0);
            break;

        default:
            return DefWindowProc(hwnd, msg, wp, lp);
    }
    return 0;
}

