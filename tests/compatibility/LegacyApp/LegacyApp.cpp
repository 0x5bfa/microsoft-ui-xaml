// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "pch.h"
#include <winstring.h>
#include <roapi.h>
#include <winrt/Microsoft.UI.Xaml.Data.h>
#include <winrt/Microsoft.UI.Xaml.Input.h>
#include <winrt/Microsoft.UI.Xaml.Automation.Peers.h>
#include <winrt/Microsoft.UI.Xaml.Automation.Provider.h>
#include "View.h"
#include "View.xaml.g.hpp"
#include "View.g.cpp"
#include "../DeploymentContext.h"
#include "../Phone/Phone.h"

using namespace winrt;

namespace
{
    using Factory = HRESULT(__stdcall*)(HSTRING, ::IActivationFactory**);
    Factory candidate{};

    // Route only this client's activations. No machine-wide registration.
    int32_t __stdcall activate(void* id, guid const& iid, void** result) noexcept
    {
        *result = nullptr;
        uint32_t length{};
        auto name = WindowsGetStringRawBuffer(static_cast<HSTRING>(id), &length);
        if (std::wstring_view(name, length).starts_with(L"Windows."))
            return RoGetActivationFactory(static_cast<HSTRING>(id), iid, result);
        com_ptr<::IActivationFactory> factory;
        auto hr = candidate(static_cast<HSTRING>(id), factory.put());
        return FAILED(hr) ? hr : factory->QueryInterface(iid, result);
    }

    void record(wchar_t const* module)
    {
        wchar_t path[32768]{};
        auto handle = GetModuleHandleW(module);
        check_bool(handle != nullptr);
        auto count = GetModuleFileNameW(handle, path, ARRAYSIZE(path));
        check_bool(count && count < ARRAYSIZE(path));
        std::printf("module %s\n", to_string(path).c_str());
    }

    struct DerivedButton : ui::Controls::ButtonT<DerivedButton>
    {
        int measured{}, arranged{};
        winrt::Windows::Foundation::Size MeasureOverride(winrt::Windows::Foundation::Size const&)
        {
            ++measured;
            return { 37, 15 };
        }
        winrt::Windows::Foundation::Size ArrangeOverride(winrt::Windows::Foundation::Size const& size)
        {
            ++arranged;
            return size;
        }
    };

    void compare()
    {
        ui::Controls::Button button;
        ui::Controls::NavigationView parent;
        auto property = ui::Controls::Button::FlyoutProperty();
        auto unset = ui::DependencyProperty::UnsetValue();
        bool initial = !button.Flyout() && button.ReadLocalValue(property) == unset;
        int changes{};
        auto token = button.RegisterPropertyChangedCallback(property, [&](auto const&, auto const&) { ++changes; });
        button.Flyout(nullptr);
        bool explicitNull = !button.ReadLocalValue(property);
        int nullCount = changes;
        ui::Controls::Flyout flyout;
        button.SetValue(property, flyout);
        bool same = button.Flyout() == flyout;
        button.Flyout(flyout);
        int sameCount = changes;
        button.ClearValue(property);
        button.ClearValue(property);
        bool cleared = !button.GetValue(property) && button.ReadLocalValue(property) == unset;
        button.UnregisterPropertyChangedCallback(property, token);
        std::printf("result flyout %d %d %d %d %d %d %d\n", initial, explicitNull, nullCount, same, sameCount, cleared, changes);

        auto weak = make_weak(button);
        parent.Content(button);
        button = nullptr;
        bool held = weak.get() && parent.Content() == weak.get();
        parent.Content(nullptr);
        std::printf("result content %d %d\n", held, !weak.get());

        auto outer = make_self<DerivedButton>();
        auto derived = outer.as<ui::Controls::Button>();
        auto weakOuter = outer->get_weak();
        derived.Flyout(flyout);
        bool shared = outer->GetValue(property) == flyout &&
            derived.as<winrt::Windows::Foundation::IUnknown>() == outer.as<winrt::Windows::Foundation::IUnknown>();
        parent.Content(derived);
        outer = nullptr;
        derived = nullptr;
        bool retained = weakOuter.get() && parent.Content().as<ui::Controls::Button>().Flyout() == flyout;
        parent.Content(nullptr);
        std::printf("result derived %d %d %d\n", shared, retained, !weakOuter.get());

        auto length = parent.OpenPaneLength();
        parent.OpenPaneLength(-1);
        std::printf("result pane %g %g\n", length, parent.OpenPaneLength());
        ui::Media::SolidColorBrush brush;
        auto opacity = brush.Opacity();
        brush.Opacity(0.5);
        std::printf("result brush %g %g\n", opacity, unbox_value<double>(brush.GetValue(ui::Media::Brush::OpacityProperty())));
    }

