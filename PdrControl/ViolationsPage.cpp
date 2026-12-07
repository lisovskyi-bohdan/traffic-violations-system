// ViolationsPage.cpp — фіксація порушень, пошук, позначення оплати
#include "Pages.h"
#include "Validator.h"
#include "Theme.h"

void ViolationsPage::Create()
{
    Keep(CreateLabel(parent, L"Пошук:", LIST_X, TOP_Y + 3, 55));
    search = Keep(CreateEditBox(parent, ID_VIO_SEARCH, LIST_X + 58, TOP_Y, 330));
    SetCue(search, L"Прізвище, номер авто або постанови");
    Keep(CreateLabel(parent, L"Стан:", LIST_X + 410, TOP_Y + 3, 45));
    filter = Keep(CreateComboBox(parent, ID_VIO_FILTER, LIST_X + 458, TOP_Y, 170));
    ComboAdd(filter, L"Усі", -1);
    ComboAdd(filter, L"Не сплачено", STATUS_UNPAID);
    ComboAdd(filter, L"Прострочені", 3);
    ComboAdd(filter, L"Сплачено", STATUS_PAID);
    ComboAdd(filter, L"Оскаржено", STATUS_APPEALED);
    ComboSelectId(filter, -1);

    // картки з підсумками; при розширенні вікна кожна отримує чверть додаткової ширини
    int cardW = (LIST_W - 3 * 10) / 4;
    for (int i = 0; i < 4; ++i) {
        cards[i] = Keep(CreateWindowExW(0, L"STATIC", L"", WS_CHILD | SS_OWNERDRAW, LIST_X + i * (cardW + 10), LIST_Y,
                                        cardW, 66, parent, (HMENU)(INT_PTR)(ID_VIO_CARD1 + i),
                                        GetModuleHandleW(nullptr), nullptr),
                        { i * 0.25f, 0.25f, 0, 0 });
    }
    list = Keep(CreateListView(parent, ID_VIO_LIST, LIST_X, LIST_Y + 78, LIST_W, LIST_H - 78), ANCHOR_STRETCH);
    AddColumn(list, 0, L"№ постанови", 110);
    AddColumn(list, 1, L"Дата", 82);
    AddColumn(list, 2, L"Водій", 150);
    AddColumn(list, 3, L"Номер", 85);
    AddColumn(list, 4, L"Стаття", 68);
    AddColumn(list, 5, L"Штраф", 60, true);
    AddColumn(list, 6, L"До сплати", 75, true);
    AddColumn(list, 7, L"Стан", 108);

    FormTitle(L"Постанова про адміністративне порушення");
    docNo = FormEdit(L"№ постанови:", ID_VIO_DOC, 0);
    date = FormDate(L"Дата:", ID_VIO_DATE, 1);
    time = FormDate(L"Час:", ID_VIO_TIME, 2, true);
    place = FormEdit(L"Місце:", ID_VIO_PLACE, 3);
    driver = FormCombo(L"Водій:", ID_VIO_DRIVER, 4);
    vehicle = FormCombo(L"Транспорт:", ID_VIO_VEHICLE, 5);
    type = FormCombo(L"Порушення:", ID_VIO_TYPE, 6);
    inspector = FormCombo(L"Інспектор:", ID_VIO_INSPECTOR, 7);
    fine = FormEdit(L"Штраф, грн:", ID_VIO_FINE, 8, ES_NUMBER);
    status = FormCombo(L"Стан:", ID_VIO_STATUS, 9);
    note = FormEdit(L"Примітка:", ID_VIO_NOTE, 10);
    ComboAdd(status, L"Не сплачено", STATUS_UNPAID);
    ComboAdd(status, L"Сплачено", STATUS_PAID);
    ComboAdd(status, L"Оскаржено", STATUS_APPEALED);
    SendMessageW(vehicle, CB_SETDROPPEDWIDTH, 330, 0);
    SendMessageW(type, CB_SETDROPPEDWIDTH, 470, 0);

    FormButtons(ID_VIO_ADD, 11);
    int w = FIELD_X + FIELD_W - FORM_X;
    HWND paid = Keep(CreateButtonCtl(parent, ID_VIO_PAID, L"Позначити штраф сплаченим", FORM_X, RowY(13) + 18, w, 32),
                     ANCHOR_RIGHT);
    Theme::SetButtonKind(paid, BUTTON_PRIMARY);
    info = Keep(CreateLabel(parent, L"", FORM_X, RowY(14) + 30, w, 50), ANCHOR_RIGHT);
}

