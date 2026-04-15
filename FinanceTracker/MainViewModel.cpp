#include "pch.h"
#include "MainViewModel.h"
#include "MainViewModel.g.cpp"

namespace winrt::FinanceTracker::implementation
{
    MainViewModel::MainViewModel()
    {
        m_groups = winrt::single_threaded_observable_vector<winrt::FinanceTracker::FinanceGroup>();
    }
}