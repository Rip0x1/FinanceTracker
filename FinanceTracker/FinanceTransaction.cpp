#include "pch.h"
#include "FinanceTransaction.h"
#include "FinanceTransaction.g.cpp"
#include <winrt/Microsoft.UI.Xaml.Media.h>
#include <winrt/Microsoft.UI.h>

namespace winrt::FinanceTracker::implementation
{
    hstring FinanceTransaction::TypeColorName()
    {
        return (m_type == L"Income") ? L"LightGreen" : L"Salmon";
    }

    hstring FinanceTransaction::GetFormattedAmount()
    {
        std::wstringstream ss;
        ss.imbue(std::locale(""));

        if (m_type == L"Income") ss << L"+$";
        else ss << L"-$";

        ss << std::fixed << std::setprecision(2) << m_amount;
        return winrt::hstring(ss.str());
    }

    winrt::hstring FinanceTransaction::GetIcon()
    {
        return (m_type == L"Income") ? L"\uE8A1" : L"\uE814";
    }

}