// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsPresenter/ItemsPresenter.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsControl/ItemsControl.h"
#include "xaml/Microsoft.UI.Xaml.Controls/ItemsPanelTemplate/ItemsPanelTemplate.h"
#include "xaml/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    void ItemsPresenter::attach(Controls::Panel const& target)
    {
        auto old = panel.get();
        if (old == target) return;
        if (target) validate_child(target);
        if (old)
        {
            if (auto info = old.try_as<Primitives::IScrollSnapPointsInfo>())
            {
                info.HorizontalSnapPointsChanged(horizontalToken);
                info.VerticalSnapPointsChanged(verticalToken);
            }
            orphan(old);
        }
        panel.set(target);
        // An owner can replace the panel synchronously during a template change.
        // The next measure must observe the new blueprint without rebuilding it.
        initialized = false;
        if (target)
        {
            adopt(target);
            if (auto info = target.try_as<Primitives::IScrollSnapPointsInfo>())
            {
                horizontalToken = info.HorizontalSnapPointsChanged([weak = get_weak()](auto const&, auto const&)
                {
                    if (auto presenter = weak.get()) presenter->notify(Axis::Horizontal);
                });
                verticalToken = info.VerticalSnapPointsChanged([weak = get_weak()](auto const&, auto const&)
                {
                    if (auto presenter = weak.get()) presenter->notify(Axis::Vertical);
                });
            }
        }
        notify(Axis::Horizontal);
        notify(Axis::Vertical);
    }

    void ItemsPresenter::prepare_panel()
    {
        auto owner = templatedParent.get().try_as<Controls::ItemsControl>();
        if (!owner) owner = Controls::ItemsControl::GetItemsOwner(self());
        if (owner && (!panel.get() || (initialized && blueprint.get() != owner.ItemsPanel())))
        {
            auto control = get_self<ItemsControl>(owner);
            auto target = owner.ItemsPanelRoot();
            if (!target || node(target).visual_parent())
                target = control->ItemsControl::default_content().as<Controls::Panel>();
            attach(target);
        }
        if (owner)
        {
            blueprint = owner.ItemsPanel();
            initialized = true;
        }
        auto configure = [&](auto& slot, Object const& value, Xaml::DataTemplate const& contentTemplate,
            Media::Animation::TransitionCollection const& transitions)
        {
            auto host = slot.get();
            if (!host)
            {
                host = Controls::ContentControl{};
                host.IsTabStop(false);
                host.HorizontalContentAlignment(Xaml::HorizontalAlignment::Stretch);
                host.VerticalContentAlignment(Xaml::VerticalAlignment::Stretch);
                slot.set(host);
                adopt(host);
            }
            if (host.ContentTemplate() != contentTemplate) host.ContentTemplate(contentTemplate);
            if (host.ContentTransitions() != transitions) host.ContentTransitions(transitions);
            if (host.Content() != value) host.Content(value);
            host.Visibility(value || contentTemplate ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
        };
        configure(first, Header(), HeaderTemplate(), HeaderTransitions());
        configure(last, Footer(), FooterTemplate(), FooterTransitions());
    }

    ItemsPresenter::Visuals ItemsPresenter::children()
    {
        Visuals result;
        if (auto head = first.get()) result.push_back(head);
        if (auto middle = panel.get()) result.push_back(middle);
        if (auto tail = last.get()) result.push_back(tail);
        return result;
    }

    ItemsPresenter::Axis ItemsPresenter::orientation()
    {
        auto host = panel.get();
        if (auto stack = host.try_as<Controls::StackPanel>()) return stack.Orientation();
        if (auto stack = host.try_as<Controls::ItemsStackPanel>()) return stack.Orientation();
        if (auto stack = host.try_as<Controls::VirtualizingStackPanel>()) return stack.Orientation();
        auto cross = [](Axis axis) { return axis == Axis::Horizontal ? Axis::Vertical : Axis::Horizontal; };
        if (auto wrap = host.try_as<Controls::ItemsWrapGrid>()) return cross(wrap.Orientation());
        if (auto wrap = host.try_as<Controls::WrapGrid>()) return cross(wrap.Orientation());
        if (auto wrap = host.try_as<Controls::VariableSizedWrapGrid>()) return cross(wrap.Orientation());
        return Axis::Vertical;
    }

    ItemsPresenter::Size ItemsPresenter::MeasureOverride(Size const& available)
    {
        prepare_panel();
        bool across = orientation() == Axis::Horizontal;
        auto p = Padding();
        float w = float(p.Left + p.Right), h = float(p.Top + p.Bottom);
        Size limit{ across ? INFINITY : std::max(0.f, available.Width - w),
            across ? std::max(0.f, available.Height - h) : INFINITY };
        float length{}, breadth{};
        for (auto const& child : children())
        {
            child.Measure(limit);
            auto desired = child.DesiredSize();
            length += across ? desired.Width : desired.Height;
            breadth = std::max(breadth, across ? desired.Height : desired.Width);
        }
        return { w + (across ? length : breadth), h + (across ? breadth : length) };
    }

    ItemsPresenter::Size ItemsPresenter::ArrangeOverride(Size const& size)
    {
        bool across = orientation() == Axis::Horizontal;
        auto p = Padding();
        float x = float(p.Left), y = float(p.Top);
        float w = std::max(0.f, size.Width - float(p.Left + p.Right));
        float h = std::max(0.f, size.Height - float(p.Top + p.Bottom));
        auto sizes = metrics(orientation());
        for (auto const& child : children())
        {
            auto desired = child.DesiredSize();
            float length = across ? desired.Width : desired.Height;
            if (child == panel.get()) length = std::max(length, (across ? w : h) - sizes.header - sizes.footer);
            child.Arrange({ x, y, across ? length : w, across ? h : length });
            if (across) x += length;
            else y += length;
        }
        if (horizontal && *horizontal != metrics(Axis::Horizontal)) notify(Axis::Horizontal);
        if (vertical && *vertical != metrics(Axis::Vertical)) notify(Axis::Vertical);
        return size;
    }

    ItemsPresenter::Metrics ItemsPresenter::metrics(Axis axis)
    {
        bool across = axis == Axis::Horizontal;
        auto p = Padding();
        auto length = [across](Visual const& part)
        {
            if (!part || part.Visibility() == Xaml::Visibility::Collapsed) return 0.f;
            return across ? part.DesiredSize().Width : part.DesiredSize().Height;
        };
        return { float(across ? p.Left : p.Top), length(first.get()), length(panel.get()),
            length(last.get()), float(across ? p.Right : p.Bottom) };
    }

    bool ItemsPresenter::regular(Axis axis)
    {
        auto info = panel.get().try_as<Primitives::IScrollSnapPointsInfo>();
        if (axis != orientation() || !info) return false;
        if (!(axis == Axis::Horizontal ? info.AreHorizontalSnapPointsRegular() : info.AreVerticalSnapPointsRegular())) return false;
        auto m = metrics(axis);
        if (!m.leading && !m.header && !m.footer && !m.trailing) return true;
        float offset{};
        auto size = std::floor(info.GetRegularSnapPoints(axis, Alignment::Near, offset));
        return std::floor(m.leading) == size && std::floor(m.trailing) == size &&
            std::floor(m.header) == size && std::floor(m.footer) == size;
    }

    float ItemsPresenter::GetRegularSnapPoints(Axis axis, Alignment alignment, float& offset)
    {
        offset = 0;
        if (axis != orientation()) return 0;
        if (!regular(axis)) throw hresult_error(E_FAIL);
        auto info = panel.get().as<Primitives::IScrollSnapPointsInfo>();
        auto interval = info.GetRegularSnapPoints(axis, alignment, offset);
        auto m = metrics(axis);
        (axis == Axis::Horizontal ? horizontal : vertical) = m;
        offset += alignment == Alignment::Far ? m.trailing : m.leading;
        return interval;
    }

    ItemsPresenter::Points ItemsPresenter::GetIrregularSnapPoints(Axis axis, Alignment alignment)
    {
        auto result = single_threaded_vector<float>();
        if (axis != orientation()) return result.GetView();
        if (regular(axis)) throw hresult_error(E_FAIL);
        auto m = metrics(axis);
        (axis == Axis::Horizontal ? horizontal : vertical) = m;
        auto factor = alignment == Alignment::Near ? 0.f : alignment == Alignment::Center ? 0.5f : 1.f;
        if (m.header > 0) result.Append(m.leading + m.header * factor);
        if (auto info = panel.get().try_as<Primitives::IScrollSnapPointsInfo>())
        {
            if (axis == Axis::Horizontal ? info.AreHorizontalSnapPointsRegular() : info.AreVerticalSnapPointsRegular())
            {
                float offset{};
                auto interval = info.GetRegularSnapPoints(axis, alignment, offset);
                if (alignment == Alignment::Far) offset = interval;
                auto count = panel.get().Children().Size();
                for (uint32_t i = 0; i < count; ++i) result.Append(m.leading + m.header + offset + i * interval);
            }
            else if (auto points = info.GetIrregularSnapPoints(axis, alignment))
                for (float point : points) result.Append(m.leading + m.header + point);
        }
        if (m.footer > 0) result.Append(m.leading + m.header + m.panel + factor * m.footer);
        return result.GetView();
    }

    void ItemsPresenter::notify(Axis axis)
    {
        auto& query = axis == Axis::Horizontal ? horizontal : vertical;
        if (!query) return;
        query.reset();
        auto name = axis == Axis::Horizontal ? L"Microsoft.UI.Xaml.Controls.ItemsPresenter.HorizontalSnapPointsChanged"
            : L"Microsoft.UI.Xaml.Controls.ItemsPresenter.VerticalSnapPointsChanged";
        if (has_handler(name))
            raise<winrt::Windows::Foundation::EventHandler<Object>>(name, self(), make<Xaml::implementation::RoutedEventArgs>());
    }

    bool ItemsPresenter::AreHorizontalSnapPointsRegular() { return regular(Axis::Horizontal); }

    bool ItemsPresenter::AreVerticalSnapPointsRegular() { return regular(Axis::Vertical); }
}
