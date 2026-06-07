#include <windows.h>
#include <iostream>
#include <string>
#include <fstream>
#include <shlobj.h> // For SHBrowseForFolder
#include <commdlg.h> // For common dialogs

const char g_szClassName[] = "myWindowClass"; // Main window class name
const char g_szChildClassName[] = "childWindowClass"; // Child window class name
const char g_szLockInputClassName[] = "LockInputWindowClass"; // Lock Input Window class name
const char g_szUnlockInputClassName[] = "UnlockInputWindowClass"; // Lock Input Window class name

// Forward declarations of window procedures

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
LRESULT CALLBACK ChildWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
LRESULT CALLBACK LockInputWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
LRESULT CALLBACK UnlockInputWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);

// Function to create a child window with 2 buttons
void CreateChildWindow(HWND parentHwnd, int buttonId);
//void CreateChildWindow1(HWND parentHwnd, int buttonId);
//HWND hwndInputBox1, hwndInputBox2;

void browse();
void UnlockInput(HWND hwnd);
void LockInput(HWND hwnd1);
void LoadFrontend(HWND);
void BrowsePath(HWND);
void LoginPanel(HWND);
HWND hwndTextbox;
HWND hpassword ,hcpassword;
#define ID_BTN11 0
#define ID_BTN1 1
#define ID_BTN2 2
#define ID_TEXTBOX 0
#define ID_TEXTBOX1 1
#define ID_TEXTBOX2 2

// Function to create the menu
HMENU CreateAppMenu();

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    // Hide the console window
    FreeConsole(); // This will hide the console window

    // Initialize the window class for the main window
    WNDCLASSEX wc;
    wc.cbSize = sizeof(WNDCLASSEX);  
    wc.style = CS_HREDRAW | CS_VREDRAW;  
    wc.lpfnWndProc = WndProc;  
    wc.cbClsExtra = 1;  
    wc.cbWndExtra = 1;  
    wc.hInstance = hInstance;  
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);  
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);  
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);  
    wc.lpszMenuName = NULL;  
    wc.lpszClassName = g_szClassName;  
    wc.hIconSm = LoadIcon(NULL, IDI_APPLICATION);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOWFRAME + 8 + 5 + 8); // Set background color
    
    if (!RegisterClassEx(&wc)) {
        MessageBox(NULL, "Window class registration failed!", "Error", MB_ICONEXCLAMATION | MB_OK);
        return 0;
    }

    // Initialize the window class for the child window
    WNDCLASSEX childWc;
    childWc.cbSize = sizeof(WNDCLASSEX);  
    childWc.style = CS_HREDRAW | CS_VREDRAW;  
    childWc.lpfnWndProc = ChildWndProc;  
    childWc.cbClsExtra = 0;  
    childWc.cbWndExtra = 0;  
    childWc.hInstance = hInstance;  
    childWc.hIcon = LoadIcon(NULL, IDI_APPLICATION);  
    childWc.hCursor = LoadCursor(NULL, IDC_ARROW);  
    childWc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);  
    childWc.lpszMenuName = NULL;  
    childWc.lpszClassName = g_szChildClassName;  
    childWc.hIconSm = LoadIcon(NULL, IDI_APPLICATION);
    childWc.hbrBackground = (HBRUSH)(COLOR_WINDOWFRAME + 8 + 5 + 8); // Set background color
     
    if (!RegisterClassEx(&childWc)) {
        MessageBox(NULL, "Child window class registration failed!", "Error", MB_ICONEXCLAMATION | MB_OK);
        return 0;
    }


