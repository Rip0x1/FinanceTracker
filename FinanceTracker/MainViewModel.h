#pragma once
#include "MainViewModel.g.h"

namespace winrt::FinanceTracker::implementation
{
    struct MainViewModel : MainViewModelT<MainViewModel>
    {
        MainViewModel();
        winrt::Windows::Foundation::Collections::IVector<winrt::FinanceTracker::FinanceGroup> Groups() { return m_groups; }

    private:
        winrt::Windows::Foundation::Collections::IVector<winrt::FinanceTracker::FinanceGroup> m_groups =
            winrt::single_threaded_observable_vector<winrt::FinanceTracker::FinanceGroup>();
    };
}
namespace winrt::FinanceTracker::factory_implementation
{
    struct MainViewModel : MainViewModelT<MainViewModel, implementation::MainViewModel> {};
}