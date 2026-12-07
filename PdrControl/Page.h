#pragma once
// Page.h — базовий клас сторінки (вкладки) головного вікна
#include <string>
#include <vector>
#include "Ui.h"
#include "Registry.h"

// розміри вікна і розташування елементів
const int WINDOW_W = 1200;
const int WINDOW_H = 670;
const int BAR_H = 50;           // верхня смуга з назвою програми і вкладками
const int TOP_Y = 62;           // рядок пошуку / фільтрів
const int LIST_X = 12;
const int LIST_Y = 100;         // таблиця
const int LIST_W = 763;
const int LIST_H = 558;
const int FORM_X = 798;         // форма праворуч (на панелі)
const int FORM_LABEL_W = 125;
const int FIELD_X = 925;
const int FIELD_W = 260;
const int ROW_H = 34;

// як елемент поводиться при зміні розміру вікна: частка зсуву і розтягування по X та Y
struct Anchor {
    float moveX, growX, moveY, growY;
};
const Anchor ANCHOR_FIXED = { 0, 0, 0, 0 };        // залишається на місці
const Anchor ANCHOR_RIGHT = { 1, 0, 0, 0 };        // зсувається разом із правим краєм (форма)
const Anchor ANCHOR_STRETCH = { 0, 1, 0, 1 };      // розтягується (таблиця)

class Page {
public:
    Page(HWND parentWindow, Registry& registry) : parent(parentWindow), reg(registry) {}
    virtual ~Page() = default;

    virtual std::wstring Title() const = 0;          // назва вкладки
    virtual void Create() = 0;                        // створити елементи керування
    virtual void Refresh() = 0;                       // перечитати дані з бази в таблицю
    virtual void OnShow() { Refresh(); }              // сторінку відкрито
    virtual void OnCommand(int id, int code) {}       // кнопки, поля, списки
    virtual LRESULT OnNotify(NMHDR* header) { return 0; }   // події таблиці
    virtual void OnDrawItem(DRAWITEMSTRUCT* item) {}  // малювання (діаграма статистики)
    virtual COLORREF CellColor(HWND list, int id, int column) const { return CLR_NONE; }   // колір тексту клітинки
    virtual int BadgeColumn(HWND list) const { return -1; }     // стовпець, показаний позначками стану
    virtual bool HasForm() const { return true; }               // чи є праворуч панель з формою

    void Show(bool visible);
    void Layout(int dx, int dy);    // розмістити елементи, якщо вікно більше за початковий розмір

protected:
    HWND Keep(HWND control, Anchor anchor = ANCHOR_FIXED);     // елемент належить сторінці
    int RowY(int row) const { return LIST_Y + row * ROW_H; }

    // поле форми: підпис зліва, елемент справа
    HWND FormTitle(const std::wstring& text);
    HWND FormEdit(const std::wstring& caption, int id, int row, DWORD style = 0);
    HWND FormCombo(const std::wstring& caption, int id, int row);
    HWND FormDate(const std::wstring& caption, int id, int row, bool timeMode = false);
    // кнопки Додати, Зберегти зміни, Видалити, Очистити (id підряд)
    void FormButtons(int firstId, int row);
    // чи змінився вибір рядка таблиці
    bool IsSelectionChanged(NMHDR* header, HWND list) const;

    HWND parent;
    Registry& reg;
    std::vector<HWND> controls;
    int currentId = 0;

private:
    struct Placed {
        HWND control;
        RECT start;                 // початкове розташування
        Anchor anchor;
        std::vector<int> columns;   // початкова ширина стовпців таблиці
    };
    std::vector<Placed> placed;          // id запису, відкритого у формі (0 — новий)
};
