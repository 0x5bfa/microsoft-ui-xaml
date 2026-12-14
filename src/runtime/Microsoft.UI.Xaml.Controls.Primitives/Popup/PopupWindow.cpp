// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/Popup/Popup.mux.h"
#include "runtime/Microsoft.UI.Xaml/XamlRoot/XamlRoot.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    using namespace mux::runtime;

    namespace
    {
        struct OffsetTransform : implements<OffsetTransform, input::IPointerPointTransform>
        {
            explicit OffsetTransform(Point value) : offset(value) {}
            input::IPointerPointTransform Inverse() { return make<OffsetTransform>(Point{ -offset.X, -offset.Y }); }
            bool TryTransform(Point const& point, Point& result)
            {
                result = { point.X + offset.X, point.Y + offset.Y };
                return true;
            }
            bool TryTransformBounds(Rect const& rect, Rect& result)
            {
                result = { rect.X + offset.X, rect.Y + offset.Y, rect.Width, rect.Height };
                return true;
            }
            Point offset;
        };
    }

    // The popup has a separate composition target, but retains the parent's
    // XamlRoot, focus, pointer captures, and routed event path.
    struct PopupWindow
    {
        using Bridge = UI::Content::DesktopPopupSiteBridge;
        using Island = UI::Content::ContentIsland;
        using Source = input::InputPointerSource;
        Bridge bridge{ nullptr };
        Island island{ nullptr };
        Container content{ nullptr };
        Source source{ nullptr };
        event_token enter{}, move{}, down{}, up{}, exit{}, lost{}, wheel{};
        std::shared_ptr<Point> offset{ std::make_shared<Point>() };

        void connect(Xaml::XamlRoot const& root, UI::Composition::Compositor const& compositor)
        {
            bridge = Bridge::Create(root.ContentIsland());
            bridge.AnchoringBehavior(UI::Content::PopupAnchor::ParentIsland);
            auto visual = compositor.CreateContainerVisual();
            content = compositor.CreateContainerVisual();
            visual.Children().InsertAtTop(content);
            island = Island::Create(visual);
            bridge.Connect(island);
            source = Source::GetForIsland(island);
            auto dispatch = [weak = make_weak(root), origin = offset](PointerAction action)
            {
                return [weak, origin, action](auto const&, input::PointerEventArgs const& args)
                {
                    auto root = weak.get();
                    auto owner = root ? get_self<Xaml::implementation::XamlRoot>(root)->host : nullptr;
                    if (!owner || owner->closing || args.Handled()) return;
                    auto point = args.CurrentPoint();
                    if (!point) return;
                    auto transform = make<OffsetTransform>(*origin);
                    Points samples;
                    if (auto history = args.GetIntermediatePoints())
                        for (auto const& sample : history) samples.push_back(sample.GetTransformedPoint(transform));
                    if (samples.empty() || samples.front().FrameId() != point.FrameId())
                        samples.insert(samples.begin(), point.GetTransformedPoint(transform));
                    auto kind = point.Properties().IsCanceled() ? PointerAction::Cancel : action;
                    if (owner->pointer(kind, std::move(samples), args.KeyModifiers())) args.Handled(true);
                };
            };
            enter = source.PointerEntered(dispatch(PointerAction::Enter));
            move = source.PointerMoved(dispatch(PointerAction::Move));
            down = source.PointerPressed(dispatch(PointerAction::Down));
            up = source.PointerReleased(dispatch(PointerAction::Up));
            exit = source.PointerExited(dispatch(PointerAction::Exit));
            lost = source.PointerCaptureLost(dispatch(PointerAction::Lost));
            wheel = source.PointerWheelChanged(dispatch(PointerAction::Wheel));
        }

        ~PopupWindow()
        {
            if (enter) source.PointerEntered(enter);
            if (move) source.PointerMoved(move);
            if (down) source.PointerPressed(down);
            if (up) source.PointerReleased(up);
            if (exit) source.PointerExited(exit);
            if (lost) source.PointerCaptureLost(lost);
            if (wheel) source.PointerWheelChanged(wheel);
            try { if (bridge) bridge.Close(); } catch (hresult_error const&) {}
            try { if (island) island.Close(); } catch (hresult_error const&) {}
        }
    };

    bool Popup::IsConstrainedToRootBounds()
    {
        return ShouldConstrainToRootBounds() || !host() || !host()->composition || !XamlRoot().ContentIsland();
    }

    Container Popup::window_parent(Rect bounds)
    {
        auto root = XamlRoot();
        auto site = window;
        if (!site)
        {
            site = std::make_shared<PopupWindow>();
            site->connect(root, host()->composition.Compositor());
            if (!openPopup || XamlRoot() != root) return nullptr;
            window = site;
        }
        if (bounds.Width <= 0 || bounds.Height <= 0)
        {
            site->bridge.Hide();
            return nullptr;
        }
        auto converter = root.CoordinateConverter();
        auto screen = converter.ConvertLocalToScreen(bounds);
        screen.Width = std::max(1, screen.Width);
        screen.Height = std::max(1, screen.Height);
        auto position = converter.ConvertScreenToLocal(winrt::Windows::Graphics::PointInt32{ screen.X, screen.Y });
        *site->offset = position;
        site->content.Offset({ -position.X, -position.Y, 0 });
        site->content.Size({ bounds.Width, bounds.Height });
        site->bridge.MoveAndResize(screen);
        if (window == site && !site->bridge.IsVisible()) site->bridge.Show();
        return site->content;
    }
}
