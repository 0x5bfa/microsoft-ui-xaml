// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/Expander/Expander.mux.h"
#include "Controls.ExpanderTemplateSettings.mux.g.h"
#include "controls/InfoBar/BarResources.h"
#include "runtime/AutomationProperty/AutomationProperty.mux.h"
#include "runtime/ExpanderAutomationPeer/ExpanderAutomationPeer.mux.h"
#include <UIAutomation.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    Expander::Expander()
    {
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::Expander>())));
        initialize(DefaultStyleResourceUriDescriptor, bar_style_uri());
        initialize(IsTabStopDescriptor, box_value(false));
        initialize(TemplateSettingsDescriptor, make<ExpanderTemplateSettings>());
    }

    Expander::Visual Expander::default_content()
    {
        Controls::Grid grid;
        get_self<Xaml::implementation::FrameworkElement>(grid.as<Element>())->scopeRoot = true;
        for (int i = 0; i < 2; ++i)
        {
            Controls::RowDefinition row;
            row.Height({ 1, GridUnitType::Auto });
            grid.RowDefinitions().Append(row);
        }
        Primitives::ToggleButton header;
        header.Name(L"ExpanderHeader");
        Automation::AutomationProperties::SetAutomationId(header, L"ExpanderToggleButton");
        template_binding(header, ContentTemplateProperty(), HeaderTemplateProperty());
        template_binding(header, ContentTemplateSelectorProperty(), HeaderTemplateSelectorProperty());
        template_binding(header, ContentProperty(), HeaderProperty());
        template_binding(header, IsEnabledProperty(), IsEnabledProperty());
        header.IsChecked(IsExpanded());
        grid.Children().Append(header);

        Controls::Border clip, content;
        clip.Name(L"ExpanderContentClip");
        content.Name(L"ExpanderContent");
        template_binding(content, Controls::Border::PaddingProperty(), PaddingProperty());
        template_binding(content, Controls::Border::BackgroundProperty(), BackgroundProperty());
        template_binding(content, Controls::Border::BorderBrushProperty(), BorderBrushProperty());
        template_binding(content, Controls::Border::BorderThicknessProperty(), BorderThicknessProperty());
        Controls::ContentPresenter presenter;
        template_binding(presenter, Controls::ContentPresenter::ContentTemplateProperty(), ContentTemplateProperty());
        template_binding(presenter, Controls::ContentPresenter::ContentTemplateSelectorProperty(), ContentTemplateSelectorProperty());
        template_binding(presenter, Controls::ContentPresenter::ContentProperty(), ContentProperty());
        content.Child(presenter);
        clip.Child(content);
        grid.Children().Append(clip);
        return grid;
    }

    Expander::Peer Expander::OnCreateAutomationPeer()
    {
        auto result = Automation::Peers::ExpanderAutomationPeer(self().as<Controls::Expander>());
        ConnectHeader(result);
        return result;
    }

    void Expander::ConnectHeader(Peer const& source)
    {
        auto toggle = GetTemplateChild(L"ExpanderHeader").try_as<Controls::Control>();
        if (!toggle) return;
        if (auto header = Automation::Peers::FrameworkElementAutomationPeer::CreatePeerForElement(toggle))
        {
            if (source) header.EventsSource(source.EventsSource() ? source.EventsSource() : source);
            if (Automation::AutomationProperties::GetName(self()).empty())
                if (auto name = header.GetName(); !name.empty()) Automation::AutomationProperties::SetName(self(), name);
        }
    }

    void Expander::OnApplyTemplate()
    {
        ConnectHeader(peer.get());
        if (auto clip = GetTemplateChild(L"ExpanderContentClip").try_as<Controls::Border>())
        {
            auto view = node(clip).GetVisualInternal();
            view.Clip(view.Compositor().CreateInsetClip());
        }
        if (auto content = GetTemplateChild(L"ExpanderContent").try_as<Controls::Border>())
        {
            m_sizeChanged = content.SizeChanged(auto_revoke, [weak = get_weak()](auto const&, Xaml::SizeChangedEventArgs const& args)
            {
                if (auto expander = weak.get()) expander->SetContentHeight(args.NewSize().Height);
            });
        }
        if (!Template())
        {
            auto toggle = GetTemplateChild(L"ExpanderHeader").as<Primitives::ToggleButton>();
            m_checked = toggle.Checked(auto_revoke, [weak = get_weak()](auto const&, auto const&)
            {
                if (auto expander = weak.get(); expander && !expander->IsExpanded()) expander->IsExpanded(true);
            });
            m_unchecked = toggle.Unchecked(auto_revoke, [weak = get_weak()](auto const&, auto const&)
            {
                if (auto expander = weak.get(); expander && expander->IsExpanded()) expander->IsExpanded(false);
            });
        }
        UpdateExpandState(false);
        UpdateDirection(false);
    }

    void Expander::SetContentHeight(double height)
    {
        auto settings = get_self<ExpanderTemplateSettings>(TemplateSettings());
        settings->update(settings->ContentHeightDescriptor, Source::Inherited, box_value(height));
        settings->update(settings->NegativeContentHeightDescriptor, Source::Inherited, box_value(-height));
    }

    void Expander::replaced(Property const& key, Object const& old, Object const& next)
    {
        if (&key == &TemplateDescriptor)
        {
            m_sizeChanged.revoke();
            m_checked.revoke();
            m_unchecked.revoke();
        }
        // The fallback has a bound presenter and must keep the toggle when Content changes.
        if (applied && !Template() && (&key == &ContentDescriptor || &key == &ContentTemplateDescriptor ||
            &key == &ContentTemplateSelectorDescriptor))
        {
            Control::replaced(key, old, next);
            if (&key == &ContentDescriptor) overridable().OnContentChanged(old, next);
            else if (&key == &ContentTemplateDescriptor)
                overridable().OnContentTemplateChanged(old.try_as<Xaml::DataTemplate>(), next.try_as<Xaml::DataTemplate>());
            else overridable().OnContentTemplateSelectorChanged(old.try_as<Controls::DataTemplateSelector>(),
                next.try_as<Controls::DataTemplateSelector>());
            return;
        }
        ContentControl::replaced(key, old, next);
        if (&key == &ExpandDirectionDescriptor) UpdateDirection(true);
        if (&key != &IsExpandedDescriptor) return;

        using namespace winrt::Windows::Foundation;
        bool expanded = IsExpanded();
        auto sender = self().as<Controls::Expander>();
        if (expanded)
            raise<TypedEventHandler<Controls::Expander, Controls::ExpanderExpandingEventArgs>>(
                L"Microsoft.UI.Xaml.Controls.Expander.Expanding", sender, nullptr);
        UpdateExpandState(true);
        if (!expanded)
            raise<TypedEventHandler<Controls::Expander, Controls::ExpanderCollapsedEventArgs>>(
                L"Microsoft.UI.Xaml.Controls.Expander.Collapsed", sender, nullptr);
    }

    void Expander::UpdateDirection(bool transitions)
    {
        bool down = ExpandDirection() == Controls::ExpandDirection::Down;
        go_to_state(down ? L"Down" : L"Up", transitions);
        if (applied && !Template())
        {
            Controls::Grid::SetRow(GetTemplateChild(L"ExpanderHeader").as<Element>(), down ? 0 : 1);
            Controls::Grid::SetRow(GetTemplateChild(L"ExpanderContentClip").as<Element>(), down ? 1 : 0);
        }
    }

    void Expander::UpdateExpandState(bool transitions)
    {
        bool expanded = IsExpanded(), down = ExpandDirection() == Controls::ExpandDirection::Down;
        go_to_state(expanded ? (down ? L"ExpandDown" : L"ExpandUp") :
            (down ? L"CollapseUp" : L"CollapseDown"), transitions);
        if (applied && !Template())
        {
            GetTemplateChild(L"ExpanderHeader").as<Primitives::ToggleButton>().IsChecked(expanded);
            GetTemplateChild(L"ExpanderContent").as<Element>().Visibility(
                expanded ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
        }
        if (auto current = peer.get(); current && Peer::ListenerExists(Automation::Peers::AutomationEvents::PropertyChanged))
        {
            using State = Automation::ExpandCollapseState;
            auto property = make<Automation::implementation::AutomationProperty>(UIA_ExpandCollapseExpandCollapseStatePropertyId);
            current.RaisePropertyChangedEvent(property, box_value(expanded ? State::Collapsed : State::Expanded),
                box_value(expanded ? State::Expanded : State::Collapsed));
        }
    }
}
