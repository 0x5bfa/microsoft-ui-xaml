// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "Runtime.h"
#include "runtime/Microsoft.UI.Xaml/Resources/Strings.h"
#include "runtime/Microsoft.UI.Xaml.Controls/AutoSuggestBox/AutoSuggestBox.mux.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TextBox/TextEntry.h"
#include "runtime/Microsoft.UI.Xaml.Controls/TextBox/TextBox.mux.h"
#include "Controls.Primitives.AutoSuggestBoxHelper.mux.g.h"

namespace winrt::Microsoft::UI::Xaml::Controls::implementation
{
    AutoSuggestBox::Visual AutoSuggestBox::default_content()
    {
        Controls::Grid face;
        Controls::StackPanel root;
        get_self<Xaml::implementation::FrameworkElement>(root.as<Element>())->scopeRoot = true;
        root.Children().Append(face);
        Controls::TextBox input;
        input.Name(L"TextBox");
        face.Children().Append(input);
        Controls::Button button;
        button.Name(L"QueryButton");
        button.IsTabStop(false);
        button.Width(32);
        button.HorizontalAlignment(Xaml::HorizontalAlignment::Right);
        if (Automation::AutomationProperties::GetName(button).empty())
            Automation::AutomationProperties::SetName(button, mux::runtime::localized_string(5331, L"Search"));
        face.Children().Append(button);
        return root;
    }

    void AutoSuggestBox::detach()
    {
        show(false);
        if (timer) timer.Stop();
        generation.reset();
        pending.set(nullptr);
        if (auto input = editor.get())
        {
            input.TextChanged(changedToken);
            input.PreviewKeyDown(keyToken);
            input.Loaded(loadedToken);
            input.CandidateWindowBoundsChanged(candidateToken);
            input.Header(nullptr);
            input.Description(nullptr);
        }
        if (auto button = query.get())
        {
            button.Click(buttonToken);
            button.Content(nullptr);
        }
        if (auto target = list.get())
        {
            target.SelectionChanged(selectionToken);
            target.PreviewKeyDown(listKeyToken);
            if (auto view = target.try_as<Controls::ListViewBase>()) view.ItemClick(clickToken);
            else target.PointerReleased(clickToken);
            target.ItemsSource(nullptr);
        }
        if (auto part = popup.get()) part.Closed(closedToken);
        else if (auto drop = flyout.get()) drop.Closed(closedToken);
        list.set(nullptr);
        flyout.set(nullptr);
        frame = {};
        popup = {};
        editor = {};
        query = {};
    }

