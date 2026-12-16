// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/DependencyObject/DependencyObject.h"
#include "runtime/Microsoft.UI.Xaml.Media/SolidColorBrush/BrushResource.h"

#include <cstdio>
#include <thread>

extern "C" HRESULT __stdcall DllGetActivationFactory(HSTRING, ::IActivationFactory**) noexcept;

namespace
{
    namespace xaml = winrt::Microsoft::UI::Xaml;
    namespace controls = xaml::Controls;
    namespace media = xaml::Media;
    using Object = winrt::Windows::Foundation::IInspectable;
    using Unknown = winrt::Windows::Foundation::IUnknown;

    void require(bool condition, int line)
    {
        if (!condition)
        {
            std::fprintf(stderr, "Check failed at CandidateTests.cpp:%d\n", line);
            throw winrt::hresult_error(E_FAIL);
        }
    }

#define CHECK(expression) require(!!(expression), __LINE__)

    template<typename F> void invalid(F operation)
    {
        try { operation(); }
        catch (winrt::hresult_invalid_argument const&) { return; }
        CHECK(false);
    }

    void values()
    {
        using Comparer = xaml::Data::CollectionViewComparer;
        Comparer comparer = [](Object const& x, Object const& y)
        {
            return winrt::unbox_value<int32_t>(x) - winrt::unbox_value<int32_t>(y);
        };
        auto restored = mux::runtime::read<Comparer>(mux::runtime::box(comparer));
        CHECK(restored(winrt::box_value(5), winrt::box_value(2)) == 3);
        CHECK(!mux::runtime::box(Comparer{ nullptr }));
        CHECK(!mux::runtime::read<Comparer>(nullptr));
        controls::Button button;
        controls::NavigationView nav;
        auto id = controls::Button::FlyoutProperty();
        CHECK(id == controls::Button::FlyoutProperty());
        CHECK(!button.Flyout() && !button.GetValue(id));
        CHECK(button.ReadLocalValue(id) == xaml::DependencyProperty::UnsetValue());
        int calls{};
        auto token = button.RegisterPropertyChangedCallback(id, [&](auto const& sender, auto const& property)
        {
            CHECK(sender == button && property == id);
            ++calls;
        });
        button.Flyout(nullptr);
        CHECK(!button.ReadLocalValue(id) && !calls);
        controls::Flyout flyout;
        button.SetValue(id, flyout);
        CHECK(button.Flyout() == flyout && calls == 1);
        button.Flyout(flyout);
        CHECK(button.GetValue(id) == flyout && calls == 1);
        invalid([&] { button.SetValue(id, nav); });
        CHECK(button.Flyout() == flyout && calls == 1);
        button.ClearValue(id);
        CHECK(!button.Flyout() && calls == 2);
        button.ClearValue(id);
        button.UnregisterPropertyChangedCallback(id, token);
        button.Flyout(flyout);
        CHECK(calls == 2);
        CHECK(button.GetAnimationBaseValue(id) == flyout);

        auto length = controls::NavigationView::OpenPaneLengthProperty();
        CHECK(nav.OpenPaneLength() == 320);
        nav.SetValue(length, winrt::box_value(-3.0));
        CHECK(nav.OpenPaneLength() == 0);
        nav.OpenPaneLength(4.5);
        CHECK(winrt::unbox_value<double>(nav.ReadLocalValue(length)) == 4.5);
        nav.ClearValue(length);
        CHECK(nav.OpenPaneLength() == 320);
        invalid([&] { nav.SetValue(length, nullptr); });
        invalid([&] { nav.SetValue(id, flyout); });
        invalid([&] { nav.SetValue(xaml::FrameworkElement::ActualWidthProperty(), winrt::box_value(4.0)); });
        controls::Control::SetIsTemplateFocusTarget(nav, true);
        CHECK(controls::Control::GetIsTemplateFocusTarget(nav));
        CHECK(winrt::unbox_value<bool>(nav.GetValue(controls::Control::IsTemplateFocusTargetProperty())));

        int64_t first{}, second{};
        first = button.RegisterPropertyChangedCallback(id, [&](auto const& sender, auto const& property)
        {
            sender.UnregisterPropertyChangedCallback(property, first);
            sender.UnregisterPropertyChangedCallback(property, second);
            ++calls;
            sender.ClearValue(property);
        });
        second = button.RegisterPropertyChangedCallback(id, [](auto&&...) { CHECK(false); });
        button.Flyout(nullptr);
        CHECK(calls == 3 && !button.Flyout());
    }

