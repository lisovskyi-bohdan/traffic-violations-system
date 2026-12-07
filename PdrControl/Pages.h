#pragma once
// Pages.h — сторінки головного вікна (кожна працює зі своєю таблицею бази)
#include "Page.h"
#include "Models.h"

// ідентифікатори елементів керування
enum ControlId {
    ID_TAB_FIRST = 100,         // кнопки вкладок 100–105
    ID_THEME = 110,             // перемикач теми

    ID_VIO_LIST = 1100, ID_VIO_SEARCH, ID_VIO_FILTER, ID_VIO_DOC, ID_VIO_DATE, ID_VIO_TIME, ID_VIO_PLACE,
    ID_VIO_DRIVER, ID_VIO_VEHICLE, ID_VIO_TYPE, ID_VIO_INSPECTOR, ID_VIO_FINE, ID_VIO_STATUS, ID_VIO_NOTE,
    ID_VIO_ADD, ID_VIO_SAVE, ID_VIO_DELETE, ID_VIO_CLEAR, ID_VIO_PAID, ID_VIO_CARD1, ID_VIO_CARD2, ID_VIO_CARD3,
    ID_VIO_CARD4,

    ID_DRV_LIST = 1200, ID_DRV_SEARCH, ID_DRV_LAST, ID_DRV_FIRST, ID_DRV_MIDDLE, ID_DRV_BIRTH, ID_DRV_LICENSE,
    ID_DRV_PHONE, ID_DRV_ADDRESS, ID_DRV_ADD, ID_DRV_SAVE, ID_DRV_DELETE, ID_DRV_CLEAR,

    ID_VEH_LIST = 1300, ID_VEH_SEARCH, ID_VEH_PLATE, ID_VEH_BRAND, ID_VEH_MODEL, ID_VEH_COLOR, ID_VEH_YEAR,
    ID_VEH_OWNER, ID_VEH_ADD, ID_VEH_SAVE, ID_VEH_DELETE, ID_VEH_CLEAR,

    ID_TYPE_LIST = 1400, ID_TYPE_ARTICLE, ID_TYPE_TITLE, ID_TYPE_FINE, ID_TYPE_ADD, ID_TYPE_SAVE, ID_TYPE_DELETE,
    ID_TYPE_CLEAR,

    ID_INS_LIST = 1500, ID_INS_NAME, ID_INS_RANK, ID_INS_BADGE, ID_INS_UNIT, ID_INS_ADD, ID_INS_SAVE, ID_INS_DELETE,
    ID_INS_CLEAR, ID_INS_DETAIL,

    ID_STAT_FROM = 1600, ID_STAT_TO, ID_STAT_SHOW, ID_STAT_REPORT, ID_STAT_EXCEL, ID_STAT_SUMMARY, ID_STAT_TYPES,
    ID_STAT_DRIVERS, ID_STAT_CHART
};

// Порушення — основна сторінка: фіксація, оплата, пошук
class ViolationsPage : public Page {
public:
    using Page::Page;
    std::wstring Title() const override { return L"Порушення"; }
    void Create() override;
    void Refresh() override;
    void OnShow() override;
    void OnCommand(int id, int code) override;
    LRESULT OnNotify(NMHDR* header) override;
    void OnDrawItem(DRAWITEMSTRUCT* item) override;
    COLORREF CellColor(HWND table, int id, int column) const override;
    int BadgeColumn(HWND table) const override { return table == list ? 7 : -1; }

private:
    void FillCombos();
    void FillForm(const Violation& v);
    void ClearForm();
    bool ReadForm(Violation& v);
    void UpdateInfo(const Violation* v);
    const Violation* Find(int id) const;

    HWND list = nullptr, search = nullptr, filter = nullptr, info = nullptr;
    HWND cards[4] = {};             // картки з підсумками над таблицею
    HWND docNo = nullptr, date = nullptr, time = nullptr, place = nullptr;
    HWND driver = nullptr, vehicle = nullptr, type = nullptr, inspector = nullptr;
    HWND fine = nullptr, status = nullptr, note = nullptr;
    std::vector<Violation> violations;
    std::vector<Vehicle> vehicles;
    std::vector<ViolationType> types;
};

// Водії
class DriversPage : public Page {
public:
    using Page::Page;
    std::wstring Title() const override { return L"Водії"; }
    void Create() override;
    void Refresh() override;
    void OnCommand(int id, int code) override;
    LRESULT OnNotify(NMHDR* header) override;

private:
    void FillForm(const Driver& d);
    void ClearForm();
    bool ReadForm(Driver& d);

    HWND list = nullptr, search = nullptr;
    HWND lastName = nullptr, firstName = nullptr, middleName = nullptr, birth = nullptr;
    HWND license = nullptr, phone = nullptr, address = nullptr;
    std::vector<Driver> drivers;
};

// Транспортні засоби
class VehiclesPage : public Page {
public:
    using Page::Page;
    std::wstring Title() const override { return L"Транспорт"; }
    void Create() override;
    void Refresh() override;
    void OnShow() override;
    void OnCommand(int id, int code) override;
    LRESULT OnNotify(NMHDR* header) override;

private:
    void FillForm(const Vehicle& v);
    void ClearForm();
    bool ReadForm(Vehicle& v);

    HWND list = nullptr, search = nullptr;
    HWND plate = nullptr, brand = nullptr, model = nullptr, color = nullptr, year = nullptr, owner = nullptr;
    std::vector<Vehicle> vehicles;
};

// Довідник видів порушень
class TypesPage : public Page {
public:
    using Page::Page;
    std::wstring Title() const override { return L"Види порушень"; }
    void Create() override;
    void Refresh() override;
    void OnCommand(int id, int code) override;
    LRESULT OnNotify(NMHDR* header) override;

private:
    void FillForm(const ViolationType& t);
    void ClearForm();
    bool ReadForm(ViolationType& t);

    HWND list = nullptr, article = nullptr, title = nullptr, fine = nullptr;
    std::vector<ViolationType> types;
};

// Інспектори
class InspectorsPage : public Page {
public:
    using Page::Page;
    std::wstring Title() const override { return L"Інспектори"; }
    void Create() override;
    void Refresh() override;
    void OnCommand(int id, int code) override;
    LRESULT OnNotify(NMHDR* header) override;
    COLORREF CellColor(HWND table, int id, int column) const override;
    int BadgeColumn(HWND table) const override { return table == detail ? 6 : -1; }

private:
    void FillForm(const Inspector& i);
    void ClearForm();
    bool ReadForm(Inspector& i);
    void ShowDetail(int inspectorId);   // постанови обраного інспектора

    HWND list = nullptr, detail = nullptr, detailTitle = nullptr, summary = nullptr;
    HWND name = nullptr, rank = nullptr, badge = nullptr, unit = nullptr;
    std::vector<Inspector> inspectors;
    std::vector<Violation> detailRows;
};

// Статистика і звіти
class StatsPage : public Page {
public:
    using Page::Page;
    std::wstring Title() const override { return L"Статистика"; }
    void Create() override;
    void Refresh() override;
    void OnCommand(int id, int code) override;
    void OnDrawItem(DRAWITEMSTRUCT* item) override;
    bool HasForm() const override { return false; }

private:
    bool ReadPeriod(std::string& dateFrom, std::string& dateTo);
    void SaveReport();
    void SaveExcel();

    HWND from = nullptr, to = nullptr, summary = nullptr, byType = nullptr, byDriver = nullptr, chart = nullptr;
    Statistics stats;
    bool firstShow = true;
};
