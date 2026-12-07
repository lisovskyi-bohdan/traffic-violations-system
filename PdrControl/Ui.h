#pragma once
// Ui.h — допоміжні функції для елементів керування WinAPI
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <commctrl.h>
#include <string>
#include <vector>

// перетворення рядків: UTF-8 (база даних) <-> UTF-16 (WinAPI)
std::wstring ToWide(const std::string& text);
std::string ToUtf8(const std::wstring& text);
std::wstring ShowDate(const std::string& iso);      // РРРР-ММ-ДД -> ДД.ММ.РРРР
std::wstring Trim(const std::wstring& text);
std::wstring Lower(std::wstring text);

// шрифт інтерфейсу
void InitUiFont();
HFONT GetUiFont();
HFONT GetBoldFont();
HFONT GetBigFont();         // великі числа на картках
HFONT GetTitleFont();       // назва програми

// створення елементів (усі створюються прихованими, показує їх сторінка)
HWND CreateLabel(HWND parent, const std::wstring& text, int x, int y, int w, int h = 22);
HWND CreateEditBox(HWND parent, int id, int x, int y, int w, int h = 25, DWORD style = 0);
HWND CreateButtonCtl(HWND parent, int id, const std::wstring& text, int x, int y, int w, int h = 30);
HWND CreateComboBox(HWND parent, int id, int x, int y, int w);
HWND CreateDateEdit(HWND parent, int id, int x, int y, int w);   // поле дати або часу
HWND CreateListView(HWND parent, int id, int x, int y, int w, int h);

// таблиця (ListView)
void AddColumn(HWND list, int index, const std::wstring& title, int width, bool right = false);
void AddRow(HWND list, const std::vector<std::wstring>& cells, int id);
void ClearRows(HWND list);
int GetSelectedId(HWND list);       // id запису в позначеному рядку або 0
std::wstring GetCellText(HWND list, int row, int column);
void SelectRowById(HWND list, int id);
void ClearSelection(HWND list);

// поля введення
std::wstring GetText(HWND control);
void SetText(HWND control, const std::wstring& text);
void SetCue(HWND edit, const std::wstring& hint);   // сіра підказка в порожньому полі
// пошук: текст запиту є в одному з полів; номерні знаки порівнюються без пробілів і з урахуванням
// того, що їх можуть ввести латиницею
bool TextMatches(const std::wstring& query, const std::vector<std::wstring>& fields);

// випадаючі списки
void ComboClear(HWND combo);
void ComboAdd(HWND combo, const std::wstring& text, int id);
int ComboGetId(HWND combo);
std::wstring ComboGetText(HWND combo);
void ComboSelectText(HWND combo, const std::wstring& text);
void ComboSelectId(HWND combo, int id);

// дата і час (у полях ДД.ММ.РРРР і ГГ:ХХ, у базі РРРР-ММ-ДД і ГГ:ХХ)
bool ReadDate(HWND edit, std::string& iso);         // false, якщо дату введено неправильно
void SetDate(HWND edit, const std::string& iso);
bool ReadTime(HWND edit, std::string& hhmm);
void SetTime(HWND edit, const std::string& hhmm);   // порожній рядок — поточний час
std::string NowTime();

// повідомлення і діалоги
void ShowError(HWND owner, const std::wstring& text);
void ShowInfo(HWND owner, const std::wstring& text);
bool AskYesNo(HWND owner, const std::wstring& text);
bool AskSaveFile(HWND owner, const wchar_t* filter, const wchar_t* extension,
                 const std::wstring& defaultName, std::wstring& path);
