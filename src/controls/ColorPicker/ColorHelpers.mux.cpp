// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "controls/ColorPicker/ColorHelpers.mux.h"
#include <winrt/Microsoft.Windows.ApplicationModel.Resources.h>
#include <strsafe.h>
#include <cerrno>

namespace winrt::Microsoft::UI::Xaml::colorpicker
{
    Rgb::Rgb(double r, double g, double b) : r{ r }, g{ g }, b{ b }
    {
    }

    Hsv::Hsv(double h, double s, double v) : h{ h }, s{ s }, v{ v }
    {
    }

    std::optional<unsigned long> TryParseInt(const std::wstring_view& s)
    {
        return TryParseInt(s, 10 /* base */);
    }

    std::optional<unsigned long> TryParseInt(const std::wstring_view& str, int base)
    {
        // If we have a zero-length string, then we can immediately know
        // that this is not a valid integer.
        if (str.empty()) return std::nullopt;

        std::wstring text(str);
        wchar_t* end{};
        errno = 0;
        auto result = wcstoul(text.c_str(), &end, base);
        if (errno == ERANGE || end != text.c_str() + text.size()) return std::nullopt;
        return result;
    }

    Hsv RgbToHsv(const Rgb &rgb)
    {
        double hue = 0;
        double saturation = 0;
        double value = 0;

        const double max = rgb.r >= rgb.g ? (rgb.r >= rgb.b ? rgb.r : rgb.b) : (rgb.g >= rgb.b ? rgb.g : rgb.b);
        const double min = rgb.r <= rgb.g ? (rgb.r <= rgb.b ? rgb.r : rgb.b) : (rgb.g <= rgb.b ? rgb.g : rgb.b);

        // The value, a number between 0 and 1, is the largest of R, G, and B (divided by 255).
        // Conceptually speaking, it represents how much color is present.
        // If at least one of R, G, B is 255, then there exists as much color as there can be.
        // If RGB = (0, 0, 0), then there exists no color at all - a value of zero corresponds
        // to black (i.e., the absence of any color).
        value = max;

        // The "chroma" of the color is a value directly proportional to the extent to which
        // the color diverges from greyscale.  If, for example, we have RGB = (255, 255, 0),
        // then the chroma is maximized - this is a pure yellow, no grey of any kind.
        // On the other hand, if we have RGB = (128, 128, 128), then the chroma being zero
        // implies that this color is pure greyscale, with no actual hue to be found.
        const double chroma = max - min;

        if (chroma == 0)
        {
            hue = 0.0;
            saturation = 0.0;
        }
        else
        {
            // In this block, hue is properly defined, so we'll extract both hue
            // and saturation information from the RGB color.

            // Hue can be thought of as a cyclical thing, between 0 degrees and 360 degrees.
            // A hue of 0 degrees is red; 120 degrees is green; 240 degrees is blue; and 360 is back to red.
            // Every other hue is somewhere between either red and green, green and blue, and blue and red,
            // so every other hue can be thought of as an angle on this color wheel.
            // These if/else statements determines where on this color wheel our color lies.
            if (rgb.r == max)
            {
                // If the red channel is the most pronounced channel, then we exist
                // somewhere between (-60, 60) on the color wheel - i.e., the section around 0 degrees
                // where red dominates.  We figure out where in that section we are exactly
                // by considering whether the green or the blue channel is greater - by subtracting green from blue,
                // then if green is greater, we'll nudge ourselves closer to 60, whereas if blue is greater, then
                // we'll nudge ourselves closer to -60.  We then divide by chroma (which will actually make the result larger,
                // since chroma is a value between 0 and 1) to normalize the value to ensure that we get the right hue
                // even if we're very close to greyscale.
                hue = 60 * (rgb.g - rgb.b) / chroma;
            }
            else if (rgb.g == max)
            {
                // We do the exact same for the case where the green channel is the most pronounced channel,
                // only this time we want to see if we should tilt towards the blue direction or the red direction.
                // We add 120 to center our value in the green third of the color wheel.
                hue = 120 + 60 * (rgb.b - rgb.r) / chroma;
            }
            else // rgb.b == max
            {
                // And we also do the exact same for the case where the blue channel is the most pronounced channel,
                // only this time we want to see if we should tilt towards the red direction or the green direction.
                // We add 240 to center our value in the blue third of the color wheel.
                hue = 240 + 60 * (rgb.r - rgb.g) / chroma;
            }

            // Since we want to work within the range [0, 360), we'll add 360 to any value less than zero -
            // this will bump red values from within -60 to -1 to 300 to 359.  The hue is the same at both values.
            if (hue < 0.0)
            {
                hue += 360.0;
            }

            // The saturation, our final HSV axis, can be thought of as a value between 0 and 1 indicating how intense our color is.
            // To find it, we divide the chroma - the distance between the minimum and the maximum RGB channels - by the maximum channel (i.e., the value).
            // This effectively normalizes the chroma - if the maximum is 0.5 and the minimum is 0, the saturation will be (0.5 - 0) / 0.5 = 1,
            // meaning that although this color is not as bright as it can be, the dark color is as intense as it possibly could be.
            // If, on the other hand, the maximum is 0.5 and the minimum is 0.25, then the saturation will be (0.5 - 0.25) / 0.5 = 0.5,
            // meaning that this color is partially washed out.
            // A saturation value of 0 corresponds to a greyscale color, one in which the color is *completely* washed out and there is no actual hue.
            saturation = chroma / value;
        }

        return Hsv(hue, saturation, value);
    }

