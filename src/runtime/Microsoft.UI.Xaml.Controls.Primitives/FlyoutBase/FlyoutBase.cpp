// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/ElementSoundPlayer/ElementSoundPlayer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/Flyout/Flyout.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/FlyoutBase/FlyoutBase.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/FlyoutBase/FlyoutBaseClosingEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.mux.h"
#include "runtime/winrt/Host.h"
#include "runtime/Microsoft.UI.Xaml/XamlRoot/XamlRoot.mux.h"

namespace mux::runtime
{
    void Host::Overlay::draw(Surface& frame, Size size) const
    {
        using Placement = xaml::Controls::Primitives::FlyoutPlacementMode;
        using Node = xaml::implementation::UIElement;
        auto target = flyout.Target();
        if (!target) return;
        presenter.Measure(size);
        if (!flyout.IsOpen() || !presenter.XamlRoot()) return;
        auto anchor = Node::node(target).absolute();
        auto options = winrt::get_self<xaml::Controls::Primitives::implementation::FlyoutBase>(flyout);
        auto placement = options->placement.value_or(flyout.Placement());
        if (options->position)
        {
            auto point = target.TransformToVisual(nullptr).TransformPoint(*options->position);
            anchor = { point.X, point.Y, 0, 0 };
            if (!options->placement || placement == Placement::Auto) placement = Placement::BottomEdgeAlignedLeft;
        }
        auto extent = placement == Placement::Full ? size : presenter.DesiredSize();
        float w = std::min(extent.Width, size.Width), h = std::min(extent.Height, size.Height);
        float x = anchor.X + (anchor.Width - w) / 2, y = anchor.Y + (anchor.Height - h) / 2;
        switch (placement)
        {
        case Placement::Full: x = y = 0; break;
        case Placement::Left: case Placement::LeftEdgeAlignedTop: case Placement::LeftEdgeAlignedBottom:
            x = anchor.X - w;
            if (x < 0) x = anchor.X + anchor.Width;
            break;
        case Placement::Right: case Placement::RightEdgeAlignedTop: case Placement::RightEdgeAlignedBottom:
            x = anchor.X + anchor.Width;
            if (x + w > size.Width) x = anchor.X - w;
            break;
        case Placement::Bottom: case Placement::BottomEdgeAlignedLeft: case Placement::BottomEdgeAlignedRight:
            y = anchor.Y + anchor.Height;
            if (y + h > size.Height) y = anchor.Y - h;
            break;
        default:
            y = anchor.Y - h;
            if (y < 0) y = anchor.Y + anchor.Height;
        }
        if (placement == Placement::LeftEdgeAlignedTop || placement == Placement::RightEdgeAlignedTop) y = anchor.Y;
        if (placement == Placement::LeftEdgeAlignedBottom || placement == Placement::RightEdgeAlignedBottom) y = anchor.Y + anchor.Height - h;
        if (placement == Placement::TopEdgeAlignedLeft || placement == Placement::BottomEdgeAlignedLeft) x = anchor.X;
        if (placement == Placement::TopEdgeAlignedRight || placement == Placement::BottomEdgeAlignedRight) x = anchor.X + anchor.Width - w;
        if (options->exclusion && placement != Placement::Full)
        {
            auto avoid = target.TransformToVisual(nullptr).TransformBounds(*options->exclusion);
            if (x + w > avoid.X && x < avoid.X + avoid.Width && y + h > avoid.Y && y < avoid.Y + avoid.Height)
            {
                if (avoid.Y + avoid.Height + h <= size.Height) y = avoid.Y + avoid.Height;
                else if (avoid.Y >= h) y = avoid.Y - h;
                else if (avoid.X + avoid.Width + w <= size.Width) x = avoid.X + avoid.Width;
                else if (avoid.X >= w) x = avoid.X - w;
            }
        }
        presenter.Arrange({ std::clamp(x, 0.f, size.Width - w), std::clamp(y, 0.f, size.Height - h), w, h });
        if (flyout.IsOpen() && presenter.XamlRoot()) Node::node(presenter).draw(frame, 1);
    }
}

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    Controls::Control Flyout::CreatePresenter()
    {
        Controls::FlyoutPresenter view;
        if (auto style = FlyoutPresenterStyle()) view.Style(style);
        view.Content(Content());
        return view;
    }

    void Flyout::replaced(Property const& property, Object const& old, Object const& next)
    {
        Primitives::implementation::FlyoutBase::replaced(property, old, next);
        if (auto view = presenter.get().try_as<Controls::FlyoutPresenter>())
        {
            if (&property == &ContentDescriptor) view.Content(Content());
            if (&property == &FlyoutPresenterStyleDescriptor) view.Style(FlyoutPresenterStyle());
        }
    }
}

namespace winrt::Microsoft::UI::Xaml::Controls::Primitives::implementation
{
    using Handler = winrt::Windows::Foundation::EventHandler<mux::runtime::Object>;
    using Node = Xaml::implementation::UIElement;

    Controls::Control FlyoutBase::CreatePresenter() { return Controls::FlyoutPresenter{}; }

