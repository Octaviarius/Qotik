# Qotik roadmap

## Qotik::Gui

The first release target is a Windows window that accepts input and draws
text and custom shapes. **M4 completes the minimum API for starting
Qotik::Widgets.** The library provides widget trees, styles and controls.
Gui M1 through M5 and Widgets M1 through M8 are implemented for Windows. See the [widget design](Architecture.md#widget-design) for
how simple controls share the same MVC approach.

Follow the tables in order. A check mark identifies a completed feature. P0 covers
the Windows minimum, P1 extends drawing and adds Linux support, and P2
covers later capabilities. IDs follow the [project-wide sequence](../AGENTS.md#features).

### Design constraints

- Keep the public API platform-independent and compatible with C++11.
  Share geometry and arithmetic through templates. Keep geometry in Gui.
- Use one Core event loop for GUI events, timers and repaint requests.
  Gui creates no worker threads, locks or blocking waits of its own.
- Select native implementations at build time. Start with Win32, Direct2D,
  DirectWrite and WIC. Use X11, Cairo and Pango for the first Linux port.
  Delegate rasterization, font handling and buffering to platform facilities
  wherever practical.
- Support static and shared builds. Minimize allocations and track binary
  size. Include relevant tests, examples and Doxygen updates with each feature.

### M1 · Library and geometry · P0

| Feature | Deliverable |
|---|---|
| GUI-001 ✓ | Provide an installable `Qotik::Gui` target with automatic module registration, startup, shutdown and symbol exports. |
| GEOMETRY-002 ✓ | Implement `BasicPoint<T>`, `BasicSize<T>`, `BasicRect<T>` and `BasicMargins<T>` with integer and floating-point aliases, arithmetic and explicit narrowing conversions. |

### M2 · Interactive native window · P0

| Feature | Deliverable |
|---|---|
| DISPATCH-003 ✓ | Integrate Win32 message dispatch with Core tasks, wakeups and timer deadlines in the existing event loop. |
| WINDOW-004 ✓ | Create, show, hide, move, resize and close a native window. |
| EVENTS-005 ✓ | Deliver mouse, keyboard, focus, resize and close events to the window. |
| REPAINT-006 ✓ | Coalesce `update()` requests and deliver a deferred `PaintEvent` for the affected area. |

### M3 · Basic drawing · P0

| Feature | Deliverable |
|---|---|
| COLOR-007 ✓ | Represent RGB and RGBA colors and convert between supported representations. |
| PAINT-008 ✓ | Configure strokes and fills with `Pen` and `Brush`. |
| PAINTER-009 ✓ | Draw with a Direct2D-backed `Painter` supporting save, restore, clipping and translation. |
| SHAPES-010 ✓ | Draw lines, rectangles, rounded rectangles, ellipses and polygons. |

### M4 · Custom shapes and text · P0

| Feature | Deliverable |
|---|---|
| PATH-011 ✓ | Build, fill and stroke arbitrary `PainterPath` contours with arcs and Bézier curves. Test whether a point lies inside a path. |
| FONT-012 ✓ | Select system fonts, measure text with `FontMetrics` and draw aligned UTF-8 text through DirectWrite. |
| TARGET-031 ✓ | Let `Painter` draw through a borrowed `PaintTarget` adapter, starting with `Window`. |
| INSET-075 ✓ | Keep focus rings and control borders inside closed contours with `Painter::strokePathInside()`. |

### M5 · Extended drawing · P1

| Feature | Deliverable |
|---|---|
| IMAGE-013 ✓ | Load images through WIC, store them in `Image`, scale them and draw them. |
| TRANSFORM-014 ✓ | Rotate, scale, shear and map coordinates with affine transformations. |
| GRADIENT-015 ✓ | Fill shapes with linear and radial gradients. |
| DPI-016 ✓ | Scale windows and drawing when the display or monitor DPI changes. |
| CURSOR-017 ✓ | Select and apply system cursors. |
| OFFSCREEN-018 ✓ | Adapt `Image` to `PaintTarget` for painting without a visible window. |

### M6 · Linux with X11 · P1

| Feature | Deliverable |
|---|---|
| POLL-019 | Integrate Linux display file descriptors with Core wakeups and timers. |
| X11-020 | Implement native X11 windows and input delivery. |
| CAIRO-021 | Implement the existing `Painter` and `PainterPath` API through Cairo. |
| PANGO-022 | Implement font selection, metrics and text drawing through Pango. |
| CODECS-023 | Load images through system image libraries. |

### M7 · Additional capabilities · P2

| Feature | Deliverable |
|---|---|
| CLIPBOARD-024 | Read and write the system clipboard. |
| ICON-025 ✓ | Select icons by size and state. |
| TEXT-026 | Lay out multiline text with wrapping and selection. |
| IME-027 | Support input methods and text composition. |
| WAYLAND-028 | Add native Wayland window and event support. |
| DRAG-029 | Support drag and drop. |
| TOUCH-030 | Deliver touchscreen input. |

## Qotik::Widgets

Use [simple MVC responsibilities](Architecture.md#widget-design). Widgets compose
virtual style primitives. The style has no registry of widget classes. Each
tree shares a window, one Core loop and a painter per pass. Widgets adds no
worker threads, locks or platform APIs. P0 covers M1 through M5.

### M1 · Library and tree · P0

| Feature | Deliverable |
|---|---|
| WIDGETS-032 ✓ | Install and register `Qotik::Widgets` with a dependency on Gui. |
| WIDGET-033 ✓ | Manage parent ownership and safe reparenting in a widget tree. |
| BOUNDS-034 ✓ | Map local coordinates and handle moves and resizes. |
| STATE-035 ✓ | Represent local and inherited visibility and enabled state. |
| HOST-036 ✓ | Host the root widget in one native `WidgetWindow`. |

### M2 · Painting · P0

| Feature | Deliverable |
|---|---|
| RENDER-037 ✓ | Paint the tree in order with a single `Painter`. |
| CLIP-038 ✓ | Isolate painting with local origins and intersected clips. |
| INVALIDATE-039 ✓ | Map damage to the window and coalesce deferred repaints. |
| STACK-040 ✓ | Raise and lower siblings. |

### M3 · Input · P0

| Feature | Deliverable |
|---|---|
| HITTEST-041 ✓ | Find the topmost widget and its `PartId` in one traversal. |
| MOUSE-042 ✓ | Route local mouse and wheel events and track hovered parts. |
| CAPTURE-043 ✓ | Route drags and releases to the original target and handle cancellation. |
| FOCUS-044 ✓ | Manage keyboard focus within a window. |
| KEYBOARD-045 ✓ | Deliver key events and traverse focus with Tab and Shift+Tab. |

### M4 · Styles · P0

| Feature | Deliverable |
|---|---|
| PALETTE-046 ✓ | Define color roles and state-dependent colors. |
| STYLE-047 ✓ | Inherit application and subtree styles. |
| STYLEREG-076 ✓ | Register and apply named drawing styles independently of the palette. |
| METRICS-048 ✓ | Define spacing and size hints. |
| OUTLINE-049 ✓ | Share primitive outlines between painting and hit testing. |
| PRIMITIVES-050 ✓ | Draw panels, buttons, fields, text, indicators, tracks, handles, progress, arrows, focus and separators. |

### M5 · Controls · P0

| Feature | Deliverable |
|---|---|
| LABEL-051 ✓ | Draw text with configurable alignment. |
| PRESSABLE-052 ✓ | Share pointer and keyboard activation through `Pressable`. |
| BUTTON-053 ✓ | Compose a push button from styled primitives. |
| CHECKBOX-054 ✓ | Add checked state and toggle notifications. |
| DEMO-055 ✓ | Demonstrate live style switching in a standalone example. |

### M6 · Layout · P1

| Feature | Deliverable |
|---|---|
| SIZEPOLICY-056 ✓ | Define size limits and policies. |
| LAYOUT-057 ✓ | Arrange widgets automatically. |
| BOXLAYOUT-058 ✓ | Share horizontal and vertical box layout logic. |
| SPACER-059 ✓ | Support stretch and spacing. |
| GRIDLAYOUT-060 ✓ | Arrange widgets in a grid. |

### M7 · More controls · P1

| Feature | Deliverable |
|---|---|
| RADIO-061 ✓ | Group exclusive radio buttons. |
| FRAME-062 ✓ | Style framed containers. |
| PROGRESS-063 ✓ | Show progress. |
| SLIDER-064 ✓ | Drag a slider handle. |
| SCROLL-065 ✓ | Scroll bars and viewports. |
| LINEEDIT-066 ✓ | Edit single-line text. |
| COMBOBOX-067 ✓ | Select from a drop-down list. |

### M8 · Model and view · P2

| Feature | Deliverable |
|---|---|
| ITEMMODEL-068 ✓ | Define model indices and change notifications. |
| ITEMVIEW-069 ✓ | Define the shared item view. |
| SELECTION-070 ✓ | Track selected items. |
| DELEGATE-071 ✓ | Draw and edit individual items. |
| LISTVIEW-072 ✓ | Display lists. |
| TABLEVIEW-073 ✓ | Display tables. |
| TREEVIEW-074 ✓ | Display trees. |


## Drawing and style redesign

Work through stages 1 to 4 in order. Preserve existing registry names, the
single event loop and C++11 static and shared builds. Check pixel output,
hit geometry, allocations on simple paths and library sizes as the API evolves.

### 1. Gui drawing primitives (P0)

| Feature | Deliverable |
|---|---|
| SHAPE-077 ✓ | Share normalized rectangle, capsule, ellipse, slanted and custom path contours between drawing and picking. |
| PATHCLIP-078 ✓ | Intersect arbitrary paths with the painter clip across transforms and saved states. |
| BOX-079 ✓ | Draw a shape with fill, inside border and opacity, fast paths and visual bounds. Keep layout and widget data out of Box. |

### 2. Style interface (P0)

| Feature | Deliverable |
|---|---|
| STYLEAPI-080 ✓ | Introduce primitive and control dispatch with custom IDs, states, typed options, checked casts without RTTI, metrics, part geometry, hit tests, content sizing and CommonStyle. Use the same control API for sliders and buttons. |

### 3. Inherited appearance (P0)

| Feature | Deliverable |
|---|---|
| PALETTES-081 ✓ | Resolve expanded palettes independently of styles at application, subtree and widget level. Propagate style and palette changes, invalidate layout and paint, and support registered styles. |

### 4. Widget migration (P0)

| Feature | Deliverable |
|---|---|
| CONTROLS-082 ✓ | Initialize options centrally and migrate labels, buttons, toggles, frames, progress, sliders, scrolling, editors, combo boxes, views and delegates. Migrate built-in styles and demos and remove old drawing hooks. |
| INKBOUNDS-083 ✓ | Propagate visual damage outside layout bounds while preserving parent clips and hit areas. |

### 5. Extended graphics (P1 unless noted)

| Feature | Deliverable |
|---|---|
| LAYERS-084 ✓ | Add optional BoxEffects and layered backgrounds including gradients. |
| EDGES-085 ✓ | Support per-side borders and offset outlines. |
| BEVEL-086 ✓ | Draw raised, sunken, ridge and groove relief. |
| SHADOW-087 ✓ | Render and cache inner and outer shadows with spread, offset and blur. |
| IMAGEFILL-088 ✓ | Support original, stretch, contain, cover, tile and nine-slice image fills. |
| WIDGETICON-089 ✓ | Use ICON-025 for state and DPI aware widget icons. |
| BACKDROP-090 ✓ | Add optional backdrop blur (P2). |

### 6. Style gallery (P1 and P2)

Keep the existing flat, Windows Classic, Fusion, Windows Modern and GTK
styles usable during migration. Extend them progressively as effects land.
Include live palette and style switching in the examples.

| Feature | Deliverable |
|---|---|
| THEMES-091 ✓ | Refine flat, Classic and Fusion and add Brutalism (P1). |
| DESKTOP-092 ✓ | Refine Fluent and Adwaita and add Breeze (P1). |
| ANDROID-093 ✓ | Add Holo and Material 3 (P1). |
| GLOSS-094 ✓ | Add XP Luna and Aqua (P2). |
| DEPTH-095 ✓ | Add Neumorphism and Glassmorphism (P2). |
| STYLES-096 ✓ | Remove the rounded, square and slanted presets while retaining their drawing primitives. |
| VIEWSCROLL-097 ✓ | Show a proportional vertical scroll bar in overflowing lists, tables and trees. |
| POPSCROLL-098 ✓ | Add a draggable scroll bar to overflowing combo box popups. |
| ARROWS-099 ✓ | Add step buttons to both ends of horizontal, vertical and popup scroll bars. |
| NAMES-100 ✓ | Use the same thirteen style names in the registry, examples and documentation. |
| LUNA-101 ✓ | Restore Luna blue scroll controls, cream panels, green progress and compact field metrics. |
| DESKTOP-102 ✓ | Match desktop button, indicator, slider and scroll styling to the selected system references. |
| MOBILE-103 ✓ | Refine Holo Dark and Material 3 typography, touch states and indicators. |
| GENERAL-104 ✓ | Use a flat turquoise palette and restore Fusion relief, range tracks and selection marks. |
| SURFACES-105 ✓ | Refine the hard, inset and translucent surfaces using the gallery references. |
| DETAILS-106 ✓ | Restore legacy Windows arrow and tree marks and use preferred control sizes in the gallery. |
