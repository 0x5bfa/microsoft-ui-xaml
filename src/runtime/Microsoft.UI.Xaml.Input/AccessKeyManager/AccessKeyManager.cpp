// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Input/AccessKeyManager/AccessKeyManager.mux.h"
#include "runtime/Microsoft.UI.Xaml.Input/AccessKeyManager/AccessKeys.h"
#include "runtime/Microsoft.UI.Xaml.Input/AccessKeyDisplayRequestedEventArgs/AccessKeyDisplayRequestedEventArgs.mux.h"
#include "Input.AccessKeyDisplayDismissedEventArgs.mux.g.h"
#include "runtime/Microsoft.UI.Xaml.Input/AccessKeyInvokedEventArgs/AccessKeyInvokedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Input/KeyboardAccelerator/AcceleratorRouting.h"
#include "runtime/Microsoft.UI.Xaml.Media/WindowsXamlManager/WindowsXamlManager.mux.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.mux.h"
#include "runtime/Microsoft.UI.Xaml/XamlRoot/XamlRoot.mux.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    using Manager = Hosting::implementation::WindowsXamlManager;
    using Visual = Xaml::UIElement;
    using Node = Xaml::implementation::UIElement;
    template<class T> using Handler = winrt::Windows::Foundation::TypedEventHandler<Visual, T>;

    struct KeyTips
    {
        weak_ref<Xaml::XamlRoot> owner;
        weak_ref<Visual> scope;
        std::vector<weak_ref<Visual>> visible;
        event<AccessKeyManager::Handler> changed;
        hstring keys;
        bool enabled{ true }, alt{};
        uint64_t revision{};

        void invalidate()
        {
            if (auto root = owner.get())
                if (auto host = get_self<Xaml::implementation::XamlRoot>(root)->host) host->invalidate();
        }

        void dismiss()
        {
            auto last = std::exchange(visible, {});
            for (auto const& weak : last)
            {
                if (auto item = weak.get())
                    Node::node(item).raise<Handler<Input::AccessKeyDisplayDismissedEventArgs>>(
                        L"Microsoft.UI.Xaml.UIElement.AccessKeyDisplayDismissed", item, make<AccessKeyDisplayDismissedEventArgs>());
            }
        }

        void collect(Visual const& item, Visual const& parent, mux::runtime::Visuals& matches)
        {
            if (!item || item.Visibility() != Visibility::Visible || !Node::node(item).enabled()) return;
            auto key = item.AccessKey();
            auto group = item.AccessKeyScopeOwner().try_as<Visual>();
            if (!group) group = parent;
            if (group == scope.get() && !key.empty() && key.size() >= keys.size() &&
                (keys.empty() || CompareStringOrdinal(key.c_str(), int(keys.size()), keys.c_str(), int(keys.size()), TRUE) == CSTR_EQUAL))
                matches.push_back(item);
            auto next = item.IsAccessKeyScope() ? item : parent;
            for (auto const& child : Node::node(item).children()) collect(child, next, matches);
        }

        mux::runtime::Visuals candidates()
        {
            mux::runtime::Visuals matches;
            if (auto root = owner.get())
            {
                auto host = get_self<Xaml::implementation::XamlRoot>(root)->host;
                if (host && !host->overlays.empty()) collect(host->overlays.back().presenter, nullptr, matches);
                else collect(root.Content(), nullptr, matches);
            }
            return matches;
        }

        void show()
        {
            auto version = ++revision;
            dismiss();
            if (version != revision) return;
            invalidate();
            if (!enabled) return;
            for (auto const& item : candidates())
            {
                if (version != revision) break;
                visible.emplace_back(item);
                Node::node(item).raise<Handler<Input::AccessKeyDisplayRequestedEventArgs>>(
                    L"Microsoft.UI.Xaml.UIElement.AccessKeyDisplayRequested", item, make<AccessKeyDisplayRequestedEventArgs>(keys));
            }
        }

        bool input(wchar_t character)
        {
            keys = keys + hstring(std::wstring_view(&character, 1));
            auto matches = candidates();
            if (matches.empty())
            {
                keys = {};
                show();
                return false;
            }
            for (auto const& item : matches)
            {
                if (item.AccessKey().size() != keys.size()) continue;
                auto version = revision;
                auto args = make<AccessKeyInvokedEventArgs>();
                Node::node(item).raise<Handler<Input::AccessKeyInvokedEventArgs>>(
                    L"Microsoft.UI.Xaml.UIElement.AccessKeyInvoked", item, args);
                if (!args.Handled() && !mux::runtime::accelerators::invoke_automation(item))
                    item.Focus(Xaml::FocusState::Keyboard);
                if (version != revision) return true;
                keys = {};
                auto root = owner.get();
                auto host = root ? get_self<Xaml::implementation::XamlRoot>(root)->host : nullptr;
                if (host && !host->overlays.empty()) scope = {};
                else if (item.IsAccessKeyScope() && !item.ExitDisplayModeOnAccessKeyInvoked()) scope = item;
                else
                {
                    AccessKeyManager::ExitDisplayMode();
                    return true;
                }
                show();
                return true;
            }
            show();
            return true;
        }
    };

    static std::shared_ptr<KeyTips> tips()
    {
        auto& current = Manager::current().keyTips;
        if (!current) current = std::make_shared<KeyTips>();
        return current;
    }

    bool AccessKeyManager::IsDisplayModeEnabled() { return Manager::GetForCurrentThread() && !!tips()->owner.get(); }
    bool AccessKeyManager::AreKeyTipsEnabled() { return tips()->enabled; }
    void AccessKeyManager::AreKeyTipsEnabled(bool value)
    {
        auto state = tips();
        if (std::exchange(state->enabled, value) != value && state->owner.get()) state->show();
    }

    event_token AccessKeyManager::IsDisplayModeEnabledChanged(Handler const& value) { return tips()->changed.add(value); }
    void AccessKeyManager::IsDisplayModeEnabledChanged(event_token const& token) noexcept
    {
        if (Manager::GetForCurrentThread()) tips()->changed.remove(token);
    }

    void AccessKeyManager::ExitDisplayMode()
    {
        if (!IsDisplayModeEnabled()) return;
        auto state = tips();
        state->invalidate();
        state->owner = {};
        state->scope = {};
        state->keys = {};
        ++state->revision;
        state->dismiss();
        if (!state->owner.get()) state->changed(nullptr, nullptr);
    }

    void AccessKeyManager::EnterDisplayMode(Xaml::XamlRoot const& root)
    {
        if (!root) throw hresult_invalid_argument();
        auto state = tips();
        if (state->owner.get() == root) return;
        ExitDisplayMode();
        state->owner = root;
        state->changed(nullptr, nullptr);
        if (state->owner.get() == root) state->show();
    }
}