    void FlyoutBase::TryInvokeKeyboardAccelerator(Input::ProcessKeyboardAcceleratorEventArgs const& args)
    {
        tracking.check_thread();
        if (!args) throw hresult_invalid_argument();
        // Content can point back to this flyout through its ContextFlyout.
        if (processingAccelerators) return;
        processingAccelerators = true;
        struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ processingAccelerators };
        overridable().OnProcessKeyboardAccelerators(args);
    }

    void FlyoutBase::OnProcessKeyboardAccelerators(Input::ProcessKeyboardAcceleratorEventArgs const& args)
    {
        tracking.check_thread();
        if (!args) throw hresult_invalid_argument();
        // Closed flyouts have no presenter. Use their logical content without
        // opening the flyout or moving focus.
        if (auto flyout = get_strong().try_as<Controls::Flyout>())
        {
            if (auto content = flyout.Content()) content.TryInvokeKeyboardAccelerator(args);
        }
    }

    void FlyoutBase::ShowAttachedFlyout(Xaml::FrameworkElement const& value)
    {
        if (!value) throw hresult_invalid_argument();
        if (auto attached = GetAttachedFlyout(value)) attached.ShowAt(value);
    }

    void FlyoutBase::ShowAt(Xaml::FrameworkElement const& value)
    {
        ShowAt(value, nullptr);
    }

    void FlyoutBase::ShowAt(Xaml::DependencyObject const& target, Primitives::FlyoutShowOptions const& options)
    {
        auto value = target.try_as<Xaml::FrameworkElement>();
        if (!value) throw hresult_invalid_argument();
        if (IsOpen() || opening || closing) return;
        position.reset();
        exclusion.reset();
        placement.reset();
        mode = ShowMode();
        if (options)
        {
            if (auto point = options.Position()) position = point.Value();
            if (auto rect = options.ExclusionRect()) exclusion = rect.Value();
            if (options.Placement() != FlyoutPlacementMode::Auto) placement = options.Placement();
            if (options.ShowMode() != FlyoutShowMode::Auto) mode = options.ShowMode();
        }
        auto owner = Node::node(value).host();
        if (!owner || owner->closing) throw hresult_illegal_method_call();
        auto sender = get_strong().as<Primitives::FlyoutBase>();
        root = value.XamlRoot();
        opening = true;
        try
        {
            update(TargetDescriptor, Source::Inherited, value);
            raise<Handler>(L"Microsoft.UI.Xaml.Controls.Primitives.FlyoutBase.Opening", sender, Object{ nullptr });
            auto view = sender.as<Primitives::IFlyoutBaseOverrides>().CreatePresenter();
            if (!view || view.XamlRoot() || Node::node(value).host() != owner || owner->closing)
                throw hresult_invalid_argument();
            presenter = view;
            owner->overlays.push_back({ sender, view, owner->focused });
            Node::node(view).connect(root.get());
            if (presenter.get())
            {
                owner->invalidate();
                update(IsOpenDescriptor, Source::Inherited, box_value(true));
            }
            opening = false;
        }
        catch (...)
        {
            opening = false;
            close(true);
            throw;
        }
        if (IsOpen() && AllowFocusOnInteraction() && Node::node(value).host() == owner &&
            (mode == FlyoutShowMode::Auto || mode == FlyoutShowMode::Standard)) owner->navigate(false, true);
        if (IsOpen())
        {
            Xaml::implementation::ElementSoundPlayer::request(Xaml::ElementSoundKind::Show, sender);
            raise<Handler>(L"Microsoft.UI.Xaml.Controls.Primitives.FlyoutBase.Opened", sender, Object{ nullptr });
        }
    }

    void FlyoutBase::close(bool force)
    {
        if (closing) { detaching |= force; return; }
        if (!force && !IsOpen()) return;
        auto sender = get_strong().as<Primitives::FlyoutBase>();
        closing = true;
        struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ closing };
        detaching = force;
        if (!force)
        {
            using Args = Primitives::FlyoutBaseClosingEventArgs;
            auto args = make<FlyoutBaseClosingEventArgs>();
            raise<winrt::Windows::Foundation::TypedEventHandler<Primitives::FlyoutBase, Args>>(
                L"Microsoft.UI.Xaml.Controls.Primitives.FlyoutBase.Closing", sender, args);
            if (args.Cancel() && !detaching) return;
        }
        bool wasOpen = IsOpen();
        auto view = presenter.get();
        presenter = {};
        weak_ref<Xaml::UIElement> restore;
        if (auto current = root.get())
        {
            if (auto owner = get_self<Xaml::implementation::XamlRoot>(current)->host)
            {
                if (!owner->overlays.empty() && owner->overlays.back().flyout == sender)
                    restore = owner->overlays.back().previous;
                std::erase_if(owner->overlays, [&](auto const& item) { return item.flyout == sender; });
                owner->invalidate();
            }
        }
        if (view)
        {
            Node::node(view).connect(nullptr);
            if (auto content = view.try_as<Controls::ContentControl>()) content.Content(nullptr);
        }
        if (auto previous = restore.get(); !detaching && previous && previous.XamlRoot() == root.get())
            if (auto owner = Node::node(previous).host(); owner && !owner->closing && !owner->focused.get())
                owner->focus(previous, Xaml::FocusState::Programmatic);
        update(IsOpenDescriptor, Source::Inherited, box_value(false));
        if (wasOpen) Xaml::implementation::ElementSoundPlayer::request(Xaml::ElementSoundKind::Hide, sender);
        update(TargetDescriptor, Source::Inherited, std::nullopt);
        root = {};
        closing = false;
        dismissed();
        if (wasOpen) raise<Handler>(L"Microsoft.UI.Xaml.Controls.Primitives.FlyoutBase.Closed", sender, Object{ nullptr });
    }
}
