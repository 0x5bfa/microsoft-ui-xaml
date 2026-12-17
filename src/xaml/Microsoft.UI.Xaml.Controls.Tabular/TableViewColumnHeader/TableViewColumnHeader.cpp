// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#if defined(WINUI_XAML_TABLEPEERS)
    TableViewColumnHeader::Peer TableViewColumnHeader::OnCreateAutomationPeer()
    {
        return Tabular::TableViewColumnHeaderAutomationPeer(self().as<Tabular::TableViewColumnHeader>());
    }
#elif defined(WINUI_XAML_TABLEREORDER)
    void TableViewColumnHeader::OnPointerPressed(PointerArgs const& args)
    {
        suppressTap = false;
        auto value = Column();
        auto owner = value ? get_self<TableViewColumn>(value)->table.get() : nullptr;
        if (!owner || pointer || !owner.CanUserReorderColumns() || !CapturePointer(args.Pointer())) return;
        pointer = args.Pointer().PointerId();
        origin = args.GetCurrentPoint(nullptr).Position().X;
    }

    void TableViewColumnHeader::OnPointerMoved(PointerArgs const& args)
    {
        if (!pointer || pointer != args.Pointer().PointerId()) return;
        auto value = Column();
        auto owner = value ? get_self<TableViewColumn>(value)->table.get() : nullptr;
        if (!owner) return;
        auto table = get_self<TableView>(owner);
        double delta = args.GetCurrentPoint(nullptr).Position().X - origin;
        if (!suppressTap && (std::abs(delta) < 4 || !table->begin_reorder(value))) return;
        suppressTap = true;
        if (table->dragged.get() == value) table->reorder(delta, false);
        args.Handled(true);
    }

    void TableViewColumnHeader::finish(PointerArgs const& args, bool commit)
    {
        if (!pointer || pointer != args.Pointer().PointerId()) return;
        pointer = 0;
        auto value = Column();
        auto owner = value ? get_self<TableViewColumn>(value)->table.get() : nullptr;
        double delta = commit ? args.GetCurrentPoint(nullptr).Position().X - origin : 0;
        ReleasePointerCaptures();
        if (!suppressTap || !owner) return;
        auto table = get_self<TableView>(owner);
        if (table->dragged.get() != value) return;
        args.Handled(true);
        if (commit) table->reorder(delta, true);
        else table->cancel_reorder();
    }
#else
#include "Controls.Tabular.TableViewColumnHeader.factory.g.inl"

namespace winrt::Microsoft::UI::Xaml::Controls::Tabular::implementation
{
    void TableViewColumnHeader::OnPointerReleased(PointerArgs const& args) { finish(args, true); }

    void TableViewColumnHeader::OnPointerCanceled(PointerArgs const& args) { finish(args, false); }

    void TableViewColumnHeader::OnPointerCaptureLost(PointerArgs const& args) { finish(args, false); }

    Tabular::TableViewColumn TableViewColumnHeader::Column() { return column.get(); }
}
#endif
