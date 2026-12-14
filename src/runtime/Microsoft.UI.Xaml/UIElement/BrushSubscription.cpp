// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Media/Brush/Brush.mux.h"
#include "runtime/Microsoft.UI.Xaml.Media/GradientStopCollection/GradientStopCollection.mux.h"
#include "runtime/Microsoft.UI.Xaml/UIElement/UIElement.mux.h"

namespace winrt::Microsoft::UI::Xaml::implementation
{
    // The owner retains the subscription. Neither the brush nor a shared stop
    // should keep an element or another element's subscription alive.
    struct UIElement::BrushSubscription : std::enable_shared_from_this<BrushSubscription>
    {
        using Stops = winrt::Windows::Foundation::Collections::IObservableVector<Media::GradientStop>;
        struct Stop
        {
            weak_ref<Media::GradientStop> value;
            int64_t color, offset;
        };
        weak_ref<UIElement> owner;
        weak_ref<Media::Brush> brush;
        weak_ref<Media::GradientStopCollection> linear;
        weak_ref<Stops> radial;
        event_token invalidated{}, edited{};
        std::vector<Stop> stops;

        void clear()
        {
            for (auto& stop : stops)
                if (auto value = stop.value.get())
                {
                    value.UnregisterPropertyChangedCallback(Media::GradientStop::ColorProperty(), stop.color);
                    value.UnregisterPropertyChangedCallback(Media::GradientStop::OffsetProperty(), stop.offset);
                }
            stops.clear();
            if (auto value = linear.get())
                get_self<Media::implementation::GradientStopCollection>(value)->edited.remove(edited);
            if (auto value = radial.get()) value.VectorChanged(edited);
            linear = weak_ref<Media::GradientStopCollection>{};
            radial = weak_ref<Stops>{};
        }

        ~BrushSubscription()
        {
            try
            {
                if (auto value = brush.get()) get_self<Media::implementation::Brush>(value)->invalidated.remove(invalidated);
                clear();
            }
            catch (hresult_error const&) { /* A tracked object has disconnected. */ }
        }

        void redraw()
        {
            if (auto target = owner.get()) target->InvalidateMeasure();
        }

        void observe_stops()
        {
            clear();
            auto value = brush.get();
            if (!value) return;
            auto attach = [&](auto const& list)
            {
                Xaml::DependencyPropertyChangedCallback changed = [weak = weak_from_this()](auto&&, auto&&)
                {
                    if (auto item = weak.lock()) item->redraw();
                };
                for (auto const& stop : list)
                    if (stop)
                        stops.push_back({ make_weak(stop),
                            stop.RegisterPropertyChangedCallback(Media::GradientStop::ColorProperty(), changed),
                            stop.RegisterPropertyChangedCallback(Media::GradientStop::OffsetProperty(), changed) });
            };
            auto update = [weak = weak_from_this()]
            {
                if (auto item = weak.lock())
                {
                    item->observe_stops();
                    item->redraw();
                }
            };
            if (auto gradient = value.try_as<Media::LinearGradientBrush>())
            {
                if (auto list = gradient.GradientStops())
                {
                    linear = list;
                    edited = get_self<Media::implementation::GradientStopCollection>(list)->edited.add(update);
                    attach(list);
                }
            }
            else if (auto gradient = value.try_as<Media::RadialGradientBrush>())
            {
                auto list = gradient.GradientStops();
                radial = list;
                edited = list.VectorChanged([update](auto&&, auto&&) { update(); });
                attach(list);
            }
        }

        void observe(Media::Brush const& value)
        {
            brush = value;
            auto impl = get_self<Media::implementation::Brush>(value);
            invalidated = impl->invalidated.add([weak = weak_from_this()](bool replaced)
            {
                if (auto item = weak.lock())
                {
                    if (replaced) item->observe_stops();
                    item->redraw();
                }
            });
            observe_stops();
        }
    };

    UIElement::~UIElement() = default;

    void UIElement::replaced(Property const& key, Object const&, Object const& next)
    {
        brushes.erase(&key);
        if (key.excludedFromVisualTree || !next) return;
        if (auto brush = next.try_as<Media::Brush>())
        {
            auto entry = std::make_shared<BrushSubscription>();
            entry->owner = get_weak();
            entry->observe(brush);
            brushes.emplace(&key, std::move(entry));
        }
    }
}
