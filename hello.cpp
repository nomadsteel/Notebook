#include <windows.h>
#include <commdlg.h>
#include <string>
#include <vector>
#include <fstream>

constexpr int ID_EDIT = 101;
constexpr int IDM_FILE_NEW = 200;
constexpr int IDM_FILE_OPEN = 201;
constexpr int IDM_FILE_SAVE = 202;
constexpr int IDM_FILE_SAVEAS = 203;
constexpr int IDM_FILE_EXIT = 204;
constexpr int IDM_EDIT_UNDO = 300;
constexpr int IDM_EDIT_CUT = 301;
constexpr int IDM_EDIT_COPY = 302;
constexpr int IDM_EDIT_PASTE = 303;
constexpr int IDM_EDIT_DELETE = 304;
constexpr int IDM_EDIT_SELECTALL = 305;
constexpr int IDM_HELP_ABOUT = 400;

HWND g_hEdit = nullptr;
bool g_isModified = false;
std::wstring g_filePath;

bool DoSave(HWND hwnd, bool saveAs);

void UpdateWindowTitle(HWND hwnd)
{
    std::wstring title = L"Untitled - WinNotepad";
    if (!g_filePath.empty())
        title = g_filePath + L" - WinNotepad";
    if (g_isModified)
        title = L"*" + title;
    SetWindowTextW(hwnd, title.c_str());
}

bool SaveTextToFile(const std::wstring& path, const std::wstring& text)
{
    int utf8Length = WideCharToMultiByte(CP_UTF8, 0, text.c_str(), -1, nullptr, 0, nullptr, nullptr);
    if (utf8Length == 0)
        return false;

    std::vector<char> buffer(utf8Length);
    WideCharToMultiByte(CP_UTF8, 0, text.c_str(), -1, buffer.data(), utf8Length, nullptr, nullptr);

    HANDLE hFile = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hFile == INVALID_HANDLE_VALUE)
        return false;

    DWORD bytesWritten;
    bool success = WriteFile(hFile, buffer.data(), static_cast<DWORD>(utf8Length - 1), &bytesWritten, nullptr) != FALSE;
    CloseHandle(hFile);
    return success;
}

bool LoadTextFromFile(const std::wstring& path, std::wstring& outText)
{
    HANDLE hFile = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hFile == INVALID_HANDLE_VALUE)
        return false;

    LARGE_INTEGER size;
    if (!GetFileSizeEx(hFile, &size) || size.QuadPart > INT_MAX)
    {
        CloseHandle(hFile);
        return false;
    }

    std::vector<BYTE> buffer(static_cast<size_t>(size.QuadPart));
    DWORD bytesRead;
    bool success = ReadFile(hFile, buffer.data(), static_cast<DWORD>(size.QuadPart), &bytesRead, nullptr) != FALSE;
    CloseHandle(hFile);
    if (!success)
        return false;

    int wideLength = MultiByteToWideChar(CP_UTF8, 0, reinterpret_cast<char*>(buffer.data()), bytesRead, nullptr, 0);
    if (wideLength == 0)
        return false;

    outText.resize(wideLength);
    MultiByteToWideChar(CP_UTF8, 0, reinterpret_cast<char*>(buffer.data()), bytesRead, &outText[0], wideLength);
    return true;
}

bool PromptSaveIfModified(HWND hwnd)
{
    if (!g_isModified)
        return true;

    int result = MessageBoxW(hwnd,
        L"The text has changed. Do you want to save your changes?",
        L"WinNotepad",
        MB_YESNOCANCEL | MB_ICONQUESTION);

    if (result == IDCANCEL)
        return false;

    if (result == IDYES)
    {
        return DoSave(hwnd, false);
    }

    return true;
}

