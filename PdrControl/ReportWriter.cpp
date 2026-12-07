// ReportWriter.cpp — текст звіту і файл CSV
#include "ReportWriter.h"
#include <fstream>
#include "XlsxWriter.h"

std::string ReportWriter::DateView(const std::string& iso)
{
    if (iso.size() != 10)
        return iso;
    return iso.substr(8, 2) + "." + iso.substr(5, 2) + "." + iso.substr(0, 4);
}

std::string ReportWriter::BuildText(const Statistics& s, const std::string& dateFrom,
                                    const std::string& dateTo, const std::string& today)
{
    const std::string nl = "\r\n";
    std::string text;
    text += "ЗВІТ ПРО ЗАФІКСОВАНІ ПОРУШЕННЯ ПРАВИЛ ДОРОЖНЬОГО РУХУ" + nl;
    text += "Період: з " + DateView(dateFrom) + " по " + DateView(dateTo) + nl;
    text += "Дата формування: " + DateView(today) + nl + nl;

    text += "1. Загальні показники" + nl;
    text += "Усього зафіксовано порушень: " + std::to_string(s.total) +
            ", нараховано штрафів: " + std::to_string(s.totalSum) + " грн" + nl;
    text += "Сплачено: " + std::to_string(s.paid) + " на суму " + std::to_string(s.paidSum) + " грн" + nl;
    text += "Не сплачено: " + std::to_string(s.unpaid) + " на суму " + std::to_string(s.unpaidSum) + " грн" + nl;
    text += "  з них прострочено: " + std::to_string(s.overdue) + ", до стягнення в подвійному розмірі " +
            std::to_string(s.overdueSum) + " грн" + nl;
    text += "Оскаржено: " + std::to_string(s.appealed) + " на суму " + std::to_string(s.appealedSum) + " грн" + nl + nl;

    text += "2. Порушення за статтями КУпАП" + nl;
    int n = 1;
    for (const StatRow& row : s.byType) {
        text += std::to_string(n++) + ") ст. " + row.name + " – " + row.details + ": " +
                std::to_string(row.count) + " поруш., " + std::to_string(row.sum) + " грн" + nl;
    }
    if (s.byType.empty())
        text += "За період порушень не зафіксовано." + nl;
    text += nl;

    text += "3. Водії з найбільшою кількістю порушень" + nl;
    n = 1;
    for (const StatRow& row : s.byDriver) {
        text += std::to_string(n++) + ") " + row.name + " (посв. " + row.details + "): " +
                std::to_string(row.count) + " поруш., " + std::to_string(row.sum) + " грн" + nl;
    }
    return text;
}

std::string ReportWriter::BuildXlsx(const std::vector<Violation>& list)
{
    XlsxWriter book("Порушення");
    book.SetColumns({ { "№ постанови", 16.5 }, { "Дата", 11.5 }, { "Час", 8.5 }, { "Місце", 37 }, { "Водій", 35 },
                      { "Номерний знак", 12 }, { "Стаття", 10.5 }, { "Порушення", 66 }, { "Інспектор", 30 },
                      { "Штраф, грн", 10 }, { "До сплати, грн", 10 }, { "Стан", 13 }, { "Дата оплати", 11.5 },
                      { "Примітка", 30 } });
    long long fines = 0, due = 0;
    for (const Violation& v : list) {
        // стан штрафу виділяється кольором шрифту, як у програмі
        int state = XlsxWriter::STYLE_TEXT;
        if (v.status == STATUS_PAID)
            state = XlsxWriter::STYLE_GOOD;
        else if (v.status == STATUS_APPEALED)
            state = XlsxWriter::STYLE_WARN;
        else if (v.overdue)
            state = XlsxWriter::STYLE_BAD;
        book.AddRow({ XlsxWriter::Text(v.docNo), XlsxWriter::Date(v.date), XlsxWriter::Text(v.time),
                      XlsxWriter::Text(v.place), XlsxWriter::Text(v.driverName), XlsxWriter::Text(v.plate),
                      XlsxWriter::Text(v.article), XlsxWriter::Text(v.typeTitle), XlsxWriter::Text(v.inspectorName),
                      XlsxWriter::Number(v.fine), XlsxWriter::Number(v.AmountDue()), XlsxWriter::Text(v.StatusText(), state),
                      XlsxWriter::Date(v.payDate), XlsxWriter::Text(v.note) });
        fines += v.fine;
        due += v.AmountDue();
    }
    if (!list.empty()) {
        // функція SUBTOTAL рахує лише рядки, які залишилися після фільтра Excel
        std::string last = std::to_string(book.RowCount() + 1);
        std::vector<XlsxCell> total(14, XlsxWriter::Text("", XlsxWriter::STYLE_TOTAL));
        total[0] = XlsxWriter::Text("Разом", XlsxWriter::STYLE_TOTAL);
        total[9] = XlsxWriter::Formula("SUBTOTAL(9,J2:J" + last + ")", fines, XlsxWriter::STYLE_TOTAL_NUMBER);
        total[10] = XlsxWriter::Formula("SUBTOTAL(9,K2:K" + last + ")", due, XlsxWriter::STYLE_TOTAL_NUMBER);
        book.SetFooter(total);
    }
    return book.Build();
}

bool ReportWriter::SaveToFile(const std::filesystem::path& path, const std::string& content, bool addBom)
{
    std::ofstream file(path, std::ios::binary);
    if (!file)
        return false;
    // BOM потрібен, щоб Блокнот правильно показав кирилицю; у файл XLSX його не додають
    if (addBom)
        file << "\xEF\xBB\xBF";
    file << content;
    return file.good();
}