//
	// Register lock Input Window class
   
       WNDCLASS wcInput1 = {};
       wcInput1.lpfnWndProc = LockInputWndProc;
       wcInput1.hInstance = hInstance;
       wcInput1.lpszClassName = g_szLockInputClassName;
       wcInput1.hbrBackground = (HBRUSH)(COLOR_WINDOWFRAME + 8 + 5 + 8); // Set background color
	   RegisterClass(&wcInput1);    

	
    //Register Unlock input Window class
       WNDCLASS wcInput = {};
       wcInput.lpfnWndProc = UnlockInputWndProc;
       wcInput.hInstance = hInstance;
       wcInput.lpszClassName = g_szUnlockInputClassName;
       wcInput.hbrBackground = (HBRUSH)(COLOR_WINDOWFRAME + 8 + 5 + 8); // Set background color
       RegisterClass(&wcInput);    
    



    // Create the main window
    HWND hwnd = CreateWindowEx(
        WS_EX_CLIENTEDGE, g_szClassName, "Main Window with Buttons", 
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 500, 300, 
        NULL, NULL, hInstance, NULL);

    if (hwnd == NULL) {
        MessageBox(NULL, "Window creation failed!", "Error", MB_ICONEXCLAMATION | MB_OK);
        return 0;
    }

    // Create and set the menu for the main window
    HMENU hMenu = CreateAppMenu();
    
	SetMenu(hwnd, hMenu);

    // Create main buttons
    CreateWindow("BUTTON", "Usb Mode", WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON,
                 40, 30, 160, 60, hwnd, (HMENU)1, (HINSTANCE)GetWindowLong(hwnd, GWLP_HINSTANCE), NULL);
                 
    CreateWindow("BUTTON", "Folder Mode", WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON,
                 270, 30, 160, 60, hwnd, (HMENU)2, (HINSTANCE)GetWindowLong(hwnd, GWLP_HINSTANCE), NULL);
                 
    CreateWindow("BUTTON", "Exit", WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON,
                 270, 140, 160, 60, hwnd, (HMENU)3, (HINSTANCE)GetWindowLong(hwnd, GWLP_HINSTANCE), NULL);
                 
    CreateWindow("BUTTON", "Usb Standalone", WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON,
                 40, 140, 160, 60, hwnd, (HMENU)4, (HINSTANCE)GetWindowLong(hwnd, GWLP_HINSTANCE), NULL);

    // Show the main window
    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    // Main message loop
    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return msg.wParam;
}

// Main window procedure
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg)
    {
    case WM_COMMAND:
        switch (LOWORD(wp))
        {
        case 1:
            break;
        case 2:
        	//Folder Mode
            CreateChildWindow(hwnd, LOWORD(wp));
            break;
        case 3:
            PostQuitMessage(0);
            break;
        case 4:
            break;
        case 101:
            PostQuitMessage(0);
            break;
        case 102:
            MessageBox(hwnd, "Micro section", "Info", MB_OK);
            break;
        case 103:
            MessageBox(hwnd, "Contact us at: ranabadarzaman1@gmail.com", "Contact", MB_OK);
            break;
        case 104:
            MessageBox(hwnd, "This is a simple Win32 application.", "About", MB_OK);
            break;
        }
        break;
    case WM_DESTROY:
        //PostQuitMessage(0);
        break;
    default:
        return DefWindowProc(hwnd, msg, wp, lp);
    }
    return 0;
}

// Function to create a child window with 2 buttons
void CreateChildWindow(HWND parentHwnd, int buttonId)
{
        HWND hwndChild = CreateWindowEx(
        WS_EX_CLIENTEDGE, g_szChildClassName, "Child Window", 
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 300, 200,
        parentHwnd, NULL, (HINSTANCE)GetWindowLong(parentHwnd, GWLP_HINSTANCE), NULL);

    CreateWindow("BUTTON", "Lock Folder", WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON,
                 25, 50, 100, 60, hwndChild, (HMENU)(buttonId * 10 + 1), 
                 (HINSTANCE)GetWindowLong(hwndChild, GWLP_HINSTANCE), NULL);
                 
    CreateWindow("BUTTON", "Unlock Folder", WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON,
                 160, 50, 100, 60, hwndChild, (HMENU)(buttonId * 10 + 2), 
                 (HINSTANCE)GetWindowLong(hwndChild, GWLP_HINSTANCE), NULL);


    ShowWindow(hwndChild, SW_SHOWNORMAL);
    UpdateWindow(hwndChild);
}

