#pragma once
// XlsxWriter.h — створення книги Excel (XLSX) без сторонніх бібліотек.
// Файл XLSX за стандартом Office Open XML — це ZIP-архів з кількох XML-файлів:
// опису вмісту, книги, стилів і аркуша з даними.
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

// одна клітинка аркуша
struct XlsxCell {
    enum Kind { EMPTY, TEXT, NUMBER, FORMULA };
    Kind kind = EMPTY;
    std::string text;       // текст клітинки або формула
    long long number = 0;   // число, дата (номер дня) або обчислене значення формули
    int style = 0;          // номер стилю з переліку XlsxWriter::Style
};

class XlsxWriter {
public:
    // стилі клітинок; номери збігаються з порядком записів у файлі styles.xml
    enum Style { STYLE_DEFAULT, STYLE_HEADER, STYLE_TEXT, STYLE_NUMBER, STYLE_DATE,
                 STYLE_BAD, STYLE_GOOD, STYLE_WARN, STYLE_TOTAL, STYLE_TOTAL_NUMBER };

    explicit XlsxWriter(const std::string& sheetName);

    // заголовки стовпців і їхня ширина в символах
    void SetColumns(const std::vector<std::pair<std::string, double>>& columns);
    void AddRow(const std::vector<XlsxCell>& cells);
    void SetFooter(const std::vector<XlsxCell>& cells);   // підсумковий рядок під таблицею
    int RowCount() const { return (int)rows.size(); }
    std::string Build() const;                            // вміст файлу .xlsx

    static XlsxCell Text(const std::string& value, int style = STYLE_TEXT);
    static XlsxCell Number(long long value, int style = STYLE_NUMBER);
    static XlsxCell Date(const std::string& iso);          // РРРР-ММ-ДД
    static XlsxCell Formula(const std::string& formula, long long value, int style);
    static std::string ColumnName(int index);              // 0 -> A, 1 -> B, ...

private:
    std::string sheet;
    std::vector<std::pair<std::string, double>> columns;
    std::vector<std::vector<XlsxCell>> rows;
    std::vector<XlsxCell> footer;

    std::string WorkbookXml() const;
    std::string SheetXml() const;
    static std::string StylesXml();
    static std::string RowXml(const std::vector<XlsxCell>& cells, int row);
    static std::string Escape(const std::string& value);
    static std::string Zip(const std::vector<std::pair<std::string, std::string>>& files);
    static uint32_t Crc32(const std::string& data);
};
