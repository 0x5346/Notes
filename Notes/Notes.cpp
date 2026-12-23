#define WIN32_LEAN_AND_MEAN
#include "Notes.h"
#include <algorithm>
#include <windows.h>
#include <tchar.h>
#include <string.h>
#include <thread>
#include <iostream>
#include <stdio.h>
#include <strsafe.h>
#include <winuser.h>
#include <string>
#include <commdlg.h>
#include <vector>


using namespace std;

// Definicja identyfikatorów dla przyciska 'files' i jego rozwijanego menu
constexpr int ID_DROPDOWN_MENU_FILES_BUTTON = 10001;
constexpr int ID_DROPDOWN_MENU_FILES_OPEN_BUTTON = 11001;
constexpr int ID_DROPDOWN_MENU_FILES_NEW_TAB_BUTTON = 11002;
constexpr int ID_DROPDOWN_MENU_FILES_NEW_WINDOW_BUTTON = 11003;
constexpr int ID_DROPDOWN_MENU_FILES_SAVE_BUTTON = 11004;
constexpr int ID_DROPDOWN_MENU_FILES_SAVE_AS_BUTTON = 11005;
constexpr int ID_DROPDOWN_MENU_FILES_SAVE_ALL_BUTTON = 11006;
constexpr int ID_DROPDOWN_MENU_FILES_CLOSE_TAB_BUTTON = 11007;
constexpr int ID_DROPDOWN_MENU_FILES_CLOSE_WINDOW_BUTTON = 11008;
constexpr int ID_DROPDOWN_MENU_FILES_EXIT_BUTTON = 11009;

// Definicja identyfikatorów dla przyciska 'edit' i jego rozwijanego menu
constexpr int ID_DROPDOWN_MENU_EDIT_BUTTON = 10002;
constexpr int ID_DROPDOWN_MENU_EDIT_UNDO_BUTTON = 12001;
constexpr int ID_DROPDOWN_MENU_EDIT_REDO_BUTTON = 12002;
constexpr int ID_DROPDOWN_MENU_EDIT_CUT_BUTTON = 12003;
constexpr int ID_DROPDOWN_MENU_EDIT_COPY_BUTTON = 12004;
constexpr int ID_DROPDOWN_MENU_EDIT_PASTE_BUTTON = 12005;
constexpr int ID_DROPDOWN_MENU_EDIT_SELECT_ALL_BUTTON = 12006;
constexpr int ID_DROPDOWN_MENU_EDIT_DEL_BUTTON = 12007;
constexpr int ID_DROPDOWN_MENU_EDIT_FIND_BUTTON = 12008;
constexpr int ID_DROPDOWN_MENU_EDIT_REPLACE_BUTTON = 12009;
constexpr int ID_DROPDOWN_MENU_EDIT_REPLACE_ALL_BUTTON = 12010;
constexpr int ID_DROPDOWN_MENU_EDIT_GOTO_BUTTON = 12011;
constexpr int ID_DROPDOWN_MENU_EDIT_TIME_DATE_BUTTON = 12012;

// Definicja identyfikatorów dla przyciska 'options' i jego rozwijanego menu
constexpr int ID_DROPDOWN_MENU_OPTIONS_BUTTON = 10003;
constexpr int ID_DROPDOWN_MENU_OPTIONS_INFO_BUTTON = 13001;
constexpr int ID_DROPDOWN_MENU_OPTIONS_SETTINGS_BUTTON = 13002;

constexpr int ID_EDIT_TEXTBOX = 10004;

wchar_t filename[MAX_PATH]{};
OPENFILENAMEW ofn{};

vector<wchar_t> filenames;

bool isFileOpen = false;