void ViolationsPage::OnShow()
{
    FillCombos();
    Refresh();
    if (GetText(docNo).empty())
        ClearForm();
}

void ViolationsPage::FillCombos()
{
    // запам'ятати вибір, бо списки заповнюються заново
    int driverId = ComboGetId(driver), vehicleId = ComboGetId(vehicle);
    int typeId = ComboGetId(type), inspectorId = ComboGetId(inspector);

    ComboClear(driver);
    for (const Driver& d : reg.GetDrivers())
        ComboAdd(driver, ToWide(d.FullName() + " (" + d.licenseNo + ")"), d.id);

    vehicles = reg.GetVehicles();
    ComboClear(vehicle);
    for (const Vehicle& v : vehicles)
        ComboAdd(vehicle, ToWide(v.Title()), v.id);

    types = reg.GetTypes();
    ComboClear(type);
    for (const ViolationType& t : types)
        ComboAdd(type, ToWide(t.Title() + " (" + std::to_string(t.fine) + " грн)"), t.id);

    ComboClear(inspector);
    for (const Inspector& i : reg.GetInspectors())
        ComboAdd(inspector, ToWide(i.fullName + (i.rank.empty() ? "" : ", " + i.rank)), i.id);

    ComboSelectId(driver, driverId);
    ComboSelectId(vehicle, vehicleId);
    ComboSelectId(type, typeId);
    ComboSelectId(inspector, inspectorId);
}

void ViolationsPage::Refresh()
{
    violations = reg.GetViolations(ViolationFilter());
    std::wstring text = GetText(search);
    int state = ComboGetId(filter);

    ClearRows(list);
    for (const Violation& v : violations) {
        if (state == 3 && !(v.status == STATUS_UNPAID && v.overdue))
            continue;
        if (state >= 0 && state <= 2 && v.status != state)
            continue;
        std::wstring doc = ToWide(v.docNo), name = ToWide(v.driverName), plate = ToWide(v.plate);
        if (!TextMatches(text, { doc, name, plate }))
            continue;
        AddRow(list, { doc, ShowDate(v.date), name, plate, ToWide(v.article), std::to_wstring(v.fine),
                       std::to_wstring(v.AmountDue()), ToWide(v.StatusText()) }, v.id);
    }
    if (currentId != 0)
        SelectRowById(list, currentId);
    for (HWND card : cards)
        InvalidateRect(card, nullptr, FALSE);
}

void ViolationsPage::OnDrawItem(DRAWITEMSTRUCT* item)
{
    // підсумки рахуються за всіма постановами, незалежно від пошуку
    int total = 0, totalSum = 0, unpaid = 0, unpaidSum = 0, overdue = 0, overdueSum = 0, paid = 0, paidSum = 0;
    for (const Violation& v : violations) {
        ++total;
        totalSum += v.fine;
        if (v.status == STATUS_PAID) {
            ++paid;
            paidSum += v.fine;
        } else if (v.status == STATUS_UNPAID && v.overdue) {
            ++overdue;
            overdueSum += v.AmountDue();
        } else if (v.status == STATUS_UNPAID) {
            ++unpaid;
            unpaidSum += v.AmountDue();
        }
    }
    const Palette& p = Theme::Colors();
    if (item->hwndItem == cards[0])
        Theme::DrawCard(item->hDC, item->rcItem, L"Усього постанов", std::to_wstring(total),
                        std::to_wstring(totalSum) + L" грн", p.accent);
    else if (item->hwndItem == cards[1])
        Theme::DrawCard(item->hDC, item->rcItem, L"Очікують оплати", std::to_wstring(unpaid),
                        std::to_wstring(unpaidSum) + L" грн", p.textDim);
    else if (item->hwndItem == cards[2])
        Theme::DrawCard(item->hDC, item->rcItem, L"Прострочено", std::to_wstring(overdue),
                        std::to_wstring(overdueSum) + L" грн", p.bad);
    else if (item->hwndItem == cards[3])
        Theme::DrawCard(item->hDC, item->rcItem, L"Сплачено", std::to_wstring(paid),
                        std::to_wstring(paidSum) + L" грн", p.good);
}

const Violation* ViolationsPage::Find(int id) const
{
    for (const Violation& v : violations)
        if (v.id == id)
            return &v;
    return nullptr;
}