    // Ported from the AppBarButtonIntegrationTests property and command cases.
    void appbar_button_properties()
    {
        namespace input = xaml::Input;
        namespace system = winrt::Windows::System;
        using Automation = xaml::Automation::AutomationProperties;
        using ToolTips = controls::ToolTipService;

        auto shortcut = [](system::VirtualKey key, system::VirtualKeyModifiers modifiers)
        {
            input::KeyboardAccelerator accelerator;
            accelerator.Key(key);
            accelerator.Modifiers(modifiers);
            return accelerator;
        };

        controls::AppBarButton button;
        CHECK(button.Label().empty());
        button.Label(L"label");
        CHECK(button.Label() == L"label");
        CHECK(!button.Icon());
        for (auto const& icon : { controls::SymbolIcon().as<controls::IconElement>(),
                                  controls::FontIcon().as<controls::IconElement>(),
                                  controls::PathIcon().as<controls::IconElement>(),
                                  controls::BitmapIcon().as<controls::IconElement>() })
        {
            button.Icon(icon);
            CHECK(button.Icon() == icon);
        }

        auto ctrlA = shortcut(system::VirtualKey::A, system::VirtualKeyModifiers::Control);
        button.KeyboardAccelerators().Append(ctrlA);
        CHECK(button.KeyboardAcceleratorTextOverride() == L"Ctrl+A");
        controls::AppBarButton customShortcut;
        customShortcut.KeyboardAcceleratorTextOverride(L"Custom keyboard accelerator text");
        customShortcut.KeyboardAccelerators().Append(shortcut(system::VirtualKey::A, system::VirtualKeyModifiers::Control));
        CHECK(customShortcut.KeyboardAcceleratorTextOverride() == L"Custom keyboard accelerator text");

        input::XamlUICommand command;
        controls::SymbolIconSource iconSource;
        iconSource.Symbol(controls::Symbol::Favorite);
        command.Label(L"Label");
        command.IconSource(iconSource);
        command.KeyboardAccelerators().Append(shortcut(system::VirtualKey::F, system::VirtualKeyModifiers::Control));
        command.AccessKey(L"F");
        command.Description(L"Description");

        controls::AppBarButton bound;
        bound.Command(command);
        CHECK(bound.Label() == L"Label");
        auto boundIcon = bound.Icon().try_as<controls::IconSourceElement>();
        CHECK(boundIcon);
        auto boundSource = boundIcon.IconSource().try_as<controls::SymbolIconSource>();
        CHECK(boundSource && boundSource.Symbol() == controls::Symbol::Favorite);
        auto shortcuts = bound.KeyboardAccelerators();
        CHECK(shortcuts.Size() == 1);
        CHECK(shortcuts.GetAt(0).Key() == system::VirtualKey::F);
        CHECK(shortcuts.GetAt(0).Modifiers() == system::VirtualKeyModifiers::Control);
        CHECK(bound.AccessKey() == L"F");
        CHECK(Automation::GetHelpText(bound) == L"Description");
        CHECK(winrt::unbox_value_or<winrt::hstring>(ToolTips::GetToolTip(bound), {}) == L"Description");
        bound.Command(nullptr);
        CHECK(bound.Label().empty() && !bound.Icon());
        CHECK(bound.KeyboardAccelerators().Size() == 0 && bound.AccessKey().empty());
        CHECK(Automation::GetHelpText(bound).empty() && !ToolTips::GetToolTip(bound));

        controls::AppBarButton local;
        controls::SymbolIcon localIcon;
        localIcon.Symbol(controls::Symbol::OpenFile);
        auto localShortcut = shortcut(system::VirtualKey::A, system::VirtualKeyModifiers::Menu);
        local.Label(L"Control label");
        local.Icon(localIcon);
        local.KeyboardAccelerators().Append(localShortcut);
        local.AccessKey(L"A");
        Automation::SetHelpText(local, L"Control help text");
        ToolTips::SetToolTip(local, winrt::box_value(L"Control tool tip text"));
        local.Command(command);
        CHECK(local.Label() == L"Control label" && local.Icon() == localIcon);
        CHECK(local.KeyboardAccelerators().Size() == 1 && local.KeyboardAccelerators().GetAt(0) == localShortcut);
        CHECK(local.AccessKey() == L"A" && Automation::GetHelpText(local) == L"Control help text");
        CHECK(winrt::unbox_value_or<winrt::hstring>(ToolTips::GetToolTip(local), {}) == L"Control tool tip text");
    }

