// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml.Input/KeyboardAccelerator/AcceleratorRouting.h"
#include "runtime/Microsoft.UI.Xaml.Input/KeyboardAccelerator/KeyboardAccelerator.mux.h"
#include "runtime/Microsoft.UI.Xaml.Input/KeyboardAcceleratorInvokedEventArgs/KeyboardAcceleratorInvokedEventArgs.mux.h"
#include "runtime/Microsoft.UI.Xaml.Input/XamlUICommand/CommandResources.h"

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{
    namespace
    {
        using Key = winrt::Windows::System::VirtualKey;
        using Modifier = winrt::Windows::System::VirtualKeyModifiers;
        using mux::runtime::command_string;

        hstring key_name(Key key)
        {
            // Keep the shipped resource IDs, including the aliases for left
            // and right modifiers and the OEM keys absent from VirtualKey.
            switch (key)
            {
            case Key::A: return command_string(5361, L"A");
            case Key::Accept: return command_string(5362, L"Accept");
            case static_cast<Key>(VK_OEM_PLUS): return command_string(5363, L"+");
            case Key::Application: return command_string(5364, L"Application");
            case Key::B: return command_string(5365, L"B");
            case Key::Back: return command_string(5366, L"Back");
            case Key::C: return command_string(5367, L"C");
            case Key::Cancel: return command_string(5368, L"Cancel");
            case Key::CapitalLock: return command_string(5369, L"Caps Lock");
            case Key::Clear: return command_string(5370, L"Clear");
            case Key::Control: return command_string(5371, L"Ctrl");
            case Key::Convert: return command_string(5372, L"Convert");
            case Key::D: return command_string(5373, L"D");
            case Key::Decimal: return command_string(5374, L".");
            case Key::Delete: return command_string(5375, L"Delete");
            case Key::Divide: return command_string(5376, L"/");
            case Key::Down: return command_string(5377, L"Down");
            case Key::E: return command_string(5378, L"E");
            case Key::End: return command_string(5379, L"End");
            case Key::Enter: return command_string(5380, L"Enter");
            case Key::Escape: return command_string(5381, L"Esc");
            case Key::Execute: return command_string(5382, L"Execute");
            case Key::F: return command_string(5383, L"F");
            case Key::F1: return command_string(5384, L"F1");
            case Key::F10: return command_string(5385, L"F10");
            case Key::F11: return command_string(5386, L"F11");
            case Key::F12: return command_string(5387, L"F12");
            case Key::F13: return command_string(5388, L"F13");
            case Key::F14: return command_string(5389, L"F14");
            case Key::F15: return command_string(5390, L"F15");
            case Key::F16: return command_string(5391, L"F16");
            case Key::F17: return command_string(5392, L"F17");
            case Key::F18: return command_string(5393, L"F18");
            case Key::F19: return command_string(5394, L"F19");
            case Key::F2: return command_string(5395, L"F2");
            case Key::F20: return command_string(5396, L"F20");
            case Key::F21: return command_string(5397, L"F21");
            case Key::F22: return command_string(5398, L"F22");
            case Key::F23: return command_string(5399, L"F23");
            case Key::F24: return command_string(5400, L"F24");
            case Key::F3: return command_string(5401, L"F3");
            case Key::F4: return command_string(5402, L"F4");
            case Key::F5: return command_string(5403, L"F5");
            case Key::F6: return command_string(5404, L"F6");
            case Key::F7: return command_string(5405, L"F7");
            case Key::F8: return command_string(5406, L"F8");
            case Key::F9: return command_string(5407, L"F9");
            case Key::Favorites: return command_string(5408, L"Favorites");
            case Key::Final: return command_string(5409, L"Final");
            case Key::G: return command_string(5410, L"G");
            case Key::GamepadA: return command_string(5411, L"GamepadA");
            case Key::GamepadB: return command_string(5412, L"GamepadB");
            case Key::GamepadDPadDown: return command_string(5413, L"GamepadDPadDown");
            case Key::GamepadDPadLeft: return command_string(5414, L"GamepadDPadLeft");
            case Key::GamepadDPadRight: return command_string(5415, L"GamepadDPadRight");
            case Key::GamepadDPadUp: return command_string(5416, L"GamepadDPadUp");
            case Key::GamepadLeftShoulder: return command_string(5417, L"GamepadLeftShoulder");
            case Key::GamepadLeftThumbstickButton: return command_string(5418, L"GamepadLeftThumbstickButton");
            case Key::GamepadLeftThumbstickDown: return command_string(5419, L"GamepadLeftThumbstickDown");
            case Key::GamepadLeftThumbstickLeft: return command_string(5420, L"GamepadLeftThumbstickLeft");
            case Key::GamepadLeftThumbstickRight: return command_string(5421, L"GamepadLeftThumbstickRight");
            case Key::GamepadLeftThumbstickUp: return command_string(5422, L"GamepadLeftThumbstickUp");
            case Key::GamepadLeftTrigger: return command_string(5423, L"GamepadLeftTrigger");
            case Key::GamepadMenu: return command_string(5424, L"GamepadMenu");
            case Key::GamepadRightShoulder: return command_string(5425, L"GamepadRightShoulder");
            case Key::GamepadRightThumbstickButton: return command_string(5426, L"GamepadRightThumbstickButton");
            case Key::GamepadRightThumbstickDown: return command_string(5427, L"GamepadRightThumbstickDown");
            case Key::GamepadRightThumbstickLeft: return command_string(5428, L"GamepadRightThumbstickLeft");
            case Key::GamepadRightThumbstickRight: return command_string(5429, L"GamepadRightThumbstickRight");
            case Key::GamepadRightThumbstickUp: return command_string(5430, L"GamepadRightThumbstickUp");
            case Key::GamepadRightTrigger: return command_string(5431, L"GamepadRightTrigger");
            case Key::GamepadView: return command_string(5432, L"GamepadView");
            case Key::GamepadX: return command_string(5433, L"GamepadX");
            case Key::GamepadY: return command_string(5434, L"GamepadY");
            case Key::GoBack: return command_string(5435, L"GoBack");
            case Key::GoForward: return command_string(5436, L"GoForward");
            case Key::GoHome: return command_string(5437, L"GoHome");
            case Key::H: return command_string(5438, L"H");
            case Key::Hangul: return command_string(5439, L"Hangul");
            case Key::Hanja: return command_string(5440, L"Hanja");
            case Key::Help: return command_string(5441, L"Help");
            case Key::Home: return command_string(5442, L"Home");
            case Key::I: return command_string(5443, L"I");
            case static_cast<Key>(0x16): return command_string(5596, L"IME ON");
            case static_cast<Key>(0x1A): return command_string(5597, L"IME OFF");
            case Key::Insert: return command_string(5444, L"Insert");
            case Key::J: return command_string(5445, L"J");
            case Key::Junja: return command_string(5446, L"Junja");
            case Key::K: return command_string(5447, L"K");
            case Key::L: return command_string(5448, L"L");
            case Key::Left: return command_string(5449, L"Left");
            case Key::LeftButton: return command_string(5450, L"LeftButton");
            case Key::LeftControl: return command_string(5371, L"Ctrl");
            case Key::LeftMenu: return command_string(5452, L"Alt");
            case Key::LeftShift: return command_string(5504, L"Shift");
            case Key::LeftWindows: return command_string(5516, L"Windows");
            case Key::M: return command_string(5451, L"M");
            case Key::Menu: return command_string(5452, L"Alt");
            case Key::MiddleButton: return command_string(5453, L"MiddleButton");
            case Key::ModeChange: return command_string(5454, L"ModeChange");
            case Key::Multiply: return command_string(5455, L"*");
            case Key::N: return command_string(5456, L"N");
            case Key::NavigationAccept: return command_string(5457, L"NavigationAccept");
            case Key::NavigationCancel: return command_string(5458, L"NavigationCancel");
            case Key::NavigationDown: return command_string(5459, L"NavigationDown");
            case Key::NavigationLeft: return command_string(5460, L"NavigationLeft");
            case Key::NavigationMenu: return command_string(5461, L"NavigationMenu");
            case Key::NavigationRight: return command_string(5462, L"NavigationRight");
            case Key::NavigationUp: return command_string(5463, L"NavigationUp");
            case Key::NavigationView: return command_string(5464, L"NavigationView");
            case Key::NonConvert: return command_string(5465, L"NonConvert");
            case Key::None: return command_string(5466, L"None");
            case Key::Number0: return command_string(5467, L"0");
            case Key::Number1: return command_string(5468, L"1");
            case Key::Number2: return command_string(5469, L"2");
            case Key::Number3: return command_string(5470, L"3");
            case Key::Number4: return command_string(5471, L"4");
            case Key::Number5: return command_string(5472, L"5");
            case Key::Number6: return command_string(5473, L"6");
            case Key::Number7: return command_string(5474, L"7");
            case Key::Number8: return command_string(5475, L"8");
            case Key::Number9: return command_string(5476, L"9");
            case Key::NumberKeyLock: return command_string(5477, L"Num Lock");
            case Key::NumberPad0: return command_string(5478, L"Num 0");
            case Key::NumberPad1: return command_string(5479, L"Num 1");
            case Key::NumberPad2: return command_string(5480, L"Num 2");
            case Key::NumberPad3: return command_string(5481, L"Num 3");
            case Key::NumberPad4: return command_string(5482, L"Num 4");
            case Key::NumberPad5: return command_string(5483, L"Num 5");
            case Key::NumberPad6: return command_string(5484, L"Num 6");
            case Key::NumberPad7: return command_string(5485, L"Num 7");
            case Key::NumberPad8: return command_string(5486, L"Num 8");
            case Key::NumberPad9: return command_string(5487, L"Num 9");
            case Key::O: return command_string(5488, L"O");
            case Key::P: return command_string(5489, L"P");
            case Key::PageDown: return command_string(5490, L"PageDown");
            case Key::PageUp: return command_string(5491, L"PageUp");
            case Key::Pause: return command_string(5492, L"Pause");
            case Key::Print: return command_string(5493, L"Print");
            case Key::Q: return command_string(5494, L"Q");
            case Key::R: return command_string(5495, L"R");
            case Key::Refresh: return command_string(5496, L"Refresh");
            case Key::Right: return command_string(5497, L"Right");
            case Key::RightButton: return command_string(5498, L"RightButton");
            case Key::RightControl: return command_string(5371, L"Ctrl");
            case Key::RightMenu: return command_string(5452, L"Alt");
            case Key::RightShift: return command_string(5504, L"Shift");
            case Key::RightWindows: return command_string(5516, L"Windows");
            case Key::S: return command_string(5499, L"S");
            case Key::Scroll: return command_string(5500, L"Scroll Lock");
            case Key::Search: return command_string(5501, L"Search");
            case Key::Select: return command_string(5502, L"Select");
            case Key::Separator: return command_string(5503, L"Separator");
            case Key::Shift: return command_string(5504, L"Shift");
            case Key::Sleep: return command_string(5505, L"Sleep");
            case Key::Snapshot: return command_string(5506, L"Snapshot");
            case Key::Space: return command_string(5507, L"Space");
            case Key::Stop: return command_string(5508, L"Stop");
            case Key::Subtract: return command_string(5509, L"-");
            case Key::T: return command_string(5510, L"T");
            case Key::Tab: return command_string(5511, L"Tab");
            case Key::U: return command_string(5512, L"U");
            case Key::Up: return command_string(5513, L"Up");
            case Key::V: return command_string(5514, L"V");
            case Key::W: return command_string(5515, L"W");
            case Key::X: return command_string(5517, L"X");
            case Key::XButton1: return command_string(5518, L"XButton1");
            case Key::XButton2: return command_string(5519, L"XButton2");
            case Key::Y: return command_string(5520, L"Y");
            case Key::Z: return command_string(5521, L"Z");
            default:
                // The high word can contain a dead-key flag. Only the low
                // word contains the character in the current keyboard layout.
                wchar_t ch = static_cast<wchar_t>(MapVirtualKeyW(static_cast<UINT>(key), MAPVK_VK_TO_CHAR) & 0xffff);
                return ch >= L' ' ? hstring(&ch, 1) : hstring{};
            }
        }
    }
}

