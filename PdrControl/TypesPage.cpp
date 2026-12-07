// TypesPage.cpp — довідник видів порушень (статті КУпАП і розміри штрафів)
#include "Pages.h"
#include "Validator.h"

void TypesPage::Create()
{
    Keep(CreateLabel(parent, L"Розміри штрафів відповідають Кодексу України про адміністративні правопорушення.",
                     LIST_X, TOP_Y + 3, LIST_W));

    list = Keep(CreateListView(parent, ID_TYPE_LIST, LIST_X, LIST_Y, LIST_W, LIST_H), ANCHOR_STRETCH);
    AddColumn(list, 0, L"№", 40);
    AddColumn(list, 1, L"Стаття КУпАП", 110);
    AddColumn(list, 2, L"Порушення", 470);
    AddColumn(list, 3, L"Штраф, грн", 115, true);

    FormTitle(L"Вид порушення");
    article = FormEdit(L"Стаття КУпАП:", ID_TYPE_ARTICLE, 0);
    title = FormEdit(L"Опис:", ID_TYPE_TITLE, 1);
    fine = FormEdit(L"Штраф, грн:", ID_TYPE_FINE, 2, ES_NUMBER);
    FormButtons(ID_TYPE_ADD, 3);
    Keep(CreateLabel(parent, L"Зміна штрафу в довіднику не впливає на вже\nзареєстровані постанови.",
                     FORM_X, RowY(6), FIELD_X + FIELD_W - FORM_X, 44), ANCHOR_RIGHT);
}

void TypesPage::Refresh()
{
    types = reg.GetTypes();
    ClearRows(list);
    for (const ViolationType& t : types)
        AddRow(list, { std::to_wstring(t.id), ToWide(t.article), ToWide(t.title), std::to_wstring(t.fine) }, t.id);
    if (currentId != 0)
        SelectRowById(list, currentId);
}

void TypesPage::FillForm(const ViolationType& t)
{
    currentId = t.id;
    SetText(article, ToWide(t.article));
    SetText(title, ToWide(t.title));
    SetText(fine, std::to_wstring(t.fine));
}

void TypesPage::ClearForm()
{
    currentId = 0;
    SetText(article, L"");
    SetText(title, L"");
    SetText(fine, L"");
    ClearSelection(list);
}

bool TypesPage::ReadForm(ViolationType& t)
{
    std::wstring articleText = Trim(GetText(article));
    std::wstring titleText = Trim(GetText(title));
    int fineValue = 0;
    if (articleText.empty() || titleText.size() < 5) {
        ShowError(parent, L"Вкажіть статтю КУпАП і опис порушення.");
        return false;
    }
    if (!Validator::ToNumber(Trim(GetText(fine)), 1, 1000000, fineValue)) {
        ShowError(parent, L"Штраф має бути цілим числом від 1 до 1 000 000 грн.");
        return false;
    }
    t.id = currentId;
    t.article = ToUtf8(articleText);
    t.title = ToUtf8(titleText);
    t.fine = fineValue;
    return true;
}

void TypesPage::OnCommand(int id, int code)
{
    if (code != BN_CLICKED)
        return;

    switch (id) {
    case ID_TYPE_ADD: {
        ViolationType t;
        if (!ReadForm(t))
            return;
        if (!reg.AddType(t)) {
            ShowError(parent, ToWide(reg.Error()));
            return;
        }
        currentId = t.id;
        Refresh();
        break;
    }
    case ID_TYPE_SAVE: {
        if (currentId == 0) {
            ShowError(parent, L"Спочатку оберіть вид порушення в таблиці.");
            return;
        }
        ViolationType t;
        if (!ReadForm(t))
            return;
        if (!reg.UpdateType(t)) {
            ShowError(parent, ToWide(reg.Error()));
            return;
        }
        Refresh();
        ShowInfo(parent, L"Зміни збережено.");
        break;
    }
    case ID_TYPE_DELETE: {
        if (currentId == 0) {
            ShowError(parent, L"Спочатку оберіть вид порушення в таблиці.");
            return;
        }
        if (!AskYesNo(parent, L"Видалити обраний вид порушення з довідника?"))
            return;
        if (!reg.DeleteType(currentId)) {
            ShowError(parent, ToWide(reg.Error()));
            return;
        }
        ClearForm();
        Refresh();
        break;
    }
    case ID_TYPE_CLEAR:
        ClearForm();
        break;
    }
}

LRESULT TypesPage::OnNotify(NMHDR* header)
{
    if (IsSelectionChanged(header, list)) {
        int id = GetSelectedId(list);
        for (const ViolationType& t : types)
            if (t.id == id)
                FillForm(t);
    }
    return 0;
}