    struct Outer : winrt::implements<Outer, winrt::Windows::Foundation::IStringable, winrt::composing>
    {
        winrt::hstring ToString() { return L"Derived"; }
        void compose(controls::IButtonFactory const& factory)
        {
            Object self = *this;
            auto button = factory.CreateInstance(self, m_inner);
            CHECK(button.as<Unknown>() == self.as<Unknown>());
            CHECK(m_inner.as<Unknown>() != self.as<Unknown>());
            button.Content(winrt::box_value(73));
            CHECK(winrt::unbox_value<int>(button.Content()) == 73);

            controls::Button child;
            auto weak = winrt::make_weak(child);
            button.Content(child);
            child = nullptr;
            mux::runtime::collect_cycles();
            CHECK(weak.get() && button.Content() == weak.get());
            button.Content(nullptr);
            CHECK(!weak.get());
        }
    };

    void factories()
    {
        winrt::hstring name{ winrt::name_of<controls::Button>() };
        winrt::com_ptr<::IActivationFactory> activation;
        winrt::check_hresult(DllGetActivationFactory(static_cast<HSTRING>(winrt::get_abi(name)), activation.put()));
        auto factory = activation.as<controls::IButtonFactory>();
        Object inner;
        auto button = factory.CreateInstance(nullptr, inner);
        CHECK(winrt::get_class_name(button) == name);
        CHECK(button.as<Unknown>() == button.as<controls::IContentControl>().as<Unknown>());
        CHECK(button.as<::ITrackerOwner>() == button.as<xaml::IDependencyObject>().as<::ITrackerOwner>());
        auto outer = winrt::make_self<Outer>();
        outer->compose(factory);
        activation = nullptr;
        CHECK(DllGetActivationFactory(nullptr, activation.put()) == CLASS_E_CLASSNOTAVAILABLE);
    }

    void ownership()
    {
        controls::Button child;
        controls::NavigationView parent;
        controls::ContentControl other;
        auto weak = winrt::make_weak(child);
        auto identity = winrt::get_abi(child.as<Unknown>());
        parent.Content(child);
        other.Content(child);
        child = nullptr;
        mux::runtime::collect_cycles();
        CHECK(winrt::get_abi(weak.get().as<Unknown>()) == identity);
        parent.Content(nullptr);
        CHECK(other.Content() == weak.get());
        other.Content(nullptr);
        CHECK(!weak.get());

        controls::Button a, b;
        auto left = winrt::make_weak(a);
        auto right = winrt::make_weak(b);
        a.Content(b);
        b.Content(a);
        b = nullptr;
        mux::runtime::collect_cycles();
        CHECK(right.get());
        a = nullptr;
        mux::runtime::collect_cycles();
        CHECK(!left.get() && !right.get());
    }

