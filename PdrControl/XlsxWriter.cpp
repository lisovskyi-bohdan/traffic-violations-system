// XlsxWriter.cpp — формування XML-частин книги Excel і запис їх у ZIP-архів
#include "XlsxWriter.h"
#include "Validator.h"

static const char* XML_HEAD = "<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\r\n";
static const char* NS_MAIN = "http://schemas.openxmlformats.org/spreadsheetml/2006/main";
static const char* NS_REL = "http://schemas.openxmlformats.org/officeDocument/2006/relationships";

XlsxWriter::XlsxWriter(const std::string& sheetName) : sheet(sheetName)
{
}

void XlsxWriter::SetColumns(const std::vector<std::pair<std::string, double>>& list)
{
    columns = list;
}

void XlsxWriter::AddRow(const std::vector<XlsxCell>& cells)
{
    rows.push_back(cells);
}

void XlsxWriter::SetFooter(const std::vector<XlsxCell>& cells)
{
    footer = cells;
}

XlsxCell XlsxWriter::Text(const std::string& value, int style)
{
    XlsxCell cell;
    cell.kind = value.empty() ? XlsxCell::EMPTY : XlsxCell::TEXT;
    cell.text = value;
    cell.style = style;
    return cell;
}

XlsxCell XlsxWriter::Number(long long value, int style)
{
    XlsxCell cell;
    cell.kind = XlsxCell::NUMBER;
    cell.number = value;
    cell.style = style;
    return cell;
}

XlsxCell XlsxWriter::Date(const std::string& iso)
{
    // Excel зберігає дату як кількість днів від 30.12.1899
    if (iso.size() != 10)
        return Text("");
    return Number(Validator::DaysBetween("1899-12-30", iso), STYLE_DATE);
}

XlsxCell XlsxWriter::Formula(const std::string& formula, long long value, int style)
{
    XlsxCell cell;
    cell.kind = XlsxCell::FORMULA;
    cell.text = formula;
    cell.number = value;
    cell.style = style;
    return cell;
}

std::string XlsxWriter::ColumnName(int index)
{
    std::string name;
    for (++index; index > 0; index = (index - 1) / 26)
        name.insert(name.begin(), (char)('A' + (index - 1) % 26));
    return name;
}

std::string XlsxWriter::Escape(const std::string& value)
{
    std::string result;
    for (char c : value) {
        switch (c) {
        case '&': result += "&amp;"; break;
        case '<': result += "&lt;"; break;
        case '>': result += "&gt;"; break;
        case '"': result += "&quot;"; break;
        default:
            // керівні символи в XML заборонені
            if ((unsigned char)c >= 0x20 || c == '\t' || c == '\n' || c == '\r')
                result += c;
        }
    }
    return result;
}

std::string XlsxWriter::RowXml(const std::vector<XlsxCell>& cells, int row)
{
    std::string number = std::to_string(row);
    std::string xml = "<row r=\"" + number + "\">";
    for (size_t i = 0; i < cells.size(); ++i) {
        const XlsxCell& cell = cells[i];
        xml += "<c r=\"" + ColumnName((int)i) + number + "\" s=\"" + std::to_string(cell.style) + "\"";
        switch (cell.kind) {
        case XlsxCell::TEXT:
            xml += " t=\"inlineStr\"><is><t xml:space=\"preserve\">" + Escape(cell.text) + "</t></is></c>";
            break;
        case XlsxCell::NUMBER:
            xml += "><v>" + std::to_string(cell.number) + "</v></c>";
            break;
        case XlsxCell::FORMULA:
            xml += "><f>" + Escape(cell.text) + "</f><v>" + std::to_string(cell.number) + "</v></c>";
            break;
        default:
            xml += "/>";
        }
    }
    return xml + "</row>";
}

