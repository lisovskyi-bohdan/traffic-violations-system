// StatsPage.cpp — статистика за період, діаграма і збереження звітів
#include "Pages.h"
#include "ReportWriter.h"
#include "Theme.h"
#include <algorithm>

void StatsPage::Create()
{
    Keep(CreateLabel(parent, L"Період з", LIST_X, TOP_Y + 3, 62));
    from = Keep(CreateDateEdit(parent, ID_STAT_FROM, LIST_X + 65, TOP_Y, 115));
    Keep(CreateLabel(parent, L"по", LIST_X + 200, TOP_Y + 3, 22));
    to = Keep(CreateDateEdit(parent, ID_STAT_TO, LIST_X + 225, TOP_Y, 115));
    HWND show = Keep(CreateButtonCtl(parent, ID_STAT_SHOW, L"Показати", LIST_X + 365, TOP_Y - 3, 110, 32));
    Theme::SetButtonKind(show, BUTTON_PRIMARY);
    Keep(CreateButtonCtl(parent, ID_STAT_REPORT, L"Зберегти звіт (TXT)", LIST_X + 585, TOP_Y - 3, 180, 32));
    Keep(CreateButtonCtl(parent, ID_STAT_EXCEL, L"Експорт порушень в Excel", LIST_X + 775, TOP_Y - 3, 200, 32));

    summary = Keep(CreateListView(parent, ID_STAT_SUMMARY, LIST_X, LIST_Y, 570, 180), { 0, 0.5f, 0, 0 });
    AddColumn(summary, 0, L"Показник", 300);
    AddColumn(summary, 1, L"Кількість", 110, true);
    AddColumn(summary, 2, L"Сума, грн", 135, true);

    byType = Keep(CreateListView(parent, ID_STAT_TYPES, LIST_X, LIST_Y + 192, 570, LIST_H - 192), { 0, 0.5f, 0, 1 });
    AddColumn(byType, 0, L"№", 32);
    AddColumn(byType, 1, L"Стаття", 70);
    AddColumn(byType, 2, L"Порушення", 280);
    AddColumn(byType, 3, L"Кількість", 75, true);
    AddColumn(byType, 4, L"Сума, грн", 85, true);

    byDriver = Keep(CreateListView(parent, ID_STAT_DRIVERS, 595, LIST_Y, 593, 180), { 0.5f, 0.5f, 0, 0 });
    AddColumn(byDriver, 0, L"Водій (найбільше порушень)", 230);
    AddColumn(byDriver, 1, L"Посвідчення", 115);
    AddColumn(byDriver, 2, L"Порушень", 95, true);
    AddColumn(byDriver, 3, L"Сума, грн", 125, true);

    chart = Keep(CreateWindowExW(0, L"STATIC", L"", WS_CHILD | SS_OWNERDRAW, 595, LIST_Y + 192, 593, LIST_H - 192,
                                 parent, (HMENU)(INT_PTR)ID_STAT_CHART, GetModuleHandleW(nullptr), nullptr),
                 { 0.5f, 0.5f, 0, 1 });
}

void StatsPage::Refresh()
{
    std::string today = reg.Today();
    if (firstShow) {
        // за замовчуванням — з початку поточного року до сьогодні
        SetDate(from, today.substr(0, 4) + "-01-01");
        SetDate(to, today);
        firstShow = false;
    }
    std::string dateFrom, dateTo;
    if (!ReadPeriod(dateFrom, dateTo))
        return;
    stats = reg.GetStatistics(dateFrom, dateTo);

    ClearRows(summary);
    AddRow(summary, { L"Усього зафіксовано порушень", std::to_wstring(stats.total), std::to_wstring(stats.totalSum) }, 1);
    AddRow(summary, { L"Сплачено", std::to_wstring(stats.paid), std::to_wstring(stats.paidSum) }, 2);
    AddRow(summary, { L"Не сплачено", std::to_wstring(stats.unpaid), std::to_wstring(stats.unpaidSum) }, 3);
    AddRow(summary, { L"   з них прострочено (подвійний розмір)", std::to_wstring(stats.overdue),
                      std::to_wstring(stats.overdueSum) }, 4);
    AddRow(summary, { L"Оскаржено", std::to_wstring(stats.appealed), std::to_wstring(stats.appealedSum) }, 5);

    ClearRows(byType);
    int n = 1;
    for (const StatRow& row : stats.byType) {
        AddRow(byType, { std::to_wstring(n), ToWide(row.name), ToWide(row.details), std::to_wstring(row.count),
                         std::to_wstring(row.sum) }, n);
        ++n;
    }

    ClearRows(byDriver);
    for (const StatRow& row : stats.byDriver)
        AddRow(byDriver, { ToWide(row.name), ToWide(row.details), std::to_wstring(row.count), std::to_wstring(row.sum) }, n++);

    InvalidateRect(chart, nullptr, TRUE);
}