void ViolationsPage::FillForm(const Violation& v)
{
    currentId = v.id;
    SetText(docNo, ToWide(v.docNo));
    SetDate(date, v.date);
    SetTime(time, v.time);
    SetText(place, ToWide(v.place));
    ComboSelectId(driver, v.driverId);
    ComboSelectId(vehicle, v.vehicleId);
    ComboSelectId(type, v.typeId);
    ComboSelectId(inspector, v.inspectorId);
    SetText(fine, std::to_wstring(v.fine));
    ComboSelectId(status, v.status);
    SetText(note, ToWide(v.note));
    UpdateInfo(&v);
}

void ViolationsPage::ClearForm()
{
    currentId = 0;
    SetText(docNo, ToWide(reg.NextDocNumber()));
    SetDate(date, reg.Today());
    SetTime(time, "");
    SetText(place, L"");
    ComboSelectId(driver, 0);
    ComboSelectId(vehicle, 0);
    ComboSelectId(type, 0);
    ComboSelectId(inspector, 0);
    SetText(fine, L"");
    ComboSelectId(status, STATUS_UNPAID);
    SetText(note, L"");
    ClearSelection(list);
    UpdateInfo(nullptr);
}

void ViolationsPage::UpdateInfo(const Violation* v)
{
    std::wstring text;
    if (!v) {
        text = L"Нова постанова. Заповніть поля та натисніть «Додати».";
    } else if (v->status == STATUS_PAID) {
        text = L"Штраф сплачено " + ShowDate(v->payDate) + L".";
    } else if (v->status == STATUS_APPEALED) {
        text = L"Постанову оскаржено. Штраф не стягується до розгляду скарги.";
    } else if (v->overdue) {
        text = L"Штраф не сплачено понад 15 днів. До сплати в подвійному розмірі: " +
               std::to_wstring(v->AmountDue()) + L" грн (ст. 308 КУпАП).";
    } else {
        int left = 15 - Validator::DaysBetween(v->date, reg.Today());
        text = L"До сплати: " + std::to_wstring(v->AmountDue()) + L" грн. Днів для сплати без подвоєння: " +
               std::to_wstring(left < 0 ? 0 : left) + L".";
    }
    SetText(info, text);
}

bool ViolationsPage::ReadForm(Violation& v)
{
    std::wstring doc = Trim(GetText(docNo));
    std::wstring placeText = Trim(GetText(place));
    int fineValue = 0;

    if (doc.empty()) {
        ShowError(parent, L"Вкажіть номер постанови.");
        return false;
    }
    std::string day, hour;
    if (!ReadDate(date, day)) {
        ShowError(parent, L"Дата порушення вводиться у форматі ДД.ММ.РРРР.");
        return false;
    }
    if (day > reg.Today()) {
        ShowError(parent, L"Дата порушення не може бути пізнішою за сьогоднішню.");
        return false;
    }
    if (!ReadTime(time, hour)) {
        ShowError(parent, L"Час порушення вводиться у форматі ГГ:ХХ, наприклад 08:35.");
        return false;
    }
    if (placeText.size() < 3) {
        ShowError(parent, L"Вкажіть місце порушення (адресу або ділянку дороги).");
        return false;
    }
    if (ComboGetId(driver) == 0 || ComboGetId(vehicle) == 0) {
        ShowError(parent, L"Оберіть водія і транспортний засіб.");
        return false;
    }
    if (ComboGetId(type) == 0) {
        ShowError(parent, L"Оберіть вид порушення.");
        return false;
    }
    if (ComboGetId(inspector) == 0) {
        ShowError(parent, L"Оберіть інспектора, який зафіксував порушення.");
        return false;
    }
    if (!Validator::ToNumber(Trim(GetText(fine)), 1, 1000000, fineValue)) {
        ShowError(parent, L"Штраф має бути цілим числом від 1 до 1 000 000 грн.");
        return false;
    }

    v.id = currentId;
    v.docNo = ToUtf8(doc);
    v.date = day;
    v.time = hour;
    v.place = ToUtf8(placeText);
    v.driverId = ComboGetId(driver);
    v.vehicleId = ComboGetId(vehicle);
    v.typeId = ComboGetId(type);
    v.inspectorId = ComboGetId(inspector);
    v.fine = fineValue;
    v.status = ComboGetId(status);
    v.note = ToUtf8(Trim(GetText(note)));
    if (const Violation* old = Find(currentId))
        v.payDate = old->payDate;
    return true;
}

