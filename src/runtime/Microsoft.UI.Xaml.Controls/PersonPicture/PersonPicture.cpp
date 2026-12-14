// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Controls/PersonPicture/PersonPicture.mux.h"
#include "Controls.PersonPictureTemplateSettings.mux.g.h"
#include "runtime/Microsoft.UI.Xaml.Controls/InfoBar/BarResources.h"
#include "runtime/Microsoft.UI.Xaml.Controls/ProgressBar/ProgressBrushes.mux.h"
#include "runtime/Microsoft.UI.Xaml.Automation.Peers/PersonPictureAutomationPeer/PersonPictureAutomationPeer.mux.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    namespace
    {
        hstring plural_format(int32_t count)
        {
            auto key = count == 1 ? L"BadgeItemSingular" : count == 2 ? L"BadgeItemPlural7" :
                count <= 4 ? L"BadgeItemPlural2" : count <= 10 ? L"BadgeItemPlural5" :
                count <= 19 ? L"BadgeItemPlural6" : count % 10 == 1 ? L"BadgeItemPlural1" :
                (count % 10 >= 2 && count % 10 <= 4) ? L"BadgeItemPlural3" : L"BadgeItemPlural4";
            return bar_resource(key, count == 1 ? L"%1!s!, %2!u! item" : L"%1!s!, %2!u! items");
        }

        hstring format_name(hstring const& format, hstring const& name, int32_t count, hstring const& text)
        {
            auto description = reinterpret_cast<DWORD_PTR>(text.c_str());
            DWORD_PTR values[]{ reinterpret_cast<DWORD_PTR>(name.c_str()),
                count > 0 ? static_cast<DWORD_PTR>(count) : description, description };
            wchar_t* buffer{};
            auto length = FormatMessageW(FORMAT_MESSAGE_FROM_STRING | FORMAT_MESSAGE_ARGUMENT_ARRAY |
                FORMAT_MESSAGE_ALLOCATE_BUFFER, format.c_str(), 0, 0, reinterpret_cast<wchar_t*>(&buffer), 0,
                reinterpret_cast<va_list*>(values));
            std::unique_ptr<wchar_t, decltype(&LocalFree)> storage(buffer, LocalFree);
            return length ? hstring(buffer, length) : name;
        }
    }

    void PersonPicture::UpdateDefaultBrushes()
    {
        ProgressBrushes brushes(*this);
        brushes.set(ForegroundDescriptor, L"PersonPictureForegroundThemeBrush", { 228, 0, 0, 0 }, { 255, 255, 255, 255 });
        brushes.set(BackgroundDescriptor, L"PersonPictureEllipseFillThemeBrush", { 31, 0, 0, 0 }, { 25, 255, 255, 255 });
        brushes.set(BorderBrushDescriptor, L"PersonPictureEllipseFillStrokeBrush", { 15, 0, 0, 0 }, { 18, 255, 255, 255 });
    }

    PersonPicture::PersonPicture()
    {
        initialize(DefaultStyleKeyDescriptor, box_value(hstring(name_of<Controls::PersonPicture>())));
        initialize(DefaultStyleResourceUriDescriptor, bar_style_uri());
        initialize(TemplateSettingsDescriptor, make<PersonPictureTemplateSettings>());
        initialize(IsTabStopDescriptor, box_value(false));
        initialize(WidthDescriptor, box_value(96.));
        initialize(HeightDescriptor, box_value(96.));
        initialize(BorderThicknessDescriptor, box_value(Xaml::Thickness{ 1, 1, 1, 1 }));
        SizeChanged([weak = get_weak()](auto const&, Xaml::SizeChangedEventArgs const& args)
        {
            if (auto picture = weak.get())
            {
                auto size = args.NewSize(), old = args.PreviousSize();
                double side = size.Width == old.Width ? size.Height : size.Height == old.Height ?
                    size.Width : std::min(size.Width, size.Height);
                picture->Width(side);
                picture->Height(side);
                picture->UpdatePartSizes(side);
            }
        });
    }

    PersonPicture::Peer PersonPicture::OnCreateAutomationPeer()
    {
        return Automation::Peers::PersonPictureAutomationPeer(self().as<Controls::PersonPicture>());
    }

    void PersonPicture::OnApplyTemplate()
    {
        UpdateBadge();
        UpdatePerson();
        UpdatePartSizes(std::min(ActualWidth(), ActualHeight()));
    }

    void PersonPicture::UpdatePartSizes(double side)
    {
        if (auto text = GetTemplateChild(L"InitialsTextBlock").try_as<Controls::TextBlock>())
            text.FontSize(std::max(1., side * .42));
        for (auto name : { L"BadgingEllipse", L"BadgingBackgroundEllipse" })
        {
            if (auto badge = GetTemplateChild(name).try_as<Shapes::Ellipse>())
            {
                badge.Height(side * .5);
                badge.Width(side * .5);
            }
        }
        if (auto number = GetTemplateChild(L"BadgeNumberTextBlock").try_as<Controls::TextBlock>())
            number.FontSize(std::max(1., side * .3));
        if (auto glyph = GetTemplateChild(L"BadgeGlyphIcon").try_as<Controls::FontIcon>())
            glyph.FontSize(std::max(1., side * .3));
    }

    Media::ImageSource PersonPicture::CurrentImage()
    {
        auto profile = ProfilePicture();
        return profile ? profile : m_contactImage.get();
    }

    void PersonPicture::UpdatePerson()
    {
        auto initials = Initials();
        if (initials.empty()) initials = m_displayInitials.empty() ? m_contactInitials : m_displayInitials;
        auto settings = get_self<PersonPictureTemplateSettings>(TemplateSettings());
        settings->update(settings->ActualInitialsDescriptor, Source::Inherited, box_value(initials));
        auto image = CurrentImage();
        Media::ImageBrush brush{ nullptr };
        if (image)
        {
            brush = settings->ActualImageBrush();
            if (!brush)
            {
                if (auto factory = try_get_activation_factory<Media::ImageBrush>())
                {
                    brush = factory.ActivateInstance<Media::ImageBrush>();
                    brush.Stretch(Media::Stretch::UniformToFill);
                }
            }
            if (brush) brush.ImageSource(image);
        }
        settings->update(settings->ActualImageBrushDescriptor, Source::Inherited, brush);
        go_to_state(IsGroup() ? L"Group" : image ? L"Photo" :
            initials.empty() ? L"NoPhotoOrInitials" : L"Initials", false);
        if (!Template() && applied)
        {
            auto text = GetTemplateChild(L"InitialsTextBlock").as<Controls::TextBlock>();
            text.FontFamily(IsGroup() || initials.empty() ? Media::FontFamily(L"Segoe Fluent Icons") : FontFamily());
            text.Text(IsGroup() ? hstring(L"\xE716") : initials.empty() ? hstring(L"\xE77B") : initials);
            text.Visibility(IsGroup() || !image ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
            GetTemplateChild(L"PersonPictureEllipse").as<Shapes::Ellipse>().Fill(IsGroup() ? nullptr : brush);
            InvalidateMeasure();
        }
        UpdateAutomationName();
    }

    void PersonPicture::UpdateBadge()
    {
        auto image = BadgeImageSource();
        auto count = BadgeNumber();
        auto glyph = BadgeGlyph();
        bool numeric = !image && count > 0, symbolic = !image && !count && !glyph.empty();
        go_to_state(image ? L"BadgeWithImageSource" :
            (numeric || symbolic) ? L"BadgeWithoutImageSource" : L"NoBadge", false);
        if (auto number = GetTemplateChild(L"BadgeNumberTextBlock").try_as<Controls::TextBlock>())
            number.Text(numeric ? (count > 99 ? hstring(L"99+") : to_hstring(count)) : hstring{});
        if (auto icon = GetTemplateChild(L"BadgeGlyphIcon").try_as<Controls::FontIcon>())
            icon.Glyph(symbolic ? glyph : hstring{});
        if (auto brush = GetTemplateChild(L"BadgeImageBrush").try_as<Media::ImageBrush>())
            brush.ImageSource(image);
        if (!Template() && applied)
        {
            GetTemplateChild(L"BadgeGrid").as<Element>().Visibility(image || numeric || symbolic ?
                Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
            GetTemplateChild(L"BadgingBackgroundEllipse").as<Element>().Opacity(image ? 0. : 1.);
            InvalidateMeasure();
        }
        UpdateAutomationName();
    }

    void PersonPicture::UpdateAutomationName()
    {
        auto contact = Contact();
        auto name = IsGroup() ? bar_resource(L"GroupName", L"Group") :
            contact && !contact.DisplayName().empty() ? contact.DisplayName() :
            !DisplayName().empty() ? DisplayName() : !Initials().empty() ? Initials() : bar_resource(L"PersonName", L"Person");
        auto count = BadgeNumber();
        auto text = BadgeText();
        if (count > 0)
            name = format_name(text.empty() ? plural_format(count) :
                bar_resource(L"BadgeItemTextOverride", L"%1!s!, %2!u! %3!s!"), name, count, text);
        else if (!BadgeGlyph().empty() || BadgeImageSource())
            name = format_name(text.empty() ? bar_resource(L"BadgeIcon", L"%1!s!, icon") :
                bar_resource(L"BadgeIconTextOverride", L"%1!s!, %2!s!"), name, 0, text);
        Automation::AutomationProperties::SetName(self(), name);
    }

    void PersonPicture::replaced(Property const& key, Object const& old, Object const& next)
    {
        Control::replaced(key, old, next);
        if (&key == &ActualThemeDescriptor && applied && !Template()) UpdateDefaultBrushes();
        if (&key == &BadgeNumberDescriptor || &key == &BadgeGlyphDescriptor || &key == &BadgeImageSourceDescriptor)
            UpdateBadge();
        else if (&key == &BadgeTextDescriptor) UpdateAutomationName();
        else if (&key == &ContactDescriptor)
        {
            auto previous = old.try_as<ContactInfo>();
            auto current = Contact();
            UpdateContact(!previous || !current || previous.Id().empty() || previous.Id() != current.Id());
        }
        else if (&key == &PreferSmallImageDescriptor && Contact()) UpdateContact(false);
        else if (&key == &DisplayNameDescriptor)
        {
            m_displayInitials = InitialsFor(DisplayName());
            UpdatePerson();
        }
        else if (&key == &ProfilePictureDescriptor || &key == &InitialsDescriptor || &key == &IsGroupDescriptor ||
            (&key == &FontFamilyDescriptor && applied && !Template())) UpdatePerson();
    }

    void PersonPicture::loaded(bool live, bool deferred)
    {
        Control::loaded(live, deferred);
        if (!live && m_loading.get())
        {
            m_reload = true;
            CancelImage();
        }
        else if (live && m_reload) UpdateContact(false);
    }

    void PersonPicture::CancelImage()
    {
        ++m_generation;
        if (auto operation = m_loading.get())
        {
            m_loading.set(nullptr);
            operation.Cancel();
        }
    }

    void PersonPicture::UpdateContact(bool changed)
    {
        CancelImage();
        m_reload = false;
        auto contact = Contact();
        m_contactInitials = InitialsFor(contact);
        StreamReference stream{ nullptr };
        if (contact)
        {
            if (PreferSmallImage()) stream = contact.SmallDisplayPicture();
            if (!stream) stream = contact.LargeDisplayPicture();
            if (!stream) stream = contact.SmallDisplayPicture();
            if (!stream) stream = contact.SourceDisplayPicture();
            if (!stream) stream = contact.Thumbnail();
        }
        if (changed || !stream) m_contactImage.set(nullptr);
        if (stream) m_loading.set(LoadImage(get_weak(), stream, m_generation));
        UpdatePerson();
    }

    winrt::Windows::Foundation::IAsyncAction PersonPicture::LoadImage(weak_ref<PersonPicture> weak,
        StreamReference stream, uint64_t generation)
    {
        auto cancellation = co_await get_cancellation_token();
        cancellation.enable_propagation();
        Media::Imaging::BitmapImage bitmap{ nullptr };
        try
        {
            auto input = co_await stream.OpenReadAsync();
            if (auto picture = weak.get(); !picture || generation != picture->m_generation) co_return;
            bitmap = Media::Imaging::BitmapImage{};
            bitmap.DecodePixelType(Media::Imaging::DecodePixelType::Logical);
            co_await bitmap.SetSourceAsync(input);
        }
        catch (hresult_error const&)
        {
            // Unavailable contacts and invalid images retain the initials fallback.
            if (auto picture = weak.get(); picture && generation == picture->m_generation)
                picture->m_loading.set(nullptr);
            co_return;
        }

        if (auto picture = weak.get(); picture && generation == picture->m_generation)
        {
            if (bitmap.PixelHeight() < bitmap.PixelWidth())
                bitmap.DecodePixelHeight(int32_t(picture->ActualHeight()));
            else bitmap.DecodePixelWidth(int32_t(picture->ActualWidth()));
            picture->m_loading.set(nullptr);
            picture->m_contactImage.set(bitmap);
            picture->UpdatePerson();
        }
    }
}