void LayoutControls(HWND hWnd, int width, int height) {
	HWND hBtnFiles = GetDlgItem(hWnd, ID_DROPDOWN_MENU_FILES_BUTTON);
	HWND hBtnEdit = GetDlgItem(hWnd, ID_DROPDOWN_MENU_EDIT_BUTTON);
	HWND hBtnOptions = GetDlgItem(hWnd, ID_DROPDOWN_MENU_OPTIONS_BUTTON);
	HWND hEdit = GetDlgItem(hWnd, ID_EDIT_TEXTBOX);

	if (!hBtnFiles || !hBtnEdit || !hBtnOptions || !hEdit) {
		return;
	}

	const int margin = 5;
	const int gap = 5;
	const int buttonWidth = 55;
	const int buttonHeight = 22;

	int editWidth = max(0, width - margin * 2);
	int editHeight = max(0, height - margin * 2 - buttonHeight - gap);

	HDWP hDwp = BeginDeferWindowPos(4);
	if (hDwp) {
		hDwp = DeferWindowPos(hDwp, hBtnFiles, nullptr,
			margin, margin, buttonWidth, buttonHeight,
			SWP_NOZORDER | SWP_NOACTIVATE);
		hDwp = DeferWindowPos(hDwp, hBtnEdit, nullptr,
			margin + buttonWidth + gap, margin, buttonWidth, buttonHeight,
			SWP_NOZORDER | SWP_NOACTIVATE);
		hDwp = DeferWindowPos(hDwp, hEdit, nullptr,
			margin, margin + buttonHeight + gap, editWidth, editHeight,
			SWP_NOZORDER | SWP_NOACTIVATE);
		hDwp = DeferWindowPos(hDwp, hBtnOptions, nullptr,
			margin + buttonWidth * 2 + gap * 2, margin, buttonWidth + 10, buttonHeight,
			SWP_NOZORDER | SWP_NOACTIVATE);
		EndDeferWindowPos(hDwp);
	}
	else {
		MoveWindow(hBtnFiles, margin, margin, buttonWidth, buttonHeight, TRUE);
		MoveWindow(hBtnEdit, margin + buttonWidth + gap, margin, buttonWidth, buttonHeight, TRUE);
		MoveWindow(hBtnOptions, margin + buttonWidth * 2 + gap * 2, margin, buttonWidth + 10, buttonHeight, TRUE);
		MoveWindow(hEdit, margin, margin + buttonHeight + gap, editWidth, editHeight, TRUE);
	}
}

// Definicja zmiennych slużących do pokazywania statusu i wartości siły, pan, pitch i roll na ekranie
static TCHAR szWindowClass[] = _T("Notes");
static TCHAR szTitle[] = _T("Notes");


HINSTANCE hInst;

LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);

