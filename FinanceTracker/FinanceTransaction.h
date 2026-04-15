#pragma once
#include "FinanceTransaction.g.h"
#include <winrt/Microsoft.UI.Xaml.Media.h>

namespace winrt::FinanceTracker::implementation
{
    struct FinanceTransaction : FinanceTransactionT<FinanceTransaction>
    {
        FinanceTransaction() = default;

        hstring Description() { return m_description; }
        void Description(hstring const& value) { m_description = value; }

        double Amount() { return m_amount; }
        void Amount(double value) { m_amount = value; }

        hstring Type() { return m_type; }
        void Type(hstring const& value) { m_type = value; }
        hstring TypeColorName();
        hstring GetFormattedAmount();
        winrt::hstring GetIcon();

    private:
        hstring m_description{ L"" };
        double m_amount{ 0.0 };
        hstring m_type{ L"Expense" };
    };
}
namespace winrt::FinanceTracker::factory_implementation
{
    struct FinanceTransaction : FinanceTransactionT<FinanceTransaction, implementation::FinanceTransaction> {};
}