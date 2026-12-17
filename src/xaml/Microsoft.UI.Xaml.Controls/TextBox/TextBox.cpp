// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"

#if defined(WINUI_XAML_FROM_TEXTBOXAUTOMATIONPEER)
    TextBox::Peer TextBox::OnCreateAutomationPeer()
    {
        if (protectedInput) return nullptr;
        return Automation::Peers::TextBoxAutomationPeer(self().as<Controls::TextBox>());
    }

    void TextBox::scroll_range(int32_t position, bool top)
    {
        if (auto viewer = scroller.get())
        {
            auto r = character(position, false);
            auto offset = viewer.TransformToVisual(self()).TransformPoint({});
            auto y = viewer.VerticalOffset() + r.Y - offset.Y;
            if (!top) y += r.Height - viewer.ViewportHeight();
            auto x = viewer.HorizontalOffset() + r.X - offset.X;
            viewer.ChangeView(std::clamp(viewer.HorizontalOffset(), x - std::max(0., viewer.ViewportWidth() - 1), x),
                y, nullptr, true);
        }
    }
#elif defined(WINUI_XAML_FROM_TEXTBOXCOMPOSITION_1)
    TextBox::~TextBox() { detach_input(); }

    void TextBox::input_scope()
    {
        auto scope = InputScope();
        auto names = scope ? scope.Names() : nullptr;
        auto value = names && names.Size() ? static_cast<::InputScope>(names.GetAt(0).NameValue()) : IS_DEFAULT;
        if (protectedInput && value != IS_NUMERIC_PIN) value = IS_PASSWORD;
        set_scope(inputWindow, value);
    }

    void TextBox::attach_input()
    {
        auto window = host() ? host()->window : nullptr;
        if (!window || window == inputWindow) return;
        detach_input();
        auto weak = std::make_unique<weak_ref<TextBox>>(get_weak());
        auto token = reinterpret_cast<UINT_PTR>(this);
        check_bool(SetWindowSubclass(window, input_proc, token, reinterpret_cast<DWORD_PTR>(weak.get())));
        weak.release();
        inputWindow = window;
        input_scope();
    }

    void TextBox::detach_input() noexcept
    {
        auto window = std::exchange(inputWindow, nullptr);
        if (!window) return;
        DWORD_PTR data{};
        auto token = reinterpret_cast<UINT_PTR>(this);
        if (GetWindowSubclass(window, input_proc, token, &data) && RemoveWindowSubclass(window, input_proc, token))
        {
            delete reinterpret_cast<weak_ref<TextBox>*>(data);
            set_scope(window, IS_DEFAULT);
        }
    }
#elif defined(WINUI_XAML_FROM_TEXTBOXCOMPOSITION_2)
    bool TextBox::input_message(UINT message, WPARAM w, LPARAM l)
    {
        if (message == WM_CHAR)
        {
            // Islands already route CharacterReceived through InputKeyboardSource.
            auto surface = host();
            if (!surface || !surface->root || get_self<Xaml::implementation::XamlRoot>(surface->root)->island) return false;
            return surface->character(char16_t(w));
        }
        if (protectedInput || message < WM_IME_STARTCOMPOSITION || message > WM_IME_KEYUP || IsReadOnly()) return false;
        switch (message)
        {
        case WM_IME_STARTCOMPOSITION:
            start_composition();
            position_ime();
            return true;
        case WM_IME_COMPOSITION:
        {
            InputContext context(inputWindow);
            if (!context.handle) return false;
            if (l & GCS_RESULTSTR) compose(context.string(GCS_RESULTSTR), -1, true);
            if (l & GCS_COMPSTR)
                compose(context.string(GCS_COMPSTR), ImmGetCompositionStringW(context.handle, GCS_CURSORPOS, nullptr, 0), false);
            return true;
        }
        case WM_IME_ENDCOMPOSITION:
            end_composition();
            return true;
        case WM_IME_NOTIFY:
            if (w == IMN_OPENCANDIDATE || w == IMN_CHANGECANDIDATE) candidate_changed(true);
            else if (w == IMN_CLOSECANDIDATE) candidate_changed(false);
            break;
        }
        return false;
    }

    void TextBox::start_composition()
    {
        if (composition) return;
        composition = State{ Text(), anchor, caret };
        compositionStart = SelectionStart();
        compositionLength = SelectionLength();
        raise<CompositionHandler<Controls::TextCompositionStartedEventArgs>>(
            L"Microsoft.UI.Xaml.Controls.TextBox.TextCompositionStarted", self().as<Controls::TextBox>(),
            make<TextCompositionStartedEventArgs>(compositionStart, compositionLength));
    }

    void TextBox::compose(hstring const& value, int32_t cursorPosition, bool commit)
    {
        start_composition();
        if (!composition) return;
        auto original = *composition;
        std::wstring next{ original.text };
        next.replace(compositionStart, std::abs(original.anchor - original.caret), value.c_str(), value.size());
        compositionLength = int32_t(value.size());
        if (commit)
        {
            // Keep the entire conversion as one undo record. Only the completed text is cancellable.
            auto first = compositionStart;
            composition.reset();
            auto changed = std::wstring_view(original.text) != std::wstring_view(next);
            if (changed && allow_text(hstring(next)))
            {
                if (undo.size() == 100) undo.erase(undo.begin());
                undo.push_back(original);
                redo.clear();
                history_changed();
                apply({ hstring(next), first + compositionLength, first + compositionLength }, Action::Compose);
            }
            else
            {
                compositionLength = std::abs(original.anchor - original.caret);
                apply(original, Action::Compose);
            }
            raise<CompositionHandler<Controls::TextCompositionEndedEventArgs>>(
                L"Microsoft.UI.Xaml.Controls.TextBox.TextCompositionEnded", self().as<Controls::TextBox>(),
                make<TextCompositionEndedEventArgs>(first, compositionLength));
        }
        else
        {
            auto at = compositionStart + (cursorPosition < 0 ? compositionLength : std::min(cursorPosition, compositionLength));
            apply({ hstring(next), at, at }, Action::Compose);
            if (composition)
                raise<CompositionHandler<Controls::TextCompositionChangedEventArgs>>(
                    L"Microsoft.UI.Xaml.Controls.TextBox.TextCompositionChanged", self().as<Controls::TextBox>(),
                    make<TextCompositionChangedEventArgs>(compositionStart, compositionLength));
        }
    }

    void TextBox::end_composition()
    {
        if (!composition) return;
        auto state = *composition;
        composition.reset();
        apply(state, Action::Compose);
        raise<CompositionHandler<Controls::TextCompositionEndedEventArgs>>(
            L"Microsoft.UI.Xaml.Controls.TextBox.TextCompositionEnded", self().as<Controls::TextBox>(),
            make<TextCompositionEndedEventArgs>(compositionStart, 0));
    }

    std::optional<std::pair<int32_t, int32_t>> TextBox::composition_range(bool target)
    {
        if (!composition) return std::nullopt;
        if (target)
        {
            InputContext context(inputWindow);
            std::vector<BYTE> attributes(compositionLength);
            if (!context.handle || ImmGetCompositionStringW(context.handle, GCS_COMPATTR, attributes.data(),
                DWORD(attributes.size())) != compositionLength) return std::nullopt;
            auto selected = [](BYTE attr) { return attr == ATTR_TARGET_CONVERTED || attr == ATTR_TARGET_NOTCONVERTED; };
            auto start = std::find_if(attributes.begin(), attributes.end(), selected);
            if (start == attributes.end()) return std::nullopt;
            auto finish = std::find_if_not(start, attributes.end(), selected);
            return std::pair{ compositionStart + int32_t(start - attributes.begin()), int32_t(finish - start) };
        }
        return std::pair{ compositionStart, compositionLength };
    }

    void TextBox::position_ime()
    {
        if (!composition) return;
        InputContext context(inputWindow);
        if (!context.handle) return;
        auto r = character(caret, false);
        auto pt = TransformToVisual(nullptr).TransformPoint({ r.X, r.Y });
        auto scale = XamlRoot().RasterizationScale();
        auto bottom = DesiredCandidateWindowAlignment() == Controls::CandidateWindowAlignment::BottomEdge ?
            TransformToVisual(nullptr).TransformPoint({ 0, float(ActualHeight()) }).Y : pt.Y + r.Height;
        CANDIDATEFORM form{};
        form.dwStyle = CFS_EXCLUDE;
        form.ptCurrentPos = { LONG(pt.X * scale), LONG(bottom * scale) };
        form.rcArea = { form.ptCurrentPos.x, LONG(pt.Y * scale), form.ptCurrentPos.x + 1, form.ptCurrentPos.y };
        ImmSetCandidateWindow(context.handle, &form);
    }

    void TextBox::candidate_changed(bool open)
    {
        Rect boundsInRoot{};
        if (open)
        {
            RECT area{};
            auto ime = ImmGetDefaultIMEWnd(inputWindow);
            if (!ime || !GetWindowRect(ime, &area)) return;
            MapWindowPoints(nullptr, inputWindow, reinterpret_cast<POINT*>(&area), 2);
            auto scale = XamlRoot().RasterizationScale();
            boundsInRoot = { float(area.left / scale), float(area.top / scale),
                float((area.right - area.left) / scale), float((area.bottom - area.top) / scale) };
        }
        if (candidateBounds == boundsInRoot) return;
        candidateBounds = boundsInRoot;
        raise<CompositionHandler<Controls::CandidateWindowBoundsChangedEventArgs>>(
            L"Microsoft.UI.Xaml.Controls.TextBox.CandidateWindowBoundsChanged", self().as<Controls::TextBox>(),
            make<CandidateWindowBoundsChangedEventArgs>(candidateBounds));
    }
