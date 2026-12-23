// Notes.h: plik dołączany dla standardowych systemowych plików dołączanych,
// lub pliki dołączane specyficzne dla projektu.

#pragma once
#include <cstddef>
#include <Windows.h>
#include <commdlg.h>
#include <stdexcept>
#include <vector>

inline size_t TextBufferSize = 1;

void SaveFile(const wchar_t* filePath);
void ReadFileFromPath(const wchar_t* filePath);
void SetOpenFileParams(HWND hWnd);
void OpenNewWindow();



extern wchar_t filename[MAX_PATH];
extern OPENFILENAMEW ofn;


// TODO: W tym miejscu przywołaj dodatkowe nagłówki wymagane przez program.
