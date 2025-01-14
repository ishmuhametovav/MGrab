#include"functions.h"

bool flag = false;

void FindProcesses(std::map<std::wstring, int>& ProcessesInfo)
{
	PROCESSENTRY32W pe = { sizeof(PROCESSENTRY32W) };
	HANDLE hSnapShot;

	ProcessesInfo.clear();

	while (true) 
	{
		try
		{
			if ((hSnapShot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0)) == INVALID_HANDLE_VALUE)
				throw int{ -1 };
			if (!Process32FirstW(hSnapShot, &pe))
				throw int{ -2 };
			break;
		}
		catch (...) {/*обработка исключений*/ }
	}

	do
	{
		ProcessesInfo[pe.szExeFile] = pe.th32ProcessID;
	} while (Process32NextW(hSnapShot, &pe));

	CloseHandle(hSnapShot);
}

int GetProcessesCount()
{
	SYSTEM_INFO si = { 0 };
	GetSystemInfo(&si);
	return si.dwNumberOfProcessors;
}

bool GethProcess(HANDLE& hProcess, std::map<std::wstring, int>& ProcessesList, const std::wstring ProcessName)
{
	CloseHandle(hProcess);
	hProcess = OpenProcess(PROCESS_ALL_ACCESS, FALSE, ProcessesList[ProcessName]);
	if (hProcess == NULL)
		return false;
	return true;
}

template<typename T> void FindAddresses(const HANDLE& hProcess, const T ValueToFind, std::unordered_set<char*>& Addresses)
{
	MEMORY_BASIC_INFORMATION mbi = { 0 };
	void* address = 0;
	while (VirtualQueryEx(hProcess, address, &mbi, sizeof(MEMORY_BASIC_INFORMATION)))
	{
		if (mbi.State == MEM_COMMIT && mbi.Protect == PAGE_READWRITE)
		{
			std::unique_ptr<char> PageRegion(new char[mbi.RegionSize]);

			if (ReadProcessMemory(hProcess, mbi.BaseAddress, PageRegion.get(), mbi.RegionSize, nullptr))
				for (int i = 0; i < mbi.RegionSize; i++)
				{
					T Value = *(T*)(PageRegion.get() + i);
					if (Value == ValueToFind)
						Addresses.insert((char*)mbi.BaseAddress + i);
				}
		}
		address = (char*)mbi.BaseAddress + mbi.RegionSize;
	}
}

void AddressSearch(const HANDLE& hProcess, int TypeID, const std::wstring ValueToFind, const std::wstring ValueToCheck, std::unordered_set<char*>& Addresses)
{
	if (TypeID == 0) { GetValue<short>(ValueToCheck); FindAddresses(hProcess, GetValue<short>(ValueToFind), Addresses); }
	else if (TypeID == 1){ GetValue<int>(ValueToCheck); FindAddresses(hProcess, GetValue<int>(ValueToFind), Addresses); }
	else if (TypeID == 2) { GetValue<long>(ValueToCheck); FindAddresses(hProcess, GetValue<long>(ValueToFind), Addresses); }
	else if (TypeID == 3) { GetValue<float>(ValueToCheck); FindAddresses(hProcess, GetValue<float>(ValueToFind), Addresses); }
	else if (TypeID == 4) { GetValue<double>(ValueToCheck); FindAddresses(hProcess, GetValue<double>(ValueToFind), Addresses); }
}

template<typename T> void AddressesSelection(const HANDLE& hProcess, T ValueToFind, std::unordered_set<char*>& Addresses)
{
	std::unordered_set<char*> SelectedAddresses;
	T buffer;

	for(auto& i : Addresses)
	{
		if(ReadProcessMemory(hProcess, i, &buffer, sizeof(T), nullptr))
		{
			if (buffer == ValueToFind)
				SelectedAddresses.insert(i);
		}
	}
	if (SelectedAddresses.size() == 0) throw int{ -1 };//если 0 адресов то нужно начинать с начала
	Addresses = SelectedAddresses;
}

void ContinueSearch(const HANDLE& hProcess, int TypeID, const std::wstring ValueToFind, std::unordered_set<char*>& Addresses)
{
	if (TypeID == 0) AddressesSelection(hProcess, GetValue<short>(ValueToFind), Addresses);
	else if (TypeID == 1) AddressesSelection(hProcess, GetValue<int>(ValueToFind), Addresses);
	else if (TypeID == 2) AddressesSelection(hProcess, GetValue<long>(ValueToFind), Addresses);
	else if (TypeID == 3) AddressesSelection(hProcess, GetValue<float>(ValueToFind), Addresses);
	else if (TypeID == 4) AddressesSelection(hProcess, GetValue<double>(ValueToFind), Addresses);
}

