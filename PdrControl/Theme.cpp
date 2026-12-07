// Theme.cpp — кольори, малювання кнопок, карток, позначок і перемикання теми
#include "Theme.h"
#include <uxtheme.h>
#include <dwmapi.h>

#pragma comment(lib, "uxtheme.lib")
#pragma comment(lib, "dwmapi.lib")

bool Theme::dark = true;
HBRUSH Theme::windowBrush = nullptr;
HBRUSH Theme::panelBrush = nullptr;
HBRUSH Theme::editBrush = nullptr;
RECT Theme::panel = { 0, 0, 0, 0 };

// приглушені кольори, щоб не втомлювати очі
static const Palette DARK_COLORS = {
    RGB(28, 28, 30), RGB(36, 36, 39), RGB(214, 214, 214), RGB(140, 140, 146), RGB(46, 46, 50),
    RGB(52, 52, 56), RGB(62, 62, 68), RGB(88, 142, 204), RGB(50, 66, 90),
    RGB(33, 33, 36), RGB(39, 39, 42), RGB(208, 208, 208),
    RGB(122, 178, 132), RGB(204, 172, 104), RGB(218, 120, 120)
};

static const Palette LIGHT_COLORS = {
    RGB(240, 241, 244), RGB(255, 255, 255), RGB(28, 28, 30), RGB(112, 114, 122), RGB(255, 255, 255),
    RGB(232, 233, 237), RGB(200, 202, 208), RGB(0, 103, 192), RGB(204, 228, 250),
    RGB(255, 255, 255), RGB(247, 248, 250), RGB(28, 28, 30),
    RGB(28, 128, 64), RGB(156, 106, 0), RGB(196, 43, 43)
};

const Palette& Theme::Colors()
{
    return dark ? DARK_COLORS : LIGHT_COLORS;
}

COLORREF Theme::Blend(COLORREF from, COLORREF to, double part)
{
    auto mix = [part](int a, int b) { return (int)(a + (b - a) * part + 0.5); };
    return RGB(mix(GetRValue(from), GetRValue(to)), mix(GetGValue(from), GetGValue(to)),
               mix(GetBValue(from), GetBValue(to)));
}

std::wstring Theme::IniPath()
{
    // файл налаштувань лежить поруч із програмою
    wchar_t exePath[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, exePath, MAX_PATH);
    std::wstring path = exePath;
    return path.substr(0, path.find_last_of(L"\\/") + 1) + L"PdrControl.ini";
}

void Theme::Load()
{
    dark = GetPrivateProfileIntW(L"Interface", L"DarkTheme", 1, IniPath().c_str()) != 0;
    CreateBrushes();
}

void Theme::Save()
{
    WritePrivateProfileStringW(L"Interface", L"DarkTheme", dark ? L"1" : L"0", IniPath().c_str());
}

void Theme::Toggle()
{
    dark = !dark;
    Save();
    CreateBrushes();
}

void Theme::CreateBrushes()
{
    for (HBRUSH* brush : { &windowBrush, &panelBrush, &editBrush })
        if (*brush)
            DeleteObject(*brush);
    windowBrush = CreateSolidBrush(Colors().window);
    panelBrush = CreateSolidBrush(Colors().panel);
    editBrush = CreateSolidBrush(Colors().editBg);
}

HBRUSH Theme::WindowBrush()
{
    return windowBrush;
}

void Theme::SetPanel(const RECT& rect)
{
    panel = rect;
}

bool Theme::InPanel(HWND control)
{
    if (panel.right <= panel.left)
        return false;
    RECT rc;
    GetWindowRect(control, &rc);
    MapWindowPoints(HWND_DESKTOP, GetParent(control), (POINT*)&rc, 2);
    return rc.left >= panel.left && rc.top >= panel.top && rc.right <= panel.right && rc.bottom <= panel.bottom;
}

void Theme::SetButtonKind(HWND button, ButtonKind kind)
{
    SetWindowLongPtrW(button, GWLP_USERDATA, kind);
    InvalidateRect(button, nullptr, FALSE);
}

static BOOL CALLBACK ApplyToChild(HWND child, LPARAM)
{
    Theme::ApplyToControl(child);
    return TRUE;
}

