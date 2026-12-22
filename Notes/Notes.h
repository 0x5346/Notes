// Notes.h: plik dołączany dla standardowych systemowych plików dołączanych,
// lub pliki dołączane specyficzne dla projektu.

#pragma once
#include <cstddef>
#include <Windows.h>
#include <commdlg.h>

inline constexpr std::size_t TextBufferSize = 1024;

void SaveFile(const wchar_t* filePath);
void ReadFile(const wchar_t* filePath);
void SetOpenFileParams(HWND hWnd);



extern wchar_t filename[MAX_PATH];
extern OPENFILENAMEW ofn;


// TODO: W tym miejscu przywołaj dodatkowe nagłówki wymagane przez program.