void StatsPage::OnCommand(int id, int code)
{
    if (code != BN_CLICKED)
        return;
    if (id == ID_STAT_SHOW)
        Refresh();
    else if (id == ID_STAT_REPORT)
        SaveReport();
    else if (id == ID_STAT_EXCEL)
        SaveExcel();
}

bool StatsPage::ReadPeriod(std::string& dateFrom, std::string& dateTo)
{
    if (!ReadDate(from, dateFrom) || !ReadDate(to, dateTo)) {
        ShowError(parent, L"Дати періоду вводяться у форматі ДД.ММ.РРРР.");
        return false;
    }
    if (dateFrom > dateTo) {
        ShowError(parent, L"Початок періоду не може бути пізнішим за його кінець.");
        return false;
    }
    return true;
}

void StatsPage::SaveReport()
{
    std::string dateFrom, dateTo;
    if (!ReadPeriod(dateFrom, dateTo))
        return;
    std::wstring path;
    if (!AskSaveFile(parent, L"Текстовий файл (*.txt)\0*.txt\0", L"txt", L"Звіт_ПДР_" + ToWide(reg.Today()), path))
        return;
    Statistics s = reg.GetStatistics(dateFrom, dateTo);
    if (ReportWriter::SaveToFile(path, ReportWriter::BuildText(s, dateFrom, dateTo, reg.Today())))
        ShowInfo(parent, L"Звіт збережено у файл:\n" + path);
    else
        ShowError(parent, L"Не вдалося записати файл. Перевірте, чи він не відкритий в іншій програмі.");
}

void StatsPage::SaveExcel()
{
    ViolationFilter filter;
    if (!ReadPeriod(filter.dateFrom, filter.dateTo))
        return;
    std::wstring path;
    if (!AskSaveFile(parent, L"Книга Excel (*.xlsx)\0*.xlsx\0", L"xlsx", L"Порушення_" + ToWide(reg.Today()), path))
        return;
    std::vector<Violation> list = reg.GetViolations(filter);
    if (ReportWriter::SaveToFile(path, ReportWriter::BuildXlsx(list), false))
        ShowInfo(parent, L"Вивантажено записів: " + std::to_wstring(list.size()) + L"\nФайл: " + path);
    else
        ShowError(parent, L"Не вдалося записати файл. Перевірте, чи він не відкритий в іншій програмі.");
}

void StatsPage::OnDrawItem(DRAWITEMSTRUCT* item)
{
    if (item->hwndItem != chart)
        return;
    HDC dc = item->hDC;
    RECT rc = item->rcItem;
    const Palette& p = Theme::Colors();
    HBRUSH back = CreateSolidBrush(p.window);
    FillRect(dc, &rc, back);
    DeleteObject(back);
    Theme::RoundBox(dc, rc, p.panel, p.border, 14);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, p.text);
    HGDIOBJ oldFont = SelectObject(dc, GetBoldFont());

    RECT titleRect = { rc.left + 12, rc.top + 8, rc.right - 12, rc.top + 32 };
    DrawTextW(dc, L"Кількість порушень за статтями КУпАП", -1, &titleRect, DT_LEFT | DT_SINGLELINE);
    SelectObject(dc, GetUiFont());

    if (stats.byType.empty()) {
        RECT emptyRect = { rc.left + 12, rc.top + 45, rc.right - 12, rc.top + 70 };
        DrawTextW(dc, L"За обраний період порушень немає.", -1, &emptyRect, DT_LEFT | DT_SINGLELINE);
        SelectObject(dc, oldFont);
        return;
    }

    int maxCount = 1;
    for (const StatRow& row : stats.byType)
        maxCount = std::max(maxCount, row.count);

    int top = rc.top + 48;
    int barHeight = 24, gap = 12;
    // кількість стовпчиків залежить від висоти діаграми (вікно можна розгорнути)
    int rows = std::min((int)stats.byType.size(), (int)(rc.bottom - top - 8) / (barHeight + gap));
    int labelWidth = 95;
    int barLeft = rc.left + 12 + labelWidth + 8;
    int barMax = rc.right - 60 - barLeft;

    for (int i = 0; i < rows; ++i) {
        const StatRow& row = stats.byType[i];
        int y = top + i * (barHeight + gap);
        RECT labelRect = { rc.left + 12, y, rc.left + 12 + labelWidth, y + barHeight };
        std::wstring label = std::to_wstring(i + 1) + L") " + ToWide(row.name);
        DrawTextW(dc, label.c_str(), -1, &labelRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

        int width = std::max(8, barMax * row.count / maxCount);
        RECT bar = { barLeft, y + 2, barLeft + width, y + barHeight - 2 };
        // один колір, який поступово світлішає від найчастішої статті до рідших
        COLORREF color = Theme::Blend(p.accent, p.panel, std::min(0.55, 0.06 * i));
        Theme::RoundBox(dc, bar, color, color, 8);

        RECT valueRect = { bar.right + 8, y, rc.right - 8, y + barHeight };
        std::wstring value = std::to_wstring(row.count);
        DrawTextW(dc, value.c_str(), -1, &valueRect, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    }
    SelectObject(dc, oldFont);
}
