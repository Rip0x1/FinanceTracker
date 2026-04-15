#include "pch.h"
#include "MainWindow.xaml.h"
#include <shobjidl.h>
#include "MainViewModel.h"
#include "FinanceGroup.h"   
#include "FinanceTransaction.h"
#include <microsoft.ui.xaml.window.h>
#include <winrt/Microsoft.UI.Windowing.h>
#include <microsoft.ui.xaml.window.h>
#include <shobjidl.h>
#include <fstream>
#include <filesystem>
#include <winrt/Microsoft.UI.Interop.h>



#if __has_include("MainWindow.g.cpp")
#include "MainWindow.g.cpp"
#endif
#include "XmlService.h"

using namespace winrt;
using namespace Microsoft::UI::Xaml;
using namespace Microsoft::UI::Xaml::Controls;
namespace fs = std::filesystem;

namespace winrt::FinanceTracker::implementation
{
    MainWindow::MainWindow()
    {
        m_viewModel = winrt::make<winrt::FinanceTracker::implementation::MainViewModel>();
        InitializeComponent();

        auto windowNative{ this->try_as<::IWindowNative>() };
        HWND hWnd{ nullptr };
        if (windowNative)
        {
            windowNative->get_WindowHandle(&hWnd);
        }

        if (hWnd != nullptr)
        {
            HICON hIcon = LoadIcon(GetModuleHandle(NULL), MAKEINTRESOURCE(101));
            if (hIcon) {
                SendMessage(hWnd, WM_SETICON, ICON_BIG, (LPARAM)hIcon);
                SendMessage(hWnd, WM_SETICON, ICON_SMALL, (LPARAM)hIcon);
            }
            ::ShowWindow(hWnd, 3);
        }

        this->ExtendsContentIntoTitleBar(true);
        this->SetTitleBar(nullptr);

        int savedTheme = LoadSettings();
        ApplyGradient(savedTheme);
        ThemeSelector().SelectedIndex(savedTheme);

        InitializeDataAsync();
    }

    std::wstring MainWindow::GetConfigPath() {
        wchar_t buffer[MAX_PATH];
        GetModuleFileNameW(NULL, buffer, MAX_PATH);
        fs::path exePath(buffer);
        return (exePath.parent_path() / L"config.txt").wstring();
    }

    winrt::fire_and_forget MainWindow::RefreshButton_Click(
        IInspectable const&,
        RoutedEventArgs const&)
    {
        m_viewModel.Groups().Clear();

        co_await XmlService::LoadDataIntoModel(m_viewModel);

        UpdateBalance();
    }

    void MainWindow::SaveSettings(int themeIndex) {
        std::wofstream outFile(GetConfigPath());
        if (outFile.is_open()) {
            outFile << themeIndex;
            outFile.close();
        }
    }

    int MainWindow::LoadSettings() {
        std::wifstream inFile(GetConfigPath());
        int themeIndex = 0; 
        if (inFile.is_open()) {
            inFile >> themeIndex;
            inFile.close();
        }
        return themeIndex;
    }

    winrt::fire_and_forget MainWindow::InitializeDataAsync()
    {
        co_await XmlService::LoadDataIntoModel(m_viewModel);

        if (m_viewModel.Groups().Size() == 0) {
            auto g1 = winrt::make<winrt::FinanceTracker::implementation::FinanceGroup>();
            g1.Name(L"Зарплата");
            m_viewModel.Groups().Append(g1);
        }
        UpdateBalance();
    }