// main 
int WINAPI WinMain(
	_In_ HINSTANCE hInstance,
	_In_opt_ HINSTANCE hPrevInstance,
	_In_ LPSTR lpCmdLine,
	_In_ int nCmdShow
)
{
	WNDCLASSEX wcex;

	wcex.cbSize = sizeof(WNDCLASSEX);
	wcex.style = CS_HREDRAW | CS_VREDRAW;
	wcex.lpfnWndProc = WndProc;
	wcex.cbClsExtra = 0;
	wcex.cbWndExtra = 0;
	wcex.hInstance = hInstance;
	wcex.hIcon = LoadIcon(wcex.hInstance, IDI_APPLICATION);
	wcex.hCursor = LoadCursor(NULL, IDC_ARROW);
	wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
	wcex.lpszMenuName = NULL;
	wcex.lpszClassName = szWindowClass;
	wcex.hIconSm = LoadIcon(wcex.hInstance, IDI_APPLICATION);

	if (!RegisterClassEx(&wcex)) {
		MessageBox(nullptr, _T("Call to RegisterClassEx failed!"), _T("Error"), MB_ICONERROR);
		return 1;
	}

	hInst = hInstance;

	HWND hWnd = CreateWindowEx(
		WS_EX_OVERLAPPEDWINDOW,
		szWindowClass,
		szTitle,
		WS_OVERLAPPEDWINDOW,
		CW_USEDEFAULT, CW_USEDEFAULT,
		750, 500,
		NULL,
		NULL,
		hInstance,
		NULL
	);

	if (!hWnd) {
		MessageBox(nullptr, _T("Call to CreateWindow failed!"), _T("Error"), MB_ICONERROR);
		return 1;
	}

	ShowWindow(hWnd, nCmdShow);
	UpdateWindow(hWnd);

	MSG msg;
	while (GetMessage(&msg, NULL, 0, 0))
	{
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}



	return (int)msg.wParam;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	PAINTSTRUCT ps;
	HDC hdc;

	// Rejestracja skrótów klawiszowych
	RegisterHotKey(hWnd, 1001, MOD_CONTROL | MOD_SHIFT, 'S');
	RegisterHotKey(hWnd, 1002, MOD_CONTROL, 'S');
	RegisterHotKey(hWnd, 1003, MOD_CONTROL | MOD_SHIFT, 'O');
	RegisterHotKey(hWnd, 1004, MOD_CONTROL, 'Q');

	switch (message)
	{

		case WM_CREATE: {
			SetOpenFileParams(hWnd);
			CreateWindowExW(
				0, L"BUTTON", L"File ▾",
				WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
				0, 0, 55, 20,
				hWnd, (HMENU)ID_DROPDOWN_MENU_FILES_BUTTON, GetModuleHandleW(nullptr), nullptr
			);
			CreateWindowExW(
				0, L"BUTTON", L"Edit ▾",
				WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
				55, 0, 55, 20,
				hWnd, (HMENU)ID_DROPDOWN_MENU_EDIT_BUTTON, GetModuleHandleW(nullptr), nullptr
			);
			CreateWindowExW(
				0, L"BUTTON", L"Setup ▾",
				WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
				110, 0, 65, 20,
				hWnd, (HMENU)ID_DROPDOWN_MENU_OPTIONS_BUTTON, GetModuleHandleW(nullptr), nullptr
			);
			CreateWindowExW(
				WS_EX_CLIENTEDGE,
				L"EDIT", L"",
				WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL | ES_AUTOHSCROLL |
				ES_WANTRETURN | WS_VSCROLL | WS_HSCROLL,
				0, 21, 730, 400,
				hWnd, (HMENU)ID_EDIT_TEXTBOX, hInst, nullptr
			);
			RECT rc{};
			GetClientRect(hWnd, &rc);
			LayoutControls(hWnd, rc.right - rc.left, rc.bottom - rc.top);
			break;
		}

		case WM_COMMAND: {
			if (LOWORD(wParam) == ID_EDIT_TEXTBOX && HIWORD(wParam) == EN_CHANGE) {
				HWND hEdit = (HWND)lParam;
				int length = GetWindowTextLengthW(hEdit);

				wstring text(static_cast<size_t>(length) + 1, L'\0');
				int copied = GetWindowTextW(hEdit, text.data(), length + 1);
				text.resize(copied > 0 ? static_cast<size_t>(copied) : 0);

			}
			if (LOWORD(wParam) == ID_DROPDOWN_MENU_FILES_BUTTON && HIWORD(wParam) == BN_CLICKED) {
				HWND hBtn = (HWND)lParam;
				RECT rc;
				GetWindowRect(hBtn, &rc);

				HMENU hMenu = CreatePopupMenu();
				AppendMenuW(hMenu, MF_STRING, ID_DROPDOWN_MENU_FILES_OPEN_BUTTON, L"Open");
				AppendMenuW(hMenu, MF_STRING, ID_DROPDOWN_MENU_FILES_NEW_TAB_BUTTON, L"New Tab");
				AppendMenuW(hMenu, MF_STRING, ID_DROPDOWN_MENU_FILES_NEW_WINDOW_BUTTON, L"New Window");
				AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
				AppendMenuW(hMenu, MF_STRING, ID_DROPDOWN_MENU_FILES_SAVE_BUTTON, L"Save");
				AppendMenuW(hMenu, MF_STRING, ID_DROPDOWN_MENU_FILES_SAVE_AS_BUTTON, L"Save As");
				AppendMenuW(hMenu, MF_STRING, ID_DROPDOWN_MENU_FILES_SAVE_ALL_BUTTON, L"Save All");
				AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
				AppendMenuW(hMenu, MF_STRING, ID_DROPDOWN_MENU_FILES_CLOSE_TAB_BUTTON, L"Close Tab");
				AppendMenuW(hMenu, MF_STRING, ID_DROPDOWN_MENU_FILES_CLOSE_WINDOW_BUTTON, L"Close Window");
				AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
				AppendMenuW(hMenu, MF_STRING, ID_DROPDOWN_MENU_FILES_EXIT_BUTTON, L"Exit");

				SetForegroundWindow(hWnd);
				UINT cmd = TrackPopupMenuEx(
					hMenu,
					TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RETURNCMD,
					rc.left, rc.bottom,
					hWnd, nullptr
				);
				PostMessageW(hWnd, WM_NULL, 0, 0);
				DestroyMenu(hMenu);

				if (cmd == ID_DROPDOWN_MENU_FILES_OPEN_BUTTON) {
					if (GetOpenFileNameW(&ofn)) {
						ReadFileFromPath(filename);
						isFileOpen = true;
					}
				}
				if (cmd == ID_DROPDOWN_MENU_FILES_NEW_TAB_BUTTON) {
					MessageBoxW(hWnd, L"New Tab functionality is not implemented yet.", L"Info", MB_OK | MB_ICONINFORMATION);
				}
				if (cmd == ID_DROPDOWN_MENU_FILES_NEW_WINDOW_BUTTON) {
					OpenNewWindow();
				}
				if (cmd == ID_DROPDOWN_MENU_FILES_SAVE_BUTTON) {
					if (!isFileOpen) {
						if (GetSaveFileNameW(&ofn)) {
							SaveFile(filename);
							isFileOpen = true;
						}
					}
					else {
						SaveFile(filename);
					}
				}
				if (cmd == ID_DROPDOWN_MENU_FILES_SAVE_AS_BUTTON) {
					if (GetSaveFileNameW(&ofn)) {
						SaveFile(filename);
					}
				}
				if (cmd == ID_DROPDOWN_MENU_FILES_SAVE_ALL_BUTTON) {
					MessageBoxW(hWnd, L"Functionality is not implemented yet.", L"Info", MB_OK | MB_ICONINFORMATION);
				}
				if (cmd == ID_DROPDOWN_MENU_FILES_CLOSE_TAB_BUTTON) {
					MessageBoxW(hWnd, L"Functionality is not implemented yet.", L"Info", MB_OK | MB_ICONINFORMATION);
				}
				if (cmd == ID_DROPDOWN_MENU_FILES_CLOSE_WINDOW_BUTTON) {
					PostQuitMessage(0);
				}
				if (cmd == ID_DROPDOWN_MENU_FILES_EXIT_BUTTON) {
					PostQuitMessage(0);
				}
			}
			if (LOWORD(wParam) == ID_DROPDOWN_MENU_EDIT_BUTTON && HIWORD(wParam) == BN_CLICKED) {
				HWND hBtn = (HWND)lParam;
				RECT rc;
				GetWindowRect(hBtn, &rc);

				HMENU hMenu = CreatePopupMenu();
				AppendMenuW(hMenu, MF_STRING, ID_DROPDOWN_MENU_EDIT_UNDO_BUTTON, L"Undo");
				AppendMenuW(hMenu, MF_STRING, ID_DROPDOWN_MENU_EDIT_REDO_BUTTON, L"Redo");
				AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
				AppendMenuW(hMenu, MF_STRING, ID_DROPDOWN_MENU_EDIT_PASTE_BUTTON, L"Paste");
				AppendMenuW(hMenu, MF_STRING, ID_DROPDOWN_MENU_EDIT_CUT_BUTTON, L"Cut");
				AppendMenuW(hMenu, MF_STRING, ID_DROPDOWN_MENU_EDIT_COPY_BUTTON, L"Copy");
				AppendMenuW(hMenu, MF_SEPARATOR, 0, nullptr);
				AppendMenuW(hMenu, MF_STRING, ID_DROPDOWN_MENU_EDIT_SELECT_ALL_BUTTON, L"Select All");
				AppendMenuW(hMenu, MF_STRING, ID_DROPDOWN_MENU_EDIT_DEL_BUTTON, L"Del");
				AppendMenuW(hMenu, MF_STRING, ID_DROPDOWN_MENU_EDIT_FIND_BUTTON, L"Find");
				AppendMenuW(hMenu, MF_STRING, ID_DROPDOWN_MENU_EDIT_REPLACE_BUTTON, L"Replace");
				AppendMenuW(hMenu, MF_STRING, ID_DROPDOWN_MENU_EDIT_REPLACE_ALL_BUTTON, L"Replace All");
				AppendMenuW(hMenu, MF_STRING, ID_DROPDOWN_MENU_EDIT_GOTO_BUTTON, L"Goto");
				AppendMenuW(hMenu, MF_STRING, ID_DROPDOWN_MENU_EDIT_TIME_DATE_BUTTON, L"Time/Date");

				SetForegroundWindow(hWnd);
				UINT cmd = TrackPopupMenuEx(
					hMenu,
					TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RETURNCMD,
					rc.left, rc.bottom,
					hWnd, nullptr
				);
				PostMessageW(hWnd, WM_NULL, 0, 0);
				DestroyMenu(hMenu);

				if (cmd == ID_DROPDOWN_MENU_EDIT_UNDO_BUTTON) {
					MessageBoxW(hWnd, L"Functionality is not implemented yet.", L"Info", MB_OK | MB_ICONINFORMATION);
				}
				if (cmd == ID_DROPDOWN_MENU_EDIT_REDO_BUTTON) {
					MessageBoxW(hWnd, L"Functionality is not implemented yet.", L"Info", MB_OK | MB_ICONINFORMATION);
				}
				if (cmd == ID_DROPDOWN_MENU_EDIT_PASTE_BUTTON) {
					MessageBoxW(hWnd, L"Functionality is not implemented yet.", L"Info", MB_OK | MB_ICONINFORMATION);
				}
				if (cmd == ID_DROPDOWN_MENU_EDIT_CUT_BUTTON) {
					MessageBoxW(hWnd, L"Functionality is not implemented yet.", L"Info", MB_OK | MB_ICONINFORMATION);
				}
				if (cmd == ID_DROPDOWN_MENU_EDIT_COPY_BUTTON) {
					MessageBoxW(hWnd, L"Functionality is not implemented yet.", L"Info", MB_OK | MB_ICONINFORMATION);
				}
				if (cmd == ID_DROPDOWN_MENU_EDIT_SELECT_ALL_BUTTON) {
					MessageBoxW(hWnd, L"Functionality is not implemented yet.", L"Info", MB_OK | MB_ICONINFORMATION);
				}
				if (cmd == ID_DROPDOWN_MENU_EDIT_DEL_BUTTON) {
					MessageBoxW(hWnd, L"Functionality is not implemented yet.", L"Info", MB_OK | MB_ICONINFORMATION);
				}
				if (cmd == ID_DROPDOWN_MENU_EDIT_FIND_BUTTON) {
					MessageBoxW(hWnd, L"Functionality is not implemented yet.", L"Info", MB_OK | MB_ICONINFORMATION);
				}
				if (cmd == ID_DROPDOWN_MENU_EDIT_REPLACE_BUTTON) {
					MessageBoxW(hWnd, L"Functionality is not implemented yet.", L"Info", MB_OK | MB_ICONINFORMATION);
				}
				if (cmd == ID_DROPDOWN_MENU_EDIT_REPLACE_ALL_BUTTON) {
					MessageBoxW(hWnd, L"Functionality is not implemented yet.", L"Info", MB_OK | MB_ICONINFORMATION);
				}
				if (cmd == ID_DROPDOWN_MENU_EDIT_GOTO_BUTTON) {
					MessageBoxW(hWnd, L"Functionality is not implemented yet.", L"Info", MB_OK | MB_ICONINFORMATION);
				}
				if (cmd == ID_DROPDOWN_MENU_EDIT_TIME_DATE_BUTTON) {
					MessageBoxW(hWnd, L"Functionality is not implemented yet.", L"Info", MB_OK | MB_ICONINFORMATION);
				}
			}
			if (LOWORD(wParam) == ID_DROPDOWN_MENU_OPTIONS_BUTTON && HIWORD(wParam) == BN_CLICKED) {
				HWND hBtn = (HWND)lParam;
				RECT rc;
				GetWindowRect(hBtn, &rc);

				HMENU hMenu = CreatePopupMenu();
				AppendMenuW(hMenu, MF_STRING, ID_DROPDOWN_MENU_OPTIONS_INFO_BUTTON, L"Info");
				AppendMenuW(hMenu, MF_STRING, ID_DROPDOWN_MENU_OPTIONS_SETTINGS_BUTTON, L"Settings");

				SetForegroundWindow(hWnd);
				UINT cmd = TrackPopupMenuEx(
					hMenu,
					TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RETURNCMD,
					rc.left, rc.bottom,
					hWnd, nullptr
				);
				PostMessageW(hWnd, WM_NULL, 0, 0);
				DestroyMenu(hMenu);

				if (cmd == ID_DROPDOWN_MENU_OPTIONS_INFO_BUTTON) {
					MessageBoxW(hWnd, L"Notes Application\nVersion 0.0.4\nDeveloped by 0x5346", L"Info", MB_OK | MB_ICONINFORMATION);
				}
				if (cmd == ID_DROPDOWN_MENU_OPTIONS_SETTINGS_BUTTON) {}
			}
			break;
		}

		case WM_HOTKEY: {
			if (wParam == 1001) {
				if (GetSaveFileNameW(&ofn)) {
					SaveFile(filename);
					isFileOpen = true;
				}
			}
			else if (wParam == 1002) {
				if (!isFileOpen) {
					if (GetSaveFileNameW(&ofn)) {
						SaveFile(filename);
						isFileOpen = true;
					}
				}
				else {
					SaveFile(filename);
				}
			}
			else if (wParam == 1003) {
				if (GetOpenFileNameW(&ofn)) {
					ReadFileFromPath(filename);
					isFileOpen = true;
				}
			}
			else if (wParam == 1004) {
				PostQuitMessage(0);
			}
			return 0;
			break;
		}

		case WM_SIZE: {
			if (wParam != SIZE_MINIMIZED) {
				int width = LOWORD(lParam);
				int height = HIWORD(lParam);
				LayoutControls(hWnd, width, height);
			}
			return 0;
			break;
		}

		case WM_GETMINMAXINFO: {
			auto* mmi = reinterpret_cast<MINMAXINFO*>(lParam);
			mmi->ptMinTrackSize.x = 320;
			mmi->ptMinTrackSize.y = 220;
			return 0;
		}

		case WM_PAINT:
			hdc = BeginPaint(hWnd, &ps);

			EndPaint(hWnd, &ps);
			break;
		case WM_DESTROY:
			PostQuitMessage(0);
			break;
		default:
			return DefWindowProc(hWnd, message, wParam, lParam);
			break;
	}

	return 0;
}

