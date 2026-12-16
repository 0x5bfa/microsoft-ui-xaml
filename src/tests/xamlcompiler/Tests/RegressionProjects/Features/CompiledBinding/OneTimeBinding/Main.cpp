// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#include "pch.h"
#include "XamlCompilerPage.h"
#include "XamlMetaDataProvider.h"

#include <cstdio>

using namespace winrt;
namespace xaml = Microsoft::UI::Xaml;
namespace dispatching = Microsoft::UI::Dispatching;

namespace
{
    int result = 1;

    void report(hresult_error const& error)
    {
        std::fprintf(stderr, "OneTimeBindingTest failed: 0x%08X %ls\n",
            static_cast<unsigned>(error.code()), error.message().c_str());
    }

    struct TestApp : xaml::ApplicationT<TestApp, xaml::Markup::IXamlMetadataProvider>
    {
        xaml::Markup::IXamlType GetXamlType(Windows::UI::Xaml::Interop::TypeName const& name)
        {
            return m_provider.GetXamlType(name);
        }

        xaml::Markup::IXamlType GetXamlType(hstring const& name)
        {
            return m_provider.GetXamlType(name);
        }

        com_array<xaml::Markup::XmlnsDefinition> GetXmlnsDefinitions()
        {
            return m_provider.GetXmlnsDefinitions();
        }

        void OnLaunched(xaml::LaunchActivatedEventArgs const&)
        {
            // Supply the archived page's standard background key in the unpackaged host.
            xaml::Application::Current().Resources().Insert(box_value(L"ApplicationPageBackgroundThemeBrush"), xaml::Media::SolidColorBrush{});
            auto page = make<CustomTypes::implementation::XamlCompilerPage>();
            m_window = xaml::Window{};
            m_window.Content(page);
            m_window.Activate();

            auto queue = dispatching::DispatcherQueue::GetForCurrentThread();
            if (!queue.TryEnqueue(dispatching::DispatcherQueuePriority::Low, [page]
            {
                try
                {
                    auto text = page.FindName(L"textBlock1").as<xaml::Controls::TextBlock>().Text();
                    if (text == L"Chester")
                    {
                        result = 0;
                    }
                    else
                    {
                        std::fprintf(stderr, "Expected textBlock1.Text to be Chester, got '%ls'\n", text.c_str());
                    }
                }
                catch (hresult_error const& error)
                {
                    report(error);
                }

                xaml::Application::Current().Exit();
            }))
            {
                throw hresult_error(E_FAIL, L"Could not queue the binding assertion.");
            }
        }

    private:
        xaml::Markup::IXamlMetadataProvider m_provider =
            make<CustomTypes::implementation::XamlMetaDataProvider>();
        xaml::Window m_window{ nullptr };
    };
}

int main()
{
    try
    {
        init_apartment(apartment_type::single_threaded);
        xaml::Application::Start([](auto const&) { make<TestApp>(); });
    }
    catch (hresult_error const& error)
    {
        report(error);
        return 1;
    }

    return result;
}