DWORD WINAPI RewriteMemoryThread(LPVOID arg)
{
	//обработать завершение работы взламываемой программы 
	RewriteMemoryArg Arg = *(RewriteMemoryArg*)arg;
	try 
	{
		while (flag)
		{
			DWORD ExitCode;
			if (GetExitCodeProcess(Arg.hProcess, &ExitCode) && ExitCode != STILL_ACTIVE)
				throw int{ -2 };
			for (auto i : Arg.Addresses)
			{
				if (Arg.TypeID == 0) RewriteMemory<short>(Arg.hProcess, Arg.Addresses, GetValue<short>(Arg.Value));
				else if (Arg.TypeID == 1) RewriteMemory<int>(Arg.hProcess, Arg.Addresses, GetValue<int>(Arg.Value));
				else if (Arg.TypeID == 2) RewriteMemory<long>(Arg.hProcess, Arg.Addresses, GetValue<long>(Arg.Value));
				else if (Arg.TypeID == 3) RewriteMemory<float>(Arg.hProcess, Arg.Addresses, GetValue<float>(Arg.Value));
				else if (Arg.TypeID == 4) RewriteMemory<double>(Arg.hProcess, Arg.Addresses, GetValue<double>(Arg.Value));
			}
			Sleep(1);
		}
	}
	catch (...)
	{
		SendMessageW(GetDlgItem(Arg.hwnd, 1011), BM_CLICK, 0, 0);
		MessageBoxW(nullptr, L"Addresses was moved or application was closed", L"Error", MB_OK);
		return 0;
	}
	return 0;
}

std::wstring GetPathToProcess(const std::wstring Link)
{
	std::wstring Path;
	Path.resize(MAX_PATH);
	CoInitialize(nullptr);

	IShellLink* psl;
	HRESULT hr = CoCreateInstance(CLSID_ShellLink, NULL, CLSCTX_INPROC_SERVER, IID_IShellLink, (LPVOID*)&psl);

	if (SUCCEEDED(hr))
	{
		WIN32_FIND_DATA wfd;
		IPersistFile* ppf;
		hr = psl->QueryInterface(IID_IPersistFile, reinterpret_cast<LPVOID*>(&ppf));

		if (SUCCEEDED(hr))
		{
			hr = ppf->Load(Link.c_str(), STGM_READ);
			if (SUCCEEDED(hr))
			{
				hr = psl->GetPath((LPWSTR)Path.c_str(), MAX_PATH, &wfd, SLGP_UNCPRIORITY);
				if (!SUCCEEDED(hr))
				{
					ppf->Release();
					psl->Release();
					CoUninitialize();
					return L"";
				}
			}
			ppf->Release();
		}
		psl->Release();
	}
	CoUninitialize();
	return Path;
}

std::wstring GetProcessName(const HDROP& hDrop)
{
	std::wstring Name;
	Name.resize(MAX_PATH);
	DragQueryFileW(hDrop, 0, (LPWSTR)Name.c_str(), Name.size());
	if(Name.find(L".exe") == std::wstring::npos)
	{
		if (Name.find(L".lnk") == std::wstring::npos)
			throw int{ -3 };

		Name = GetPathToProcess(Name);
		if(Name == L"")
			throw int{ -4 };
	}
	return Name;
}

void GethProcess(HANDLE& hProcess, const std::wstring path)
{
	CloseHandle(hProcess);
	STARTUPINFOW si = { 0 };
	PROCESS_INFORMATION pi = { 0 };
	if (!CreateProcessW(path.c_str(), nullptr, nullptr, nullptr, FALSE, DETACHED_PROCESS, 
		nullptr, path.substr(0, path.rfind(L'\\')).c_str(), &si, &pi))
	{
		hProcess = NULL;
		throw int{ -2 };
	}
	if (!DuplicateHandle(GetCurrentProcess(), pi.hProcess, 
		GetCurrentProcess(), &hProcess, NULL, TRUE, DUPLICATE_SAME_ACCESS))
		throw int{ -3 };

	CloseHandle(pi.hProcess);
	CloseHandle(pi.hThread);
}