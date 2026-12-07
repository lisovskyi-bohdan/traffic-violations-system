// DriversPage.cpp — облік водіїв
#include "Pages.h"
#include "Validator.h"

void DriversPage::Create()
{
    Keep(CreateLabel(parent, L"Пошук:", LIST_X, TOP_Y + 3, 55));
    search = Keep(CreateEditBox(parent, ID_DRV_SEARCH, LIST_X + 58, TOP_Y, 300));
    SetCue(search, L"Прізвище, посвідчення, телефон або номер авто");

    list = Keep(CreateListView(parent, ID_DRV_LIST, LIST_X, LIST_Y, LIST_W, LIST_H), ANCHOR_STRETCH);
    AddColumn(list, 0, L"№", 40);
    AddColumn(list, 1, L"Прізвище, ім'я, по батькові", 200);
    AddColumn(list, 2, L"Дата народж.", 95);
    AddColumn(list, 3, L"Посвідчення", 100);
    AddColumn(list, 4, L"Телефон", 115);
    AddColumn(list, 5, L"Транспорт", 125);
    AddColumn(list, 6, L"Порушень", 70, true);

    FormTitle(L"Дані водія");
    lastName = FormEdit(L"Прізвище:", ID_DRV_LAST, 0);
    firstName = FormEdit(L"Ім'я:", ID_DRV_FIRST, 1);
    middleName = FormEdit(L"По батькові:", ID_DRV_MIDDLE, 2);
    birth = FormDate(L"Дата народж.:", ID_DRV_BIRTH, 3);
    license = FormEdit(L"№ посвідчення:", ID_DRV_LICENSE, 4);
    phone = FormEdit(L"Телефон:", ID_DRV_PHONE, 5);
    address = FormEdit(L"Адреса:", ID_DRV_ADDRESS, 6);
    FormButtons(ID_DRV_ADD, 7);
    Keep(CreateLabel(parent, L"Посвідчення: 3 літери і 6 цифр (АВС123456).\nТелефон: +380XXXXXXXXX або 0XXXXXXXXX.",
                     FORM_X, RowY(10), FIELD_X + FIELD_W - FORM_X, 44), ANCHOR_RIGHT);
    ClearForm();
}

void DriversPage::Refresh()
{
    drivers = reg.GetDrivers();
    std::vector<Vehicle> vehicles = reg.GetVehicles();
    std::wstring text = GetText(search);
    ClearRows(list);
    for (const Driver& d : drivers) {
        // номерні знаки всіх авто водія, щоб знаходити водія за номером машини
        std::wstring plates;
        for (const Vehicle& v : vehicles)
            if (v.ownerId == d.id)
                plates += (plates.empty() ? L"" : L", ") + ToWide(v.plate);
        std::wstring name = ToWide(d.FullName());
        std::wstring number = ToWide(d.licenseNo);
        if (!TextMatches(text, { name, number, ToWide(d.phone), plates }))
            continue;
        AddRow(list, { std::to_wstring(d.id), name, ShowDate(d.birthDate), number, ToWide(d.phone), plates,
                       std::to_wstring(d.violations) }, d.id);
    }
    if (currentId != 0)
        SelectRowById(list, currentId);
}

void DriversPage::FillForm(const Driver& d)
{
    currentId = d.id;
    SetText(lastName, ToWide(d.lastName));
    SetText(firstName, ToWide(d.firstName));
    SetText(middleName, ToWide(d.middleName));
    SetDate(birth, d.birthDate);
    SetText(license, ToWide(d.licenseNo));
    SetText(phone, ToWide(d.phone));
    SetText(address, ToWide(d.address));
}

void DriversPage::ClearForm()
{
    currentId = 0;
    SetText(lastName, L"");
    SetText(firstName, L"");
    SetText(middleName, L"");
    SetText(birth, L"");
    SetText(license, L"");
    SetText(phone, L"");
    SetText(address, L"");
    ClearSelection(list);
}

bool DriversPage::ReadForm(Driver& d)
{
    std::wstring last = Trim(GetText(lastName));
    std::wstring first = Trim(GetText(firstName));
    std::wstring middle = Trim(GetText(middleName));
    std::wstring number = Validator::NormalizeCode(GetText(license));
    std::wstring tel = Trim(GetText(phone));
    std::string birthDate;

    if (!Validator::IsPersonName(last) || !Validator::IsPersonName(first) ||
        (!middle.empty() && !Validator::IsPersonName(middle))) {
        ShowError(parent, L"Прізвище, ім'я та по батькові мають містити лише літери (від 2 символів).");
        return false;
    }
    if (!ReadDate(birth, birthDate)) {
        ShowError(parent, L"Дата народження вводиться у форматі ДД.ММ.РРРР, наприклад 05.03.1990.");
        return false;
    }
    int age = Validator::Age(birthDate, reg.Today());
    if (age < 16 || age > 100) {
        ShowError(parent, L"Вік водія має бути від 16 до 100 років.");
        return false;
    }
    if (!Validator::IsLicense(number)) {
        ShowError(parent, L"Номер посвідчення має складатися з 3 літер і 6 цифр, наприклад АВС123456.");
        return false;
    }
    if (!tel.empty() && !Validator::IsPhone(tel)) {
        ShowError(parent, L"Телефон вводиться у форматі +380XXXXXXXXX або 0XXXXXXXXX.");
        return false;
    }

    d.id = currentId;
    d.lastName = ToUtf8(last);
    d.firstName = ToUtf8(first);
    d.middleName = ToUtf8(middle);
    d.birthDate = birthDate;
    d.licenseNo = ToUtf8(number);
    d.phone = ToUtf8(tel);
    d.address = ToUtf8(Trim(GetText(address)));
    return true;
}

void DriversPage::OnCommand(int id, int code)
{
    if (id == ID_DRV_SEARCH && code == EN_CHANGE) {
        Refresh();
        return;
    }
    if (code != BN_CLICKED)
        return;

    switch (id) {
    case ID_DRV_ADD: {
        Driver d;
        if (!ReadForm(d))
            return;
        if (!reg.AddDriver(d)) {
            ShowError(parent, ToWide(reg.Error()));
            return;
        }
        currentId = d.id;
        Refresh();
        ShowInfo(parent, L"Водія додано до бази.");
        break;
    }
    case ID_DRV_SAVE: {
        if (currentId == 0) {
            ShowError(parent, L"Спочатку оберіть водія в таблиці.");
            return;
        }
        Driver d;
        if (!ReadForm(d))
            return;
        if (!reg.UpdateDriver(d)) {
            ShowError(parent, ToWide(reg.Error()));
            return;
        }
        Refresh();
        ShowInfo(parent, L"Зміни збережено.");
        break;
    }
    case ID_DRV_DELETE: {
        if (currentId == 0) {
            ShowError(parent, L"Спочатку оберіть водія в таблиці.");
            return;
        }
        if (!AskYesNo(parent, L"Видалити обраного водія з бази?"))
            return;
        if (!reg.DeleteDriver(currentId)) {
            ShowError(parent, ToWide(reg.Error()));
            return;
        }
        ClearForm();
        Refresh();
        break;
    }
    case ID_DRV_CLEAR:
        ClearForm();
        break;
    }
}

LRESULT DriversPage::OnNotify(NMHDR* header)
{
    if (IsSelectionChanged(header, list)) {
        int id = GetSelectedId(list);
        for (const Driver& d : drivers)
            if (d.id == id)
                FillForm(d);
    }
    return 0;
}
