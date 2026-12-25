// Windows Terminal Here: installer / uninstaller (x64)
// MSVC:  cl /EHsc /O2 /DUNICODE /D_UNICODE WindowsTerminalHere.cpp
// MinGW: g++ -O2 -municode -mwindows -static WindowsTerminalHere.cpp -o WindowsTerminalHere.exe -lgdi32 -lshell32 -ladvapi32
#ifndef UNICODE
#define UNICODE
#define _UNICODE
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#include <windows.h>
#include <shellapi.h>
#include <appmodel.h>
#include <wchar.h>
#include <string>
#include <vector>
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "advapi32.lib")

using std::wstring;

#define TITLE L"Windows Terminal Here 0.1"
static const wchar_t* UNKEY = L"Software\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\WindowsTerminalHere";
static const wchar_t* ROOTS[] = { L"Directory\\Shell\\", L"Directory\\Background\\Shell\\", L"Drive\\Shell\\" };
#define BLUE RGB(0, 95, 184)
#define TEXT_COLOR RGB(25, 25, 25)
#define RED RGB(200, 0, 0)
#define INTRO L"WARNING: This changes the Windows registry.\n"
#define RISK L"USE AT YOUR OWN RISK.\n"
enum { ID_YES = 101, ID_NO, ID_EXIT, ID_ABOUT, ID_LINK };

typedef struct { const wchar_t *body; int done, result; } Dialog;

static int dpi = 96;
static HFONT bodyFont, headFont, buttonFont;

static int S(int v) { return MulDiv(v, dpi, 96); }

static HFONT MakeFont(int pt, int weight, const wchar_t *face)
{
    return CreateFontW(-MulDiv(pt, dpi, 72), 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET,
                       0, 0, CLEARTYPE_QUALITY, 0, face);
}

static int ShowDialog(HWND owner, const wchar_t *caption, const wchar_t *body,
                      const wchar_t *yes, const wchar_t *no, BOOL menu);

static void ShowAbout(HWND owner)
{
    ShowDialog(owner, L"About This Program", L"Written By: C Williams \nBased on code by Scott Hanselman (shanselman) \nVersion: 0.1",
               L"OK", NULL, FALSE);
}

static void ShowChanges(HWND owner)
{
    ShowDialog(owner, L"What This Changes",
        L"For all users of this computer:\n\n"
        L"Keys named WindowsTerminalHere and\n"
        L"WindowsTerminalHereAdmin under\n"
        L"HKLM\\Software\\Classes, in:\n"
        L"Directory\\Shell\n"
        L"Directory\\Background\\Shell\n"
        L"Drive\\Shell\n\n"
        L"An Apps && features entry under HKLM, and a copy of this program in "
        L"Program Files\\WindowsTerminalHere.\n\n"
        L"Uninstall removes these, and the .inf file left by the old installer.",
        L"OK", NULL, FALSE);
}

