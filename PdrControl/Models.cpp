// Models.cpp — допоміжні методи сутностей
#include "Models.h"

std::string Driver::FullName() const
{
    std::string name = lastName + " " + firstName;
    if (!middleName.empty())
        name += " " + middleName;
    return name;
}

std::string Vehicle::Title() const
{
    std::string text = plate + " – " + brand;
    if (!model.empty())
        text += " " + model;
    return text;
}

std::string ViolationType::Title() const
{
    return article + " – " + title;
}

int Violation::AmountDue() const
{
    if (status != STATUS_UNPAID)
        return 0;
    // ст. 308 КУпАП: якщо штраф не сплачено за 15 днів, стягується подвійний розмір
    return overdue ? fine * 2 : fine;
}

std::string Violation::StatusText() const
{
    switch (status) {
    case STATUS_PAID:     return "Сплачено";
    case STATUS_APPEALED: return "Оскаржено";
    default:              return overdue ? "Прострочено" : "Не сплачено";
    }
}
