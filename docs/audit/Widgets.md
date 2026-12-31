# Widgets, styles and dispatch

[Measurements and implementation order](../PerformanceAudit.md) · [File and class catalog](Catalog.md) · [Models, text and layout](Views.md)

## Layout and input

### Tab strips

[TabBar.cpp](../../widgets/src/TabBar.cpp#L5) computes a new arrangement
after each insertion into a nonempty strip. The first insertion also selects
the first page. With a nonzero rectangle, lines 58–118 allocate fresh widths
and measure every caption. Even when empty geometry skips measurement, each
call still writes the bounds vector. A strip built one tab at a time makes
N(N+1)/2 caption measurements. For 256 distinct captions this is 32,896
measurements, many beyond the 32-line FIFO. The resize, selection and
size-hint paths can also repeat this work.

Cache natural widths alongside captions. Maintain a running total and dirty
range, and calculate the visible interval on demand from the selected tab,
scroll anchor and available width. Use prefix sums for long strips only if
the visible walk remains expensive. A change to the effective font or padding
invalidates widths. Selection alone should leave them intact. Keep integer
space distribution, current selection, navigation buttons and immediate
tabRect queries stable. Coordinate updates with TabWidget and StackedWidget
to avoid replacing one quadratic loop with another.

[Menu.cpp](../../widgets/src/Menu.cpp) and [ComboBox.cpp](../../widgets/src/ComboBox.cpp)
already stop painting at the visible boundary. Menu entry, unlike combo
popup placement, scans the full level for its maximum width. On large menus,
cache width by caption, icon, style and font generation, with lazy recomputation
only if the widest entry shrinks. Preserve keyboard and pointer selection
when actions mutate. A highlight change currently requests the whole window.
Measure damage before changing the overlay contract.

### Tree depth and event frequency

- [WidgetWindow::route](../../widgets/src/WidgetWindow.cpp#L205) tests captured
  pointer coordinates against each ancestor. Each mapFromWindow restarts
  a walk to the root. The worst case for depth D is quadratic even though
  picking already rejects out-of-bounds children cheaply. Compute the local
  point once, then add each child's origin when advancing to its parent.
  Test negative child coordinates, overlays, clipped parents, release outside
  and handlers that destroy or move the target.
- Focus traversal and mnemonic lookup visit up to N widgets. Each effective
  enabled or visible check can traverse D parents. Pass inherited flags down
  the traversal for O(N) work, leaving arbitrary public queries unchanged.
  The shortcut list uses weak handles with a linear first match. Keep that
  ordering and only consider indexing after measuring large binding sets.
- [Widget.cpp](../../widgets/src/Widget.cpp#L202) maps coordinates, resolves
  inherited state, locates the host and walks ancestor clips separately.
  Repeated updates can perform several walks for a single paint request.
  Geometry changes must still invalidate both old and new bounds. Reordering
  children costs O(siblings) and changes hit priority and layout order.

## Painting and state

A small clip still reaches each sibling through
[Widget::render](../../widgets/src/Widget.cpp#L267). It computes visual bounds
before rejecting a miss. Theme decoration can assemble shadow descriptors
during bounds measurement. For mostly static trees, retain a conservative
paint envelope per widget, dirtied on content, bounds, press, hover, focus,
style or palette changes. A custom renderer with external mutable state needs
an explicit invalidation path. A stale envelope can drop shadows or leave
old pixels on screen. A spatial index would add rebuild cost on every resize.
Measure visited widgets, rejected bounds and damaged pixels before adding one.

[WidgetWindow::render](../../widgets/src/WidgetWindow.cpp#L81) starts with a
window-background fill and consumes pending layout before drawing children.
A single pending flag coalesces requests but the eventual traversal still
visits visible descendants. A dirty-subtree approach must propagate constraint
changes upward and actual size changes downward. Track the number of visits
in a cold layout, repeated stable resize, caption replacement and hidden-page
switch. Fix the stale preferred-size case before introducing more caches.

Global style changes traverse roots and descendants until an explicit
override stops inheritance. Effective palette resolution may climb the
parent chain again. Prefer one top-down propagation of resolved state during
a large switch. Keep local overrides and handle callbacks that change the
tree. StyleRegistry uses a sorted map for thirteen built-ins. Its factory
lookup is outside the hot paint loop.

## Style work

[CommonStyle](../../widgets/src/CommonStyle.cpp) dispatches controls into
primitives. The option cast checks a type tag. A constant-sized part switch
or virtual call is a poor first target compared with shaping, rasterization
and native flushes. The thirteen styles share mechanisms but have different
pixel budgets.

- Classic and Fusion use their own bevel, gradient and stroke paths.
  Stateless movement of the pointer can change the frame without changing
  the text. Separate the face from the label and focus indication.
- Luna, Aqua, Holo and Material use decorations and state-specific layers.
  Fluent, Adwaita, Breeze, Flat and Brutalism differ in borders, radii,
  colors and offsets. Decoration::shade copies stops and builds a background
  list. Profile allocation traffic before changing the Box representation.
- Neumorphism and Glassmorphism depend on mask size and backdrop sampling.
  Retain storage under a byte limit. A cached opaque surface is unsafe over
  a changing backdrop. Check partial repaint across distant glass controls.

## Ownership and notification

Pressable routes multiple activation sources through one state machine.
Keep the accepted, cancelled, disabled, hidden and focus-loss paths distinct.
Button and CheckBox use property subscriptions. RadioGroup remembers a
single selected button and ActionGroup remembers a selected action. Neither
requires an all-member search on normal activation. Action, ToolButton,
MenuBar and ToolBar can propagate a single caption change through multiple
controls. Count repeated geometry invalidations before deferring callbacks.
Preserve immediate query results, notification order and synchronous removal
of a control by a listener. Dialog, MessageBox and InputDialog already use
event-driven completion. Keep them off the paint and polling paths.