static void DrawLink(const DRAWITEMSTRUCT *d)
{
    HFONT font = CreateFontW(-MulDiv(12, dpi, 72), 0, 0, 0, FW_SEMIBOLD, 0, TRUE, 0,
                             DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
    HFONT old = (HFONT)SelectObject(d->hDC, font);
    RECT r = d->rcItem;

    FillRect(d->hDC, &r, (HBRUSH)GetStockObject(WHITE_BRUSH));
    SetBkMode(d->hDC, TRANSPARENT);
    SetTextColor(d->hDC, BLUE);
    DrawTextW(d->hDC, L"See exactly what this changes", -1, &r, DT_VCENTER | DT_SINGLELINE);
    if (d->itemState & ODS_FOCUS) {
        SetTextColor(d->hDC, TEXT_COLOR);
        DrawFocusRect(d->hDC, &r);
    }
    SelectObject(d->hDC, old);
    DeleteObject(font);
}

/* Word-wraps text; \001 starts red and \002 ends it. Returns the height. */
static int DrawRich(HDC dc, const wchar_t *p, const RECT *r, BOOL paint)
{
    int x = r->left, y = r->top;
    TEXTMETRICW tm;
    SIZE size;

    GetTextMetricsW(dc, &tm);
    while (*p) {
        if (*p == L'\n') { x = r->left; y += tm.tmHeight; p++; }
        else if (*p == 1) { SetTextColor(dc, RED); p++; }
        else if (*p == 2) { SetTextColor(dc, TEXT_COLOR); p++; }
        else if (*p == L' ') {
            GetTextExtentPoint32W(dc, p, 1, &size);
            x += size.cx;
            p++;
        } else {
            int n = (int)wcscspn(p, L" \n\001\002");
            GetTextExtentPoint32W(dc, p, n, &size);
            if (x > r->left && x + size.cx > r->right) { x = r->left; y += tm.tmHeight; }
            if (paint) TextOutW(dc, x, y, p, n);
            x += size.cx;
            p += n;
        }
    }
    return y + tm.tmHeight - r->top;
}

static void DrawButton(const DRAWITEMSTRUCT *d)
{
    BOOL solid = d->CtlID == ID_YES;
    HBRUSH fill = CreateSolidBrush(solid ? BLUE : RGB(255, 255, 255));
    HBRUSH edge = CreateSolidBrush(BLUE);
    RECT r = d->rcItem;
    wchar_t text[16];

    FillRect(d->hDC, &r, fill);
    FrameRect(d->hDC, &r, edge);
    InflateRect(&r, -1, -1);
    FrameRect(d->hDC, &r, edge);

    GetWindowTextW(d->hwndItem, text, 16);
    SelectObject(d->hDC, buttonFont);
    SetBkMode(d->hDC, TRANSPARENT);
    SetTextColor(d->hDC, solid ? RGB(255, 255, 255) : BLUE);
    DrawTextW(d->hDC, text, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    if (d->itemState & ODS_FOCUS) {
        InflateRect(&r, -4, -4);
        SetTextColor(d->hDC, TEXT_COLOR);
        DrawFocusRect(d->hDC, &r);
    }
    DeleteObject(fill);
    DeleteObject(edge);
}

static LRESULT CALLBACK WndProc(HWND w, UINT msg, WPARAM wp, LPARAM lp)
{
    Dialog *d = (Dialog *)GetWindowLongPtrW(w, GWLP_USERDATA);

    switch (msg) {
    case WM_NCCREATE:
        SetWindowLongPtrW(w, GWLP_USERDATA,
                          (LONG_PTR)((CREATESTRUCTW *)lp)->lpCreateParams);
        break;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(w, &ps);
        RECT r;
        GetClientRect(w, &r);
        r.left = r.top = S(28);
        r.right -= S(28);
        SetBkMode(dc, TRANSPARENT);
        SelectObject(dc, headFont);
        SetTextColor(dc, BLUE);
        DrawTextW(dc, TITLE, -1, &r, DT_SINGLELINE);
        r.top += S(52);
        SelectObject(dc, bodyFont);
        SetTextColor(dc, TEXT_COLOR);
        if (wcsstr(d->body, INTRO RISK) == d->body) {
            r.top += DrawTextW(dc, INTRO, lstrlenW(INTRO) - 1, &r, DT_WORDBREAK);
            SetTextColor(dc, RED);
            r.top += DrawTextW(dc, RISK, lstrlenW(RISK) - 1, &r, DT_CENTER | DT_WORDBREAK);
            SetTextColor(dc, TEXT_COLOR);
            DrawTextW(dc, d->body + lstrlenW(INTRO RISK), -1, &r, DT_WORDBREAK);
        } else if (wcschr(d->body, 1)) {
            DrawRich(dc, d->body, &r, TRUE);
        } else {
            DrawTextW(dc, d->body, -1, &r, DT_WORDBREAK);
        }
        EndPaint(w, &ps);
        return 0;
    }
    case WM_DRAWITEM:
        if (((const DRAWITEMSTRUCT *)lp)->CtlID == ID_LINK)
            DrawLink((const DRAWITEMSTRUCT *)lp);
        else
            DrawButton((const DRAWITEMSTRUCT *)lp);
        return TRUE;
    case WM_SETCURSOR:
        if (GetDlgCtrlID((HWND)wp) == ID_LINK) {
            SetCursor(LoadCursor(NULL, IDC_HAND));
            return TRUE;
        }
        break;
    case WM_COMMAND:
        if (LOWORD(wp) == IDOK && GetDlgCtrlID(GetFocus()) == ID_LINK)
            wp = ID_LINK;
        switch (LOWORD(wp)) {
        case ID_EXIT:  ExitProcess(0);
        case ID_LINK:  ShowChanges(w); return 0;
        case ID_ABOUT: ShowAbout(w); return 0;
        case IDOK:     d->result = GetDlgCtrlID(GetFocus()) == ID_YES ? 1 : GetDlgCtrlID(GetFocus()) == ID_NO ? 2 : 0; break;
        case ID_YES:   d->result = 1; break;
        case ID_NO:    d->result = 2; break;
        case IDCANCEL: d->result = 0; break;
        default:       return 0;
        }
        d->done = 1;
        return 0;
    case WM_CLOSE:
        d->done = 1;
        return 0;
    }
    return DefWindowProcW(w, msg, wp, lp);
}

static HWND MakeButton(HWND parent, const wchar_t *text, int id, int x, int y)
{
    return CreateWindowW(L"BUTTON", text, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_OWNERDRAW,
                         x, y, S(120), S(46), parent, (HMENU)(INT_PTR)id, NULL, NULL);
}

static int ShowDialog(HWND owner, const wchar_t *caption, const wchar_t *body,
                      const wchar_t *yes, const wchar_t *no, BOOL menu)
{
    Dialog d = { body, 0, 0 };
    DWORD style = WS_POPUP | WS_CAPTION | WS_SYSMENU;
    int width = S(520), bodyHeight, height, x;
    RECT r = { 0, 0, width, 0 };
    HDC dc = GetDC(NULL);
    HMENU bar = NULL;
    HWND w, first, last;
    MSG msg;

    SelectObject(dc, bodyFont);
    if (wcschr(body, 1))
        r.bottom = DrawRich(dc, body, &r, FALSE);
    else
        DrawTextW(dc, body, -1, &r, DT_WORDBREAK | DT_CALCRECT);
    ReleaseDC(NULL, dc);
    bodyHeight = r.bottom;
    height = S(28 + 52) + bodyHeight + S(28 + 46 + 28);

    if (menu) {
        HMENU file = CreatePopupMenu(), about = CreatePopupMenu();
        bar = CreateMenu();
        AppendMenuW(file, MF_STRING, ID_EXIT, L"E&xit");
        AppendMenuW(about, MF_STRING, ID_ABOUT, L"About This Program");
        AppendMenuW(bar, MF_POPUP, (UINT_PTR)file, L"&File");
        AppendMenuW(bar, MF_POPUP, (UINT_PTR)about, L"&About");
    }

    SetRect(&r, 0, 0, width + S(56), height);
    AdjustWindowRect(&r, style, menu);
    w = CreateWindowW(L"ClassicMenuWindow", caption, style,
                      (GetSystemMetrics(SM_CXSCREEN) - (r.right - r.left)) / 2,
                      (GetSystemMetrics(SM_CYSCREEN) - (r.bottom - r.top)) / 2,
                      r.right - r.left, r.bottom - r.top, owner, bar, NULL, &d);
    if (!w) return 0;

    x = width + S(28) - S(120);
    if (no) {
        first = MakeButton(w, yes, ID_YES, x - S(132), height - S(74));
        last = MakeButton(w, no, ID_NO, x, height - S(74));
    } else {
        first = last = MakeButton(w, yes, ID_YES, x, height - S(74));
    }
    (void)first;

    if (wcsstr(body, INTRO) == body) {
        HWND link = MakeButton(w, L"", ID_LINK, S(28), height - S(74));
        SetWindowPos(link, NULL, 0, 0, S(256), S(46), SWP_NOMOVE | SWP_NOZORDER);
        if (menu) last = link;  /* Enter must not change anything by accident */
    }

    if (owner) EnableWindow(owner, FALSE);
    ShowWindow(w, SW_SHOW);
    SetForegroundWindow(w);
    SetFocus(last);

    while (!d.done && GetMessageW(&msg, NULL, 0, 0) > 0) {
        if (!IsDialogMessageW(w, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    if (owner) EnableWindow(owner, TRUE);
    DestroyWindow(w);
    return d.result;
}

static wstring Env(const wchar_t* s) {
    wchar_t b[MAX_PATH] = L"";
    ExpandEnvironmentStringsW(s, b, MAX_PATH);
    return b;
}
static wstring SelfPath() {
    wchar_t b[MAX_PATH] = L"";
    GetModuleFileNameW(nullptr, b, MAX_PATH);
    return b;
}
static wstring InstallDir() { return Env(L"%ProgramW6432%\\WindowsTerminalHere"); }

static bool SetValue(const wstring& key, const wchar_t* name, const wstring& data, DWORD type = REG_SZ) {
    HKEY h;
    if (RegCreateKeyExW(HKEY_LOCAL_MACHINE, key.c_str(), 0, nullptr, 0,
                        KEY_SET_VALUE | KEY_WOW64_64KEY, nullptr, &h, nullptr) != ERROR_SUCCESS)
        return false;
    LONG r = RegSetValueExW(h, name, 0, type, reinterpret_cast<const BYTE*>(data.c_str()),
                            static_cast<DWORD>((data.size() + 1) * sizeof(wchar_t)));
    RegCloseKey(h);
    return r == ERROR_SUCCESS;
}

// A key that is already missing counts as removed.
static bool DeleteKey(HKEY root, const wstring& path) {
    size_t cut = path.rfind(L'\\');
    HKEY h;
    LONG r = RegOpenKeyExW(root, path.substr(0, cut).c_str(), 0,
                           KEY_READ | KEY_WRITE | DELETE | KEY_WOW64_64KEY, &h);
    if (r == ERROR_FILE_NOT_FOUND) return true;
    if (r != ERROR_SUCCESS) return false;
    r = RegDeleteTreeW(h, path.substr(cut + 1).c_str());
    RegCloseKey(h);
    return r == ERROR_SUCCESS || r == ERROR_FILE_NOT_FOUND;
}

// Finds the installed Terminal, whatever its version. Empty if not found.
static wstring TerminalIcon() {
    UINT32 count = 0, length = 0;
    const wchar_t* family = L"Microsoft.WindowsTerminal_8wekyb3d8bbwe";
    if (GetPackagesByPackageFamily(family, &count, nullptr, &length, nullptr) != ERROR_INSUFFICIENT_BUFFER)
        return L"";
    std::vector<PWSTR> names(count);
    std::vector<wchar_t> buffer(length);
    if (GetPackagesByPackageFamily(family, &count, names.data(), &length, buffer.data()) != ERROR_SUCCESS || !count)
        return L"";
    wchar_t dir[MAX_PATH];
    UINT32 n = MAX_PATH;
    if (GetPackagePathByFullName(names[0], &n, dir) != ERROR_SUCCESS) return L"";
    return L"\"" + wstring(dir) + L"\\WindowsTerminal.exe\",0";
}

static bool Install() {
    // Keep a copy of this program so Apps & features can uninstall later.
    CreateDirectoryW(InstallDir().c_str(), nullptr);
    wstring target = InstallDir() + L"\\WindowsTerminalHere.exe";
    wstring self = SelfPath();
    if (lstrcmpiW(self.c_str(), target.c_str()) != 0 && !CopyFileW(self.c_str(), target.c_str(), FALSE))
        return false;

    const wstring normal = L"\"%LOCALAPPDATA%\\Microsoft\\WindowsApps\\wt.exe\" -d \"%V.\"";
    const wstring admin =
        LR"cmd(cmd.exe /d /c set "WTDIR=%V." && powershell.exe -NoProfile -WindowStyle Hidden -Command "Start-Process wt.exe -Verb RunAs -ArgumentList ('-d \"' + $env:WTDIR.Replace(';','\;') + '\"')")cmd";
    const wstring icon = TerminalIcon();

    bool ok = true;
    for (const wchar_t* root : ROOTS) {
        for (int isAdmin = 0; isAdmin < 2; ++isAdmin) {
            wstring key = wstring(L"Software\\Classes\\") + root +
                          (isAdmin ? L"WindowsTerminalHereAdmin" : L"WindowsTerminalHere");
            ok &= SetValue(key, nullptr, isAdmin ? L"Open Terminal as &Admin here" : L"Open Windows &Terminal Here");
            if (!icon.empty()) ok &= SetValue(key, L"Icon", icon);
            ok &= SetValue(key + L"\\command", nullptr, isAdmin ? admin : normal, REG_EXPAND_SZ);
        }
    }
    ok &= SetValue(UNKEY, L"DisplayName", L"Windows Terminal Here PowerToy");
    ok &= SetValue(UNKEY, L"UninstallString", L"\"" + target + L"\" /uninstall");
    return ok;
}

static bool Uninstall() {
    bool ok = true;
    for (const wchar_t* root : ROOTS) {
        for (const wchar_t* name : { L"WindowsTerminalHere", L"WindowsTerminalHereAdmin" })
            ok &= DeleteKey(HKEY_CLASSES_ROOT, wstring(root) + name);
    }
    ok &= DeleteKey(HKEY_LOCAL_MACHINE, UNKEY);

    // Left behind by the old .inf installer.
    wstring inf = Env(L"%SystemRoot%\\INF\\WindowsTerminalHere.inf");
    if (!DeleteFileW(inf.c_str()) && GetLastError() != ERROR_FILE_NOT_FOUND) ok = false;

    // A running program cannot delete itself, so that waits for a restart.
    wstring target = InstallDir() + L"\\WindowsTerminalHere.exe";
    if (lstrcmpiW(SelfPath().c_str(), target.c_str()) == 0) {
        MoveFileExW(target.c_str(), nullptr, MOVEFILE_DELAY_UNTIL_REBOOT);
        MoveFileExW(InstallDir().c_str(), nullptr, MOVEFILE_DELAY_UNTIL_REBOOT);
    } else {
        DeleteFileW(target.c_str());
        RemoveDirectoryW(InstallDir().c_str());
    }
    return ok;
}

static void Apply(bool install)
{
    bool ok = install ? Install() : Uninstall();
    ShowDialog(NULL, TITLE,
        ok ? (install ? L"Done. The right-click menu entries were installed."
                      : L"Done. The right-click menu entries were removed.")
           : (install ? L"\001Some items could not be installed.\002"
                      : L"\001Some items could not be removed.\002"),
        L"OK", NULL, FALSE);
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR args, int show)
{
    WNDCLASSW wc = { 0 };
    HDC dc;

    // Administrator rights are needed; ask for them if missing.
    HANDLE token;
    TOKEN_ELEVATION elevation = {};
    DWORD size = 0;
    if (OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) {
        GetTokenInformation(token, TokenElevation, &elevation, sizeof(elevation), &size);
        CloseHandle(token);
    }
    if (!elevation.TokenIsElevated) {
        ShellExecuteW(nullptr, L"runas", SelfPath().c_str(), args, nullptr, show);
        return 0;
    }

    SetProcessDPIAware();
    dc = GetDC(NULL);
    dpi = GetDeviceCaps(dc, LOGPIXELSY);
    ReleaseDC(NULL, dc);
    bodyFont = MakeFont(13, FW_SEMIBOLD, L"Segoe UI");
    headFont = MakeFont(18, FW_BOLD, L"Segoe UI");
    buttonFont = MakeFont(12, FW_BOLD, L"Segoe UI");

    wc.lpfnWndProc = WndProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);
    wc.lpszClassName = L"ClassicMenuWindow";
    RegisterClassW(&wc);

    if (wstring(args) == L"/uninstall") {
        if (ShowDialog(NULL, TITLE, INTRO RISK L"\nDo you want to remove Windows Terminal Here?",
                       L"Yes", L"No", FALSE) == 1)
            Apply(false);
        return 0;
    }

    int choice = ShowDialog(NULL, TITLE,
        INTRO RISK L"\nInstall or uninstall the Windows Terminal right-click menu entries?",
        L"Install", L"Uninstall", TRUE);
    if (choice) Apply(choice == 1);
    return 0;
}
