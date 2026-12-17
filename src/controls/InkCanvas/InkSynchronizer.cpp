// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_INKPRESENTER)
    winrt::Windows::Foundation::Collections::IVectorView<inking::InkStroke> InkSynchronizer::BeginDry()
    {
        std::vector<inking::InkStroke> strokes;
        RunOnInkHostThreadSync(m_owner,
            [this, &strokes](inking::InkPresenter const&)
            {
                if (!m_osSynchronizer)
                {
                    return;
                }
                auto dry = m_osSynchronizer.BeginDry();
                if (dry && dry.Size())
                {
                    strokes.resize(dry.Size(), nullptr);
                    dry.GetMany(0, strokes);
                }
            },
            /* pumpMessages */ false);
        // Build the returned collection on the calling (UI) thread so the app is never handed an
        // ink-thread-affine object.
        return winrt::single_threaded_vector<inking::InkStroke>(std::move(strokes)).GetView();
    }

    void InkSynchronizer::EndDry()
    {
        RunOnInkHostThreadSync(m_owner,
            [this](inking::InkPresenter const&)
            {
                if (m_osSynchronizer)
                {
                    m_osSynchronizer.EndDry();
                }
            },
            /* pumpMessages */ false);
    }
#else
#include "Controls.InkSynchronizer.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    InkSynchronizer::InkSynchronizer(winrt::weak_ref<muxc::InkPresenter> const& owner) : m_owner(owner) {}

    void InkSynchronizer::Initialize(inking::InkSynchronizer const& osSynchronizer) noexcept { m_osSynchronizer = osSynchronizer; }
}
#endif