    void AutoSuggestBox::OnApplyTemplate()
    {
        detach();
        auto input = GetTemplateChild(L"TextBox").try_as<Controls::TextBox>();
        editor = input;
        if (!input) return;
        auto weak = get_weak();
        auto key = [weak](auto const&, KeyArgs const& args)
        {
            if (auto owner = weak.get()) owner->OnKeyDown(args);
        };
        keyToken = input.PreviewKeyDown(key);
        loadedToken = input.Loaded([weak](auto const&, auto const&)
        {
            if (auto owner = weak.get()) owner->query_button();
        });
        candidateToken = input.CandidateWindowBoundsChanged([weak](auto const&, auto const& args)
        {
            if (auto owner = weak.get())
            {
                owner->candidate = args.Bounds();
                owner->visibility();
            }
        });
        changedToken = input.TextChanged([weak](auto const&, auto const&)
        {
            if (auto owner = weak.get()) owner->editor_changed();
        });
        lastText = input.Text();
        typed = Text();
        popup = GetTemplateChild(L"SuggestionsPopup").try_as<Primitives::Popup>();
        frame = GetTemplateChild(L"SuggestionsContainer").try_as<Controls::Border>();
        auto target = GetTemplateChild(L"SuggestionsList").try_as<List>();
        if (!target)
        {
            target = Controls::ListView{};
            target.Name(L"SuggestionsList");
        }
        list.set(target);
        target.IsTabStop(false);
        selectionToken = target.SelectionChanged([weak](auto const&, auto const&)
        {
            if (auto owner = weak.get()) owner->choose();
        });
        listKeyToken = target.PreviewKeyDown(key);
        if (auto view = target.try_as<Controls::ListViewBase>())
        {
            view.IsItemClickEnabled(true);
            clickToken = view.ItemClick([weak](auto const&, Controls::ItemClickEventArgs const& args)
            {
                if (auto owner = weak.get()) owner->clicked(args.ClickedItem());
            });
        }
        else
        {
            // SelectorItem handles the pointer release itself. Listen after its class handler.
            clickToken = node(target).AddEvent<Input::PointerEventHandler>(L"Microsoft.UI.Xaml.UIElement.PointerReleased",
                [weak](auto const&, Input::PointerRoutedEventArgs const& args)
                {
                    auto owner = weak.get();
                    if (!owner) return;
                    auto listPart = owner->suggestions();
                    for (auto row = args.OriginalSource().try_as<Visual>(); row && row != listPart; row = node(row).visual_parent())
                    {
                        auto index = listPart.IndexFromContainer(row);
                        if (index >= 0 && index == listPart.SelectedIndex())
                        {
                            owner->clicked(listPart.SelectedItem());
                            break;
                        }
                    }
                }, true);
        }
        auto closed = [weak](auto const&, auto const&)
        {
            if (auto owner = weak.get(); owner && owner->showing)
            {
                owner->showing = false;
                owner->IsSuggestionListOpen(false);
            }
        };
        if (auto part = popup.get())
        {
            part.IsLightDismissEnabled(true);
            part.LightDismissOverlayMode(LightDismissOverlayMode());
            if (!part.Child()) part.Child(target);
            closedToken = part.Closed(closed);
        }
        else
        {
            Controls::Border container;
            container.Name(L"SuggestionsContainer");
            container.Child(target);
            if (auto themed = resource(L"AutoSuggestBoxSuggestionsListBackground"))
                container.Background(themed->try_as<Media::Brush>());
            frame = container;
            Controls::Flyout drop;
            drop.Content(container);
            drop.LightDismissOverlayMode(LightDismissOverlayMode());
            closedToken = drop.Closed(closed);
            flyout.set(drop);
        }
        sync_list();
        sync_editor();
        edit(Text(), Reason::ProgrammaticChange);
        if (IsSuggestionListOpen()) show(true);
    }

    void AutoSuggestBox::query_button()
    {
        auto button = GetTemplateChild(L"QueryButton").try_as<Controls::Button>();
        if (!button)
            if (auto input = editor.get())
                button = get_self<TextBox>(input)->GetTemplateChild(L"QueryButton").try_as<Controls::Button>();
        if (button != query.get())
        {
            if (auto old = query.get()) { old.Click(buttonToken); old.Content(nullptr); }
            query = button;
            if (button) buttonToken = button.Click([weak = get_weak()](auto const&, auto const&)
            {
                if (auto owner = weak.get()) owner->submit(nullptr);
            });
        }
        if (button)
        {
            if (button.Content() != QueryIcon()) button.Content(QueryIcon());
            button.Visibility(QueryIcon() ? Xaml::Visibility::Visible : Xaml::Visibility::Collapsed);
            if (auto input = editor.get(); input && !Template()) input.Margin({ 0, 0, QueryIcon() ? 32. : 0., 0 });
        }
    }

    void AutoSuggestBox::sync_editor()
    {
        if (auto input = editor.get())
        {
            text_entry::editor_style(*this, input);
            if (input.Style() != TextBoxStyle()) input.Style(TextBoxStyle());
            input.Header(Header());
            input.Description(Description());
            input.PlaceholderText(PlaceholderText());
            input.DesiredCandidateWindowAlignment(Controls::CandidateWindowAlignment::BottomEdge);
#ifdef MUX_PRERELEASE
            input.HeaderPlacement(HeaderPlacement());
#endif
            query_button();
            corners();
        }
    }

    void AutoSuggestBox::sync_list()
    {
        if (auto target = list.get())
        {
            text_entry::Guard guard(ignoreSelection);
            target.DisplayMemberPath(DisplayMemberPath());
            target.ItemTemplate(ItemTemplate());
            target.ItemTemplateSelector(ItemTemplateSelector());
            target.ItemContainerStyle(ItemContainerStyle());
            target.ItemContainerStyleSelector(ItemContainerStyleSelector());
            if (ItemsPanel() || !Template()) target.ItemsPanel(ItemsPanel());
            if (target.ItemsSource() != Items()) target.ItemsSource(Items());
        }
    }