// Child window procedure
LRESULT CALLBACK ChildWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg)
    {
    case WM_COMMAND:
        switch (LOWORD(wp))
        {
        case 11:
            break;
        case 12:
            break;
        case 21:
            
            
			//LockFolder   
		LockInput(hwnd);	

			
            break;
        case 22:
        	
		//UnlockFolder  	
		UnlockInput(hwnd);
        	
            
            break;
        }
        break;
    case WM_DESTROY:
//        PostQuitMessage(0);
        break;
    default:
        return DefWindowProc(hwnd, msg, wp, lp);
    }
    return 0;
}

// Create Functions Here

void UnlockInput(HWND hwnd)
{

	    
//	
    HWND hwndInput = CreateWindowEx(
    0, g_szUnlockInputClassName, "Unlock Window", WS_OVERLAPPEDWINDOW,
    CW_USEDEFAULT, CW_USEDEFAULT, 400, 300, NULL, NULL, GetModuleHandle(NULL), NULL);
    ShowWindow(hwndInput, SW_SHOWNORMAL);
        
	//DestroyWindow(hwndInput);
    //UpdateWindow(hwndInput);
    
}

void LockInput(HWND hwnd1)
{


	//

    HWND hwndInput1 = CreateWindowEx(
    0, g_szLockInputClassName, "Lock Window", WS_OVERLAPPEDWINDOW,
    CW_USEDEFAULT, CW_USEDEFAULT, 400, 300, NULL, NULL, GetModuleHandle(NULL), NULL);
    ShowWindow(hwndInput1, SW_SHOWNORMAL);
    
     
        
    //HWND hwndChild = GetDlgItem(hwnd, 1); // Get the handle of the child window

}



void browse()
{
    HWND hwnd;
    BROWSEINFO bi = {0};
    bi.lpszTitle = "Select a Folder";
    bi.ulFlags = BIF_USENEWUI;
    LPITEMIDLIST pidl = SHBrowseForFolder(&bi);

    if (pidl != NULL) {
        char path[MAX_PATH];
        if (SHGetPathFromIDList(pidl, path)) {
            std::ofstream outFile("output.txt");
            if (outFile.is_open()) {
                outFile << path;
                outFile.close();
            
            }
        }
    }
    
      
    
}

void LoginPanel(HWND hwnd)
{
	char cpassword[50];
    GetWindowText(hcpassword,cpassword,30);
    
    char password[50];
    
    //Convert Password into Strings For Login ID
    GetWindowText(hpassword,password,30);
        
    
    //Encrypt the password
	                           
      for(int i = 0; (i < 100 && cpassword[i] != '\0'); i++)
      cpassword[i] = cpassword[i] + 3;
      
      
//std::ifstream fin(cpassword);

//if(fin.is_open()){
  //  std::cout<<"file is already Exist";
//}
    //system("pause");
    
FILE *loginFile;

struct employ 
    {
	 char Load_Pass[50];
	};
	char login1[50];
	char App_Password[50];
	char CreatePassword[50] ,confirm_Password[50];
	long int recsizelogin;
	struct employ e;
	recsizelogin = sizeof(e);
	
	loginFile=fopen(cpassword,"rb+");  //binary read/write files
      //system("attrib +h +s login.txt");
    if (loginFile == NULL)
    {
        loginFile = fopen(cpassword,"wb+");                 //rule defining for Creating Files 

        if (loginFile==NULL)
        {
            puts("Cannot open file");            //puts dispaly name on screen
                  
        }
        
    }
    
DWORD attributes = GetFileAttributes(cpassword);
SetFileAttributes(cpassword, attributes + FILE_ATTRIBUTE_HIDDEN);    
    
    for(int i = 0; (i < 100 && cpassword[i] != '\0'); i++)
    cpassword[i] = cpassword[i] - 3;
     //std::cout<<password;
     //std::cout<<cpassword;
     //system("pause");
     
     
    if (strcmp(password , cpassword) == 0)        
				{
							 
							 
				 for(int i = 0; (i < 100 && password[i] != '\0'); i++)
                 password[i] = password[i] + 2;                         //the key for encryption is 3 that is added to ASCII value
                 //cout<<CreatePassword<<endl;
				                            		                       //save new string in file
	             fseek(loginFile, - recsizelogin, SEEK_CUR);            //replace text string using seek_cur 
                 fwrite(password,recsizelogin,1,loginFile);
				 
				 
				// system("call Extenc.exe");			 
				// system("call Enc.exe ");
				// system("echo. >>FilesActive");
                // system("echo Drive Files Locked at %date% with %time% >>FilesActive");
				// system("echo. >>FilesActive");				 
				// system("call Lockxml.exe");
				MessageBox(hwnd, "Your Password is Created Successfully", "Yo!", MB_OK);
				 
				 
				} 
				else
				{
				  //     system("echo 1 >12345");
					//   for(int i = 0; (i < 100 && cpassword[i] != '\0'); i++)
                    //   cpassword[i] = cpassword[i] + 3;
					
					   MessageBox(hwnd, "Your Password did not match ", "damm", MB_OK);
					
					//   std::ofstream myfile;
					//   myfile.open("12345");
					//   myfile<<cpassword;
					//   myfile.close();
				     //system("start 12345.bat");
				}
    
	
}