    winrt::fire_and_forget MainWindow::AddButton_Click(IInspectable const&, RoutedEventArgs const&)
    {
        auto selectedItem = GroupsList().SelectedItem();

        if (!selectedItem) {
            ContentDialog errorDialog;
            errorDialog.XamlRoot(this->Content().XamlRoot());
            errorDialog.Title(winrt::box_value(L"Внимание"));
            errorDialog.Content(winrt::box_value(L"Сначала выберите категорию в списке!"));
            errorDialog.CloseButtonText(L"ОК");
            co_await errorDialog.ShowAsync();
            co_return;
        }

        auto selectedGroup = selectedItem.as<winrt::FinanceTracker::FinanceGroup>();

        ContentDialog dialog;
        dialog.XamlRoot(this->Content().XamlRoot());
        dialog.Title(winrt::box_value(L"Новая запись"));
        dialog.PrimaryButtonText(L"Добавить");
        dialog.CloseButtonText(L"Отмена");
        dialog.DefaultButton(ContentDialogButton::Primary);

        StackPanel stack;
        stack.Spacing(12);

        TextBox descInput;
        descInput.Header(winrt::box_value(L"Описание"));
        descInput.PlaceholderText(L"Например: Продукты");

        NumberBox amountInput;
        amountInput.Header(winrt::box_value(L"Сумма"));
        amountInput.Value(0);
        amountInput.AcceptsExpression(true);
        amountInput.SpinButtonPlacementMode(NumberBoxSpinButtonPlacementMode::Inline);

        amountInput.ValidationMode(NumberBoxValidationMode::InvalidInputOverwritten);

        ComboBox typeInput;
        typeInput.Header(winrt::box_value(L"Тип"));
        typeInput.Items().Append(winrt::box_value(L"Расход"));
        typeInput.Items().Append(winrt::box_value(L"Доход"));
        typeInput.SelectedIndex(0);

        stack.Children().Append(descInput);
        stack.Children().Append(amountInput);
        stack.Children().Append(typeInput);
        dialog.Content(stack);

        if (co_await dialog.ShowAsync() == ContentDialogResult::Primary) {
            hstring description = descInput.Text();
            double amount = amountInput.Value();

            if (description.empty() || std::isnan(amount) || amount <= 0) {
                co_return;
            }

            auto tx = winrt::make<winrt::FinanceTracker::implementation::FinanceTransaction>();
            tx.Description(description);
            tx.Amount(amount);
            tx.Type(typeInput.SelectedIndex() == 0 ? L"Expense" : L"Income");

            selectedGroup.Transactions().Append(tx);

            auto groupImpl = winrt::get_self<winrt::FinanceTracker::implementation::FinanceGroup>(selectedGroup);
            groupImpl->RaisePropertyChanged(L"GetGroupTotal");

            UpdateBalance();

            co_await XmlService::SaveDataAsync(m_viewModel.Groups());
        }
    }

    void MainWindow::ApplyGradient(int index)
    {
        if (!RootGrid()) return;

        Microsoft::UI::Xaml::Media::LinearGradientBrush gradient;
        gradient.StartPoint({ 0, 0 });
        gradient.EndPoint({ 1, 1 });
        auto stops = gradient.GradientStops();

        auto addStop = [&](winrt::Windows::UI::Color color, double offset) {
            Microsoft::UI::Xaml::Media::GradientStop stop;
            stop.Color(color);
            stop.Offset(offset);
            stops.Append(stop);
            };

        switch (index)
        {
        case 1:
            addStop({ 0xFF, 0x02, 0x06, 0x17 }, 0.0);
            addStop({ 0xFF, 0x0F, 0x17, 0x2A }, 1.0);
            break;
        case 2:
            addStop({ 0xFF, 0x2D, 0x0A, 0x3C }, 0.0);
            addStop({ 0xFF, 0x1A, 0x05, 0x20 }, 1.0);
            break;
        case 3:
            addStop({ 0xFF, 0x05, 0x28, 0x1E }, 0.0);
            addStop({ 0xFF, 0x02, 0x0F, 0x0B }, 1.0);
            break;
        default:
            addStop({ 0xFF, 0x1A, 0x1A, 0x2E }, 0.0);
            addStop({ 0xFF, 0x16, 0x21, 0x3E }, 0.5);
            addStop({ 0xFF, 0x0F, 0x34, 0x60 }, 1.0);
            break;
        }

        RootGrid().Background(gradient);
    }

    void MainWindow::ThemeSelector_SelectionChanged(IInspectable const&, SelectionChangedEventArgs const&) {
        int index = ThemeSelector().SelectedIndex();
        if (index < 0) return;

        if (index == LoadSettings() && RootGrid().Background() != nullptr) {
        }

        ApplyGradient(index);
        SaveSettings(index);
    }

