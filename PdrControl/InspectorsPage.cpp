// InspectorsPage.cpp — інспектори патрульної поліції і результати їхньої роботи.
// У постанові обов'язково зазначається посадова особа, яка її винесла (ст. 283 КУпАП),
// тому за інспектором можна побачити всі його постанови і те, скільки з них сплачено.
#include "Pages.h"
#include "Validator.h"
#include "Theme.h"

// спеціальні звання поліцейських (ст. 80 Закону України «Про Національну поліцію»)
static const wchar_t* RANKS[] = { L"рядовий поліції", L"капрал поліції", L"сержант поліції",
    L"старший сержант поліції", L"молодший лейтенант поліції", L"лейтенант поліції",
    L"старший лейтенант поліції", L"капітан поліції", L"майор поліції", L"підполковник поліції" };

void InspectorsPage::Create()
{
    Keep(CreateLabel(parent, L"Інспектори і результати їхньої роботи. Оберіть інспектора, щоб побачити його постанови.",
                     LIST_X, TOP_Y + 3, LIST_W));

    // верхня таблиця отримує 40 % додаткової висоти вікна, нижня — 60 %
    list = Keep(CreateListView(parent, ID_INS_LIST, LIST_X, LIST_Y, LIST_W, 256), { 0, 1, 0, 0.4f });
    AddColumn(list, 0, L"№", 36);
    AddColumn(list, 1, L"Прізвище, ім'я, по батькові", 190);
    AddColumn(list, 2, L"Звання", 140);
    AddColumn(list, 3, L"Жетон", 70);
    AddColumn(list, 4, L"Постанов", 72, true);
    AddColumn(list, 5, L"Сума, грн", 80, true);
    AddColumn(list, 6, L"Сплачено", 70, true);
    AddColumn(list, 7, L"Остання", 80);

    detailTitle = Keep(CreateLabel(parent, L"Постанови обраного інспектора", LIST_X, LIST_Y + 266, LIST_W, 24),
                       { 0, 1, 0.4f, 0 });
    SendMessageW(detailTitle, WM_SETFONT, (WPARAM)GetBoldFont(), TRUE);
    detail = Keep(CreateListView(parent, ID_INS_DETAIL, LIST_X, LIST_Y + 292, LIST_W, LIST_H - 292),
                  { 0, 1, 0.4f, 0.6f });
    AddColumn(detail, 0, L"№ постанови", 110);
    AddColumn(detail, 1, L"Дата", 85);
    AddColumn(detail, 2, L"Водій", 175);
    AddColumn(detail, 3, L"Номер", 90);
    AddColumn(detail, 4, L"Стаття", 75);
    AddColumn(detail, 5, L"Штраф", 65, true);
    AddColumn(detail, 6, L"Стан", 130);

    FormTitle(L"Інспектор");
    name = FormEdit(L"ПІБ:", ID_INS_NAME, 0);
    rank = FormCombo(L"Звання:", ID_INS_RANK, 1);
    for (const wchar_t* r : RANKS)
        ComboAdd(rank, r, 0);
    badge = FormEdit(L"№ жетона:", ID_INS_BADGE, 2, ES_NUMBER);
    unit = FormEdit(L"Підрозділ:", ID_INS_UNIT, 3);
    FormButtons(ID_INS_ADD, 4);
    summary = Keep(CreateLabel(parent, L"", FORM_X, RowY(7) + 6, FIELD_X + FIELD_W - FORM_X, 110), ANCHOR_RIGHT);
}

void InspectorsPage::Refresh()
{
    inspectors = reg.GetInspectors();
    ClearRows(list);
    for (const Inspector& i : inspectors) {
        std::wstring share = i.violations ? std::to_wstring(i.paid * 100 / i.violations) + L" %" : L"–";
        // у таблиці звання без слова «поліції», щоб воно вміщалося
        std::wstring rankText = ToWide(i.rank);
        size_t suffix = rankText.find(L" поліції");
        if (suffix != std::wstring::npos)
            rankText.erase(suffix);
        AddRow(list, { std::to_wstring(i.id), ToWide(i.fullName), rankText, ToWide(i.badgeNo),
                       std::to_wstring(i.violations), std::to_wstring(i.fineSum), share, ShowDate(i.lastDate) }, i.id);
    }
    if (currentId != 0)
        SelectRowById(list, currentId);
    else
        ShowDetail(0);
}