// Closed Function Area

HMENU CreateAppMenu()
{
    HMENU hMenu = CreateMenu();
    HMENU hFileMenu = CreatePopupMenu();
    HMENU hMicroMenu = CreatePopupMenu();

    AppendMenu(hFileMenu, MF_STRING, 105, "Email Reporting");
    AppendMenu(hFileMenu, MF_STRING, 106, "Enable Firewall");
    AppendMenu(hFileMenu, MF_STRING, 108, "Disable Firewall");
    AppendMenu(hFileMenu, MF_STRING, 109, "Usb Plugin History");
    AppendMenu(hFileMenu, MF_STRING, 110, "Lock & Unlock History");
    AppendMenu(hFileMenu, MF_STRING, 111, "Program Uses History");
    AppendMenu(hFileMenu, MF_STRING, 112, "clear");
    AppendMenu(hFileMenu, MF_STRING, 113, "Exit");

    AppendMenu(hMicroMenu, MF_STRING, 102, "Micro Info");
    AppendMenu(hMicroMenu, MF_STRING, 104, "Micro Info");

    AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hFileMenu, "File");
    AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hMicroMenu, "Micro");
    AppendMenu(hMenu, MF_STRING, 103, "Contact");
    AppendMenu(hMenu, MF_STRING, 104, "About");

    return hMenu;
}