    void MainWindow::NavButton_Click(IInspectable const& sender, RoutedEventArgs const&)
    {
        auto button = sender.as<Button>();

        HideAllContainers();

        HomeNavButton().Background(Media::SolidColorBrush(winrt::Microsoft::UI::Colors::Transparent()));
        StatsNavButton().Background(Media::SolidColorBrush(winrt::Microsoft::UI::Colors::Transparent()));
        SettingsNavButton().Background(Media::SolidColorBrush(winrt::Microsoft::UI::Colors::Transparent()));

        button.Background(Media::SolidColorBrush(winrt::Windows::UI::Color{ 0x20, 0xFF, 0xFF, 0xFF }));

        if (button.Name() == L"HomeNavButton")
        {
            WalletContainer().Visibility(Visibility::Visible);
        }
        else if (button.Name() == L"StatsNavButton")
        {
            StatsContainer().Visibility(Visibility::Visible);

            double grandTotalExpense = 0;
            double grandTotalIncome = 0;
            uint32_t totalTransactions = 0;
            hstring topCategoryName = L"Нет данных";
            double maxCategoryExpense = -1;

            for (auto const& group : m_viewModel.Groups())
            {
                double currentGroupExpense = 0;
                for (auto const& tx : group.Transactions())
                {
                    totalTransactions++;
                    if (tx.Type() == L"Expense") {
                        grandTotalExpense += tx.Amount();
                        currentGroupExpense += tx.Amount();
                    }
                    else {
                        grandTotalIncome += tx.Amount();
                    }
                }

                if (currentGroupExpense > maxCategoryExpense && currentGroupExpense > 0) {
                    maxCategoryExpense = currentGroupExpense;
                    topCategoryName = group.Name();
                }
            }

            StatTotalExpense().Text(winrt::to_hstring(grandTotalExpense) + L" $");
            StatTopCategory().Text(topCategoryName);
            StatTxCount().Text(winrt::to_hstring(totalTransactions));

            auto statsList = winrt::single_threaded_observable_vector<IInspectable>();

            double baseForPercent = (grandTotalIncome > grandTotalExpense) ? grandTotalIncome : grandTotalExpense;

            for (auto const& group : m_viewModel.Groups())
            {
                double groupExpense = 0;
                for (auto const& tx : group.Transactions())
                    if (tx.Type() == L"Expense") groupExpense += tx.Amount();

                double pOfTotal = (grandTotalExpense > 0) ? (groupExpense / grandTotalExpense * 100) : 0;

                double pForBar = (baseForPercent > 0) ? (groupExpense / baseForPercent * 100) : 0;

                auto item = winrt::Windows::Foundation::Collections::PropertySet();
                item.Insert(L"Name", winrt::box_value(group.Name()));
                item.Insert(L"Icon", winrt::box_value(group.Icon()));
                item.Insert(L"Percentage", winrt::box_value(pForBar));

                std::wstringstream ss, ps;
                ss << std::fixed << std::setprecision(2) << groupExpense << L" $";
                ps << std::fixed << std::setprecision(1) << pOfTotal << L"% от трат";

                item.Insert(L"TotalStr", winrt::box_value(hstring(ss.str())));
                item.Insert(L"PercentStr", winrt::box_value(hstring(ps.str())));

                statsList.Append(item);
            }

            StatsItemsControl().ItemsSource(statsList);
        }
        else if (button.Name() == L"SettingsNavButton")
        {
            HideAllContainers();
            SettingsContainer().Visibility(Visibility::Visible);

            int currentSavedIndex = LoadSettings();
            if (ThemeSelector().SelectedIndex() != currentSavedIndex)
            {
                ThemeSelector().SelectedIndex(currentSavedIndex);
            }
        }
    }



    void MainWindow::UpdateBalance()
    {
        double totalIncome = 0.0;
        double totalExpense = 0.0;

        for (auto const& group : m_viewModel.Groups())
        {
            for (auto const& tx : group.Transactions())
            {
                if (tx.Type() == L"Income") totalIncome += tx.Amount();
                else totalExpense += tx.Amount();
            }
        }

        auto formatCurrency = [](double value) {
            std::wstringstream ss;
            ss.imbue(std::locale(""));
            ss << std::fixed << std::setprecision(2) << value;
            return ss.str();
            };

        TotalIncomeText().Text(formatCurrency(totalIncome));
        TotalExpenseText().Text(formatCurrency(totalExpense));

        double balance = totalIncome - totalExpense;
        TotalBalanceText().Text(formatCurrency(balance));

        if (balance < 0) {
            TotalBalanceText().Foreground(Media::SolidColorBrush(Microsoft::UI::Colors::OrangeRed()));
        }
        else if (balance > 0) {
            TotalBalanceText().Foreground(Media::SolidColorBrush(Microsoft::UI::Colors::White()));
        }
        else {
            TotalBalanceText().Foreground(Media::SolidColorBrush(winrt::Microsoft::UI::Colors::Gray()));
        }
    }

    void MainWindow::ExitButton_Click(IInspectable const&, RoutedEventArgs const&)
    {
        this->Close();
    }