std::string XlsxWriter::SheetXml() const
{
    std::string last = ColumnName((int)columns.size() - 1);
    int dataEnd = 1 + (int)rows.size();
    int lastRow = dataEnd + (footer.empty() ? 0 : 1);

    std::string xml = XML_HEAD;
    xml += std::string("<worksheet xmlns=\"") + NS_MAIN + "\" xmlns:r=\"" + NS_REL + "\">";
    xml += "<sheetPr><pageSetUpPr fitToPage=\"1\"/></sheetPr>";
    xml += "<dimension ref=\"A1:" + last + std::to_string(lastRow) + "\"/>";
    // перший рядок закріплено, щоб заголовки було видно під час прокручування
    xml += "<sheetViews><sheetView tabSelected=\"1\" workbookViewId=\"0\">"
           "<pane ySplit=\"1\" topLeftCell=\"A2\" activePane=\"bottomLeft\" state=\"frozen\"/>"
           "<selection pane=\"bottomLeft\" activeCell=\"A2\" sqref=\"A2\"/></sheetView></sheetViews>";
    xml += "<sheetFormatPr defaultRowHeight=\"15\"/><cols>";
    for (size_t i = 0; i < columns.size(); ++i) {
        std::string n = std::to_string(i + 1);
        xml += "<col min=\"" + n + "\" max=\"" + n + "\" width=\"" + std::to_string(columns[i].second) +
               "\" customWidth=\"1\"/>";
    }
    xml += "</cols><sheetData>";

    xml += "<row r=\"1\" ht=\"32\" customHeight=\"1\">";
    for (size_t i = 0; i < columns.size(); ++i)
        xml += "<c r=\"" + ColumnName((int)i) + "1\" s=\"1\" t=\"inlineStr\"><is><t>" + Escape(columns[i].first) +
               "</t></is></c>";
    xml += "</row>";
    for (size_t i = 0; i < rows.size(); ++i)
        xml += RowXml(rows[i], (int)i + 2);
    if (!footer.empty())
        xml += RowXml(footer, lastRow);

    xml += "</sheetData>";
    // кнопки фільтра в заголовках стовпців
    xml += "<autoFilter ref=\"A1:" + last + std::to_string(dataEnd) + "\"/>";
    xml += "<pageMargins left=\"0.4\" right=\"0.4\" top=\"0.6\" bottom=\"0.6\" header=\"0.3\" footer=\"0.3\"/>";
    // під час друку всі стовпці вміщуються на альбомний аркуш A4
    xml += "<pageSetup paperSize=\"9\" orientation=\"landscape\" fitToWidth=\"1\" fitToHeight=\"0\"/>";
    // статті на кшталт «124» записані текстом навмисно, тому Excel не позначає їх як помилку
    xml += "<ignoredErrors><ignoredError sqref=\"A1:" + last + std::to_string(lastRow) +
           "\" numberStoredAsText=\"1\"/></ignoredErrors>";
    return xml + "</worksheet>";
}

std::string XlsxWriter::WorkbookXml() const
{
    std::string range = "'" + sheet + "'!$A$1:$" + ColumnName((int)columns.size() - 1) + "$" +
                        std::to_string(1 + rows.size());
    return std::string(XML_HEAD) + "<workbook xmlns=\"" + NS_MAIN + "\" xmlns:r=\"" + NS_REL + "\">" +
           "<sheets><sheet name=\"" + Escape(sheet) + "\" sheetId=\"1\" r:id=\"rId1\"/></sheets>" +
           "<definedNames><definedName name=\"_xlnm._FilterDatabase\" localSheetId=\"0\" hidden=\"1\">" +
           Escape(range) + "</definedName></definedNames></workbook>";
}