    void compareTree()
    {
        ui::Controls::Grid grid;
        ui::Controls::Border border;
        ui::Controls::Button child;
        grid.DataContext(box_value(L"first"));
        grid.Children().Append(border);
        border.Child(child);
        auto dp = ui::FrameworkElement::DataContextProperty();
        auto first = child.DataContext() == grid.DataContext();
        child.DataContext(nullptr);
        auto masked = !child.DataContext() && !child.ReadLocalValue(dp);
        child.ClearValue(dp);
        auto restored = child.DataContext() == grid.DataContext();
        border.Child(nullptr);
        auto detached = !child.Parent() && !child.DataContext();
        grid.DataContext(box_value(L"second"));
        border.Child(child);
        std::printf("result tree %d %d %d %d %d %d\n", first, masked, restored, detached,
            child.Parent() == border, child.DataContext() == grid.DataContext());

        ui::Controls::Border model;
        model.Width(22);
        ui::Data::Binding binding;
        binding.Path(ui::PropertyPath(L"Width"));
        binding.Mode(ui::Data::BindingMode::OneWay);
        binding.Source(model);
        child.SetBinding(ui::FrameworkElement::WidthProperty(), binding);
        auto before = child.Width();
        model.Width(42);
        std::printf("result binding %g %g %d\n", before, child.Width(),
            !!child.GetBindingExpression(ui::FrameworkElement::WidthProperty()));
        child.ClearValue(ui::FrameworkElement::WidthProperty());
        model.Width(26);
        ui::Style style({ L"Microsoft.UI.Xaml.Controls.Button", winrt::Windows::UI::Xaml::Interop::TypeKind::Metadata });
        style.Setters().Append(ui::Setter(ui::FrameworkElement::WidthProperty(), box_value(29.)));
        child.Style(style);
        auto styled = child.Width();
        child.Width(48);
        child.Height(16);
        border.Padding({ 2, 3, 2, 3 });
        grid.Measure({ 120, 90 });
        grid.Arrange({ 0, 0, 120, 90 });
        auto desired = grid.DesiredSize();
        auto size = child.RenderSize();
        child.ClearValue(ui::FrameworkElement::WidthProperty());
        std::printf("result layout %g %g %g %g %g %g\n", styled, desired.Width, desired.Height, size.Width, size.Height, child.Width());
        auto peer = ui::Automation::Peers::FrameworkElementAutomationPeer::CreatePeerForElement(child);
        auto provider = peer.GetPattern(ui::Automation::Peers::PatternInterface::Invoke);
        std::printf("result peer %d %d %d\n", peer.GetAutomationControlType() == ui::Automation::Peers::AutomationControlType::Button,
            peer.IsEnabled(), !!provider.try_as<ui::Automation::Provider::IInvokeProvider>());
    }

    struct Command : implements<Command, ui::Input::ICommand>
    {
        using Handler = winrt::Windows::Foundation::EventHandler<winrt::Windows::Foundation::IInspectable>;
        bool CanExecute(IInspectable const&) { return active; }
        void Execute(IInspectable const& value) { log += unbox_value<int>(value) == 42 ? 'E' : '!'; }
        event_token CanExecuteChanged(Handler const& handler) { return changed.add(handler); }
        void CanExecuteChanged(event_token const& token) noexcept { changed.remove(token); }
        bool active{ true };
        event<Handler> changed;
        std::string log;
    };

