module;

#include <karm/macros>

export module Vaev.Engine:layout.table;

import Karm.Logger;
import Karm.Math;

import :dom.element;
import :dom.names;
import :layout.layout;
import :layout.positioned;
import :layout.values;
import :style.values;

namespace Vaev::Layout {

Opt<Str> _retrieveDomAttr(Box const& box, Dom::QualifiedName const& attr) {
    auto origin = try$(box.origin);
    if (auto el = origin.is<Gc::Ref<Dom::Element>>()) {
        return (*el)->getAttribute(attr);
    }
    return NONE;
}

// https://html.spec.whatwg.org/multipage/tables.html#the-col-element
Opt<u16> retrieveSpanFromDom(Box const& box) {
    auto attr = try$(_retrieveDomAttr(box, Html::SPAN_ATTR));
    auto value = try$(Io::atoi(attr));
    return Some(clamp(value, 1, 1000));
}

// https://html.spec.whatwg.org/multipage/tables.html#attributes-common-to-td-and-th-elements
Opt<u16> retrieveColSpanFromDom(Box const& box) {
    auto attr = try$(_retrieveDomAttr(box, Html::COLSPAN_ATTR));
    auto value = try$(Io::atoi(attr));
    return Some(clamp(value, 1, 1000));
}

// https://html.spec.whatwg.org/multipage/tables.html#attributes-common-to-td-and-th-elements
Opt<u16> retrieveRowSpanFromDom(Box const& box) {
    auto attr = try$(_retrieveDomAttr(box, Html::ROWSPAN_ATTR));
    auto value = try$(Io::atoi(attr));
    return Some(clamp(value, 0, 65534));
}

void advanceUntil(MutCursor<Box>& cursor, auto pred) {
    while (not cursor.ended() and not pred(cursor->style->display))
        cursor.next();
}

enum struct BorderEdge {
    TOP,
    START,
    BOTTOM,
    END,
};

UsedBorder resolve(Box const& box, BorderEdge const edge) {
    Style::Border const& border = [&] -> Style::Border const& {
        switch (edge) {
        case BorderEdge::TOP:
            return box.style->borders->top;
        case BorderEdge::START:
            return box.style->borders->start;
        case BorderEdge::BOTTOM:
            return box.style->borders->bottom;
        case BorderEdge::END:
            return box.style->borders->end;
        }
    }();

    return UsedBorder{
        border.style == Gfx::BorderStyle::NONE
            ? 0_au
            : Layout::resolve(border.width),
        border.style,
        Style::resolve(border.color, box.style->color),
    };
}

struct TableCell {
    Math::Vec2u anchorIdx = {};
    MutCursor<Box> box = nullptr;
    Au usedHeight = {};
    u16 rowSpan = 1;
    u16 colSpan = 1;

    static TableCell const EMPTY;

    bool operator==(TableCell const& c) const {
        return box == c.box and anchorIdx == c.anchorIdx;
    }

    bool isOccupied() const {
        return box != nullptr;
    }
};

struct TableAxis {
    usize start, end;
    Box& el;
};

struct TableGroup {
    usize start, end;
    Box& el;
};

struct TableGrid {
    Vec<Vec<TableCell>> rows;
    Math::Vec2u size = {0, 0};

    void increaseWidth(usize span = 1) {
        for (usize y = 0; y < rows.len(); ++y) {
            usize oldWidth = rows[y].len();
            for (usize i = 0; i < span; ++i)
                rows[y].pushBack({.anchorIdx = {oldWidth + i, y}, .box = nullptr});
        }
        size.x += span;
    }

    void increaseHeight(usize span = 1) {
        for (usize i = 0; i < span; ++i) {
            usize y = rows.len();
            Vec<TableCell> newRow;
            newRow.ensure(size.x);
            for (usize x = 0; x < size.x; ++x)
                newRow.pushBack({.anchorIdx = {x, y}, .box = nullptr});
            rows.pushBack(std::move(newRow));
        }
        size.y += span;
    }

    TableCell& at(usize x, usize y) {
        if (x >= size.x or y >= size.y)
            panic("bad coordinates for table slot");

        return rows[y][x];
    }

    TableCell const& at(usize x, usize y) const {
        if (x >= size.x or y >= size.y)
            panic("bad coordinates for table slot");

        return rows[y][x];
    }
};

template <typename T>
struct PrefixSum {
    Vec<Au> pref = {};

    PrefixSum(Vec<Au> v = {}) : pref(v) {
        for (usize i = 1; i < pref.len(); ++i)
            pref[i] = pref[i - 1] + pref[i];
    }

    T query(isize l, isize r) {
        if (r < l)
            return T{};
        if (l == 0)
            return pref[r];
        return pref[r] - pref[l - 1];
    }
};

export struct TableFormatingContext : FormatingContext {
    TableGrid grid;

    Vec<TableAxis> cols;
    Vec<TableAxis> rows;
    Vec<TableGroup> rowGroups;
    Vec<TableGroup> colGroups;

    // MARK: Table Forming Algorithm ----------------------------------------------------------------------------

    Math::Vec2u current;

    struct DownwardsGrowingCell {
        Math::Vec2u cellIdx;
        usize xpos, width;
    };

    Vec<DownwardsGrowingCell> downwardsGrowingCells;
    Vec<usize> pendingTfoots;

    // TODO: amount of footers and headers
    // footers will be the last rows of the grid; same for headers?
    usize numOfHeaderRows = 0;
    usize numOfFooterRows = 0;

    // https://html.spec.whatwg.org/multipage/tables.html#algorithm-for-growing-downward-growing-cells
    void growDownwardGrowingCells() {
        for (auto& [cellIdx, cellx, width] : downwardsGrowingCells) {
            for (usize x = cellx; x < cellx + width; x++)
                grid.at(x, current.y) = grid.at(cellIdx.x, cellIdx.y);
        }
    }

    // https://html.spec.whatwg.org/multipage/tables.html#algorithm-for-processing-rows
    void processRows(Box& tableRowElement) {
        auto tableRowChildren = tableRowElement.children();
        MutCursor<Box> tableRowCursor{tableRowChildren};

        if (grid.size.y == current.y)
            grid.increaseHeight();

        current.x = 0;

        growDownwardGrowingCells();

        advanceUntil(tableRowCursor, [](Style::Display d) {
            return d == Style::Display::TABLE_CELL;
        });

        while (not tableRowCursor.ended()) {
            while (current.x < grid.size.x and grid.at(current.x, current.y).isOccupied())
                current.x++;

            if (current.x == grid.size.x)
                grid.increaseWidth();

            u16 rowSpan = retrieveRowSpanFromDom(*tableRowCursor).unwrapOr(1);
            u16 colSpan = retrieveColSpanFromDom(*tableRowCursor).unwrapOr(1);

            bool cellGrowsDownward;
            if (rowSpan == 0 and true /* TODO: and the table element's node document is not set to quirks mode, */) {
                cellGrowsDownward = true;
                rowSpan = 1;
            } else
                cellGrowsDownward = false;

            if (grid.size.x < current.x + colSpan) {
                grid.increaseWidth(current.x + colSpan - grid.size.x);
            }

            if (grid.size.y < current.y + rowSpan) {
                grid.increaseHeight(current.y + rowSpan - grid.size.y);
            }

            {
                auto cell = TableCell{
                    .anchorIdx = current,
                    .box = tableRowCursor,
                    .rowSpan = rowSpan,
                    .colSpan = colSpan,
                };

                for (usize x = current.x; x < current.x + colSpan; ++x) {
                    for (usize y = current.y; y < current.y + rowSpan; ++y) {
                        grid.at(x, y) = cell;
                    }
                }

                if (cellGrowsDownward) {
                    downwardsGrowingCells.pushBack({
                        .cellIdx = current,
                        .xpos = current.x,
                        .width = colSpan,
                    });
                }
            }

            current.x += colSpan;

            tableRowCursor.next();
            advanceUntil(tableRowCursor, [](Style::Display d) {
                return d == Style::Display::TABLE_CELL;
            });
        }
        current.y++;
    }

    // https://html.spec.whatwg.org/multipage/tables.html#algorithm-for-ending-a-row-group
    void endRowGroup() {
        while (current.y < grid.size.y) {
            growDownwardGrowingCells();
            current.y++;
            downwardsGrowingCells.clear();
        }
    }

    // https://html.spec.whatwg.org/multipage/tables.html#algorithm-for-processing-row-groups
    void processRowGroup(Box& rowGroupElement) {
        auto rowGroupChildren = rowGroupElement.children();
        MutCursor<Box> rowGroupCursor{rowGroupChildren};

        usize ystartRowGroup = grid.size.y;

        advanceUntil(rowGroupCursor, [](Style::Display d) {
            return d == Style::Display::TABLE_ROW;
        });

        while (not rowGroupCursor.ended()) {
            usize ystartRow = grid.size.y;
            processRows(*rowGroupCursor);
            rows.pushBack({.start = ystartRow, .end = grid.size.y - 1, .el = *rowGroupCursor});

            rowGroupCursor.next();
            advanceUntil(rowGroupCursor, [](Style::Display d) {
                return d == Style::Display::TABLE_ROW;
            });
        }

        if (grid.size.y > ystartRowGroup) {
            rowGroups.pushBack({.start = ystartRowGroup, .end = grid.size.y - 1, .el = rowGroupElement});
        }

        endRowGroup();
    }