    void AutoSuggestBox::show(bool open)
    {
        if (!editor.get() || showing == open) return;
        if (open && (!XamlRoot() || !IsEnabled())) return;
        text_entry::Guard guard(suppressOpen);
        showing = open;
        if (open)
        {
            if (auto input = editor.get(); input.FocusState() == Xaml::FocusState::Unfocused)
                input.Focus(Xaml::FocusState::Programmatic);
            position();
        }
        if (auto part = popup.get()) part.IsOpen(open);
        else if (auto drop = flyout.get())
        {
            if (open) drop.ShowAt(element());
            else drop.Hide();
        }
        corners();
    }

    void AutoSuggestBox::visibility()
    {
        auto input = editor.get();
        if (!input || suppressOpen) return;
        bool open = (input.FocusState() != Xaml::FocusState::Unfocused || showing) &&
            Items().Size() > 0 && position() > 0;
        if (IsSuggestionListOpen() != open) IsSuggestionListOpen(open);
    }

    double AutoSuggestBox::position()
    {
        auto target = list.get();
        if (!target || arranging) return 0;
        text_entry::Guard guard(arranging);
        auto bounds = absolute();
        auto root = XamlRoot();
        auto height = root ? root.Size().Height : INFINITY;
        double aboveSpace = std::max(0.f, bounds.Y);
        double belowSpace = std::max(0.f, height - bounds.Y - bounds.Height);
        double offset = 0;
        if (candidate.Height > 0 && candidate.X < bounds.X + bounds.Width && candidate.X + candidate.Width > bounds.X)
        {
            if (candidate.Y >= bounds.Y)
            {
                offset = std::max(0.f, candidate.Y + candidate.Height - bounds.Y - bounds.Height);
                belowSpace = std::max(0., belowSpace - offset);
            }
            else aboveSpace = std::min(aboveSpace, std::max(0., double(candidate.Y)));
        }
        above = AutoMaximizeSuggestionArea() && belowSpace < 178 && aboveSpace > belowSpace;
        auto space = above ? aboveSpace : belowSpace;
        double maximum = MaxSuggestionListHeight() < 0 ? space : std::min(space, MaxSuggestionListHeight());
        target.MaxHeight(maximum);
        if (bounds.Width > 0) target.Width(bounds.Width);
        if (auto part = popup.get())
            part.VerticalOffset(above ? -std::min<double>(maximum, target.ActualHeight()) : bounds.Height + offset);
        if (auto drop = flyout.get())
            drop.Placement(above ? Primitives::FlyoutPlacementMode::TopEdgeAlignedLeft :
                Primitives::FlyoutPlacementMode::BottomEdgeAlignedLeft);
        corners();
        return maximum;
    }

    void AutoSuggestBox::corners()
    {
        using Helper = Primitives::implementation::AutoSuggestBoxHelper;
        if (!Helper::GetKeepInteriorCornersSquare(self().as<Controls::AutoSuggestBox>())) return;
        auto text = CornerRadius(), overlay = text;
        if (auto value = resource(L"OverlayCornerRadius")) overlay = value->try_as<Xaml::CornerRadius>().value_or(text);
        if (showing)
        {
            auto& top = above ? overlay : text;
            auto& bottom = above ? text : overlay;
            top.BottomLeft = top.BottomRight = bottom.TopLeft = bottom.TopRight = 0;
        }
        if (auto input = editor.get()) input.CornerRadius(text);
        if (auto border = frame.get()) border.CornerRadius(overlay);
    }

    AutoSuggestBox::Size AutoSuggestBox::ArrangeOverride(Size const& size)
    {
        auto result = ItemsControl::ArrangeOverride(size);
        if (showing) position();
        else if (IsSuggestionListOpen()) show(true);
        return result;
    }

    void AutoSuggestBox::changing_root(bool live)
    {
        if (!live)
        {
            IsSuggestionListOpen(false);
            if (timer) timer.Stop();
            pending.set(nullptr);
            generation.reset();
        }
        ItemsControl::changing_root(live);
    }
}
