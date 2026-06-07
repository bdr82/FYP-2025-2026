#include <windows.h>
#include <iostream>
#include <stdio.h>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <conio.h>
#include <iomanip>
#include <fstream>
#include <string>
#include <stdexcept>
#include <string>
#include <bits/stdc++.h>
#include <windows.h>

void LoadFrontend(HWND);
void BrowsePath(HWND);
void Unlock(HWND);
HWND hwndTextbox;
HWND hpassword;

const char g_szClassName[] = "myWindowClass";
#define ID_BTN 0
#define ID_BTN1 1
#define ID_BTN2 2
#define ID_TEXTBOX 0
#define ID_TEXTBOX1 1
#define ID_TEXTBOX2 2

// Step 4: the Window Procedure



LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
HWND hWnd1 = GetConsoleWindow();
ShowWindow( hWnd1, SW_HIDE );
//HWND hwndTextbox;
    switch(msg)
    {
    	case WM_CREATE:
		{
			
    		
    		LoadFrontend(hwnd);
    		
    	    break;	
    	
        }
    	
    	break;
    	
    	
    	case WM_COMMAND:
		{
			
		
    		
    	switch (wParam) 
		{
        

        //case ID_BTN:
        //MessageBeep(MB_OK);
        //BrowsePath(hwnd);
        
		//break;
		
		case ID_BTN1:
		  
		  	Unlock(hwnd);
		  
		  break;
		  
		  case ID_BTN2:
		  	exit(0);
    
        }
           }
           
	    break;	
        case WM_CLOSE:
            DestroyWindow(hwnd);
        break;
        case WM_DESTROY:
            PostQuitMessage(0);
        break;
        default:
            return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return 0;
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance,
    LPSTR lpCmdLine, int nCmdShow)
{
    
    HWND hwnd;
    MSG Msg;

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

    // Step 2: Creating the Window
    hwnd = CreateWindowEx(
        WS_EX_CLIENTEDGE,
        g_szClassName,
        "UnlockUSB Mode Selected",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 444, 275,
        NULL, NULL, hInstance, NULL);

    if(hwnd == NULL)
    {
        MessageBox(NULL, "Window Creation Failed!", "Error!",
            MB_ICONEXCLAMATION | MB_OK);
        return 0;
    }

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    // Step 3: The Message Loop
    while(GetMessage(&Msg, NULL, 0, 0) > 0)
    {
        TranslateMessage(&Msg);
        DispatchMessage(&Msg);
    }
    return Msg.wParam;
}

