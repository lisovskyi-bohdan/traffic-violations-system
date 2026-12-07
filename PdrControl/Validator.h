#pragma once
// Validator.h — перевірка даних, які вводить користувач
#include <string>

class Validator {
public:
    // великі літери, без пробілів і дефісів, латинські літери-двійники замінено кирилицею
    static std::wstring NormalizeCode(const std::wstring& text);

    static bool IsPlate(const std::wstring& plate);        // АА1234ВК
    static bool IsLicense(const std::wstring& number);     // АВС123456
    static bool IsPhone(const std::wstring& phone);        // +380XXXXXXXXX або 0XXXXXXXXX
    static bool IsPersonName(const std::wstring& name);    // літери, апостроф, дефіс, пробіл
    static bool IsDigits(const std::wstring& text, size_t minLength, size_t maxLength);
    static bool ToNumber(const std::wstring& text, int minValue, int maxValue, int& value);

    static bool ParseDate(const std::wstring& text, std::string& iso);   // ДД.ММ.РРРР -> РРРР-ММ-ДД
    static bool ParseTime(const std::wstring& text, std::string& hhmm);  // Г:ХХ або ГГ:ХХ -> ГГ:ХХ
    static int Age(const std::string& birthDate, const std::string& today);
    static int DaysBetween(const std::string& from, const std::string& to);
    static std::string AddDays(const std::string& iso, int days);   // дата, зсунута на days днів

private:
    static bool IsCyrillicUpper(wchar_t c);
    static bool IsPlateLetter(wchar_t c);
    static wchar_t ToUpper(wchar_t c);
    static long DaysFromCivil(int year, int month, int day);
};