    Opt<usize> findFirstHeader(Box& box) {
        auto tableBoxChildren = box.children();
        MutCursor<Box> tableBoxCursor{tableBoxChildren};

        advanceUntil(tableBoxCursor, [](Style::Display d) {
            return d == Style::Display::TABLE_HEADER_GROUP;
        });

        if (tableBoxCursor.ended())
            return NONE;

        return Some(tableBoxCursor - tableBoxChildren.begin());
    }

    // https://html.spec.whatwg.org/multipage/tables.html#forming-a-table
    void buildHTMLTable(Box& box) {
        auto indexOfHeaderGroup = findFirstHeader(box);

        auto tableBoxChildren = box.children();
        MutCursor<Box> tableBoxCursor{tableBoxChildren};

        if (tableBoxCursor.ended())
            return;

        advanceUntil(tableBoxCursor, [](Style::Display d) {
            return d.isHeadBodyFootRowOrColGroup();
        });

        if (tableBoxCursor.ended())
            return;

        // MARK: Columns groups
        while (not tableBoxCursor.ended() and tableBoxCursor->style->display == Style::Display::TABLE_COLUMN_GROUP) {
            auto columnGroupChildren = tableBoxCursor->children();
            MutCursor<Box> columnGroupCursor = {columnGroupChildren};

            advanceUntil(columnGroupCursor, [](Style::Display d) {
                return d == Style::Display::TABLE_COLUMN;
            });

            if (not columnGroupCursor.ended()) {
                usize startColRange = grid.size.x;

                // MARK: Columns
                while (not columnGroupCursor.ended()) {
                    auto span = retrieveSpanFromDom(*columnGroupCursor).unwrapOr(1);
                    grid.increaseWidth(span);

                    cols.pushBack({.start = grid.size.x - span, .end = grid.size.x - 1, .el = *columnGroupCursor});

                    columnGroupCursor.next();
                    advanceUntil(columnGroupCursor, [](Style::Display d) {
                        return d == Style::Display::TABLE_COLUMN;
                    });
                }

                colGroups.pushBack({.start = startColRange, .end = grid.size.x - 1, .el = *tableBoxCursor});
            } else {
                auto span = retrieveSpanFromDom(*tableBoxCursor).unwrapOr(1);
                grid.increaseWidth(span);

                colGroups.pushBack({.start = grid.size.x - span + 1, .end = grid.size.x - 1, .el = *tableBoxCursor});
            }

            tableBoxCursor.next();
            advanceUntil(tableBoxCursor, [](Style::Display d) {
                return d.isHeadBodyFootRowOrColGroup();
            });
        }

        current.y = 0;

        // MARK: Rows

        if (indexOfHeaderGroup) {
            processRowGroup(box.children()[indexOfHeaderGroup.expect()]);
            numOfHeaderRows = grid.size.y;
        }

        while (true) {
            advanceUntil(tableBoxCursor, [](Style::Display d) {
                return d.isHeadBodyFootOrRow();
            });

            if (tableBoxCursor.ended())
                break;

            if (tableBoxCursor->style->display == Style::Display::TABLE_ROW) {
                processRows(*tableBoxCursor);
                tableBoxCursor.next();
                continue;
            }

            endRowGroup();

            if (tableBoxCursor->style->display == Style::Display::TABLE_FOOTER_GROUP) {
                pendingTfoots.pushBack(tableBoxCursor - tableBoxChildren.begin());
                tableBoxCursor.next();
                continue;
            }

            // The current element is either a thead or a tbody.
            if (tableBoxCursor->style->display != Style::Display::TABLE_HEADER_GROUP and
                tableBoxCursor->style->display != Style::Display::TABLE_ROW_GROUP) {
                // FIXME: Prod code should not fail, but ok for current dev scenario
                panic("current element should be thead or tbody");
            }

            if (indexOfHeaderGroup == (usize)(tableBoxCursor - tableBoxChildren.begin())) {
                // table header was already processed in the beggining of the Rows section of the algorithm
                tableBoxCursor.next();
                continue;
            }

            processRowGroup(*tableBoxCursor);

            tableBoxCursor.next();
        }

        usize ystartFooterRows = grid.size.y;
        for (auto tfootIdx : pendingTfoots) {
            processRowGroup(tableBoxChildren[tfootIdx]);
        }
        numOfFooterRows = grid.size.y - ystartFooterRows;
    }

    struct AxisAndGroupsIdxs {
        Opt<usize> groupIdx = NONE;
        Opt<usize> axisIdx = NONE;

        static Vec<AxisAndGroupsIdxs> build(Vec<TableAxis> const& axes, Vec<TableGroup> const& groups, usize len) {
            Vec<AxisAndGroupsIdxs> helper{Buf<AxisAndGroupsIdxs>::init(len)};
            for (usize groupIdx = 0; groupIdx < groups.len(); groupIdx++) {
                for (usize i = groups[groupIdx].start; i <= groups[groupIdx].end; ++i)
                    helper[i].groupIdx = Some(groupIdx);
            }
            for (usize axisIdx = 0; axisIdx < axes.len(); axisIdx++) {
                for (usize i = axes[axisIdx].start; i <= axes[axisIdx].end; ++i)
                    helper[i].axisIdx = Some(axisIdx);
            }
            return helper;
        }
    };

    // MARK: Border Collapse ----------------------------------------------------------------------------

    constexpr static Array<Gfx::BorderStyle, 9> ORDERED_STYLES = {
        Gfx::BorderStyle::DOUBLE,
        Gfx::BorderStyle::SOLID,
        Gfx::BorderStyle::DASHED,
        Gfx::BorderStyle::DOTTED,
        Gfx::BorderStyle::RIDGE,
        Gfx::BorderStyle::OUTSET,
        Gfx::BorderStyle::GROOVE,
        Gfx::BorderStyle::INSET,
        Gfx::BorderStyle::NONE,
    };

    // https://www.w3.org/TR/css-tables-3/#border-style-harmonization-algorithm
    UsedBorder harmonizeConflictingBorders(Vec<UsedBorder> const& borders) {
        UsedBorder currentlyWinningBorderProperties{
            0_au,
            Gfx::BorderStyle::NONE,
            Gfx::BLACK,
        };

        // https://www.w3.org/TR/css-tables-3/#border-specificity
        for (auto const& candidate : borders) {
            // 1… has the value "hidden" as border-style, if only one does
            auto const bestIsHidden = currentlyWinningBorderProperties.style == Gfx::BorderStyle::HIDDEN;
            auto const candidateIsHidden = candidate.style == Gfx::BorderStyle::HIDDEN;

            if (bestIsHidden ^ candidateIsHidden) {
                if (candidateIsHidden)
                    currentlyWinningBorderProperties = candidate;
                continue;
            }

            // 2 … has the biggest border-width, once converted into css pixels
            if (currentlyWinningBorderProperties.width > candidate.width) {
                continue;
            }

            if (candidate.width > currentlyWinningBorderProperties.width) {
                currentlyWinningBorderProperties = candidate;
                continue;
            }

            // 3 … has the border-style which comes first in the following list:
            if (
                indexOf(ORDERED_STYLES, candidate.style) <
                indexOf(ORDERED_STYLES, currentlyWinningBorderProperties.style)
            ) {
                continue;
            }

            // If the currently winning border style comes first in the list, it is kept as the winner.
            // If same specificty, the current best is kept as the winner.
            // Do nothing.
        }

        return currentlyWinningBorderProperties;
    }

    void addAxisAndGroupBorder(
        Vec<UsedBorder>& borders,
        AxisAndGroupsIdxs const& axisAndGroupsIdxs,
        BorderEdge edge,
        Vec<TableAxis> const& axis,
        Vec<TableGroup> const& groups
    ) {
        if (axisAndGroupsIdxs.axisIdx) {
            borders.pushBack(
                resolve(axis[axisAndGroupsIdxs.axisIdx.expect()].el, edge)
            );
        }
        if (axisAndGroupsIdxs.groupIdx) {
            borders.pushBack(
                resolve(groups[axisAndGroupsIdxs.groupIdx.expect()].el, edge)
            );
        }
    }

    void paintCellEnd(usize i, usize j, UsedBorder const& finalBorder) {
        bordersStyleGrid.colorAt(i, j).end = finalBorder.color;
        bordersStyleGrid.styleAt(i, j).end = finalBorder.style;
        bordersGrid.widthAt(i, j).end = finalBorder.width;
    }

    void paintCellStart(usize i, usize j, UsedBorder const& finalBorder) {
        bordersStyleGrid.colorAt(i, j).start = finalBorder.color;
        bordersStyleGrid.styleAt(i, j).start = finalBorder.style;
        bordersGrid.widthAt(i, j).start = finalBorder.width;
    }

    void paintCellTop(usize i, usize j, UsedBorder const& finalBorder) {
        bordersStyleGrid.colorAt(i, j).top = finalBorder.color;
        bordersStyleGrid.styleAt(i, j).top = finalBorder.style;
        bordersGrid.widthAt(i, j).top = finalBorder.width;
    }

    void paintCellBottom(usize i, usize j, UsedBorder const& finalBorder) {
        bordersStyleGrid.colorAt(i, j).bottom = finalBorder.color;
        bordersStyleGrid.styleAt(i, j).bottom = finalBorder.style;
        bordersGrid.widthAt(i, j).bottom = finalBorder.width;
    }

    usize colSpanAt(usize x, usize y) const {
        return grid.at(x, y).colSpan;
    }

    usize rowSpanAt(usize x, usize y) const {
        return grid.at(x, y).rowSpan;
    }