    winrt::fire_and_forget MainWindow::SaveButton_Click(IInspectable const&, RoutedEventArgs const&)
    {
        co_await XmlService::SaveDataAsync(m_viewModel.Groups());

        ContentDialog successDialog;
        successDialog.XamlRoot(this->Content().XamlRoot());
        successDialog.Title(winrt::box_value(L"Успех"));
        successDialog.Content(winrt::box_value(L"Данные успешно сохранены в папку программы!"));
        successDialog.CloseButtonText(L"Отлично");
        co_await successDialog.ShowAsync();
    }

    void MainWindow::HideAllContainers() {
        WalletContainer().Visibility(Visibility::Collapsed);
        StatsContainer().Visibility(Visibility::Collapsed);
        SettingsContainer().Visibility(Visibility::Collapsed);
    }

    void MainWindow::DeleteTransaction_Click(IInspectable const& sender, RoutedEventArgs const&)
    {
        auto menuItem = sender.as<Controls::MenuFlyoutItem>();
        auto tx = menuItem.DataContext().as<FinanceTracker::FinanceTransaction>();

        auto groups = m_viewModel.Groups();
        for (uint32_t i = 0; i < groups.Size(); ++i)
        {
            auto group = groups.GetAt(i);
            uint32_t index;
            if (group.Transactions().IndexOf(tx, index))
            {
                group.Transactions().RemoveAt(index);
                break;
            }
        }
        UpdateBalance();
    }

    winrt::fire_and_forget MainWindow::EditTransaction_Click(IInspectable const& sender, RoutedEventArgs const&)
    {
        auto menuItem = sender.as<Controls::MenuFlyoutItem>();
        auto tx = menuItem.DataContext().as<FinanceTracker::FinanceTransaction>();

        ContentDialog dialog;
        dialog.XamlRoot(this->Content().XamlRoot());
        dialog.Title(winrt::box_value(L"Редактирование"));
        dialog.PrimaryButtonText(L"Сохранить");
        dialog.CloseButtonText(L"Отмена");

        StackPanel stack;
        stack.Spacing(10);
        TextBox descInput; descInput.Header(winrt::box_value(L"Описание")); descInput.Text(tx.Description());
        NumberBox amountInput;
        amountInput.Header(winrt::box_value(L"Сумма"));
        amountInput.Value(tx.Amount());
        amountInput.ValidationMode(NumberBoxValidationMode::InvalidInputOverwritten);

        ComboBox typeInput;
        typeInput.Header(winrt::box_value(L"Тип"));
        typeInput.Items().Append(winrt::box_value(L"Расход"));
        typeInput.Items().Append(winrt::box_value(L"Доход"));
        typeInput.SelectedIndex(tx.Type() == L"Income" ? 1 : 0);

        stack.Children().Append(descInput);
        stack.Children().Append(amountInput);
        stack.Children().Append(typeInput);
        dialog.Content(stack);

        if (co_await dialog.ShowAsync() == ContentDialogResult::Primary)
        {
            tx.Description(descInput.Text());
            tx.Amount(amountInput.Value());
            tx.Type(typeInput.SelectedIndex() == 1 ? L"Income" : L"Expense");

            auto groups = m_viewModel.Groups();
            for (uint32_t i = 0; i < groups.Size(); ++i)
            {
                auto group = groups.GetAt(i);
                uint32_t index;
                if (group.Transactions().IndexOf(tx, index))
                {
                    group.Transactions().RemoveAt(index);
                    group.Transactions().InsertAt(index, tx);

                    auto groupImpl = winrt::get_self<winrt::FinanceTracker::implementation::FinanceGroup>(group);
                    groupImpl->RaisePropertyChanged(L"GetGroupTotal");

                    break;
                }
            }
            UpdateBalance();
        }
    }