    void brushes()
    {
        using Resource = mux::runtime::BrushResource;
        Resource::Color red{ 255, 220, 0, 0 };
        Resource::Color blue{ 255, 0, 0, 220 };
        media::SolidColorBrush direct(red);
        CHECK(direct.Color() == red && direct.Opacity() == 1.0);
        auto transparent = Resource::transparent();
        CHECK(!transparent.published() && !transparent.color().A);
        auto first = transparent.publish();
        CHECK(first == transparent.publish());
        first.SetValue(media::SolidColorBrush::ColorProperty(), winrt::box_value(red));
        first.Opacity(0.7);
        auto copy = transparent.clone();
        CHECK(!copy.published() && copy.color() == red);
        auto second = copy.publish();
        CHECK(first != second && second.Opacity() == 0.7);
        second.Color(blue);
        CHECK(transparent.color() == red && copy.color() == blue);
        auto old = winrt::make_weak(first);
        first = nullptr;
        CHECK(!old.get() && !transparent.published());
        auto again = transparent.publish();
        CHECK(again.Color() == red && again.Opacity() == 0.7 && !old.get());

        int called{};
        auto token = again.RegisterPropertyChangedCallback(media::SolidColorBrush::ColorProperty(),
            [&](auto&&...) { ++called; });
        auto stable = winrt::make_weak(again);
        again = nullptr;
        auto same = transparent.publish();
        CHECK(stable.get() == same);
        same.Color(blue);
        CHECK(called == 1);
        same.UnregisterPropertyChangedCallback(media::SolidColorBrush::ColorProperty(), token);
    }

    struct Probe : xaml::implementation::DependencyObject
    {
        explicit Probe(DWORD& result) : destroyed(result) {}
        ~Probe() override { destroyed = GetCurrentThreadId(); }
        DWORD& destroyed;
    };

    struct Args : mux::runtime::Tracked<Args, winrt::implements<Args, winrt::Windows::Foundation::IStringable,
        ::IReferenceTracker, ::ITrackerOwner, ::IWeakReferenceSource>>
    {
        mux::runtime::tracker_ref<Object> item{ tracking };
        winrt::hstring ToString() { return L"Args"; }
    };

    void tracker()
    {
        auto args = winrt::make_self<Args>();
        controls::Button child;
        auto weakChild = winrt::make_weak(child);
        args->item.set(child);
        child = nullptr;
        mux::runtime::collect_cycles();
        CHECK(weakChild.get() == args->item.get());
        args->item.set(nullptr);
        CHECK(!weakChild.get());

        auto weak = args->get_weak();
        auto projected = winrt::make_weak(args.as<winrt::Windows::Foundation::IStringable>());
        winrt::com_ptr<::IReferenceTrackerManager> manager;
        winrt::check_hresult(args->GetReferenceTrackerManager(manager.put()));
        winrt::check_hresult(args->ConnectFromTrackerSource());
        winrt::check_hresult(args->AddRefFromTrackerSource());
        winrt::check_hresult(manager->ReferenceTrackingStarted());
        winrt::check_hresult(args->DisconnectFromTrackerSource());
        CHECK(!weak.get() && !projected.get());
        winrt::check_hresult(manager->FindTrackerTargetsCompleted(false));
        winrt::check_hresult(manager->ReferenceTrackingCompleted());
        winrt::check_hresult(args->ConnectFromTrackerSource());
        CHECK(weak.get() && projected.get());
        winrt::check_hresult(args->ReleaseFromTrackerSource());
        winrt::check_hresult(args->DisconnectFromTrackerSource());

        // A native parent keeps the child visible even when the CLR drops
        // the child's last tracker source during a graph walk.
        auto parent = winrt::make_self<Args>();
        parent->item.set(args.as<Object>());
        winrt::check_hresult(args->ConnectFromTrackerSource());
        winrt::check_hresult(args->AddRefFromTrackerSource());
        winrt::check_hresult(manager->ReferenceTrackingStarted());
        winrt::check_hresult(args->DisconnectFromTrackerSource());
        CHECK(weak.get() && projected.get() && parent->item.get() == args.as<Object>());
        winrt::check_hresult(manager->FindTrackerTargetsCompleted(false));
        winrt::check_hresult(manager->ReferenceTrackingCompleted());
        winrt::check_hresult(args->ReleaseFromTrackerSource());
        parent->item.set(nullptr);

        ::TrackerHandle h{};
        winrt::check_hresult(args->CreateTrackerHandle(&h));
        auto other = winrt::make_self<Args>();
        CHECK(other->SetTrackerValue(h, nullptr) == E_INVALIDARG);
        winrt::check_hresult(args->DeleteTrackerHandle(h));
        CHECK(args->DeleteTrackerHandle(h) == E_INVALIDARG);
        args = nullptr;
        CHECK(!weak.get() && !projected.get());
    }

