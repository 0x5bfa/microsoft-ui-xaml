// Copyright (c) Microsoft Corporation. Licensed under the MIT License.
#include "pch.h"
#include "XamlMetaDataProvider.h"

#include <cstdio>
#include <fstream>
#include <iterator>

using namespace winrt;
namespace xaml = Microsoft::UI::Xaml;
namespace controls = xaml::Controls;
namespace fixture = winrt::Private::Tests::Controls::GridIntegrationTests;

namespace
{
    using Test = void (*)();
    Test selectedTest{};
    bool passed{};

    void check(bool condition, wchar_t const* message)
    {
        if (!condition) throw hresult_error(E_FAIL, message);
    }

    hstring read_fixture(char const* filename)
    {
        std::ifstream file(filename, std::ios::binary);
        check(file.is_open(), L"Missing Grid regression fixture.");
        return to_hstring(std::string(std::istreambuf_iterator<char>{file}, {}));
    }

    fixture::CustomTestControl load_control(hstring const& markup)
    {
        auto root = xaml::Markup::XamlReader::Load(markup).as<controls::Grid>();
        return root.FindName(L"customTestControl").as<fixture::CustomTestControl>();
    }

    void arrange_before_measure()
    {
        auto root = xaml::Markup::XamlReader::Load(read_fixture("ArrangeOverrideBeforeMeasure.xaml")).as<controls::Grid>();
        auto grid = root.FindName(L"customGrid").as<fixture::CustomGrid>();
        check(grid.Children().Size() == 2, L"The archived CustomGrid must contain two rectangles.");
        grid.ArrangeWithoutMeasure({ 100, 100 });
    }

    void definition_type_converter()
    {
        using Unit = xaml::GridUnitType;
        auto column = load_control(read_fixture("ColumnDefinitionPixel.xaml")).ColumnDef();
        check(column && column.Width() == xaml::GridLength{ 50, Unit::Pixel }, L"Expected a pixel ColumnDefinition of 50.");
        auto pixel = load_control(read_fixture("RowDefinitionPixel.xaml")).RowDef();
        check(pixel && pixel.Height() == xaml::GridLength{ 50, Unit::Pixel }, L"Expected a pixel RowDefinition of 50.");
        auto automatic = load_control(read_fixture("RowDefinitionAuto.xaml")).RowDef();
        check(automatic && automatic.Height().GridUnitType == Unit::Auto, L"Expected an Auto RowDefinition.");
        auto star = load_control(read_fixture("RowDefinitionStar.xaml")).RowDef();
        check(star && star.Height() == xaml::GridLength{ 1, Unit::Star }, L"Expected a one-star RowDefinition.");
    }

    void invalid_definitions()
    {
        // Establish that the same namespace and custom class load in this test process.
        auto control = load_control(LR"(
            <Grid xmlns="http://schemas.microsoft.com/winfx/2006/xaml/presentation"
                  xmlns:x="http://schemas.microsoft.com/winfx/2006/xaml"
                  xmlns:local="using:Private.Tests.Controls.GridIntegrationTests">
                <local:CustomTestControl x:Name="customTestControl" />
            </Grid>)");
        check(!control.ColumnDef() && !control.RowDef(), L"Expected uninitialized definitions.");

        for (auto file : { "ColumnDefinitionEmpty.xaml", "RowDefinitionEmpty.xaml",
                            "RowDefinitionInvalid.xaml", "ColumnDefinitionInvalid.xaml" })
        {
            auto markup = read_fixture(file);
            bool rejected = false;
            try
            {
                xaml::Markup::XamlReader::Load(markup);
            }
            catch (hresult_error const&)
            {
                rejected = true;
            }
            check(rejected, L"Expected invalid Grid definition text to be rejected.");
        }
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
            selectedTest();
            passed = true;
            xaml::Application::Current().Exit();
        }

    private:
        xaml::Markup::IXamlMetadataProvider m_provider =
            make<fixture::implementation::XamlMetaDataProvider>();
    };
}

int main(int argc, char** argv)
{
    if (argc != 2) return 2;
    std::string_view name = argv[1];
    if (name == "arrange-before-measure") selectedTest = arrange_before_measure;
    else if (name == "definition-type-converter") selectedTest = definition_type_converter;
    else if (name == "invalid-definitions") selectedTest = invalid_definitions;
    else return 2;

    try
    {
        init_apartment(apartment_type::single_threaded);
        xaml::Application::Start([](auto const&) { make<TestApp>(); });
    }
    catch (hresult_error const& error)
    {
        std::fprintf(stderr, "Grid fixture %s failed: 0x%08X %ls\n", argv[1],
            static_cast<unsigned>(error.code()), error.message().c_str());
        return 1;
    }
    return passed ? 0 : 1;
}
