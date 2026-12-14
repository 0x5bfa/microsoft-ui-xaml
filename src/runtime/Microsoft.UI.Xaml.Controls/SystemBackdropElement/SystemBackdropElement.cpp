// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/SystemBackdropElement/SystemBackdropElement.mux.h"
#include "runtime/Microsoft.UI.Xaml.Hosting/ElementCompositionPreview/ElementCompositionPreview.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        using Preview = Hosting::implementation::ElementCompositionPreview;
        using Target = UI::Composition::ICompositionSupportsSystemBackdrop;

        // Same proportional split as SharedHelpers::ClampCornerRadii, applied
        // independently to the horizontal and vertical edges of each corner.
        std::pair<float, float> clamp_radii(float first, float second, float length)
        {
            auto total = first + second;
            if (total > 0 && total > length) return { first / total * length, second / total * length };
            return { first, second };
        }
    }

    SystemBackdropElement::SystemBackdropElement()
    {
        Loaded([weak = get_weak()](auto const&, auto const&)
        {
            if (auto owner = weak.get()) owner->synchronize();
        });
        Unloaded([weak = get_weak()](auto const&, auto const&)
        {
            // The deferred notification can arrive after a subsequent load.
            if (auto owner = weak.get(); owner && !owner->IsLoaded()) owner->synchronize();
        });
    }

    SystemBackdropElement::~SystemBackdropElement()
    {
        try { disconnect(); } catch (...) {}
        try { release(false); } catch (...) {}
    }

    void SystemBackdropElement::replaced(Property const& property, Object const& oldValue, Object const& newValue)
    {
        FrameworkElement::replaced(property, oldValue, newValue);
        if (&property == &SystemBackdropDescriptor) synchronize();
        else if (&property == &CornerRadiusDescriptor) resize_placement();
    }

    SystemBackdropElement::Size SystemBackdropElement::ArrangeOverride(Size const& size)
    {
        auto result = FrameworkElement::ArrangeOverride(size);
        arranged = result;
        synchronize();
        return result;
    }

    void SystemBackdropElement::disconnect()
    {
        if (auto backdrop = std::exchange(connected, {}).get())
            backdrop.as<Media::ISystemBackdropOverrides>().OnTargetDisconnected(link.as<Target>());
    }

    void SystemBackdropElement::release(bool detach)
    {
        attachedRoot = {};
        clip = nullptr;
        if (auto old = std::exchange(link, nullptr))
        {
            if (detach && Preview::GetElementChildVisual(self()) == old.PlacementVisual())
                Preview::SetElementChildVisual(self(), nullptr);
            old.Close();
        }
    }

    void SystemBackdropElement::synchronize()
    {
        if (updating)
        {
            pending = true;
            return;
        }
        updating = true;
        struct Reset { bool& value; ~Reset() { value = false; } } reset{ updating };
        // A custom backdrop may change the property or reparent the element
        // from either callback. Finish each transition before sampling again.
        do
        {
            pending = false;
            auto current = XamlRoot();
            auto backdrop = current && IsLoaded() ? SystemBackdrop() : nullptr;
            if (link && (!backdrop || attachedRoot.get() != current || connected.get() != backdrop))
            {
                try { disconnect(); }
                catch (...)
                {
                    release(true);
                    throw;
                }
                if (!backdrop || attachedRoot.get() != current) release(true);
                if (pending) continue;
            }
            if (!backdrop) return;
            if (!link)
            {
                auto compositor = Preview::GetElementVisual(self()).Compositor();
                auto next = Link::Create(compositor);
                auto bounds = compositor.CreateRectangleClip();
                Preview::SetElementChildVisual(self(), next.PlacementVisual());
                link = next;
                clip = bounds;
                attachedRoot = current;
            }
            if (!connected.get())
            {
                connected = backdrop;
                try { backdrop.as<Media::ISystemBackdropOverrides>().OnTargetConnected(link.as<Target>(), current); }
                catch (...)
                {
                    try { disconnect(); } catch (...) {}
                    release(true);
                    throw;
                }
            }
            if (!pending) resize_placement();
        }
        while (pending);
    }

    void SystemBackdropElement::resize_placement()
    {
        if (!link) return;
        auto visual = link.PlacementVisual();
        visual.Size({ arranged.Width, arranged.Height });
        visual.Offset({ 0, 0, 0 });
        clip.Left(0);
        clip.Top(0);
        clip.Right(arranged.Width);
        clip.Bottom(arranged.Height);

        auto r = CornerRadius();
        auto [tlx, trx] = clamp_radii(float(r.TopLeft), float(r.TopRight), arranged.Width);
        auto [blx, brx] = clamp_radii(float(r.BottomLeft), float(r.BottomRight), arranged.Width);
        auto [tly, bly] = clamp_radii(float(r.TopLeft), float(r.BottomLeft), arranged.Height);
        auto [topRightY, bry] = clamp_radii(float(r.TopRight), float(r.BottomRight), arranged.Height);
        clip.TopLeftRadius({ tlx, tly });
        clip.TopRightRadius({ trx, topRightY });
        clip.BottomLeftRadius({ blx, bly });
        clip.BottomRightRadius({ brx, bry });
        visual.Clip(clip);
    }
}