    // https://www.w3.org/TR/css-tables-3/#border-conflict-resolution-algorithm
    void resolveConflictForBordersAtHorizontalAxis(usize i) {
        usize start = 0;
        while (start < grid.size.x) {
            auto const& top = grid.at(start, i);
            auto const& bottom = grid.at(start, i + 1);

            bool spansAcross = top.anchorIdx == bottom.anchorIdx;
            bool bothEmpty = not top.box and not bottom.box;

            // Skip if the column has no border.
            if (spansAcross or bothEmpty) {
                start++;
                continue;
            }

            usize end = start;
            for (;;) {
                auto endOfTop = grid.at(end, i).anchorIdx.x + colSpanAt(end, i) - 1;
                auto endOfBottom = grid.at(end, i + 1).anchorIdx.x + colSpanAt(end, i + 1) - 1;

                if (endOfTop == endOfBottom) {
                    end = endOfTop;
                    break;
                }

                end = max(endOfTop, endOfBottom);
            }

            Vec<UsedBorder> borders;

            for (usize j = start; j <= end; j += colSpanAt(j, i))
                if (grid.at(j, i).box)
                    borders.pushBack(resolve(*grid.at(j, i).box, BorderEdge::BOTTOM));

            for (usize j = start; j <= end; j += colSpanAt(j, i + 1))
                if (grid.at(j, i + 1).box)
                    borders.pushBack(resolve(*grid.at(j, i + 1).box, BorderEdge::TOP));

            addAxisAndGroupBorder(borders, rowGroupIdxs[i], BorderEdge::BOTTOM, rows, rowGroups);
            addAxisAndGroupBorder(borders, rowGroupIdxs[i + 1], BorderEdge::TOP, rows, rowGroups);

            auto finalBorder = harmonizeConflictingBorders(borders);

            for (usize j = start; j <= end; j += colSpanAt(j, i))
                if (grid.at(j, i).box)
                    paintCellBottom(i, j + colSpanAt(j, i) - 1, finalBorder);

            for (usize j = start; j <= end; j += colSpanAt(j, i + 1))
                if (grid.at(j, i + 1).box)
                    paintCellTop(i + 1, j, finalBorder);

            start = end + 1;
        }
    }

    // https://www.w3.org/TR/css-tables-3/#border-conflict-resolution-algorithm
    void resolveConflictForBordersAtVerticalAxis(usize j) {
        usize start = 0;
        while (start < grid.size.y) {
            auto const& left = grid.at(j, start);
            auto const& right = grid.at(j + 1, start);

            bool spansAcross = left.anchorIdx == right.anchorIdx;
            bool bothEmpty = not left.box and not right.box;

            // Skip if the row has no border.
            if (spansAcross or bothEmpty) {
                start++;
                continue;
            }

            usize end = start;
            for (;;) {
                auto endOfLeft = grid.at(j, end).anchorIdx.y + rowSpanAt(j, end) - 1;
                auto endOfRight = grid.at(j + 1, end).anchorIdx.y + rowSpanAt(j + 1, end) - 1;

                if (endOfLeft == endOfRight) {
                    end = endOfLeft;
                    break;
                }

                end = max(endOfLeft, endOfRight);
            }

            Vec<UsedBorder> borders;

            for (usize i = start; i <= end; i += rowSpanAt(j, i))
                if (grid.at(j, i).box)
                    borders.pushBack(resolve(*grid.at(j, i).box, BorderEdge::END));

            for (usize i = start; i <= end; i += rowSpanAt(j + 1, i))
                if (grid.at(j + 1, i).box)
                    borders.pushBack(resolve(*grid.at(j + 1, i).box, BorderEdge::START));

            addAxisAndGroupBorder(borders, colGroupIdxs[j], BorderEdge::END, cols, colGroups);
            addAxisAndGroupBorder(borders, colGroupIdxs[j + 1], BorderEdge::START, cols, colGroups);

            auto finalBorder = harmonizeConflictingBorders(borders);

            for (usize i = start; i <= end; i += rowSpanAt(j, i))
                if (grid.at(j, i).box)
                    paintCellEnd(i + rowSpanAt(j, i) - 1, j, finalBorder);

            for (usize i = start; i <= end; i += rowSpanAt(j + 1, i))
                if (grid.at(j + 1, i).box)
                    paintCellStart(i, j + 1, finalBorder);

            start = end + 1;
        }
    }

    void resolveConflictForTableBordersAtHorizontalAxis(Box& box, BorderEdge edge) {
        if (grid.size.x == 0 or grid.size.y == 0)
            return;

        UsedBorder tableBorder = resolve(box, edge);
        usize const i = edge == BorderEdge::TOP ? 0 : grid.size.y - 1;

        usize j = 0;
        while (j < grid.size.x) {
            usize colSpan = colSpanAt(j, i);
            if (not grid.at(j, i).box) {
                j += colSpan;
                continue;
            }

            Vec<UsedBorder> borders = {
                resolve(*grid.at(j, i).box, edge),
                tableBorder
            };

            addAxisAndGroupBorder(borders, rowGroupIdxs[i], edge, rows, rowGroups);
            addAxisAndGroupBorder(borders, colGroupIdxs[j], edge, cols, colGroups);

            auto finalBorder = harmonizeConflictingBorders(borders);

            if (edge == BorderEdge::TOP) {
                paintCellTop(i, j, finalBorder);
            } else {
                auto sj = grid.at(j, i).anchorIdx.x;
                paintCellBottom(i, sj + colSpan - 1, finalBorder);
            }

            j += colSpan;
        }
    }

    void resolveConflictForTableBordersAtVerticalAxis(Box& box, BorderEdge edge) {
        if (grid.size.x == 0 or grid.size.y == 0)
            return;

        UsedBorder tableBorder = resolve(box, edge);
        usize const j = edge == BorderEdge::START ? 0 : grid.size.x - 1;

        usize i = 0;
        while (i < grid.size.y) {
            usize rowSpan = rowSpanAt(j, i);
            if (not grid.at(j, i).box) {
                i += rowSpan;
                continue;
            }

            Vec<UsedBorder> borders = {
                resolve(*grid.at(j, i).box, edge),
                tableBorder
            };

            addAxisAndGroupBorder(borders, rowGroupIdxs[i], edge, rows, rowGroups);
            addAxisAndGroupBorder(borders, colGroupIdxs[j], edge, cols, colGroups);

            auto finalBorder = harmonizeConflictingBorders(borders);

            if (edge == BorderEdge::START) {
                paintCellStart(i, j, finalBorder);
            } else {
                auto si = grid.at(j, i).anchorIdx.y;
                paintCellEnd(si + rowSpan - 1, j, finalBorder);
            }

            i += rowSpan;
        }
    }

    // MARK: Layout

    struct {
        usize gridWidth = 0;
        Vec<Math::Insets<Gfx::Color>> color;
        Vec<Math::Insets<Gfx::BorderStyle>> style;

        void init(Math::Vec2u size, Gfx::Color currentColor) {
            gridWidth = size.x;
            color.resize(size.x * size.y, currentColor);
            style.resize(size.x * size.y, Gfx::BorderStyle::NONE);
        }

        Math::Insets<Gfx::Color>& colorAt(usize i, usize j) {
            return color[i * gridWidth + j];
        }

        Math::Insets<Gfx::BorderStyle>& styleAt(usize i, usize j) {
            return style[i * gridWidth + j];
        }

    } bordersStyleGrid;

    struct {
        usize gridWidth = 0;
        Vec<InsetsAu> width;

        void init(Math::Vec2u size) {
            gridWidth = size.x;
            width.resize(size.x * size.y);
        }

        InsetsAu& widthAt(usize i, usize j) {
            return width[i * gridWidth + j];
        }

    } bordersGrid;

    InsetsAu buildBordersWidthsForCell(usize i, usize j, usize rowSpan, usize colSpan) {
        return {
            bordersGrid.widthAt(i, j).top,
            bordersGrid.widthAt(i + rowSpan - 1, j + colSpan - 1).end,
            bordersGrid.widthAt(i + rowSpan - 1, j + colSpan - 1).bottom,
            bordersGrid.widthAt(i, j).start,
        };
    }

    void computeBordersStructsCollapse(Box& box) {
        bordersStyleGrid.init(grid.size, box.style->color);

        for (usize i = 0; i + 1 < grid.size.y; ++i)
            resolveConflictForBordersAtHorizontalAxis(i);
        for (usize j = 0; j + 1 < grid.size.x; ++j)
            resolveConflictForBordersAtVerticalAxis(j);

        for (usize i = 0; i < grid.size.y; ++i) {
            for (usize j = 0; j < grid.size.x; ++j) {
                bordersGrid.widthAt(i, j).top = bordersGrid.widthAt(i, j).top / 2;
                bordersGrid.widthAt(i, j).bottom = bordersGrid.widthAt(i, j).bottom / 2;
                bordersGrid.widthAt(i, j).end = bordersGrid.widthAt(i, j).end / 2;
                bordersGrid.widthAt(i, j).start = bordersGrid.widthAt(i, j).start / 2;
            }
        }

        resolveConflictForTableBordersAtHorizontalAxis(box, BorderEdge::TOP);
        resolveConflictForTableBordersAtHorizontalAxis(box, BorderEdge::BOTTOM);
        resolveConflictForTableBordersAtVerticalAxis(box, BorderEdge::START);
        resolveConflictForTableBordersAtVerticalAxis(box, BorderEdge::END);
    }