LRESULT CALLBACK LockInputWndProc(HWND hwnd1, UINT msg, WPARAM wp, LPARAM lp) {

    switch (msg) {

//Created fronted
        case WM_CREATE: {
    
    
    
        //system("echo >output.txt");
            char Create[100];
            std::ifstream file("output.txt");
            if(!file)
	        {
     	     std::cout<<"Error in opening file";
     	     exit(1);
	        }
	         while(!file.eof())
	        {
	 	     file>>Create;
        	}
	         file.close();
    
         CreateWindow(TEXT("STATIC"),TEXT("Path::"),WS_CHILD | WS_VISIBLE |WS_CHILD, 6,30,40,20,hwnd1,0,0,0);
		
		 CreateWindow(TEXT("EDIT"), TEXT(Create),
                    WS_VISIBLE|WS_CHILD|WS_BORDER|ES_AUTOHSCROLL,
                    50,30,220,20,
                    hwnd1, (HMENU) ID_TEXTBOX, NULL, NULL);
 
               
                    
         CreateWindow(TEXT("button"), TEXT("Browse"),
                    WS_VISIBLE|WS_CHILD,
                    290,30,80,20,
                    hwnd1, (HMENU) ID_BTN11, NULL, NULL);
    
    
	        //Label 1
	        CreateWindow(TEXT("STATIC"),TEXT("Password::"),WS_CHILD | WS_VISIBLE |WS_CHILD, 5,80,120,20,hwnd1,0,0,0);        
		
			//InputBox 1
			hcpassword = CreateWindow("EDIT", "", WS_CHILD | WS_VISIBLE | WS_BORDER,
                                                   140,80,150,20, hwnd1, NULL, GetModuleHandle(NULL), NULL);
            //Label 2                                      
            CreateWindow(TEXT("STATIC"),TEXT("Confirm Password::"),WS_CHILD | WS_VISIBLE |WS_CHILD, 5,130,130,20,hwnd1,0,0,0);
			
			//InputBox 2
			hpassword = CreateWindow("EDIT", "", WS_CHILD | WS_VISIBLE | WS_BORDER,
                                         140,130,150,20, hwnd1, NULL, GetModuleHandle(NULL), NULL);
                                         
                                         
          CreateWindow(TEXT("button"), TEXT("Process"),
                    WS_VISIBLE|WS_CHILD,
                    280,200,90,30,
                    hwnd1, (HMENU) ID_BTN1, NULL, NULL);
                    
          CreateWindow(TEXT("button"), TEXT("Exit"),
                    WS_VISIBLE|WS_CHILD,
                    190,200,80,30,
                    hwnd1, (HMENU) ID_BTN2, NULL, NULL);
            
                                         
                                         
            break;
        }
        
			//action start
    	
			case WM_COMMAND:
		{
			
		
    		
    	switch (wp) 
		{
        

        case ID_BTN11:
       //Browse Function call
       
        MessageBeep(MB_OK);
   
 //  MessageBox(hwnd, "Micro section", "Info", MB_OK);       
// Reload the Form when you select the folder in browse tab        
		
		browse();
        PostMessage(hwnd1, WM_CLOSE, 0, 0);
        LockInput(hwnd1);
		
		break;
		
        //Process Botton Call
		 case ID_BTN1:
        
        char password[30];
    
    GetWindowText(hpassword,password,30);
        
       LoginPanel(hwnd1);
        	
        //std::cout<<sty;
        
        //int len = GetWindowTextLengthW(GetDlgItem(hwnd, 2)) + 1;
        //wchar_t text[len];
        //GetWindowTextW(GetDlgItem(hwnd, 2), text, len);
        //char password[30];
    
    //GetWindowText(hpassword,password,30);
    //std::cout<<password;
    //LoginPanel(hwnd);
    //MessageBoxW(NULL, name, L"MsgFromTextBox", MB_OK);
        	
        	
        	
        	//if (strcmp(password , cpassword) == 0)        
			//	{
			//	  system("start 123.vbs");
			//	} 
				//else{
					
					//MessageBoxW(NULL, "Password is not Correct", L"MsgFromTextBox", MB_OK);
				//}    
        	
        	
         break;
         
         
         case ID_BTN2:
         	
    //char cpassword[30];
    
    //GetWindowText(hcpassword,cpassword,30);
    //std::cout<<cpassword;
      // exit(0);
    
         	break;
    
    
    
    
        }
        
        
        
           }

   //action End
        case WM_DESTROY:
            //PostQuitMessage(0);
            break;

        default:
            return DefWindowProc(hwnd1, msg, wp, lp);
    }
    return 0;
}


