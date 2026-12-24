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
#include <deque>
#include <stack>


using namespace std;

// Identyfikatory kontrolek i poleceń menu Plik — Windows przekazuje je w komunikatach WM_COMMAND.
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

// Identyfikatory przycisku Edycja oraz wszystkich poleceń jego menu rozwijanego.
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

// Identyfikatory przycisku Opcje oraz poleceń wyświetlanych w jego menu.
constexpr int ID_DROPDOWN_MENU_OPTIONS_BUTTON = 10003;
constexpr int ID_DROPDOWN_MENU_OPTIONS_INFO_BUTTON = 13001;
constexpr int ID_DROPDOWN_MENU_OPTIONS_SETTINGS_BUTTON = 13002;

constexpr int ID_EDIT_TEXTBOX = 10004;

// Bufor na ścieżkę pliku oraz struktura konfigurująca systemowy dialog wyboru pliku.
wchar_t filename[MAX_PATH]{};
OPENFILENAMEW ofn{};

// Lista ścieżek przeznaczona do obsługi wielu plików; obecnie nie jest używana.
vector<wchar_t> filenames;

// Stosy wersji tekstu wykorzystywane do cofania i ponawiania zmian.
vector<wstring> undoStack;
vector<wstring> redoStack;

// Blokuje dopisywanie do historii podczas programowego ustawiania tekstu.
bool isUpdatingHistory = false;
// Kopia treści edytora odpowiadająca najnowszemu wpisowi w historii.
wstring currentContent;

// Limit wpisów historii Undo stosowany podczas ponawiania zmian.
constexpr size_t MaxHistory = 512;

// Flaga do śledzenia, czy plik został otwarty
bool isFileOpen = false;

// Ustawia położenie i rozmiary przycisków oraz pola edycji w oknie.
// hWnd — uchwyt okna, width i height — wymiary jego obszaru klienta.
void LayoutControls(HWND hWnd, int width, int height) {
	// Pobiera uchwyty do wszystkich kontrolek rozmieszczanych w oknie.
	HWND hBtnFiles = GetDlgItem(hWnd, ID_DROPDOWN_MENU_FILES_BUTTON);
	HWND hBtnEdit = GetDlgItem(hWnd, ID_DROPDOWN_MENU_EDIT_BUTTON);
	HWND hBtnOptions = GetDlgItem(hWnd, ID_DROPDOWN_MENU_OPTIONS_BUTTON);
	HWND hEdit = GetDlgItem(hWnd, ID_EDIT_TEXTBOX);

	// Nie zmieniaj układu, jeśli tworzenie którejś kontrolki się nie powiodło.
	if (!hBtnFiles || !hBtnEdit || !hBtnOptions || !hEdit) {
		return;
	}

	// Stałe określają odstępy i rozmiar przycisków w górnym pasku.
	const int margin = 5;
	const int gap = 5;
	const int buttonWidth = 55;
	const int buttonHeight = 22;

	// Pole tekstowe wypełnia pozostałą przestrzeń; max chroni przed ujemnym rozmiarem.
	int editWidth = max(0, width - margin * 2);
	int editHeight = max(0, height - margin * 2 - buttonHeight - gap);

	// Najpierw próbuje ustawić wszystkie kontrolki zbiorczo, bez migotania okna.
	HDWP hDwp = BeginDeferWindowPos(4);
	if (hDwp) {
		// Zmienia położenie przycisków i edytora w jednym odroczonym zestawie operacji.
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
		// Jeśli nie udało się utworzyć zestawu odroczonego, ustawia kontrolki osobno.
		MoveWindow(hBtnFiles, margin, margin, buttonWidth, buttonHeight, TRUE);
		MoveWindow(hBtnEdit, margin + buttonWidth + gap, margin, buttonWidth, buttonHeight, TRUE);
		MoveWindow(hBtnOptions, margin + buttonWidth * 2 + gap * 2, margin, buttonWidth + 10, buttonHeight, TRUE);
		MoveWindow(hEdit, margin, margin + buttonHeight + gap, editWidth, editHeight, TRUE);
	}
}

// Nazwa klasy rejestrowanej w Windows oraz tytuł wyświetlany na pasku okna.
static TCHAR szWindowClass[] = _T("Notes");
static TCHAR szTitle[] = _T("Notes");

// Uchwyt instancji aplikacji, używany przy tworzeniu kontrolek i okna.
HINSTANCE hInst;

LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);

// Główna funkcja programu: rejestruje klasę okna, tworzy okno
// i uruchamia pętlę komunikatów Windows.
// hInstance identyfikuje aplikację, a nCmdShow określa sposób pokazania okna.
int WINAPI WinMain(
	_In_ HINSTANCE hInstance,
	_In_opt_ HINSTANCE hPrevInstance,
	_In_ LPSTR lpCmdLine,
	_In_ int nCmdShow
)
{
	// Przygotowuje opis klasy okna, z którego Windows korzysta przy jego tworzeniu.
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

	// Rejestruje klasę; bez tego system nie może utworzyć okna tej aplikacji.
	if (!RegisterClassEx(&wcex)) {
		MessageBox(nullptr, _T("Call to RegisterClassEx failed!"), _T("Error"), MB_ICONERROR);
		return 1;
	}

	// Zachowuje uchwyt instancji, aby pozostałe funkcje mogły go wykorzystać.
	hInst = hInstance;

	// Tworzy główne okno aplikacji o początkowym rozmiarze 750 × 500 pikseli.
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

	// Pokazuje okno zgodnie z parametrem uruchomienia i odświeża jego zawartość.
	ShowWindow(hWnd, nCmdShow);
	UpdateWindow(hWnd);

	// Pętla odbiera komunikaty systemowe i przekazuje je do procedury WndProc.
	MSG msg;
	while (GetMessage(&msg, NULL, 0, 0))
	{
		// Tłumaczy komunikaty klawiatury i przekazuje każdy komunikat do obsługi okna.
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}



	return (int)msg.wParam;
}