    void computeBordersStructsSeparate() {
        for (usize i = 0; i < grid.size.y; ++i) {
            for (usize j = 0; j < grid.size.x; ++j) {
                auto& cell = grid.at(j, i);

                if (not cell.box)
                    continue;

                if (cell.anchorIdx != Math::Vec2u{j, i})
                    continue;

                auto cellBorder = computeBorders(*cell.box);

                for (usize k = 0; k < cell.colSpan; ++k) {
                    bordersGrid.widthAt(i, j + k).top = cellBorder.top;
                    bordersGrid.widthAt(i + cell.rowSpan - 1, j + k).bottom = cellBorder.bottom;
                }

                for (usize k = 0; k < cell.rowSpan; ++k) {
                    bordersGrid.widthAt(i + k, j).start = cellBorder.start;
                    bordersGrid.widthAt(i + k, j + cell.colSpan - 1).end = cellBorder.end;
                }
            }
        }
    }

    void computeBordersStructs(Box& box) {
        bordersGrid.init(grid.size);

        if (useBordersCollapse) {
            bordersStyleGrid.init(grid.size, box.style->color);
            computeBordersStructsCollapse(box);
        } else
            computeBordersStructsSeparate();
    }

    // https://www.w3.org/TR/CSS22/tables.html#borders
    Tuple<Vec<Au>, Au> getColumnBorders() {
        // NOTE: Borders are only defined for cells and Table Box
        //       Rows, columns, row groups, and column groups cannot have borders
        //       (i.e., user agents must ignore the border properties for those elements).

        Vec<Au> borders;
        Au sumBorders{0};

        for (usize j = 0; j < grid.size.x; ++j) {
            Au columnBorder{0};

            for (usize i = 0; i < grid.size.y; ++i) {
                auto cell = grid.at(j, i);

                columnBorder = max(
                    columnBorder,
                    bordersGrid.widthAt(i, j).horizontal()
                );
            }

            borders.pushBack(columnBorder);
            sumBorders += columnBorder;
        }
        return {borders, sumBorders};
    }

    Vec<Au> colWidth;
    Au tableUsedWidth;

    // MARK: Fixed Table Layout ------------------------------------------------------------------------
    // https://www.w3.org/TR/CSS22/tables.html#fixed-table-layout

    void computeFixedColWidths(Style::ComputedValues const& style, Au knownSizeX) {
        // NOTE: Percentages for 'width' and 'height' on the table (box)
        //       are calculated relative to the containing block of the
        //       table wrapper box, not the table wrapper box itself.
        //       (See https://www.w3.org/TR/CSS22/tables.html#model)

        // NOTE: The table does not automatically expand to fill its containing block.
        //       (https://www.w3.org/TR/CSS22/tables.html#width-layout)

        if (not(style.sizing->width.is<Keywords::Auto>() or style.sizing->width.is<Style::PxPercent>()))
            logWarn("width can't be anything other than 'auto' or a length in a table context");

        tableUsedWidth = knownSizeX;

        auto [columnBorders, sumBorders] = getColumnBorders();

        Au fixedWidthToAccount = spacing.x * (grid.size.x + 1);

        Vec<Opt<Au>> colWidthOrNone{};
        colWidthOrNone.resize(grid.size.x);
        for (auto& col : cols) {
            auto const& width = col.el.style->sizing->width;

            if (not(width.is<Keywords::Auto>() or width.is<Style::PxPercent>()))
                logWarn("width can't be anything other than 'auto' or a length in a table context");

            if (auto widthCalc = width.is<Style::PxPercent>()) {
                for (usize x = col.start; x <= col.end; ++x) {
                    colWidthOrNone[x] = Some(Layout::resolve(*widthCalc, tableUsedWidth));
                }
            }
            // AUTO case: do nothing
        }

        // Using first row cells to define columns widths

        usize x = 0;
        while (x < grid.size.x) {
            auto cell = grid.at(x, 0);

            if (not cell.box) {
                x++;
                continue;
            }

            if (cell.anchorIdx != Math::Vec2u{x, 0}) {
                x++;
                continue;
            }

            auto cellBoxWidthCalc = cell.box->style->sizing->width.is<Style::PxPercent>();

            if (not(cell.box->style->sizing->width.is<Keywords::Auto>() or cellBoxWidthCalc))
                logWarn("width can't be anything other than 'auto' or a length in a table context");

            // AUTO case
            if (not cellBoxWidthCalc) {
                x++;
                continue;
            }

            auto cellWidth = Layout::resolve(*cellBoxWidthCalc, tableUsedWidth);

            for (usize j = 0; j < cell.colSpan; ++j, x++) {
                // FIXME: Not overriding values already computed,
                //        but should we subtract the already computed from
                //        cellWidth before division?
                if (colWidthOrNone[x] == NONE)
                    colWidthOrNone[x] = Some(cellWidth / Au{cell.colSpan});
            }
        }

        Au sumColsWidths{0};
        usize emptyCols{0};
        for (usize i = 0; i < grid.size.x; ++i) {
            if (colWidthOrNone[i])
                sumColsWidths += colWidthOrNone[i].expect() + columnBorders[i];
            else
                emptyCols++;
        }

        if (emptyCols > 0) {
            if (sumColsWidths < tableUsedWidth - fixedWidthToAccount) {
                Au toDistribute = (tableUsedWidth - fixedWidthToAccount - sumColsWidths) / emptyCols;
                for (auto& w : colWidthOrNone)
                    if (w == NONE)
                        w = Some(toDistribute);
            }
        } else if (sumColsWidths < tableUsedWidth - fixedWidthToAccount) {
            Au toDistribute = (tableUsedWidth - fixedWidthToAccount - sumColsWidths);
            for (auto& w : colWidthOrNone) {
                w = Some(w.expect() + toDistribute * (w.expect() / sumColsWidths));
            }
        }

        colWidth.ensure(colWidthOrNone.len());
        for (usize i = 0; i < grid.size.x; ++i) {
            auto finalColWidth = colWidthOrNone[i].unwrapOr(0_au);
            colWidth.pushBack(finalColWidth);
        }
    }

    // MARK: Auto Table Layout -------------------------------------------------
    Pair<Au> getCellMinMaxAutoWidth(Box& box, TableCell& cell, Au tableComputedWidth, UsedSpacings usedSpacings) {
        auto cellMinOutput = computeIntrinsicContentSize(
            box,
            IntrinsicSize::MIN_CONTENT
        );

        auto cellMaxOutput = computeIntrinsicContentSize(
            box,
            IntrinsicSize::MAX_CONTENT
        );

        auto cellMinWidth = cellMinOutput.x + usedSpacings.padding.horizontal() +
                            usedSpacings.borders.horizontal() +
                            usedSpacings.margin.horizontal();

        auto cellMaxWidth = cellMaxOutput.x + usedSpacings.padding.horizontal() +
                            usedSpacings.borders.horizontal() +
                            usedSpacings.margin.horizontal();

        if (not(cell.box->style->sizing->width.is<Keywords::Auto>() or cell.box->style->sizing->width.is<Style::PxPercent>()))
            logWarn("width can't be anything other than 'auto' or a length in a table context");

        if (auto cellBoxWidthCalc = cell.box->style->sizing->width.is<Style::PxPercent>()) {
            auto cellPreferredWidth = Layout::resolve(
                *cellBoxWidthCalc,
                tableComputedWidth
            );
            cellMinWidth = max(cellMinWidth, cellPreferredWidth);

            // TODO: It is not 100% from docs if we should also use 'width'
            //       (preferred width) for the maximum cell width
            cellMaxWidth = max(cellMaxWidth, cellPreferredWidth);
        }

        return {cellMinWidth, cellMaxWidth};
    };

    void computeAutoWidthOfCellsSpan1(Vec<Au>& minColWidth, Vec<Au>& maxColWidth, Au tableWidth) {
        for (usize i = 0; i < grid.size.y; ++i) {
            for (usize j = 0; j < grid.size.x; ++j) {
                auto cell = grid.at(j, i);

                if (not cell.box)
                    continue;

                if (cell.anchorIdx != Math::Vec2u{j, i})
                    continue;

                auto colSpan = cell.colSpan;
                if (colSpan > 1)
                    continue;

                UsedSpacings usedSpacings{
                    .padding = computePaddings(*cell.box, {tableUsedWidth, 0_au}),
                    .borders = buildBordersWidthsForCell(i, j, cell.rowSpan, colSpan)
                };

                auto [cellMinWidth, cellMaxWidth] = getCellMinMaxAutoWidth(*cell.box, cell, tableWidth, usedSpacings);

                minColWidth[j] = max(minColWidth[j], cellMinWidth);
                maxColWidth[j] = max(maxColWidth[j], cellMaxWidth);
            }
        }
    }

    void computeAutoWidthOfCellsSpanN(Vec<Au>& minColWidth, Vec<Au>& maxColWidth, Au tableWidth) {
        for (usize i = 0; i < grid.size.y; ++i) {
            for (usize j = 0; j < grid.size.x; ++j) {
                auto cell = grid.at(j, i);

                if (not cell.box)
                    continue;

                if (cell.anchorIdx != Math::Vec2u{j, i})
                    continue;

                auto colSpan = cell.colSpan;
                if (colSpan <= 1)
                    continue;

                UsedSpacings usedSpacings{
                    .padding = computePaddings(*cell.box, {tableUsedWidth, 0_au}),
                    .borders = buildBordersWidthsForCell(i, j, cell.rowSpan, colSpan)
                };

                auto [cellMinWidth, cellMaxWidth] = getCellMinMaxAutoWidth(*cell.box, cell, tableWidth, usedSpacings);

                Au currSumMinColWidth{0};
                Au currSumMaxColWidth{0};

                for (usize k = 0; k < colSpan; ++k) {
                    currSumMinColWidth += minColWidth[j + k];
                    currSumMaxColWidth += maxColWidth[j + k];
                }

                if (cellMinWidth > currSumMinColWidth) {
                    auto cellMinWidthContribution = (cellMinWidth - currSumMinColWidth) / colSpan;
                    for (usize k = 0; k < colSpan; ++k) {
                        minColWidth[j + k] += cellMinWidthContribution;
                    }
                }

                if (cellMaxWidth > currSumMaxColWidth) {
                    auto cellMaxWidthContribution = (cellMaxWidth - currSumMaxColWidth) / colSpan;
                    for (usize k = 0; k < colSpan; ++k) {
                        maxColWidth[j + k] += cellMaxWidthContribution;
                    }
                }
            }
        }
    }

