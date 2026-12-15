// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/MapControl/MapControl.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/MapControl/MapPage.h"
#include "runtime/Microsoft.UI.Xaml.Controls/MapControl/MapElementsLayer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/MapControl/MapElementClickEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/MapControl/MapControlMapServiceErrorOccurredEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/WebView2/WebView2.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InfoBar/BarResources.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/FrameworkElementAutomationPeer/FrameworkElementAutomationPeer.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation/AutomationProperties/AutomationProperties.mux.h"
#include "Controls.MapIcon.mux.g.h"
#include <winrt/Windows.Data.Json.h>
#include <winrt/Windows.Globalization.h>
#include <winrt/Windows.Devices.Geolocation.h>
#include <winrt/Microsoft.Web.WebView2.Core.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        namespace json = winrt::Windows::Data::Json;
        namespace geo = winrt::Windows::Devices::Geolocation;
        using Value = json::JsonValue;
        using Properties = Automation::implementation::AutomationProperties;
        using LayersChanged = map_vectors::IObservableVector<Controls::MapLayer>;
        using ElementsChanged = map_vectors::IObservableVector<Controls::MapElement>;

        hstring new_document()
        {
            guid id{};
            check_hresult(CoCreateGuid(reinterpret_cast<GUID*>(&id)));
            return to_hstring(id);
        }

        bool valid_index(double index, uint32_t count)
        {
            return index >= 0 && index < count && index == std::trunc(index);
        }
    }

    struct MapControl::Observers
    {
        struct PropertyWatch
        {
            weak_ref<Xaml::DependencyObject> target;
            Xaml::DependencyProperty property;
            int64_t token;
        };

        bool queued{};
        LayersChanged::VectorChanged_revoker layers;
        std::vector<ElementsChanged::VectorChanged_revoker> elements;
        std::vector<PropertyWatch> properties;

        void watch(Xaml::DependencyObject const& target, Identifier const& property, Callback const& changed)
        {
            properties.push_back({ make_weak(target), property, target.RegisterPropertyChangedCallback(property, changed) });
        }

        ~Observers()
        {
            for (auto const& watch : properties)
            {
                try
                {
                    if (auto target = watch.target.get())
                        target.UnregisterPropertyChangedCallback(watch.property, watch.token);
                }
                catch (hresult_error const&) {}
            }
        }
    };

    MapControl::MapControl()
    {
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::MapControl>())));
        initialize(DefaultStyleResourceUriDescriptor, bar_style_uri());
        Layers(make<MapVector<Controls::MapLayer>>());
    }

    MapControl::~MapControl() = default;

    MapControl::Visual MapControl::default_content()
    {
        auto view = make<WebView2>();
        view.Name(L"PART_WebView2");
        get_self<WebView2>(view)->scopeRoot = true;
        return view;
    }

    MapControl::Peer MapControl::OnCreateAutomationPeer()
    {
        return make<Automation::Peers::implementation::FrameworkElementAutomationPeer>(element());
    }

    void MapControl::disconnect()
    {
        received.revoke();
        failed.revoke();
        navigating.revoke();
        navigated.revoke();
        observers.reset();
        browser = {};
        document.clear();
        ready = false;
    }

    void MapControl::OnApplyTemplate()
    {
        disconnect();
        auto view = GetTemplateChild(L"PART_WebView2").try_as<Browser>();
        if (!view) return;

        browser = make_weak(view);
        auto weak = get_weak();
        received = view.WebMessageReceived(auto_revoke, [weak](auto const& sender, auto const& args)
        {
            if (auto map = weak.get(); map && map->browser.get() == sender && args.Source() == L"about:blank")
                map->receive(args.WebMessageAsJson());
        });
        navigating = view.NavigationStarting(auto_revoke, [weak](auto const& sender, auto const& args)
        {
            if (auto map = weak.get(); map && map->browser.get() == sender)
            {
                // A link in the map must not turn the control into a general
                // purpose browser that receives the next subscription key.
                if (map->ready) args.Cancel(true);
            }
        });
        navigated = view.NavigationCompleted(auto_revoke, [weak](auto const& sender, auto const& args)
        {
            if (auto map = weak.get(); map && map->browser.get() == sender && !map->ready && !args.IsSuccess())
                map->error(L"Unable to load the map document.");
        });
        failed = view.CoreProcessFailed(auto_revoke, [weak](auto const& sender, auto const& args)
        {
            if (auto map = weak.get(); map && map->browser.get() == sender)
            {
                if (args.ProcessFailedKind() == web::CoreWebView2ProcessFailedKind::BrowserProcessExited)
                {
                    map->ready = false;
                    map->observers.reset();
                    map->document = new_document();
                    setup(weak, sender, map->document);
                }
            }
        });
        document = new_document();
        setup(weak, view, document);
    }

    fire_and_forget MapControl::setup(weak_ref<MapControl> weak, Browser view, hstring page)
    {
        try
        {
            // Azure Maps requires third-party requests. Restrict its tracking
            // prevention setting to a separate profile and leave any browser
            // already configured by a custom template unchanged.
            constexpr auto profileName = L"WinUIMapControl";
            if (!view.CoreWebView2())
            {
                web::CoreWebView2EnvironmentOptions settings;
                auto languages = winrt::Windows::Globalization::ApplicationLanguages::Languages();
                if (languages.Size()) settings.Language(languages.GetAt(0));
                auto environment = co_await web::CoreWebView2Environment::CreateWithOptionsAsync(L"", L"", settings);
                if (auto owner = weak.get(); !owner || owner->document != page) co_return;
                auto options = environment.CreateCoreWebView2ControllerOptions();
                options.ProfileName(profileName);
                co_await view.EnsureCoreWebView2Async(environment, options);
            }
            auto map = weak.get();
            if (!map || map->document != page || map->browser.get() != view) co_return;
            if (auto core = view.CoreWebView2())
            {
                auto profile = core.Profile();
                if (profile.ProfileName() == profileName)
                    profile.PreferredTrackingPreventionLevel(web::CoreWebView2TrackingPreventionLevel::None);
                view.NavigateToString(map_page(page));
                co_return;
            }
        }
        catch (hresult_error const&) {}
        if (auto map = weak.get(); map && map->document == page)
            map->error(L"Unable to initialize the WebView2 map host.");
    }

    void MapControl::replaced(Property const& property, Object const& old, Object const& next)
    {
        if (&property == &TemplateDescriptor) disconnect();
        Control::replaced(property, old, next);
        if (&property == &LayersDescriptor || &property == &CenterDescriptor || &property == &ZoomLevelDescriptor ||
            &property == &InteractiveControlsVisibleDescriptor || &property == &MapServiceTokenDescriptor)
            refresh();
    }

    void MapControl::refresh()
    {
        if (!ready) return;
        if (refreshing)
        {
            pending = true;
            return;
        }
        refreshing = true;
        struct Reset { bool& flag; ~Reset() { flag = false; } } reset{ refreshing };
        do
        {
            pending = false;
            auto view = browser.get();
            if (!ready || !view) return;
            auto core = view.CoreWebView2();
            if (!core || core.Source() != L"about:blank") return;
            auto page = document;

            // A layer may belong to several maps. Observe each current vector
            // until it is replaced or its owner leaves this map.
            auto next = std::make_unique<Observers>();
            auto changed = [weak = get_weak()](auto const&, auto const&)
            {
                auto map = weak.get();
                if (!map || !map->ready) return;
                if (!map->refreshing && map->observers)
                {
                    // A batch of Append/SetAt calls needs one snapshot. Reject
                    // clicks for the old indexes as soon as membership changes.
                    if (std::exchange(map->observers->queued, true)) return;
                    auto ticket = ++map->revision;
                    if (auto queue = map->DispatcherQueue(); queue && queue.TryEnqueue([weak, ticket]
                    {
                        if (auto current = weak.get(); current && current->revision == ticket) current->refresh();
                    })) return;
                }
                map->refresh();
            };
            json::JsonObject model;
            model.SetNamedValue(L"page", Value::CreateStringValue(page));
            model.SetNamedValue(L"revision", Value::CreateNumberValue(++revision));
            model.SetNamedValue(L"token", Value::CreateStringValue(MapServiceToken()));
            auto center = Center();
            auto position = center ? center.Position() : geo::BasicGeoposition{};
            model.SetNamedValue(L"longitude", Value::CreateNumberValue(position.Longitude));
            model.SetNamedValue(L"latitude", Value::CreateNumberValue(position.Latitude));
            auto zoom = ZoomLevel();
            if (ReadLocalValue(ZoomLevelProperty()) == mux::runtime::unset_value() && zoom == 0) zoom = 3;
            model.SetNamedValue(L"zoom", Value::CreateNumberValue(std::isfinite(zoom) ? zoom : 3));
            model.SetNamedValue(L"controls", Value::CreateBooleanValue(InteractiveControlsVisible()));

            auto layers = Layers();
            if (auto observable = layers.try_as<LayersChanged>())
                next->layers = observable.VectorChanged(auto_revoke, changed);
            json::JsonArray pins;
            hstring defaultName;
            for (uint32_t i = 0; layers && i < layers.Size(); ++i)
            {
                auto layer = layers.GetAt(i).try_as<Controls::MapElementsLayer>();
                if (!layer) continue;
                next->watch(layer, MapElementsLayer::MapElementsProperty(), changed);
                auto elements = layer.MapElements();
                if (auto observable = elements.try_as<ElementsChanged>())
                    next->elements.push_back(observable.VectorChanged(auto_revoke, changed));
                for (uint32_t index = 0; elements && index < elements.Size(); ++index)
                {
                    auto icon = elements.GetAt(index).try_as<Controls::MapIcon>();
                    if (!icon) continue;
                    next->watch(icon, MapIcon::LocationProperty(), changed);
                    next->watch(icon, Properties::NameProperty(), changed);
                    auto location = icon.Location();
                    if (!location) continue;
                    auto point = location.Position();
                    auto name = Properties::GetName(icon);
                    if (name.empty())
                    {
                        if (defaultName.empty()) defaultName = bar_resource(L"AutomationNameMapIcon", L"Pinned location");
                        name = defaultName;
                    }
                    json::JsonArray coordinates;
                    coordinates.Append(Value::CreateNumberValue(point.Longitude));
                    coordinates.Append(Value::CreateNumberValue(point.Latitude));
                    json::JsonObject pin;
                    pin.SetNamedValue(L"layer", Value::CreateNumberValue(i));
                    pin.SetNamedValue(L"index", Value::CreateNumberValue(index));
                    pin.SetNamedValue(L"position", coordinates);
                    pin.SetNamedValue(L"name", Value::CreateStringValue(name));
                    pins.Append(pin);
                }
            }
            if (pending || document != page) continue;
            model.SetNamedValue(L"pins", pins);
            observers = std::move(next);
            try { core.PostWebMessageAsJson(model.Stringify()); }
            catch (hresult_error const&) { error(L"Unable to update the map document."); }
        }
        while (pending);
    }

    void MapControl::receive(hstring const& text)
    {
        json::JsonObject message{ nullptr };
        if (document.empty() || !json::JsonObject::TryParse(text, message) ||
            message.GetNamedString(L"page", L"") != document) return;
        auto type = message.GetNamedString(L"type", L"");
        if (type == L"mapReady")
        {
            ready = true;
            refresh();
            return;
        }
        if (!ready) return;
        if (type == L"javascriptError")
        {
            message.Remove(L"page");
            error(message.Stringify());
            return;
        }
        if (type != L"pushpinClickEvent" || message.GetNamedNumber(L"revision", -1) != revision) return;
        auto layerIndex = message.GetNamedNumber(L"layer", -1);
        auto pointIndex = message.GetNamedNumber(L"point", -1);
        auto layers = Layers();
        if (!layers || !valid_index(layerIndex, layers.Size())) return;
        auto layer = layers.GetAt(uint32_t(layerIndex)).try_as<Controls::MapElementsLayer>();
        if (!layer) return;
        auto elements = layer.MapElements();
        if (!elements || !valid_index(pointIndex, elements.Size())) return;
        auto icon = elements.GetAt(uint32_t(pointIndex)).try_as<Controls::MapIcon>();
        if (!icon || !icon.Location()) return;

        // Take both references before calling app code. The first callback
        // may remove the clicked pin or clear the entire layer collection.
        auto args = make<MapElementClickEventArgs>(icon.Location(), icon);
        using Handler = winrt::Windows::Foundation::TypedEventHandler<Controls::MapControl, Controls::MapElementClickEventArgs>;
        raise<Handler>(L"Microsoft.UI.Xaml.Controls.MapControl.MapElementClick", get_strong().as<Controls::MapControl>(), args);
        get_self<MapElementsLayer>(layer)->raise_click(args);
    }

    void MapControl::error(hstring const& diagnostic)
    {
        using Handler = winrt::Windows::Foundation::TypedEventHandler<Controls::MapControl,
            Controls::MapControlMapServiceErrorOccurredEventArgs>;
        auto args = make<MapControlMapServiceErrorOccurredEventArgs>(diagnostic);
        raise<Handler>(L"Microsoft.UI.Xaml.Controls.MapControl.MapServiceErrorOccurred",
            get_strong().as<Controls::MapControl>(), args);
    }
}