bool DoSave(HWND hwnd, bool saveAs)
{
    if (g_filePath.empty() || saveAs)
    {
        wchar_t fileName[MAX_PATH] = L"";
        OPENFILENAMEW ofn{};
        ofn.lStructSize = sizeof(ofn);
        ofn.hwndOwner = hwnd;
        ofn.lpstrFilter = L"Text Files (*.txt)\0*.txt\0All Files (*.*)\0*.*\0\0";
        ofn.lpstrFile = fileName;
        ofn.nMaxFile = MAX_PATH;
        ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
        ofn.lpstrDefExt = L"txt";

        if (!GetSaveFileNameW(&ofn))
            return false;

        g_filePath = fileName;
    }

    int length = GetWindowTextLengthW(g_hEdit);
    std::wstring text(length + 1, L'\0');
    GetWindowTextW(g_hEdit, &text[0], static_cast<int>(text.size()));
    text.resize(length);

    if (!SaveTextToFile(g_filePath, text))
    {
        MessageBoxW(hwnd, L"Unable to save file.", L"Error", MB_OK | MB_ICONERROR);
        return false;
    }

    g_isModified = false;
    UpdateWindowTitle(hwnd);
    return true;
}

bool DoOpen(HWND hwnd)
{
    if (!PromptSaveIfModified(hwnd))
        return false;

    wchar_t fileName[MAX_PATH] = L"";
    OPENFILENAMEW ofn{};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd;
    ofn.lpstrFilter = L"Text Files (*.txt)\0*.txt\0All Files (*.*)\0*.*\0\0";
    ofn.lpstrFile = fileName;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;

    if (!GetOpenFileNameW(&ofn))
        return false;

    std::wstring text;
    if (!LoadTextFromFile(fileName, text))
    {
        MessageBoxW(hwnd, L"Unable to open file.", L"Error", MB_OK | MB_ICONERROR);
        return false;
    }

    g_filePath = fileName;
    SetWindowTextW(g_hEdit, text.c_str());
    g_isModified = false;
    UpdateWindowTitle(hwnd);
    return true;
}

void DoNew(HWND hwnd)
{
    if (!PromptSaveIfModified(hwnd))
        return;

    g_filePath.clear();
    SetWindowTextW(g_hEdit, L"");
    g_isModified = false;
    UpdateWindowTitle(hwnd);
}