    void computeAutoWidthOfColGroups(Vec<Au>& minColWidth, Au tableWidth) {
        for (auto& group : colGroups) {
            auto columnGroupWidth = group.el.style->sizing->width;
            auto columnGroupWidthCalc = columnGroupWidth.is<Style::PxPercent>();

            if (not(columnGroupWidth.is<Keywords::Auto>() or columnGroupWidthCalc))
                logWarn("width can't be anything other than 'auto' or a length in a table context");

            // AUTO case
            if (not columnGroupWidthCalc)
                continue;

            Au currSumOfGroupWidth{0};
            for (usize x = group.start; x <= group.end; ++x) {
                currSumOfGroupWidth += minColWidth[x];
            }

            auto columnGroupWidthValue = Layout::resolve(*columnGroupWidthCalc, tableWidth);
            if (currSumOfGroupWidth >= columnGroupWidthValue)
                continue;

            auto toDistribute = (columnGroupWidthValue - currSumOfGroupWidth) / (group.end - group.start + 1);
            for (usize x = group.start; x <= group.end; ++x) {
                minColWidth[x] += toDistribute;
            }
        }
    }

    void computeAutoWidthOfCols(Vec<Au>& minColWidth, Vec<Au>& maxColWidth, Au tableWidth) {
        for (auto& [start, end, el] : cols) {
            auto width = el.style->sizing->width;
            auto widthCalc = width.is<Style::PxPercent>();

            if (not(width.is<Keywords::Auto>() or widthCalc))
                logWarn("width can't be anything other than 'auto' or a length in a table context");

            // FIXME: docs are not clear on what to do for columns with AUTO width
            if (not widthCalc) // AUTO case
                continue;

            auto widthValue = Layout::resolve(*widthCalc, tableWidth);

            for (usize x = start; x <= end; ++x) {
                minColWidth[x] = max(minColWidth[x], widthValue);
                maxColWidth[x] = max(maxColWidth[x], widthValue);
            }
        }
    }

    Pair<Vec<Au>> computeMinMaxAutoWidths(usize size, Au tableWidth) {
        Vec<Au> minColWidth{};
        minColWidth.resize(size);

        Vec<Au> maxColWidth{};
        maxColWidth.resize(size);

        computeAutoWidthOfCellsSpan1(minColWidth, maxColWidth, tableWidth);
        computeAutoWidthOfCols(minColWidth, maxColWidth, tableWidth);
        computeAutoWidthOfCellsSpanN(minColWidth, maxColWidth, tableWidth);
        computeAutoWidthOfColGroups(minColWidth, tableWidth);

        return {minColWidth, maxColWidth};
    }

    Opt<Pair<Vec<Au>>> intrinsicSizes;

    Pair<Vec<Au>> computeIntrinsicMinMaxAutoWidths(usize size) {
        if (not intrinsicSizes)
            intrinsicSizes = Some(computeMinMaxAutoWidths(size, 0_au));
        return *intrinsicSizes;
    }

    // https://www.w3.org/TR/CSS22/tables.html#auto-table-layout
    void computeAutoColWidths(Opt<Au> knownSizeX, Au capmin, Au containingBlockX) {
        // FIXME: This is a rough approximation of the algorithm.
        //        We need to distinguish between percentage-based and fixed lengths:
        //         - Percentage-based sizes are fixed and cannot have extra space distributed to them.
        //         - Fixed lengths can receive extra space.
        //        Currently, we lack a predicate to differentiate percentage sizes from fixed lengths.
        //
        //        Additionally, to fully implement the spec at:
        //        https://www.w3.org/TR/css-tables-3/#intrinsic-percentage-width-of-a-column-based-on-cells-of-span-up-to-1
        //        We will need a way to retrieve the percentage value, which is also not yet implemented.

        if (knownSizeX) {
            auto [minWithoutPerc, maxWithoutPerc] = computeIntrinsicMinMaxAutoWidths(grid.size.x);

            tableUsedWidth = max(capmin, *knownSizeX);

            auto sumMinWithoutPerc = iter(minWithoutPerc) | Sum();
            if (sumMinWithoutPerc > tableUsedWidth) {
                tableUsedWidth = sumMinWithoutPerc;
                colWidth = minWithoutPerc;
                return;
            }

            auto [minWithPerc, maxWithPerc] = computeMinMaxAutoWidths(grid.size.x, *knownSizeX);

            auto sumMaxWithoutPerc = iter(maxWithoutPerc) | Sum();
            Vec<Au>& distWOPToUse = sumMaxWithoutPerc < tableUsedWidth ? maxWithoutPerc : minWithoutPerc;
            Vec<Au>& distWPToUse = sumMaxWithoutPerc < tableUsedWidth ? maxWithPerc : minWithPerc;

            auto sumWithPerc = iter(distWPToUse) | Sum();
            auto sumWithoutPerc = iter(distWOPToUse) | Sum();

            if (sumWithPerc > tableUsedWidth) {
                Au totalDiff = sumWithPerc - sumWithoutPerc;
                Au allowedGrowth = tableUsedWidth - sumWithoutPerc;

                // it should grow only (allowedGrowth / totalDiff)
                for (usize j = 0; j < grid.size.x; ++j) {
                    if (distWPToUse[j] != distWOPToUse[j]) {
                        Au diff = distWPToUse[j] - distWOPToUse[j];
                        distWOPToUse[j] += diff * (allowedGrowth / totalDiff);
                    }
                }
                colWidth = distWOPToUse;
            } else if (auto sumMaxWithPerc = iter(maxWithPerc) | Sum(); &distWPToUse == &minWithPerc and sumMaxWithPerc > sumWithPerc) {
                // If the assignable table width is less than or equal to the max-content
                // sizing-guess, the used widths of the columns must be the linear combination
                // (with weights adding to 1) of the two consecutive sizing-guesses whose width
                // sums bound the available width.
                //
                // FIXME: Only the min-content and max-content sizing-guesses are used here; the
                //        min-content-percentage and min-content-specified guesses that sit between
                //        them are skipped, which is only exact when no column has a percentage or
                //        specified width.
                auto ratio = (tableUsedWidth - sumWithPerc) / (sumMaxWithPerc - sumWithPerc);
                for (usize j = 0; j < grid.size.x; ++j)
                    distWPToUse[j] += (maxWithPerc[j] - minWithPerc[j]) * min(ratio, 1.0);
                colWidth = distWPToUse;
            } else {
                if (sumWithPerc == 0_au) {
                    for (auto& w : distWPToUse)
                        w = tableUsedWidth / grid.size.x;
                } else {
                    auto toDistribute = tableUsedWidth - sumWithPerc;
                    for (auto& w : distWPToUse)
                        w += toDistribute * (w / sumWithPerc);
                }
                colWidth = distWPToUse;
            }
        } else {
            auto [minColWidth, maxColWidth] = computeIntrinsicMinMaxAutoWidths(grid.size.x);
            auto sumMaxColWidths = iter(maxColWidth) | Sum();
            auto sumMinColWidths = iter(minColWidth) | Sum();

            // TODO: Specs doesnt say if we should distribute extra width over columns;
            //       also would it be over min or max columns?
            if (min(sumMaxColWidths, capmin) < containingBlockX) {
                colWidth = maxColWidth;
                tableUsedWidth = max(sumMaxColWidths, capmin);
            } else {
                colWidth = minColWidth;
                tableUsedWidth = max(sumMinColWidths, capmin);
            }
        }
    }

    // https://www.w3.org/TR/CSS22/tables.html#height-layout
    Vec<Au> rowHeight;

    Pair<bool, Au> computeRowHeights(Input const& input) {
        // NOTE: CSS 2.2 does not define how the height of table cells and
        //       table rows is calculated when their height is
        //       specified using percentage values.
        //       (See https://www.w3.org/TR/CSS22/tables.html#height-layout)
        //
        //       If definite, percentages being considered 0px
        //       (See https://www.w3.org/TR/css-tables-3/#computing-the-table-height)
        bool hasAutoHeightRows = false;
        Au totalNonAutoHeight = 0_au;

        rowHeight.resize(grid.size.y);

        // FIXME
        for (auto& h : rowHeight)
            h = 0_au;

        for (auto& [row, index] : iter(rows) | Index()) {
            auto& height = row.el.style->sizing->height;
            auto heightCalc = height.is<Style::PxPercent>();

            if (not(height.is<Keywords::Auto>() or heightCalc))
                logWarn("height can't be anything other than 'auto' or a length in a table context");

            // AUTO case
            if (not heightCalc) {
                hasAutoHeightRows = true;
                continue;
            }

            for (usize y = row.start; y <= row.end; ++y) {
                Au resolved = Layout::resolve(*heightCalc, 0_au);
                totalNonAutoHeight += resolved;
                rowHeight[y] = resolved;
            }
        }

        for (usize i = 0; i < grid.size.y; ++i) {
            for (usize j = 0; j < grid.size.x; ++j) {
                auto cell = grid.at(j, i);

                if (not cell.box)
                    continue;

                if (not(cell.anchorIdx == Math::Vec2u{j, i}))
                    continue;

                // [A] CSS 2.2 does not specify how cells that span more than one row affect row height calculations except
                // that the sum of the row heights involved must be great enough to encompass the cell spanning the rows.

                if (not(cell.box->style->sizing->height.is<Keywords::Auto>() or cell.box->style->sizing->height.is<Style::PxPercent>()))
                    logWarn("height can't be anything other than 'auto' or a length in a table context");

                auto rowSpan = cell.rowSpan;
                if (auto cellBoxHeightCalc = cell.box->style->sizing->height.is<Style::PxPercent>()) {
                    auto computedHeight = Layout::resolve(
                        *cellBoxHeightCalc,
                        0_au
                    );

                    for (usize k = 0; k < rowSpan; k++) {
                        rowHeight[i + k] = max(rowHeight[i + k], computedHeight / rowSpan);
                    }
                }

                UsedSpacings usedSpacings{
                    .padding = computePaddings(*cell.box, {tableUsedWidth, 0_au}),
                    .borders = buildBordersWidthsForCell(i, j, rowSpan, cell.colSpan)
                };

                Au cellWidth = spacing.x * (cell.colSpan - 1);
                for (usize k = 0; k < cell.colSpan; ++k)
                    cellWidth += colWidth[j + k];

                auto cellOutput = layoutBorderBox(
                    *cell.box,
                    {
                        .fragmentainer = input.fragmentainer,
                        .usedSpacings = usedSpacings,
                        .knownSize = {Some(cellWidth), NONE},
                        .containingBlock = {tableUsedWidth, 0_au},
                    }
                );

                grid.at(j, i).usedHeight = cellOutput.height();

                for (usize k = 0; k < rowSpan; k++) {
                    rowHeight[i + k] = max(rowHeight[i + k], cellOutput.size.y / rowSpan);
                }
            }
        }

        return {hasAutoHeightRows, totalNonAutoHeight};
    }

    Vec2Au spacing;
    Vec2Au tableBoxSize = {}, headerSize = {}, footerSize = {};
    Vec<AxisAndGroupsIdxs> rowGroupIdxs, colGroupIdxs;
    PrefixSum<Au> colWidthPref, rowHeightPref;
    Math::Vec2u dataRowsInterval;
    Vec<Au> startPositionOfRow;

    struct AutoLayoutCacheKey {
        Au containingBlockX;
        Opt<Au> capmin;
        Opt<Au> knownWidth;
        Opt<Au> knownHeight;
        IntrinsicSize intrinsic;

        AutoLayoutCacheKey(Input const& input)
            : containingBlockX(input.containingBlock.x),
              capmin(input.capmin),
              knownWidth(input.knownSize.width),
              knownHeight(input.knownSize.height),
              intrinsic(input.intrinsic) {
        }

        bool operator==(AutoLayoutCacheKey const&) const = default;
    };

    bool useBordersCollapse = false;

    void build(Box& box) override {
        useBordersCollapse = box.style->table->collapse == Keywords::COLLAPSE;

        if (not useBordersCollapse)
            spacing = {
                Layout::resolve(box.style->table->spacing.horizontal),
                Layout::resolve(box.style->table->spacing.vertical),
            };

        buildHTMLTable(box);

        rowGroupIdxs = AxisAndGroupsIdxs::build(rows, rowGroups, grid.size.y);
        colGroupIdxs = AxisAndGroupsIdxs::build(cols, colGroups, grid.size.x);

        computeBordersStructs(box);

        startPositionOfRow.clear();
        startPositionOfRow.resize(grid.size.y, 0_au);

        dataRowsInterval = {numOfHeaderRows, grid.size.y - numOfFooterRows - 1};
    }

    Opt<AutoLayoutCacheKey> lastAutoLayoutInput;

    void computeWidthAndHeight(Box& box, Input const& input) {
        input.fragmentainer->enterMonolithicBox();
        Defer _ = [&] {
            input.fragmentainer->leaveMonolithicBox();
        };

        // NOTE: When "table-layout: fixed" is set but "width: auto", the specs suggest
        //       that the UA can use the fixed layout after computing the width
        //      (see https://www.w3.org/TR/CSS22/visudet.html#blockwidth).
        //
        //      However, Chrome does not implement this exception, and we are not implementing it either.
        bool shouldRunAutoAlgorithm =
            box.style->tableLayout == Keywords::AUTO or
            not input.knownSize.width;
        Opt<AutoLayoutCacheKey> cacheKey;

        if (shouldRunAutoAlgorithm) {
            cacheKey = Some(AutoLayoutCacheKey{input});

            if (lastAutoLayoutInput == cacheKey)
                return;

            if (input.intrinsic == IntrinsicSize::AUTO) {
                computeAutoColWidths(
                    input.knownSize.width,
                    input.capmin.unwrapOr(0_au),
                    input.containingBlock.x
                );
            } else {
                auto [minContent, maxContent] = computeIntrinsicMinMaxAutoWidths(grid.size.x);
                if (input.intrinsic == IntrinsicSize::MIN_CONTENT)
                    colWidth = minContent;
                else if (input.intrinsic == IntrinsicSize::MAX_CONTENT) {
                    colWidth = maxContent;
                } else {
                    unreachable();
                }

                tableUsedWidth = iter(colWidth) | Sum();
            }
        } else {
            computeFixedColWidths(*box.style, *input.knownSize.width);
        }

        auto [hasAutoHeightRows, totalNonAutoHeight] = computeRowHeights(input);
        auto usedVerticalSpace = (iter(rowHeight) | Sum()) + spacing.y * (grid.size.y + 1);

        // NOSPEC: The exact row height distribution is undefined in CSS2.2 but browsers seem to agree on the algorithm below.
        if (input.knownSize.height and input.knownSize.height.expect() > usedVerticalSpace) {
            Au knownHeight = input.knownSize.height.expect();
            Au surplus = knownHeight - usedVerticalSpace;

            if (hasAutoHeightRows) {
                for (usize i = 0; i < rows.len(); i++) {
                    if (rows[i].el.style->sizing->height.is<Keywords::Auto>())
                        rowHeight[i] += surplus * (rowHeight[i] / (usedVerticalSpace - totalNonAutoHeight));
                }
            } else {
                for (auto& h : rowHeight)
                    h += surplus * (h / usedVerticalSpace);
            }

            usedVerticalSpace = knownHeight;
        } else if (input.knownSize.height and input.knownSize.height.expect() < usedVerticalSpace) {
            // FIXME: Investigate what should happen.
        }

        colWidthPref = PrefixSum<Au>{colWidth};
        rowHeightPref = PrefixSum<Au>{rowHeight};

        tableBoxSize = Vec2Au{
            (iter(colWidth) | Sum()) + spacing.x * (grid.size.x + 1),
            usedVerticalSpace,
        };

        if (numOfHeaderRows) {
            headerSize = Vec2Au{
                tableBoxSize.x,
                rowHeightPref.query(0, numOfHeaderRows - 1) + spacing.y * (numOfHeaderRows + 1),
            };
        }

        if (numOfFooterRows) {
            footerSize = Vec2Au{
                tableBoxSize.x,
                rowHeightPref.query(grid.size.y - numOfFooterRows, grid.size.y - 1) +
                    spacing.y * (numOfFooterRows + 1),
            };
        }

        lastAutoLayoutInput = cacheKey;
    }

    UsedBorders buildUsedCollapsedBordersForCell(usize i, usize j, usize rowSpan, usize colSpan) {
        auto topStartStyle = bordersStyleGrid.styleAt(i, j);
        auto topStartColor = bordersStyleGrid.colorAt(i, j);
        auto bottomEndStyle = bordersStyleGrid.styleAt(i + rowSpan - 1, j + colSpan - 1);
        auto bottomEndColor = bordersStyleGrid.colorAt(i + rowSpan - 1, j + colSpan - 1);

        // FIXME: Probably have a dedicated type for storing collapsed border
        //        style in box because width is not used and BoxMetrics is used instead
        return UsedBorders{
            UsedBorder{0_au, topStartStyle.top, topStartColor.top},
            UsedBorder{0_au, bottomEndStyle.end, bottomEndColor.end},
            UsedBorder{0_au, bottomEndStyle.bottom, bottomEndColor.bottom},
            UsedBorder{0_au, topStartStyle.start, topStartColor.start},
        };
    }

    Tuple<Output, Au> layoutCell(Input& input, TableCell& cell, usize startFrag, usize i, usize j, Au currPositionX, usize breakpointIndexOffset, bool endsInNextFragmentainer) {
        // breakpoint traversing for a cell that started in the previous fragmentainer is not trivial
        // since it started in the previous fragmentainer, its breakpoint must be of type ADVANCE_WITH_CHILDREN and thus
        // children info will be available at startFrag
        // however, breakpoints set in the new iteration can be at i, in case of a cell with 3 or more rows (first row
        // in prev frag, second row is startFrag, and third row is i); thus, we need to detach the traversing from the
        // previous frag iteration from the current
        BreakpointTraverser breakpointsForCell;
        if (not input.breakpointTraverser.isDeactivated()) {
            // in case of headers or footers, breakpoints would have been deactivated
            if (startFrag < cell.anchorIdx.y)
                breakpointsForCell = input.breakpointTraverser.traverseInsideUsingIthChildToJthParallelFlow(i - breakpointIndexOffset, j);
            else
                breakpointsForCell = BreakpointTraverser{
                    input.breakpointTraverser.traversePrev(startFrag - breakpointIndexOffset, j),
                    input.breakpointTraverser.traverseCurr(i - breakpointIndexOffset, j),
                };
        }

        // if the box started being rendered in the previous fragment,
        // - its started position must be row starting the fragment
        // - its size cant be the one computed in the build phase, thus is NONE
        auto rowSpan = cell.rowSpan;
        bool boxStartedInPrevFragment = input.fragmentainer->allowBreak() and breakpointsForCell.prevIteration;
        Au startPositionY = startPositionOfRow[boxStartedInPrevFragment ? startFrag : cell.anchorIdx.y];

        // The same goes for a box which continues in the next fragmentainer.
        Opt<Au> verticalSize;
        if (not boxStartedInPrevFragment and not endsInNextFragmentainer) {
            verticalSize =
                Some(rowHeightPref.query(cell.anchorIdx.y, cell.anchorIdx.y + rowSpan - 1) + spacing.y * (rowSpan - 1));
        }

        // TODO: In CSS 2.2, the height of a cell box is the minimum
        //       height required by the content.
        //       The table cell's 'height' property can influence
        //       the height of the row (see above), but it does not
        //       increase the height of the cell box.
        //
        //       (See https://www.w3.org/TR/CSS22/tables.html#height-layout)
        UsedSpacings usedSpacings{
            .padding = computePaddings(*cell.box, tableBoxSize),
            .borders = useBordersCollapse
                           ? buildBordersWidthsForCell(cell.anchorIdx.y, cell.anchorIdx.x, rowSpan, cell.colSpan)
                           : computeBorders(*cell.box),
        };

        Vec2Au position = {currPositionX, startPositionY};

        Input childInput{
            .fragmentainer = input.fragmentainer,
            .generateFragment = input.generateFragment,
            .usedSpacings = usedSpacings,
            .knownSize = {
                Some(colWidthPref.query(j, j + cell.colSpan - 1) + spacing.x * (cell.colSpan - 1)),
                verticalSize,
            },
            .position = position,
            .containingBlock = tableBoxSize,
            .breakpointTraverser = breakpointsForCell,
            .pendingVerticalSizes = input.pendingVerticalSizes,
            .atFragmentainerStart = input.atFragmentainerStart,
        };

        if (cell.box->style->position == Keywords::RELATIVE) {
            childInput.position += relativePositionOffset(*cell.box, input.containingBlock);
        }

        auto outputCell = layoutBorderBox(*cell.box, childInput);
        if (outputCell.fragment and useBordersCollapse) {
            if (auto frag = outputCell.fragment->is<BoxFragment>()) {
                frag->usedBorders = Some(buildUsedCollapsedBordersForCell(cell.anchorIdx.y, cell.anchorIdx.x, rowSpan, cell.colSpan));
            }
        }

        if (input.fragmentainer->isDiscoveryMode()) {
            if (outputCell.completelyLaidOut) {
                // NOTE: The cells are parallel flows, nothing is left of this one for the next fragmentainer.
                //       https://www.w3.org/TR/css-break-3/#parallel-flows
                outputCell.breakpoint = Some(Breakpoint::bottomOfMonolithicBox(*cell.box));
            } else if (oneOf(cell.box->style->break_->inside, Keywords::AVOID, Keywords::AVOID_PAGE)) {
                // NOTE: Avoiding a break must not make an overflow more appealing.
                auto& breakpoint = outputCell.breakpoint.expect();
                breakpoint.withAppeal(min(breakpoint.appeal, Breakpoint::Appeal::AVOID));
            }
        }

        return {
            outputCell,
            startPositionY + outputCell.height() - startPositionOfRow[i]
        };
    }

    struct RowOutput {
        Au sizeY = 0_au;

        bool allBottomsAndCompletelyLaidOut = true;
        bool someBottomsUncompleteLaidOut = false;

        Vec<Opt<Breakpoint>> breakpoints = {};
        Vec<bool> isBottom = {};
    };

    RowOutput layoutRow(Input input, FragmentBuilder& fragBuilder, usize startFrag, usize i, Vec2Au currPosition, bool isBreakpointedRow, usize breakpointIndexOffset) {
        startPositionOfRow[i] = currPosition.y;

        // NOTE: The cells of a row broken in the middle of it all end in the next fragmentainer, even if some of them
        //       have nothing left to lay out there.
        auto currIteration = input.breakpointTraverser.currIteration;
        bool isBrokenRow =
            isBreakpointedRow and not input.fragmentainer->isDiscoveryMode() and currIteration and
            currIteration->advance == Breakpoint::Advance::DONT and
            currIteration->endIdx + breakpointIndexOffset == i + 1;

        Vec<Rc<Fragment>> cellFragments;

        RowOutput outputRow;
        if (input.fragmentainer->isDiscoveryMode()) {
            outputRow.breakpoints = Buf<Opt<Breakpoint>>::init(grid.size.x, NONE);
            outputRow.isBottom = Buf<bool>::init(grid.size.x, false);
        }

        currPosition.x += spacing.x;
        for (usize j = 0; j < grid.size.x; currPosition.x += colWidth[j] + spacing.x, j++) {
            auto cell = grid.at(j, i);

            if (not cell.box)
                continue;

            if (cell.anchorIdx.x != j)
                continue;

            bool isBottomCell = cell.anchorIdx.y + cell.rowSpan - 1 == i;

            if (not input.fragmentainer->isDiscoveryMode() and not(isBottomCell or isBreakpointedRow)) {
                continue;
            }

            auto [outputCell, cellHeight] = layoutCell(
                input, cell, startFrag, i, j, currPosition.x, breakpointIndexOffset,
                isBrokenRow or (isBreakpointedRow and not input.fragmentainer->isDiscoveryMode() and not isBottomCell)
            );

            if (input.fragmentainer->isDiscoveryMode()) {
                if (isBottomCell)
                    outputRow.sizeY = max(outputRow.sizeY, cellHeight);

                outputRow.breakpoints[j] = outputCell.breakpoint;
                outputRow.isBottom[j] = isBottomCell;
                outputRow.allBottomsAndCompletelyLaidOut &= isBottomCell and outputCell.completelyLaidOut;
            } else {
                outputRow.sizeY = max(outputRow.sizeY, cellHeight);
            }

            if (outputCell.fragment)
                cellFragments.pushBack(outputCell.fragment.expect());
            fragBuilder.addChildIfAny(outputCell.fragment);

            outputRow.someBottomsUncompleteLaidOut |= isBottomCell and not outputCell.completelyLaidOut;
        };

        // A row broken in the middle of it takes what is left of the fragmentainer, and what is left of a row after its
        // content, like the margins of its last box, is truncated at the end of the fragmentainer.
        // https://www.w3.org/TR/css-break-3/#box-splitting
        // https://www.w3.org/TR/css-break-3/#break-margins
        if (cellFragments and input.fragmentainer->allowBreak()) {
            Au verticalSpaceLeft = input.fragmentainer->leftVerticalSpace(currPosition.y, input.pendingVerticalSizes);
            if (isBrokenRow or outputRow.sizeY > verticalSpaceLeft)
                outputRow.sizeY = max(0_au, verticalSpaceLeft);

            // The fragments of the cells all end at the bottom of the row, whatever is left of their content.
            for (auto& fragment : cellFragments) {
                auto boxFragment = fragment.is<BoxFragment>();
                if (boxFragment and boxFragment->style().position != Keywords::RELATIVE)
                    boxFragment->metrics.borderSize.y = currPosition.y + outputRow.sizeY - boxFragment->metrics.position.y;
            }
        }

        return outputRow;
    }

    // https://www.w3.org/TR/css-tables-3/#freely-fragmentable
    bool isFreelyFragmentableRow(usize i, Vec2Au fragmentainerSize) {
        /*
        NOT freely fragmentable if (AND):
        - if the cells spanning the row do not span any subsequent row
            - all cells are row span = 1
        - their height is at least twice smaller than both the fragmentainer height and width
            - height <= min(frag.height, frag.width) / 2

        it is freely fragmentable if at least one cell has row span > 1 OR height > min(frag.height, frag.width) / 2
        */

        bool isSelfContainedRow = true;
        for (usize j = 0; j < grid.size.x; ++j) {
            auto& cell = grid.at(j, i);

            if (not cell.box)
                continue;

            if (cell.anchorIdx != Math::Vec2u{j, i} or cell.rowSpan != 1) {
                isSelfContainedRow = false;
                break;
            }
        }

        return not isSelfContainedRow or (rowHeight[i] * 2) > min(fragmentainerSize.x, fragmentainerSize.y);
    }

    bool handlePossibleForcedBreakpointAfterRow(Breakpoint& currentBreakpoint, bool allBottomsAndCompletelyLaidOut, bool isLastRow, usize i) {
        if (not allBottomsAndCompletelyLaidOut or isLastRow)
            return true;

        // if row is self-contained, the <tr> it belongs to has size 1
        bool forcedBreakAfterCurrRow =
            rowGroupIdxs[i].axisIdx and
            rows[rowGroupIdxs[i].axisIdx.expect()].el.style->break_->after == Keywords::PAGE;

        bool forcedBreakBeforeNextRow =
            i + 1 <= dataRowsInterval.y and
            rowGroupIdxs[i + 1].axisIdx and
            rows[rowGroupIdxs[i + 1].axisIdx.expect()].el.style->break_->before == Keywords::PAGE;

        bool limitOfCurrRowGroup = i + 1 <= dataRowsInterval.y and rowGroupIdxs[i].groupIdx != rowGroupIdxs[i + 1].groupIdx;

        bool forcedBreakAfterCurrRowGroup =
            limitOfCurrRowGroup and
            rowGroupIdxs[i].groupIdx and
            rowGroups[rowGroupIdxs[i].groupIdx.expect()].el.style->break_->after == Keywords::PAGE;

        bool forcedBreakBeforeNextRowGroup =
            limitOfCurrRowGroup and
            i + 1 <= dataRowsInterval.y and
            rowGroupIdxs[i + 1].groupIdx and
            rowGroups[rowGroupIdxs[i + 1].groupIdx.expect()].el.style->break_->before == Keywords::PAGE;

        if (forcedBreakAfterCurrRow or forcedBreakBeforeNextRow or
            forcedBreakAfterCurrRowGroup or forcedBreakBeforeNextRowGroup) {
            currentBreakpoint = Breakpoint::forced(i + 1);
            return false;
        }

        return true;
    }