#elif defined(WINUI_XAML_FROM_TEXTBOXINPUT)
    void TextBox::OnGotFocus(Xaml::RoutedEventArgs const&)
    {
        attach_input();
        proofingValid = false;
        if (FocusState() == Xaml::FocusState::Programmatic && !PreventKeyboardDisplayOnProgrammaticFocus() &&
            !IsReadOnly() && (GetSystemMetrics(SM_DIGITIZER) & NID_INTEGRATED_TOUCH))
            show_input_pane(inputWindow);
        reveal = true;
        refresh_selection();
        update_state(true);
        update(CanPasteClipboardContentDescriptor, Source::Inherited, box_value(CanPasteClipboardContent()));
    }

    void TextBox::OnLostFocus(Xaml::RoutedEventArgs const&)
    {
        detach_input();
        end_composition();
        proofingValid = false;
        candidate_changed(false);
        surrogate = 0;
        refresh_selection();
        update_state(true);
    }

    void TextBox::OnCharacterReceived(Input::CharacterReceivedRoutedEventArgs const& args)
    {
        if (args.Handled() || IsReadOnly() || !IsEnabled()) return;
        auto ch = wchar_t(args.Character());
        if (ch < 32 || ch == 127) return;
        args.Handled(true);
        if (IS_HIGH_SURROGATE(ch)) { surrogate = ch; return; }
        wchar_t chars[]{ std::exchange(surrogate, wchar_t{}), ch };
        bool pair = IS_LOW_SURROGATE(ch);
        if (pair && !chars[0]) return;
        replace(SelectionStart(), SelectionLength(), std::wstring_view(chars + !pair, pair ? 2 : 1), true);
    }

    void TextBox::OnKeyDown(Input::KeyRoutedEventArgs const& args)
    {
        if (args.Handled() || !IsEnabled() || composition || (GetKeyState(VK_MENU) & 0x8000)) return;
        auto key = args.Key();
        bool ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
        bool shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
        auto text = Text();
        auto start = SelectionStart(), length = SelectionLength();
        auto end = int32_t(text.size());
        if (ctrl && key == Key::A) SelectAll();
        else if (ctrl && (key == Key::C || key == Key::Insert)) CopySelectionToClipboard();
        else if ((ctrl && key == Key::V) || (shift && key == Key::Insert)) PasteFromClipboard();
        else if ((ctrl && key == Key::X) || (shift && key == Key::Delete && length)) CutSelectionToClipboard();
        else if (ctrl && (key == Key::Y || (shift && key == Key::Z))) Redo();
        else if (ctrl && key == Key::Z) Undo();
        else if (key == Key::Back || key == Key::Delete)
        {
            if (!length)
            {
                auto target = boundary(text, caret, key == Key::Delete, ctrl);
                start = std::min(caret, target);
                length = std::abs(caret - target);
            }
            if (length) replace(start, length, {}, true);
        }
        else if (key == Key::Enter && AcceptsReturn()) replace(start, length, L"\r", true);
        else if (key == Key::Left || key == Key::Right)
        {
            bool forward = (key == Key::Right) != (display().FlowDirection() == Xaml::FlowDirection::RightToLeft);
            auto target = !shift && length ? start + (forward ? length : 0) : boundary(text, caret, forward, ctrl);
            select(shift ? anchor : target, target);
        }
        else if (key == Key::Home || key == Key::End || key == Key::Up || key == Key::Down)
        {
            bool vertical = key == Key::Up || key == Key::Down;
            if (vertical && !AcceptsReturn() && TextWrapping() == Xaml::TextWrapping::NoWrap) return;
            auto r = character(caret, false);
            int32_t target{};
            if (vertical) target = hit({ r.X, r.Y + r.Height * (key == Key::Up ? -.5f : 1.5f) });
            else if (ctrl) target = key == Key::Home ? 0 : end;
            else target = hit({ key == Key::Home ? -1.e7f : 1.e7f, r.Y + r.Height * .5f });
            select(shift ? anchor : target, target);
        }
        else if (key == Key::Application || (shift && key == Key::F10))
        {
            auto r = character(caret, false);
            context_menu({ r.X, r.Y + r.Height });
        }
        else return;
        args.Handled(true);
    }

    void TextBox::OnPointerEntered(PointerArgs const&)
    {
        pointerOver = true;
        update_state(true);
    }

    void TextBox::OnPointerExited(PointerArgs const&)
    {
        pointerOver = false;
        update_state(true);
    }

    void TextBox::changing_root(bool live)
    {
        if (!live)
        {
            blink(false);
            detach_input();
            pointer.reset();
            pointerOver = false;
        }
        Control::changing_root(live);
    }

    void TextBox::OnPointerPressed(PointerArgs const& args)
    {
        if (!IsEnabled() || args.Handled()) return;
        auto pt = args.GetCurrentPoint(self());
        bool touch = pt.PointerDeviceType() == UI::Input::PointerDeviceType::Touch;
        if (!touch && !pt.Properties().IsLeftButtonPressed()) return;
        Focus(Xaml::FocusState::Pointer);
        if (touch && !IsReadOnly()) show_input_pane(inputWindow);
        auto index = hit(pt.Position());
        select(GetKeyState(VK_SHIFT) & 0x8000 ? anchor : index, index);
        if (CapturePointer(args.Pointer())) pointer = args.Pointer().PointerId();
        args.Handled(true);
    }

    void TextBox::OnPointerMoved(PointerArgs const& args)
    {
        if (pointer != args.Pointer().PointerId()) return;
        select(anchor, hit(args.GetCurrentPoint(self()).Position()));
        args.Handled(true);
    }

    void TextBox::OnPointerReleased(PointerArgs const& args)
    {
        if (pointer != args.Pointer().PointerId()) return;
        pointer.reset();
        ReleasePointerCapture(args.Pointer());
        if (SelectionLength() && args.Pointer().PointerDeviceType() == UI::Input::PointerDeviceType::Touch)
            if (auto flyout = SelectionFlyout())
            {
                auto rich = richInput ? richInput->owner.get() : nullptr;
                flyout.ShowAt(rich ? rich.as<Xaml::FrameworkElement>() : element());
            }
        args.Handled(true);
    }

    void TextBox::OnPointerCaptureLost(PointerArgs const& args)
    {
        if (pointer == args.Pointer().PointerId()) pointer.reset();
    }

    void TextBox::OnDoubleTapped(Input::DoubleTappedRoutedEventArgs const& args)
    {
        if (!IsEnabled() || args.Handled()) return;
        auto text = Text();
        auto first = hit(args.GetPosition(self())), last = first;
        while (first > 0 && !iswspace(text[first - 1])) --first;
        while (last < int32_t(text.size()) && !iswspace(text[last])) ++last;
        select(first, last);
        args.Handled(true);
    }

    void TextBox::OnRightTapped(Input::RightTappedRoutedEventArgs const& args)
    {
        if (!IsEnabled() || args.Handled()) return;
        Focus(Xaml::FocusState::Pointer);
        auto pt = args.GetPosition(self());
        auto index = hit(pt);
        if (index < SelectionStart() || index > SelectionStart() + SelectionLength()) select(index, index);
        context_menu(pt);
        args.Handled(true);
    }

    void TextBox::context_menu(Point point)
    {
        auto args = make<ContextMenuEventArgs>(self(), point.X, point.Y);
        raise<Controls::ContextMenuOpeningEventHandler>(
            L"Microsoft.UI.Xaml.Controls.TextBox.ContextMenuOpening", self(), args);
        if (args.Handled()) return;
        if (auto custom = ContextFlyout()) { custom.ShowAt(element()); return; }
        if (auto custom = SelectionFlyout()) { custom.ShowAt(element()); return; }
        Controls::MenuFlyout menu;
        if (!protectedInput && IsSpellCheckEnabled() && !IsReadOnly())
        {
            populate_proofing(menu);
            if (menu.Items().Size()) menu.Items().Append(Controls::MenuFlyoutSeparator{});
        }
        auto add = [&](hstring label, bool enabled, void (TextBox::*command)())
        {
            Controls::MenuFlyoutItem item;
            item.Text(label);
            item.IsEnabled(enabled);
            item.Click([weak = get_weak(), command](auto const&, auto const&)
            {
                if (auto owner = weak.get()) (owner.get()->*command)();
            });
            menu.Items().Append(item);
        };
        if (!protectedInput)
        {
            if (!IsReadOnly()) add(mux::runtime::localized_string(5037, L"Undo"), CanUndo(), &TextBox::Undo);
            if (!IsReadOnly()) add(mux::runtime::localized_string(5038, L"Redo"), CanRedo(), &TextBox::Redo);
            if (!IsReadOnly()) add(mux::runtime::localized_string(5034, L"Cut"), SelectionLength() > 0, &TextBox::CutSelectionToClipboard);
            add(mux::runtime::localized_string(5035, L"Copy"), SelectionLength() > 0, &TextBox::CopySelectionToClipboard);
        }
        if (!IsReadOnly()) add(mux::runtime::localized_string(5036, L"Paste"), CanPasteClipboardContent(), &TextBox::PasteFromClipboard);
        add(mux::runtime::localized_string(5039, L"Select All"), !Text().empty(), &TextBox::SelectAll);
        menu.ShowAt(self(), point);
    }

    void TextBox::copy(bool cut)
    {
        if (protectedInput || !SelectionLength() || (cut && IsReadOnly())) return;
        auto sender = self().as<Controls::TextBox>();
        if (cut)
        {
            auto args = make<TextControlCuttingToClipboardEventArgs>();
            raise<winrt::Windows::Foundation::TypedEventHandler<Controls::TextBox, Controls::TextControlCuttingToClipboardEventArgs>>(
                L"Microsoft.UI.Xaml.Controls.TextBox.CuttingToClipboard", sender, args);
            if (args.Handled()) return;
        }
        else
        {
            auto args = make<TextControlCopyingToClipboardEventArgs>();
            raise<winrt::Windows::Foundation::TypedEventHandler<Controls::TextBox, Controls::TextControlCopyingToClipboardEventArgs>>(
                L"Microsoft.UI.Xaml.Controls.TextBox.CopyingToClipboard", sender, args);
            if (args.Handled()) return;
        }
        transfer::DataPackage package;
        package.SetText(SelectedText());
        transfer::Clipboard::SetContent(package);
        if (cut) replace(SelectionStart(), SelectionLength(), {}, true);
        update(CanPasteClipboardContentDescriptor, Source::Inherited, box_value(CanPasteClipboardContent()));
    }

    void TextBox::CopySelectionToClipboard() { copy(false); }
    void TextBox::CutSelectionToClipboard() { copy(true); }

    bool TextBox::CanPasteClipboardContent()
    {
        if (IsReadOnly()) return false;
        try { return transfer::Clipboard::GetContent().Contains(transfer::StandardDataFormats::Text()); }
        catch (hresult_error const&) { return false; }
    }

    void TextBox::PasteFromClipboard()
    {
        if (IsReadOnly()) return;
        auto target = protectedInput;
        auto args = make<TextControlPasteEventArgs>();
        raise<Controls::TextControlPasteEventHandler>(L"Microsoft.UI.Xaml.Controls.TextBox.Paste", self(), args);
        if (args.Handled() || !CanPasteClipboardContent()) return;
        auto operation = transfer::Clipboard::GetContent().GetTextAsync();
        auto queue = DispatcherQueue();
        auto paste = [weak = get_weak(), target](hstring const& value)
        {
            // A template change may have detached or reassigned this editor during the read.
            if (auto owner = weak.get(); owner && owner->protectedInput == target)
                owner->replace(owner->SelectionStart(), owner->SelectionLength(), value, true);
        };
        if (operation.Status() == winrt::Windows::Foundation::AsyncStatus::Completed) paste(operation.GetResults());
        else operation.Completed([queue, paste](auto const& result, auto status)
        {
            if (status != winrt::Windows::Foundation::AsyncStatus::Completed) return;
            auto value = result.GetResults();
            if (queue) queue.TryEnqueue([paste, value] { paste(value); });
        });
    }

    winrt::Windows::Foundation::IAsyncOperation<TextBox::Strings> TextBox::GetLinguisticAlternativesAsync()
    {
        auto alternatives = single_threaded_vector<hstring>();
        auto window = host() ? host()->window : nullptr;
        auto value = SelectedText();
        if (value.empty()) value = Text();
        if (window && !value.empty())
        {
            auto context = ImmGetContext(window);
            if (context)
            {
                struct Release { HWND hwnd; HIMC imc; ~Release() { ImmReleaseContext(hwnd, imc); } } release{ window, context };
                auto locale = GetKeyboardLayout(0);
                auto size = ImmGetConversionListW(locale, context, value.c_str(), nullptr, 0, GCL_CONVERSION);
                if (size)
                {
                    std::vector<BYTE> buffer(size);
                    auto list = reinterpret_cast<CANDIDATELIST*>(buffer.data());
                    if (ImmGetConversionListW(locale, context, value.c_str(), list, size, GCL_CONVERSION))
                        for (DWORD i = 0; i < list->dwCount; ++i)
                            alternatives.Append(hstring(reinterpret_cast<wchar_t const*>(buffer.data() + list->dwOffset[i])));
                }
            }
        }
        co_return alternatives.GetView();
    }
#elif defined(WINUI_XAML_FROM_TEXTBOXPROOFING)
    TextBox::Object TextBox::initial(Property const& key)
    {
        if (&key == &ProofingMenuFlyoutDescriptor) return ProofingMenuFlyout();
        if (&key == &IsSpellCheckEnabledDescriptor || &key == &IsTextPredictionEnabledDescriptor)
        {
            if (auto scope = InputScope())
            {
                auto names = scope.Names();
                if (names && names.Size() && names.GetAt(0).NameValue() == Input::InputScopeNameValue::PersonalFullName)
                    return box_value(false);
            }
        }
        return ValidationBase::initial(key);
    }

    Primitives::FlyoutBase TextBox::ProofingMenuFlyout()
    {
        tracking.check_thread();
        auto menu = proofingMenu.get();
        if (!menu)
        {
            menu = Controls::MenuFlyout{};
            proofingMenu.set(menu);
        }
        if (!proofingValid)
        {
            menu.Items().Clear();
            if (IsSpellCheckEnabled() && FocusState() != Xaml::FocusState::Unfocused && !IsReadOnly())
                populate_proofing(menu);
            proofingValid = true;
        }
        return menu;
    }

    void TextBox::populate_proofing(Controls::MenuFlyout const& menu)
    {
        auto value = Text();
        if (value.empty() || composition) return;
        auto language = Language();
        if (!proofing || proofing->language != language) proofing = std::make_shared<Proofing>(language);
        auto checker = proofing->checker;
        if (!checker) return;
        com_ptr<IEnumSpellingError> errors;
        if (FAILED(checker->Check(value.c_str(), errors.put())) || !errors) return;
        auto position = ULONG(SelectionStart());
        for (;;)
        {
            com_ptr<ISpellingError> error;
            if (errors->Next(error.put()) != S_OK || !error) return;
            ULONG start{}, length{};
            CORRECTIVE_ACTION action{};
            if (FAILED(error->get_StartIndex(&start)) || FAILED(error->get_Length(&length)) ||
                FAILED(error->get_CorrectiveAction(&action))) continue;
            if (start > position) return;
            if (start > value.size() || length > value.size() - start || position > start + length ||
                action == CORRECTIVE_ACTION_NONE) continue;
            if (proofing->ignored && proofing->ignored->first == value && proofing->ignored->second == start) return;

            auto word = hstring(std::wstring_view(value).substr(start, length));
            auto item = [&](hstring const& label, auto command)
            {
                Controls::MenuFlyoutItem option;
                option.Text(label);
                option.Click([weak = get_weak(), value, command](auto const&, auto const&)
                {
                    if (auto owner = weak.get(); owner && owner->Text() == value && !owner->IsReadOnly())
                    {
                        owner->proofingValid = false;
                        command(*owner);
                    }
                });
                menu.Items().Append(option);
            };
            auto suggest = [&](wchar_t* raw)
            {
                std::unique_ptr<wchar_t, decltype(&CoTaskMemFree)> text(raw, CoTaskMemFree);
                if (!raw) return;
                hstring suggestion(raw);
                item(suggestion, [start, length, suggestion](TextBox& owner)
                {
                    owner.replace(int32_t(start), int32_t(length), suggestion, true);
                });
            };
            if (action == CORRECTIVE_ACTION_DELETE)
            {
                item(mux::runtime::localized_string(5583, L"Delete repeated word"), [start, length](TextBox& owner)
                {
                    owner.replace(int32_t(start), int32_t(length), {}, true);
                });
                item(mux::runtime::localized_string(5580, L"Ignore"), [value, start](TextBox& owner) { owner.proofing->ignored = std::pair{ value, start }; });
                return;
            }
            if (action == CORRECTIVE_ACTION_REPLACE)
            {
                wchar_t* replacement{};
                if (SUCCEEDED(error->get_Replacement(&replacement))) suggest(replacement);
            }
            else
            {
                com_ptr<IEnumString> suggestions;
                if (SUCCEEDED(checker->Suggest(word.c_str(), suggestions.put())) && suggestions)
                {
                    wchar_t* suggestion{};
                    while (suggestions->Next(1, &suggestion, nullptr) == S_OK) suggest(suggestion);
                }
            }
            if (menu.Items().Size()) menu.Items().Append(Controls::MenuFlyoutSeparator{});
            item(mux::runtime::localized_string(5582, L"Add to dictionary"), [word, checker](TextBox&) { check_hresult(checker->Add(word.c_str())); });
            item(mux::runtime::localized_string(5580, L"Ignore"), [word, checker](TextBox&) { check_hresult(checker->Ignore(word.c_str())); });
            return;
        }
    }
#elif defined(WINUI_XAML_FROM_TEXTBOXVIEW_1)
    TextBox::Visual TextBox::default_content()
    {
        // Retain local values and style setters when supplying the built-in template defaults.
        auto thickness = [&](Property const& property, hstring const& name, Xaml::Thickness fallback)
        {
            if (auto themed = resource(name)) fallback = themed->try_as<Xaml::Thickness>().value_or(fallback);
            update(property, Source::Inherited, box_value(fallback));
        };
        thickness(PaddingDescriptor, L"TextControlThemePadding", { 10, 5, 6, 6 });
        thickness(BorderThicknessDescriptor, L"TextControlBorderThemeThickness", { 1, 1, 1, 1 });
        using Color = winrt::Windows::UI::Color;
        auto dark = ActualTheme() == Xaml::ElementTheme::Dark;
        auto brush = [&](Property const& property, hstring const& name, Color fallback)
        {
            Media::Brush value{ nullptr };
            if (auto themed = resource(name)) value = themed->try_as<Media::Brush>();
            if (!value) value = Media::SolidColorBrush(fallback);
            update(property, Source::Inherited, value);
        };
        brush(ForegroundDescriptor, L"TextControlForeground", dark ? Color{ 255, 255, 255, 255 } : Color{ 228, 0, 0, 0 });
        brush(BackgroundDescriptor, L"TextControlBackground", dark ? Color{ 15, 255, 255, 255 } : Color{ 179, 255, 255, 255 });
        brush(BorderBrushDescriptor, L"TextControlBorderBrush", dark ? Color{ 36, 255, 255, 255 } : Color{ 36, 0, 0, 0 });
        brush(PlaceholderForegroundDescriptor, L"TextControlPlaceholderForeground",
            dark ? Color{ 200, 255, 255, 255 } : Color{ 154, 0, 0, 0 });
        if (auto themed = resource(L"TextControlSelectionHighlightColor"))
            if (auto color = themed->try_as<Media::SolidColorBrush>())
                update(SelectionHighlightColorDescriptor, Source::Inherited, color);
        Controls::Grid face;
        if (auto width = resource(L"TextControlThemeMinWidth")) face.MinWidth(width->try_as<double>().value_or(0));
        if (auto height = resource(L"TextControlThemeMinHeight"))
        {
            auto m = inset();
            face.MinHeight(std::max(0., height->try_as<double>().value_or(32) - m.Top - m.Bottom));
        }
        Controls::ScrollViewer viewer;
        viewer.Name(L"ContentElement");
        viewer.IsTabStop(false);
        viewer.VerticalScrollBarVisibility(Controls::ScrollBarVisibility::Hidden);
        face.Children().Append(viewer);
        Controls::TextBlock hint;
        hint.Name(L"PlaceholderTextContentPresenter");
        hint.IsHitTestVisible(false);
        face.Children().Append(hint);
        Controls::Button clear;
        clear.Name(L"DeleteButton");
        clear.Content(box_value(L"\xd7"));
        clear.HorizontalAlignment(Xaml::HorizontalAlignment::Right);
        clear.IsTabStop(false);
        clear.Width(28);
        face.Children().Append(clear);
        auto layout = text_entry::layout(face);
        stack = layout;
        return layout;
    }

    Controls::TextBlock TextBox::display()
    {
        if (auto value = presenter.get()) return value;
        Controls::TextBlock block;
        block.IsHitTestVisible(false);
        presenter.set(block);
        refresh();
        return block;
    }

    void TextBox::OnApplyTemplate()
    {
        if (auto button = clearButton.get()) button.Click(clearClick);
        if (auto old = scroller.get()) old.Content(nullptr);
        presenter.set(nullptr);
        scroller = GetTemplateChild(L"ContentElement").try_as<Controls::ScrollViewer>();
        placeholder = GetTemplateChild(L"PlaceholderTextContentPresenter").try_as<Controls::TextBlock>();
        clearButton = GetTemplateChild(L"DeleteButton").try_as<Controls::Primitives::ButtonBase>();
        if (auto button = clearButton.get())
            clearClick = button.Click([weak = get_weak()](auto const&, auto const&)
            {
                if (auto owner = weak.get(); owner && !owner->IsReadOnly())
                {
                    owner->replace(0, int32_t(owner->Text().size()), {}, true);
                    owner->Focus(Xaml::FocusState::Pointer);
                }
            });
        if (auto viewer = scroller.get())
        {
            Controls::Grid content;
            content.Children().Append(display());
            Controls::Canvas overlay;
            overlay.IsHitTestVisible(false);
            Controls::Border bar;
            cursor = bar;
            bar.Width(1);
            overlay.Children().Append(bar);
            content.Children().Append(overlay);
            viewer.Content(content);
        }
        refresh();
    }

    void TextBox::refresh()
    {
        auto block = presenter.get();
        if (!block) return;
        auto text = Text();
        auto view = get_self<TextBlock>(block);
        if (protectedInput) block.Opacity(protectedInput->revealed ? 0. : 1.);
        if (auto rich = richInput; rich && (rich->dirty || !view->document || block.Text() != text))
        {
            rich->dirty = false;
            rich->format(block);
        }
        else if (!view->document || block.Text() != text)
        {
            // A plain run has no element boundaries: text offsets are UTF-16 indices.
            mux::runtime::TextContent content;
            content.append(std::wstring_view(text));
            view->display(std::move(content));
        }
        auto flow = FlowDirection();
        if (TextReadingOrder() == Xaml::TextReadingOrder::DetectFromContent)
        {
            for (auto ch : text)
            {
                WORD kind{};
                if (!GetStringTypeW(CT_CTYPE2, &ch, 1, &kind)) break;
                if (kind == C2_RIGHTTOLEFT || kind == C2_LEFTTORIGHT)
                {
                    flow = kind == C2_RIGHTTOLEFT ? Xaml::FlowDirection::RightToLeft : Xaml::FlowDirection::LeftToRight;
                    break;
                }
            }
        }
        auto style = [&](Controls::TextBlock const& target)
        {
            if (FontFamily()) target.FontFamily(FontFamily());
            else target.ClearValue(Controls::TextBlock::FontFamilyProperty());
            target.FontSize(FontSize() > 0 ? FontSize() : TextBlock::DefaultFontSize());
            target.FontWeight(FontWeight().Weight ? FontWeight() : TextBlock::DefaultFontWeight());
            target.FontStretch(int(FontStretch()) ? FontStretch() : TextBlock::DefaultFontStretch());
            target.FontStyle(FontStyle());
            target.Language(Language());
            target.FlowDirection(flow);
            target.CharacterSpacing(CharacterSpacing());
            target.TextWrapping(TextWrapping());
            target.TextAlignment(TextAlignment());
            target.IsColorFontEnabled(IsColorFontEnabled());
        };
        style(block);
        if (Foreground()) block.Foreground(Foreground());
        else block.ClearValue(Controls::TextBlock::ForegroundProperty());
        if (auto hint = placeholder.get())
        {
            style(hint);
            hint.Text(PlaceholderText());
            if (PlaceholderForeground()) hint.Foreground(PlaceholderForeground());
            else if (!Template()) hint.ClearValue(Controls::TextBlock::ForegroundProperty());
            hint.Visibility(text.empty() ? VisibilityState::Visible : VisibilityState::Collapsed);
        }
        if (auto viewer = scroller.get())
            viewer.HorizontalScrollBarVisibility(TextWrapping() == Xaml::TextWrapping::NoWrap ?
                Controls::ScrollBarVisibility::Hidden : Controls::ScrollBarVisibility::Disabled);
        text_entry::labels(*this, Header(), HeaderTemplate(), Description());
#ifdef MUX_PRERELEASE
        if (auto layout = stack.get())
            layout.Orientation(HeaderPlacement() == Controls::ControlHeaderPlacement::Left ?
                Controls::Orientation::Horizontal : Controls::Orientation::Vertical);
#endif
        refresh_selection();
        update_state(true);
    }

    void TextBox::refresh_selection()
    {
        auto block = presenter.get();
        if (!block) return;
        auto focused = FocusState() != Xaml::FocusState::Unfocused;
        auto brush = focused ? SelectionHighlightColor() : SelectionHighlightColorWhenNotFocused();
        block.SelectionHighlightColor(brush);
        auto view = get_self<TextBlock>(block);
        view->start = SelectionStart();
        view->end = view->start + (focused || brush ? SelectionLength() : 0);
        block.InvalidateMeasure();
        if (auto bar = cursor.get())
        {
            bar.Background(block.Foreground());
            bool visible = focused && IsEnabled() && !IsReadOnly() && anchor == caret;
            bar.Visibility(visible ? VisibilityState::Visible : VisibilityState::Collapsed);
            bar.Opacity(1);
            blink(visible);
        }
        InvalidateArrange();
    }

    void TextBox::blink(bool visible)
    {
        if (blinkTimer) blinkTimer.Stop();
        if (!visible) return;
        auto delay = GetCaretBlinkTime();
        if (!delay || delay == INFINITE) return;
        if (!blinkTimer)
        {
            auto queue = DispatcherQueue();
            if (!queue) return;
            blinkTimer = queue.CreateTimer();
            blinkTimer.IsRepeating(true);
            blinkTimer.Tick([weak = get_weak()](auto const& timer, auto const&)
            {
                auto owner = weak.get();
                auto bar = owner ? owner->cursor.get() : nullptr;
                if (!bar || bar.Visibility() != VisibilityState::Visible) timer.Stop();
                else bar.Opacity(bar.Opacity() ? 0. : 1.);
            });
        }
        blinkTimer.Interval(std::chrono::milliseconds(delay));
        blinkTimer.Start();
    }

    void TextBox::move_caret()
    {
        auto block = presenter.get();
        if (!block) return;
        if (auto layout = password_layout())
        {
            float x{}, y{};
            DWRITE_HIT_TEST_METRICS metrics{};
            check_hresult(layout->HitTestTextPosition(caret, FALSE, &x, &y, &metrics));
            auto viewer = scroller.get();
            auto width = std::max(0.f, float(viewer.ActualWidth()) - 1);
            auto& offset = protectedInput->offset;
            offset = std::clamp(offset, x - width, x);
            if (auto bar = cursor.get())
            {
                bar.Height(metrics.height);
                Controls::Canvas::SetLeft(bar, x - offset + viewer.HorizontalOffset());
                Controls::Canvas::SetTop(bar, y);
            }
            return;
        }
        auto rect = get_self<TextBlock>(block)->character(caret, Documents::LogicalDirection::Forward);
        if (auto bar = cursor.get())
        {
            bar.Height(rect.Height);
            Controls::Canvas::SetLeft(bar, std::min(double(rect.X), std::max(0., block.ActualWidth() - 1)));
            Controls::Canvas::SetTop(bar, rect.Y);
        }
        if (auto viewer = scroller.get(); viewer && std::exchange(reveal, false))
        {
            auto x = std::clamp(viewer.HorizontalOffset(), rect.X - std::max(0., viewer.ViewportWidth() - 1), double(rect.X));
            auto y = std::clamp(viewer.VerticalOffset(), rect.Y - std::max(0., viewer.ViewportHeight() - rect.Height), double(rect.Y));
            viewer.ChangeView(x, y, nullptr, true);
        }
    }

    TextBox::Size TextBox::ArrangeOverride(Size const& size)
    {
        auto result = Control::ArrangeOverride(size);
        move_caret();
        if (inputWindow) position_ime();
        update_state(false);
        return result;
    }

    void TextBox::update_state(bool transitions)
    {
        auto focused = FocusState() != Xaml::FocusState::Unfocused;
        auto clear = !protectedInput && !richInput && ActualWidth() >= 5 * std::max(14., FontSize()) && focused && !Text().empty() &&
            !IsReadOnly() && TextWrapping() == Xaml::TextWrapping::NoWrap && !AcceptsReturn();
        if (auto button = clearButton.get()) button.Visibility(clear ? VisibilityState::Visible : VisibilityState::Collapsed);
        if (auto viewer = scroller.get(); viewer && !Template()) viewer.Margin({ 0, 0, clear ? 28. : 0., 0 });
        if (Template())
        {
            go_to_state(!IsEnabled() ? L"Disabled" : focused ? L"Focused" : pointerOver ? L"PointerOver" : L"Normal", transitions);
            go_to_state(clear ? L"ButtonVisible" : L"ButtonCollapsed", transitions);
#ifdef MUX_PRERELEASE
            go_to_state(HeaderPlacement() == Controls::ControlHeaderPlacement::Left ? L"LeftHeader" : L"TopHeader", transitions);
#endif
        }
    }

    TextBox::Rect TextBox::character(int32_t index, bool trailing)
    {
        auto block = display();
        auto position = get_self<TextBlock>(block)->character(index + int(trailing),
            trailing ? Documents::LogicalDirection::Backward : Documents::LogicalDirection::Forward);
        if (scroller.get())
        {
            auto pt = block.TransformToVisual(self()).TransformPoint({ position.X, position.Y });
            position.X = pt.X;
            position.Y = pt.Y;
        }
        if (trailing) position.X -= float(CharacterSpacing() * block.FontSize() / 1000.);
        return position;
    }

    TextBox::Rect TextBox::GetRectFromCharacterIndex(int32_t index, bool trailing)
    {
        if (index < 0 || uint32_t(index) >= Text().size()) throw hresult_invalid_argument();
        return character(index, trailing);
    }

    int32_t TextBox::hit(Point point)
    {
        if (auto layout = password_layout())
        {
            point = TransformToVisual(scroller.get()).TransformPoint(point);
            BOOL trailing{}, inside{};
            DWRITE_HIT_TEST_METRICS hit{};
            check_hresult(layout->HitTestPoint(point.X + protectedInput->offset, point.Y, &trailing, &inside, &hit));
            return int32_t(hit.textPosition + (trailing ? hit.length : 0));
        }
        auto block = display();
        if (scroller.get()) point = TransformToVisual(block).TransformPoint(point);
        auto position = get_self<TextBlock>(block)->hit_text(point);
        return position ? position.Offset() : 0;
    }

    void TextBox::reveal_password(bool visible)
    {
        if (!protectedInput || protectedInput->revealed == visible) return;
        protectedInput->revealed = visible;
        protectedInput->offset = 0;
        if (auto block = presenter.get()) block.Opacity(visible ? 0. : 1.);
        reveal = true;
        InvalidateArrange();
    }
