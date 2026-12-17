// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "xaml/Microsoft.UI.Xaml.Controls/SwapChainPanel/SwapChainPanel.h"
#include "xaml/Microsoft.UI.Xaml.Media/WindowsXamlManager/WindowsXamlManager.h"
#include "xaml/Microsoft.UI.Xaml.Hosting/DesktopWindowXamlSource/DesktopWindowXamlSource.h"
#include <winrt/Microsoft.UI.Composition.Interop.h>

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    using SwapManager = Hosting::implementation::WindowsXamlManager;

    swapchain::Presentation::Presentation()
    {
        // Keep the sprite stable across swap chain replacements. Independent
        // pointer input is associated with this visual, even before first paint.
        sprite = SwapManager::current().compositor.CreateSpriteVisual();
    }

    void swapchain::Presentation::set(IDXGISwapChain* chain, HANDLE handle, bool background)
    {
        auto compositor = sprite.Compositor();
        auto interop = compositor.as<UI::Composition::ICompositorSwapChainInterop>();
        UI::Composition::ICompositionSurface surface{ nullptr };
        if (chain)
        {
            com_ptr<IDXGISwapChain1> modern;
            if (FAILED(chain->QueryInterface(__uuidof(IDXGISwapChain1), modern.put_void())))
                throw hresult_error(HRESULT(0x88000000u | 6912u), L"A composition swap chain is required.");
            if (background)
            {
                DXGI_SWAP_CHAIN_DESC1 desc{};
                check_hresult(modern->GetDesc1(&desc));
                if (desc.AlphaMode != DXGI_ALPHA_MODE_IGNORE && desc.AlphaMode != DXGI_ALPHA_MODE_UNSPECIFIED)
                    throw hresult_error(HRESULT(0x88000000u | 6911u), L"SwapChainBackgroundPanel requires an opaque swap chain.");
            }
            check_hresult(interop->CreateCompositionSurfaceForSwapChain(chain, &surface));
        }
        else if (handle) check_hresult(interop->CreateCompositionSurfaceForHandle(handle, &surface));

        // Do not release the previous chain if validation or import failed.
        UI::Composition::CompositionSurfaceBrush next{ nullptr };
        if (surface)
        {
            next = compositor.CreateSurfaceBrush(surface);
            next.Stretch(UI::Composition::CompositionStretch::Fill);
        }
        sprite.Brush(next);
        brush = next;
    }

    void swapchain::Presentation::paint(mux::runtime::Surface& target, mux::runtime::Rect const& rect, bool hitTarget)
    {
        if (!target.container || (!brush && !hitTarget)) return;
        if (!brush && !sprite.Brush()) sprite.Brush(sprite.Compositor().CreateColorBrush({ 0, 0, 0, 0 }));
        sprite.Offset({ rect.X - target.originX, rect.Y - target.originY, 0 });
        sprite.Size({ rect.Width, rect.Height });
        if (auto parent = sprite.Parent()) parent.Children().Remove(sprite);
        target.container.Children().InsertAtTop(sprite);
    }

    int32_t SwapChainPanel::query_interface_tearoff(guid const& id, void** result) const noexcept
    {
        if (id != guid{ __uuidof(swapchain::PanelNative) } && id != guid{ __uuidof(swapchain::PanelNative2) }) return E_NOINTERFACE;
        *result = static_cast<swapchain::PanelNative2*>(&native);
        native.AddRef();
        return S_OK;
    }

    HRESULT __stdcall SwapChainPanel::Native::SetSwapChain(IDXGISwapChain* chain) noexcept
    {
        return owner.set(chain, nullptr);
    }

    HRESULT __stdcall SwapChainPanel::Native::SetSwapChainHandle(HANDLE handle) noexcept
    {
        return owner.set(nullptr, handle);
    }

    HRESULT SwapChainPanel::set(IDXGISwapChain* chain, HANDLE handle) noexcept try
    {
        tracking.check_thread();
        presentation.set(chain, handle, false);
        InvalidateMeasure();
        return S_OK;
    }
    catch (...) { return to_hresult(); }

    SwapChainPanel::~SwapChainPanel()
    {
        if (input)
        {
            try { PointerSource::RemoveForVisual(presentation.sprite); }
            catch (hresult_error const&) {} // The input thread may have shut down.
        }
    }

    SwapChainPanel::PointerSource SwapChainPanel::CreateCoreIndependentInputSource(Kinds const& kinds)
    {
        if (thread == GetCurrentThreadId()) throw hresult_wrong_thread();
        std::scoped_lock lock(inputMutex);
        auto visual = presentation.sprite;
        PointerSource::RemoveForVisual(visual);
        input = false;
        PointerSource source{ nullptr };
        if (kinds != Kinds::None)
        {
            source = PointerSource::GetForVisual(visual);
            if (!source.TrySetDeviceKinds(kinds))
            {
                PointerSource::RemoveForVisual(visual);
                throw hresult_error(E_UNEXPECTED);
            }
            input = true;
        }
        if (dispatcher) dispatcher.TryEnqueue([weak = get_weak()]
        {
            if (auto owner = weak.get()) owner->InvalidateMeasure();
        });
        return source;
    }

    SwapChainPanel::Size SwapChainPanel::composition_scale()
    {
        tracking.check_thread();
        if (auto current = host())
        {
            auto m = world_transform();
            auto scale = float(current->root.RasterizationScale());
            return { scale * std::hypot(m._11, m._12), scale * std::hypot(m._21, m._22) };
        }
        // Before insertion the panel uses the thread's root scale.
        for (auto const& weak : SwapManager::current().roots)
            if (auto island = weak.get())
                if (auto current = get_self<Hosting::implementation::DesktopWindowXamlSource>(island)->host)
                {
                    auto scale = float(current->root.RasterizationScale());
                    return { scale, scale };
                }
        return { 1, 1 };
    }

    void SwapChainPanel::replaced(Property const& key, Object const& previous, Object const& next)
    {
        if (&key == &VisibilityDescriptor) drawn = false;
        Grid::replaced(key, previous, next);
    }

    void SwapChainPanel::paint(Surface& target, Rect const& rect, double opacity)
    {
        auto scale = composition_scale();
        if (!drawn || last != scale)
        {
            last = scale;
            drawn = true;
            update(CompositionScaleXDescriptor, Source::Inherited, box_value(scale.Width));
            update(CompositionScaleYDescriptor, Source::Inherited, box_value(scale.Height));
            using Handler = winrt::Windows::Foundation::TypedEventHandler<Controls::SwapChainPanel, Object>;
            queue_event<Handler>(L"Microsoft.UI.Xaml.Controls.SwapChainPanel.CompositionScaleChanged",
                self().as<Controls::SwapChainPanel>(), Object{ nullptr });
        }
        Grid::paint(target, rect, opacity);
        presentation.paint(target, rect, input);
    }

    float SwapChainPanel::DefaultCompositionScaleX() { return 1; }

    float SwapChainPanel::DefaultCompositionScaleY() { return 1; }

    float SwapChainPanel::CompositionScaleX() { return composition_scale().Width; }

    float SwapChainPanel::CompositionScaleY() { return composition_scale().Height; }

    void SwapChainPanel::changing_root(bool) { drawn = false; }
}
