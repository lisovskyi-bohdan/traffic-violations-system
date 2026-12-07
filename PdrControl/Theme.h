#pragma once
// Theme.h — світла і темна теми оформлення, малювання кнопок, карток і позначок стану
#include "Ui.h"

// вид кнопки (зберігається в GWLP_USERDATA кнопки)
enum ButtonKind {
    BUTTON_NORMAL = 0,
    BUTTON_TAB = 1,             // вкладка
    BUTTON_TAB_SELECTED = 2,    // відкрита вкладка
    BUTTON_PRIMARY = 3,         // головна дія (заливка кольором виділення)
    BUTTON_DANGER = 4           // видалення
};

// кольори теми
struct Palette {
    COLORREF window;            // фон вікна
    COLORREF panel;             // фон панелі з формою і карток
    COLORREF text;
    COLORREF textDim;           // неактивні вкладки, підказки
    COLORREF editBg;            // фон полів введення і списків
    COLORREF button;
    COLORREF border;
    COLORREF accent;            // колір виділення
    COLORREF selection;         // фон позначеного рядка таблиці
    COLORREF listBg;            // фон таблиць
    COLORREF listAlt;           // фон парних рядків таблиць
    COLORREF listText;
    COLORREF good;              // «Сплачено»
    COLORREF warn;              // «Оскаржено»
    COLORREF bad;               // «Прострочено», видалення
};

class Theme {
public:
    static void Load();                         // прочитати вибір із файлу PdrControl.ini
    static void Save();
    static void Toggle();
    static bool IsDark() { return dark; }
    static const Palette& Colors();
    static HBRUSH WindowBrush();

    static void Apply(HWND mainWindow);         // застосувати тему до вікна і всіх елементів
    static void ApplyToControl(HWND control);
    static void SetPanel(const RECT& rect);     // область панелі з формою (порожня — панелі немає)
    static const RECT& Panel() { return panel; }
    static LRESULT CtlColor(UINT message, HDC dc, HWND control);
    static void SetButtonKind(HWND button, ButtonKind kind);

    static void DrawButton(const DRAWITEMSTRUCT* item);
    static void DrawComboItem(const DRAWITEMSTRUCT* item);
    static void DrawCard(HDC dc, RECT rc, const std::wstring& title, const std::wstring& value,
                         const std::wstring& note, COLORREF stripe);
    static void DrawBadge(HDC dc, RECT cell, const std::wstring& text, COLORREF color, COLORREF back);
    static void RoundBox(HDC dc, const RECT& rc, COLORREF fill, COLORREF frame, int radius);
    static COLORREF Blend(COLORREF from, COLORREF to, double part);

private:
    static void CreateBrushes();
    static std::wstring IniPath();
    static bool InPanel(HWND control);

    static bool dark;
    static HBRUSH windowBrush;
    static HBRUSH panelBrush;
    static HBRUSH editBrush;
    static RECT panel;
};