// Function to process files in a directory
void DecFiles(const std::string& dirPath) {
    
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
            DecFiles(fullPath);  // Call this function recursively for directories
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


//void BrowsePath(HWND hwnd)
//{	
// system("call UnlockUSB.bat");
// system("echo 1 >Pathe6");
// system("attrib +h +s Pathe6");
         //std::string STRING;
	     //std::ifstream infile;
	    //infile.open ("Pathe6");
        //while(!infile.eof()) // To get you all the lines.
       // {
	     //   getline(infile,STRING); // Saves the line in STRING.
	        //std::cout<<STRING; // Prints our STRING.
             
           //  std::cout<<STRING;
 
        //}
        
	    //infile.close();	         
 
        //system("call 123.vbs");	
//}


void LoadFrontend(HWND hwnd)
{	

	        system("start ARx.vbs");
//            char Create[100];
//            std::ifstream file("Pathe6");
//            if(!file)
//	        {
//     	     std::cout<<"Error in opening file";
//     	     exit(1);
//	        }
//	         while(!file.eof())
//	        {
//	 	     file>>Create;
//        	}
//	         file.close();
//            
         CreateWindow(TEXT("STATIC"),TEXT("Please Enter Password to Unlock Usb Data "),WS_CHILD | WS_VISIBLE |WS_CHILD, 6,30,300,20,hwnd,0,0,0);
//		 CreateWindow(TEXT("EDIT"), TEXT(Create),
//                    WS_VISIBLE|WS_CHILD|WS_BORDER|ES_AUTOHSCROLL,
//                    50,30,260,20,
//                    hwnd, (HMENU) ID_TEXTBOX, NULL, NULL);
 
         
                    
//         CreateWindow(TEXT("button"), TEXT("Browse"),
//                    WS_VISIBLE|WS_CHILD,
//                    330,30,80,20,
//                    hwnd, (HMENU) ID_BTN, NULL, NULL);
                             
                                       
                    CreateWindow(TEXT("STATIC"),TEXT("Unlock Password::"),WS_CHILD | WS_VISIBLE |WS_CHILD, 30,120,120,20,hwnd,0,0,0);
                    hpassword=CreateWindow(TEXT("EDIT"), TEXT(""),
                    WS_VISIBLE|WS_CHILD|WS_BORDER|ES_AUTOHSCROLL,
                    170,120,150,20,
                    hwnd, (HMENU) ID_TEXTBOX1, NULL, NULL);
 
 
                    //CreateWindow(TEXT("STATIC"),TEXT("Confirm Password::"),WS_CHILD | WS_VISIBLE |WS_CHILD |ES_PASSWORD|ES_READONLY, 5,130,400,400,hwnd,0,0,0);
                    //CreateWindow(TEXT("EDIT"), TEXT(""),
                    //WS_VISIBLE|WS_CHILD|WS_BORDER|ES_AUTOHSCROLL,
                    //140,130,150,20,
                    //hwnd, (HMENU) ID_TEXTBOX2, NULL, NULL);
                    
                    
          CreateWindow(TEXT("button"), TEXT("Unlock"),
                    WS_VISIBLE|WS_CHILD,
                    330,200,80,20,
                    hwnd, (HMENU) ID_BTN1, NULL, NULL);
                    
          CreateWindow(TEXT("button"), TEXT("Exit"),
                    WS_VISIBLE|WS_CHILD,
                    230,200,80,20,
                    hwnd, (HMENU) ID_BTN2, NULL, NULL);
         
 	
}

void Unlock(HWND hwnd)
{
	
	
	char password[30];
    GetWindowText(hpassword,password,30);
     
     for(int i = 0; (i < 100 && password[i] != '\0'); i++)
         password[i] = password[i] + 3;
		
		 std::ifstream ifile(password);
         if (!ifile) {
         //system("start 123.vbs");
         MessageBox(hwnd, "Your Password is not Correct ", "ho!", MB_OK);
                       system("echo 1 >12345");
					   std::ofstream myfile;
					   myfile.open("12345");
					   myfile<<password;
					   myfile.close();
					  
                     } 
		       
	  FILE *loginFile;



struct save 
    {
	 char Load_Pass[50];
	};
	
	char login1[50];
	char App_Password[50];
	char CreatePassword[50] ,confirm_Password[50];
	long int recsizelogin;
	 struct save e;
	 recsizelogin = sizeof(e);
	
	loginFile=fopen(password,"rb+");  //binary read/write files
    //  system("attrib +h +s login.txt");
    if (loginFile == NULL)
    {
        loginFile = fopen(password,"wb+");                 //rule defining for Creating Files 

        if (loginFile==NULL)
        {
            puts("Cannot open file");            //puts dispaly name on screen
                
        }
    }
    
    //fseek(loginFile, 0, SEEK_END);
    
		
    
    
	if (ftell(loginFile) == 0) 
 {
 	
 	 for(int i = 0; (i < 100 && password[i] != '\0'); i++)
     password[i] = password[i] - 3;
            
 	while (fread(CreatePassword,recsizelogin,1,loginFile) == 1)              //Read string from a file and store into a variable e with loop
            {
						                                                             //use as input stream/output streem        
			for(int i = 0; (i < 100 && CreatePassword[i] != '\0'); i++)
            CreatePassword[i] = CreatePassword[i] - 2;
			                                                          //the key for encryption is 3 that is subtracted to ASCII value
			if (strcmp(password , CreatePassword) == 0)        
				{
	             
				 
				 
				 char url[100];
                  std::ifstream file("Pathe6");
                  if(!file)
	              {
     	          std::cout<<"Error in opening file";
     	          exit(1);
	              }
	              while(!file.eof())
	              {
	 	          file>>url;
        	      }
	              file.close();
    			 
				 
				 //// change the file extensions
				  std::string directoryPath = url;  // Set the directory path you want to process				   
				     // Process the directory
                 DecFiles(directoryPath);
				 system("del UsbEnc.dat");
				 system("call Dec.exe");				
				
					
				system("taskkill /f /im 12345.exe");
				system("taskkill /f /im cmd.exe");
	
				 MessageBox(hwnd, "Your Files are Unlock Successfully ", "Yo!", MB_ICONINFORMATION);
	                
				  
				}                 
				else
				{
					
				  MessageBox(hwnd, "Your Password is not Correct or You Did not Lock Files Previously", "ho!", MB_ICONWARNING);
		                  
				}                  
            
			}	
}
}