    bool handleUnforcedBreakpointsInsideAndAfterRow(Box& box, Breakpoint& currentBreakpoint, RowOutput outputRow, usize i, Vec2Au fragmentainerSize) {
        bool rowIsFreelyFragmentable = isFreelyFragmentableRow(i, fragmentainerSize);

        bool avoidBreakInsideTable = oneOf(box.style->break_->inside, Keywords::AVOID, Keywords::AVOID_PAGE);

        bool avoidBreakInsideRow =
            rowGroupIdxs[i].axisIdx and
            oneOf(rows[rowGroupIdxs[i].axisIdx.expect()].el.style->break_->inside, Keywords::AVOID, Keywords::AVOID_PAGE);

        bool avoidBreakInsideRowGroup =
            rowGroupIdxs[i].groupIdx and
            oneOf(rowGroups[rowGroupIdxs[i].groupIdx.expect()].el.style->break_->inside, Keywords::AVOID, Keywords::AVOID_PAGE);

        if (rowIsFreelyFragmentable) {
            // breakpoint inside of row, take in consideration ALL breakpoints
            // should stay in this row next fragmentation
            if (auto breakpoint = Breakpoint::fromChildren(outputRow.breakpoints, i + 1, avoidBreakInsideRow or avoidBreakInsideRowGroup or avoidBreakInsideTable, false))
                currentBreakpoint.overrideIfBetter(breakpoint.take());
        }

        // we need to abort layout if we cannot fit cells on their last row
        if (outputRow.someBottomsUncompleteLaidOut)
            return false;

        if (not outputRow.allBottomsAndCompletelyLaidOut) {
            // breakpoint outside of row, but taking into consideration ONLY breakpoints of cells which are not
            // in their bottom row
            // since someBottomsUncompleteLaidOut is False, all bottom cells were able to be completed and their
            // computed breakpoints can be disregarded
            for (usize j = 0; j < grid.size.x; j++) {
                if (outputRow.isBottom[j])
                    outputRow.breakpoints[j] = NONE;
            }

            if (auto breakpoint = Breakpoint::fromChildren(outputRow.breakpoints, i + 1, avoidBreakInsideRow or avoidBreakInsideRowGroup or avoidBreakInsideTable, true))
                currentBreakpoint.overrideIfBetter(breakpoint.take());

        } else {

            // no cells are being split
            currentBreakpoint.overrideIfBetter(Breakpoint::classB(i + 1, avoidBreakInsideTable));
        }

        return true;
    }

    Tuple<bool, Opt<Breakpoint>> layoutRows(Box& box, Input input, FragmentBuilder& fragBuilder, usize startAt, usize stopAt, Au currPositionX, Au& currPositionY, bool shouldRepeatHeaderAndFooter) {
        bool completelyLaidOut = false;
        Opt<Breakpoint> rowBreakpoint = NONE;

        if (input.fragmentainer->isDiscoveryMode()) {
            completelyLaidOut = true;
            rowBreakpoint = Some(Breakpoint{.endIdx = startAt});
        }

        if (shouldRepeatHeaderAndFooter)
            input = input.addPendingVerticalSize(footerSize.y);

        for (usize i = startAt; i < stopAt; i++) {
            auto rowOutput = layoutRow(
                input, fragBuilder,
                startAt,
                i,
                Vec2Au{currPositionX, currPositionY},
                i + 1 == stopAt,
                shouldRepeatHeaderAndFooter ? dataRowsInterval.x : 0
            );

            if (input.fragmentainer->isDiscoveryMode()) {
                // NOTE: The content of the cells may fit even if the row doesn't.
                bool fitsInEmptyFragmentainer = rowOutput.sizeY + input.pendingVerticalSizes <= input.fragmentainer->size().y;
                if (not rowOutput.someBottomsUncompleteLaidOut and fitsInEmptyFragmentainer and
                    not input.fragmentainer->acceptsFit(currPositionY, rowOutput.sizeY, input.pendingVerticalSizes, input.atFragmentainerStart)) {
                    completelyLaidOut = false;
                    break;
                }

                if (
                    not handleUnforcedBreakpointsInsideAndAfterRow(box, rowBreakpoint.expect(), rowOutput, i, input.fragmentainer->size()) or
                    not handlePossibleForcedBreakpointAfterRow(rowBreakpoint.expect(), rowOutput.allBottomsAndCompletelyLaidOut, (i + 1 == stopAt), i)
                ) {
                    completelyLaidOut = false;
                    break;
                }
            } else if (i == (shouldRepeatHeaderAndFooter ? dataRowsInterval.y : grid.size.y - 1)) {
                completelyLaidOut = not rowOutput.someBottomsUncompleteLaidOut;
            }

            if (rowOutput.sizeY > 0_au)
                input.atFragmentainerStart = false;

            currPositionY += rowOutput.sizeY + spacing.y;
        }
        return {completelyLaidOut, rowBreakpoint};
    }

    void layoutHeaderFooterRows(Input input, FragmentBuilder& fragBuilder, usize startFrag, Au currPositionX, Au& currPositionY, usize start, usize len) {
        for (usize i = 0; i < len; i++) {
            auto _ = layoutRow(
                input.withBreakpointTraverser(BreakpointTraverser()),
                fragBuilder,
                startFrag, start + i,
                Vec2Au{currPositionX, currPositionY}, false, 0
            );
            currPositionY += rowHeight[start + i] + spacing.y;
        }
    }

    Tuple<usize, usize> computeLayoutIntervals(Input const& input, bool shouldRepeatHeaderAndFooter, usize startAtTable, Opt<usize> stopAtTable) {
        usize startAt = startAtTable + (shouldRepeatHeaderAndFooter ? dataRowsInterval.x : 0);
        usize stopAt;
        if (input.fragmentainer->isDiscoveryMode()) {
            stopAt = shouldRepeatHeaderAndFooter
                         ? dataRowsInterval.y + 1
                         : grid.size.y;
        } else {
            stopAt = shouldRepeatHeaderAndFooter
                         ? dataRowsInterval.x + stopAtTable.unwrapOr(dataRowsInterval.y - dataRowsInterval.x + 1)
                         : stopAtTable.unwrapOr(grid.size.y);
        }

        return {startAt, stopAt};
    }

    Output run(Box& box, Input input, usize startAtTable, Opt<usize> stopAtTable) override {
        auto fragBuilder = FragmentBuilder{box};

        // TODO: - vertical and horizontal alignment
        //       - borders collapse
        // TODO: in every row, at least one cell must be an anchor, or else this row is 'skipable'

        computeWidthAndHeight(box, input);

        // if shouldRepeatHeaderAndFooter, header and footer are never alone in the fragmentainer and we wont set
        // breakpoints on them;
        // otherwise, they only appear once, might be alone in the fragmentainer and can be broken into pages
        bool shouldRepeatHeaderAndFooter =
            input.fragmentainer->allowBreak() and
            max(headerSize.y, footerSize.y) * 4 <= input.fragmentainer->size().y and
            headerSize.y + footerSize.y * 2 <= input.fragmentainer->size().y;

        Au currPositionX{input.position.x};
        Au currPositionY{input.position.y};
        Au startingPositionY = currPositionY;
        currPositionY += spacing.y;

        auto [startAt, stopAt] = computeLayoutIntervals(
            input, shouldRepeatHeaderAndFooter, startAtTable, stopAtTable
        );

        if (shouldRepeatHeaderAndFooter)
            layoutHeaderFooterRows(
                input, fragBuilder,
                startAt,
                currPositionX, currPositionY,
                0,
                numOfHeaderRows
            );

        auto [completelyLaidOut, breakpoint] = layoutRows(
            box, input, fragBuilder,
            startAt, stopAt,
            currPositionX, currPositionY,
            shouldRepeatHeaderAndFooter
        );

        if (input.fragmentainer->isDiscoveryMode() and shouldRepeatHeaderAndFooter) {
            breakpoint.expect().endIdx -= dataRowsInterval.x;
        }

        if (shouldRepeatHeaderAndFooter)
            layoutHeaderFooterRows(
                input, fragBuilder,
                startAt,
                currPositionX, currPositionY,
                grid.size.y - numOfFooterRows,
                numOfFooterRows
            );

        auto size = Vec2Au{
            tableUsedWidth,
            currPositionY - startingPositionY,
        };

        return Output{
            .fragment = fragBuilder.buildBoxFromInput(input, size),
            .size = size,
            .completelyLaidOut = completelyLaidOut,
            .breakpoint = input.fragmentainer->isDiscoveryMode() ? Opt{breakpoint} : NONE,
        };
    }
};

Rc<FormatingContext> constructTableFormatingContext(Box&) {
    return makeRc<TableFormatingContext>();
}

} // namespace Vaev::Layout