    namespace dispatch = winrt::Microsoft::UI::Dispatching;
    struct RefusedQueue : winrt::implements<RefusedQueue, dispatch::IDispatcherQueue, dispatch::IDispatcherQueue2>
    {
        std::atomic<unsigned> refused{};
        bool HasThreadAccess() { return true; }
        dispatch::DispatcherQueueTimer CreateTimer() { return nullptr; }
        bool TryEnqueue(dispatch::DispatcherQueueHandler const&) { ++refused; return false; }
        bool TryEnqueue(dispatch::DispatcherQueuePriority, dispatch::DispatcherQueueHandler const&) { ++refused; return false; }
        template<class T> winrt::event_token ShutdownStarting(T const&) noexcept { return {}; }
        template<class T> winrt::event_token ShutdownCompleted(T const&) noexcept { return {}; }
    };

    void rejected()
    {
        std::thread([] {
            winrt::init_apartment(winrt::apartment_type::single_threaded);
            {
                auto queue = winrt::make_self<RefusedQueue>();
                mux::runtime::attach_dispatcher(queue.as<dispatch::DispatcherQueue>());
                DWORD destroyed{};
                auto value = winrt::make_self<Probe>(destroyed);
                auto weak = value->get_weak();
                std::thread([hold = std::move(value)]() mutable { hold = nullptr; }).join();
                CHECK(!weak.get() && !destroyed && queue->refused == 1);
                mux::runtime::shutdown_thread();
                CHECK(destroyed == GetCurrentThreadId());
                mux::runtime::shutdown_thread();
            }
            winrt::uninit_apartment();
        }).join();
    }

    void deferred()
    {
        DWORD destroyed{};
        auto value = winrt::make_self<Probe>(destroyed);
        auto weak = value->get_weak();
        auto projected = winrt::make_weak(value.as<xaml::DependencyObject>());
        std::thread([hold = std::move(value)]() mutable { hold = nullptr; }).join();
        CHECK(!projected.get() && !weak.get());
        CHECK(!destroyed);
        mux::runtime::drain_releases();
        CHECK(destroyed == GetCurrentThreadId());
        CHECK(!projected.get() && !weak.get());
    }
}

int main(int argc, char** argv)
{
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    winrt::init_apartment(winrt::apartment_type::single_threaded);
    try
    {
        if (argc > 2) return 2;
        std::string_view group = argc == 2 ? argv[1] : "all";
        bool ran{};
        auto run = [&](char const* name, auto test)
        {
            if (group == "all" || group == name)
            {
                test();
                std::printf("%s passed\n", name);
                ran = true;
            }
        };
        run("values", values);
        run("appbar-button-properties", appbar_button_properties);
        run("factories", factories);
        run("ownership", ownership);
        run("brushes", brushes);
        run("tracker", tracker);
        run("deferred", [] { deferred(); rejected(); });
        if (!ran) return 2;
        mux::runtime::shutdown_thread();
        mux::runtime::release_identifiers();
        winrt::uninit_apartment();
        return 0;
    }
    catch (winrt::hresult_error const& error)
    {
        std::fprintf(stderr, "HRESULT %08X: %ls\n", static_cast<unsigned>(error.code()), error.message().c_str());
        return 1;
    }
}
