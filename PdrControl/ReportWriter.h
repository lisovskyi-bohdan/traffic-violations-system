#pragma once
// ReportWriter.h — формування звіту і вивантаження порушень у файл
#include <filesystem>
#include <string>
#include <vector>
#include "Models.h"
#include "Registry.h"

class ReportWriter {
public:
    // текстовий звіт за період
    static std::string BuildText(const Statistics& s, const std::string& dateFrom,
                                 const std::string& dateTo, const std::string& today);
    // книга Excel (XLSX) з переліком порушень
    static std::string BuildXlsx(const std::vector<Violation>& list);
    // запис у файл; текстові файли отримують позначку BOM, щоб кирилиця відображалась правильно
    static bool SaveToFile(const std::filesystem::path& path, const std::string& content, bool addBom = true);

    static std::string DateView(const std::string& iso);   // РРРР-ММ-ДД -> ДД.ММ.РРРР
};