    void compareControls()
    {
        auto outer = make_self<DerivedButton>();
        auto derived = outer.as<ui::Controls::Button>();
        derived.Measure({ 120, 90 });
        derived.Arrange({ 0, 0, 120, 90 });
        auto size = derived.DesiredSize();
        std::printf("result override %d %d %g %g\n", outer->measured, outer->arranged, size.Width, size.Height);

        ui::Controls::NavigationView nav;
        ui::Controls::NavigationViewItem first, second;
        for (auto const& item : { first, second })
        {
            item.MenuItems().Append(ui::Controls::NavigationViewItem{});
            nav.MenuItems().Append(item);
        }
        int count{}, selected{};
        nav.IsPaneOpen(false);
        nav.IsPaneOpen(true);
        auto token = nav.SelectionChanged([&](auto const&, auto const& args)
        {
            ++count;
            selected += args.SelectedItem() == nav.SelectedItem();
        });
        nav.SelectedItem(first);
        nav.SelectedItem(first);
        auto active = first.IsSelected();
        nav.SelectedItem(second);
        nav.SelectionChanged(token);
        ui::Controls::NavigationViewItem leaf;
        nav.MenuItems().Append(leaf);
        nav.SelectedItem(leaf);
        std::printf("result leaf %d %d\n", leaf.IsSelected(), nav.IsPaneOpen());
        std::printf("result selection %d %d %d %d %d\n", count, selected, active, first.IsSelected(), second.IsSelected());

        ui::Controls::Button button;
        auto command = make_self<Command>();
        button.CommandParameter(box_value(42));
        button.Command(command.as<ui::Input::ICommand>());
        auto click = button.Click([&](auto const&, auto const&) { command->log += 'C'; });
        auto peer = ui::Automation::Peers::FrameworkElementAutomationPeer::CreatePeerForElement(button);
        auto invoke = peer.GetPattern(ui::Automation::Peers::PatternInterface::Invoke).as<ui::Automation::Provider::IInvokeProvider>();
        invoke.Invoke();
        command->active = false;
        command->changed(nullptr, nullptr);
        auto disabled = !button.IsEnabled();
        command->active = true;
        command->changed(nullptr, nullptr);
        std::printf("result command %s %d %d\n", command->log.c_str(), disabled, button.IsEnabled());
        button.Click(click);
        button.Command(nullptr);

        ui::Controls::Primitives::ToggleButton toggle;
        int changes{};
        auto checked = toggle.Checked([&](auto const&, auto const&) { ++changes; });
        toggle.IsChecked(true);
        toggle.IsChecked(true);
        toggle.IsChecked(false);
        toggle.Checked(checked);
        std::printf("result toggle %d %d\n", changes, toggle.IsChecked().Value());
    }