void SaveFile(const wchar_t* path) {
	HANDLE file = CreateFileW(
		path,
		GENERIC_WRITE,
		0,
		NULL,
		CREATE_ALWAYS,
		FILE_ATTRIBUTE_NORMAL,
		NULL);

	if (file == INVALID_HANDLE_VALUE) {
		MessageBoxW(GetActiveWindow(), L"Unable to open the file for writing.", L"Error", MB_ICONERROR);
		return;
	}

	HWND edit = GetDlgItem(GetActiveWindow(), ID_EDIT_TEXTBOX);
	int length = GetWindowTextLengthW(edit);
	wstring text(static_cast<size_t>(length) + 1, L'\0');
	int copied = GetWindowTextW(edit, text.data(), length + 1);
	DWORD bytesWritten = 0;
	DWORD bytesToWrite = static_cast<DWORD>(copied * sizeof(wchar_t));
	BOOL succeeded = WriteFile(file, text.data(), bytesToWrite, &bytesWritten, NULL);
	CloseHandle(file);

	if (!succeeded || bytesWritten != bytesToWrite) {
		MessageBoxW(GetActiveWindow(), L"Unable to write the file.", L"Error", MB_ICONERROR);
	}
	
	return;
}

void ReadFileFromPath(const wchar_t* path) {
	HANDLE file = CreateFileW(
		path,
		GENERIC_READ,
		FILE_SHARE_READ,
		nullptr,
		OPEN_EXISTING,
		FILE_ATTRIBUTE_NORMAL,
		nullptr
	);

	if (file == INVALID_HANDLE_VALUE) {
		MessageBoxW(GetActiveWindow(), L"Unable to open the file for reading.", L"Error", MB_ICONERROR);
		return;
	}

	LARGE_INTEGER fileSize{};

	if (!GetFileSizeEx(file, &fileSize)) {
		CloseHandle(file);
		MessageBoxW(GetActiveWindow(), L"Unable to get the file size.", L"Error", MB_ICONERROR);
		return;
	}

	if (fileSize.QuadPart < 0 ||
		fileSize.QuadPart > MAXDWORD ||
		fileSize.QuadPart % sizeof(wchar_t) != 0) {

		CloseHandle(file);
		MessageBoxW(GetActiveWindow(), L"Invalid or unsupported file size.", L"Error", MB_ICONERROR);
		return;
	}

	size_t charCount = static_cast<size_t>(
		fileSize.QuadPart / sizeof(wchar_t)
		);

	std::vector<wchar_t> buffer(charCount + 1, L'\0');

	DWORD bytesRead = 0;

	BOOL succeeded = ReadFile(
		file,
		buffer.data(),
		static_cast<DWORD>(fileSize.QuadPart),
		&bytesRead,
		nullptr
	);

	CloseHandle(file);

	if (!succeeded || bytesRead != fileSize.QuadPart) {
		MessageBoxW(GetActiveWindow(), L"Unable to read the entire file.", L"Error", MB_ICONERROR);
		return;
	}

	buffer[bytesRead / sizeof(wchar_t)] = L'\0';

	SetWindowTextW(
		GetDlgItem(GetActiveWindow(), ID_EDIT_TEXTBOX),
		buffer.data()
	);
}