#elif defined(WINUI_XAML_FROM_TEXTBOXVIEW_2)
    com_ptr<IDWriteTextLayout> TextBox::password_layout()
    {
        auto sink = protectedInput;
        if (!sink || !sink->revealed) return {};
        auto viewer = scroller.get();
        auto block = presenter.get();
        if (!block || !viewer || viewer.ActualWidth() <= 0 || viewer.ActualHeight() <= 0) return {};
        auto text = sink->read();
        if (text.empty()) return {};
        static const auto factory = []
        {
            com_ptr<IDWriteFactory> value;
            check_hresult(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
                reinterpret_cast<IUnknown**>(value.put())));
            return value;
        }();
        auto format = get_self<TextBlock>(block)->text_layout();
        com_ptr<IDWriteTextLayout> layout;
        check_hresult(factory->CreateTextLayout(text.c_str(), text.size(), format.get(),
            float(viewer.ActualWidth()), float(viewer.ActualHeight()), layout.put()));
        check_hresult(layout->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP));
        return layout;
    }

    void TextBox::paint(Surface& surface, Rect const& rect, double opacity)
    {
        Control::paint(surface, rect, opacity);
        auto layout = password_layout();
        if (!layout) return;
        auto origin = scroller.get().TransformToVisual(self()).TransformPoint({});
        auto width = layout->GetMaxWidth(), height = layout->GetMaxHeight();
        auto offset = protectedInput->offset;
        auto x = rect.X + origin.X, y = rect.Y + origin.Y;
        if (SelectionLength() && FocusState() != Xaml::FocusState::Unfocused)
        {
            UINT32 count{};
            auto status = layout->HitTestTextRange(SelectionStart(), SelectionLength(), -offset, 0, nullptr, 0, &count);
            if (status != E_NOT_SUFFICIENT_BUFFER) check_hresult(status);
            std::vector<DWRITE_HIT_TEST_METRICS> ranges(count);
            check_hresult(layout->HitTestTextRange(SelectionStart(), SelectionLength(), -offset, 0, ranges.data(), count, &count));
            auto color = SelectionHighlightColor();
            if (!color) color = Media::SolidColorBrush({ 160, 0, 120, 215 });
            for (auto const& range : ranges)
            {
                auto left = std::max(0.f, range.left), right = std::min(width, range.left + range.width);
                if (right > left) surface.fill({ x + left, y + range.top, right - left, range.height }, color, opacity);
            }
        }
        Surface::Fill fill{ { x, y, width, height } };
        fill.draw = [layout, offset, width, height](ID2D1RenderTarget* target, ID2D1Brush* brush)
        {
            target->PushAxisAlignedClip({ 0, 0, width, height }, D2D1_ANTIALIAS_MODE_ALIASED);
            target->DrawTextLayout({ -offset, 0 }, layout.get(), brush, D2D1_DRAW_TEXT_OPTIONS_ENABLE_COLOR_FONT);
            target->PopAxisAlignedClip();
        };
        surface.shape(std::move(fill), presenter.get().Foreground(), opacity);
    }
