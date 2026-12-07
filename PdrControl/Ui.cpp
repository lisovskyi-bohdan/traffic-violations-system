// Ui.cpp — створення елементів керування та робота з ними
#include "Ui.h"
#include <commdlg.h>
#include "Validator.h"

static HFONT g_font = nullptr;
static HFONT g_boldFont = nullptr;
static HFONT g_bigFont = nullptr;
static HFONT g_titleFont = nullptr;

// ---------- рядки ----------

std::wstring ToWide(const std::string& text)
{
    if (text.empty())
        return L"";
    int length = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), (int)text.size(), nullptr, 0);
    std::wstring result(length, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.c_str(), (int)text.size(), &result[0], length);
    return result;
}

std::string ToUtf8(const std::wstring& text)
{
    if (text.empty())
        return "";
    int length = WideCharToMultiByte(CP_UTF8, 0, text.c_str(), (int)text.size(), nullptr, 0, nullptr, nullptr);
    std::string result(length, '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.c_str(), (int)text.size(), &result[0], length, nullptr, nullptr);
    return result;
}

std::wstring ShowDate(const std::string& iso)
{
    if (iso.size() != 10)
        return ToWide(iso);
    return ToWide(iso.substr(8, 2) + "." + iso.substr(5, 2) + "." + iso.substr(0, 4));
}

std::wstring Trim(const std::wstring& text)
{
    size_t begin = text.find_first_not_of(L" \t\r\n");
    if (begin == std::wstring::npos)
        return L"";
    size_t end = text.find_last_not_of(L" \t\r\n");
    return text.substr(begin, end - begin + 1);
}

std::wstring Lower(std::wstring text)
{
    if (!text.empty())
        CharLowerBuffW(&text[0], (DWORD)text.size());
    return text;
}

// ---------- шрифт ----------

void InitUiFont()
{
    g_font = CreateFontW(-15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                         CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
    g_boldFont = CreateFontW(-15, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                             CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
    g_bigFont = CreateFontW(-26, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                            CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
    g_titleFont = CreateFontW(-19, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                              CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
}

HFONT GetBigFont()
{
    return g_bigFont;
}

HFONT GetTitleFont()
{
    return g_titleFont;
}

HFONT GetUiFont()
{
    return g_font;
}

HFONT GetBoldFont()
{
    return g_boldFont;
}

// ---------- створення елементів ----------

static HWND Prepare(HWND control)
{
    SendMessageW(control, WM_SETFONT, (WPARAM)g_font, TRUE);
    return control;
}

static HMENU ToMenu(int id)
{
    return (HMENU)(INT_PTR)id;
}

HWND CreateLabel(HWND parent, const std::wstring& text, int x, int y, int w, int h)
{
    return Prepare(CreateWindowExW(0, L"STATIC", text.c_str(), WS_CHILD | SS_LEFT,
                                   x, y, w, h, parent, nullptr, GetModuleHandleW(nullptr), nullptr));
}

HWND CreateEditBox(HWND parent, int id, int x, int y, int w, int h, DWORD style)
{
    return Prepare(CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_TABSTOP | ES_AUTOHSCROLL | style,
                                   x, y, w, h, parent, ToMenu(id), GetModuleHandleW(nullptr), nullptr));
}

// підсвічування кнопки при наведенні миші
static LRESULT CALLBACK ButtonHoverProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR, DWORD_PTR)
{
    if (msg == WM_MOUSEMOVE && !GetPropW(hwnd, L"hover")) {
        SetPropW(hwnd, L"hover", (HANDLE)1);
        TRACKMOUSEEVENT track = { sizeof(track), TME_LEAVE, hwnd, 0 };
        TrackMouseEvent(&track);
        InvalidateRect(hwnd, nullptr, FALSE);
    } else if (msg == WM_MOUSELEAVE) {
        RemovePropW(hwnd, L"hover");
        InvalidateRect(hwnd, nullptr, FALSE);
    } else if (msg == WM_NCDESTROY) {
        RemovePropW(hwnd, L"hover");
        RemoveWindowSubclass(hwnd, ButtonHoverProc, 1);
    }
    return DefSubclassProc(hwnd, msg, wParam, lParam);
}

HWND CreateButtonCtl(HWND parent, int id, const std::wstring& text, int x, int y, int w, int h)
{
    // кнопки малюються програмою (Theme::DrawButton), щоб мати однаковий вигляд у світлій і темній темі
    HWND button = Prepare(CreateWindowExW(0, L"BUTTON", text.c_str(), WS_CHILD | WS_TABSTOP | BS_OWNERDRAW,
                                          x, y, w, h, parent, ToMenu(id), GetModuleHandleW(nullptr), nullptr));
    SetWindowSubclass(button, ButtonHoverProc, 1, 0);
    return button;
}

// Розкритий список може бути ширшим за поле. Windows сама не зсуває його від правого краю
// екрана, тому програма робить це в обробнику WM_WINDOWPOSCHANGING списку.
static LRESULT CALLBACK DropListProc(HWND list, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR, DWORD_PTR data)
{
    if (msg == WM_WINDOWPOSCHANGING) {
        WINDOWPOS* pos = (WINDOWPOS*)lParam;
        if (!(pos->flags & SWP_NOMOVE)) {
            HWND combo = (HWND)data;
            RECT box, current;
            GetWindowRect(combo, &box);
            GetWindowRect(list, &current);
            int width = (pos->flags & SWP_NOSIZE) ? current.right - current.left : pos->cx;
            MONITORINFO info = {};
            info.cbSize = sizeof(info);
            GetMonitorInfoW(MonitorFromWindow(combo, MONITOR_DEFAULTTONEAREST), &info);
            if (pos->x + width > info.rcWork.right) {
                int right = box.right < info.rcWork.right ? box.right : info.rcWork.right;
                pos->x = right - width > info.rcWork.left ? right - width : info.rcWork.left;
            }
        }
    } else if (msg == WM_NCDESTROY) {
        RemoveWindowSubclass(list, DropListProc, 1);
    }
    return DefSubclassProc(list, msg, wParam, lParam);
}

HWND CreateComboBox(HWND parent, int id, int x, int y, int w)
{
    DWORD style = WS_CHILD | WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST | CBS_OWNERDRAWFIXED | CBS_HASSTRINGS;
    HWND combo = Prepare(CreateWindowExW(0, WC_COMBOBOXW, L"", style,
                                         x, y, w, 300, parent, ToMenu(id), GetModuleHandleW(nullptr), nullptr));
    COMBOBOXINFO info = {};
    info.cbSize = sizeof(info);
    if (GetComboBoxInfo(combo, &info) && info.hwndList)
        SetWindowSubclass(info.hwndList, DropListProc, 1, (DWORD_PTR)combo);
    return combo;
}

HWND CreateDateEdit(HWND parent, int id, int x, int y, int w)
{
    HWND edit = CreateEditBox(parent, id, x, y, w);
    SendMessageW(edit, EM_SETLIMITTEXT, 10, 0);
    return edit;
}

HWND CreateListView(HWND parent, int id, int x, int y, int w, int h)
{
    HWND list = Prepare(CreateWindowExW(WS_EX_CLIENTEDGE, WC_LISTVIEWW, L"",
                                        WS_CHILD | WS_TABSTOP | LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS,
                                        x, y, w, h, parent, ToMenu(id), GetModuleHandleW(nullptr), nullptr));
    SendMessageW(list, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
    // невидимий список зображень висотою 28 пікселів збільшує висоту рядків таблиці
    HIMAGELIST spacer = ImageList_Create(1, 28, ILC_COLOR32, 1, 0);
    SendMessageW(list, LVM_SETIMAGELIST, LVSIL_SMALL, (LPARAM)spacer);
    return list;
}

// ---------- таблиця ----------

void AddColumn(HWND list, int index, const std::wstring& title, int width, bool right)
{
    LVCOLUMNW column = {};
    column.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_SUBITEM | LVCF_FMT;
    column.fmt = right ? LVCFMT_RIGHT : LVCFMT_LEFT;
    column.pszText = const_cast<LPWSTR>(title.c_str());
    column.cx = width;
    column.iSubItem = index;
    SendMessageW(list, LVM_INSERTCOLUMNW, index, (LPARAM)&column);
}

void AddRow(HWND list, const std::vector<std::wstring>& cells, int id)
{
    if (cells.empty())
        return;
    LVITEMW item = {};
    item.mask = LVIF_TEXT | LVIF_PARAM;
    item.iItem = (int)SendMessageW(list, LVM_GETITEMCOUNT, 0, 0);
    item.pszText = const_cast<LPWSTR>(cells[0].c_str());
    item.lParam = id;
    int row = (int)SendMessageW(list, LVM_INSERTITEMW, 0, (LPARAM)&item);
    for (size_t i = 1; i < cells.size(); ++i) {
        LVITEMW sub = {};
        sub.iSubItem = (int)i;
        sub.pszText = const_cast<LPWSTR>(cells[i].c_str());
        SendMessageW(list, LVM_SETITEMTEXTW, row, (LPARAM)&sub);
    }
}

std::wstring GetCellText(HWND list, int row, int column)
{
    wchar_t buffer[256] = {};
    LVITEMW item = {};
    item.iSubItem = column;
    item.pszText = buffer;
    item.cchTextMax = 256;
    SendMessageW(list, LVM_GETITEMTEXTW, row, (LPARAM)&item);
    return buffer;
}

void ClearRows(HWND list)
{
    SendMessageW(list, LVM_DELETEALLITEMS, 0, 0);
}

int GetSelectedId(HWND list)
{
    int row = (int)SendMessageW(list, LVM_GETNEXTITEM, (WPARAM)-1, LVNI_SELECTED);
    if (row < 0)
        return 0;
    LVITEMW item = {};
    item.mask = LVIF_PARAM;
    item.iItem = row;
    SendMessageW(list, LVM_GETITEMW, 0, (LPARAM)&item);
    return (int)item.lParam;
}

void SelectRowById(HWND list, int id)
{
    LVFINDINFOW find = {};
    find.flags = LVFI_PARAM;
    find.lParam = id;
    int row = (int)SendMessageW(list, LVM_FINDITEMW, (WPARAM)-1, (LPARAM)&find);
    if (row < 0)
        return;
    LVITEMW item = {};
    item.stateMask = LVIS_SELECTED | LVIS_FOCUSED;
    item.state = LVIS_SELECTED | LVIS_FOCUSED;
    SendMessageW(list, LVM_SETITEMSTATE, row, (LPARAM)&item);
    SendMessageW(list, LVM_ENSUREVISIBLE, row, FALSE);
}

void ClearSelection(HWND list)
{
    LVITEMW item = {};
    item.stateMask = LVIS_SELECTED;
    item.state = 0;
    SendMessageW(list, LVM_SETITEMSTATE, (WPARAM)-1, (LPARAM)&item);
}

// ---------- поля введення ----------

std::wstring GetText(HWND control)
{
    int length = GetWindowTextLengthW(control);
    if (length <= 0)
        return L"";
    std::wstring text(length + 1, L'\0');
    GetWindowTextW(control, &text[0], length + 1);
    text.resize(length);
    return text;
}

void SetText(HWND control, const std::wstring& text)
{
    SetWindowTextW(control, text.c_str());
}

void SetCue(HWND edit, const std::wstring& hint)
{
    SendMessageW(edit, EM_SETCUEBANNER, TRUE, (LPARAM)hint.c_str());
}

bool TextMatches(const std::wstring& query, const std::vector<std::wstring>& fields)
{
    std::wstring text = Lower(Trim(query));
    if (text.empty())
        return true;
    std::wstring code = Validator::NormalizeCode(query);
    for (const std::wstring& field : fields) {
        if (Lower(field).find(text) != std::wstring::npos)
            return true;
        if (code.size() >= 2 && Validator::NormalizeCode(field).find(code) != std::wstring::npos)
            return true;
    }
    return false;
}

// ---------- випадаючі списки ----------

void ComboClear(HWND combo)
{
    SendMessageW(combo, CB_RESETCONTENT, 0, 0);
    SendMessageW(combo, CB_SETDROPPEDWIDTH, 0, 0);
}

void ComboAdd(HWND combo, const std::wstring& text, int id)
{
    int index = (int)SendMessageW(combo, CB_ADDSTRING, 0, (LPARAM)text.c_str());
    SendMessageW(combo, CB_SETITEMDATA, index, (LPARAM)id);

    // список розкривається на ширину найдовшого рядка, щоб довгі назви не обрізались
    HDC dc = GetDC(combo);
    HGDIOBJ oldFont = SelectObject(dc, GetUiFont());
    SIZE size = {};
    GetTextExtentPoint32W(dc, text.c_str(), (int)text.size(), &size);
    SelectObject(dc, oldFont);
    ReleaseDC(combo, dc);
    int width = size.cx + 24 + GetSystemMetrics(SM_CXVSCROLL);
    if (width > 900)
        width = 900;
    if (width > (int)SendMessageW(combo, CB_GETDROPPEDWIDTH, 0, 0))
        SendMessageW(combo, CB_SETDROPPEDWIDTH, width, 0);
}

int ComboGetId(HWND combo)
{
    int index = (int)SendMessageW(combo, CB_GETCURSEL, 0, 0);
    if (index == CB_ERR)
        return 0;
    return (int)SendMessageW(combo, CB_GETITEMDATA, index, 0);
}

std::wstring ComboGetText(HWND combo)
{
    int index = (int)SendMessageW(combo, CB_GETCURSEL, 0, 0);
    if (index == CB_ERR)
        return L"";
    int length = (int)SendMessageW(combo, CB_GETLBTEXTLEN, index, 0);
    std::wstring text(length + 1, L'\0');
    SendMessageW(combo, CB_GETLBTEXT, index, (LPARAM)&text[0]);
    text.resize(length);
    return text;
}

void ComboSelectText(HWND combo, const std::wstring& text)
{
    int index = (int)SendMessageW(combo, CB_FINDSTRINGEXACT, (WPARAM)-1, (LPARAM)text.c_str());
    if (index == CB_ERR && !text.empty())
        index = (int)SendMessageW(combo, CB_ADDSTRING, 0, (LPARAM)text.c_str());
    SendMessageW(combo, CB_SETCURSEL, index, 0);
}

void ComboSelectId(HWND combo, int id)
{
    int count = (int)SendMessageW(combo, CB_GETCOUNT, 0, 0);
    for (int i = 0; i < count; ++i) {
        if ((int)SendMessageW(combo, CB_GETITEMDATA, i, 0) == id) {
            SendMessageW(combo, CB_SETCURSEL, i, 0);
            return;
        }
    }
    SendMessageW(combo, CB_SETCURSEL, (WPARAM)-1, 0);
}

// ---------- дата і час ----------

static std::string TwoDigits(int value)
{
    return (value < 10 ? "0" : "") + std::to_string(value);
}

bool ReadDate(HWND edit, std::string& iso)
{
    return Validator::ParseDate(Trim(GetText(edit)), iso);
}

void SetDate(HWND edit, const std::string& iso)
{
    SetText(edit, ShowDate(iso));
}

bool ReadTime(HWND edit, std::string& hhmm)
{
    return Validator::ParseTime(Trim(GetText(edit)), hhmm);
}

void SetTime(HWND edit, const std::string& hhmm)
{
    SetText(edit, ToWide(hhmm.empty() ? NowTime() : hhmm));
}

std::string NowTime()
{
    SYSTEMTIME st = {};
    GetLocalTime(&st);
    return TwoDigits(st.wHour) + ":" + TwoDigits(st.wMinute);
}

// ---------- повідомлення ----------

void ShowError(HWND owner, const std::wstring& text)
{
    MessageBoxW(owner, text.c_str(), L"Помилка", MB_OK | MB_ICONWARNING);
}

void ShowInfo(HWND owner, const std::wstring& text)
{
    MessageBoxW(owner, text.c_str(), L"Інформація", MB_OK | MB_ICONINFORMATION);
}

bool AskYesNo(HWND owner, const std::wstring& text)
{
    return MessageBoxW(owner, text.c_str(), L"Підтвердження", MB_YESNO | MB_ICONQUESTION) == IDYES;
}

bool AskSaveFile(HWND owner, const wchar_t* filter, const wchar_t* extension,
                 const std::wstring& defaultName, std::wstring& path)
{
    wchar_t buffer[MAX_PATH] = {};
    defaultName.copy(buffer, MAX_PATH - 1);
    OPENFILENAMEW ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = owner;
    ofn.lpstrFilter = filter;
    ofn.lpstrFile = buffer;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrDefExt = extension;
    ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST;
    if (!GetSaveFileNameW(&ofn))
        return false;
    path = buffer;
    return true;
}