namespace mux::runtime::accelerators
{
    using namespace winrt::Microsoft::UI::Xaml;
    bool invoke_automation(Visual const& owner)
    {
        using Pattern = Automation::Peers::PatternInterface;
        namespace Provider = Automation::Provider;
        auto peer = Automation::Peers::FrameworkElementAutomationPeer::CreatePeerForElement(owner);
        if (!peer) return false;

        // This order is part of the documented keyboard invocation behavior.
        if (auto action = peer.GetPattern(Pattern::Invoke).try_as<Provider::IInvokeProvider>())
            action.Invoke();
        else if (auto toggle = peer.GetPattern(Pattern::Toggle).try_as<Provider::IToggleProvider>())
            toggle.Toggle();
        else if (auto item = peer.GetPattern(Pattern::SelectionItem).try_as<Provider::ISelectionItemProvider>())
            item.Select();
        else if (auto menu = peer.GetPattern(Pattern::ExpandCollapse).try_as<Provider::IExpandCollapseProvider>())
        {
            if (menu.ExpandCollapseState() == Automation::ExpandCollapseState::Expanded) menu.Collapse();
            else menu.Expand();
        }
        else return false;
        return true;
    }
}

namespace winrt::Microsoft::UI::Xaml::Input::implementation
{

    bool KeyboardAccelerator::invoke(Xaml::UIElement const& owner) try
    {
        tracking.check_thread();
        auto sender = get_strong().as<Input::KeyboardAccelerator>();
        auto args = make<KeyboardAcceleratorInvokedEventArgs>(owner, sender);
        using Handler = winrt::Windows::Foundation::TypedEventHandler<Input::KeyboardAccelerator,
            Input::KeyboardAcceleratorInvokedEventArgs>;
        raise<Handler>(L"Microsoft.UI.Xaml.Input.KeyboardAccelerator.Invoked", sender, args);
        if (!args.Handled()) owner.as<Xaml::IUIElementOverrides>().OnKeyboardAcceleratorInvoked(args);
        return args.Handled() || mux::runtime::accelerators::invoke_automation(owner);
    }
    catch (hresult_error const&)
    {
        // A failed callback or automation provider did not handle the key.
        return false;
    }

    hstring KeyboardAccelerator::display_text()
    {
        using VK = winrt::Windows::System::VirtualKey;
        auto modifiers = Modifiers();
        hstring text;
        auto append = [&](VK key)
        {
            auto name = key_name(key);
            if (name.empty()) return;
            if (text.empty()) text = name;
            else
            {
                std::wstring format{ command_string(5159, L"%s+%s") };
                auto first = format.find(L"%s");
                auto second = first == std::wstring::npos ? first : format.find(L"%s", first + 2);
                if (second == std::wstring::npos) text = text + L"+" + name;
                else
                {
                    format.replace(second, 2, name.c_str());
                    format.replace(first, 2, text.c_str());
                    text = hstring(format);
                }
            }
        };
        if ((modifiers & Modifier::Control) != Modifier::None) append(VK::Control);
        if ((modifiers & Modifier::Menu) != Modifier::None) append(VK::Menu);
        if ((modifiers & Modifier::Windows) != Modifier::None) append(VK::LeftWindows);
        if ((modifiers & Modifier::Shift) != Modifier::None) append(VK::Shift);
        append(Key());
        return text;
    }
}
