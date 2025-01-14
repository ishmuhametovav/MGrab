#pragma once
#include<Windows.h>
#include<vector>
#include<array>
#include<string>
#include<map>
#include<unordered_set>
#include"ObjectIDs.h"
#include<sstream>

#pragma comment(linker,"\"/manifestdependency:type='win32' \
name='Microsoft.Windows.Common-Controls' version='6.0.0.0' \
processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

WNDCLASSEXW CreateWindowClass(LPCWSTR ClassName, LRESULT (CALLBACK *WinProc)
	(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam));
void CreateMainWindow(HINSTANCE hInstance, std::wstring ClassName, std::wstring WindowName, DWORD Style);
void UpdateProcessesList(const HWND hComboBox, const std::map<std::wstring, int>& ProcessesInfo);
void EnableControls(const std::vector<HWND>& arr, BOOL Enable);
void SetCheckBox(const HWND hCheckBox);
void GetEditText(HWND hwnd, std::array<std::wstring, 2>& arr);
void ShowAddresses(const HWND& hwnd, const std::unordered_set<char*>& Addresses,
	INT_PTR(CALLBACK* DlgProc)(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam));