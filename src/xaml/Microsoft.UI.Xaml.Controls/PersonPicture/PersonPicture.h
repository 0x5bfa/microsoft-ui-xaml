// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#pragma once

#include <winrt/Windows.ApplicationModel.Contacts.h>
#include "Controls.PersonPicture.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    struct PersonPicture : generated::PersonPictureT<PersonPicture>
    {
        PersonPicture();
        Visual default_content() override;
        Peer OnCreateAutomationPeer() override;
        void OnApplyTemplate() override;
        void loaded(bool, bool) override;
        void replaced(Property const&, Object const&, Object const&) override;
        void paint(Surface&, Rect const&, double) override;

    private:
        void UpdateDefaultBrushes();
        using ContactInfo = winrt::Windows::ApplicationModel::Contacts::Contact;
        using StreamReference = winrt::Windows::Storage::Streams::IRandomAccessStreamReference;
        static hstring InitialsFor(ContactInfo const&);
        static hstring InitialsFor(hstring const&);
        void UpdatePerson();
        void UpdateBadge();
        void UpdateAutomationName();
        void UpdatePartSizes(double);
        void UpdateContact(bool changed);
        void CancelImage();
        static winrt::Windows::Foundation::IAsyncAction LoadImage(weak_ref<PersonPicture>, StreamReference, uint64_t);
        Media::ImageSource CurrentImage();
        hstring m_displayInitials, m_contactInitials;
        mux::runtime::tracker_ref<Media::ImageSource> m_contactImage{ tracking };
        mux::runtime::tracker_ref<winrt::Windows::Foundation::IAsyncAction> m_loading{ tracking };
        uint64_t m_generation{};
        bool m_reload{};
    };
}