#else
#include "xaml/Microsoft.UI.Xaml.Controls/TextBox/TextBox.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TextBox/TextBoxBeforeTextChangingEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TextBox/TextBoxSelectionChangingEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TextBox/TextBoxTextChangingEventArgs.h"
#include "xaml/Microsoft.UI.Xaml.Controls/TextBox/TextChangedEventArgs.h"
#include "xaml/Microsoft.UI.Xaml/RoutedEventArgs/RoutedEventArgs.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    template<typename Args>
    using TextHandler = winrt::Windows::Foundation::TypedEventHandler<Controls::TextBox, Args>;

    bool TextBox::allow_text(hstring const& value)
    {
        auto args = make<TextBoxBeforeTextChangingEventArgs>(value);
        raise<TextHandler<Controls::TextBoxBeforeTextChangingEventArgs>>(
            L"Microsoft.UI.Xaml.Controls.TextBox.BeforeTextChanging", self().as<Controls::TextBox>(), args);
        if (!args.Cancel()) return true;
        // RichEdit restores its previous buffer and discards the undo stack on cancellation.
        ClearUndoRedoHistory();
        return false;
    }

    void TextBox::Text(hstring const& value)
    {
        apply({ value }, Action::Assign);
    }

    void TextBox::apply(State const& state, Action action)
    {
        auto old = Text();
        if (old == state.text)
        {
            if (action != Action::Assign) select(state.anchor, state.caret);
            return;
        }
        // BeforeTextChanging observes the old public value. A nested edit supersedes this one.
        if (!protectedInput && action != Action::Compose && (!allow_text(state.text) || Text() != old)) return;
        if ((action == Action::Undo && undo.empty()) || (action == Action::Redo && redo.empty())) return;
        edit = Edit{ action, state.anchor, state.caret };
        struct Reset { std::optional<Edit>& value; ~Reset() { value.reset(); } } reset{ edit };
        if (action == Action::Assign) SetValue(TextProperty(), box_value(state.text));
        else update(TextDescriptor, Source::Local, box_value(state.text));
    }

    void TextBox::replacing(Property const& key, Object const& old, Object const& next)
    {
        Control::replacing(key, old, next);
        if (&key == &MaxLengthDescriptor && unbox_value<int32_t>(next) < 0) throw hresult_invalid_argument();
        if (&key == &TextWrappingDescriptor && unbox_value<Xaml::TextWrapping>(next) == Xaml::TextWrapping::WrapWholeWords)
            throw hresult_invalid_argument();
        // Direct dependency-property and binding writes bypass the projected setter.
        if (&key == &TextDescriptor && !edit && !reverting)
            canceled = !allow_text(unbox_value_or<hstring>(next, hstring{}));
    }

    void TextBox::replaced(Property const& key, Object const& old, Object const& next)
    {
        ValidationBase::replaced(key, old, next);
        if (&key == &TextDescriptor || &key == &IsSpellCheckEnabledDescriptor || &key == &LanguageDescriptor ||
            &key == &InputScopeDescriptor || &key == &IsReadOnlyDescriptor)
            proofingValid = false;
        if (&key == &TextDescriptor)
        {
            if (reverting) return;
            if (std::exchange(canceled, false))
            {
                reverting = true;
                struct Reset { bool& value; ~Reset() { value = false; } } reset{ reverting };
                update(TextDescriptor, Source::Local, old);
                return;
            }
            auto operation = edit.value_or(Edit{ Action::Assign, 0, 0 });
            edit.reset();
            State previous{ unbox_value_or<hstring>(old, hstring{}), anchor, caret };
            switch (operation.action)
            {
            case Action::Compose:
                break;
            case Action::Assign:
                composition.reset();
                undo.clear();
                redo.clear();
                break;
            case Action::Replace:
                if (undo.size() == 100) undo.erase(undo.begin());
                undo.push_back(previous);
                redo.clear();
                break;
            case Action::Undo:
                undo.pop_back();
                redo.push_back(previous);
                break;
            case Action::Redo:
                redo.pop_back();
                undo.push_back(previous);
                break;
            }
            history_changed();
            refresh();
            if (!changing)
            {
                changing = true;
                struct Reset { bool& value; ~Reset() { value = false; } } reset{ changing };
                raise<TextHandler<Controls::TextBoxTextChangingEventArgs>>(
                    L"Microsoft.UI.Xaml.Controls.TextBox.TextChanging", self().as<Controls::TextBox>(),
                    make<TextBoxTextChangingEventArgs>(true));
            }
            queue_event<Controls::TextChangedEventHandler>(L"Microsoft.UI.Xaml.Controls.TextBox.TextChanged",
                self(), make<TextChangedEventArgs>(self()));
            if (auto current = peer.get())
            {
                current.RaiseAutomationEvent(Automation::Peers::AutomationEvents::TextPatternOnTextChanged);
                current.RaisePropertyChangedEvent(Automation::ValuePatternIdentifiers::ValueProperty(), old, next);
            }
            if (Text() == unbox_value_or<hstring>(next, hstring{}) && anchor == previous.anchor && caret == previous.caret)
                select(operation.anchor, operation.caret);
            if (Text() == unbox_value_or<hstring>(next, hstring{})) validate_input();
            return;
        }
        if (&key == &IsReadOnlyDescriptor)
        {
            if (auto current = peer.get())
                current.RaisePropertyChangedEvent(Automation::ValuePatternIdentifiers::IsReadOnlyProperty(), old, next);
            if (IsReadOnly()) end_composition();
        }
        if (&key == &InputScopeDescriptor && inputWindow) input_scope();
        if (&key == &TextAlignmentDescriptor)
            update(HorizontalTextAlignmentDescriptor, Source::Local, next);
        else if (&key == &HorizontalTextAlignmentDescriptor)
            update(TextAlignmentDescriptor, Source::Local, next);
        if (&key != &CanUndoDescriptor && &key != &CanRedoDescriptor && &key != &CanPasteClipboardContentDescriptor)
            refresh();
    }

    hstring TextBox::SelectedText()
    {
        auto text = Text();
        auto start = std::min(uint32_t(SelectionStart()), text.size());
        return hstring(std::wstring_view(text).substr(start, SelectionLength()));
    }

    void TextBox::SelectedText(hstring const& value)
    {
        replace(SelectionStart(), SelectionLength(), value, false);
    }

    void TextBox::Select(int32_t start, int32_t length)
    {
        if (start < 0 || length < 0) throw hresult_invalid_argument();
        auto count = int32_t(Text().size());
        start = std::min(start, count);
        select(start, start + std::min(length, count - start));
    }

    void TextBox::select(int32_t first, int32_t last)
    {
        auto size = int32_t(Text().size());
        first = std::clamp(first, 0, size);
        last = std::clamp(last, 0, size);
        if (first == anchor && last == caret) return;
        if (auto rich = richInput; rich && !rich->select(first, last)) return;
        if (!selecting)
        {
            auto args = make<TextBoxSelectionChangingEventArgs>(std::min(first, last), std::abs(last - first));
            selecting = true;
            struct Reset { bool& value; ~Reset() { value = false; } } reset{ selecting };
            raise<TextHandler<Controls::TextBoxSelectionChangingEventArgs>>(
                L"Microsoft.UI.Xaml.Controls.TextBox.SelectionChanging", self().as<Controls::TextBox>(), args);
            size = int32_t(Text().size());
            if (args.Cancel() && std::max(anchor, caret) <= size) return;
        }
        anchor = std::min(first, size);
        caret = std::min(last, size);
        proofingValid = false;
        reveal = true;
        refresh_selection();
        auto args = make_self<Xaml::implementation::RoutedEventArgs>();
        args->original.set(self());
        queue_event<Xaml::RoutedEventHandler>(L"Microsoft.UI.Xaml.Controls.TextBox.SelectionChanged",
            self(), args.as<Xaml::RoutedEventArgs>());
        if (auto current = peer.get())
            current.RaiseAutomationEvent(Automation::Peers::AutomationEvents::TextPatternOnTextSelectionChanged);
    }

    void TextBox::replace(int32_t start, int32_t length, std::wstring_view value, bool user)
    {
        if (user && (IsReadOnly() || !IsEnabled())) return;
        if (auto sink = protectedInput)
        {
            sink->replace(start, length, value);
            return;
        }
        std::wstring text{ Text() };
        start = std::min(start, int32_t(text.size()));
        length = std::min(length, int32_t(text.size()) - start);
        if (user && !AcceptsReturn())
        {
            if (value.find_first_of(L"\r\n") == 0) return;
            value = value.substr(0, value.find_first_of(L"\r\n"));
        }
        std::wstring insertion(value);
        if (user && !insertion.empty() && CharacterCasing() != Controls::CharacterCasing::Normal)
        {
            auto flags = CharacterCasing() == Controls::CharacterCasing::Lower ? LCMAP_LOWERCASE : LCMAP_UPPERCASE;
            int count = LCMapStringEx(LOCALE_NAME_USER_DEFAULT, flags, value.data(), int(value.size()), nullptr, 0, nullptr, nullptr, 0);
            if (count > 0)
            {
                insertion.resize(count);
                check_bool(LCMapStringEx(LOCALE_NAME_USER_DEFAULT, flags, value.data(), int(value.size()),
                    insertion.data(), count, nullptr, nullptr, 0));
            }
        }
        if (user && MaxLength() > 0)
        {
            auto room = std::max(0, MaxLength() - (int32_t(text.size()) - length));
            if (insertion.size() > size_t(room))
            {
                insertion.resize(room);
                if (!insertion.empty() && IS_HIGH_SURROGATE(insertion.back())) insertion.pop_back();
                if (insertion.empty()) return;
            }
        }
        if (auto rich = richInput)
        {
            rich->replace(start, length, insertion);
            return;
        }
        text.replace(start, length, insertion);
        auto end = start + int32_t(insertion.size());
        apply({ hstring(text), user ? end : start, end }, Action::Replace);
    }

    void TextBox::history_changed()
    {
        update(CanUndoDescriptor, Source::Inherited, box_value(!undo.empty()));
        update(CanRedoDescriptor, Source::Inherited, box_value(!redo.empty()));
    }

    void TextBox::ClearUndoRedoHistory()
    {
        tracking.check_thread();
        undo.clear();
        redo.clear();
        history_changed();
    }

    void TextBox::Undo()
    {
        if (!IsReadOnly() && !undo.empty()) apply(State(undo.back()), Action::Undo);
    }

    void TextBox::Redo()
    {
        if (!IsReadOnly() && !redo.empty()) apply(State(redo.back()), Action::Redo);
    }

    Xaml::TextWrapping TextBox::DefaultTextWrapping() { return Xaml::TextWrapping::NoWrap; }

    Xaml::TextAlignment TextBox::DefaultTextAlignment() { return Xaml::TextAlignment::Left; }

    Xaml::TextAlignment TextBox::DefaultHorizontalTextAlignment() { return Xaml::TextAlignment::Left; }

    Xaml::TextReadingOrder TextBox::DefaultTextReadingOrder() { return Xaml::TextReadingOrder::DetectFromContent; }

    bool TextBox::DefaultIsSpellCheckEnabled() { return true; }

    bool TextBox::DefaultIsTextPredictionEnabled() { return true; }

    bool TextBox::DefaultIsColorFontEnabled() { return true; }

    int32_t TextBox::SelectionStart() { tracking.check_thread(); return std::min(anchor, caret); }

    int32_t TextBox::SelectionLength() { tracking.check_thread(); return std::abs(caret - anchor); }

    void TextBox::SelectionStart(int32_t value) { Select(value, SelectionLength()); }

    void TextBox::SelectionLength(int32_t value) { Select(SelectionStart(), value); }

    void TextBox::SelectAll() { Select(0, int32_t(Text().size())); }

    void TextBox::OnPointerCanceled(PointerArgs const& args) { OnPointerCaptureLost(args); }

    int32_t TextBox::insertion_point() const { return caret; }

    void TextBox::refresh_rich_text() { if (richInput) { richInput->dirty = true; refresh(); } }
}
#endif
