// Main.cpp — точка входу, головне вікно, вкладки і перемикання теми
// Інформаційна система фіксації порушень правил дорожнього руху
#include <memory>
#include <vector>
#include "Pages.h"
#include "Theme.h"
#include "resource.h"

#pragma comment(lib, "comctl32.lib")
// стиль елементів керування Windows 10/11 (Common Controls 6.0)
#pragma comment(linker, "\"/manifestdependency:type='win32' name='Microsoft.Windows.Common-Controls' version='6.0.0.0' processorArchitecture='*' publicKeyToken='6595b64144ccf1df' language='*'\"")

static Database g_db;
static Registry g_registry(g_db);
static std::vector<std::unique_ptr<Page>> g_pages;
static std::vector<HWND> g_tabs;    // кнопки вкладок
static HWND g_themeButton = nullptr;
static int g_current = 0;           // номер відкритої вкладки
static int g_width = WINDOW_W;      // поточна ширина робочої області
static int g_height = WINDOW_H;
static HWND g_main = nullptr;

const int TABS_X = 214;             // вкладки починаються праворуч від назви програми

// панель з формою праворуч (на сторінці статистики її немає)
static void UpdatePanel()
{
    RECT panel = { 0, 0, 0, 0 };
    if (!g_pages.empty() && g_pages[g_current]->HasForm()) {
        int dx = g_width > WINDOW_W ? g_width - WINDOW_W : 0;
        panel = { FORM_X - 14 + dx, TOP_Y - 8, g_width - 6, g_height - 8 };
    }
    Theme::SetPanel(panel);
    RedrawWindow(g_main, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}

static void SwitchPage(int index)
{
    g_pages[g_current]->Show(false);
    g_current = index;
    for (size_t i = 0; i < g_tabs.size(); ++i)
        Theme::SetButtonKind(g_tabs[i], (int)i == index ? BUTTON_TAB_SELECTED : BUTTON_TAB);
    g_pages[g_current]->OnShow();
    g_pages[g_current]->Show(true);
    UpdatePanel();
}

// таблиці: чергування фону рядків і колір окремих клітинок (стан штрафу)
static LRESULT ListCustomDraw(NMLVCUSTOMDRAW* draw)
{
    switch (draw->nmcd.dwDrawStage) {
    case CDDS_PREPAINT:
        return CDRF_NOTIFYITEMDRAW;
    case CDDS_ITEMPREPAINT:
        // виділений рядок програма зафарбовує сама, кольором поточної теми
        draw->nmcd.uItemState &= ~(CDIS_SELECTED | CDIS_FOCUS);
        return CDRF_NOTIFYSUBITEMDRAW;
    case CDDS_ITEMPREPAINT | CDDS_SUBITEM: {
        const Palette& p = Theme::Colors();
        HWND list = draw->nmcd.hdr.hwndFrom;
        int row = (int)draw->nmcd.dwItemSpec;
        draw->nmcd.uItemState &= ~(CDIS_SELECTED | CDIS_FOCUS);
        bool selected = (SendMessageW(list, LVM_GETITEMSTATE, row, LVIS_SELECTED) & LVIS_SELECTED) != 0;
        COLORREF back = selected ? p.selection : (row % 2) ? p.listAlt : p.listBg;
        COLORREF color = g_pages[g_current]->CellColor(list, (int)draw->nmcd.lItemlParam, draw->iSubItem);
        if (draw->iSubItem == g_pages[g_current]->BadgeColumn(list) && color != CLR_NONE) {
            // стан штрафу малюється позначкою
            RECT cell = {};
            cell.top = draw->iSubItem;
            cell.left = LVIR_BOUNDS;
            SendMessageW(list, LVM_GETSUBITEMRECT, row, (LPARAM)&cell);
            Theme::DrawBadge(draw->nmcd.hdc, cell, GetCellText(list, row, draw->iSubItem), color, back);
            return CDRF_SKIPDEFAULT;
        }
        draw->clrTextBk = back;
        draw->clrText = color == CLR_NONE ? p.listText : color;
        return CDRF_DODEFAULT;
    }
    }
    return CDRF_DODEFAULT;
}

static void ResizeWindow(int width, int height)
{
    if (g_pages.empty() || width <= 0 || height <= 0)
        return;
    g_width = width;
    g_height = height;
    int dx = width > WINDOW_W ? width - WINDOW_W : 0;
    int dy = height > WINDOW_H ? height - WINDOW_H : 0;
    for (auto& page : g_pages)
        page->Layout(dx, dy);
    MoveWindow(g_themeButton, WINDOW_W - 150 + dx, 10, 138, 32, TRUE);
    UpdatePanel();
}

// назва програми зліва у верхній смузі
static void PaintHeader(HDC dc)
{
    const Palette& p = Theme::Colors();
    RECT logo = { 12, 8, 50, 44 };
    Theme::RoundBox(dc, logo, p.accent, p.accent, 12);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(255, 255, 255));
    HGDIOBJ oldFont = SelectObject(dc, GetBoldFont());
    DrawTextW(dc, L"ПДР", -1, &logo, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    SelectObject(dc, GetTitleFont());
    SetTextColor(dc, p.text);
    RECT title = { 60, 5, TABS_X - 6, 29 };
    DrawTextW(dc, L"ПДР-Контроль", -1, &title, DT_LEFT | DT_SINGLELINE);
    SelectObject(dc, GetUiFont());
    SetTextColor(dc, p.textDim);
    RECT subtitle = { 60, 27, TABS_X - 6, 46 };
    DrawTextW(dc, L"облік порушень ПДР", -1, &subtitle, DT_LEFT | DT_SINGLELINE);
    SelectObject(dc, oldFont);
}

static void UpdateThemeButton()
{
    SetText(g_themeButton, Theme::IsDark() ? L"Світла тема" : L"Темна тема");
}

static void CreatePages(HWND hwnd)
{
    g_pages.push_back(std::make_unique<ViolationsPage>(hwnd, g_registry));
    g_pages.push_back(std::make_unique<DriversPage>(hwnd, g_registry));
    g_pages.push_back(std::make_unique<VehiclesPage>(hwnd, g_registry));
    g_pages.push_back(std::make_unique<TypesPage>(hwnd, g_registry));
    g_pages.push_back(std::make_unique<InspectorsPage>(hwnd, g_registry));
    g_pages.push_back(std::make_unique<StatsPage>(hwnd, g_registry));

    // вкладки — це кнопки, які малює програма
    g_main = hwnd;
    int x = TABS_X;
    for (size_t i = 0; i < g_pages.size(); ++i) {
        std::wstring title = g_pages[i]->Title();
        int w = 36 + (int)title.size() * 8;
        HWND tab = CreateButtonCtl(hwnd, ID_TAB_FIRST + (int)i, title, x, 8, w, 36);
        Theme::SetButtonKind(tab, BUTTON_TAB);
        ShowWindow(tab, SW_SHOW);
        g_tabs.push_back(tab);
        x += w + 4;
    }
    g_themeButton = CreateButtonCtl(hwnd, ID_THEME, L"", WINDOW_W - 150, 10, 138, 32);
    ShowWindow(g_themeButton, SW_SHOW);
    UpdateThemeButton();

    for (auto& page : g_pages)
        page->Create();
    Theme::Apply(hwnd);
    SwitchPage(0);
}

LRESULT CALLBACK MainWindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_CREATE:
        CreatePages(hwnd);
        return 0;

    case WM_SIZE:
        ResizeWindow(LOWORD(lParam), HIWORD(lParam));
        InvalidateRect(hwnd, nullptr, TRUE);
        return 0;

    case WM_GETMINMAXINFO: {
        // вікно не можна зробити меншим за початковий розмір
        MINMAXINFO* info = reinterpret_cast<MINMAXINFO*>(lParam);
        RECT rect = { 0, 0, WINDOW_W, WINDOW_H };
        AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, FALSE);
        info->ptMinTrackSize.x = rect.right - rect.left;
        info->ptMinTrackSize.y = rect.bottom - rect.top;
        return 0;
    }

    case WM_ERASEBKGND: {
        RECT rc;
        GetClientRect(hwnd, &rc);
        FillRect((HDC)wParam, &rc, Theme::WindowBrush());
        return 1;
    }

    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        const Palette& p = Theme::Colors();
        PaintHeader(dc);
        // лінія під верхньою смугою
        RECT line = { 0, BAR_H - 1, g_width, BAR_H };
        HBRUSH brush = CreateSolidBrush(p.border);
        FillRect(dc, &line, brush);
        DeleteObject(brush);
        // панель із формою
        RECT panel = Theme::Panel();
        if (panel.right > panel.left)
            Theme::RoundBox(dc, panel, p.panel, p.border, 16);
        EndPaint(hwnd, &ps);
        return 0;
    }

    case WM_CTLCOLORSTATIC:
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORLISTBOX:
        return Theme::CtlColor(msg, (HDC)wParam, (HWND)lParam);

    case WM_MEASUREITEM: {
        // висота рядків у випадаючих списках
        MEASUREITEMSTRUCT* measure = reinterpret_cast<MEASUREITEMSTRUCT*>(lParam);
        if (measure->CtlType == ODT_COMBOBOX)
            measure->itemHeight = 21;
        return TRUE;
    }

    case WM_DRAWITEM: {
        DRAWITEMSTRUCT* item = reinterpret_cast<DRAWITEMSTRUCT*>(lParam);
        if (item->CtlType == ODT_BUTTON)
            Theme::DrawButton(item);
        else if (item->CtlType == ODT_COMBOBOX)
            Theme::DrawComboItem(item);
        else if (g_current < (int)g_pages.size())
            g_pages[g_current]->OnDrawItem(item);
        return TRUE;
    }

    case WM_NOTIFY: {
        NMHDR* header = reinterpret_cast<NMHDR*>(lParam);
        if (g_current >= (int)g_pages.size())
            return 0;
        wchar_t className[64] = {};
        GetClassNameW(header->hwndFrom, className, 64);
        if (header->code == NM_CUSTOMDRAW && lstrcmpiW(className, WC_LISTVIEWW) == 0)
            return ListCustomDraw(reinterpret_cast<NMLVCUSTOMDRAW*>(lParam));
        return g_pages[g_current]->OnNotify(header);
    }

    case WM_COMMAND: {
        int id = LOWORD(wParam);
        int code = HIWORD(wParam);
        bool clicked = code == BN_CLICKED || code == BN_DOUBLECLICKED;
        if (id >= ID_TAB_FIRST && id < ID_TAB_FIRST + (int)g_pages.size() && clicked) {
            SwitchPage(id - ID_TAB_FIRST);
            return 0;
        }
        if (id == ID_THEME && clicked) {
            Theme::Toggle();
            UpdateThemeButton();
            Theme::Apply(hwnd);
            UpdatePanel();
            return 0;
        }
        if (g_current < (int)g_pages.size())
            g_pages[g_current]->OnCommand(id, code);
        return 0;
    }

    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int)
{
    INITCOMMONCONTROLSEX controls = {};
    controls.dwSize = sizeof(controls);
    controls.dwICC = ICC_LISTVIEW_CLASSES | ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&controls);
    InitUiFont();
    Theme::Load();

    // файл бази даних pdr.db лежить у тій самій папці, що й програма
    wchar_t exePath[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, exePath, MAX_PATH);
    std::wstring dbPath = exePath;
    dbPath = dbPath.substr(0, dbPath.find_last_of(L"\\/") + 1) + L"pdr.db";

    if (!g_db.Open(ToUtf8(dbPath)) || !g_registry.CreateTables()) {
        ShowError(nullptr, L"Не вдалося відкрити базу даних:\n" + dbPath + L"\n\n" + ToWide(g_db.Error()));
        return 1;
    }
    if (g_registry.IsEmpty() && !g_registry.FillDemoData())
        ShowError(nullptr, L"Не вдалося заповнити базу початковими даними:\n" + ToWide(g_registry.Error()));

    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = MainWindowProc;
    wc.hInstance = instance;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(IDI_APP));
    wc.hIconSm = (HICON)LoadImageW(instance, MAKEINTRESOURCEW(IDI_APP), IMAGE_ICON, 16, 16, 0);
    wc.hbrBackground = nullptr;     // фон малюється в WM_ERASEBKGND кольором теми
    wc.lpszClassName = L"PdrControlMainWindow";
    RegisterClassExW(&wc);

    // початкова робоча область WINDOW_W x WINDOW_H; вікно можна розгорнути на весь екран
    DWORD style = WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN;
    RECT rect = { 0, 0, WINDOW_W, WINDOW_H };
    AdjustWindowRect(&rect, style, FALSE);
    HWND hwnd = CreateWindowExW(0, wc.lpszClassName, L"Інформаційна система фіксації порушень ПДР", style,
                                CW_USEDEFAULT, CW_USEDEFAULT, rect.right - rect.left, rect.bottom - rect.top,
                                nullptr, nullptr, instance, nullptr);
    if (!hwnd)
        return 1;
    ShowWindow(hwnd, SW_SHOWMAXIMIZED);     // програма відкривається на весь екран
    UpdateWindow(hwnd);

    MSG msg = {};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        // IsDialogMessage дає переходити між полями клавішею Tab
        if (!IsDialogMessageW(hwnd, &msg)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
    return (int)msg.wParam;
}
