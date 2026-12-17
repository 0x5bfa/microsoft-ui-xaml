// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml/ElementSoundPlayer/ElementSoundPlayer.h"
#include "xaml/Microsoft.UI.Xaml.Controls/Control/Control.h"
#include "xaml/Microsoft.UI.Xaml.Controls/SplitView/SplitView.h"
#include "xaml/Microsoft.UI.Xaml.Controls/SplitView/SplitViewPaneClosingEventArgs.h"
#include "Controls.Primitives.SplitViewTemplateSettings.mux.g.h"
#include "xaml/hosting/Host.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using Mode = Controls::SplitViewDisplayMode;
    using winrt::Windows::Foundation::TypedEventHandler;

    SplitView::SplitView()
    {
        SizeChanged([weak = get_weak()](auto const&, Xaml::SizeChangedEventArgs const& args)
        {
            if (args.PreviousSize() != Size{})
                if (auto view = weak.get()) view->try_dismiss();
        });
    }

    void SplitView::loaded(bool live, bool deferred)
    {
        outerPointer.revoke();
        rootChanged.revoke();
        if (auto current = XamlRoot(); live && current)
        {
            rootChanged = current.Changed(auto_revoke, [weak = get_weak()](auto const&, auto const&)
            {
                if (auto view = weak.get()) view->try_dismiss();
            });
            if (auto rootElement = current.Content(); rootElement && rootElement != self())
            {
                outerPointer = rootElement.PointerPressed(auto_revoke,
                    [weak = get_weak()](auto const&, Input::PointerRoutedEventArgs const& args)
                    {
                        if (auto view = weak.get(); view && view->can_dismiss())
                        {
                            auto point = args.GetCurrentPoint(view->self()).Position();
                            if (point.X < 0 || point.Y < 0 || point.X >= view->ActualWidth() || point.Y >= view->ActualHeight())
                            {
                                args.Handled(true);
                                view->try_dismiss();
                            }
                        }
                    });
            }
        }
        Control::loaded(live, deferred);
    }

    bool SplitView::can_dismiss()
    {
        auto mode = DisplayMode();
        return IsPaneOpen() && !dismissing && (mode == Mode::Overlay || mode == Mode::CompactOverlay);
    }

    bool SplitView::raise_closing()
    {
        auto args = make<SplitViewPaneClosingEventArgs>();
        raise<TypedEventHandler<Controls::SplitView, Controls::SplitViewPaneClosingEventArgs>>(
            L"Microsoft.UI.Xaml.Controls.SplitView.PaneClosing", self().as<Controls::SplitView>(), args);
        return args.Cancel();
    }

    bool SplitView::try_dismiss()
    {
        if (!can_dismiss()) return false;
        auto generation = paneGeneration;
        dismissing = true;
        try
        {
            // A handler may close or reopen the pane itself. In that case its change wins.
            if (!raise_closing() && generation == paneGeneration) IsPaneOpen(false);
        }
        catch (...)
        {
            dismissing = false;
            throw;
        }
        dismissing = false;
        return !IsPaneOpen();
    }

    void SplitView::pane_changed(bool open)
    {
        using Handler = TypedEventHandler<Controls::SplitView, Object>;
        auto sender = self().as<Controls::SplitView>();
        auto generation = ++paneGeneration;
        stateChanged.revoke();
        pendingTransition = false;
        if (open)
            raise<Handler>(L"Microsoft.UI.Xaml.Controls.SplitView.PaneOpening", sender, Object{ nullptr });
        else if (!std::exchange(dismissing, false))
            raise_closing(); // An explicit IsPaneOpen change is not cancellable.
        if (generation != paneGeneration) return;
        Xaml::implementation::ElementSoundPlayer::request(open ? Xaml::ElementSoundKind::Show : Xaml::ElementSoundKind::Hide, self());
        if (generation != paneGeneration) return;
        pendingTransition = true;
        update_state(true);
    }

    void SplitView::finish_transition()
    {
        if (!std::exchange(pendingTransition, false)) return;
        stateChanged.revoke();
        raise<TypedEventHandler<Controls::SplitView, Object>>(
            IsPaneOpen() ? L"Microsoft.UI.Xaml.Controls.SplitView.PaneOpened" : L"Microsoft.UI.Xaml.Controls.SplitView.PaneClosed",
            self().as<Controls::SplitView>(), Object{ nullptr });
    }

    void SplitView::update_state(bool transitions)
    {
        auto frame = visual.get().try_as<Element>();
        if (!frame || !Template()) { finish_transition(); return; }
        auto mode = DisplayMode();
        bool right = PanePlacement() == Controls::SplitViewPanePlacement::Right;
        bool compact = mode == Mode::CompactInline || mode == Mode::CompactOverlay;
        hstring name;
        if (!IsPaneOpen()) name = !compact ? L"Closed" : right ? L"ClosedCompactRight" : L"ClosedCompactLeft";
        else if (mode == Mode::Overlay) name = right ? L"OpenOverlayRight" : L"OpenOverlayLeft";
        else if (mode == Mode::CompactOverlay) name = right ? L"OpenCompactOverlayRight" : L"OpenCompactOverlayLeft";
        else name = right ? L"OpenInlineRight" : L"OpenInlineLeft";

        auto generation = paneGeneration;
        if (pendingTransition)
        {
            for (auto const& group : Xaml::VisualStateManager::GetVisualStateGroups(frame))
            {
                if (group.Name() != L"DisplayModeStates") continue;
                auto current = group.CurrentState();
                if (!current || current.Name() != name)
                {
                    stateChanged = group.CurrentStateChanged(auto_revoke,
                        [weak = get_weak(), generation](auto const&, auto const&)
                        {
                            if (auto view = weak.get(); view && generation == view->paneGeneration) view->finish_transition();
                        });
                }
                break;
            }
        }
        auto changed = go_to_state(name, transitions);
        if (generation != paneGeneration) return;
        go_to_state(LightDismissOverlayMode() == Controls::LightDismissOverlayMode::On ?
            L"OverlayVisible" : L"OverlayNotVisible", transitions);
        // Custom templates may omit DisplayModeStates or the requested state.
        if (generation == paneGeneration && (!changed || !stateChanged)) finish_transition();
    }

    void SplitView::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        using mux::runtime::Key;
        if (args.Handled() || !can_dismiss()) return;
        if (args.Key() == Key::Escape || args.OriginalKey() == Key::GamepadB)
        {
            args.Handled(true);
            try_dismiss();
        }
    }

    void SplitView::OnPointerReleased(Input::PointerRoutedEventArgs const& args)
    {
        if (args.Handled() || !can_dismiss()) return;
        auto source = args.OriginalSource().try_as<Visual>();
        if (Template())
        {
            if (!source || source != GetTemplateChild(L"LightDismissLayer")) return;
        }
        else
        {
            for (auto child = source; child && child != self(); child = node(child).visual_parent())
                if (child == Pane()) return;
            auto x = args.GetCurrentPoint(self()).Position().X;
            auto distance = PanePlacement() == Controls::SplitViewPanePlacement::Right ? ActualWidth() - x : x;
            if (distance < OpenPaneLength()) return;
        }
        args.Handled(true);
        try_dismiss();
    }

    SplitView::Object SplitView::initial(Property const& key)
    {
        if (&key != &TemplateSettingsDescriptor) return Control::initial(key);
        if (!settings.get())
        {
            settings.set(make<Primitives::implementation::SplitViewTemplateSettings>());
            refresh_lengths();
        }
        return settings.get();
    }

    void SplitView::refresh_lengths()
    {
        if (auto current = settings.get())
        {
            auto data = get_self<Primitives::implementation::SplitViewTemplateSettings>(current);
            auto open = OpenPaneLength(), compact = CompactPaneLength();
            data->update(data->OpenPaneLengthDescriptor, Source::Inherited, box_value(open));
            data->update(data->NegativeOpenPaneLengthDescriptor, Source::Inherited, box_value(-open));
            data->update(data->OpenPaneLengthMinusCompactLengthDescriptor, Source::Inherited, box_value(open - compact));
            data->update(data->NegativeOpenPaneLengthMinusCompactLengthDescriptor, Source::Inherited, box_value(compact - open));
            data->update(data->OpenPaneGridLengthDescriptor, Source::Inherited,
                box_value(Xaml::GridLength{ open, GridUnitType::Pixel }));
            data->update(data->CompactPaneGridLengthDescriptor, Source::Inherited,
                box_value(Xaml::GridLength{ compact, GridUnitType::Pixel }));
        }
    }

    SplitView::Visuals SplitView::children()
    {
        if (Template()) return Control::children();
        Visuals result;
        if (Content()) result.push_back(Content());
        if (Pane()) result.push_back(Pane());
        return result;
    }

    void SplitView::replacing(Property const& key, Object const& old, Object const& value)
    {
        Control::replacing(key, old, value);
        if (!Template() && (&key == &ContentDescriptor || &key == &PaneDescriptor) && value)
            validate_child(value.as<Visual>());
    }

    void SplitView::replaced(Property const& key, Object const& old, Object const& value)
    {
        if (&key == &TemplateDescriptor)
        {
            finish_transition();
            if (!old)
                for (auto child : { Content(), Pane() }) if (child) orphan(child);
        }
        Control::replaced(key, old, value);
        if (&key == &IsPaneOpenDescriptor) pane_changed(IsPaneOpen());
        if (&key == &DisplayModeDescriptor || &key == &PanePlacementDescriptor || &key == &LightDismissOverlayModeDescriptor)
            update_state(true);
        if (&key == &OpenPaneLengthDescriptor || &key == &CompactPaneLengthDescriptor) refresh_lengths();
        if (Template()) return;
        if (&key == &TemplateDescriptor)
        {
            for (auto child : { Content(), Pane() }) if (child) adopt(child);
        }
        if (&key == &ContentDescriptor || &key == &PaneDescriptor)
        {
            if (old) orphan(old.as<Visual>());
            if (value) adopt(value.as<Visual>());
        }
    }

    struct PaneWidths
    {
        float pane, inset;
    };

    static PaneWidths widths(SplitView& view, float width)
    {
        auto mode = view.DisplayMode();
        float compact = mode == Mode::CompactInline || mode == Mode::CompactOverlay ? float(view.CompactPaneLength()) : 0;
        auto pane = view.IsPaneOpen() ? float(view.OpenPaneLength()) : compact;
        auto inset = mode == Mode::Inline || mode == Mode::CompactInline ? pane : compact;
        return { std::clamp(pane, 0.f, width), std::clamp(inset, 0.f, width) };
    }

    SplitView::Size SplitView::MeasureOverride(Size const& available)
    {
        if (Template()) return Control::MeasureOverride(available);
        auto [pane, inset] = widths(*this, available.Width);
        Size desired{ inset, 0 };
        if (auto child = Content())
        {
            child.Measure({ available.Width - inset, available.Height });
            desired.Width += child.DesiredSize().Width;
            desired.Height = child.DesiredSize().Height;
        }
        if (auto child = Pane())
        {
            child.Measure({ pane, available.Height });
            if (pane > 0) desired.Height = std::max(desired.Height, child.DesiredSize().Height);
        }
        return desired;
    }

    SplitView::Size SplitView::ArrangeOverride(Size const& size)
    {
        if (Template()) return Control::ArrangeOverride(size);
        auto [pane, inset] = widths(*this, size.Width);
        bool right = PanePlacement() == Controls::SplitViewPanePlacement::Right;
        if (auto child = Content()) child.Arrange({ right ? 0.f : inset, 0, size.Width - inset, size.Height });
        if (auto child = Pane()) child.Arrange({ right ? size.Width - pane : 0, 0, pane, size.Height });
        return size;
    }

    double SplitView::DefaultOpenPaneLength() { return 320; }

    double SplitView::DefaultCompactPaneLength() { return 48; }
}
