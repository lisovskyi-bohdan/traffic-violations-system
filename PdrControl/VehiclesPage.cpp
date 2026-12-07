// VehiclesPage.cpp — облік транспортних засобів
#include "Pages.h"
#include "Validator.h"

void VehiclesPage::Create()
{
    Keep(CreateLabel(parent, L"Пошук (номер, марка або власник):", LIST_X, TOP_Y + 3, 240));
    search = Keep(CreateEditBox(parent, ID_VEH_SEARCH, LIST_X + 243, TOP_Y, 260));
    SetCue(search, L"Наприклад, АА1234ВК або Toyota");

    list = Keep(CreateListView(parent, ID_VEH_LIST, LIST_X, LIST_Y, LIST_W, LIST_H), ANCHOR_STRETCH);
    AddColumn(list, 0, L"№", 40);
    AddColumn(list, 1, L"Номерний знак", 115);
    AddColumn(list, 2, L"Марка", 110);
    AddColumn(list, 3, L"Модель", 105);
    AddColumn(list, 4, L"Колір", 90);
    AddColumn(list, 5, L"Рік", 55, true);
    AddColumn(list, 6, L"Власник", 220);

    FormTitle(L"Транспортний засіб");
    plate = FormEdit(L"Номерний знак:", ID_VEH_PLATE, 0);
    brand = FormEdit(L"Марка:", ID_VEH_BRAND, 1);
    model = FormEdit(L"Модель:", ID_VEH_MODEL, 2);
    color = FormEdit(L"Колір:", ID_VEH_COLOR, 3);
    year = FormEdit(L"Рік випуску:", ID_VEH_YEAR, 4, ES_NUMBER);
    owner = FormCombo(L"Власник:", ID_VEH_OWNER, 5);
    FormButtons(ID_VEH_ADD, 6);
    Keep(CreateLabel(parent, L"Номерний знак: 2 літери, 4 цифри, 2 літери\n(АА1234ВК). Латинські A, B, C... замінюються\nкириличними автоматично.",
                     FORM_X, RowY(9), FIELD_X + FIELD_W - FORM_X, 64), ANCHOR_RIGHT);
}

void VehiclesPage::OnShow()
{
    int ownerId = ComboGetId(owner);
    ComboClear(owner);
    for (const Driver& d : reg.GetDrivers())
        ComboAdd(owner, ToWide(d.FullName()), d.id);
    ComboSelectId(owner, ownerId);
    Refresh();
}

void VehiclesPage::Refresh()
{
    vehicles = reg.GetVehicles();
    std::wstring text = GetText(search);
    ClearRows(list);
    for (const Vehicle& v : vehicles) {
        std::wstring number = ToWide(v.plate), mark = ToWide(v.brand + " " + v.model), name = ToWide(v.ownerName);
        if (!TextMatches(text, { number, mark, name }))
            continue;
        AddRow(list, { std::to_wstring(v.id), number, ToWide(v.brand), ToWide(v.model), ToWide(v.color),
                       std::to_wstring(v.year), name }, v.id);
    }
    if (currentId != 0)
        SelectRowById(list, currentId);
}

void VehiclesPage::FillForm(const Vehicle& v)
{
    currentId = v.id;
    SetText(plate, ToWide(v.plate));
    SetText(brand, ToWide(v.brand));
    SetText(model, ToWide(v.model));
    SetText(color, ToWide(v.color));
    SetText(year, std::to_wstring(v.year));
    ComboSelectId(owner, v.ownerId);
}

void VehiclesPage::ClearForm()
{
    currentId = 0;
    SetText(plate, L"");
    SetText(brand, L"");
    SetText(model, L"");
    SetText(color, L"");
    SetText(year, L"");
    ComboSelectId(owner, 0);
    ClearSelection(list);
}

bool VehiclesPage::ReadForm(Vehicle& v)
{
    std::wstring number = Validator::NormalizeCode(GetText(plate));
    std::wstring mark = Trim(GetText(brand));
    int yearValue = 0;
    int currentYear = std::stoi(reg.Today().substr(0, 4));

    if (!Validator::IsPlate(number)) {
        ShowError(parent, L"Номерний знак має формат АА1234ВК: 2 літери, 4 цифри, 2 літери.");
        return false;
    }
    if (mark.empty()) {
        ShowError(parent, L"Вкажіть марку транспортного засобу.");
        return false;
    }
    if (!Validator::ToNumber(Trim(GetText(year)), 1950, currentYear + 1, yearValue)) {
        ShowError(parent, L"Рік випуску має бути від 1950 до " + std::to_wstring(currentYear + 1) + L".");
        return false;
    }
    if (ComboGetId(owner) == 0) {
        ShowError(parent, L"Оберіть власника транспортного засобу.");
        return false;
    }

    v.id = currentId;
    v.plate = ToUtf8(number);
    v.brand = ToUtf8(mark);
    v.model = ToUtf8(Trim(GetText(model)));
    v.color = ToUtf8(Trim(GetText(color)));
    v.year = yearValue;
    v.ownerId = ComboGetId(owner);
    return true;
}

void VehiclesPage::OnCommand(int id, int code)
{
    if (id == ID_VEH_SEARCH && code == EN_CHANGE) {
        Refresh();
        return;
    }
    if (code != BN_CLICKED)
        return;

    switch (id) {
    case ID_VEH_ADD: {
        Vehicle v;
        if (!ReadForm(v))
            return;
        if (!reg.AddVehicle(v)) {
            ShowError(parent, ToWide(reg.Error()));
            return;
        }
        currentId = v.id;
        Refresh();
        ShowInfo(parent, L"Транспортний засіб додано до бази.");
        break;
    }
    case ID_VEH_SAVE: {
        if (currentId == 0) {
            ShowError(parent, L"Спочатку оберіть транспортний засіб у таблиці.");
            return;
        }
        Vehicle v;
        if (!ReadForm(v))
            return;
        if (!reg.UpdateVehicle(v)) {
            ShowError(parent, ToWide(reg.Error()));
            return;
        }
        Refresh();
        ShowInfo(parent, L"Зміни збережено.");
        break;
    }
    case ID_VEH_DELETE: {
        if (currentId == 0) {
            ShowError(parent, L"Спочатку оберіть транспортний засіб у таблиці.");
            return;
        }
        if (!AskYesNo(parent, L"Видалити обраний транспортний засіб?"))
            return;
        if (!reg.DeleteVehicle(currentId)) {
            ShowError(parent, ToWide(reg.Error()));
            return;
        }
        ClearForm();
        Refresh();
        break;
    }
    case ID_VEH_CLEAR:
        ClearForm();
        break;
    }
}

LRESULT VehiclesPage::OnNotify(NMHDR* header)
{
    if (IsSelectionChanged(header, list)) {
        int id = GetSelectedId(list);
        for (const Vehicle& v : vehicles)
            if (v.id == id)
                FillForm(v);
    }
    return 0;
}