void ViolationsPage::OnCommand(int id, int code)
{
    if (id == ID_VIO_SEARCH && code == EN_CHANGE) {
        Refresh();
        return;
    }
    if (id == ID_VIO_FILTER && code == CBN_SELCHANGE) {
        Refresh();
        return;
    }
    if (id == ID_VIO_TYPE && code == CBN_SELCHANGE) {
        // штраф підставляється з довідника, але його можна змінити
        for (const ViolationType& t : types)
            if (t.id == ComboGetId(type))
                SetText(fine, std::to_wstring(t.fine));
        return;
    }
    if (id == ID_VIO_DRIVER && code == CBN_SELCHANGE) {
        // якщо в обраного водія є власний автомобіль, підставити його
        int driverId = ComboGetId(driver);
        int vehicleId = ComboGetId(vehicle);
        for (const Vehicle& v : vehicles)
            if (v.id == vehicleId && v.ownerId == driverId)
                return;
        for (const Vehicle& v : vehicles) {
            if (v.ownerId == driverId) {
                ComboSelectId(vehicle, v.id);
                break;
            }
        }
        return;
    }
    if (code != BN_CLICKED)
        return;

    switch (id) {
    case ID_VIO_ADD: {
        Violation v;
        if (!ReadForm(v))
            return;
        v.id = 0;
        v.payDate.clear();
        StatRow unpaid = reg.UnpaidOfDriver(v.driverId);
        if (!reg.AddViolation(v)) {
            ShowError(parent, ToWide(reg.Error()));
            return;
        }
        currentId = v.id;
        Refresh();
        if (const Violation* added = Find(currentId))
            UpdateInfo(added);
        std::wstring text = L"Порушення зареєстровано, постанова " + ToWide(v.docNo) + L".";
        if (unpaid.count > 0)
            text += L"\n\nУвага: у водія вже є несплачені штрафи – " + std::to_wstring(unpaid.count) +
                    L" на суму " + std::to_wstring(unpaid.sum) + L" грн.";
        ShowInfo(parent, text);
        break;
    }
    case ID_VIO_SAVE: {
        if (currentId == 0) {
            ShowError(parent, L"Спочатку оберіть постанову в таблиці.");
            return;
        }
        Violation v;
        if (!ReadForm(v))
            return;
        if (!reg.UpdateViolation(v)) {
            ShowError(parent, ToWide(reg.Error()));
            return;
        }
        Refresh();
        if (const Violation* saved = Find(currentId))
            UpdateInfo(saved);
        ShowInfo(parent, L"Зміни збережено.");
        break;
    }
    case ID_VIO_DELETE: {
        const Violation* v = Find(currentId);
        if (!v) {
            ShowError(parent, L"Спочатку оберіть постанову в таблиці.");
            return;
        }
        if (!AskYesNo(parent, L"Видалити постанову " + ToWide(v->docNo) + L"?"))
            return;
        if (!reg.DeleteViolation(currentId)) {
            ShowError(parent, ToWide(reg.Error()));
            return;
        }
        ClearForm();
        Refresh();
        break;
    }
    case ID_VIO_CLEAR:
        ClearForm();
        break;
    case ID_VIO_PAID: {
        const Violation* v = Find(currentId);
        if (!v) {
            ShowError(parent, L"Спочатку оберіть постанову в таблиці.");
            return;
        }
        if (v->status == STATUS_PAID) {
            ShowInfo(parent, L"Цей штраф уже сплачено.");
            return;
        }
        int due = v->status == STATUS_APPEALED ? v->fine : v->AmountDue();
        if (!AskYesNo(parent, L"Позначити штраф за постановою " + ToWide(v->docNo) + L" сплаченим?\nСума: " +
                              std::to_wstring(due) + L" грн."))
            return;
        if (!reg.MarkPaid(currentId)) {
            ShowError(parent, ToWide(reg.Error()));
            return;
        }
        Refresh();
        if (const Violation* paid = Find(currentId))
            FillForm(*paid);
        break;
    }
    }
}

LRESULT ViolationsPage::OnNotify(NMHDR* header)
{
    if (IsSelectionChanged(header, list)) {
        if (const Violation* v = Find(GetSelectedId(list)))
            FillForm(*v);
        return 0;
    }
    return 0;
}

COLORREF ViolationsPage::CellColor(HWND table, int id, int column) const
{
    // кольором виділяються лише стовпці «До сплати» і «Стан»
    if (table != list || (column != 6 && column != 7))
        return CLR_NONE;
    const Violation* v = Find(id);
    if (!v)
        return CLR_NONE;
    const Palette& p = Theme::Colors();
    if (v->status == STATUS_PAID)
        return p.good;
    if (v->status == STATUS_APPEALED)
        return p.warn;
    if (v->overdue)
        return p.bad;
    return column == 7 ? p.textDim : CLR_NONE;
}
