#pragma once
#include<Windows.h>
#include<TlHelp32.h>
#include<ShlObj.h>
#include<string>
#include<map>
#include<memory>
#include<algorithm>
#include<sstream>
#include<unordered_set>

extern bool flag;

struct RewriteMemoryArg
{
	HANDLE hProcess;
	HWND hwnd;
	std::unordered_set<char*>& Addresses;
	int TypeID;
	std::wstring Value;
};

void FindProcesses(std::map<std::wstring, int>& ProcessesInfo);
bool GethProcess(HANDLE& hProcess, std::map<std::wstring, int>& ProcessesList, const std::wstring ProcessName);

template<typename T> T GetValue(const std::wstring& sValue)
{
	if (!std::all_of(sValue.begin(), sValue.end(), [](wchar_t c) {return iswdigit(c) || c == L'.' || c == '\0';}))
	{
		throw int{ -1 };
	}
	std::wistringstream wss(sValue);
	T Value;
	wss >> Value;
	return Value;
}

void AddressSearch(const HANDLE& hProcess, int TypeID, const std::wstring ValueToFind, const std::wstring ValueToCheck, std::unordered_set<char*>& Addresses);
void ContinueSearch(const HANDLE& hProcess, int TypeID, const std::wstring ValueToFind, std::unordered_set<char*>& Addresses);

template<typename T>void RewriteMemory(const HANDLE& hProcess, const std::unordered_set<char*>& Addresses, const T Value)
{
	for (auto i : Addresses)
		if (!WriteProcessMemory(hProcess, i, &Value, sizeof(T), nullptr))
			throw int{ -2 };
}

DWORD WINAPI RewriteMemoryThread(LPVOID arg);

std::wstring GetProcessName(const HDROP& hDrop);

void GethProcess(HANDLE& hProcess, const std::wstring path);