    void loadXbf()
    {
        auto view = make_self<LegacyApp::implementation::View>();
        auto projected = view.as<LegacyApp::View>();
        auto property = view->AmountProperty();
        int changes{};
        auto token = view->RegisterPropertyChangedCallback(property, [&](auto const&, auto const&) { ++changes; });
        projected.Amount(73);
        auto amount = unbox_value<int32_t>(view->GetValue(property));
        view->SetValue(property, box_value(84));
        view->UnregisterPropertyChangedCallback(property, token);
        auto child = view->Content().as<ui::Controls::Grid>().Children().GetAt(0).as<ui::Controls::Button>();
        if (view->Action() != child || child.Width() != 72 || amount != 73 || projected.Amount() != 84 || changes != 2)
        {
            throw hresult_error(E_FAIL, L"XBF connection or dependency property mismatch");
        }
        std::puts("xbf Action 72 73 84 2");
        ui::Controls::Button direct, bound;
        direct.Width(72);
        ui::Data::Binding binding;
        binding.Source(direct);
        binding.Path(ui::PropertyPath(L"Width"));
        auto dp = ui::FrameworkElement::WidthProperty();
        bound.SetBinding(dp, binding);
        for (auto const& item : { child, direct, bound })
        {
            item.Height(18);
            item.Measure({ 120, 90 });
            item.Arrange({ 0, 0, 120, 90 });
            if (unbox_value<double>(item.GetValue(dp)) != 72 || item.RenderSize().Width != 72 ||
                item.RenderSize().Height != 18) throw hresult_error(E_FAIL, L"XBF, local and bound sizes disagree");
        }
        auto grid = view->Content().as<ui::Controls::Grid>();
        auto other = grid.Children().GetAt(1).as<ui::Controls::Border>();
        auto ink = grid.Resources().Lookup(box_value(L"Ink")).as<ui::Media::SolidColorBrush>();
        auto templ = child.Template();
        auto access = child.as<ui::Controls::IControlProtected>();
        if (!ink || ink.Color() != winrt::Windows::UI::Color{ 255, 35, 69, 103 } || child.Background() != ink ||
            other.Background() != ink || view->Other() != other || !templ ||
            templ.TargetType().Name != L"Microsoft.UI.Xaml.Controls.Button" || child.ApplyTemplate())
            throw hresult_error(E_FAIL, L"XBF resources or template");
        auto part = access.GetTemplateChild(L"Part").as<ui::Controls::Border>();
        if (!part || part.Background() != ink || child.FindName(L"Part") || view->FindName(L"Part") ||
            part.FindName(L"Part") != part || part.BorderThickness().Top != 1)
            throw hresult_error(E_FAIL, L"XBF template namescope");
        auto newer = ui::Media::SolidColorBrush({ 255, 1, 2, 3 });
        child.Background(newer);
        if (part.Background() != newer) throw hresult_error(E_FAIL, L"TemplateBinding did not update");
        child.Template(nullptr);
        if (access.GetTemplateChild(L"Part") || part.Parent()) throw hresult_error(E_FAIL, L"Retired template part");
        child.Template(templ);
        if (!child.ApplyTemplate()) throw hresult_error(E_FAIL, L"Template did not reapply");
        auto replacement = access.GetTemplateChild(L"Part").as<ui::Controls::Border>();
        if (!replacement || replacement == part || replacement.Background() != newer)
            throw hresult_error(E_FAIL, L"Template instance reuse");
        auto styled = grid.Children().GetAt(2).as<ui::Controls::Button>();
        auto style = grid.Resources().Lookup(box_value(L"Derived")).as<ui::Style>();
        if (styled.Style() != style || !style.IsSealed() || styled.MinWidth() != 0 ||
            styled.HorizontalAlignment() != ui::HorizontalAlignment::Stretch)
            throw hresult_error(E_FAIL, L"XBF style applied before initial layout");
        styled.Measure({ 120, 90 });
        if (!style.BasedOn() ||
            style.Setters().Size() != 3 || style.BasedOn().Setters().Size() != 3 ||
            styled.MinWidth() != 32 || styled.HorizontalAlignment() != ui::HorizontalAlignment::Left ||
            styled.Foreground() != ink || styled.Background() != ink)
            throw hresult_error(E_FAIL, L"Deferred style or BasedOn");
        styled.MinWidth(58);
        styled.ClearValue(ui::FrameworkElement::MinWidthProperty());
        styled.Measure({ 120, 90 });
        auto frame = styled.as<ui::Controls::IControlProtected>().GetTemplateChild(L"Frame").as<ui::Controls::Border>();
        if (styled.MinWidth() != 32 || !frame || frame.Padding().Top != 3 || frame.Background() != ink)
            throw hresult_error(E_FAIL, L"Style restoration or template");
        std::puts("result xbf-style 3 3 32 3");
        std::puts("result xbf-template 35 69 103 1 1");
        std::puts("result xbf-layout 72 18");
    }
}

int wmain(int argc, wchar_t** argv) try
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    if (argc > 2 && std::wstring_view(argv[1]) == L"--phone") return test::verify_phone(argc - 2, argv + 2);
    bool deployed = argc == 2 && std::wstring_view(argv[1]) == L"--deployment";
    test::DeploymentContext deployment(deployed);
    init_apartment(apartment_type::single_threaded);
    if (argc == 2 && !deployed)
    {
        auto module = check_pointer(LoadLibraryW(argv[1]));
        candidate = reinterpret_cast<Factory>(check_pointer(GetProcAddress(module, "DllGetActivationFactory")));
        winrt_activation_handler = activate;
        record(L"WinUI.Candidate.dll");
        compare();
        loadXbf();
        LegacyApp::implementation::View::registered = nullptr;
        compareTree();
        compareControls();
        if (GetModuleHandleW(L"Microsoft.UI.Xaml.dll")) return 3;
        clear_factory_cache();
        winrt_activation_handler = nullptr;
    }
    else
    {
        auto controller = Microsoft::UI::Dispatching::DispatcherQueueController::CreateOnCurrentThread();
        auto manager = ui::Hosting::WindowsXamlManager::InitializeForCurrentThread();
        if (!deployed) record(L"Microsoft.UI.Xaml.dll");
        compare();
        if (!deployed) record(L"Microsoft.UI.Xaml.Controls.dll");
        loadXbf();
        LegacyApp::implementation::View::registered = nullptr;
        compareTree();
        compareControls();
        deployment.verify();
        manager.Close();
        manager = nullptr;
        controller.ShutdownQueue();
        controller = nullptr;
        clear_factory_cache();
    }
    uninit_apartment();
    return 0;
}
catch (hresult_error const& error)
{
    std::printf("error %08X %ls\n", unsigned(error.code()), error.message().c_str());
    return 1;
}