    winrt::fire_and_forget MainWindow::AddGroup_Click(IInspectable const&, RoutedEventArgs const&)
    {
        ContentDialog dialog;
        dialog.XamlRoot(this->Content().XamlRoot());
        dialog.Title(winrt::box_value(L"Создать категорию"));
        dialog.PrimaryButtonText(L"Создать");
        dialog.CloseButtonText(L"Отмена");

        StackPanel stack;
        stack.Spacing(10);

        TextBox nameInput;
        nameInput.Header(winrt::box_value(L"Название категории"));
        nameInput.PlaceholderText(L"Например: Продукты");

        ComboBox iconPicker;
        iconPicker.Header(winrt::box_value(L"Выберите иконку"));
        iconPicker.Items().Append(winrt::box_value(L"🏠 Дом"));      
        iconPicker.Items().Append(winrt::box_value(L"🛒 Магазин"));  
        iconPicker.Items().Append(winrt::box_value(L"🚗 Авто"));     
        iconPicker.SelectedIndex(0);

        stack.Children().Append(nameInput);
        stack.Children().Append(iconPicker);
        dialog.Content(stack);

        if (co_await dialog.ShowAsync() == ContentDialogResult::Primary)
        {
            if (nameInput.Text().empty()) co_return;

            auto newGroup = winrt::make<winrt::FinanceTracker::implementation::FinanceGroup>();
            newGroup.Name(nameInput.Text());

            hstring selectedIcon;
            switch (iconPicker.SelectedIndex())
            {
            case 0: selectedIcon = L"\uE80F"; break;
            case 1: selectedIcon = L"\uE7BF"; break; 
            case 2: selectedIcon = L"\uE806"; break;
            default: selectedIcon = L"\uE700"; break;
            }
            newGroup.Icon(selectedIcon);

            ViewModel().Groups().Append(newGroup);
        }
    }

    winrt::fire_and_forget MainWindow::EditGroup_Click(IInspectable const& sender, RoutedEventArgs const&)
    {
        auto menuItem = sender.as<Controls::MenuFlyoutItem>();
        auto group = menuItem.DataContext().as<winrt::FinanceTracker::FinanceGroup>();

        ContentDialog dialog;
        dialog.XamlRoot(this->Content().XamlRoot());
        dialog.Title(winrt::box_value(L"Редактировать категорию"));
        dialog.PrimaryButtonText(L"Сохранить");
        dialog.CloseButtonText(L"Отмена");

        StackPanel stack;
        stack.Spacing(10);

        TextBox nameInput;
        nameInput.Header(winrt::box_value(L"Название"));
        nameInput.Text(group.Name());

        ComboBox iconPicker;
        iconPicker.Header(winrt::box_value(L"Изменить иконку"));
        iconPicker.Items().Append(winrt::box_value(L"🏠 Дом"));
        iconPicker.Items().Append(winrt::box_value(L"🛒 Магазин"));
        iconPicker.Items().Append(winrt::box_value(L"🚗 Авто"));

        if (group.Icon() == L"\uE80F") iconPicker.SelectedIndex(0);
        else if (group.Icon() == L"\uE7BF") iconPicker.SelectedIndex(1);
        else if (group.Icon() == L"\uE806") iconPicker.SelectedIndex(2);
        else iconPicker.SelectedIndex(0);

        stack.Children().Append(nameInput);
        stack.Children().Append(iconPicker);
        dialog.Content(stack);

        if (co_await dialog.ShowAsync() == ContentDialogResult::Primary)
        {
            group.Name(nameInput.Text());

            hstring newIcon;
            switch (iconPicker.SelectedIndex())
            {
            case 0: newIcon = L"\uE80F"; break;
            case 1: newIcon = L"\uE7BF"; break;
            case 2: newIcon = L"\uE806"; break;
            default: newIcon = group.Icon(); break;
            }
            group.Icon(newIcon);

            auto groupImpl = winrt::get_self<winrt::FinanceTracker::implementation::FinanceGroup>(group);
            groupImpl->RaisePropertyChanged(L"Name");
            groupImpl->RaisePropertyChanged(L"Icon");
        }
    }

    winrt::fire_and_forget MainWindow::DeleteGroup_Click(IInspectable const& sender, RoutedEventArgs const&)
    {
        auto menuItem = sender.as<Controls::MenuFlyoutItem>();
        auto group = menuItem.DataContext().as<winrt::FinanceTracker::FinanceGroup>();

        if (group.Transactions().Size() > 0)
        {
            ContentDialog confirmDialog;
            confirmDialog.XamlRoot(this->Content().XamlRoot());
            confirmDialog.Title(winrt::box_value(L"Удаление категории"));
            confirmDialog.Content(winrt::box_value(L"В этой категории есть записи. Удалить её вместе со всеми данными?"));
            confirmDialog.PrimaryButtonText(L"Удалить всё");
            confirmDialog.CloseButtonText(L"Отмена");

            auto result = co_await confirmDialog.ShowAsync();
            if (result != ContentDialogResult::Primary) co_return;
        }

        uint32_t index;
        if (ViewModel().Groups().IndexOf(group, index))
        {
            ViewModel().Groups().RemoveAt(index);
        }

        UpdateBalance();
    }


}