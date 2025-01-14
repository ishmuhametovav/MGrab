#include"EveryThing.h"

LRESULT CALLBACK WinProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
INT_PTR CALLBACK DlgProc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam);

int APIENTRY wWinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrevInstance, _In_ PWSTR pCmdLine, _In_ int nCmdShow)
{
	WNDCLASSEXW wc = CreateWindowClass(L"Main Window", WinProc);

	CreateMainWindow(hInstance, wc.lpszClassName, L"MGrab", WS_OVERLAPPEDWINDOW^WS_THICKFRAME^WS_MAXIMIZEBOX);

	MSG msg;
	while(GetMessageW(&msg, nullptr, 0, 0))
	{
		TranslateMessage(&msg);
		DispatchMessageW(&msg);
	}
	return 0;
}

LRESULT CALLBACK WinProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	static HANDLE hProcess = NULL;
	static std::map<std::wstring, int> ProcessesInfo;
	static std::unordered_set<char*> Addresses;
	static bool IsClicked{ false };//желательно все это делать не статическими 

	if (msg == WM_CTLCOLORSTATIC)
	{
		return reinterpret_cast<LRESULT>(GetStockObject(HOLLOW_BRUSH));
	}
	else if (msg == WM_DROPFILES)
	{
		try
		{

			std::wstring path = GetProcessName(reinterpret_cast<HDROP>(wParam));
			GethProcess(hProcess, path);

			SendMessageW(GetDlgItem(hwnd, ID_COMBOBOX1), CB_RESETCONTENT, 0, 0);

			SendMessageW(GetDlgItem(hwnd, ID_COMBOBOX1), CB_ADDSTRING, 0, 
				reinterpret_cast<LPARAM>(path.substr(path.rfind(L'\\') + 1).c_str()));

			SendMessageW(GetDlgItem(hwnd, ID_COMBOBOX1), CB_SETCURSEL, 0, 0);

			EnableControls({ FindWindowExW(hwnd, NULL, L"button", L"Start search") }, TRUE);
		}
		catch(...)
		{
			EnableControls({ FindWindowExW(hwnd, NULL, L"button", L"Start search") }, FALSE);
			MessageBoxW(hwnd, L"Incorrect input", L"Error", MB_OK);
		}
	}
	else if(msg == WM_COMMAND)
	{
		if (LOWORD(wParam) == ID_COMBOBOX1)
		{
			if (HIWORD(wParam) == CBN_DROPDOWN)
			{
				FindProcesses(ProcessesInfo);
				UpdateProcessesList(reinterpret_cast<HWND>(lParam), ProcessesInfo);
			}
			else if (HIWORD(wParam) == CBN_SELCHANGE)//тут возможно вынести это в отдельные функции/функцию
			{
				std::unique_ptr<wchar_t> ProcessName(new wchar_t[50]);
				GetWindowTextW(reinterpret_cast<HWND>(lParam), ProcessName.get(), 50);

				if (!GethProcess(hProcess, ProcessesInfo, ProcessName.get()))
				{
					MessageBoxW(hwnd, L"Can't open this process. Try again", L"Error", MB_OK);
					SendMessageW(reinterpret_cast<HWND>(lParam), CB_RESETCONTENT, 0, 0);
					EnableControls({ FindWindowExW(hwnd, NULL, L"button", L"Start search") }, FALSE);
				}
				else
					EnableControls({FindWindowExW(hwnd, NULL, L"button", L"Start search")}, TRUE);
			}
		}
		else if (LOWORD(wParam) == ID_BUTTON1)
		{
			DragAcceptFiles(hwnd, FALSE);
			int TypeID = SendMessage(GetDlgItem(hwnd, ID_COMBOBOX2), CB_GETCURSEL, 0, 0);
			std::array<std::wstring, 2> sValues;
			GetEditText(hwnd, sValues);

			DWORD ExitCode;
			if(GetExitCodeProcess(hProcess, &ExitCode) && ExitCode != STILL_ACTIVE)
			{//нужно в отдельную функцию 
				IsClicked = false;
				Addresses.clear();

				EnableControls({ GetDlgItem(hwnd, ID_BUTTON2), GetDlgItem(hwnd, ID_BUTTON3) }, FALSE);
				EnableControls({ GetDlgItem(hwnd, ID_COMBOBOX1), GetDlgItem(hwnd, ID_COMBOBOX2),
					GetDlgItem(hwnd, ID_EDIT2), GetDlgItem(hwnd, ID_BUTTON4) }, TRUE);

				SetWindowTextW(GetDlgItem(hwnd, ID_BUTTON1), L"Start search");

				DragAcceptFiles(hwnd, TRUE);
				MessageBoxW(hwnd, L"Process was closed", L"Error", MB_OK);
				return 0;
			}

			if (!IsClicked) 
			{
				try
				{
					AddressSearch(hProcess, TypeID, sValues[0], sValues[1], Addresses);

					EnableControls({ GetDlgItem(hwnd, ID_BUTTON2), GetDlgItem(hwnd, ID_BUTTON3)}, TRUE);
					EnableControls({ GetDlgItem(hwnd, ID_COMBOBOX1), GetDlgItem(hwnd, ID_COMBOBOX2),
						GetDlgItem(hwnd, ID_EDIT2), GetDlgItem(hwnd, ID_BUTTON4) }, FALSE);

					SetWindowTextW(GetDlgItem(hwnd, ID_BUTTON1), L"Continue search");
					SetWindowTextW(FindWindowExW(hwnd, nullptr, L"static", nullptr), 
						(L"Addresses count: " + std::to_wstring(Addresses.size())).c_str());
					MessageBoxW(hwnd, L"Keep searching until the addresses count is 1", L"Search", MB_OK);
					IsClicked = true;
				}
				catch (...){ MessageBoxW(hwnd, L"Incorrect data", L"Error", MB_OK); }
			}
			else
			{
				try
				{
					ContinueSearch(hProcess, TypeID, sValues[0], Addresses);
					SetWindowTextW(GetDlgItem(hwnd, ID_STATIC), L"Addresses count:                                              ");
					SetWindowTextW(GetDlgItem(hwnd, ID_STATIC), (L"Addresses count: " + std::to_wstring(Addresses.size())).c_str());
				}
				catch(...){ MessageBoxW(hwnd, L"Incorrect data", L"Error", MB_OK); }
			}
		}
		else if (LOWORD(wParam) == ID_BUTTON2)
		{
			int TypeID = SendMessage(GetDlgItem(hwnd, ID_COMBOBOX2), CB_GETCURSEL, 0, 0);
			std::array<std::wstring, 2> sValues;
			GetEditText(hwnd, sValues);

			if(SendMessageW(GetDlgItem(hwnd, ID_CHECKBOX), BM_GETCHECK, 0, 0) == TRUE)
			{	
				static HANDLE hRewriteMemoryThread = NULL;//также будет нужно предусмотреть вариант неожиданного завершения программы
				flag = flag == false ? true : false;
				try 
				{
					if(flag)
					{
						RewriteMemoryArg Arg = {hProcess, hwnd, Addresses, TypeID, sValues[1]};
						hRewriteMemoryThread = CreateThread(nullptr, 0, RewriteMemoryThread, &Arg, 0, NULL);

						EnableWindow(GetDlgItem(hwnd, ID_CHECKBOX), FALSE);
						SetWindowTextW(GetDlgItem(hwnd, ID_BUTTON2), L"Stop update value");
						return 0;
					}
					else 
					{
						CloseHandle(hRewriteMemoryThread);

						EnableWindow(GetDlgItem(hwnd, ID_CHECKBOX), TRUE);
						SetWindowTextW(GetDlgItem(hwnd, ID_BUTTON2), L"Apply changes");
					}
				}
				catch(...)
				{
					MessageBoxW(hwnd, L"This program could rewrite this memory or destroy pages!", L"Error", MB_OK);
				}
			}
			else
			{
				try 
				{
					DWORD ExitCode;
					if (GetExitCodeProcess(hProcess, &ExitCode) && ExitCode != STILL_ACTIVE)
						throw int{ -5 };

					if (TypeID == 0) RewriteMemory(hProcess, Addresses, GetValue<short>(sValues[1]));
					else if (TypeID == 1) RewriteMemory(hProcess, Addresses, GetValue<int>(sValues[1]));
					else if (TypeID == 2) RewriteMemory(hProcess, Addresses, GetValue<long>(sValues[1]));
					else if (TypeID == 3) RewriteMemory(hProcess, Addresses, GetValue<float>(sValues[1]));
					else if (TypeID == 4) RewriteMemory(hProcess, Addresses, GetValue<double>(sValues[1]));
					//теперь нужно востановить состояние программы
				}
				catch(...)
				{
					MessageBoxW(hwnd, L"This program could rewrite this memory or destroy pages!", L"Error", MB_OK);
				}

			}
			EnableControls({ GetDlgItem(hwnd, ID_BUTTON2), GetDlgItem(hwnd, ID_BUTTON3) }, FALSE);
			EnableControls({ GetDlgItem(hwnd, ID_COMBOBOX1), GetDlgItem(hwnd, ID_COMBOBOX2),
				GetDlgItem(hwnd, ID_EDIT2), GetDlgItem(hwnd, ID_BUTTON4) }, TRUE);
			SetWindowTextW(GetDlgItem(hwnd, ID_BUTTON1), L"Start search");
			DragAcceptFiles(hwnd, TRUE);
			IsClicked = false;
			Addresses.clear();
		}
		else if (LOWORD(wParam) == ID_BUTTON3)
		{
			ShowAddresses(hwnd, Addresses, DlgProc);
		}
		else if (LOWORD(wParam) == ID_EDIT1)
		{
			
		}
		else if (LOWORD(wParam) == ID_EDIT2)
		{
			
		}
		else if (LOWORD(wParam) == ID_CHECKBOX) 
		{
			SetCheckBox(reinterpret_cast<HWND>(lParam));
		}

	}

	else if (msg == WM_DESTROY) 
	{
		flag = false;//выключаем поток
		PostQuitMessage(0);
	}

	else return DefWindowProcW(hwnd, msg, wParam, lParam);
}

INT_PTR CALLBACK DlgProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	if (msg == WM_INITDIALOG)
	{
		SetDlgItemTextA(hwnd, IDD_EDIT1, (LPCSTR)lParam);
		return TRUE;
	}
	else if (msg == WM_COMMAND && LOWORD(wParam) == IDCANCEL)
	{
		EndDialog(hwnd, 0);
		return TRUE;
	}
	else return FALSE;
}

