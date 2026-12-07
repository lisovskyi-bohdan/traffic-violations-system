// Page.cpp — спільні методи сторінок
#include "Page.h"
#include "Theme.h"

void Page::Show(bool visible)
{
    for (HWND control : controls)
        ShowWindow(control, visible ? SW_SHOW : SW_HIDE);
}

HWND Page::Keep(HWND control, Anchor anchor)
{
    controls.push_back(control);
    RECT rc;
    GetWindowRect(control, &rc);
    MapWindowPoints(HWND_DESKTOP, parent, (POINT*)&rc, 2);
    placed.push_back({ control, rc, anchor, {} });
    return control;
}

void Page::Layout(int dx, int dy)
{
    for (Placed& p : placed) {
        const Anchor& a = p.anchor;
        int x = p.start.left + (int)(a.moveX * dx);
        int y = p.start.top + (int)(a.moveY * dy);
        int w = p.start.right - p.start.left + (int)(a.growX * dx);
        int h = p.start.bottom - p.start.top + (int)(a.growY * dy);
        MoveWindow(p.control, x, y, w, h, TRUE);

        // у таблиці стовпці розширюються пропорційно до її ширини
        wchar_t className[64] = {};
        GetClassNameW(p.control, className, 64);
        if (a.growX == 0 || lstrcmpiW(className, WC_LISTVIEWW) != 0)
            continue;
        HWND header = (HWND)SendMessageW(p.control, LVM_GETHEADER, 0, 0);
        int count = (int)SendMessageW(header, HDM_GETITEMCOUNT, 0, 0);
        if (p.columns.empty())
            for (int i = 0; i < count; ++i)
                p.columns.push_back((int)SendMessageW(p.control, LVM_GETCOLUMNWIDTH, i, 0));
        int startWidth = p.start.right - p.start.left;
        for (int i = 0; i < count && i < (int)p.columns.size(); ++i)
            SendMessageW(p.control, LVM_SETCOLUMNWIDTH, i, p.columns[i] * w / startWidth);
    }
}

HWND Page::FormTitle(const std::wstring& text)
{
    HWND label = Keep(CreateLabel(parent, text, FORM_X, TOP_Y + 4, FIELD_X + FIELD_W - FORM_X, 24), ANCHOR_RIGHT);
    SendMessageW(label, WM_SETFONT, (WPARAM)GetBoldFont(), TRUE);
    return label;
}

HWND Page::FormEdit(const std::wstring& caption, int id, int row, DWORD style)
{
    Keep(CreateLabel(parent, caption, FORM_X, RowY(row) + 3, FORM_LABEL_W), ANCHOR_RIGHT);
    return Keep(CreateEditBox(parent, id, FIELD_X, RowY(row), FIELD_W, 25, style), ANCHOR_RIGHT);
}

HWND Page::FormCombo(const std::wstring& caption, int id, int row)
{
    Keep(CreateLabel(parent, caption, FORM_X, RowY(row) + 3, FORM_LABEL_W), ANCHOR_RIGHT);
    return Keep(CreateComboBox(parent, id, FIELD_X, RowY(row), FIELD_W), ANCHOR_RIGHT);
}

HWND Page::FormDate(const std::wstring& caption, int id, int row, bool timeMode)
{
    Keep(CreateLabel(parent, caption, FORM_X, RowY(row) + 3, FORM_LABEL_W), ANCHOR_RIGHT);
    HWND edit = Keep(CreateDateEdit(parent, id, FIELD_X, RowY(row), timeMode ? 70 : 110), ANCHOR_RIGHT);
    Keep(CreateLabel(parent, timeMode ? L"ГГ:ХХ" : L"ДД.ММ.РРРР", FIELD_X + (timeMode ? 80 : 120), RowY(row) + 3, 120),
         ANCHOR_RIGHT);
    return edit;
}

void Page::FormButtons(int firstId, int row)
{
    int w = (FIELD_X + FIELD_W - FORM_X - 10) / 2;
    int y = RowY(row) + 6;
    HWND add = Keep(CreateButtonCtl(parent, firstId, L"Додати", FORM_X, y, w, 32), ANCHOR_RIGHT);
    Keep(CreateButtonCtl(parent, firstId + 1, L"Зберегти зміни", FORM_X + w + 10, y, w, 32), ANCHOR_RIGHT);
    HWND remove = Keep(CreateButtonCtl(parent, firstId + 2, L"Видалити", FORM_X, y + 40, w, 32), ANCHOR_RIGHT);
    Keep(CreateButtonCtl(parent, firstId + 3, L"Очистити форму", FORM_X + w + 10, y + 40, w, 32), ANCHOR_RIGHT);
    Theme::SetButtonKind(add, BUTTON_PRIMARY);
    Theme::SetButtonKind(remove, BUTTON_DANGER);
}

bool Page::IsSelectionChanged(NMHDR* header, HWND list) const
{
    if (header->hwndFrom != list || header->code != LVN_ITEMCHANGED)
        return false;
    NMLISTVIEW* info = reinterpret_cast<NMLISTVIEW*>(header);
    return (info->uChanged & LVIF_STATE) && (info->uNewState & LVIS_SELECTED) && !(info->uOldState & LVIS_SELECTED);
}