    Rgb HsvToRgb(const Hsv &hsv)
    {
        double hue = hsv.h;
        double saturation = hsv.s;
        double value = hsv.v;

        // We want the hue to be between 0 and 359,
        // so we first ensure that that's the case.
        hue = std::isfinite(hue) ? std::fmod(hue, 360.0) : 0;
        if (hue < 0) hue += 360;

        // We similarly clamp saturation and value between 0 and 1.
        saturation = saturation < 0.0 ? 0.0 : saturation;
        saturation = saturation > 1.0 ? 1.0 : saturation;

        value = value < 0.0 ? 0.0 : value;
        value = value > 1.0 ? 1.0 : value;

        const double chroma = saturation * value;
        const double min = value - chroma;

        // If the chroma is zero, then we have a greyscale color.  In that case, the maximum and the minimum RGB channels
        // have the same value (and, indeed, all of the RGB channels are the same), so we can just immediately return
        // the minimum value as the value of all the channels.
        if (chroma == 0)
        {
            return Rgb(min, min, min);
        }

        const int sextant = static_cast<int>(hue / 60);
        const double intermediateColorPercentage = hue / 60 - sextant;
        const double max = chroma + min;

        double r = 0;
        double g = 0;
        double b = 0;

        switch (sextant)
        {
        case 0:
            r = max;
            g = min + chroma * intermediateColorPercentage;
            b = min;
            break;
        case 1:
            r = min + chroma * (1 - intermediateColorPercentage);
            g = max;
            b = min;
            break;
        case 2:
            r = min;
            g = max;
            b = min + chroma * intermediateColorPercentage;
            break;
        case 3:
            r = min;
            g = min + chroma * (1 - intermediateColorPercentage);
            b = max;
            break;
        case 4:
            r = min + chroma * intermediateColorPercentage;
            g = min;
            b = max;
            break;
        case 5:
            r = max;
            g = min;
            b = min + chroma * (1 - intermediateColorPercentage);
            break;
        }

        return Rgb(r, g, b);
    }

    Rgb HexToRgb(const std::wstring_view& input)
    {
        const auto [rgb, a] = HexToRgba(input);
        return rgb;
    }

    winrt::hstring RgbToHex(const Rgb &rgb)
    {
        const uint8_t rByte = static_cast<uint8_t>(round(rgb.r * 255.0));
        const uint8_t gByte = static_cast<uint8_t>(round(rgb.g * 255.0));
        const uint8_t bByte = static_cast<uint8_t>(round(rgb.b * 255.0));

        const unsigned long hexValue = (rByte << 16) + (gByte << 8) + bByte;

        // We'll size this string to accommodate "#XXXXXX" - i.e., a full RGB number with a # sign.
        wchar_t hexString[8];
        winrt::check_hresult(StringCchPrintfW(&hexString[0], 8, L"#%06lX", hexValue));
        return winrt::hstring(hexString);
    }

    std::tuple<Rgb, double> HexToRgba(const std::wstring_view& input)
    {
        // The input always begins with a #, so we'll move past that.
        const auto hexValue = input.starts_with(L'#') ? TryParseInt(input.substr(1), 16) : std::nullopt;

        // If we failed to parse the string into an integer, then we'll return all -1's.
        // ARGB values can never be negative, so this is a convenient error state to use
        // to indicate that this value should not actually be used.
        if (!hexValue.has_value())
        {
            return { Rgb(-1, -1, -1), -1 };
        }

        const auto hex = hexValue.value();
        const uint8_t a = static_cast<uint8_t>((hex & 0xff000000u) >> 24);
        const uint8_t r = static_cast<uint8_t>((hex & 0x00ff0000) >> 16);
        const uint8_t g = static_cast<uint8_t>((hex & 0x0000ff00) >> 8);
        const uint8_t b = static_cast<uint8_t>(hex & 0x000000ff);

        return { Rgb(r / 255.0, g / 255.0, b / 255.0), a / 255.0 };
    }

    winrt::hstring RgbaToHex(const Rgb &rgb, double alpha)
    {
        const uint8_t aByte = static_cast<uint8_t>(round(alpha * 255.0));
        const uint8_t rByte = static_cast<uint8_t>(round(rgb.r * 255.0));
        const uint8_t gByte = static_cast<uint8_t>(round(rgb.g * 255.0));
        const uint8_t bByte = static_cast<uint8_t>(round(rgb.b * 255.0));

        const unsigned long hexValue = (static_cast<unsigned long>(aByte) << 24) + (rByte << 16) + (gByte << 8) + (bByte & 0xff);

        // We'll size this string to accommodate "#XXXXXXXX" - i.e., a full ARGB number with a # sign.
        wchar_t hexString[10];
        winrt::check_hresult(StringCchPrintfW(&hexString[0], 10, L"#%08lX", hexValue));
        return winrt::hstring(hexString);
    }

    winrt::Windows::UI::Color ColorFromRgba(const Rgb &rgb, double alpha)
    {
        return winrt::Windows::UI::ColorHelper::FromArgb(
            static_cast<uint8_t>(round(alpha * 255)),
            static_cast<uint8_t>(round(rgb.r * 255)),
            static_cast<uint8_t>(round(rgb.g * 255)),
            static_cast<uint8_t>(round(rgb.b * 255)));
    }

    Rgb RgbFromColor(const winrt::Windows::UI::Color &color)
    {
        return Rgb(color.R / 255.0, color.G / 255.0, color.B / 255.0);
    }

    Hsv IncrementColorChannel(
        const Hsv &originalHsv,
        Controls::ColorPickerHsvChannel channel,
        IncrementDirection direction,
        IncrementAmount amount,
        bool shouldWrap,
        double minBound,
        double maxBound)
    {
        Hsv newHsv = originalHsv;

        if (amount == IncrementAmount::Small)
        {
            // In order to avoid working with small values that can incur rounding issues,
            // we'll multiple saturation and value by 100 to put them in the range of 0-100 instead of 0-1.
            newHsv.s *= 100;
            newHsv.v *= 100;

            double *valueToIncrement = nullptr;
            double incrementAmount = 0;

            // If we're adding a small increment, then we'll just add or subtract 1.
            // If we're adding a large increment, then we want to snap to the next
            // or previous major value - for hue, this is every increment of 30;
            // for saturation and value, this is every increment of 10.
            switch (channel)
            {
            case Controls::ColorPickerHsvChannel::Hue:
                valueToIncrement = &(newHsv.h);
                incrementAmount = amount == IncrementAmount::Small ? 1 : 30;
                break;

            case Controls::ColorPickerHsvChannel::Saturation:
                valueToIncrement = &(newHsv.s);
                incrementAmount = amount == IncrementAmount::Small ? 1 : 10;
                break;

            case Controls::ColorPickerHsvChannel::Value:
                valueToIncrement = &(newHsv.v);
                incrementAmount = amount == IncrementAmount::Small ? 1 : 10;
                break;

            default:
                throw winrt::hresult_error(E_FAIL);
            }

            const double previousValue = *valueToIncrement;

            *valueToIncrement += (direction == IncrementDirection::Lower ? -incrementAmount : incrementAmount);

            // If the value has reached outside the bounds, we were previous at the boundary, and we should wrap,
            // then we'll place the selection on the other side of the spectrum.
            // Otherwise, we'll place it on the boundary that was exceeded.
            if (*valueToIncrement < minBound)
            {
                *valueToIncrement = (shouldWrap && previousValue == minBound) ? maxBound : minBound;
            }

            if (*valueToIncrement > maxBound)
            {
                *valueToIncrement = (shouldWrap && previousValue == maxBound) ? minBound : maxBound;
            }

            // We multiplied saturation and value by 100 previously, so now we want to put them back in the 0-1 range.
            newHsv.s /= 100;
            newHsv.v /= 100;
        }
        else
        {
            // While working with named colors, we're going to need to be working in actual HSV units,
            // so we'll divide the min bound and max bound by 100 in the case of saturation or value,
            // since we'll have received units between 0-100 and we need them within 0-1.
            if (channel == Controls::ColorPickerHsvChannel::Saturation ||
                channel == Controls::ColorPickerHsvChannel::Value)
            {
                minBound /= 100;
                maxBound /= 100;
            }

            newHsv = FindNextNamedColor(originalHsv, channel, direction, shouldWrap, minBound, maxBound);
        }

        return newHsv;
    }

    // Implementation of the signum function, which returns the sign of a number while discarding its value.
    template <typename T>
    int sgn(T val)
    {
        const int first = (static_cast<T>(0) < val) ? 1 : 0;
        const int second = (static_cast<T>(0) > val) ? 1 : 0;

        return first - second;
    }

    Hsv FindNextNamedColor(
        const Hsv &originalHsv,
        Controls::ColorPickerHsvChannel channel,
        IncrementDirection direction,
        bool shouldWrap,
        double minBound,
        double maxBound)
    {
        Hsv newHsv = originalHsv;

        winrt::hstring originalColorName = Xaml::implementation::ColorDisplayNameHelper::ToDisplayName(ColorFromRgba(HsvToRgb(originalHsv)));
        winrt::hstring newColorName = originalColorName;

        double originalValue = 0;
        double *newValue = nullptr;
        double incrementAmount = 0;

        switch (channel)
        {
        case Controls::ColorPickerHsvChannel::Hue:
            originalValue = originalHsv.h;
            newValue = &(newHsv.h);
            incrementAmount = 1;
            break;

        case Controls::ColorPickerHsvChannel::Saturation:
            originalValue = originalHsv.s;
            newValue = &(newHsv.s);
            incrementAmount = 0.01;
            break;

        case Controls::ColorPickerHsvChannel::Value:
            originalValue = originalHsv.v;
            newValue = &(newHsv.v);
            incrementAmount = 0.01;
            break;

        default:
            throw winrt::hresult_error(E_FAIL);
        }

        // Restrict both searches to a full revolution, even when the
        // current value is outside the new bounds or both endpoints coincide.
        if (maxBound <= minBound) { *newValue = minBound; return newHsv; }
        const int steps = static_cast<int>(std::ceil((maxBound - minBound) / incrementAmount)) + 2;
        int remaining = steps;
        bool shouldFindMidPoint = true;

        while (newColorName == originalColorName)
        {
            if (--remaining < 0) return originalHsv;
            const double previousValue = *newValue;
            *newValue += (direction == IncrementDirection::Lower ? -1 : 1) * incrementAmount;

            bool justWrapped = false;

            // If we've hit a boundary, then either we should wrap or we shouldn't.
            // If we should, then we'll perform that wrapping if we were previously up against
            // the boundary that we've now hit.  Otherwise, we'll stop at that boundary.
            if (*newValue > maxBound)
            {
                if (shouldWrap)
                {
                    *newValue = minBound;
                    justWrapped = true;
                }
                else
                {
                    *newValue = maxBound;
                    shouldFindMidPoint = false;
                    newColorName = Xaml::implementation::ColorDisplayNameHelper::ToDisplayName(ColorFromRgba(HsvToRgb(newHsv)));
                    break;
                }
            }
            else if (*newValue < minBound)
            {
                if (shouldWrap)
                {
                    *newValue = maxBound;
                    justWrapped = true;
                }
                else
                {
                    *newValue = minBound;
                    shouldFindMidPoint = false;
                    newColorName = Xaml::implementation::ColorDisplayNameHelper::ToDisplayName(ColorFromRgba(HsvToRgb(newHsv)));
                    break;
                }
            }

            if (!justWrapped &&
                previousValue != originalValue &&
                sgn(*newValue - originalValue) != sgn(previousValue - originalValue))
            {
                // If we've wrapped all the way back to the start and have failed to find a new color name,
                // then we'll just quit - there isn't a new color name that we're going to find.
                shouldFindMidPoint = false;
                break;
            }

            newColorName = Xaml::implementation::ColorDisplayNameHelper::ToDisplayName(ColorFromRgba(HsvToRgb(newHsv)));
        }

        if (shouldFindMidPoint)
        {
            Hsv startHsv = newHsv;
            Hsv currentHsv = startHsv;
            double startEndOffset = 0;
            winrt::hstring currentColorName = newColorName;

            double *startValue = nullptr;
            double *currentValue = nullptr;
            double wrapIncrement = 0;

            switch (channel)
            {
            case Controls::ColorPickerHsvChannel::Hue:
                startValue = &(startHsv.h);
                currentValue = &(currentHsv.h);
                wrapIncrement = 360.0;
                break;

            case Controls::ColorPickerHsvChannel::Saturation:
                startValue = &(startHsv.s);
                currentValue = &(currentHsv.s);
                wrapIncrement = 1.0;
                break;

            case Controls::ColorPickerHsvChannel::Value:
                startValue = &(startHsv.v);
                currentValue = &(currentHsv.v);
                wrapIncrement = 1.0;
                break;

            default:
                throw winrt::hresult_error(E_FAIL);
            }

            remaining = steps;
            while (newColorName == currentColorName && remaining-- > 0)
            {
                *currentValue += (direction == IncrementDirection::Lower ? -1 : 1) * incrementAmount;

                // If we've hit a boundary, then either we should wrap or we shouldn't.
                // If we should, then we'll perform that wrapping if we were previously up against
                // the boundary that we've now hit.  Otherwise, we'll stop at that boundary.
                if (*currentValue > maxBound)
                {
                    if (shouldWrap)
                    {
                        *currentValue = minBound;
                        startEndOffset = maxBound - minBound;
                    }
                    else
                    {
                        *currentValue = maxBound;
                        break;
                    }
                }
                else if (*currentValue < minBound)
                {
                    if (shouldWrap)
                    {
                        *currentValue = maxBound;
                        startEndOffset = minBound - maxBound;
                    }
                    else
                    {
                        *currentValue = minBound;
                        break;
                    }
                }

                currentColorName = Xaml::implementation::ColorDisplayNameHelper::ToDisplayName(ColorFromRgba(HsvToRgb(currentHsv)));
            }

            *newValue = (*startValue + *currentValue + startEndOffset) / 2;

            // Dividing by 2 may have gotten us halfway through a single step, so we'll
            // remove that half-step if it exists.
            double leftoverValue = abs(*newValue);

            while (leftoverValue > incrementAmount)
            {
                leftoverValue -= incrementAmount;
            }

            *newValue -= leftoverValue;

            while (*newValue < minBound)
            {
                *newValue += wrapIncrement;
            }

            while (*newValue > maxBound)
            {
                *newValue -= wrapIncrement;
            }
        }

        return newHsv;
    }

    double IncrementAlphaChannel(
        double originalAlpha,
        IncrementDirection direction,
        IncrementAmount amount,
        bool shouldWrap,
        double minBound,
        double maxBound)
    {
        // In order to avoid working with small values that can incur rounding issues,
        // we'll multiple alpha by 100 to put it in the range of 0-100 instead of 0-1.
        originalAlpha *= 100;

        const double smallIncrementAmount = 1;
        const double largeIncrementAmount = 10;

        if (amount == IncrementAmount::Small)
        {
            originalAlpha += (direction == IncrementDirection::Lower ? -1 : 1) * smallIncrementAmount;
        }
        else
        {
            if (direction == IncrementDirection::Lower)
            {
                originalAlpha = ceil((originalAlpha - largeIncrementAmount) / largeIncrementAmount) * largeIncrementAmount;
            }
            else
            {
                originalAlpha = floor((originalAlpha + largeIncrementAmount) / largeIncrementAmount) * largeIncrementAmount;
            }
        }

        // If the value has reached outside the bounds and we should wrap, then we'll place the selection
        // on the other side of the spectrum.  Otherwise, we'll place it on the boundary that was exceeded.
        if (originalAlpha < minBound)
        {
            originalAlpha = shouldWrap ? maxBound : minBound;
        }

        if (originalAlpha > maxBound)
        {
            originalAlpha = shouldWrap ? minBound : maxBound;
        }

        // We multiplied alpha by 100 previously, so now we want to put it back in the 0-1 range.
        return originalAlpha / 100;
    }

