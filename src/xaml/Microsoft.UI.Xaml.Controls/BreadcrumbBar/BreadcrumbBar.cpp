// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/BreadcrumbBar/BreadcrumbBar.h"
#include "xaml/Microsoft.UI.Xaml.Controls/BreadcrumbBar/BreadcrumbLayout.h"
#include "xaml/Microsoft.UI.Xaml.Controls/BreadcrumbBar/BreadcrumbBarItem.h"
#include "xaml/Microsoft.UI.Xaml.Controls/BreadcrumbBar/BreadcrumbBarItemClickedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/InfoBar/BarResources.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsControl/ItemValues.h"
#include "xaml/Microsoft.UI.Xaml/Collections/TrackedVector.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        using AP = Automation::AutomationProperties;
        using Object = mux::runtime::Object;

        struct BreadcrumbElementFactory : winrt::implements<BreadcrumbElementFactory, Xaml::IElementFactory>
        {
            BreadcrumbElementFactory(weak_ref<BreadcrumbBar> const& owner, bool dropdown) :
                m_owner(owner), m_dropdown(dropdown) {}

            Xaml::UIElement GetElement(Xaml::ElementFactoryGetArgs const& args)
            {
                if (auto bar = m_owner.get()) return bar->CreateItem(args, m_dropdown);
                throw hresult_error(RO_E_CLOSED);
            }

            void RecycleElement(Xaml::ElementFactoryRecycleArgs const& args)
            {
                if (auto item = args.Element().try_as<Controls::BreadcrumbBarItem>())
                    get_self<BreadcrumbBarItem>(item)->Recycle(args);
            }

        private:
            weak_ref<BreadcrumbBar> m_owner;
            bool m_dropdown;
        };

        Object item_list(std::vector<Object> const& values)
        {
            auto list = make<mux::runtime::ObjectVector<Object>>();
            list.ReplaceAll(values);
            return list;
        }

        template<class T> Object boxed_list(Object const& value)
        {
            if (auto typed = value.try_as<winrt::Windows::Foundation::Collections::IIterable<T>>())
            {
                std::vector<Object> data;
                for (auto const& item : typed) data.push_back(box_value(item));
                return item_list(data);
            }
            return nullptr;
        }

        Controls::ItemsSourceView source_view(Object const& value)
        {
            if (!value) return nullptr;
            if (auto view = value.try_as<Controls::ItemsSourceView>()) return view;
            if (value.try_as<Interop::IBindableIterable>() ||
                value.try_as<winrt::Windows::Foundation::Collections::IIterable<Object>>())
                return Controls::ItemsSourceView(value);
            // A native vector of value types does not expose IIterable<IInspectable>.
            auto boxed = boxed_list<hstring>(value);
            if (!boxed) boxed = boxed_list<int32_t>(value);
            if (!boxed) boxed = boxed_list<float>(value);
            if (!boxed) boxed = boxed_list<double>(value);
            return Controls::ItemsSourceView(boxed ? boxed : value);
        }
    }

    BreadcrumbBar::BreadcrumbBar()
    {
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::BreadcrumbBar>())));
        initialize(DefaultStyleResourceUriDescriptor, bar_style_uri());
        initialize(IsTabStopDescriptor, box_value(false));
        initialize(TabFocusNavigationDescriptor, box_value(Input::KeyboardNavigationMode::Once));
        // ItemsSourceView uses a tracked vector that disallows null entries.
        // The marker becomes the original leading null at the factory boundary.
        m_placeholder.set(single_threaded_vector<Object>());
    }

    BreadcrumbBar::Visual BreadcrumbBar::default_content()
    {
        Repeater repeater;
        repeater.Name(L"PART_ItemsRepeater");
        get_self<Xaml::implementation::FrameworkElement>(repeater.as<Element>())->scopeRoot = true;
        if (ReadLocalValue(AP::LandmarkTypeProperty()) == Xaml::DependencyProperty::UnsetValue())
            AP::SetLandmarkType(self(), Automation::Peers::AutomationLandmarkType::Navigation);
        return repeater;
    }

    void BreadcrumbBar::prepare()
    {
        auto parent = visual_parent().try_as<Element>();
        update(FlowDirectionDescriptor, Source::Inherited, parent ?
            std::optional<Object>{ box_value(parent.FlowDirection()) } : std::nullopt);
        Control::prepare();
    }

    void BreadcrumbBar::Disconnect()
    {
        ResetFlyout();
        m_changed.revoke();
        m_prepared.revoke();
        m_indexChanged.revoke();
        m_clearing.revoke();
        if (auto repeater = m_repeater.get()) repeater.ItemsSource(nullptr);
        m_repeater.set(nullptr);
        m_source.set(nullptr);
    }

    void BreadcrumbBar::OnApplyTemplate()
    {
        Disconnect();
        if (!m_listening)
        {
            AccessKeyInvoked([weak = get_weak()](auto const&, Input::AccessKeyInvokedEventArgs const& args)
            {
                if (auto bar = weak.get(); bar && !bar->IsAccessKeyScope())
                    args.Handled(bar->FocusItem(bar->m_focused) || bar->FocusItem(bar->FirstTabStop()) ||
                        bar->Focus(Xaml::FocusState::Programmatic));
            });
            GettingFocus([weak = get_weak()](auto const&, Input::GettingFocusEventArgs const& args)
            {
                if (auto bar = weak.get()) bar->OnGettingFocus(args);
            });
            m_listening = true;
        }
        auto repeater = GetTemplateChild(L"PART_ItemsRepeater").try_as<Repeater>();
        if (!repeater) return;
        m_repeater.set(repeater);
        repeater.Layout(make_self<BreadcrumbLayout>(self().as<Controls::BreadcrumbBar>()).as<Controls::Layout>());
        repeater.ItemTemplate(make<BreadcrumbElementFactory>(get_weak(), false));
        m_prepared = repeater.ElementPrepared(auto_revoke,
            [weak = get_weak()](Repeater const& sender, Controls::ItemsRepeaterElementPreparedEventArgs const& args)
        {
            if (auto bar = weak.get()) bar->PrepareItem(sender, args.Element(), args.Index(), false);
        });
        m_indexChanged = repeater.ElementIndexChanged(auto_revoke,
            [weak = get_weak()](Repeater const& sender, Controls::ItemsRepeaterElementIndexChangedEventArgs const& args)
        {
            if (auto bar = weak.get())
            {
                bar->PrepareItem(sender, args.Element(), args.NewIndex(), false);
                if (bar->m_focused == args.OldIndex()) bar->m_focused = args.NewIndex();
            }
        });
        m_clearing = repeater.ElementClearing(auto_revoke,
            [](Repeater const&, Controls::ItemsRepeaterElementClearingEventArgs const& args)
        {
            if (auto item = args.Element().try_as<Controls::BreadcrumbBarItem>())
                get_self<BreadcrumbBarItem>(item)->Reset();
        });
        UpdateSource();
    }

    void BreadcrumbBar::replaced(Property const& key, Object const& old, Object const& next)
    {
        if (&key == &TemplateDescriptor) Disconnect();
        Control::replaced(key, old, next);
        if (&key == &ItemsSourceDescriptor) UpdateSource();
        else if (&key == &ItemTemplateDescriptor)
        {
            ResetFlyout();
            if (auto repeater = m_repeater.get()) repeater.ItemTemplate(make<BreadcrumbElementFactory>(get_weak(), false));
        }
        else if (&key == &FlowDirectionDescriptor)
        {
            if (auto repeater = m_repeater.get())
                for (auto const& child : node(repeater).children())
                    node(child).update(FlowDirectionDescriptor, Source::Inherited, next);
            if (auto flyout = m_flyout.get())
                if (auto list = flyout.Content().try_as<Repeater>())
                    for (auto const& child : node(list).children())
                        node(child).update(FlowDirectionDescriptor, Source::Inherited, next);
        }
    }

    void BreadcrumbBar::UpdateSource()
    {
        m_changed.revoke();
        auto view = source_view(ItemsSource());
        m_source.set(view);
        if (view)
            m_changed = view.CollectionChanged(auto_revoke, [weak = get_weak()](auto const&, auto const&)
            {
                if (auto bar = weak.get()) bar->RefreshItems();
            });
        RefreshItems();
    }

    void BreadcrumbBar::RefreshItems()
    {
        auto repeater = m_repeater.get();
        if (!repeater) return;
        ResetFlyout();
        auto view = m_source.get();
        std::vector<Object> items;
        if (view)
        {
            items.push_back(m_placeholder.get());
            for (int32_t i = 0; i < view.Count(); ++i) items.push_back(view.GetAt(i));
        }
        m_first = 1;
        m_overflow = false;
        m_focused = std::clamp(m_focused, 1, std::max(1, int32_t(items.size()) - 1));
        repeater.ItemsSource(item_list(items));
    }

    BreadcrumbBar::Visual BreadcrumbBar::CreateItem(Xaml::ElementFactoryGetArgs const& args, bool dropdown)
    {
        auto data = args.Data();
        auto owner = data.try_as<Controls::BreadcrumbBarItem>();
        if (owner && !dropdown) return owner;
        if (owner) data = owner.Content();
        if (data == m_placeholder.get()) data = nullptr;
        auto blueprint = ItemTemplate();
        if (auto selector = blueprint.try_as<Controls::DataTemplateSelector>())
            blueprint = selector.SelectTemplate(data, args.Parent());
        auto factory = blueprint.try_as<Xaml::IElementFactory>();
        Visual created{ nullptr };
        if (factory)
        {
            Xaml::ElementFactoryGetArgs request;
            request.Data(data);
            request.Parent(args.Parent());
            created = factory.GetElement(request);
        }
        if (auto container = created.try_as<Controls::BreadcrumbBarItem>())
        {
            container.Content(data);
            get_self<BreadcrumbBarItem>(container)->SetFactory(factory, nullptr);
            return container;
        }
        Controls::BreadcrumbBarItem item;
        item.Content(data);
        if (auto contentTemplate = blueprint.try_as<Xaml::DataTemplate>())
        {
            item.ContentTemplate(contentTemplate);
            if (created)
            {
                Xaml::ElementFactoryRecycleArgs recycle;
                recycle.Element(created);
                recycle.Parent(args.Parent());
                factory.RecycleElement(recycle);
            }
        }
        else if (created) get_self<BreadcrumbBarItem>(item)->SetFactory(factory, created);
        return item;
    }

    void BreadcrumbBar::PrepareItem(Repeater const& repeater, Visual const& element, int32_t index, bool dropdown)
    {
        auto item = element.as<Controls::BreadcrumbBarItem>();
        auto impl = get_self<BreadcrumbBarItem>(item);
        auto count = repeater.ItemsSourceView().Count();
        impl->update(FlowDirectionDescriptor, Source::Inherited, box_value(FlowDirection()));
        impl->Prepare(self().as<Controls::BreadcrumbBar>(), dropdown ? count - index : index,
            !dropdown && index > 0 && index == count - 1, dropdown);
        if (dropdown) impl->SetVisibleInSet(true, index + 1, count);
        else if (!index)
        {
            item.ClearValue(DataContextProperty());
            AP::SetName(item, bar_resource(L"AutomationNameEllipsisBreadcrumbBarItem", L"More"));
        }
        else if (item.DataContext() == item)
        {
            // An item supplied directly by the caller is its own container.
            item.ClearValue(DataContextProperty());
        }
    }

    void BreadcrumbBar::Arranged(int32_t first, bool overflow)
    {
        m_first = first;
        m_overflow = overflow;
        auto repeater = m_repeater.get();
        if (!repeater || !repeater.ItemsSourceView()) return;
        auto count = repeater.ItemsSourceView().Count();
        for (int32_t i = 0; i < count; ++i)
        {
            if (auto item = repeater.TryGetElement(i).try_as<Controls::BreadcrumbBarItem>())
                get_self<BreadcrumbBarItem>(item)->SetVisibleInSet(i ? i >= first : overflow, i - first + 1, count - first);
        }
        if (m_focused < first || m_focused >= count) m_focused = FirstTabStop();
    }

    void BreadcrumbBar::RaiseItemClicked(Object const& item, int32_t index)
    {
        using Handler = winrt::Windows::Foundation::TypedEventHandler<Controls::BreadcrumbBar,
            Controls::BreadcrumbBarItemClickedEventArgs>;
        raise<Handler>(L"Microsoft.UI.Xaml.Controls.BreadcrumbBar.ItemClicked", self().as<Controls::BreadcrumbBar>(),
            make<BreadcrumbBarItemClickedEventArgs>(item, index));
    }

    void BreadcrumbBar::OpenFlyout(Controls::BreadcrumbBarItem const& ellipsis)
    {
        auto source = m_source.get();
        if (!source || !m_overflow || m_first <= 1 || !ellipsis.XamlRoot()) return;
        auto flyout = m_flyout.get();
        if (flyout && flyout.IsOpen()) return;
        // Copy the hidden prefix in reverse order so layout and reentrant edits
        // to ItemsSource cannot change the collection being shown.
        std::vector<Object> hidden;
        for (int i = std::min(source.Count(), m_first - 1); i > 0; --i) hidden.push_back(source.GetAt(i - 1));
        if (hidden.empty()) return;

        Repeater list{ nullptr };
        if (flyout) list = flyout.Content().try_as<Repeater>();
        else
        {
            flyout = get_self<BreadcrumbBarItem>(ellipsis)->EllipsisFlyout();
            m_flyout.set(flyout);
        }
        if (!list) list = CreateFlyoutItems(flyout);
        list.ItemsSource(item_list(hidden));
        flyout.ShowAt(ellipsis);
        if (flyout.IsOpen())
        {
            // The list joins the visual tree when the host measures its flyout presenter.
            // Until then UpdateLayout on the list has no host to dispatch to.
            ellipsis.UpdateLayout();
            if (flyout.IsOpen())
                if (auto first = list.TryGetElement(0)) first.Focus(Xaml::FocusState::Keyboard);
        }
    }

    BreadcrumbBar::Repeater BreadcrumbBar::CreateFlyoutItems(Controls::Flyout const& flyout)
    {
        Repeater list;
        list.Name(L"PART_EllipsisItemsRepeater");
        AP::SetName(list, L"EllipsisItemsRepeater");
        list.HorizontalAlignment(Xaml::HorizontalAlignment::Stretch);
        list.Layout(Controls::StackLayout{});
        list.ItemTemplate(make<BreadcrumbElementFactory>(get_weak(), true));
        m_dropdownPrepared = list.ElementPrepared(auto_revoke,
            [weak = get_weak()](Repeater const& sender, Controls::ItemsRepeaterElementPreparedEventArgs const& args)
        {
            if (auto bar = weak.get()) bar->PrepareItem(sender, args.Element(), args.Index(), true);
        });
        m_dropdownIndexChanged = list.ElementIndexChanged(auto_revoke,
            [weak = get_weak()](Repeater const& sender, Controls::ItemsRepeaterElementIndexChangedEventArgs const& args)
        {
            if (auto bar = weak.get()) bar->PrepareItem(sender, args.Element(), args.NewIndex(), true);
        });
        AP::SetName(flyout, L"EllipsisFlyout");
        flyout.Content(list);
        flyout.Placement(Primitives::FlyoutPlacementMode::Bottom);
        return list;
    }

    void BreadcrumbBar::ResetFlyout()
    {
        if (auto flyout = m_flyout.get())
        {
            m_flyout.set(nullptr);
            m_dropdownPrepared.revoke();
            m_dropdownIndexChanged.revoke();
            if (flyout.IsOpen()) flyout.Hide();
            if (auto list = flyout.Content().try_as<Repeater>()) list.ItemsSource(nullptr);
        }
    }

    void BreadcrumbBar::CloseFlyout()
    {
        if (auto flyout = m_flyout.get(); flyout && flyout.IsOpen()) flyout.Hide();
    }

    bool BreadcrumbBar::FocusItem(int32_t index)
    {
        if (index < 0 || (index == 0 ? !m_overflow : index < m_first)) return false;
        if (auto repeater = m_repeater.get())
            if (auto item = repeater.TryGetElement(index); item && item.Focus(Xaml::FocusState::Programmatic))
            {
                m_focused = index;
                return true;
            }
        return false;
    }

    void BreadcrumbBar::OnGettingFocus(Input::GettingFocusEventArgs const& args)
    {
        auto repeater = m_repeater.get();
        if (!repeater || args.InputDevice() != Input::FocusInputDeviceKind::Keyboard) return;
        auto old = args.OldFocusedElement().try_as<Visual>();
        if (!old || repeater.GetElementIndex(old) < 0)
        {
            if (auto item = repeater.TryGetElement(FirstTabStop()); item && args.TrySetNewFocusedElement(item))
            {
                m_focused = FirstTabStop();
                args.Handled(true);
            }
        }
        else if (!(GetKeyState(VK_CONTROL) & 0x8000))
        {
            if (auto target = args.NewFocusedElement().try_as<Visual>())
            {
                int index = repeater.GetElementIndex(target);
                if (index >= 0) m_focused = index;
            }
        }
    }

    void BreadcrumbBar::OnGotFocus(Xaml::RoutedEventArgs const& args)
    {
        auto repeater = m_repeater.get();
        if (!repeater) return;
        auto target = args.OriginalSource().try_as<Visual>();
        if (target == self())
        {
            FocusItem(FirstTabStop());
            return;
        }
        for (auto current = target; current && current != self(); current = node(current).visual_parent())
        {
            int index = repeater.GetElementIndex(current);
            if (index >= 0)
            {
                m_focused = index;
                break;
            }
        }
    }

    void BreadcrumbBar::OnPreviewKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        using Key = mux::runtime::Key;
        auto key = args.Key();
        bool left = key == Key::Left || key == Key::GamepadDPadLeft;
        bool right = key == Key::Right || key == Key::GamepadDPadRight;
        auto repeater = m_repeater.get();
        if ((!left && !right) || !repeater || !repeater.ItemsSourceView()) return;
        bool next = right == (FlowDirection() == Xaml::FlowDirection::LeftToRight);
        int step = next ? 1 : -1;
        int index = m_focused;
        if (auto surface = host())
            for (auto current = surface->focused.get(); current && current != self(); current = node(current).visual_parent())
            {
                auto actual = repeater.GetElementIndex(current);
                if (actual >= 0) { index = actual; break; }
            }
        int count = repeater.ItemsSourceView().Count();
        while (index >= 0 && index < count)
        {
            if (next && index == 0) index = m_first;
            else if (!next && index == m_first) index = m_overflow ? 0 : -1;
            else index += step;
            if (FocusItem(index))
            {
                args.Handled(true);
                return;
            }
        }
        if ((args.OriginalKey() == Key::GamepadDPadRight || args.OriginalKey() == Key::GamepadDPadLeft) && host())
            args.Handled(host()->navigate(!next));
    }

    int32_t BreadcrumbBar::FirstTabStop() const { return m_overflow ? 0 : 1; }
}