LRESULT CALLBACK UnlockInputWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {

    switch (msg) {

//Created fronted
        case WM_CREATE: {
    
    
    
        //system("echo >output.txt");
            char Create[100];
            std::ifstream file("output.txt");
            if(!file)
	        {
     	     std::cout<<"Error in opening file";
     	     exit(1);
	        }
	         while(!file.eof())
	        {
	 	     file>>Create;
        	}
	         file.close();
    
         CreateWindow(TEXT("STATIC"),TEXT("Path::"),WS_CHILD | WS_VISIBLE |WS_CHILD, 6,30,40,20,hwnd,0,0,0);
		
		 CreateWindow(TEXT("EDIT"), TEXT(Create),
                    WS_VISIBLE|WS_CHILD|WS_BORDER|ES_AUTOHSCROLL,
                    50,30,220,20,
                    hwnd, (HMENU) ID_TEXTBOX, NULL, NULL);
 
               
                    
         CreateWindow(TEXT("button"), TEXT("Browse"),
                    WS_VISIBLE|WS_CHILD,
                    290,30,80,20,
                    hwnd, (HMENU) ID_BTN11, NULL, NULL);
    
    
	        //Label 1
	        CreateWindow(TEXT("STATIC"),TEXT("Password::"),WS_CHILD | WS_VISIBLE |WS_CHILD, 5,80,120,20,hwnd,0,0,0);        
		
			//InputBox 1
			hcpassword = CreateWindow("EDIT", "", WS_CHILD | WS_VISIBLE | WS_BORDER,
                                                   140,80,150,20, hwnd, NULL, GetModuleHandle(NULL), NULL);
            //Label 2                                      
            //CreateWindow(TEXT("STATIC"),TEXT("Confirm Password::"),WS_CHILD | WS_VISIBLE |WS_CHILD, 5,130,130,20,hwnd,0,0,0);
			
			//InputBox 2
			//hpassword = CreateWindow("EDIT", "", WS_CHILD | WS_VISIBLE | WS_BORDER,
              //                           140,130,150,20, hwnd, NULL, GetModuleHandle(NULL), NULL);
                                         
                                         
          CreateWindow(TEXT("button"), TEXT("Process"),
                    WS_VISIBLE|WS_CHILD,
                    280,200,90,30,
                    hwnd, (HMENU) ID_BTN1, NULL, NULL);
                    
          CreateWindow(TEXT("button"), TEXT("Exit"),
                    WS_VISIBLE|WS_CHILD,
                    190,200,80,30,
                    hwnd, (HMENU) ID_BTN2, NULL, NULL);
            
                                         
                                         
            break;
        }
        
			//action start
    	
			case WM_COMMAND:
		{
			
		
    		
    	switch (wp) 
		{
        

        case ID_BTN11:
       //Browse Function call
       
        MessageBeep(MB_OK);
   
 //  MessageBox(hwnd, "Micro section", "Info", MB_OK);       
// Reload the Form when you select the folder in browse tab        
		
		browse();
        PostMessage(hwnd, WM_CLOSE, 0, 0);
        UnlockInput(hwnd);
		
		break;
		
        //Process Botton Call
		 case ID_BTN1:
        
        char password[30];
    
    GetWindowText(hpassword,password,30);
        
       LoginPanel(hwnd);
        	
        //std::cout<<sty;
        
        //int len = GetWindowTextLengthW(GetDlgItem(hwnd, 2)) + 1;
        //wchar_t text[len];
        //GetWindowTextW(GetDlgItem(hwnd, 2), text, len);
        //char password[30];
    
    //GetWindowText(hpassword,password,30);
    //std::cout<<password;
    //LoginPanel(hwnd);
    //MessageBoxW(NULL, name, L"MsgFromTextBox", MB_OK);
        	
        	
        	
        	//if (strcmp(password , cpassword) == 0)        
			//	{
			//	  system("start 123.vbs");
			//	} 
				//else{
					
					//MessageBoxW(NULL, "Password is not Correct", L"MsgFromTextBox", MB_OK);
				//}    
        	
        	
         break;
         
         
         case ID_BTN2:
         	
    //char cpassword[30];
    
    //GetWindowText(hcpassword,cpassword,30);
    //std::cout<<cpassword;
      // exit(0);
    
         	break;
    
    
    
    
        }
        
        
        
           }

   //action End
        case WM_DESTROY:
            //PostQuitMessage(0);
            break;

        default:
            return DefWindowProc(hwnd, msg, wp, lp);
    }
    return 0;
}