// Obsługuje komunikaty systemu Windows, m.in. tworzenie okna, polecenia,
// skróty klawiszowe, zmianę rozmiaru i zamykanie aplikacji.
// Parametry zawierają okno docelowe, typ komunikatu oraz jego dodatkowe dane.
LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
	// Struktury wymagane przez Windows podczas obsługi malowania okna.
	PAINTSTRUCT ps;
	HDC hdc;

	// Rejestruje skróty klawiszowe przypisane do tego okna.
	RegisterHotKey(hWnd, 1001, MOD_CONTROL | MOD_SHIFT, 'S'); // Ctrl+Shift+S: otwiera dialog „Zapisz jako”.
	RegisterHotKey(hWnd, 1002, MOD_CONTROL, 'S'); // Ctrl+S: zapisuje bieżący plik.
	RegisterHotKey(hWnd, 1003, MOD_CONTROL | MOD_SHIFT, 'O'); // Ctrl+Shift+O: otwiera plik.
	RegisterHotKey(hWnd, 1007, MOD_CONTROL | MOD_SHIFT, 'Q'); // Ctrl+Shift+Q: skrót przewidziany do zamknięcia karty.
	RegisterHotKey(hWnd, 1004, MOD_CONTROL, 'Q'); // Ctrl+Q: kończy aplikację.
	RegisterHotKey(hWnd, 1005, MOD_CONTROL | MOD_SHIFT, 'N'); // Ctrl+Shift+N: otwiera nowe okno.
	RegisterHotKey(hWnd, 1006, MOD_CONTROL, 'N'); // Ctrl+N: skrót przewidziany do utworzenia karty.
	RegisterHotKey(hWnd, 1008, MOD_CONTROL, 'TAB'); // Ctrl+Tab: skrót przewidziany do zmiany karty.
	RegisterHotKey(hWnd, 1009, MOD_CONTROL | MOD_SHIFT, 'Z'); // Ctrl+Shift+Z: ponawia zmianę.
	RegisterHotKey(hWnd, 1010, MOD_CONTROL, 'Z'); // Ctrl+Z: cofa zmianę.

	// Wybiera działanie zależnie od rodzaju komunikatu wysłanego przez Windows.
	switch (message)
	{

		case WM_CREATE: {
			// Przygotowuje dialog plików używany później przez polecenia Otwórz i Zapisz.
			// Tworzy trzy przyciski paska, z których każdy otwiera własne menu.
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
			// Tworzy wielowierszowe pole tekstowe z automatycznym przewijaniem.
			CreateWindowExW(
				WS_EX_CLIENTEDGE,
				L"EDIT", L"",
				WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL | ES_AUTOHSCROLL |
				ES_WANTRETURN | WS_VSCROLL | WS_HSCROLL,
				0, 21, 730, 400,
				hWnd, (HMENU)ID_EDIT_TEXTBOX, hInst, nullptr
			);

			// Dopasowuje kontrolki do początkowego rozmiaru obszaru klienta.
			RECT rc{};
			GetClientRect(hWnd, &rc);
			LayoutControls(hWnd, rc.right - rc.left, rc.bottom - rc.top);

			// Rozpoczyna pracę z pustą treścią i pustą historią zmian.
			currentContent.clear();
			undoStack.clear();
			redoStack.clear();

			break;
		}

		case WM_COMMAND: {
			// Powiadomienie EN_CHANGE oznacza, że użytkownik zmienił tekst edytora.
			if (LOWORD(wParam) == ID_EDIT_TEXTBOX &&
				HIWORD(wParam) == EN_CHANGE) {

				if (!isUpdatingHistory) {
					// Pomija zmiany wywołane przez Undo/Redo lub wczytywanie pliku.
					HWND hEdit = reinterpret_cast<HWND>(lParam);

					// Odczytuje aktualną treść do bufora o rozmiarze dopasowanym do tekstu.
					int length = GetWindowTextLengthW(hEdit);
					wstring newContent(
						static_cast<size_t>(length) + 1,
						L'\0'
					);

					int copied = GetWindowTextW(
						hEdit,
						newContent.data(),
						length + 1
					);

					// Usuwa niewykorzystany fragment bufora, pozostawiając skopiowane znaki.
					newContent.resize(
						copied > 0 ? static_cast<size_t>(copied) : 0
					);

					// Zapisuje poprzednią wersję, a nowa edycja unieważnia historię ponawiania.
					if (newContent != currentContent) {
						undoStack.push_back(currentContent);
						redoStack.clear();

						currentContent = std::move(newContent);
					}
				}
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
						ReadFileFromPath(hWnd, filename);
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
					Undo(hWnd);
				}
				if (cmd == ID_DROPDOWN_MENU_EDIT_REDO_BUTTON) {
					Redo(hWnd);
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

				// Wyświetla menu Opcje i zapisuje identyfikator klikniętej pozycji.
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
					MessageBoxW(hWnd, L"Notes Application\nVersion 0.0.5\nDeveloped by 0x5346", L"Info", MB_OK | MB_ICONINFORMATION);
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
					ReadFileFromPath(hWnd, filename);
					isFileOpen = true;
				}
			}
			else if (wParam == 1004) {
				PostQuitMessage(0);
			}
			else if (wParam == 1005) {
				OpenNewWindow();
			}
			else if (wParam == 1006) {
				MessageBoxW(hWnd, L"This functionality is not implemented yet.", L"Info", MB_OK | MB_ICONINFORMATION);
			}
			else if (wParam == 1007) {
				MessageBoxW(hWnd, L"This functionality is not implemented yet.", L"Info", MB_OK | MB_ICONINFORMATION);
			}
			else if (wParam == 1008) {
				MessageBoxW(hWnd, L"This functionality is not implemented yet.", L"Info", MB_OK | MB_ICONINFORMATION);
			}
			else if (wParam == 1009) {
				Redo(hWnd);
			}
			else if (wParam == 1010) {
				Undo(hWnd);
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

// Zapisuje tekst z pola edycji do pliku wskazanego przez path.
// W razie błędu otwarcia lub zapisu wyświetla komunikat.
void SaveFile(const wchar_t* path) {
	// Otwiera plik do zapisu, tworząc go lub zastępując jego dotychczasową zawartość.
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

	// Pobiera treść aktywnego edytora i przygotowuje bufor na jej znaki.
	HWND edit = GetDlgItem(GetActiveWindow(), ID_EDIT_TEXTBOX);
	int length = GetWindowTextLengthW(edit);
	vector<wchar_t> text(static_cast<size_t>(length) + 1, L'\0');
	int copied = GetWindowTextW(edit, text.data(), length + 1);
	// WriteFile przyjmuje rozmiar w bajtach, dlatego liczbę znaków mnoży się przez sizeof(wchar_t).
	DWORD bytesWritten = 0;
	DWORD bytesToWrite = static_cast<DWORD>(copied * sizeof(wchar_t));
	// Zapisuje cały bufor i zamyka uchwyt niezależnie od wyniku operacji.
	BOOL succeeded = WriteFile(file, text.data(), bytesToWrite, &bytesWritten, NULL);
	CloseHandle(file);

	// Zgłasza błąd zarówno przy nieudanym zapisie, jak i przy zapisie niepełnej liczby bajtów.
	if (!succeeded || bytesWritten != bytesToWrite) {
		MessageBoxW(GetActiveWindow(), L"Unable to write the file.", L"Error", MB_ICONERROR);
	}
	
	return;
}

// Odczytuje plik wskazany przez path i wyświetla jego treść w edytorze okna hWnd.
// Sprawdza rozmiar oraz kompletność odczytu; po wczytaniu czyści historię Undo/Redo.
void ReadFileFromPath(HWND hWnd, const wchar_t* path) {
	// Otwiera istniejący plik z prawem odczytu i pozwala innym procesom go czytać.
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
		MessageBoxW(hWnd, L"Unable to open the file for reading.", L"Error", MB_ICONERROR);
		return;
	}

	// Pobiera rozmiar w bajtach, aby przygotować odpowiednio duży bufor.
	LARGE_INTEGER fileSize{};

	if (!GetFileSizeEx(file, &fileSize)) {
		CloseHandle(file);
		MessageBoxW(hWnd, L"Unable to get the file size.", L"Error", MB_ICONERROR);
		return;
	}

	// Obsługiwany jest tylko plik mieszczący się w limicie ReadFile i zawierający
	// całkowitą liczbę znaków wchar_t.
	if (fileSize.QuadPart < 0 ||
		fileSize.QuadPart > MAXDWORD ||
		fileSize.QuadPart % sizeof(wchar_t) != 0) {

		CloseHandle(file);
		MessageBoxW(hWnd, L"Invalid or unsupported file size.", L"Error", MB_ICONERROR);
		return;
	}

	// Przelicza bajty na liczbę znaków i dodaje miejsce na końcowy znak NUL.
	size_t charCount = static_cast<size_t>(
		fileSize.QuadPart / sizeof(wchar_t)
		);

	vector<wchar_t> buffer(charCount + 1, L'\0');

	// Licznik zwróci liczbę bajtów faktycznie odczytanych przez ReadFile.
	DWORD bytesRead = 0;

	// Wczytuje zawartość do bufora i natychmiast zwalnia uchwyt pliku.
	BOOL succeeded = ReadFile(
		file,
		buffer.data(),
		static_cast<DWORD>(fileSize.QuadPart),
		&bytesRead,
		nullptr
	);

	CloseHandle(file);

	if (!succeeded || bytesRead != fileSize.QuadPart) {
		MessageBoxW(hWnd, L"Unable to read the entire file.", L"Error", MB_ICONERROR);
		return;
	}

	// Kończy bufor znakiem NUL, aby można było przekazać go jako łańcuch do Windows.
	buffer[charCount] = L'\0';

	// Pobiera uchwyt edytora, do którego zostanie wstawiona zawartość pliku.
	HWND hEdit = GetDlgItem(hWnd, ID_EDIT_TEXTBOX);

	if (!hEdit) {
		MessageBoxW(hWnd, L"Unable to find the text editor.", L"Error", MB_ICONERROR);
		return;
	}

	// Zawiesza rejestrowanie zmian, aby wczytanie pliku nie trafiło do historii Undo.
	isUpdatingHistory = true;

	BOOL textSet = SetWindowTextW(hEdit, buffer.data());

	// Ponownie włącza historię dla kolejnych zmian wprowadzanych przez użytkownika.
	isUpdatingHistory = false;

	if (!textSet) {
		MessageBoxW(hWnd, L"Unable to set the editor text.", L"Error", MB_ICONERROR);
		return;
	}

	// Uaktualnia kopię bieżącej treści i usuwa historię dotyczącą poprzedniego dokumentu.
	currentContent = buffer.data();

	undoStack.clear();
	redoStack.clear();
}

// Uruchamia kolejny proces tej aplikacji, aby otworzyć nowe okno.
// W przypadku niepowodzenia wyświetla komunikat o błędzie.
void OpenNewWindow() {
	// Przygotowuje struktury wymagane przez CreateProcessW.
	STARTUPINFOW si{};
	si.cb = sizeof(si);

	PROCESS_INFORMATION pi{};

	// Pobiera ścieżkę bieżącego pliku wykonywalnego, aby uruchomić jego kopię.
	wchar_t exePath[MAX_PATH]{};
	GetModuleFileNameW(nullptr, exePath, MAX_PATH);

	// Uruchamia drugą instancję programu bez przekazywania dodatkowych argumentów.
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

	// Proces został uruchomiony, więc zwalnia uchwyty zwrócone przez CreateProcessW.
	CloseHandle(pi.hThread);
	CloseHandle(pi.hProcess);
}

// Przygotowuje wspólną strukturę dialogu wyboru pliku do otwarcia lub zapisu.
// hWnd jest oknem właściciela dialogu, a filtr ogranicza widoczne typy plików.
void SetOpenFileParams(HWND hWnd) {
	// Zeruje strukturę, aby nie pozostały w niej ustawienia z poprzedniego użycia.
	ZeroMemory(&ofn, sizeof(ofn));
	// Ustawia wymagany rozmiar struktury i przypisuje okno właściciela dialogu.
	ofn.lStructSize = sizeof(ofn);
	ofn.hwndOwner = hWnd;
	// Wskazuje bufor ścieżki i jego pojemność; filtr wymienia obsługiwane typy plików.
	ofn.lpstrFile = filename;
	ofn.nMaxFile = static_cast<DWORD>(size(filename));
	ofn.lpstrFilter = L"Text files (*.txt)\0*.txt\0" 
					    L"Markdown (*.md)\0*.md\0" 
					    L"JavaScript (*.js)\0*.js\0" 
						L"HTML (*.html)\0*.html\0" 
						L"XML (*.xml)\0*.xml\0"
						L"XAML (*.xaml)\0*.xaml\0"
						L"JSON (*.json)\0*.json\0"
						L"CSS (*.css)\0*.css\0"
						L"Assembly (*.asm)\0*.asm\0"
						L"PowerShell (*.ps1)\0*.ps1\0"
						L"C# (*.cs)\0*.cs\0"
						L"VisualBasic (*.vb)\0*.vb\0";
	// Nie używa osobnego bufora tytułu ani wymuszonego katalogu początkowego.
	ofn.lpstrFileTitle = NULL;
	ofn.nMaxFileTitle = 0;
	ofn.lpstrInitialDir = NULL;
	// Dialog wymaga istniejącej ścieżki i pliku; przy zapisie flagę pliku można zmienić.
	ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;
}

// Przywraca poprzednią treść edytora i przenosi bieżącą treść do historii Redo.
// hWnd wskazuje okno zawierające pole edycji.
void Undo(HWND hWnd) {
	// Odnajduje edytor; bez niego lub bez poprzednich zmian nie ma czego cofać.
	HWND hEdit = GetDlgItem(hWnd, ID_EDIT_TEXTBOX);

	if (!hEdit || undoStack.empty()) {
		return;
	}

	// Zachowuje bieżącą wersję do ponowienia i pobiera ostatnią wersję z historii Undo.
	redoStack.push_back(currentContent);
	wstring previousContent = undoStack.back();
	undoStack.pop_back();

	// Ustawia cofnięty tekst bez wywoływania kolejnego wpisu historii.
	isUpdatingHistory = true;
	SetWindowTextW(hEdit, previousContent.c_str());
	isUpdatingHistory = false;
	currentContent = previousContent;
}

// Ponawia cofniętą zmianę i przenosi aktualną treść do historii Undo.
// hWnd wskazuje okno zawierające pole edycji.
void Redo(HWND hWnd) {
	// Odnajduje edytor; bez niego lub bez cofniętych zmian nie ma czego ponawiać.
	HWND hEdit = GetDlgItem(hWnd, ID_EDIT_TEXTBOX);

	if (!hEdit || redoStack.empty()) {
		return;
	}

	// Przenosi bieżącą wersję do Undo i usuwa najstarszy wpis po przekroczeniu limitu.
	undoStack.push_back(currentContent);
	if (undoStack.size() > MaxHistory) {
		undoStack.erase(undoStack.begin());
	}

	// Pobiera ostatnią wersję z historii Redo i przygotowuje ją do przywrócenia.
	wstring nextContent = redoStack.back();
	redoStack.pop_back();

	// Przywraca tekst bez dodawania tej programowej zmiany do historii Undo.
	isUpdatingHistory = true;
	SetWindowTextW(hEdit, nextContent.c_str());
	isUpdatingHistory = false;
	currentContent = nextContent;
}
