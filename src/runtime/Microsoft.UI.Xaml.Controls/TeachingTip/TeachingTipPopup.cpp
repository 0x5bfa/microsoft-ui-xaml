// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TeachingTip/TeachingTip.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InfoBar/BarResources.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TeachingTip/TeachingTipClosedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TeachingTip/TeachingTipClosingEventArgs.mux.h"
#include <winrt/Windows.ApplicationModel.h>
#include "Controls.TeachingTipOpenedEventArgs.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        template<typename Args>
        using TipHandler = winrt::Windows::Foundation::TypedEventHandler<Controls::TeachingTip, Args>;

        hstring notification(hstring const& title)
        {
            hstring appName;
            try { appName = winrt::Windows::ApplicationModel::Package::Current().DisplayName(); }
            catch (hresult_error const&) {} // Unpackaged process.
            auto format = appName.empty() ?
                bar_resource(L"TeachingTipNotificationWithoutAppName", L"Press F6 to go to new notification, %1!s!.") :
                bar_resource(L"TeachingTipNotification", L"Press F6 to go to new notification from %1!s!, %2!s!.");
            DWORD_PTR values[]{ reinterpret_cast<DWORD_PTR>(appName.empty() ? title.c_str() : appName.c_str()),
                reinterpret_cast<DWORD_PTR>(title.c_str()) };
            wchar_t* buffer{};
            auto length = FormatMessageW(FORMAT_MESSAGE_FROM_STRING | FORMAT_MESSAGE_ARGUMENT_ARRAY |
                FORMAT_MESSAGE_ALLOCATE_BUFFER, format.c_str(), 0, 0, reinterpret_cast<wchar_t*>(&buffer), 0,
                reinterpret_cast<va_list*>(values));
            std::unique_ptr<wchar_t, decltype(&LocalFree)> storage(buffer, LocalFree);
            return length ? hstring(buffer, length) : title;
        }
    }

    void TeachingTip::UpdateIdle()
    {
        bool idle = IsIdle();
        if (std::exchange(m_idle, idle) != idle) Notify(Hooks::onIdleStatus);
    }

    void TeachingTip::QueueOpenChange()
    {
        if (m_queued || m_detaching) return;
        m_queued = true;
        auto change = [weak = get_weak()]
        {
            if (auto tip = weak.get())
            {
                tip->m_queued = false;
                if (tip->m_detaching) return;
                if (tip->IsOpen())
                {
                    if (tip->m_closing)
                    {
                        // Ignore a second request until the closing event and animation finish.
                        tip->IsOpen(false);
                    }
                    else if (!tip->m_open && tip->XamlRoot()) tip->Open();
                }
                else if (tip->m_open && !tip->m_closing) tip->RequestClose();
                tip->Notify(Hooks::onOpenedStatus);
            }
        };
        if (auto owner = host(); owner && owner->composition)
        {
            // Resolve the target bounds after this layout pass, on the next frame.
            auto token = std::make_shared<event_token>();
            *token = Media::CompositionTarget::Rendering([change, token](auto const&, auto const&)
            {
                Media::CompositionTarget::Rendering(*token);
                change();
            });
        }
        else
        {
            auto queue = DispatcherQueue();
            if (!queue || !queue.TryEnqueue(change)) change();
        }
    }

    void TeachingTip::Open()
    {
        ApplyTemplate();
        auto content = m_rootElement.get();
        auto xamlRoot = XamlRoot();
        if (!xamlRoot || !IsOpen() || m_open) return;
        if (!content)
        {
            IsOpen(false);
            return;
        }
        m_placement = Mode::Auto;
        m_reason = Reason::Programmatic;
        AttachTarget();
        auto size = xamlRoot.Size();
        content.Measure(size);
        auto desired = content.DesiredSize();
        content.Arrange({ 0, 0, desired.Width, desired.Height });
        if (!PositionPopup())
        {
            auto args = make_self<TeachingTipClosingEventArgs>(m_reason, nullptr);
            raise<TipHandler<Controls::TeachingTipClosingEventArgs>>(L"Microsoft.UI.Xaml.Controls.TeachingTip.Closing",
                self().as<Controls::TeachingTip>(), args.as<Controls::TeachingTipClosingEventArgs>());
            args->Complete();
            RaiseClosed();
            IsOpen(false);
            return;
        }
        if (!IsOpen() || xamlRoot != XamlRoot()) return;
        if (auto owner = host()) m_previousFocus = owner->focused;
        m_open = true;
        try
        {
            ShowPopup();
            if (!m_open) return;
            m_rootChanged = xamlRoot.Changed(auto_revoke, [weak = get_weak()](auto const&, auto const&)
            {
                if (auto tip = weak.get(); tip && tip->m_open)
                {
                    tip->m_placement = Mode::Auto;
                    if (!tip->PositionPopup()) tip->IsOpen(false);
                }
            });
            m_themeChanged = element().ActualThemeChanged(auto_revoke, [weak = get_weak()](auto const&, auto const&)
            {
                if (auto tip = weak.get()) tip->UpdatePopupProperties();
            });
            if (auto rootContent = xamlRoot.Content())
                m_rootKey = rootContent.PreviewKeyDown(auto_revoke, [weak = get_weak()](auto const&, Input::KeyRoutedEventArgs const& args)
                {
                    if (auto tip = weak.get()) tip->OnKey(args, false);
                });
            m_tipKey = content.PreviewKeyDown(auto_revoke, [weak = get_weak()](auto const&, Input::KeyRoutedEventArgs const& args)
            {
                if (auto tip = weak.get()) tip->OnKey(args, true);
            });
            UpdateButtonsState();
            UpdatePopupProperties();
            Announce(true);
            if (IsLightDismissEnabled()) FocusTip(Xaml::FocusState::Programmatic);
            else if (auto previous = m_previousFocus.get()) previous.Focus(Xaml::FocusState::Programmatic);
            if (m_open && !m_closing) Animate(true);
        }
        catch (...)
        {
            FinishClose();
            throw;
        }
    }

    bool TeachingTip::PositionPopup()
    {
        if (m_positioning || !XamlRoot()) return true;
        struct Reset { bool& value; ~Reset() { value = false; } } reset{ m_positioning };
        m_positioning = true;
        auto target = Target();
        if (target)
        {
            if (target.XamlRoot() && target.XamlRoot() != XamlRoot()) return false;
            m_targetBounds = node(target).absolute();
        }
        auto oldX = m_horizontalOffset;
        auto oldY = m_verticalOffset;
        if (target ? PositionTargetedPopup() : PositionUntargetedPopup()) return false;
        if (auto popup = m_popup.get())
        {
            popup.HorizontalOffset(m_horizontalOffset);
            popup.VerticalOffset(m_verticalOffset);
        }
        if (m_flyout.get())
        {
            auto content = m_rootElement.get();
            Controls::Canvas::SetLeft(content, m_horizontalOffset);
            Controls::Canvas::SetTop(content, m_verticalOffset);
        }
        if (m_open && (oldX != m_horizontalOffset || oldY != m_verticalOffset)) Notify(Hooks::onOffset);
        return true;
    }

    void TeachingTip::ShowPopup()
    {
        auto content = m_rootElement.get();
        if (auto factory = try_get_activation_factory<Primitives::Popup>())
        {
            auto popup = factory.ActivateInstance<Primitives::Popup>();
            popup.XamlRoot(XamlRoot());
            popup.ShouldConstrainToRootBounds(ShouldConstrainToRootBounds());
            popup.Child(content);
            m_popup.set(popup);
            popup.HorizontalOffset(m_horizontalOffset);
            popup.VerticalOffset(m_verticalOffset);
            m_popupClosed = popup.Closed(auto_revoke, [weak = get_weak()](auto const&, auto const&)
            {
                if (auto tip = weak.get()) tip->RequestClose(true);
            });

            // A separate light-dismiss popup lets us cancel or defer closing
            // before the tip itself disappears.
            auto indicator = factory.ActivateInstance<Primitives::Popup>();
            indicator.XamlRoot(XamlRoot());
            indicator.Child(Controls::Grid{});
            m_lightDismissPopup.set(indicator);
            UpdateLightDismiss();
            indicator.IsOpen(true);
            popup.IsOpen(true);
            Notify(Hooks::onOffset);
            return;
        }

        // Use the host's overlay stack when it only exposes Flyout presenters.
        Controls::Canvas canvas;
        canvas.Children().Append(content);
        Controls::Canvas::SetLeft(content, m_horizontalOffset);
        Controls::Canvas::SetTop(content, m_verticalOffset);
        Controls::Flyout flyout;
        flyout.Placement(Primitives::FlyoutPlacementMode::Full);
        flyout.Content(canvas);
        m_flyout.set(flyout);
        m_closingFlyout = flyout.Closing(auto_revoke,
            [weak = get_weak()](auto const&, Primitives::FlyoutBaseClosingEventArgs const& args)
        {
            if (auto tip = weak.get(); tip && tip->m_open)
            {
                args.Cancel(true);
                tip->LightDismiss();
            }
        });
        m_closedFlyout = flyout.Closed(auto_revoke, [weak = get_weak()](auto const&, auto const&)
        {
            if (auto tip = weak.get()) tip->RequestClose(true);
        });
        m_dismissPointer = canvas.PointerPressed(auto_revoke,
            [weak = get_weak()](Object const& sender, Input::PointerRoutedEventArgs const& args)
        {
            if (auto tip = weak.get(); tip && args.OriginalSource() == sender && tip->IsLightDismissEnabled())
            {
                args.Handled(true);
                tip->LightDismiss();
            }
        });
        flyout.ShowAt(element());
        Notify(Hooks::onOffset);
    }

    void TeachingTip::UpdateLightDismiss()
    {
        auto indicator = m_lightDismissPopup.get();
        if (!indicator) return;
        m_dismissClosed.revoke();
        indicator.IsLightDismissEnabled(IsLightDismissEnabled());
        if (IsLightDismissEnabled())
            m_dismissClosed = indicator.Closed(auto_revoke, [weak = get_weak()](auto const&, auto const&)
            {
                if (auto tip = weak.get()) tip->LightDismiss();
            });
    }

    void TeachingTip::LightDismiss()
    {
        if (m_open && IsOpen() && IsLightDismissEnabled())
        {
            m_reason = Reason::LightDismiss;
            IsOpen(false);
        }
    }

    void TeachingTip::RequestClose(bool force)
    {
        if (force)
        {
            if (m_detaching) return;
            m_detaching = true;
            if (IsOpen()) IsOpen(false);
            FinishClose();
            m_detaching = false;
            return;
        }
        if (!m_open || m_closing) return;
        m_closing = true;
        m_animating = false;
        UpdateIdle();
        auto args = make_self<TeachingTipClosingEventArgs>(m_reason, [weak = get_weak(), generation = ++m_generation](bool cancel)
        {
            auto tip = weak.get();
            if (!tip || tip->m_generation != generation || !tip->m_open) return;
            if (!cancel) tip->Animate(false);
            else
            {
                tip->m_closing = false;
                tip->UpdateIdle();
                tip->m_reason = Reason::Programmatic;
                tip->IsOpen(true);
                if (auto indicator = tip->m_lightDismissPopup.get(); indicator && !indicator.IsOpen()) indicator.IsOpen(true);
            }
        });
        try
        {
            raise<TipHandler<Controls::TeachingTipClosingEventArgs>>(L"Microsoft.UI.Xaml.Controls.TeachingTip.Closing",
                self().as<Controls::TeachingTip>(), args.as<Controls::TeachingTipClosingEventArgs>());
            args->Complete();
        }
        catch (...)
        {
            ++m_generation;
            m_closing = false;
            UpdateIdle();
            if (m_open) IsOpen(true);
            throw;
        }
    }

    void TeachingTip::FinishClose()
    {
        if (!std::exchange(m_open, false)) return;
        ++m_generation;
        m_rootChanged.revoke();
        m_rootKey.revoke();
        m_tipKey.revoke();
        m_themeChanged.revoke();
        m_dismissPointer.revoke();
        m_popupClosed.revoke();
        m_dismissClosed.revoke();
        m_closingFlyout.revoke();
        m_closedFlyout.revoke();
        if (auto popup = m_popup.get())
        {
            popup.IsOpen(false);
            popup.Child(nullptr);
            popup.XamlRoot(nullptr);
            m_popup.set(nullptr);
        }
        if (auto indicator = m_lightDismissPopup.get())
        {
            indicator.IsOpen(false);
            indicator.Child(nullptr);
            indicator.XamlRoot(nullptr);
            m_lightDismissPopup.set(nullptr);
        }
        if (auto flyout = m_flyout.get())
        {
            flyout.Hide();
            if (auto canvas = flyout.Content().try_as<Controls::Canvas>()) canvas.Children().Clear();
            flyout.Content(nullptr);
            m_flyout.set(nullptr);
        }
        if (auto grid = m_tailOcclusionGrid.get(); grid && node(grid).compositionVisual)
        {
            auto view = node(grid).GetVisualInternal();
            view.StopAnimation(L"Scale");
            view.Scale({ 1, 1, 1 });
        }
        m_animating = m_closing = false;
        UpdateIdle();
        if (std::exchange(m_placement, Mode::Auto) != Mode::Auto) Notify(Hooks::onEffectivePlacement);
        RaiseClosed();
        if (m_reason == Reason::CloseButton)
            if (auto previous = m_previousFocus.get()) previous.Focus(Xaml::FocusState::Programmatic);
        m_previousFocus = {};
        Announce(false);
    }

    void TeachingTip::RaiseClosed()
    {
        raise<TipHandler<Controls::TeachingTipClosedEventArgs>>(L"Microsoft.UI.Xaml.Controls.TeachingTip.Closed",
            self().as<Controls::TeachingTip>(), make<TeachingTipClosedEventArgs>(m_reason));
    }

    void TeachingTip::UpdatePopupProperties()
    {
        using AP = Automation::AutomationProperties;
        auto content = m_rootElement.get();
        if (!content) return;
        auto popup = m_popup.get();
        Element surface = popup ? popup.as<Element>() : content;
        auto name = AP::GetName(self());
        AP::SetName(surface, name.empty() ? Title() : name);
        AP::SetAutomationId(surface, AP::GetAutomationId(self()));
        surface.RequestedTheme(ActualTheme());
    }

    void TeachingTip::Announce(bool opened)
    {
        auto current = peer.get();
        if (!current) return;
        using namespace Automation::Peers;
        if (opened)
        {
            auto name = Automation::AutomationProperties::GetName(self());
            current.RaiseNotificationEvent(AutomationNotificationKind::Other, AutomationNotificationProcessing::CurrentThenMostRecent,
                notification(name.empty() ? Title() : name), L"TeachingTipOpenedActivityId");
        }
        auto eventId = opened ? AutomationEvents::WindowOpened : AutomationEvents::WindowClosed;
        if (IsLightDismissEnabled() && Peer::ListenerExists(eventId)) current.RaiseAutomationEvent(eventId);
    }

    bool TeachingTip::FocusTip(Xaml::FocusState state)
    {
        if (IsLightDismissEnabled())
        {
            auto first = [&](auto&& find, Visual const& item) -> bool
            {
                if (!item || item.Visibility() != Xaml::Visibility::Visible) return false;
                auto control = item.try_as<Controls::Control>();
                if (control && control.IsTabStop() && control.IsEnabled() && control.Focus(state)) return true;
                for (auto const& child : node(item).children()) if (find(find, child)) return true;
                return false;
            };
            if (first(first, m_rootElement.get())) return true;
        }
        auto close = GetTemplateChild(CloseButtonContent() ? L"CloseButton" : L"AlternateCloseButton").try_as<Controls::Button>();
        return close && close.Visibility() == Xaml::Visibility::Visible && close.Focus(state);
    }

    void TeachingTip::OnKey(Input::KeyRoutedEventArgs const& args, bool fromPopup)
    {
        using Key = winrt::Windows::System::VirtualKey;
        if (args.Handled() || !m_open) return;
        if (args.Key() == Key::Escape && IsLightDismissEnabled())
        {
            args.Handled(true);
            LightDismiss();
        }
        else if (args.Key() == Key::F6)
        {
            if (fromPopup)
            {
                if (auto previous = m_previousFocus.get())
                    args.Handled(previous.Focus(Xaml::FocusState::Programmatic));
            }
            else
            {
                if (auto owner = host()) m_previousFocus = owner->focused;
                args.Handled(FocusTip(Xaml::FocusState::Keyboard));
            }
        }
    }

    void TeachingTip::Animate(bool expanding)
    {
        auto generation = ++m_generation;
        auto grid = m_tailOcclusionGrid.get();
        BOOL enabled = TRUE;
        SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &enabled, 0);
        auto duration = expanding ? m_expandDuration : m_contractDuration;
        if (!enabled || !grid || !host() || !host()->composition || duration <= Hooks::Duration::zero())
        {
            AnimationCompleted(expanding, generation);
            return;
        }
        m_animating = true;
        UpdateIdle();
        if (generation != m_generation) return;
        auto view = node(grid).GetVisualInternal();
        auto compositor = view.Compositor();
        auto batch = compositor.CreateScopedBatch(UI::Composition::CompositionBatchTypes::Animation);
        auto easing = expanding ? m_expandEasing.get() : m_contractEasing.get();
        if (!easing)
            easing = expanding ? compositor.CreateCubicBezierEasingFunction({ .1f, .9f }, { .2f, 1.f }) :
                compositor.CreateCubicBezierEasingFunction({ .7f, 0.f }, { 1.f, .5f });
        auto scale = compositor.CreateVector3KeyFrameAnimation();
        scale.Duration(duration);
        Vector smallScale{ 20.f / std::max(float(grid.ActualWidth()), 1.f), 20.f / std::max(float(grid.ActualHeight()), 1.f), 1 };
        Vector normal{ 1, 1, 1 };
        scale.InsertKeyFrame(0, expanding ? Vector{ std::min(.01f, smallScale.x), std::min(.01f, smallScale.y), 1 } : normal);
        scale.InsertKeyFrame(1, expanding ? normal : smallScale, easing);
        view.StartAnimation(L"Scale", scale);
        if (auto body = m_contentRootGrid.get())
        {
            auto visual = node(body).GetVisualInternal();
            auto elevation = compositor.CreateScalarKeyFrameAnimation();
            elevation.Duration(duration);
            elevation.InsertKeyFrame(0, expanding ? .01f : m_contentElevation);
            elevation.InsertKeyFrame(1, expanding ? m_contentElevation : .01f, easing);
            visual.StartAnimation(L"Offset.Z", elevation);
        }
        batch.Completed([weak = get_weak(), expanding, generation](auto const&, auto const&)
        {
            if (auto tip = weak.get()) tip->AnimationCompleted(expanding, generation);
        });
        batch.End();
    }

    void TeachingTip::AnimationCompleted(bool expanding, uint64_t generation)
    {
        if (generation != m_generation) return;
        m_animating = false;
        UpdateIdle();
        if (!expanding) FinishClose();
        else if (m_open && IsOpen())
        {
            auto args = make<TeachingTipOpenedEventArgs>();
            raise<TipHandler<Controls::TeachingTipOpenedEventArgs>>(L"Microsoft.UI.Xaml.Controls.TeachingTip.Opened",
                self().as<Controls::TeachingTip>(), args);
        }
    }
}