void DoAbout(HWND hwnd)
{
    MessageBoxW(hwnd,
        L"WinNotepad\nA simple Notepad-style editor built with Win32 API.",
        L"About WinNotepad",
        MB_OK | MB_ICONINFORMATION);
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    switch (uMsg)
    {
    case WM_CREATE:
    {
        g_hEdit = CreateWindowExW(0, L"EDIT", L"",
            WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_AUTOHSCROLL | ES_AUTOVSCROLL | ES_WANTRETURN | WS_BORDER,
            0, 0, 0, 0,
            hwnd, reinterpret_cast<HMENU>(static_cast<INT_PTR>(ID_EDIT)), nullptr, nullptr);

        HMENU hMenu = CreateMenu();
        HMENU hFileMenu = CreatePopupMenu();
        AppendMenuW(hFileMenu, MF_STRING, IDM_FILE_NEW, L"&New\tCtrl+N");
        AppendMenuW(hFileMenu, MF_STRING, IDM_FILE_OPEN, L"&Open...\tCtrl+O");
        AppendMenuW(hFileMenu, MF_STRING, IDM_FILE_SAVE, L"&Save\tCtrl+S");
        AppendMenuW(hFileMenu, MF_STRING, IDM_FILE_SAVEAS, L"Save &As...");
        AppendMenuW(hFileMenu, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(hFileMenu, MF_STRING, IDM_FILE_EXIT, L"E&xit");
        AppendMenuW(hMenu, MF_POPUP, reinterpret_cast<UINT_PTR>(hFileMenu), L"&File");

        HMENU hEditMenu = CreatePopupMenu();
        AppendMenuW(hEditMenu, MF_STRING, IDM_EDIT_UNDO, L"&Undo\tCtrl+Z");
        AppendMenuW(hEditMenu, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(hEditMenu, MF_STRING, IDM_EDIT_CUT, L"Cu&t\tCtrl+X");
        AppendMenuW(hEditMenu, MF_STRING, IDM_EDIT_COPY, L"&Copy\tCtrl+C");
        AppendMenuW(hEditMenu, MF_STRING, IDM_EDIT_PASTE, L"&Paste\tCtrl+V");
        AppendMenuW(hEditMenu, MF_STRING, IDM_EDIT_DELETE, L"&Delete\tDel");
        AppendMenuW(hEditMenu, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(hEditMenu, MF_STRING, IDM_EDIT_SELECTALL, L"Select &All\tCtrl+A");
        AppendMenuW(hMenu, MF_POPUP, reinterpret_cast<UINT_PTR>(hEditMenu), L"&Edit");

        HMENU hHelpMenu = CreatePopupMenu();
        AppendMenuW(hHelpMenu, MF_STRING, IDM_HELP_ABOUT, L"&About");
        AppendMenuW(hMenu, MF_POPUP, reinterpret_cast<UINT_PTR>(hHelpMenu), L"&Help");

        SetMenu(hwnd, hMenu);
        UpdateWindowTitle(hwnd);
        return 0;
    }
    case WM_SIZE:
    {
        if (g_hEdit)
            MoveWindow(g_hEdit, 0, 0, LOWORD(lParam), HIWORD(lParam), TRUE);
        return 0;
    }
    case WM_COMMAND:
    {
        switch (LOWORD(wParam))
        {
        case IDM_FILE_NEW:
            DoNew(hwnd);
            break;
        case IDM_FILE_OPEN:
            DoOpen(hwnd);
            break;
        case IDM_FILE_SAVE:
            if (!DoSave(hwnd, false))
                return 0;
            break;
        case IDM_FILE_SAVEAS:
            DoSave(hwnd, true);
            break;
        case IDM_FILE_EXIT:
            SendMessageW(hwnd, WM_CLOSE, 0, 0);
            break;
        case IDM_EDIT_UNDO:
            SendMessageW(g_hEdit, EM_UNDO, 0, 0);
            break;
        case IDM_EDIT_CUT:
            SendMessageW(g_hEdit, WM_CUT, 0, 0);
            break;
        case IDM_EDIT_COPY:
            SendMessageW(g_hEdit, WM_COPY, 0, 0);
            break;
        case IDM_EDIT_PASTE:
            SendMessageW(g_hEdit, WM_PASTE, 0, 0);
            break;
        case IDM_EDIT_DELETE:
            SendMessageW(g_hEdit, WM_CLEAR, 0, 0);
            break;
        case IDM_EDIT_SELECTALL:
            SendMessageW(g_hEdit, EM_SETSEL, 0, -1);
            break;
        case IDM_HELP_ABOUT:
            DoAbout(hwnd);
            break;
        case ID_EDIT:
            if (HIWORD(wParam) == EN_CHANGE)
            {
                if (!g_isModified)
                {
                    g_isModified = true;
                    UpdateWindowTitle(hwnd);
                }
            }
            break;
        }
        return 0;
    }
    case WM_CLOSE:
    {
        if (PromptSaveIfModified(hwnd))
            DestroyWindow(hwnd);
        return 0;
    }
    case WM_DESTROY:
    {
        PostQuitMessage(0);
        return 0;
    }
    }

    if (uMsg == WM_COMMAND && HIWORD(wParam) == EN_CHANGE && LOWORD(wParam) == ID_EDIT)
    {
        if (!g_isModified)
        {
            g_isModified = true;
            UpdateWindowTitle(hwnd);
        }
    }

    return DefWindowProcW(hwnd, uMsg, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int nCmdShow)
{
    const wchar_t CLASS_NAME[] = L"WinNotepadClass";

    WNDCLASSW wc{};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(IDC_ARROW));
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);

    if (!RegisterClassW(&wc))
        return 0;

    HWND hwnd = CreateWindowExW(0, CLASS_NAME, L"WinNotepad", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 800, 600,
        nullptr, nullptr, hInstance, nullptr);

    if (!hwnd)
        return 0;

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    return static_cast<int>(msg.wParam);
}