void OpenNewWindow() {
	STARTUPINFOW si{};
	si.cb = sizeof(si);

	PROCESS_INFORMATION pi{};

	wchar_t exePath[MAX_PATH]{};
	GetModuleFileNameW(nullptr, exePath, MAX_PATH);

	BOOL succeeded = CreateProcessW(
		exePath,        
		nullptr,
		nullptr,
		nullptr,
		FALSE,
		0,
		nullptr,
		nullptr,
		&si,
		&pi
	);

	if (!succeeded) {
		MessageBoxW(
			GetForegroundWindow(),
			L"Unable to open a new window.",
			L"Error",
			MB_ICONERROR | MB_OK
		);
		return;
	}

	CloseHandle(pi.hThread);
	CloseHandle(pi.hProcess);
}

void SetOpenFileParams(HWND hWnd) {
	ZeroMemory(&ofn, sizeof(ofn));
	ofn.lStructSize = sizeof(ofn);
	ofn.hwndOwner = hWnd;
	ofn.lpstrFile = filename;
	ofn.nMaxFile = static_cast<DWORD>(size(filename));
	ofn.lpstrFilter = L"Text files (*.txt)\0*.txt\0" 
					    L"Markdown (*.md)\0*.md\0" 
					    L"JavaScript (*.js)\0*.js\0" 
						L"HTML (*.html)\0*.html\0" 
						L"CSS (*.css)\0*.css\0"
						L"Assembly (*.asm)\0*.asm\0"
						L"PowerShell (*.ps1)\0*.ps1\0"
						L"C# (*.cs)\0*.cs\0"
						L"VisualBasic (*.vb)\0*.vb\0";
	ofn.lpstrFileTitle = NULL;
	ofn.nMaxFileTitle = 0;
	ofn.lpstrInitialDir = NULL;
	ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;
}

