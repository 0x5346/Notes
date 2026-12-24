// Notes.h: plik dołączany dla standardowych systemowych plików dołączanych,
// lub pliki dołączane specyficzne dla projektu.

#pragma once
#include <cstddef>
#include <Windows.h>
#include <commdlg.h>
#include <stdexcept>
#include <vector>
#include <string>
#include <deque>

using namespace std;


void SaveFile(const wchar_t* filePath);
void ReadFileFromPath(HWND hWnd, const wchar_t* filePath);
void SetOpenFileParams(HWND hWnd);
void OpenNewWindow();

void Redo(HWND hWnd);
void Undo(HWND hWnd);

extern wchar_t filename[MAX_PATH];
extern OPENFILENAMEW ofn;


// TODO: W tym miejscu przywołaj dodatkowe nagłówki wymagane przez program.
