// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/MediaPlayerElement/MediaPlayerElement.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/MediaTransportControls/MediaTransportControls.mux.h"
#include <winrt/Microsoft.UI.Xaml.Documents.h>
#include <winrt/Windows.Graphics.Imaging.h>
#include <winrt/Windows.Media.ClosedCaptioning.h>
#include <FrameworkUdk/TimedMetadataTrackExtension.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace core = winrt::Windows::Media::Core;
    namespace cc = winrt::Windows::Media::ClosedCaptioning;
    namespace media = mux::runtime::media;
    using Settings = cc::ClosedCaptionProperties;
    using Track = core::TimedMetadataTrack;

    namespace
    {
        // The FrameworkUdk event runs after application CueEntered handlers.
        // Their edits to the cue must be visible when the UI reads ActiveCues.
        struct CueEvents
        {
            using Handler = winrt::Windows::Foundation::TypedEventHandler<Track, core::MediaCueEventArgs>;
            using Raw = ::ABI::Windows::Foundation::ITypedEventHandler<
                ::ABI::Windows::Media::Core::TimedMetadataTrack*, ::ABI::Windows::Media::Core::MediaCueEventArgs*>;
            using Add = decltype(&TimedMetadataTrackExtension_AddCueEntered);
            using Remove = decltype(&TimedMetadataTrackExtension_RemoveCueEntered);
            Track track;
            Track::CueExited_revoker exited;
            Track::CueEntered_revoker entered;
            HMODULE module{};
            Remove remove{};
            EventRegistrationToken token{};
            auto raw() const { return reinterpret_cast<::ABI::Windows::Media::Core::ITimedMetadataTrack*>(get_abi(track)); }

            CueEvents(Track const& value, Handler const& handler) : track(value), exited(value.CueExited(auto_revoke, handler))
            {
                module = LoadLibraryExW(L"Microsoft.Internal.FrameworkUdk.dll", nullptr, LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
                if (module)
                {
                    auto add = reinterpret_cast<Add>(GetProcAddress(module, "TimedMetadataTrackExtension_AddCueEntered"));
                    remove = reinterpret_cast<Remove>(GetProcAddress(module, "TimedMetadataTrackExtension_RemoveCueEntered"));
                    if (add && remove && SUCCEEDED(add(raw(), reinterpret_cast<Raw*>(get_abi(handler)), &token))) return;
                    FreeLibrary(module);
                    module = nullptr;
                }
                entered = value.CueEntered(auto_revoke, handler);
            }
            ~CueEvents()
            {
                if (module)
                {
                    remove(raw(), token);
                    FreeLibrary(module);
                }
            }
        };

        struct CaptionArea
        {
            using Size = mux::runtime::Size;
            using Rect = mux::runtime::Rect;
            Size natural;
            Rect visible;

            double length(double value, core::TimedTextUnit unit, bool horizontal = false) const
            {
                auto pixels = horizontal ? visible.Width : visible.Height;
                auto original = horizontal ? natural.Width : natural.Height;
                return pixels * value / (unit == core::TimedTextUnit::Percentage ? 100. : std::max(1.f, original));
            }

            void place(Xaml::FrameworkElement const& element, core::TimedTextPoint point, core::TimedTextSize extent) const
            {
                auto x = length(point.X, point.Unit, true), y = length(point.Y, point.Unit);
                element.HorizontalAlignment(Xaml::HorizontalAlignment::Left);
                element.VerticalAlignment(Xaml::VerticalAlignment::Top);
                element.Margin({ x, y, 0, 0 });
                element.Width(std::max(0., extent.Width > 0 ? length(extent.Width, extent.Unit, true) : visible.Width - x));
                element.Height(std::max(0., extent.Height > 0 ? length(extent.Height, extent.Unit) : visible.Height - y));
            }

            static void clip(Xaml::FrameworkElement const& view)
            {
                Media::RectangleGeometry geometry;
                geometry.Rect({ 0, 0, float(view.Width()), float(view.Height()) });
                view.Clip(geometry);
            }

            Controls::StackPanel region(Controls::Grid const& layer, core::TimedTextRegion const& value) const
            {
                Controls::Border frame;
                Controls::StackPanel content;
                frame.Child(content);
                auto align = core::TimedTextDisplayAlignment::After;
                winrt::Windows::UI::Color background{};
                if (value)
                {
                    place(frame, value.Position(), value.Extent());
                    auto padding = value.Padding();
                    frame.Padding({ length(padding.Start, padding.Unit, true), length(padding.Before, padding.Unit),
                        length(padding.End, padding.Unit, true), length(padding.After, padding.Unit) });
                    align = value.DisplayAlignment();
                    background = value.Background();
                    Controls::Canvas::SetZIndex(frame, value.ZIndex());
                    if (value.IsOverflowClipped()) clip(frame);
                }
                if (Settings::RegionColor() != cc::ClosedCaptionColor::Default ||
                    Settings::RegionOpacity() != cc::ClosedCaptionOpacity::Default)
                    background = Settings::ComputedRegionColor();
                frame.Background(Media::SolidColorBrush(background));
                content.VerticalAlignment(align == core::TimedTextDisplayAlignment::Before ? Xaml::VerticalAlignment::Top :
                    align == core::TimedTextDisplayAlignment::Center ? Xaml::VerticalAlignment::Center : Xaml::VerticalAlignment::Bottom);
                layer.Children().Append(frame);
                return content;
            }

            void text_style(Documents::Run const& run, core::TimedTextStyle const& style, bool outline) const
            {
                using FontStyle = winrt::Windows::UI::Text::FontStyle;
                using Decorations = winrt::Windows::UI::Text::TextDecorations;
                auto color = winrt::Windows::UI::Color{ 255, 255, 255, 255 };
                auto family = hstring(L"Segoe UI");
                double size = visible.Height * .05;
                if (style)
                {
                    auto font = style.FontSize();
                    if (font.Value > 0) size = font.Unit == core::TimedTextUnit::Pixels ?
                        length(font.Value, font.Unit) : size * font.Value / 100;
                    if (!style.FontFamily().empty()) family = style.FontFamily();
                    color = style.Foreground();
                    run.FontWeight({ static_cast<uint16_t>(style.FontWeight()) });
                    run.FontStyle(static_cast<FontStyle>(style.FontStyle()));
                    auto decorations = Decorations::None;
                    if (style.IsUnderlineEnabled()) decorations |= Decorations::Underline;
                    if (style.IsLineThroughEnabled()) decorations |= Decorations::Strikethrough;
                    run.TextDecorations(decorations);
                }
                if (Settings::FontColor() != cc::ClosedCaptionColor::Default ||
                    Settings::FontOpacity() != cc::ClosedCaptionOpacity::Default)
                    color = Settings::ComputedFontColor();
                if (outline) color = style && style.OutlineColor().A ? style.OutlineColor() : winrt::Windows::UI::Color{ 255, 0, 0, 0 };
                switch (Settings::FontSize())
                {
                case cc::ClosedCaptionSize::FiftyPercent: size *= .5; break;
                case cc::ClosedCaptionSize::OneHundredFiftyPercent: size *= 1.5; break;
                case cc::ClosedCaptionSize::TwoHundredPercent: size *= 2; break;
                default: break;
                }
                switch (Settings::FontStyle())
                {
                case cc::ClosedCaptionStyle::MonospacedWithSerifs: family = L"Courier New"; break;
                case cc::ClosedCaptionStyle::ProportionalWithSerifs: family = L"Times New Roman"; break;
                case cc::ClosedCaptionStyle::MonospacedWithoutSerifs: family = L"Consolas"; break;
                case cc::ClosedCaptionStyle::ProportionalWithoutSerifs: family = L"Arial"; break;
                case cc::ClosedCaptionStyle::Casual: family = L"Comic Sans MS"; break;
                case cc::ClosedCaptionStyle::Cursive: family = L"Segoe Script"; break;
                case cc::ClosedCaptionStyle::SmallCapitals: family = L"Cambria"; break;
                default: break;
                }
                run.FontSize(std::max(1., size));
                run.FontFamily(Media::FontFamily(family));
                run.Foreground(Media::SolidColorBrush(color));
            }

            Controls::TextBlock line(core::TimedTextLine const& source, core::TimedTextStyle const& style,
                core::TimedTextRegion const& region, bool outline) const
            {
                Controls::TextBlock block;
                block.IsTextScaleFactorEnabled(false);
                block.TextWrapping(region && region.TextWrapping() == core::TimedTextWrapping::NoWrap ?
                    Xaml::TextWrapping::NoWrap : Xaml::TextWrapping::Wrap);
                if (region && region.LineHeight().Value > 0)
                    block.LineHeight(length(region.LineHeight().Value, region.LineHeight().Unit));
                if (style && style.FlowDirection() == core::TimedTextFlowDirection::RightToLeft)
                    block.FlowDirection(Xaml::FlowDirection::RightToLeft);
                auto text = source.Text();
                size_t first{};
                auto append = [&](size_t last, core::TimedTextStyle const& format)
                {
                    last = std::min<size_t>(last, text.size());
                    if (last <= first) return;
                    Documents::Run run;
                    run.Text(hstring(text.c_str() + first, static_cast<uint32_t>(last - first)));
                    text_style(run, format, outline);
                    block.Inlines().Append(run);
                    first = last;
                };
                for (auto const& span : source.Subformats())
                {
                    if (span.StartIndex() < 0 || span.Length() <= 0) continue;
                    auto start = size_t(span.StartIndex());
                    append(start, style);
                    append(start + size_t(span.Length()), span.SubformatStyle());
                }
                append(text.size(), style);
                return block;
            }

            void add_lines(Controls::StackPanel const& stack, core::TimedTextCue const& cue) const
            {
                auto style = cue.CueStyle();
                auto region = cue.CueRegion();
                auto align = style ? style.LineAlignment() : core::TimedTextLineAlignment::Center;
                auto background = style ? style.Background() : winrt::Windows::UI::Color{ 192, 0, 0, 0 };
                if (Settings::BackgroundColor() != cc::ClosedCaptionColor::Default ||
                    Settings::BackgroundOpacity() != cc::ClosedCaptionOpacity::Default)
                    background = Settings::ComputedBackgroundColor();
                for (auto const& source : cue.Lines())
                {
                    Controls::Grid container;
                    container.HorizontalAlignment(align == core::TimedTextLineAlignment::Start ? Xaml::HorizontalAlignment::Left :
                        align == core::TimedTextLineAlignment::End ? Xaml::HorizontalAlignment::Right : Xaml::HorizontalAlignment::Center);
                    container.Background(Media::SolidColorBrush(background));
                    auto effect = Settings::FontEffect();
                    double thickness = style ? length(style.OutlineThickness().Value, style.OutlineThickness().Unit) : 0;
                    if (effect != cc::ClosedCaptionEdgeEffect::Default && effect != cc::ClosedCaptionEdgeEffect::None)
                        thickness = std::max(1., visible.Height * .003);
                    if (effect != cc::ClosedCaptionEdgeEffect::None && thickness > 0)
                    {
                        auto edge = [&](double x, double y)
                        {
                            auto text = line(source, style, region, true);
                            text.Translation({ float(x), float(y), 0 });
                            Automation::AutomationProperties::SetAccessibilityView(text, Automation::Peers::AccessibilityView::Raw);
                            container.Children().Append(text);
                        };
                        if (effect == cc::ClosedCaptionEdgeEffect::DropShadow || effect == cc::ClosedCaptionEdgeEffect::Raised)
                            edge(thickness, thickness);
                        else if (effect == cc::ClosedCaptionEdgeEffect::Depressed) edge(-thickness, -thickness);
                        else
                        {
                            edge(-thickness, 0);
                            edge(thickness, 0);
                            edge(0, -thickness);
                            edge(0, thickness);
                        }
                    }
                    container.Children().Append(line(source, style, region, false));
                    stack.Children().Append(container);
                }
            }
        };
    }

    struct MediaPlayerElement::Captions : media::Playback
    {
        using Playback::Playback;
        media::Item::TimedMetadataTracksChanged_revoker tracks;
        media::playback::MediaPlaybackTimedMetadataTrackList::PresentationModeChanged_revoker mode;
        Settings::PropertiesChanged_revoker settings;
        std::vector<std::unique_ptr<CueEvents>> handlers;
        Rect previous{};
        Size natural{};
    };

    void MediaPlayerElement::observe_captions()
    {
        auto generation = ++revision;
        captions.reset();
        auto grid = captionHost.get();
        if (!grid) return;
        grid.Children().Clear();
        auto player = MediaPlayer();
        if (!live || !player) return;
        auto notify = [weak = get_weak(), queue = DispatcherQueue(), generation](media::Playback::Change change)
        {
            if (!queue || change == media::Playback::Change::Looping) return;
            queue.TryEnqueue([weak, generation, change]
            {
                auto owner = weak.get();
                if (!owner || owner->revision != generation) return;
                if (change == media::Playback::Change::Source) owner->observe_captions();
                else owner->update_captions(owner->RenderSize(), true);
            });
        };
        auto state = std::make_shared<Captions>(player, notify);
        if (!state->session) return;
        captions = state;
        if (!state->item) return;
        state->tracks = state->item.TimedMetadataTracksChanged(auto_revoke,
            [notify](auto const&, auto const&) { notify(media::Playback::Change::Source); });
        auto redraw = [notify](auto const&, auto const&) { notify(media::Playback::Change::Video); };
        auto tracks = state->item.TimedMetadataTracks();
        state->mode = tracks.PresentationModeChanged(auto_revoke, redraw);
        for (auto const& track : tracks)
        {
            using Kind = core::TimedMetadataKind;
            auto kind = track.TimedMetadataKind();
            if (kind == Kind::Caption || kind == Kind::Subtitle || kind == Kind::ImageSubtitle)
                state->handlers.push_back(std::make_unique<CueEvents>(track, CueEvents::Handler(redraw)));
        }
        if (!state->handlers.empty())
        {
            state->settings = Settings::PropertiesChanged(auto_revoke, redraw);
            update_captions(RenderSize(), true);
        }
    }

    void MediaPlayerElement::update_captions(Size const& size, bool force)
    {
        auto view = captionHost.get();
        auto state = captions;
        if (!state || state->handlers.empty() || !view) return;
        Size natural{};
        try { natural = { float(state->session.NaturalVideoWidth()), float(state->session.NaturalVideoHeight()) }; }
        catch (hresult_error const&) { view.Children().Clear(); return; }
        if (natural.Width <= 0 || natural.Height <= 0) natural = size;
        auto rect = media::video_layout(size, natural, Stretch()).destination;
        if (auto controls = transport.get(); controls && AreTransportControlsEnabled())
        {
            float overlap = std::max(0.f, float(get_self<MediaTransportControls>(controls)->panel_height()) - rect.Y);
            rect.Height = std::max(0.f, rect.Height - overlap);
        }
        if (!force && state->previous == rect && state->natural == natural) return;
        state->previous = rect;
        state->natural = natural;
        view.Children().Clear();
        if (rect.Height <= 0 || rect.Width <= 0) return;

        CaptionArea area{ natural, rect };
        Controls::Grid layer;
        layer.IsHitTestVisible(false);
        layer.HorizontalAlignment(Xaml::HorizontalAlignment::Left);
        layer.VerticalAlignment(Xaml::VerticalAlignment::Top);
        layer.Margin({ rect.X, rect.Y, 0, 0 });
        layer.Width(rect.Width);
        layer.Height(rect.Height);
        CaptionArea::clip(layer);
        auto tracks = state->item.TimedMetadataTracks();
        std::map<hstring, Controls::StackPanel> regions;
        for (uint32_t i = 0; i < tracks.Size(); ++i)
        {
            if (tracks.GetPresentationMode(i) != media::playback::TimedMetadataTrackPresentationMode::PlatformPresented) continue;
            for (auto const& cue : tracks.GetAt(i).ActiveCues())
            {
                if (auto text = cue.try_as<core::TimedTextCue>())
                {
                    auto region = text.CueRegion();
                    auto name = region ? region.Name() : hstring{};
                    if (!regions.contains(name)) regions.emplace(name, area.region(layer, region));
                    area.add_lines(regions.at(name), text);
                }
                else if (auto image = cue.try_as<core::ImageCue>())
                {
                    auto bitmap = image.SoftwareBitmap();
                    if (!bitmap) continue;
                    Controls::Image element;
                    Media::Imaging::SoftwareBitmapSource source;
                    element.Source(source);
                    element.Stretch(Media::Stretch::Fill);
                    area.place(element, image.Position(), image.Extent());
                    layer.Children().Append(element);
                    (void)source.SetBitmapAsync(bitmap);
                }
            }
        }
        if (state == captions && layer.Children().Size()) view.Children().Append(layer);
    }
}
