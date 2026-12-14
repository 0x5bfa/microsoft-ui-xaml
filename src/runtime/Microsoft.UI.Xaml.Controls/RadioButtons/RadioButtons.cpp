// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/RadioButtonsTestHooks/RadioButtonsTestHooks.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls.Primitives/ColumnMajorUniformToLargestGridLayout/ColumnMajorUniformToLargestGridLayout.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/RadioButtons/RadioButtons.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemCollection/ItemCollection.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/SelectionChangedEventArgs/SelectionChangedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/RadioButtonsAutomationPeer/RadioButtonsAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InfoBar/BarResources.h"
#include "runtime/Microsoft.UI.Xaml/VisualState/VisualState.mux.h"
#include "runtime/Microsoft.UI.Xaml/VisualStateGroup/VisualStateGroup.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        using Object = mux::runtime::Object;
        using AP = Automation::AutomationProperties;

        struct RadioItemFactory : winrt::implements<RadioItemFactory, Xaml::IElementFactory>
        {
            explicit RadioItemFactory(weak_ref<RadioButtons> const& owner) : m_owner(owner) {}
            Xaml::UIElement GetElement(Xaml::ElementFactoryGetArgs const& args)
            {
                if (auto group = m_owner.get()) return group->create_item(args);
                throw hresult_error(RO_E_CLOSED);
            }
            void RecycleElement(Xaml::ElementFactoryRecycleArgs const& args)
            {
                if (auto group = m_owner.get()) group->recycle_item(args);
            }
        private:
            weak_ref<RadioButtons> m_owner;
        };

        template<class T>
        Object box_items(Object const& source)
        {
            if (auto items = source.try_as<winrt::Windows::Foundation::Collections::IIterable<T>>())
            {
                auto result = make<mux::runtime::ObjectVector<Object>>();
                for (auto const& item : items) result.Append(box_value(item));
                return result;
            }
            return nullptr;
        }

        Object as_source(Object const& value)
        {
            if (!value || value.try_as<Controls::ItemsSourceView>() || value.try_as<Interop::IBindableIterable>() ||
                value.try_as<winrt::Windows::Foundation::Collections::IIterable<Object>>()) return value;
            if (auto boxed = box_items<hstring>(value)) return boxed;
            if (auto boxed = box_items<int32_t>(value)) return boxed;
            if (auto boxed = box_items<double>(value)) return boxed;
            if (auto boxed = box_items<float>(value)) return boxed;
            return value;
        }
    }

    RadioButtons::RadioButtons()
    {
        initialize(ItemsDescriptor, make_self<ItemCollection>().as<winrt::Windows::Foundation::Collections::IVector<Object>>());
        initialize(IsTabStopDescriptor, box_value(false));
        initialize(TabFocusNavigationDescriptor, box_value(Input::KeyboardNavigationMode::Once));
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::RadioButtons>())));
        initialize(DefaultStyleResourceUriDescriptor, bar_style_uri());
        m_pool.set(make<mux::runtime::ObjectVector<Button>>());
    }

    RadioButtons::Peer RadioButtons::OnCreateAutomationPeer()
    {
        return Automation::Peers::RadioButtonsAutomationPeer(self().as<Controls::RadioButtons>());
    }

    RadioButtons::Visual RadioButtons::default_content()
    {
        Controls::StackPanel panel;
        get_self<Xaml::implementation::FrameworkElement>(panel.as<Element>())->scopeRoot = true;
        Xaml::VisualStateGroup group;
        get_self<Xaml::implementation::VisualStateGroup>(group)->name = L"CommonStates";
        for (auto name : { L"Normal", L"Disabled" })
        {
            Xaml::VisualState state;
            get_self<Xaml::implementation::VisualState>(state)->name = name;
            group.States().Append(state);
        }
        VisualStateManager::GetVisualStateGroups(panel).Append(group);
        Controls::ContentPresenter header;
        header.Name(L"HeaderContentPresenter");
        header.Margin({ 0, 0, 0, 8 });
        template_binding(header, Controls::ContentPresenter::ContentTemplateProperty(), HeaderTemplateProperty());
        template_binding(header, Controls::ContentPresenter::ContentProperty(), HeaderProperty());
        panel.Children().Append(header);
        Repeater repeater;
        repeater.Name(L"InnerRepeater");
        Primitives::ColumnMajorUniformToLargestGridLayout layout;
        layout.MaxColumns(MaxColumns());
        layout.ColumnSpacing(7.);
        layout.RowSpacing(8.);
        repeater.Layout(layout);
        panel.Children().Append(repeater);
        return panel;
    }

    RadioButtons::~RadioButtons()
    {
        try { disconnect_layout(); }
        catch (hresult_error const&) { /* The template may already have disconnected. */ }
    }

    void RadioButtons::disconnect_layout()
    {
        if (auto layout = m_layout.get())
            get_self<Primitives::implementation::ColumnMajorUniformToLargestGridLayout>(layout)->arranged.remove(m_arranged);
        m_layout = {};
        if (auto token = std::exchange(m_layoutProperty, std::nullopt))
            if (auto repeater = m_repeater.get()) repeater.UnregisterPropertyChangedCallback(Repeater::LayoutProperty(), *token);
    }

    void RadioButtons::enable_test_hooks(bool value)
    {
        if (std::exchange(m_observing, value) == value) return;
        if (value) connect_layout();
        else disconnect_layout();
    }

    void RadioButtons::connect_layout()
    {
        auto repeater = m_repeater.get();
        if (!m_observing || !repeater) return;
        m_layoutProperty = repeater.RegisterPropertyChangedCallback(Repeater::LayoutProperty(),
            [weak = get_weak()](auto const&, auto const&)
            {
                if (auto group = weak.get())
                {
                    group->disconnect_layout();
                    group->m_metrics = {};
                    group->connect_layout();
                }
            });
        auto layout = repeater.Layout().try_as<Primitives::ColumnMajorUniformToLargestGridLayout>();
        if (!layout) return;
        m_layout = layout;
        // A layout can be shared. Only report arrangements for this group's repeater.
        m_arranged = get_self<Primitives::implementation::ColumnMajorUniformToLargestGridLayout>(layout)->arranged.add(
            [weak = get_weak()](Repeater const& sender, int32_t rows, int32_t columns, int32_t larger)
            {
                auto group = weak.get();
                if (!group || !group->m_observing || group->m_repeater.get() != sender) return;
                auto& result = group->m_metrics;
                if (rows == result.rows && columns == result.columns && larger == result.larger) return;
                result = { rows, columns, larger };
                UI::Private::Controls::implementation::RadioButtonsTestHooks::notify(group->self().as<Controls::RadioButtons>());
            });
    }

    void RadioButtons::disconnect()
    {
        disconnect_layout();
        m_metrics = {};
        m_ready = false;
        m_changed.revoke();
        m_loaded.revoke();
        m_prepared.revoke();
        m_shifted.revoke();
        m_clearing.revoke();
        if (auto repeater = m_repeater.get()) repeater.ItemsSource(nullptr);
        m_repeater = {};
        m_items.clear();
        m_pool.get().Clear();
    }

    void RadioButtons::OnApplyTemplate()
    {
        Control::OnApplyTemplate();
        if (!m_listening)
        {
            AccessKeyInvoked([weak = get_weak()](auto const&, Input::AccessKeyInvokedEventArgs const& args)
            {
                if (auto group = weak.get(); group && !group->IsAccessKeyScope())
                {
                    auto target = group->ContainerFromIndex(std::max(group->m_index, 0));
                    args.Handled((target && target.Focus(Xaml::FocusState::Programmatic)) ||
                        group->Focus(Xaml::FocusState::Programmatic));
                }
            });
            GettingFocus([weak = get_weak()](auto const&, Input::GettingFocusEventArgs const& args)
            {
                if (auto group = weak.get()) group->getting_focus(args);
            });
            m_listening = true;
        }
        auto repeater = GetTemplateChild(L"InnerRepeater").try_as<Repeater>();
        if (!repeater) return;
        m_repeater = repeater;
        connect_layout();
        repeater.ItemTemplate(make<RadioItemFactory>(get_weak()));
        m_prepared = repeater.ElementPrepared(auto_revoke,
            [weak = get_weak()](auto const&, Controls::ItemsRepeaterElementPreparedEventArgs const& args)
        {
            if (auto group = weak.get()) group->prepare_item(args.Element(), args.Index());
        });
        m_clearing = repeater.ElementClearing(auto_revoke,
            [weak = get_weak()](auto const&, Controls::ItemsRepeaterElementClearingEventArgs const& args)
        {
            if (auto group = weak.get()) group->clear_item(args.Element());
        });
        m_shifted = repeater.ElementIndexChanged(auto_revoke,
            [weak = get_weak()](auto const&, Controls::ItemsRepeaterElementIndexChangedEventArgs const& args)
        {
            auto child = args.Element();
            AP::SetPositionInSet(child, args.NewIndex() + 1);
            if (auto group = weak.get())
                if (auto checked = child.as<Button>().IsChecked(); checked && checked.Value()) group->select(args.NewIndex());
        });
        m_loaded = repeater.Loaded(auto_revoke, [weak = get_weak()](auto const&, auto const&)
        {
            if (auto group = weak.get()) group->initialize_selection();
        });
        set_source();
        if (repeater.IsLoaded()) initialize_selection();
    }

    RadioButtons::Visual RadioButtons::create_item(Xaml::ElementFactoryGetArgs const& args)
    {
        auto blueprint = ItemTemplate();
        if (auto selector = blueprint.try_as<Controls::DataTemplateSelector>())
            blueprint = selector.SelectTemplate(args.Data(), args.Parent());
        auto factory = blueprint.try_as<Xaml::IElementFactory>();
        auto content = factory ? factory.GetElement(args) : args.Data().try_as<Visual>();
        auto button = content.try_as<Button>();
        bool wrapped = !button;
        if (wrapped)
        {
            auto pool = m_pool.get();
            if (pool.Size())
            {
                button = pool.GetAt(pool.Size() - 1);
                pool.RemoveAtEnd();
            }
            else button = Button{};
            button.Content(args.Data());
            button.ContentTemplate(blueprint.try_as<Xaml::DataTemplate>());
            if (factory && content)
            {
                Xaml::ElementFactoryRecycleArgs recycle;
                recycle.Parent(args.Parent());
                recycle.Element(content);
                factory.RecycleElement(recycle);
            }
        }
        auto child = button.as<Visual>();
        auto& entry = m_items.try_emplace(get_abi(child), tracking).first->second;
        entry.wrapped = wrapped;
        entry.supplied = !wrapped && !factory;
        if (!wrapped) entry.factory.set(factory);
        if (entry.supplied) entry.context.set(button.ReadLocalValue(DataContextProperty()));
        return child;
    }

    void RadioButtons::recycle_item(Xaml::ElementFactoryRecycleArgs const& args)
    {
        auto child = args.Element();
        auto entry = m_items.extract(get_abi(child));
        if (entry.empty()) return;
        auto button = child.as<Button>();
        auto& item = entry.mapped();
        item.checked.revoke();
        item.unchecked.revoke();
        node(child).update(IsEnabledDescriptor, Source::Coercion, std::nullopt);
        node(child).update(TabIndexDescriptor, Source::Inherited, std::nullopt);
        if (item.wrapped)
        {
            button.IsChecked(false);
            button.Content(nullptr);
            button.ContentTemplate(nullptr);
            button.ClearValue(DataContextProperty());
            m_pool.get().Append(button);
        }
        else if (auto factory = item.factory.get()) factory.RecycleElement(args);
    }

    void RadioButtons::prepare_item(Visual const& child, int32_t index)
    {
        auto found = m_items.find(get_abi(child));
        if (found == m_items.end()) return;
        auto& item = found->second;
        auto button = child.as<Button>();
        if (item.supplied)
        {
            // The repeater sets DataContext to the data item. A supplied RadioButton is its own container.
            auto previous = item.context.get();
            if (previous == Xaml::DependencyProperty::UnsetValue()) button.ClearValue(DataContextProperty());
            else button.DataContext(previous);
            item.context.set(nullptr);
        }
        item.checked = button.Checked(auto_revoke, [weak = get_weak()](Object const& sender, auto const&)
        {
            if (auto group = weak.get()) group->on_checked(sender.as<Visual>(), true);
        });
        item.unchecked = button.Unchecked(auto_revoke, [weak = get_weak()](Object const& sender, auto const&)
        {
            if (auto group = weak.get()) group->on_checked(sender.as<Visual>(), false);
        });
        AP::SetPositionInSet(child, index + 1);
        if (auto repeater = m_repeater.get()) AP::SetSizeOfSet(child, repeater.ItemsSourceView().Count());
        if (!enabled()) node(child).update(IsEnabledDescriptor, Source::Coercion, box_value(false));
        if (m_ready && index == m_index) button.IsChecked(true);
        else if (auto checked = button.IsChecked(); checked && checked.Value()) select(index);
        if (index == m_index) node(child).update(TabIndexDescriptor, Source::Inherited, box_value(0));
    }

    void RadioButtons::clear_item(Visual const& child)
    {
        if (auto found = m_items.find(get_abi(child)); found != m_items.end())
        {
            found->second.checked.revoke();
            found->second.unchecked.revoke();
        }
        auto checked = child.as<Button>().IsChecked();
        if (checked && checked.Value() && !m_refreshing) select(-1);
    }

    void RadioButtons::on_checked(Visual const& child, bool checked)
    {
        if (m_selecting || !m_ready) return;
        if (auto repeater = m_repeater.get())
        {
            auto index = repeater.GetElementIndex(child);
            if (index < 0) return;
            if (checked) select(index);
            else if (index == m_index) select(-1);
        }
    }

    void RadioButtons::set_source()
    {
        auto repeater = m_repeater.get();
        if (!repeater) return;
        select(-1);
        m_changed.revoke();
        auto source = ItemsSource();
        repeater.ItemsSource(source ? as_source(source) : Items().as<Object>());
        if (auto view = repeater.ItemsSourceView())
            m_changed = view.CollectionChanged(auto_revoke, [weak = get_weak()](auto const&, auto const&)
            {
                if (auto group = weak.get()) group->refresh_set();
            });
    }

    void RadioButtons::initialize_selection()
    {
        if (m_ready) return;
        auto repeater = m_repeater.get();
        if (!repeater) return;
        m_ready = true;
        auto index = SelectedIndex();
        if (index == -1 && SelectedItem()) index = repeater.ItemsSourceView().IndexOf(SelectedItem());
        if (index == -1)
        {
            for (auto const& child : node(repeater).children())
                if (auto checked = child.as<Button>().IsChecked(); checked && checked.Value())
                    index = repeater.GetElementIndex(child);
        }
        select(index);
        refresh_set();
    }

    void RadioButtons::select(int32_t index)
    {
        auto repeater = m_repeater.get();
        if (!m_ready || !repeater || m_selecting) return;
        auto view = repeater.ItemsSourceView();
        auto item = view && index >= 0 && index < view.Count() ? view.GetAt(index) : nullptr;
        auto previous = m_selection.get();
        auto oldIndex = m_index;
        bool changedSelection = oldIndex != index || !mux::runtime::same_item(previous, item);

        m_selecting = true;
        try
        {
            m_index = index;
            m_selection.set(item);
            if (auto button = repeater.TryGetElement(index).try_as<Button>())
            {
                button.IsChecked(true);
                node(button).update(TabIndexDescriptor, Source::Inherited, box_value(0));
            }
            if (oldIndex != index)
                if (auto button = repeater.TryGetElement(oldIndex).try_as<Button>())
                {
                    button.IsChecked(false);
                    node(button).update(TabIndexDescriptor, Source::Inherited, std::nullopt);
                }
            if (SelectedIndex() != index) SelectedIndex(index);
            if (SelectedItem() != item) SelectedItem(item);
            if (changedSelection)
                raise<Controls::SelectionChangedEventHandler>(L"Microsoft.UI.Xaml.Controls.RadioButtons.SelectionChanged",
                    self(), SelectionChangedEventArgs::create(self(), previous, item));
        }
        catch (...) { m_selecting = false; throw; }
        m_selecting = false;
    }

    RadioButtons::Visual RadioButtons::ContainerFromIndex(int32_t index)
    {
        if (auto repeater = m_repeater.get()) return repeater.TryGetElement(index);
        return nullptr;
    }

    void RadioButtons::refresh_set()
    {
        auto repeater = m_repeater.get();
        if (!repeater) return;
        auto view = repeater.ItemsSourceView();
        if (!view) return;
        for (auto const& child : node(repeater).children()) AP::SetSizeOfSet(child, view.Count());
    }

    void RadioButtons::replaced(Property const& key, Object const& old, Object const& next)
    {
        if (&key == &TemplateDescriptor) disconnect();
        Control::replaced(key, old, next);
        if (&key == &ItemsSourceDescriptor || &key == &ItemsDescriptor) set_source();
        else if (auto repeater = m_repeater.get())
        {
            if (&key == &SelectedIndexDescriptor) select(SelectedIndex());
            else if (&key == &SelectedItemDescriptor && !m_selecting)
                select(next ? repeater.ItemsSourceView().IndexOf(next) : -1);
            else if (&key == &ItemTemplateDescriptor)
            {
                m_refreshing = true;
                try { repeater.ItemTemplate(make<RadioItemFactory>(get_weak())); }
                catch (...) { m_refreshing = false; throw; }
                m_refreshing = false;
            }
            else if (&key == &MaxColumnsDescriptor)
            {
                if (auto layout = repeater.Layout().try_as<Primitives::ColumnMajorUniformToLargestGridLayout>())
                    layout.MaxColumns(MaxColumns());
            }
            else if (&key == &IsEnabledDescriptor || &key == &HeaderDescriptor || &key == &HeaderTemplateDescriptor)
                update_state(false);
        }
    }

    void RadioButtons::update_state(bool transitions)
    {
        if (!applied) return;
        VisualStateManager::GoToState(self().as<Controls::Control>(), enabled() ? L"Normal" : L"Disabled", transitions);
        if (auto header = GetTemplateChild(L"HeaderContentPresenter").try_as<Element>(); header && !Template())
        {
            header.Visibility(Header() || HeaderTemplate() ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
            header.Opacity(enabled() ? 1. : .4);
        }
        if (auto repeater = m_repeater.get())
            for (auto const& child : node(repeater).children())
                node(child).update(IsEnabledDescriptor, Source::Coercion,
                    enabled() ? std::nullopt : std::optional{ box_value(false) });
    }

    void RadioButtons::getting_focus(Input::GettingFocusEventArgs const& args)
    {
        auto repeater = m_repeater.get();
        if (!repeater || args.InputDevice() != Input::FocusInputDeviceKind::Keyboard) return;
        auto old = args.OldFocusedElement().try_as<Visual>();
        if (!old || repeater.GetElementIndex(old) < 0)
        {
            if (auto selected = ContainerFromIndex(m_index); selected && args.TrySetNewFocusedElement(selected))
                args.Handled(true);
        }
        else if (!(GetKeyState(VK_CONTROL) & 0x8000))
        {
            auto index = repeater.GetElementIndex(args.NewFocusedElement().try_as<Visual>());
            if (index >= 0) { select(index); args.Handled(true); }
        }
    }

    void RadioButtons::OnPreviewKeyDown(Input::KeyRoutedEventArgs const& e)
    {
        using Key = mux::runtime::Key;
        auto repeater = m_repeater.get();
        if (!repeater || !enabled() || e.Handled()) return;
        auto child = e.OriginalSource().try_as<Visual>();
        while (child && node(child).visual_parent() != repeater) child = node(child).visual_parent();
        auto index = child ? repeater.GetElementIndex(child) : -1;
        if (index < 0) return;
        auto view = repeater.ItemsSourceView();
        if (!view) return;
        auto key = e.Key();
        int32_t direction{};
        bool spatial{};
        switch (key)
        {
        case Key::Up: case Key::GamepadDPadUp: direction = -1; break;
        case Key::Down: case Key::GamepadDPadDown: direction = 1; break;
        case Key::Left: case Key::GamepadDPadLeft: direction = -1; spatial = true; break;
        case Key::Right: case Key::GamepadDPadRight: direction = 1; spatial = true; break;
        default: return;
        }

        using Direction = Input::FocusNavigationDirection;
        auto original = e.OriginalKey();
        bool gamepad = original == Key::GamepadDPadLeft || original == Key::GamepadDPadRight ||
            original == Key::GamepadDPadUp || original == Key::GamepadDPadDown;
        if (spatial)
        {
            // Search within the repeater, below the group's TabFocusNavigation=Once boundary.
            Input::FindNextElementOptions options;
            options.SearchRoot(repeater);
            if (Input::FocusManager::TryMoveFocus(direction < 0 ? Direction::Left : Direction::Right, options))
            {
                e.Handled(true);
                return;
            }
        }
        else
        {
            for (int32_t i = index + direction; i >= 0 && i < view.Count(); i += direction)
            {
                auto item = repeater.TryGetElement(i);
                if (item && item.Focus(Xaml::FocusState::Keyboard))
                {
                    e.Handled(true);
                    return;
                }
            }
        }
        if (!gamepad)
        {
            e.Handled(true);
            return;
        }
        Input::FindNextElementOptions outside;
        if (auto rootValue = XamlRoot()) outside.SearchRoot(rootValue.Content());
        auto next = spatial ? (direction < 0 ? Direction::Left : Direction::Right) :
            (direction < 0 ? Direction::Previous : Direction::Next);
        e.Handled(Input::FocusManager::TryMoveFocus(next, outside));
    }
}

namespace winrt::Microsoft::UI::Private::Controls::implementation
{
    using RadioGroup = Xaml::Controls::implementation::RadioButtons;

    void RadioButtonsTestHooks::SetTestHooksEnabled(Group const& group, bool enabled)
    {
        if (group) get_self<RadioGroup>(group)->enable_test_hooks(enabled);
    }

    int32_t RadioButtonsTestHooks::GetRows(Group const& group)
    {
        return group ? get_self<RadioGroup>(group)->metrics().rows : -1;
    }

    int32_t RadioButtonsTestHooks::GetColumns(Group const& group)
    {
        return group ? get_self<RadioGroup>(group)->metrics().columns : -1;
    }

    int32_t RadioButtonsTestHooks::GetLargerColumns(Group const& group)
    {
        return group ? get_self<RadioGroup>(group)->metrics().larger : -1;
    }
}

namespace winrt::Microsoft::UI::Xaml::Automation::Peers::implementation
{
    hstring RadioButtonsAutomationPeer::GetNameCore()
    {
        auto name = FrameworkElementAutomationPeer::GetNameCore();
        if (auto group = Owner().try_as<Controls::RadioButtons>(); name.empty() && group)
            name = mux::runtime::item_text(group.Header());
        return name;
    }
}
