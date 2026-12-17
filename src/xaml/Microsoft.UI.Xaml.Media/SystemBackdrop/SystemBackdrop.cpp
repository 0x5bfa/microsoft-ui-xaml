// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Media/SystemBackdrop/SystemBackdrop.h"

#include <winrt/Windows.UI.ViewManagement.h>

namespace winrt::Microsoft::UI::Xaml::Media::implementation
{
    namespace materials = UI::Composition::SystemBackdrops;

    struct SystemBackdrop::Connection : std::enable_shared_from_this<Connection>
    {
        using Element = Xaml::FrameworkElement;
        using Accessibility = winrt::Windows::UI::ViewManagement::AccessibilitySettings;
        using Listener = UI::Input::InputActivationListener;

        weak_ref<Media::SystemBackdrop> owner;
        weak_ref<Target> target;
        weak_ref<Root> root;
        weak_ref<Element> themeSource;
        Configuration config;
        Controller controller{ nullptr };
        Listener listener{ nullptr };
        Accessibility accessibility;
        Root::Changed_revoker rootChanged;
        Element::ActualThemeChanged_revoker themeChanged;
        Accessibility::HighContrastChanged_revoker contrastChanged;
        Listener::InputActivationChanged_revoker activationChanged;
        bool connected{ true };

        void notify()
        {
            if (!connected) return;
            auto backdrop = owner.get();
            auto current = target.get();
            if (backdrop && current)
                backdrop.as<Media::ISystemBackdropOverrides>().OnDefaultSystemBackdropConfigurationChanged(current, root.get());
        }

        void theme(Element const& source)
        {
            if (!connected || source != themeSource.get()) return;
            auto value = materials::SystemBackdropTheme(source.ActualTheme());
            if (value == config.Theme()) return;
            config.Theme(value);
            notify();
        }

        void contrast()
        {
            if (!connected || !themeSource.get()) return;
            bool value = accessibility.HighContrast();
            if (value == config.IsHighContrast()) return;
            config.IsHighContrast(value);
            notify();
        }

        void activation()
        {
            if (!connected) return;
            bool value = listener.State() == UI::Input::InputActivationState::Activated;
            if (value == config.IsInputActive()) return;
            config.IsInputActive(value);
            notify();
        }

        void bind_theme(Element const& source, bool initial)
        {
            if (!connected || (!initial && source == themeSource.get())) return;
            themeChanged.revoke();
            contrastChanged.revoke();
            themeSource = source;
            if (!source) return;

            auto weak = weak_from_this();
            themeChanged = source.ActualThemeChanged(auto_revoke, [weak](auto const& sender, auto const&)
            {
                if (auto self = weak.lock()) self->theme(sender);
            });
            auto queue = source.DispatcherQueue();
            contrastChanged = accessibility.HighContrastChanged(auto_revoke, [queue, weak](auto const&, auto const&)
            {
                auto invoke = [weak] { if (auto self = weak.lock()) self->contrast(); };
                if (queue && !queue.HasThreadAccess()) queue.TryEnqueue(invoke);
                else invoke();
            });

            auto theme = materials::SystemBackdropTheme(source.ActualTheme());
            bool highContrast = accessibility.HighContrast();
            bool changed = config.Theme() != theme || config.IsHighContrast() != highContrast;
            config.Theme(theme);
            config.IsHighContrast(highContrast);
            if (changed && !initial) notify();
        }

        void connect(SystemBackdrop& backdrop, Target const& value, Root const& xamlRoot)
        {
            owner = backdrop.get_strong().as<Media::SystemBackdrop>();
            target = value;
            root = xamlRoot;
            auto weak = weak_from_this();
            if (auto popup = value.try_as<Controls::Primitives::Popup>())
                bind_theme(popup.as<Element>(), true);
            else if (xamlRoot)
            {
                bind_theme(xamlRoot.Content().try_as<Element>(), true);
                rootChanged = xamlRoot.Changed(auto_revoke, [weak](Root const& sender, auto const&)
                {
                    if (auto self = weak.lock()) self->bind_theme(sender.Content().try_as<Element>(), false);
                });
            }
            if (auto island = xamlRoot ? xamlRoot.ContentIsland() : nullptr)
            {
                listener = Listener::GetForIsland(island);
                config.IsInputActive(listener.State() == UI::Input::InputActivationState::Activated);
                activationChanged = listener.InputActivationChanged(auto_revoke, [weak](auto const&, auto const&)
                {
                    if (auto self = weak.lock()) self->activation();
                });
            }
            // AddSystemBackdropTarget may synchronously replace the target's
            // backdrop. Keep the controller alive until the call returns.
            if (!connected) return;
            auto created = backdrop.create_controller();
            if (!created) return;
            if (!connected)
            {
                created.Close();
                return;
            }
            controller = created;
            created.AddSystemBackdropTarget(value);
            if (connected) created.SetSystemBackdropConfiguration(config);
        }

        void disconnect() noexcept
        {
            if (!std::exchange(connected, false)) return;
            rootChanged.revoke();
            themeChanged.revoke();
            contrastChanged.revoke();
            activationChanged.revoke();
            if (auto previous = std::exchange(controller, nullptr))
            {
                try
                {
                    if (auto current = target.get()) previous.RemoveSystemBackdropTarget(current);
                    else previous.RemoveAllSystemBackdropTargets();
                }
                catch (hresult_error const&) {}
                try { previous.Close(); } catch (hresult_error const&) {}
            }
        }

        ~Connection() { disconnect(); }
    };

    SystemBackdrop::~SystemBackdrop()
    {
        for (auto& entry : std::exchange(connections, {})) entry->disconnect();
    }

    std::shared_ptr<SystemBackdrop::Connection> SystemBackdrop::find(Target const& target)
    {
        tracking.check_thread();
        if (!target) throw hresult_invalid_argument();
        for (auto const& entry : connections)
            if (entry->target.get() == target) return entry;
        return {};
    }

    SystemBackdrop::Configuration SystemBackdrop::GetDefaultSystemBackdropConfiguration(Target const& target, Root const&)
    {
        auto entry = find(target);
        return entry ? entry->config : nullptr;
    }

    void SystemBackdrop::OnTargetConnected(Target const& target, Root const& root)
    {
        if (find(target)) throw hresult_illegal_method_call();
        auto entry = std::make_shared<Connection>();
        connections.push_back(entry);
        try { entry->connect(*this, target, root); }
        catch (...)
        {
            remove(entry);
            throw;
        }
    }

    void SystemBackdrop::remove(std::shared_ptr<Connection> const& entry)
    {
        std::erase(connections, entry);
        entry->disconnect();
    }

    void SystemBackdrop::OnTargetDisconnected(Target const& target)
    {
        if (auto entry = find(target)) remove(entry);
    }

    void SystemBackdrop::update_kind(materials::MicaKind kind)
    {
        auto snapshot = connections;
        for (auto const& entry : snapshot)
            if (auto current = entry->controller) current.as<materials::MicaController>().Kind(kind);
    }

    void SystemBackdrop::OnDefaultSystemBackdropConfigurationChanged(Target const&, Root const&) {}

    SystemBackdrop::Controller SystemBackdrop::create_controller() { return nullptr; }
}
