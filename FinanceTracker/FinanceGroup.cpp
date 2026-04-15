#include "pch.h"
#include "FinanceGroup.h"
#include "FinanceGroup.g.cpp"

namespace winrt::FinanceTracker::implementation
{
    FinanceGroup::FinanceGroup()
    {
        m_transactions = winrt::single_threaded_observable_vector<winrt::FinanceTracker::FinanceTransaction>();
    }

    winrt::hstring FinanceGroup::GetGroupTotal()
    {
        double total = 0.0;
        for (auto const& tx : m_transactions)
        {
            if (tx.Type() == L"Income") {
                total += tx.Amount();
            }
            else {
                total -= tx.Amount();
            }
        }

        std::wstringstream ss;
        if (total >= 0) ss << L"+$";
        else ss << L"-$";

        ss << std::fixed << std::setprecision(2) << std::abs(total);
        return winrt::hstring(ss.str());
    }

    winrt::event_token FinanceGroup::PropertyChanged(winrt::Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler)
    {
        return m_propertyChanged.add(handler);
    }

    void FinanceGroup::PropertyChanged(winrt::event_token const& token) noexcept
    {
        m_propertyChanged.remove(token);
    }

    void FinanceGroup::RaisePropertyChanged(hstring const& propertyName)
    {
        m_propertyChanged(*this, winrt::Microsoft::UI::Xaml::Data::PropertyChangedEventArgs{ propertyName });
    }

}