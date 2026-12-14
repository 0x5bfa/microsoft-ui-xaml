// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TeachingTip/TeachingTip.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InfoBar/BarResources.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ProgressBar/ProgressBrushes.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/TeachingTipAutomationPeer/TeachingTipAutomationPeer.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    void TeachingTip::UpdateDefaultBrushes()
    {
        ProgressBrushes brushes(*this);
        brushes.set(ForegroundDescriptor, L"TeachingTipForegroundBrush", { 228, 0, 0, 0 }, { 255, 255, 255, 255 });
        brushes.set(BackgroundDescriptor, L"TeachingTipBackgroundBrush", { 255, 252, 252, 252 }, { 255, 44, 44, 44 });
        brushes.set(BorderBrushDescriptor, L"TeachingTipBorderBrush", { 15, 0, 0, 0 }, { 51, 0, 0, 0 });
    }

    TeachingTip::TeachingTip()
    {
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::TeachingTip>())));
        initialize(DefaultStyleResourceUriDescriptor, bar_style_uri());
        initialize(TemplateSettingsDescriptor, Controls::TeachingTipTemplateSettings{});
        initialize(IsTabStopDescriptor, box_value(false));
        initialize(BorderThicknessDescriptor, box_value(Xaml::Thickness{ 1, 1, 1, 1 }));
        initialize(CornerRadiusDescriptor, box_value(Xaml::CornerRadius{ 8, 8, 8, 8 }));
        Loaded([weak = get_weak()](auto const&, auto const&)
        {
            if (auto tip = weak.get(); tip && tip->IsOpen()) tip->QueueOpenChange();
        });
        auto automationChanged = [weak = get_weak()](auto const&, auto const&)
        {
            if (auto tip = weak.get()) tip->UpdatePopupProperties();
        };
        RegisterPropertyChangedCallback(Automation::AutomationProperties::NameProperty(), automationChanged);
        RegisterPropertyChangedCallback(Automation::AutomationProperties::AutomationIdProperty(), automationChanged);
    }

    TeachingTip::Peer TeachingTip::OnCreateAutomationPeer()
    {
        return Automation::Peers::TeachingTipAutomationPeer(self().as<Controls::TeachingTip>());
    }

    void TeachingTip::paint(Surface& surface, Rect const& area, double alpha)
    {
        // All chrome belongs to the detached popup subtree, never to the inline anchor.
        if (Template()) ContentControl::paint(surface, area, alpha);
    }

    void TeachingTip::DisconnectTemplate()
    {
        m_sizeChanged.revoke();
        m_closeClick.revoke();
        m_altClick.revoke();
        m_actionClick.revoke();
        m_tailOcclusionGrid.set(nullptr);
        m_contentRootGrid.set(nullptr);
        m_nonHeroContentRootGrid.set(nullptr);
        m_heroContentBorder.set(nullptr);
        m_tailPolygon.set(nullptr);
        m_tailEdgeBorder.set(nullptr);
        m_rootElement.set(nullptr);
    }

    void TeachingTip::OnApplyTemplate()
    {
        ContentControl::OnApplyTemplate();
        DisconnectTemplate();
        auto container = GetTemplateChild(L"Container").try_as<Controls::Border>();
        if (!container) return;
        auto content = container.Child().try_as<Element>();
        if (!content) return;

        m_rootElement.set(content);
        m_tailOcclusionGrid.set(GetTemplateChild(L"TailOcclusionGrid").try_as<Controls::Grid>());
        m_contentRootGrid.set(GetTemplateChild(L"ContentRootGrid").try_as<Controls::Grid>());
        m_nonHeroContentRootGrid.set(GetTemplateChild(L"NonHeroContentRootGrid").try_as<Controls::Grid>());
        m_heroContentBorder.set(GetTemplateChild(L"HeroContentBorder").try_as<Controls::Border>());
        m_tailPolygon.set(GetTemplateChild(L"TailPolygon").try_as<Shapes::Polygon>());
        m_tailEdgeBorder.set(GetTemplateChild(L"TailEdgeBorder").try_as<Controls::Grid>());

        // Keep VSM and GetTemplateChild resolving the original template names
        // after reparenting the content into a separate popup tree.
        auto scope = get_self<Xaml::implementation::FrameworkElement>(container.as<Element>());
        auto remember = [&](auto&& visit, Visual const& current) -> void
        {
            if (auto part = current.try_as<Element>())
            {
                auto impl = get_self<Xaml::implementation::FrameworkElement>(part);
                if (impl->scopeRoot && part != content) return;
                if (!part.Name().empty())
                    scope->namedObjects[part.Name()] = [weak = make_weak(part)]() -> Object { return weak.get(); };
            }
            for (auto const& child : node(current).children()) visit(visit, child);
        };
        remember(remember, content);
        container.Child(nullptr);
        if (auto grid = m_tailOcclusionGrid.get())
            m_sizeChanged = grid.SizeChanged(auto_revoke, [weak = get_weak()](auto const&, auto const&)
            {
                if (auto tip = weak.get(); tip && tip->m_open && !tip->m_positioning)
                {
                    tip->m_placement = Mode::Auto;
                    if (!tip->PositionPopup()) tip->IsOpen(false);
                }
            });

        if (auto grid = m_contentRootGrid.get())
        {
            Automation::AutomationProperties::SetLocalizedLandmarkType(grid, bar_resource(L"TeachingTipCustomLandmarkName", L"Tip"));
            UpdateShadow();
            UpdateElevation(grid, m_contentElevation);
        }

        UpdateElevation(m_tailPolygon.get(), m_tailElevation);
        auto close = [weak = get_weak()](auto const&, auto const&)
        {
            if (auto tip = weak.get())
            {
                using Handler = winrt::Windows::Foundation::TypedEventHandler<Controls::TeachingTip, Object>;
                tip->raise<Handler>(L"Microsoft.UI.Xaml.Controls.TeachingTip.CloseButtonClick",
                    tip->self().as<Controls::TeachingTip>(), nullptr);
                tip->m_reason = Reason::CloseButton;
                tip->IsOpen(false);
            }
        };
        if (auto button = GetTemplateChild(L"CloseButton").try_as<Controls::Button>())
            m_closeClick = button.Click(auto_revoke, close);
        if (auto alternate = GetTemplateChild(L"AlternateCloseButton").try_as<Controls::Button>())
        {
            Automation::AutomationProperties::SetName(alternate, bar_resource(L"TeachingTipAlternateCloseButtonName", L"Close"));
            Controls::ToolTip tooltip;
            tooltip.Content(box_value(bar_resource(L"TeachingTipAlternateCloseButtonTooltip", L"Close")));
            Controls::ToolTipService::SetToolTip(alternate, tooltip);
            m_altClick = alternate.Click(auto_revoke, close);
        }
        if (auto action = GetTemplateChild(L"ActionButton").try_as<Controls::Button>())
        {
            m_actionClick = action.Click(auto_revoke, [weak = get_weak()](auto const&, auto const&)
            {
                if (auto tip = weak.get())
                {
                    using Handler = winrt::Windows::Foundation::TypedEventHandler<Controls::TeachingTip, Object>;
                    tip->raise<Handler>(L"Microsoft.UI.Xaml.Controls.TeachingTip.ActionButtonClick",
                        tip->self().as<Controls::TeachingTip>(), nullptr);
                }
            });
        }
        UpdateText();
        UpdateButtonsState();
        UpdateIcon();
        UpdateHero(HeroContentPlacement());
        OnContentChanged(nullptr, Content());
    }

    void TeachingTip::UpdateElevation(Visual const& part, float value)
    {
        if (!part) return;
        auto offset = part.Translation();
        offset.z = value;
        part.Translation(offset);
    }

    void TeachingTip::UpdateShadow()
    {
        if (auto grid = m_contentRootGrid.get())
        {
            if (!m_shadow) grid.Shadow(nullptr);
            else if (!grid.Shadow()) grid.Shadow(Media::ThemeShadow{});
        }
    }

    void TeachingTip::AttachTarget()
    {
        m_targetUnloaded.revoke();
        m_targetLayout.revoke();
        auto target = Target();
        if (!target || target == element()) return;
        m_targetUnloaded = target.Unloaded(auto_revoke, [weak = get_weak()](auto const&, auto const&)
        {
            if (auto tip = weak.get()) tip->RequestClose(true);
        });
        if (!m_follow) return;
        m_targetLayout = target.LayoutUpdated(auto_revoke, [weak = get_weak()](auto const&, auto const&)
        {
            if (auto tip = weak.get(); tip && tip->m_open && tip->Target() &&
                tip->m_targetBounds != node(tip->Target()).absolute())
            {
                tip->m_placement = Mode::Auto;
                if (!tip->PositionPopup()) tip->IsOpen(false);
            }
        });
    }

    void TeachingTip::loaded(bool live, bool deferred)
    {
        ContentControl::loaded(live, deferred);
        if (!live && (m_open || IsOpen())) RequestClose(true);
    }

    void TeachingTip::replaced(Property const& key, Object const& old, Object const& next)
    {
        if (&key == &TemplateDescriptor)
        {
            if (m_open) RequestClose(true);
            DisconnectTemplate();
        }
        if (applied && !Template() && (&key == &ContentDescriptor || &key == &ContentTemplateDescriptor ||
            &key == &ContentTemplateSelectorDescriptor))
        {
            // Keep the bound presenter in the popup when content changes.
            Control::replaced(key, old, next);
            if (&key == &ContentDescriptor) overridable().OnContentChanged(old, next);
            else if (&key == &ContentTemplateDescriptor)
                overridable().OnContentTemplateChanged(old.try_as<Xaml::DataTemplate>(), next.try_as<Xaml::DataTemplate>());
            else overridable().OnContentTemplateSelectorChanged(old.try_as<Controls::DataTemplateSelector>(),
                next.try_as<Controls::DataTemplateSelector>());
            return;
        }
        ContentControl::replaced(key, old, next);
        if (&key == &ActualThemeDescriptor && applied && !Template()) UpdateDefaultBrushes();
        if (&key == &IsOpenDescriptor)
        {
            if (!m_detaching) QueueOpenChange();
            return;
        }
        if (&key == &TargetDescriptor) AttachTarget();
        if (&key == &TitleDescriptor || &key == &SubtitleDescriptor)
        {
            auto control = self().as<Controls::TeachingTip>();
            bool title = &key == &TitleDescriptor;
            auto visibility = [&] { return title ? Hooks::GetTitleVisibility(control) : Hooks::GetSubtitleVisibility(control); };
            auto before = visibility();
            UpdateText();
            UpdatePopupProperties();
            if (before != visibility()) Notify(title ? Hooks::onTitleVisibility : Hooks::onSubtitleVisibility);
        }
        if (&key == &ActionButtonContentDescriptor || &key == &CloseButtonContentDescriptor || &key == &IsLightDismissEnabledDescriptor)
            UpdateButtonsState();
        if (&key == &IsLightDismissEnabledDescriptor) UpdateLightDismiss();
        if (&key == &IconSourceDescriptor) UpdateIcon();
        if (&key == &HeroContentPlacementDescriptor) UpdateHero(HeroContentPlacement());
        if (&key == &HeroContentDescriptor && applied && !Template())
            if (auto hero = m_heroContentBorder.get()) hero.Child(HeroContent());
        if (&key == &TargetDescriptor || &key == &PreferredPlacementDescriptor || &key == &PlacementMarginDescriptor ||
            &key == &ShouldConstrainToRootBoundsDescriptor || &key == &FlowDirectionDescriptor ||
            &key == &TailVisibilityDescriptor || &key == &HeroContentDescriptor || &key == &HeroContentPlacementDescriptor)
        {
            m_placement = Mode::Auto;
            if (m_open && !PositionPopup()) IsOpen(false);
        }
    }
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    Automation::WindowInteractionState TeachingTipAutomationPeer::InteractionState()
    {
        using State = Automation::WindowInteractionState;
        auto tip = Tip();
        if (!tip) return State::BlockedByModalWindow;
        if (get_self<Controls::implementation::TeachingTip>(tip)->IsIdle())
            return tip.IsOpen() ? State::ReadyForUserInteraction : State::BlockedByModalWindow;
        return tip.IsOpen() ? State::Running : State::Closing;
    }
}
