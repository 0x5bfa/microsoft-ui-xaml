// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    // The map.html host is embedded so packaged and unpackaged controls use
    // the same page. Only the per-navigation GUID is inserted into script.
    // Tokens, labels and coordinates travel as structured WebView messages.
    inline hstring map_page(hstring const& document)
    {
        return hstring(LR"html(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<link href="https://atlas.microsoft.com/sdk/javascript/mapcontrol/2/atlas.min.css" rel="stylesheet">
<script src="https://atlas.microsoft.com/sdk/javascript/mapcontrol/2/atlas.min.js"></script>
<style>
    html, body, #mapContainer { width:100%; height:100%; padding:0; margin:0; overflow:hidden; }
    #mapContainer { position:relative; }
</style>
</head>
<body>
<div id="mapContainer"></div>
<script>
(() => {
    "use strict";
    const page = ")html") + document + LR"html(";
    const webview = window.chrome.webview;
    let map, state, applied, ready, reported;
    let controls = [];
    const markers = new Map();

    function sendErrorInfo(error) {
        if (reported) return;
        reported = true;
        const token = state.token;
        function redact(value) {
            let text = String(value ?? "");
            if (token) {
                text = text.split(token).join("[REDACTED]");
                text = text.split(encodeURIComponent(token)).join("[REDACTED]");
            }
            return text;
        }
        const name = redact(error?.name);
        const code = redact(error?.code) || name || "MapServiceError";
        const message = redact(error?.message);
        const stack = redact(error?.stack);
        const text = stack || message || redact(error) || name || code;
        webview.postMessage({ page, type:"javascriptError", code, name, message, stack, text });
    }

    function interactiveControlsVisible(enable) {
        if (enable && !controls.length) {
            controls = [
                new atlas.control.ZoomControl(), new atlas.control.CompassControl(),
                new atlas.control.PitchControl(), new atlas.control.StyleControl()
            ];
            map.controls.add(controls, { position:"top-right" });
        } else if (!enable && controls.length) {
            map.controls.remove(controls);
            controls = [];
        }
    }

    function addPoint(key, point) {
        const pin = new atlas.HtmlMarker({ position:point.position });
        const activate = () => {
            if (markers.get(key)?.pin !== pin) return;
            webview.postMessage({ page, type:"pushpinClickEvent", revision:state.revision,
                layer:point.layer, point:point.index });
        };
        map.markers.add(pin);
        const element = pin.getElement();
        element.setAttribute("tabindex", "0");
        element.setAttribute("role", "button");
        element.addEventListener("keydown", event => {
            if (event.key === "Enter" || event.key === " " || event.key === "Spacebar") {
                event.preventDefault();
                if (!event.repeat) activate();
            }
        });
        map.events.add("click", pin, activate);
        const marker = { pin, element, activate };
        markers.set(key, marker);
        return marker;
    }

    function render() {
        if (!ready) return;
        try {
            // Preserve camera changes made by the user when editing pins.
            if (applied && (applied.latitude !== state.latitude || applied.longitude !== state.longitude))
                map.setCamera({ center:[state.longitude, state.latitude] });
            if (applied && applied.zoom !== state.zoom) map.setCamera({ zoom:state.zoom });
            interactiveControlsVisible(state.controls);
            const removed = new Set(markers.keys());
            for (const point of state.pins) {
                const key = point.layer + "/" + point.index;
                removed.delete(key);
                const marker = markers.get(key) || addPoint(key, point);
                marker.pin.setOptions({ position:point.position });
                marker.element.setAttribute("aria-label", point.name);
            }
            for (const key of removed) {
                const marker = markers.get(key);
                map.events.remove("click", marker.pin, marker.activate);
                map.markers.remove(marker.pin);
                markers.delete(key);
            }
            applied = state;
        } catch (error) { sendErrorInfo(error); }
    }

    function initializeMap() {
        ready = reported = false;
        applied = undefined;
        controls = [];
        markers.clear();
        const old = map;
        map = undefined;
        try {
            if (old) old.dispose();
            const current = map = new atlas.Map("mapContainer", {
                center:[state.longitude, state.latitude],
                zoom:state.zoom,
                view:"Auto",
                authOptions:{ authType:"subscriptionKey", subscriptionKey:state.token }
            });
            current.events.add("ready", () => {
                if (current !== map) return;
                ready = true;
                render();
            });
            current.events.add("error", e => {
                if (current === map) sendErrorInfo(e?.error || e);
            });
        } catch (error) { sendErrorInfo(error); }
    }

    webview.addEventListener("message", ({data}) => {
        if (data.page !== page) return;
        const initialize = !state || state.token !== data.token;
        state = data;
        if (initialize) initializeMap();
        else render();
    });
    webview.postMessage({ page, type:"mapReady" });
})();
</script>
</body>
</html>)html";
    }
}