void InspectorsPage::ShowDetail(int inspectorId)
{
    ClearRows(detail);
    detailRows.clear();
    if (inspectorId == 0) {
        SetText(detailTitle, L"Постанови обраного інспектора");
        return;
    }
    ViolationFilter filter;
    filter.inspectorId = inspectorId;
    detailRows = reg.GetViolations(filter);
    for (const Violation& v : detailRows)
        AddRow(detail, { ToWide(v.docNo), ShowDate(v.date), ToWide(v.driverName), ToWide(v.plate), ToWide(v.article),
                         std::to_wstring(v.fine), ToWide(v.StatusText()) }, v.id);
    SetText(detailTitle, L"Постанови обраного інспектора: " + std::to_wstring(detailRows.size()));
}

COLORREF InspectorsPage::CellColor(HWND table, int id, int column) const
{
    if (table != detail || column != 6)
        return CLR_NONE;
    const Palette& p = Theme::Colors();
    for (const Violation& v : detailRows) {
        if (v.id != id)
            continue;
        if (v.status == STATUS_PAID)
            return p.good;
        if (v.status == STATUS_APPEALED)
            return p.warn;
        return v.overdue ? p.bad : p.textDim;
    }
    return CLR_NONE;
}

void InspectorsPage::FillForm(const Inspector& i)
{
    currentId = i.id;
    SetText(name, ToWide(i.fullName));
    ComboSelectText(rank, ToWide(i.rank));
    SetText(badge, ToWide(i.badgeNo));
    SetText(unit, ToWide(i.unit));
    std::wstring text = L"Винесено постанов: " + std::to_wstring(i.violations) + L"\nСума штрафів: " +
                        std::to_wstring(i.fineSum) + L" грн\nСплачено: " + std::to_wstring(i.paid);
    if (i.violations)
        text += L" (" + std::to_wstring(i.paid * 100 / i.violations) + L" %)";
    if (!i.lastDate.empty())
        text += L"\nОстання постанова: " + ShowDate(i.lastDate);
    SetText(summary, text);
    ShowDetail(i.id);
}

void InspectorsPage::ClearForm()
{
    currentId = 0;
    SetText(name, L"");
    SendMessageW(rank, CB_SETCURSEL, (WPARAM)-1, 0);
    SetText(badge, L"");
    SetText(unit, L"");
    SetText(summary, L"");
    ClearSelection(list);
    ShowDetail(0);
}

bool InspectorsPage::ReadForm(Inspector& i)
{
    std::wstring fullName = Trim(GetText(name));
    std::wstring number = Trim(GetText(badge));
    if (!Validator::IsPersonName(fullName) || fullName.find(L' ') == std::wstring::npos) {
        ShowError(parent, L"Вкажіть прізвище та ім'я інспектора (лише літери).");
        return false;
    }
    if (ComboGetText(rank).empty()) {
        ShowError(parent, L"Оберіть спеціальне звання інспектора.");
        return false;
    }
    if (!Validator::IsDigits(number, 4, 8)) {
        ShowError(parent, L"Номер жетона має містити від 4 до 8 цифр.");
        return false;
    }
    i.id = currentId;
    i.fullName = ToUtf8(fullName);
    i.rank = ToUtf8(ComboGetText(rank));
    i.badgeNo = ToUtf8(number);
    i.unit = ToUtf8(Trim(GetText(unit)));
    return true;
}

void InspectorsPage::OnCommand(int id, int code)
{
    if (code != BN_CLICKED)
        return;

    switch (id) {
    case ID_INS_ADD: {
        Inspector i;
        if (!ReadForm(i))
            return;
        if (!reg.AddInspector(i)) {
            ShowError(parent, ToWide(reg.Error()));
            return;
        }
        currentId = i.id;
        Refresh();
        break;
    }
    case ID_INS_SAVE: {
        if (currentId == 0) {
            ShowError(parent, L"Спочатку оберіть інспектора в таблиці.");
            return;
        }
        Inspector i;
        if (!ReadForm(i))
            return;
        if (!reg.UpdateInspector(i)) {
            ShowError(parent, ToWide(reg.Error()));
            return;
        }
        Refresh();
        ShowInfo(parent, L"Зміни збережено.");
        break;
    }
    case ID_INS_DELETE: {
        if (currentId == 0) {
            ShowError(parent, L"Спочатку оберіть інспектора в таблиці.");
            return;
        }
        if (!AskYesNo(parent, L"Видалити обраного інспектора?"))
            return;
        if (!reg.DeleteInspector(currentId)) {
            ShowError(parent, ToWide(reg.Error()));
            return;
        }
        ClearForm();
        Refresh();
        break;
    }
    case ID_INS_CLEAR:
        ClearForm();
        break;
    }
}

LRESULT InspectorsPage::OnNotify(NMHDR* header)
{
    if (IsSelectionChanged(header, list)) {
        int id = GetSelectedId(list);
        for (const Inspector& i : inspectors)
            if (i.id == id)
                FillForm(i);
    }
    return 0;
}
