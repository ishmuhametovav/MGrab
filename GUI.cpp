#include"GUI.h"

WNDCLASSEXW CreateWindowClass(LPCWSTR ClassName, LRESULT(CALLBACK* WinProc)
	(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam))
{
	WNDCLASSEXW wc = { };
		
		wc.cbSize = sizeof(WNDCLASSEXW);
		wc.lpszClassName = ClassName;
		wc.lpfnWndProc = WinProc;
		wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
		wc.hIcon = LoadIconW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(IDI_ICON1));

	RegisterClassExW(&wc);

	return wc;
}

void EnableControls(const std::vector<HWND>& arr, BOOL Enable)
{
	for (auto& i : arr)
		EnableWindow(i, Enable);
}

void InitControls(std::array<HWND, 9>& hControls, HWND hwnd)
{
	HFONT hFont = CreateFontW(16, 6, 0, 0, 400, FALSE, FALSE, FALSE, OEM_CHARSET,
		OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, PROOF_QUALITY, DEFAULT_PITCH | FF_SWISS, nullptr);

	HFONT hComboBoxFont = CreateFontW(13, 4, 0, 0, 400, FALSE, FALSE, FALSE, OEM_CHARSET,//выглядит нехорошо)
		OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, PROOF_QUALITY, DEFAULT_PITCH | FF_SWISS, nullptr);

	std::wstring ValueRanges[] = { L"short", L"int", L"long", L"float", L"double" };

	for (int i = 0; i < hControls.size(); i++)
		SendMessageW(hControls[i], WM_SETFONT, reinterpret_cast<WPARAM>(hFont), TRUE);
	SendMessageW(hControls[3], WM_SETFONT, reinterpret_cast<WPARAM>(hComboBoxFont), TRUE);

	for (auto& i : ValueRanges)
		SendMessageW(hControls[4], CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(i.c_str()));
	SendMessageW(hControls[4], CB_SETCURSEL, 1, 0);

	EnableControls({ hControls[0], hControls[1], hControls[2] }, FALSE);
}

void CreateContols(HINSTANCE hInstance, HWND hwnd)
{
	std::array<HWND,9> hControls;

	struct { std::wstring Type, Text; int x, y, dx, dy; DWORD Style, ID; } const args[9] = { {L"button", L"Start search", 12, 154, 190, 30, 0, ID_BUTTON1},
	{L"button", L"Apply changes", 12, 190, 190, 30, 0, ID_BUTTON2}, {L"button", L"Pull of addresses", 12, 239, 190, 30, 0, ID_BUTTON3}, /*{L"button", L"Update", 167, 12, 25, 25, 0, ID_BUTTON4},*/
	{L"combobox", L"", 12, 12, 190, 21, CBS_DROPDOWNLIST  | WS_VSCROLL, ID_COMBOBOX1}, {L"combobox", L"", 12, 39, 190, 21, CBS_DROPDOWNLIST, ID_COMBOBOX2},
	{L"edit", L"Value to find", 12, 66, 190, 20, WS_BORDER, ID_EDIT1}, {L"edit", L"New value", 12, 119, 190, 20, WS_BORDER, ID_EDIT2}, {L"static", L"Addresses count: ",  12, 223, 190, 13, 0, ID_STATIC},
	{L"button", L"Always update this value", 12, 96, 190, 17, BS_CHECKBOX, ID_CHECKBOX}};

	for (int i = 0; i < hControls.size(); i++)
		hControls[i] = CreateWindowExW(0, args[i].Type.c_str(), args[i].Text.c_str(), WS_VISIBLE | WS_CHILD | args[i].Style, args[i].x, args[i].y,
			args[i].dx, args[i].dy, hwnd, reinterpret_cast<HMENU>(args[i].ID), hInstance, nullptr);

	InitControls(hControls, hwnd);
}

void CreateMainWindow(HINSTANCE hInstance, std::wstring ClassName, std::wstring WindowName, DWORD Style)
{
	HWND hwnd = CreateWindowExW(0, ClassName.c_str(), WindowName.c_str(), Style,
		CW_USEDEFAULT, CW_USEDEFAULT, 230, 320, nullptr, nullptr, hInstance, nullptr);

	CreateContols(hInstance, hwnd);
	DragAcceptFiles(hwnd, TRUE);
	setlocale(LC_ALL, "Russian");
	ShowWindow(hwnd, SW_SHOWNORMAL);

}

void UpdateProcessesList(const HWND hComboBox, const std::map<std::wstring, int>& ProcessesInfo)
{
	SendMessage(hComboBox, CB_RESETCONTENT, 0, 0);

	for(auto it = ProcessesInfo.begin(); it != ProcessesInfo.end(); ++it)
		SendMessageW(hComboBox, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(it->first.c_str()));
}

void SetCheckBox(const HWND hCheckBox) 
{
	if (SendMessage(hCheckBox, BM_GETCHECK, 0, 0) == TRUE)
		SendMessage(hCheckBox, BM_SETCHECK, BST_UNCHECKED, 0);
	else
		SendMessage(hCheckBox, BM_SETCHECK, BST_CHECKED, 0);
}

void GetEditText(HWND hwnd, std::array<std::wstring, 2>& arr)
{
	arr[0].resize(100);arr[1].resize(100);
	HWND hEdit1 = FindWindowExW(hwnd, NULL, L"edit", NULL);
	HWND hEdit2 = FindWindowExW(hwnd, hEdit1, L"edit", NULL);
	GetWindowTextW(reinterpret_cast<HWND>(hEdit1), (LPWSTR)arr[0].c_str(), arr[0].size());
	GetWindowTextW(reinterpret_cast<HWND>(hEdit2), (LPWSTR)arr[1].c_str(), arr[1].size());
}

void ShowAddresses(const HWND& hwnd, const std::unordered_set<char*>& Addresses, 
	INT_PTR(CALLBACK* DlgProc)(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam))
{
	std::string AddressesList;
	for (auto i : Addresses)
	{
		std::stringstream ss;
		ss << std::hex << reinterpret_cast<DWORD>(i);
		AddressesList += ss.str();
		AddressesList += "\r\n";
	}
	DialogBoxParamA(GetModuleHandleA(NULL), MAKEINTRESOURCEA(ID_DIALOG1), hwnd, DlgProc, (LPARAM)AddressesList.c_str());
}