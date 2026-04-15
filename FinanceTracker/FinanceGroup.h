#pragma once
#include "FinanceGroup.g.h"
#include <winrt/Microsoft.UI.Xaml.Data.h>

namespace winrt::FinanceTracker::implementation
{
    struct FinanceGroup : FinanceGroupT<FinanceGroup>
    {
        FinanceGroup();
        hstring Name() { return m_name; }
        void Name(hstring const& value) { m_name = value; }
        hstring Icon() { return m_icon; }
        void Icon(hstring const& value) { m_icon = value; }
        winrt::hstring GetGroupTotal();
        winrt::Windows::Foundation::Collections::IVector<winrt::FinanceTracker::FinanceTransaction> Transactions() { return m_transactions; }
        winrt::event_token PropertyChanged(winrt::Microsoft::UI::Xaml::Data::PropertyChangedEventHandler const& handler);
        void PropertyChanged(winrt::event_token const& token) noexcept;
        void RaisePropertyChanged(hstring const& propertyName);

    private:
        hstring m_name{ L"" };
        winrt::Windows::Foundation::Collections::IVector<winrt::FinanceTracker::FinanceTransaction> m_transactions;
        hstring m_icon{ L"\uE700" };
        winrt::event<winrt::Microsoft::UI::Xaml::Data::PropertyChangedEventHandler> m_propertyChanged;
    };
}
namespace winrt::FinanceTracker::factory_implementation
{
    struct FinanceGroup : FinanceGroupT<FinanceGroup, implementation::FinanceGroup> {};
}