    hstring resource(std::wstring_view key)
    {
        try
        {
            using Loader = winrt::Microsoft::Windows::ApplicationModel::Resources::ResourceLoader;
            auto text = Loader().GetString(hstring(key));
            if (!text.empty()) return text;
        }
        catch (hresult_error const&) {}

        // A standalone host can run without the controls PRI.
        static constexpr std::pair<std::wstring_view, std::wstring_view> fallback[] = {
            { L"TextAlphaLabel", L"Opacity" },
            { L"AutomationNameAlphaSlider", L"Opacity" },
            { L"AutomationNameAlphaTextBox", L"Opacity" },
            { L"AutomationNameHueSlider", L"Hue" },
            { L"AutomationNameSaturationSlider", L"Saturation" },
            { L"AutomationNameValueSlider", L"Value (Brightness)" },
            { L"TextBlueLabel", L"Blue" },
            { L"AutomationNameBlueTextBox", L"Blue" },
            { L"AutomationNameColorModelComboBox", L"Color model" },
            { L"AutomationNameColorSpectrum", L"Color picker" },
            { L"TextGreenLabel", L"Green" },
            { L"AutomationNameGreenTextBox", L"Green" },
            { L"HelpTextColorSpectrum", L"2D navigation with arrow keys" },
            { L"AutomationNameRGBHexTextBox", L"RGB hex" },
            { L"ContentHSVComboBoxItem", L"HSV" },
            { L"TextHueLabel", L"Hue" },
            { L"AutomationNameHueTextBox", L"Hue" },
            { L"LocalizedControlTypeColorSpectrum", L"2D slider" },
            { L"TextRedLabel", L"Red" },
            { L"AutomationNameRedTextBox", L"Red" },
            { L"ContentRGBComboBoxItem", L"RGB" },
            { L"TextSaturationLabel", L"Saturation" },
            { L"AutomationNameSaturationTextBox", L"Saturation" },
            { L"TextValueLabel", L"Value" },
            { L"ValueStringColorSpectrumWithColorName", L"%1!s!, Hue %2!u!, Saturation %3!u!, Value %4!u!" },
            { L"ValueStringColorSpectrumWithoutColorName", L"Hue %1!u!, Saturation %2!u!, Value %3!u!" },
            { L"ValueStringHueSliderWithColorName", L"%1!u!, %2!s!" },
            { L"ValueStringHueSliderWithoutColorName", L"%1!u!" },
            { L"ValueStringSaturationSliderWithColorName", L"%1!u!, %2!s!" },
            { L"ValueStringSaturationSliderWithoutColorName", L"%1!u!" },
            { L"ValueStringValueSliderWithColorName", L"%1!u!, %2!s!" },
            { L"ValueStringValueSliderWithoutColorName", L"%1!u!" },
            { L"AutomationNameValueTextBox", L"Value (Brightness)" },
            { L"ToolTipStringAlphaSlider", L"%1!u!%% opacity" },
            { L"ToolTipStringHueSliderWithColorName", L"Hue %1!u! (%2!s!)" },
            { L"ToolTipStringHueSliderWithoutColorName", L"Hue %1!u!" },
            { L"ToolTipStringSaturationSliderWithColorName", L"Saturation %1!u! (%2!s!)" },
            { L"ToolTipStringSaturationSliderWithoutColorName", L"Saturation %1!u!" },
            { L"ToolTipStringValueSliderWithColorName", L"Value %1!u! (%2!s!)" },
            { L"ToolTipStringValueSliderWithoutColorName", L"Value %1!u!" },
            { L"AutomationNameMoreButtonCollapsed", L"More" },
            { L"AutomationNameMoreButtonExpanded", L"Less" },
            { L"HelpTextMoreButton", L"Invoke to show or hide the text entry fields." },
            { L"TextMoreButtonLabelCollapsed", L"More" },
            { L"TextMoreButtonLabelExpanded", L"Less" },
            { L"AutomationNameHSVHexTextBox", L"HSV hex" },
        };
        for (auto [name, text] : fallback)
            if (key == name) return hstring(text);
        return {};
    }

    hstring format(hstring const& pattern, std::initializer_list<hstring> arguments)
    {
        // The PRI uses numbered FormatMessage inserts. Translations can
        // reorder the numbers, and %% denotes a literal percent sign.
        std::wstring result;
        std::wstring_view text(pattern);
        for (size_t i = 0; i < text.size(); ++i)
        {
            if (text[i] == L'%' && i + 1 < text.size())
            {
                if (text[i + 1] == L'%') { result += L'%'; ++i; continue; }
                auto index = static_cast<size_t>(text[i + 1] - L'1');
                if (index < arguments.size())
                {
                    result += (arguments.begin() + index)->c_str();
                    ++i;
                    if (i + 1 < text.size() && text[i + 1] == L'!')
                    {
                        auto end = text.find(L'!', i + 2);
                        if (end != std::wstring_view::npos) i = end;
                    }
                    continue;
                }
            }
            result += text[i];
        }
        return hstring(result);
    }
}
