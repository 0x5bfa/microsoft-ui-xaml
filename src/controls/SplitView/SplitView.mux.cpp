// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/ElementSoundPlayer/ElementSoundPlayer.mux.h"
#include "controls/Control/Control.mux.h"
#include "controls/SplitView/SplitView.mux.h"
#include "Controls.Primitives.SplitViewTemplateSettings.mux.g.h"
#include "runtime/WinRT/Host.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using Mode = Controls::SplitViewDisplayMode;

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
        if (&key == &TemplateDescriptor && !old)
            for (auto child : { Content(), Pane() }) if (child) orphan(child);
        Control::replaced(key, old, value);
        if (&key == &IsPaneOpenDescriptor)
            Xaml::implementation::ElementSoundPlayer::request(IsPaneOpen() ? Xaml::ElementSoundKind::Show : Xaml::ElementSoundKind::Hide, self());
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
}
