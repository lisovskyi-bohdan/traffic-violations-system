// Validator.cpp — правила перевірки полів форм
#include "Validator.h"

// літери, які однаково виглядають латиницею і кирилицею (як на номерних знаках)
static const wchar_t LATIN_TWINS[] = L"ABEIKMHOPCTX";
static const wchar_t CYRILLIC_TWINS[] = L"АВЕІКМНОРСТХ";

wchar_t Validator::ToUpper(wchar_t c)
{
    if (c >= L'a' && c <= L'z') return (wchar_t)(c - L'a' + L'A');
    if (c >= L'а' && c <= L'я') return (wchar_t)(c - L'а' + L'А');
    if (c == L'і') return L'І';
    if (c == L'ї') return L'Ї';
    if (c == L'є') return L'Є';
    if (c == L'ґ') return L'Ґ';
    return c;
}

bool Validator::IsCyrillicUpper(wchar_t c)
{
    return (c >= L'А' && c <= L'Я') || c == L'І' || c == L'Ї' || c == L'Є' || c == L'Ґ';
}

bool Validator::IsPlateLetter(wchar_t c)
{
    for (const wchar_t* p = CYRILLIC_TWINS; *p; ++p)
        if (*p == c)
            return true;
    return false;
}

std::wstring Validator::NormalizeCode(const std::wstring& text)
{
    std::wstring result;
    for (wchar_t c : text) {
        if (c == L' ' || c == L'-' || c == L'\t')
            continue;
        c = ToUpper(c);
        for (int i = 0; LATIN_TWINS[i]; ++i)
            if (LATIN_TWINS[i] == c)
                c = CYRILLIC_TWINS[i];
        result += c;
    }
    return result;
}

bool Validator::IsPlate(const std::wstring& plate)
{
    // формат: 2 літери, 4 цифри, 2 літери
    if (plate.size() != 8)
        return false;
    for (size_t i = 0; i < 8; ++i) {
        bool digitPlace = i >= 2 && i <= 5;
        if (digitPlace && !(plate[i] >= L'0' && plate[i] <= L'9'))
            return false;
        if (!digitPlace && !IsPlateLetter(plate[i]))
            return false;
    }
    return true;
}

bool Validator::IsLicense(const std::wstring& number)
{
    // формат посвідчення водія: 3 літери і 6 цифр
    if (number.size() != 9)
        return false;
    for (size_t i = 0; i < 3; ++i)
        if (!IsCyrillicUpper(number[i]))
            return false;
    return IsDigits(number.substr(3), 6, 6);
}

bool Validator::IsPhone(const std::wstring& phone)
{
    std::wstring digits;
    for (wchar_t c : phone) {
        if (c == L' ' || c == L'-' || c == L'(' || c == L')')
            continue;
        digits += c;
    }
    if (digits.size() == 13 && digits.compare(0, 4, L"+380") == 0)
        return IsDigits(digits.substr(1), 12, 12);
    if (digits.size() == 10 && digits[0] == L'0')
        return IsDigits(digits, 10, 10);
    return false;
}

bool Validator::IsPersonName(const std::wstring& name)
{
    if (name.size() < 2 || name.size() > 50)
        return false;
    for (wchar_t c : name) {
        wchar_t u = ToUpper(c);
        bool letter = IsCyrillicUpper(u) || (u >= L'A' && u <= L'Z');
        bool sign = c == L'\'' || c == L'’' || c == L'ʼ' || c == L'-' || c == L' ';
        if (!letter && !sign)
            return false;
    }
    return true;
}

bool Validator::IsDigits(const std::wstring& text, size_t minLength, size_t maxLength)
{
    if (text.size() < minLength || text.size() > maxLength)
        return false;
    for (wchar_t c : text)
        if (c < L'0' || c > L'9')
            return false;
    return true;
}

bool Validator::ToNumber(const std::wstring& text, int minValue, int maxValue, int& value)
{
    if (!IsDigits(text, 1, 9))
        return false;
    int number = std::stoi(text);
    if (number < minValue || number > maxValue)
        return false;
    value = number;
    return true;
}