std::string XlsxWriter::StylesXml()
{
    // шрифти: 0 звичайний, 1 жирний, 2 червоний, 3 зелений, 4 жовто-коричневий
    std::string fonts = "<fonts count=\"5\">"
        "<font><sz val=\"11\"/><name val=\"Calibri\"/><family val=\"2\"/></font>"
        "<font><b/><sz val=\"11\"/><name val=\"Calibri\"/><family val=\"2\"/></font>"
        "<font><sz val=\"11\"/><color rgb=\"FFC00000\"/><name val=\"Calibri\"/><family val=\"2\"/></font>"
        "<font><sz val=\"11\"/><color rgb=\"FF2E7D32\"/><name val=\"Calibri\"/><family val=\"2\"/></font>"
        "<font><sz val=\"11\"/><color rgb=\"FF9C6500\"/><name val=\"Calibri\"/><family val=\"2\"/></font>"
        "</fonts>";
    // заливки 0 і 1 обов'язкові, 2 — світло-синя для заголовка і підсумків
    std::string fills = "<fills count=\"3\">"
        "<fill><patternFill patternType=\"none\"/></fill>"
        "<fill><patternFill patternType=\"gray125\"/></fill>"
        "<fill><patternFill patternType=\"solid\"><fgColor rgb=\"FFDDE7F3\"/><bgColor indexed=\"64\"/></patternFill></fill>"
        "</fills>";
    std::string line = "<color rgb=\"FFB4B4B4\"/>";
    std::string borders = "<borders count=\"2\"><border><left/><right/><top/><bottom/><diagonal/></border>"
        "<border><left style=\"thin\">" + line + "</left><right style=\"thin\">" + line + "</right>"
        "<top style=\"thin\">" + line + "</top><bottom style=\"thin\">" + line + "</bottom><diagonal/></border></borders>";
    // формат 3 — число з розділенням розрядів, 164 — дата ДД.ММ.РРРР
    auto xf = [](int format, int font, int fill, const std::string& align) {
        std::string x = "<xf numFmtId=\"" + std::to_string(format) + "\" fontId=\"" + std::to_string(font) +
                        "\" fillId=\"" + std::to_string(fill) + "\" borderId=\"1\" xfId=\"0\" applyNumberFormat=\"1\""
                        " applyFont=\"1\" applyFill=\"1\" applyBorder=\"1\"";
        return align.empty() ? x + "/>" : x + " applyAlignment=\"1\"><alignment " + align + "/></xf>";
    };
    std::string cells = "<cellXfs count=\"10\">"
        "<xf numFmtId=\"0\" fontId=\"0\" fillId=\"0\" borderId=\"0\" xfId=\"0\"/>" +
        xf(0, 1, 2, "horizontal=\"center\" vertical=\"center\" wrapText=\"1\"") +   // STYLE_HEADER
        xf(0, 0, 0, "") +                                                            // STYLE_TEXT
        xf(3, 0, 0, "") +                                                            // STYLE_NUMBER
        xf(164, 0, 0, "horizontal=\"center\"") +                                     // STYLE_DATE
        xf(0, 2, 0, "") + xf(0, 3, 0, "") + xf(0, 4, 0, "") +                        // стани штрафу
        xf(0, 1, 2, "") + xf(3, 1, 2, "") +                                          // підсумковий рядок
        "</cellXfs>";
    return std::string(XML_HEAD) + "<styleSheet xmlns=\"" + NS_MAIN + "\">" +
           "<numFmts count=\"1\"><numFmt numFmtId=\"164\" formatCode=\"dd.mm.yyyy\"/></numFmts>" + fonts + fills +
           borders + "<cellStyleXfs count=\"1\"><xf numFmtId=\"0\" fontId=\"0\" fillId=\"0\" borderId=\"0\"/></cellStyleXfs>" +
           cells + "<cellStyles count=\"1\"><cellStyle name=\"Normal\" xfId=\"0\" builtinId=\"0\"/></cellStyles></styleSheet>";
}

