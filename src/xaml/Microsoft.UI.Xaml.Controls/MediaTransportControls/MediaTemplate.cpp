// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/MediaTransportControls/MediaTransportControls.h"
#include "MediaParts.h"
#include "xaml/Microsoft.UI.Xaml/VisualState/VisualState.h"
#include "xaml/Microsoft.UI.Xaml/VisualStateGroup/VisualStateGroup.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        struct CommandPart
        {
            wchar_t const* name;
            Controls::Symbol symbol;
            int order;
            UINT id;
            wchar_t const* label;
        };
        using Glyph = Controls::Symbol;
        constexpr CommandPart commands[]{
            { L"VolumeMuteButton", Glyph::Volume, 19, 5263, L"Volume" },
            { L"CCSelectionButton", Glyph::ClosedCaption, 15, 5287, L"Show closed caption menu" },
            { L"AudioTracksSelectionButton", Glyph::Audio, 13, 5277, L"Show audio selection menu" },
            { L"StopButton", Glyph::Stop, 7, 5291, L"Stop" },
            { L"SkipBackwardButton", Glyph::Back, 5, 5310, L"Skip Backward" },
            { L"PreviousTrackButton", Glyph::Previous, 3, 5322, L"Previous Track" },
            { L"RewindButton", Glyph::Back, 1, 5290, L"Rewind" },
            { L"PlayPauseButton", Glyph::Play, 23, 5252, L"Play" },
            { L"FastForwardButton", Glyph::Forward, 1, 5289, L"Fast forward" },
            { L"NextTrackButton", Glyph::Next, 3, 5321, L"Next Track" },
            { L"SkipForwardButton", Glyph::Forward, 5, 5320, L"Skip Forward" },
            { L"PlaybackRateButton", Glyph::More, 10, 5288, L"Show playback rate list" },
            { L"RepeatButton", Glyph::RepeatAll, 1, 5339, L"Repeat None" },
            { L"ZoomButton", Glyph::Zoom, 9, 5306, L"Aspect Ratio" },
            { L"CastButton", Glyph::Remote, 11, 5304, L"Cast to Device" }
        };

        void label(Xaml::FrameworkElement const& target, hstring const& text)
        {
            using AP = Automation::AutomationProperties;
            auto before = AP::GetName(target);
            if (before == text) return;
            AP::SetName(target, text);
            Controls::ToolTipService::SetToolTip(target, box_value(text));
            if (auto peer = Automation::Peers::FrameworkElementAutomationPeer::FromElement(target))
                peer.RaisePropertyChangedEvent(Automation::AutomationElementIdentifiers::NameProperty(),
                    box_value(before), box_value(text));
        }

        void visible(Xaml::UIElement const& value, bool show)
        {
            if (value) value.Visibility(show ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
        }

        void state_group(Xaml::FrameworkElement const& root, hstring const& name,
            std::initializer_list<wchar_t const*> names)
        {
            Xaml::VisualStateGroup group;
            get_self<Xaml::implementation::VisualStateGroup>(group)->name = name;
            for (auto entry : names)
            {
                Xaml::VisualState state;
                get_self<Xaml::implementation::VisualState>(state)->name = entry;
                group.States().Append(state);
            }
            Xaml::VisualStateManager::GetVisualStateGroups(root).Append(group);
        }
    }

#define WINUI_XAML_FROM_MEDIATEMPLATE
#include "xaml/Microsoft.UI.Xaml.Controls/MediaTransportControls/MediaTransportControls.cpp"
#undef WINUI_XAML_FROM_MEDIATEMPLATE
}