static std::string Pad(int value, size_t width)
{
    std::string text = std::to_string(value);
    while (text.size() < width)
        text = "0" + text;
    return text;
}

bool Validator::ParseDate(const std::wstring& text, std::string& iso)
{
    // формат ДД.ММ.РРРР; день і місяць можна вводити однією цифрою
    size_t p1 = text.find(L'.');
    size_t p2 = p1 == std::wstring::npos ? std::wstring::npos : text.find(L'.', p1 + 1);
    if (p2 == std::wstring::npos)
        return false;
    std::wstring d = text.substr(0, p1), m = text.substr(p1 + 1, p2 - p1 - 1), y = text.substr(p2 + 1);
    if (!IsDigits(d, 1, 2) || !IsDigits(m, 1, 2) || !IsDigits(y, 4, 4))
        return false;
    int day = std::stoi(d), month = std::stoi(m), year = std::stoi(y);
    if (year < 1900 || year > 2100 || month < 1 || month > 12 || day < 1)
        return false;
    int daysInMonth[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    bool leap = (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
    int maxDay = daysInMonth[month - 1] + (month == 2 && leap ? 1 : 0);
    if (day > maxDay)
        return false;
    iso = Pad(year, 4) + "-" + Pad(month, 2) + "-" + Pad(day, 2);
    return true;
}

bool Validator::ParseTime(const std::wstring& text, std::string& hhmm)
{
    size_t colon = text.find(L':');
    if (colon == std::wstring::npos)
        return false;
    std::wstring h = text.substr(0, colon), m = text.substr(colon + 1);
    if (!IsDigits(h, 1, 2) || !IsDigits(m, 2, 2))
        return false;
    int hour = std::stoi(h), minute = std::stoi(m);
    if (hour > 23 || minute > 59)
        return false;
    hhmm = Pad(hour, 2) + ":" + Pad(minute, 2);
    return true;
}

long Validator::DaysFromCivil(int year, int month, int day)
{
    // кількість днів від 01.03.0000 (алгоритм для григоріанського календаря)
    year -= month <= 2;
    long era = (year >= 0 ? year : year - 399) / 400;
    long yoe = year - era * 400;
    long doy = (153 * (month + (month > 2 ? -3 : 9)) + 2) / 5 + day - 1;
    long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe;
}

int Validator::DaysBetween(const std::string& from, const std::string& to)
{
    if (from.size() != 10 || to.size() != 10)
        return 0;
    long a = DaysFromCivil(std::stoi(from.substr(0, 4)), std::stoi(from.substr(5, 2)), std::stoi(from.substr(8, 2)));
    long b = DaysFromCivil(std::stoi(to.substr(0, 4)), std::stoi(to.substr(5, 2)), std::stoi(to.substr(8, 2)));
    return (int)(b - a);
}

int Validator::Age(const std::string& birthDate, const std::string& today)
{
    if (birthDate.size() != 10 || today.size() != 10)
        return 0;
    int age = std::stoi(today.substr(0, 4)) - std::stoi(birthDate.substr(0, 4));
    // день народження цього року ще не настав
    if (today.substr(5) < birthDate.substr(5))
        --age;
    return age;
}

std::string Validator::AddDays(const std::string& iso, int days)
{
    if (iso.size() != 10)
        return iso;
    long z = DaysFromCivil(std::stoi(iso.substr(0, 4)), std::stoi(iso.substr(5, 2)), std::stoi(iso.substr(8, 2))) + days;
    // зворотне перетворення: номер дня -> рік, місяць, день
    long era = (z >= 0 ? z : z - 146096) / 146097;
    long doe = z - era * 146097;
    long yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    long doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    long mp = (5 * doy + 2) / 153;
    int day = (int)(doy - (153 * mp + 2) / 5 + 1);
    int month = (int)(mp < 10 ? mp + 3 : mp - 9);
    int year = (int)(yoe + era * 400 + (month <= 2 ? 1 : 0));
    return Pad(year, 4) + "-" + Pad(month, 2) + "-" + Pad(day, 2);
}
