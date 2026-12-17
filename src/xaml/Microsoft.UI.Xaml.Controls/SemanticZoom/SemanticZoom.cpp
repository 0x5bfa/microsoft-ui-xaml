// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/SemanticZoom/SemanticZoom.h"
#include "xaml/Microsoft.UI.Xaml.Controls/SemanticZoom/SemanticZoomLocation.h"
#include "xaml/Microsoft.UI.Xaml.Controls/SemanticZoom/SemanticZoomViewChangedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Automation.Peers/SemanticZoomAutomationPeer/SemanticZoomAutomationPeer.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    SemanticZoom::Peer SemanticZoom::OnCreateAutomationPeer()
    {
        return make<Automation::Peers::implementation::SemanticZoomAutomationPeer>(self().as<Controls::SemanticZoom>());
    }

    SemanticZoom::Visual SemanticZoom::default_content()
    {
        Controls::Grid grid;
        for (auto name : { L"ZoomedInPresenter", L"ZoomedOutPresenter" })
        {
            Controls::ContentPresenter item;
            item.Name(name);
            grid.Children().Append(item);
        }
        return grid;
    }

    void SemanticZoom::OnApplyTemplate()
    {
        auto bind = [&](hstring const& name, Identifier const& key)
        {
            auto part = GetTemplateChild(name).try_as<Element>();
            if (auto presenter = part.try_as<Controls::ContentPresenter>())
                template_binding(presenter, Controls::ContentPresenter::ContentProperty(), key);
            return part;
        };
        inside = bind(L"ZoomedInPresenter", ZoomedInViewProperty());
        outside = bind(L"ZoomedOutPresenter", ZoomedOutViewProperty());
        click.revoke();
        auto button = GetTemplateChild(L"ZoomOutButton").try_as<Controls::Button>();
        zoomOut = button;
        if (button)
            click = button.Click(auto_revoke, [weak = get_weak()](auto&&, auto&&)
            {
                if (auto view = weak.get(); view && view->IsZoomedInViewActive() && view->CanChangeViews())
                    view->ToggleActiveView();
            });
        if (auto part = GetTemplateChild(L"ScrollViewer").try_as<Controls::ScrollViewer>())
        {
            part.BringIntoViewOnFocusChange(false);
            part.ZoomMode(Controls::ZoomMode::Disabled);
        }
        if (pending)
        {
            pending = false;
            switch_views();
        }
        else update_state(false);
    }

    void SemanticZoom::replacing(Property const& key, Object const& old, Object const& value)
    {
        Control::replacing(key, old, value);
        if (&key == &IsZoomedInViewActiveDescriptor && (!CanChangeViews() || switching))
            throw hresult_illegal_method_call();
        if ((&key == &ZoomedInViewDescriptor || &key == &ZoomedOutViewDescriptor) && value)
        {
            auto info = value.as<ISemanticZoomInformation>();
            if (info.SemanticZoomOwner()) throw hresult_invalid_argument();
        }
    }

    void SemanticZoom::replaced(Property const& key, Object const& old, Object const& value)
    {
        Control::replaced(key, old, value);
        if (&key == &ZoomedInViewDescriptor || &key == &ZoomedOutViewDescriptor)
        {
            if (auto previous = old.try_as<ISemanticZoomInformation>())
            {
                previous.SemanticZoomOwner(nullptr);
                previous.IsActiveView(false);
                previous.IsZoomedInView(true);
            }
            if (auto current = value.try_as<ISemanticZoomInformation>())
            {
                bool zoomedIn = &key == &ZoomedInViewDescriptor;
                current.SemanticZoomOwner(self().as<Controls::SemanticZoom>());
                current.IsZoomedInView(zoomedIn);
                current.IsActiveView(zoomedIn == IsZoomedInViewActive());
            }
        }
        if (&key == &IsZoomedInViewActiveDescriptor)
        {
            if (applied) switch_views();
            else pending = !pending;
            if (auto current = peer.get())
            {
                using State = Automation::ToggleState;
                bool active = IsZoomedInViewActive();
                current.RaisePropertyChangedEvent(Automation::TogglePatternIdentifiers::ToggleStateProperty(),
                    box_value(active ? State::Off : State::On), box_value(active ? State::On : State::Off));
            }
        }
        if (&key == &CanChangeViewsDescriptor || &key == &IsZoomOutButtonEnabledDescriptor) update_state(true);
    }

    void SemanticZoom::ToggleActiveView()
    {
        if (!CanChangeViews()) throw hresult_illegal_method_call();
        IsZoomedInViewActive(!IsZoomedInViewActive());
    }

    void SemanticZoom::switch_views()
    {
        switching = true;
        struct Reset { bool& value; ~Reset() { value = false; } } reset{ switching };
        bool zoomOutNow = !IsZoomedInViewActive();
        auto source = zoomOutNow ? ZoomedInView() : ZoomedOutView();
        auto destination = zoomOutNow ? ZoomedOutView() : ZoomedInView();
        auto from = make<SemanticZoomLocation>();
        auto to = make<SemanticZoomLocation>();
        if (source) source.InitializeViewChange();
        if (destination) destination.InitializeViewChange();
        if (source) source.StartViewChangeFrom(from, to);
        auto first = source.try_as<Visual>(), last = destination.try_as<Visual>();
        if (first && last && node(first).visual_parent() && node(last).visual_parent())
            to.Bounds(first.TransformToVisual(last).TransformBounds(from.Bounds()));
        if (destination) destination.StartViewChangeTo(from, to);
        auto args = make<SemanticZoomViewChangedEventArgs>();
        args.IsSourceZoomedInView(zoomOutNow);
        args.SourceItem(from);
        args.DestinationItem(to);
        raise<SemanticZoomViewChangedEventHandler>(L"Microsoft.UI.Xaml.Controls.SemanticZoom.ViewChangeStarted", self(), args);
        if (source) source.IsActiveView(false);
        if (destination) destination.IsActiveView(true);
        update_state(true);
        if (source) source.CompleteViewChangeFrom(args.SourceItem(), args.DestinationItem());
        if (destination) destination.CompleteViewChangeTo(args.SourceItem(), args.DestinationItem());
        raise<SemanticZoomViewChangedEventHandler>(L"Microsoft.UI.Xaml.Controls.SemanticZoom.ViewChangeCompleted", self(), args);
        if (source) source.CompleteViewChange();
        if (destination) destination.CompleteViewChange();
    }

    void SemanticZoom::update_state(bool transitions)
    {
        auto control = self().as<Controls::Control>();
        auto in = IsZoomedInViewActive();
        auto visible = [](bool show) { return show ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed; };
        if (auto part = inside.get()) part.Visibility(visible(in));
        if (auto part = outside.get()) part.Visibility(visible(!in));
        auto showButton = in && CanChangeViews() && IsZoomOutButtonEnabled();
        if (auto part = zoomOut.get()) part.Visibility(visible(showButton));
        VisualStateManager::GoToState(control, in ? L"ZoomInView" : L"ZoomOutView", transitions);
        VisualStateManager::GoToState(control, showButton ? L"ZoomOutButtonVisible" : L"ZoomOutButtonHidden", transitions);
    }

    bool SemanticZoom::select(bool zoomIn)
    {
        if (!IsEnabled() || !CanChangeViews() || switching || zoomIn == IsZoomedInViewActive()) return false;
        IsZoomedInViewActive(zoomIn);
        return true;
    }

    void SemanticZoom::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        if (!(GetKeyState(VK_CONTROL) & 0x8000)) return;
        using Key = mux::runtime::Key;
        if (args.Key() == Key::Subtract || int(args.Key()) == VK_OEM_MINUS) args.Handled(select(false));
        if (args.Key() == Key::Add || int(args.Key()) == VK_OEM_PLUS) args.Handled(select(true));
    }

    void SemanticZoom::OnPointerWheelChanged(Input::PointerRoutedEventArgs const& args)
    {
        using Keys = mux::runtime::Modifiers;
        if ((args.KeyModifiers() & Keys::Control) == Keys::None) return;
        auto delta = args.GetCurrentPoint(self()).Properties().MouseWheelDelta();
        if (delta) args.Handled(select(delta > 0));
    }

    void SemanticZoom::OnManipulationDelta(Input::ManipulationDeltaRoutedEventArgs const& args)
    {
        auto factor = args.Cumulative().Scale;
        if (factor < .95f || factor > 1.05f) args.Handled(select(factor > 1));
    }

    bool SemanticZoom::DefaultIsZoomedInViewActive() { return true; }

    bool SemanticZoom::DefaultCanChangeViews() { return true; }

    bool SemanticZoom::DefaultIsZoomOutButtonEnabled() { return true; }
}
