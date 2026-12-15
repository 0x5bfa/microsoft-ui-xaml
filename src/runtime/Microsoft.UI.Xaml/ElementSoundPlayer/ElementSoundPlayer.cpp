// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/ElementSoundPlayer/ElementSoundPlayer.mux.h"
#include "InteractionAudio.h"
#include "runtime/Microsoft.UI.Xaml.Media/WindowsXamlManager/WindowsXamlManager.mux.h"
#include "runtime/Microsoft.UI.Xaml.Documents/TextElement/TextElement.mux.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.mux.h"
#include <winrt/Windows.System.Profile.h>

namespace winrt::Microsoft::UI::Xaml::implementation
{
    namespace
    {
        using Manager = Hosting::implementation::WindowsXamlManager;
        using Kind = ElementSoundKind;
        using Mode = ElementSoundMode;
        using Flyout = Controls::Primitives::FlyoutBase;

        int priority(Kind kind)
        {
            switch (kind)
            {
            case Kind::Focus: return 0;
            case Kind::Invoke: return 1;
            case Kind::Show:
            case Kind::Hide: return 2;
            case Kind::MovePrevious:
            case Kind::MoveNext: return 3;
            case Kind::GoBack: return 4;
            default: throw hresult_invalid_argument();
            }
        }

        bool xbox()
        {
            static const bool result = winrt::Windows::System::Profile::AnalyticsInfo::VersionInfo().DeviceFamily() == L"Windows.Xbox";
            return result;
        }

        struct Player
        {
            ElementSoundPlayerState state{};
            ElementSpatialAudioMode spatial{};
            double volume{ 1. };
            std::shared_ptr<sound::Session> session;
            std::optional<sound::Cue> pending;

            bool enabled() const
            {
                return volume > 0 && (state == ElementSoundPlayerState::On ||
                    (state == ElementSoundPlayerState::Auto && xbox()));
            }

            bool positional() const
            {
                return spatial == ElementSpatialAudioMode::On ||
                    (spatial == ElementSpatialAudioMode::Auto && xbox());
            }

            void update()
            {
                if (!enabled())
                {
                    pending.reset();
                    sound::close(session);
                }
                else if (!session) session = sound::create(positional());
            }

            void play(sound::Cue cue)
            {
                update();
                if (!session) return;
                cue.volume = volume;
                sound::play(session, cue);
            }
            ~Player() { sound::close(session); }
        };

        std::shared_ptr<Player> current()
        {
            auto manager = Manager::GetForCurrentThread();
            if (!manager) throw hresult_error(E_UNEXPECTED);
            static thread_local std::weak_ptr<Player> player;
            if (auto instance = player.lock()) return instance;
            auto instance = std::make_shared<Player>();
            // Retain only for this manager's lifetime, even on an apartment
            // that initializes XAML again after dispatcher shutdown.
            manager.XamlShutdownCompletedOnThread([instance](auto const&, auto const&)
            {
                instance->pending.reset();
                sound::close(instance->session);
                player.reset();
            });
            player = instance;
            return instance;
        }

        Xaml::UIElement visual(Xaml::DependencyObject const& target)
        {
            if (auto element = target.try_as<Xaml::UIElement>()) return element;
            if (auto link = target.try_as<Documents::TextElement>())
                return get_self<Documents::implementation::TextElement>(link)->host();
            if (auto flyout = target.try_as<Controls::Flyout>()) return flyout.Content();
            return nullptr;
        }

        winrt::Windows::Foundation::Numerics::float3 position(Xaml::DependencyObject const& target)
        {
            auto element = visual(target);
            if (!element) return {};
            auto& node = UIElement::node(element);
            auto host = node.host();
            if (!host) return {};
            auto size = host->root.Size();
            if (!(size.Width > 0 && size.Height > 0)) return {};
            auto p = node.world_transform().TransformPoint({ node.bounds.Width * .5f, node.bounds.Height * .5f });
            auto x = p.x / size.Width, y = p.y / size.Height;
            return { (x - .5f) * 4, 1 - y, (y - 1) * 4 };
        }
    }

    double ElementSoundPlayer::Volume() { return current()->volume; }
    void ElementSoundPlayer::Volume(double value)
    {
        if (!(value >= 0 && value <= 1)) throw hresult_invalid_argument(L"Volume must be between 0 and 1.");
        auto player = current();
        player->volume = value;
        player->update();
    }

    ElementSoundPlayerState ElementSoundPlayer::State() { return current()->state; }
    void ElementSoundPlayer::State(ElementSoundPlayerState const& value)
    {
        auto player = current();
        player->state = value;
        player->update();
    }

    ElementSpatialAudioMode ElementSoundPlayer::SpatialAudioMode() { return current()->spatial; }
    void ElementSoundPlayer::SpatialAudioMode(ElementSpatialAudioMode const& value)
    {
        auto player = current();
        if (player->spatial == value) return;
        player->spatial = value;
        sound::close(player->session);
        player->update();
    }

    void ElementSoundPlayer::Play(ElementSoundKind const& kind)
    {
        priority(kind);
        current()->play({ kind });
    }

    ElementSoundMode ElementSoundPlayer::effective_mode(Xaml::DependencyObject const& target)
    {
        auto mode = Mode::Default;
        for (auto element = target; element && mode != Mode::Off; )
        {
            if (auto control = element.try_as<Controls::Control>())
                mode = std::max(mode, control.ElementSoundMode());
            else if (auto link = element.try_as<Documents::Hyperlink>())
                mode = std::max(mode, link.ElementSoundMode());
            else if (auto flyout = element.try_as<Flyout>())
                return std::max(mode, flyout.ElementSoundMode());
            if (auto visual = element.try_as<Xaml::UIElement>())
            {
                auto& node = UIElement::node(visual);
                element = node.association.get();
                // Flyout presenters are hosted in a separate overlay. Their
                // owning flyout supplies the last mode in this ancestry walk.
                if (!element)
                    if (auto host = node.host())
                        for (auto const& overlay : host->overlays)
                            if (overlay.presenter == visual)
                                return std::max(mode, overlay.flyout.ElementSoundMode());
            }
            else if (auto text = element.try_as<Documents::TextElement>())
                element = get_self<Documents::implementation::TextElement>(text)->parent.get();
            else break;
        }
        return mode;
    }

    void ElementSoundPlayer::request(ElementSoundKind kind, Xaml::DependencyObject const& target)
    {
        auto rank = priority(kind);
        if (!target || !Manager::GetForCurrentThread()) return;
        auto player = current();
        if (!player->enabled() || (player->pending && priority(player->pending->kind) > rank)) return;
        if (!target.try_as<Controls::Control>() && !target.try_as<Documents::Hyperlink>() && !target.try_as<Flyout>()) return;
        auto mode = effective_mode(target);
        if (mode == Mode::Off || (mode == Mode::FocusOnly && kind != Kind::Focus)) return;

        // One cue per dispatcher turn. For example, a button invocation
        // opening a dialog supersedes both the focus and invoke sounds.
        sound::Cue cue{ kind };
        if (player->positional()) cue.position = position(target);
        bool scheduled = player->pending.has_value();
        player->pending = cue;
        if (!scheduled && !Manager::current().queue.TryEnqueue([weak = std::weak_ptr{ player }]
        {
            if (auto player = weak.lock())
                if (auto cue = std::exchange(player->pending, std::nullopt)) player->play(*cue);
        })) player->pending.reset();
    }
}
