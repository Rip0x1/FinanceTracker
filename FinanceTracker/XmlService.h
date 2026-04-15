#pragma once
#include <winrt/Windows.Data.Xml.Dom.h>
#include <winrt/Windows.Storage.h>
#include <winrt/base.h>
#include <vector>
#include <filesystem>

class XmlService {
private:
    static std::wstring GetLocalPath(std::wstring fileName) {
        wchar_t buffer[MAX_PATH];
        GetModuleFileNameW(NULL, buffer, MAX_PATH);
        std::filesystem::path exePath(buffer);
        return (exePath.parent_path() / fileName).wstring();
    }
public:
    static winrt::Windows::Foundation::IAsyncAction SaveDataAsync(winrt::Windows::Foundation::Collections::IVector<winrt::FinanceTracker::FinanceGroup> groups) {
        winrt::Windows::Data::Xml::Dom::XmlDocument doc;
        auto root = doc.CreateElement(L"FinanceData");
        doc.AppendChild(root);

        for (auto const& group : groups) {
            auto groupNode = doc.CreateElement(L"Group");
            groupNode.SetAttribute(L"Name", group.Name());
            groupNode.SetAttribute(L"Icon", group.Icon());
            for (auto const& tx : group.Transactions()) {
                auto txNode = doc.CreateElement(L"Transaction");
                txNode.SetAttribute(L"Description", tx.Description());
                txNode.SetAttribute(L"Amount", std::to_wstring(tx.Amount()));
                txNode.SetAttribute(L"Type", tx.Type());
                groupNode.AppendChild(txNode);
            }
            root.AppendChild(groupNode);
        }

        std::wstring fullPath = GetLocalPath(L"data.xml");

        auto folder = co_await winrt::Windows::Storage::StorageFolder::GetFolderFromPathAsync(std::filesystem::path(fullPath).parent_path().wstring());
        auto file = co_await folder.CreateFileAsync(L"data.xml", winrt::Windows::Storage::CreationCollisionOption::ReplaceExisting);

        co_await doc.SaveToFileAsync(file);
    }

    static winrt::Windows::Foundation::IAsyncAction LoadDataIntoModel(winrt::FinanceTracker::MainViewModel viewModel) {
        try {
            std::wstring fullPath = GetLocalPath(L"data.xml");

            if (!std::filesystem::exists(fullPath)) co_return;

            auto file = co_await winrt::Windows::Storage::StorageFile::GetFileFromPathAsync(fullPath);
            if (!file) co_return;

            winrt::Windows::Data::Xml::Dom::XmlDocument doc;
            doc = co_await winrt::Windows::Data::Xml::Dom::XmlDocument::LoadFromFileAsync(file);

            for (auto const& node : doc.SelectNodes(L"//Group")) {
                auto groupElem = node.as<winrt::Windows::Data::Xml::Dom::XmlElement>();
                auto group = winrt::make<winrt::FinanceTracker::implementation::FinanceGroup>();
                group.Name(groupElem.GetAttribute(L"Name"));
                winrt::hstring icon = groupElem.GetAttribute(L"Icon");
                if (!icon.empty()) {
                    group.Icon(icon);
                }

                for (auto const& txNode : groupElem.SelectNodes(L"Transaction")) {
                    auto txElem = txNode.as<winrt::Windows::Data::Xml::Dom::XmlElement>();
                    auto tx = winrt::make<winrt::FinanceTracker::implementation::FinanceTransaction>();
                    tx.Description(txElem.GetAttribute(L"Description"));
                    tx.Amount(std::stod(txElem.GetAttribute(L"Amount").c_str()));
                    tx.Type(txElem.GetAttribute(L"Type"));
                    group.Transactions().Append(tx);
                }
                viewModel.Groups().Append(group);
            }
        }
        catch (...) {
        }
    }
};