std::string XlsxWriter::Build() const
{
    std::string types = std::string(XML_HEAD) +
        "<Types xmlns=\"http://schemas.openxmlformats.org/package/2006/content-types\">"
        "<Default Extension=\"rels\" ContentType=\"application/vnd.openxmlformats-package.relationships+xml\"/>"
        "<Default Extension=\"xml\" ContentType=\"application/xml\"/>"
        "<Override PartName=\"/xl/workbook.xml\" "
        "ContentType=\"application/vnd.openxmlformats-officedocument.spreadsheetml.sheet.main+xml\"/>"
        "<Override PartName=\"/xl/worksheets/sheet1.xml\" "
        "ContentType=\"application/vnd.openxmlformats-officedocument.spreadsheetml.worksheet+xml\"/>"
        "<Override PartName=\"/xl/styles.xml\" "
        "ContentType=\"application/vnd.openxmlformats-officedocument.spreadsheetml.styles+xml\"/>"
        "</Types>";
    std::string rels = std::string(XML_HEAD) +
        "<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">"
        "<Relationship Id=\"rId1\" Type=\"" + NS_REL + "/officeDocument\" Target=\"xl/workbook.xml\"/>"
        "</Relationships>";
    std::string bookRels = std::string(XML_HEAD) +
        "<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\">"
        "<Relationship Id=\"rId1\" Type=\"" + NS_REL + "/worksheet\" Target=\"worksheets/sheet1.xml\"/>"
        "<Relationship Id=\"rId2\" Type=\"" + NS_REL + "/styles\" Target=\"styles.xml\"/>"
        "</Relationships>";
    return Zip({ { "[Content_Types].xml", types }, { "_rels/.rels", rels }, { "xl/workbook.xml", WorkbookXml() },
                 { "xl/_rels/workbook.xml.rels", bookRels }, { "xl/styles.xml", StylesXml() },
                 { "xl/worksheets/sheet1.xml", SheetXml() } });
}

uint32_t XlsxWriter::Crc32(const std::string& data)
{
    // контрольна сума CRC-32, яку вимагає формат ZIP
    static uint32_t table[256] = {};
    if (table[1] == 0) {
        for (uint32_t i = 0; i < 256; ++i) {
            uint32_t c = i;
            for (int k = 0; k < 8; ++k)
                c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
            table[i] = c;
        }
    }
    uint32_t crc = 0xFFFFFFFFu;
    for (unsigned char b : data)
        crc = table[(crc ^ b) & 0xFF] ^ (crc >> 8);
    return crc ^ 0xFFFFFFFFu;
}

static void Put16(std::string& out, uint32_t value)
{
    out += (char)(value & 0xFF);
    out += (char)((value >> 8) & 0xFF);
}

static void Put32(std::string& out, uint32_t value)
{
    Put16(out, value & 0xFFFF);
    Put16(out, value >> 16);
}

std::string XlsxWriter::Zip(const std::vector<std::pair<std::string, std::string>>& files)
{
    // файли записуються без стиснення (метод 0), цього достатньо для Excel
    const uint32_t DOS_DATE = ((2026 - 1980) << 9) | (1 << 5) | 1;
    std::string archive, directory;
    for (const auto& [name, data] : files) {
        uint32_t crc = Crc32(data);
        uint32_t size = (uint32_t)data.size();
        uint32_t offset = (uint32_t)archive.size();

        Put32(archive, 0x04034B50);   // локальний заголовок файлу
        Put16(archive, 20);
        Put16(archive, 0);
        Put16(archive, 0);
        Put16(archive, 0);
        Put16(archive, DOS_DATE);
        Put32(archive, crc);
        Put32(archive, size);
        Put32(archive, size);
        Put16(archive, (uint32_t)name.size());
        Put16(archive, 0);
        archive += name + data;

        Put32(directory, 0x02014B50);   // запис центрального каталогу
        Put16(directory, 20);
        Put16(directory, 20);
        Put16(directory, 0);
        Put16(directory, 0);
        Put16(directory, 0);
        Put16(directory, DOS_DATE);
        Put32(directory, crc);
        Put32(directory, size);
        Put32(directory, size);
        Put16(directory, (uint32_t)name.size());
        Put16(directory, 0);
        Put16(directory, 0);
        Put16(directory, 0);
        Put16(directory, 0);
        Put32(directory, 0);
        Put32(directory, offset);
        directory += name;
    }
    uint32_t start = (uint32_t)archive.size();
    archive += directory;
    Put32(archive, 0x06054B50);   // кінець центрального каталогу
    Put16(archive, 0);
    Put16(archive, 0);
    Put16(archive, (uint32_t)files.size());
    Put16(archive, (uint32_t)files.size());
    Put32(archive, (uint32_t)directory.size());
    Put32(archive, start);
    Put16(archive, 0);
    return archive;
}