namespace mux::runtime::access
{
    using namespace winrt;
    namespace impl = xaml::Input::implementation;
    using Manager = impl::AccessKeyManager;
    using Placement = xaml::Input::KeyTipPlacementMode;

    void close(xaml::XamlRoot const& root)
    {
        if (Manager::IsDisplayModeEnabled() && impl::tips()->owner.get() == root) Manager::ExitDisplayMode();
    }

    bool key(xaml::XamlRoot const& root, Key value, bool down, Modifiers mods)
    {
        if (!impl::Manager::GetForCurrentThread()) return false;
        auto state = impl::tips();
        bool displayed = state->owner.get() == root;
        if (value == Key::Menu || value == Key::LeftMenu || value == Key::RightMenu)
        {
            if (down) state->alt = true;
            else if (std::exchange(state->alt, false))
            {
                if (displayed) Manager::ExitDisplayMode();
                else Manager::EnterDisplayMode(root);
            }
            return true;
        }
        if (!down) return false;
        state->alt = false;
        if (displayed && value == Key::Escape)
        {
            if (!state->keys.empty()) { state->keys = {}; state->show(); }
            else if (state->scope.get()) { state->scope = {}; state->show(); }
            else Manager::ExitDisplayMode();
            return true;
        }
        if ((mods & Modifiers::Control) != Modifiers::None) return false;
        if ((value < Key::A || value > Key::Z) && (value < Key::Number0 || value > Key::Number9)) return false;
        if (!displayed)
        {
            if ((mods & Modifiers::Menu) == Modifiers::None) return false;
            Manager::EnterDisplayMode(root);
        }
        auto handled = state->input(wchar_t(value));
        if (!handled && !displayed) Manager::ExitDisplayMode();
        return handled;
    }

    void draw(xaml::XamlRoot const& root, Surface& frame)
    {
        if (!Manager::IsDisplayModeEnabled()) return;
        auto state = impl::tips();
        if (!state->enabled || state->owner.get() != root) return;
        auto snapshot = state->visible;
        for (auto const& weak : snapshot)
        {
            auto item = weak.get();
            if (!item || item.XamlRoot() != root || item.KeyTipPlacementMode() == Placement::Hidden) continue;
            auto target = item.KeyTipTarget().try_as<Visual>();
            if (!target || target.XamlRoot() != root) target = item;
            auto size = target.RenderSize();
            auto rect = target.TransformToVisual(nullptr).TransformBounds({ 0, 0, size.Width, size.Height });
            xaml::Controls::TextBlock label;
            label.Text(item.AccessKey());
            label.FontSize(12);
            label.Foreground(xaml::Media::SolidColorBrush({ 255, 255, 255, 255 }));
            xaml::Controls::Border badge;
            badge.Child(label);
            badge.Background(xaml::Media::SolidColorBrush({ 255, 30, 30, 30 }));
            badge.CornerRadius({ 3, 3, 3, 3 });
            badge.Padding({ 5, 2, 5, 2 });
            badge.Measure(root.Size());
            auto box = badge.DesiredSize();
            auto x = rect.X + (rect.Width - box.Width) * .5f;
            auto y = rect.Y + (rect.Height - box.Height) * .5f;
            switch (item.KeyTipPlacementMode())
            {
            case Placement::Top: y = rect.Y - box.Height; break;
            case Placement::Left: x = rect.X - box.Width; break;
            case Placement::Right: x = rect.X + rect.Width; break;
            case Placement::Center: break;
            default: y = rect.Y + rect.Height - box.Height * .5f; break;
            }
            x = std::clamp(x + float(item.KeyTipHorizontalOffset()), 0.f, std::max(0.f, root.Size().Width - box.Width));
            y = std::clamp(y + float(item.KeyTipVerticalOffset()), 0.f, std::max(0.f, root.Size().Height - box.Height));
            badge.Arrange({ x, y, box.Width, box.Height });
            impl::Node::node(badge).draw(frame, 1);
        }
    }
}