void Theme::Apply(HWND mainWindow)
{
    // темний заголовок вікна (Windows 11 і нові версії Windows 10)
    BOOL value = dark ? TRUE : FALSE;
    const DWORD DARK_TITLE_BAR = 20;        // DWMWA_USE_IMMERSIVE_DARK_MODE
    const DWORD DARK_TITLE_BAR_OLD = 19;    // те саме для Windows 10 версій 1809–1909
    if (FAILED(DwmSetWindowAttribute(mainWindow, DARK_TITLE_BAR, &value, sizeof(value))))
        DwmSetWindowAttribute(mainWindow, DARK_TITLE_BAR_OLD, &value, sizeof(value));

    EnumChildWindows(mainWindow, ApplyToChild, 0);
    SetWindowPos(mainWindow, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
    RedrawWindow(mainWindow, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_FRAME);
}

void Theme::ApplyToControl(HWND control)
{
    wchar_t className[64] = {};
    GetClassNameW(control, className, 64);
    const Palette& p = Colors();

    if (lstrcmpiW(className, WC_LISTVIEWW) == 0) {
        SendMessageW(control, LVM_SETBKCOLOR, 0, (LPARAM)p.listBg);
        SendMessageW(control, LVM_SETTEXTBKCOLOR, 0, (LPARAM)p.listBg);
        SendMessageW(control, LVM_SETTEXTCOLOR, 0, (LPARAM)p.listText);
        // рядки розділяються чергуванням фону, тому сітка не потрібна
        SendMessageW(control, LVM_SETEXTENDEDLISTVIEWSTYLE, LVS_EX_GRIDLINES, 0);
        SetWindowTheme(control, dark ? L"DarkMode_Explorer" : L"Explorer", nullptr);
        HWND header = (HWND)SendMessageW(control, LVM_GETHEADER, 0, 0);
        if (header)
            SetWindowTheme(header, dark ? L"DarkMode_ItemsView" : nullptr, nullptr);
    } else if (lstrcmpiW(className, WC_COMBOBOXW) == 0 || lstrcmpiW(className, L"Edit") == 0) {
        SetWindowTheme(control, dark ? L"DarkMode_CFD" : nullptr, nullptr);
    }
}

LRESULT Theme::CtlColor(UINT message, HDC dc, HWND control)
{
    const Palette& p = Colors();
    SetTextColor(dc, p.text);
    if (message == WM_CTLCOLORSTATIC) {
        bool inPanel = InPanel(control);
        SetBkColor(dc, inPanel ? p.panel : p.window);
        return (LRESULT)(inPanel ? panelBrush : windowBrush);
    }
    SetBkColor(dc, p.editBg);
    return (LRESULT)editBrush;
}

void Theme::RoundBox(HDC dc, const RECT& rc, COLORREF fill, COLORREF frame, int radius)
{
    HBRUSH brush = CreateSolidBrush(fill);
    HPEN pen = CreatePen(PS_SOLID, 1, frame);
    HGDIOBJ oldBrush = SelectObject(dc, brush);
    HGDIOBJ oldPen = SelectObject(dc, pen);
    RoundRect(dc, rc.left, rc.top, rc.right, rc.bottom, radius, radius);
    SelectObject(dc, oldBrush);
    SelectObject(dc, oldPen);
    DeleteObject(brush);
    DeleteObject(pen);
}

void Theme::DrawButton(const DRAWITEMSTRUCT* item)
{
    const Palette& p = Colors();
    int kind = (int)GetWindowLongPtrW(item->hwndItem, GWLP_USERDATA);
    bool pressed = (item->itemState & ODS_SELECTED) != 0;
    bool focus = (item->itemState & ODS_FOCUS) != 0;
    bool hover = GetPropW(item->hwndItem, L"hover") != nullptr;
    HDC dc = item->hDC;
    RECT rc = item->rcItem;

    // під кнопкою — фон вікна або панелі, щоб заокруглені кути не виділялися
    COLORREF under = InPanel(item->hwndItem) ? p.panel : p.window;
    HBRUSH underBrush = CreateSolidBrush(under);
    FillRect(dc, &rc, underBrush);
    DeleteObject(underBrush);

    COLORREF back = p.button, fore = p.text, frame = focus ? p.accent : p.border;
    switch (kind) {
    case BUTTON_TAB:
        back = hover ? Blend(under, p.text, 0.08) : under;
        fore = hover ? p.text : p.textDim;
        frame = back;
        break;
    case BUTTON_TAB_SELECTED:
        back = under;
        frame = under;
        break;
    case BUTTON_PRIMARY:
        back = hover ? Blend(p.accent, RGB(255, 255, 255), 0.12) : p.accent;
        fore = RGB(255, 255, 255);
        frame = focus ? Blend(p.accent, RGB(255, 255, 255), 0.45) : back;
        break;
    case BUTTON_DANGER:
        back = hover ? Blend(p.button, p.bad, 0.22) : p.button;
        fore = p.bad;
        break;
    default:
        if (hover)
            back = Blend(p.button, p.text, 0.08);
        break;
    }
    if (pressed)
        back = Blend(back, RGB(0, 0, 0), 0.15);
    RoundBox(dc, rc, back, frame, 10);

    if (kind == BUTTON_TAB_SELECTED) {
        // відкриту вкладку підкреслено кольором виділення
        RECT line = { rc.left + 10, rc.bottom - 4, rc.right - 10, rc.bottom - 1 };
        RoundBox(dc, line, p.accent, p.accent, 3);
    }

    wchar_t text[128] = {};
    GetWindowTextW(item->hwndItem, text, 128);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, fore);
    HGDIOBJ oldFont = SelectObject(dc, kind == BUTTON_TAB_SELECTED || kind == BUTTON_PRIMARY ? GetBoldFont() : GetUiFont());
    DrawTextW(dc, text, -1, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(dc, oldFont);
}

void Theme::DrawComboItem(const DRAWITEMSTRUCT* item)
{
    const Palette& p = Colors();
    HDC dc = item->hDC;
    RECT rc = item->rcItem;
    bool selected = (item->itemState & ODS_SELECTED) != 0 && !(item->itemState & ODS_COMBOBOXEDIT);

    HBRUSH brush = CreateSolidBrush(selected ? p.accent : p.editBg);
    FillRect(dc, &rc, brush);
    DeleteObject(brush);
    if ((int)item->itemID < 0)
        return;

    int length = (int)SendMessageW(item->hwndItem, CB_GETLBTEXTLEN, item->itemID, 0);
    std::wstring text(length + 1, L'\0');
    SendMessageW(item->hwndItem, CB_GETLBTEXT, item->itemID, (LPARAM)&text[0]);
    text.resize(length);

    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, selected ? RGB(255, 255, 255) : p.text);
    HGDIOBJ oldFont = SelectObject(dc, GetUiFont());
    RECT textRect = { rc.left + 4, rc.top, rc.right - 2, rc.bottom };
    DrawTextW(dc, text.c_str(), -1, &textRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    SelectObject(dc, oldFont);
}

void Theme::DrawCard(HDC dc, RECT rc, const std::wstring& title, const std::wstring& value,
                     const std::wstring& note, COLORREF stripe)
{
    const Palette& p = Colors();
    HBRUSH back = CreateSolidBrush(p.window);
    FillRect(dc, &rc, back);
    DeleteObject(back);
    RoundBox(dc, rc, p.panel, p.border, 14);
    RECT bar = { rc.left + 1, rc.top + 10, rc.left + 5, rc.bottom - 10 };
    RoundBox(dc, bar, stripe, stripe, 4);

    SetBkMode(dc, TRANSPARENT);
    HGDIOBJ oldFont = SelectObject(dc, GetUiFont());
    SetTextColor(dc, p.textDim);
    RECT titleRect = { rc.left + 16, rc.top + 7, rc.right - 10, rc.top + 27 };
    DrawTextW(dc, title.c_str(), -1, &titleRect, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);

    SelectObject(dc, GetBigFont());
    SetTextColor(dc, p.text);
    RECT valueRect = { rc.left + 16, rc.top + 26, rc.right - 10, rc.bottom - 4 };
    DrawTextW(dc, value.c_str(), -1, &valueRect, DT_LEFT | DT_SINGLELINE);
    SIZE size = {};
    GetTextExtentPoint32W(dc, value.c_str(), (int)value.size(), &size);

    SelectObject(dc, GetUiFont());
    SetTextColor(dc, stripe);
    RECT noteRect = { rc.left + 24 + size.cx, rc.top + 34, rc.right - 8, rc.bottom - 4 };
    DrawTextW(dc, note.c_str(), -1, &noteRect, DT_LEFT | DT_SINGLELINE | DT_END_ELLIPSIS);
    SelectObject(dc, oldFont);
}

void Theme::DrawBadge(HDC dc, RECT cell, const std::wstring& text, COLORREF color, COLORREF back)
{
    // позначка стану: заокруглений прямокутник з напівпрозорим фоном кольору стану
    HBRUSH brush = CreateSolidBrush(back);
    FillRect(dc, &cell, brush);
    DeleteObject(brush);
    SIZE size = {};
    GetTextExtentPoint32W(dc, text.c_str(), (int)text.size(), &size);
    int height = 22;
    int top = cell.top + (cell.bottom - cell.top - height) / 2;
    RECT pill = { cell.left + 6, top, cell.left + 6 + size.cx + 18, top + height };
    if (pill.right > cell.right - 2)
        pill.right = cell.right - 2;
    COLORREF fill = Blend(back, color, 0.20);
    RoundBox(dc, pill, fill, fill, height);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, color);
    DrawTextW(dc, text.c_str(), -1, &pill, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
}
