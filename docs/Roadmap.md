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
| CLIPBOARD-024 ✓ | Read and write the system clipboard. |
| ICON-025 ✓ | Select icons by size and state. |
| TEXT-026 ✓ | Lay out multiline text with wrapping and selection. |
| IME-027 ✓ | Support input methods and text composition. |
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

## Desktop application roadmap

Stages 1 through 5 form the application baseline. Stages 6 through 10
expand controls and platform support. Linux and macOS can progress
independently of widget work. Existing Gui IDs below refer to their
original entries above. Track their status there.

Keep the API portable and use C++11 templates where behavior is shared.
Use Core events for input, dialogs and animation. Do not start GUI threads,
wait for input or run nested event loops. Prefer OS services and keep
platform code in Gui. Follow the existing MVC split and support all thirteen
styles as each control lands. Use one branch per feature.

### Stage 1 - Commands and interaction (P0)

| Feature | Deliverable |
|---|---|
| SHORTCUT-107 ✓ | Match window shortcuts and exact modifier combinations. |
| ACTION-108 ✓ | Share command text, icons, state, shortcuts and activation. |
| ACTIONGROUP-109 ✓ | Coordinate mutually exclusive actions. |
| MNEMONIC-110 ✓ | Activate mnemonic targets with Alt. |
| POPUP-111 ✓ | Share popup placement, focus and dismissal. |
| TOOLTIP-112 ✓ | Show delayed contextual hints. |
| CONTEXT-113 ✓ | Route context requests from the mouse and keyboard. |
| See CLIPBOARD-024 | System clipboard. |

### Stage 2 - Application shell (P0)

| Feature | Deliverable |
|---|---|
| SEPARATOR-114 ✓ | Draw horizontal and vertical separators. |
| MENU-115 ✓ | Present action menus and nested submenus. |
| MENUBAR-116 ✓ | Navigate top-level menus. |
| TOOLBUTTON-117 ✓ | Present actions as compact icon buttons. |
| TOOLBAR-118 ✓ | Arrange tool buttons and separators. |
| STATUSBAR-119 ✓ | Show transient messages and permanent indicators. |
| MAINWINDOW-120 ✓ | Arrange a central widget, menu, toolbars and status bar. |

### Stage 3 - Asynchronous dialogs (P0)

| Feature | Deliverable |
|---|---|
| MODAL-121 ✓ | Manage window modality without nested event loops. |
| DIALOG-122 ✓ | Deliver accept, reject and close results through signals. |
| DIALOGBOX-123 ✓ | Arrange standard dialog actions by role. |
| MESSAGEBOX-124 ✓ | Show information, questions and errors. |
| FILEDIALOG-125 ✓ | Request native open and save dialogs asynchronously. |
| INPUTDIALOG-126 ✓ | Collect a value and signal the result. |

### Stage 4 - Containers and layouts (P0)

| Feature | Deliverable |
|---|---|
| GROUPBOX-127 ✓ | Frame a group with a caption. |
| FORMLAYOUT-128 ✓ | Align labels and fields in a form. |
| STACKLAYOUT-129 ✓ | Lay out a stack with one visible page. |
| STACKED-130 ✓ | Manage pages and the current index. |
| SPLITTER-131 ✓ | Resize adjacent panes interactively. |
| TABBAR-132 ✓ | Navigate selectable tabs. |
| TABSCROLL-215 ✓ | Fit whole tab labels and navigate overflow with arrows and wheel. |
| TABWIDGET-133 ✓ | Bind tabs to stacked pages. |
| SCROLLFIT-134 ✓ | Derive scroll extents from content. |

### Stage 5 - Text editing (P0)

| Feature | Deliverable |
|---|---|
| See TEXT-026 ✓ | Multiline layout and selection. |
| TEXTCURSOR-135 ✓ | Track text positions and selection. |
| TEXTMODEL-136 ✓ | Share an editable text model. |
| UNDO-137 ✓ | Undo and redo edits. |
| TEXTSELECT-138 ✓ | Select text with the mouse and keyboard. |
| TEXTCLIP-139 ✓ | Cut, copy and paste text. |
| LINEINPUT-140 ✓ | Support placeholders, read-only and password modes and length limits. |
| VALIDATOR-141 ✓ | Validate input before committing. |
| INPUTMASK-142 ✓ | Apply text input masks. |
| See IME-027 ✓ | Text composition. |
| TEXTEDIT-143 ✓ | Edit multiline text. |

### Stage 6 - Standard controls (P1)

| Feature | Deliverable |
|---|---|
| TOGGLE-144 ✓ | Make buttons checkable. |
| BUTTONMENU-145 ✓ | Attach menus to buttons. |
| TRISTATE-146 ✓ | Support partially checked boxes. |
| SWITCH-147 ✓ | Present a sliding toggle. |
| SPINBOX-148 ✓ | Step and edit numeric values with `SpinBox<T>`. |
| MODELAPI-264 ✓ | Give each list, table and tree an editable default model. Expose structural edits through ItemModel. |
| COMBOMODEL-149 ✓ | Use the same model contract for combo boxes, including external models and the existing setItems API. |
| COMBOEDIT-150 | Edit combo box text. |
| COMPLETER-151 | Suggest matching entries during input. |
| BUSY-152 | Show indeterminate progress. |
| IMAGEVIEW-153 | Display, pan and zoom an image. |
| LABELTEXT-154 | Support wrapping, selection and links in labels. |

### Stage 7 - Model and view extensions (P1)

| Feature | Deliverable |
|---|---|
| ROLES-155 | Provide item data roles for icons, colors and state. |
| SELECTION-156 | Separate the selection model from the view. |
| MULTISELECT-157 | Select multiple items with Ctrl and Shift. |
| HEADERVIEW-158 | Display row and column headers. |
| COLUMNS-159 | Resize and reorder columns. |
| HSCROLL-160 | Scroll views horizontally. |
| TREECOLUMNS-161 | Show multiple columns in trees. |
| TREELINES-162 | Draw hierarchy guides. |
| PROXYMODEL-163 | Map indexes through a proxy model. |
| SORTFILTER-164 | Sort and filter model data. |
| EDITORS-165 | Use custom cell editors. |
| LAZYMODEL-166 | Fetch model data on demand. |
| VIRTUALIZE-167 | Limit work to visible items on large models. |
| See DRAG-029 | System drag and drop. |
| ITEMDRAG-168 | Drag and drop items between views. |

### Stage 8 - Styling and gallery (P1)

| Feature | Deliverable |
|---|---|
| STYLEMETRICS-169 | Expose metrics for the new controls. |
| STYLEPARTS-170 | Share part geometry between painting and hit testing. |
| STYLESTATES-171 | Unify interaction states across controls. |
| STANDARDICON-172 | Supply standard action and dialog icons. |
| ANIMATION-173 | Drive animation with Core timers. |
| TRANSITION-174 | Animate hover, press and check changes. |
| DARKPALETTE-175 | Provide light and dark style palettes. |
| SYSTEMTHEME-176 | Read the system appearance and colors. |
| STYLEGALLERY-177 ✓ | Exercise all controls and styles in an interactive gallery. |
| PAGES-216 ✓ | Demonstrate controls on ten interactive tabs and test all pages at four scales. |
| NAVSTYLE-217 ✓ | Draw tab surfaces and toolbar actions in the selected theme. |
| THUMB-218 ✓ | Match slider thumb dimensions, contours and picking to each theme. |

### Stage 9 - Linux (P1)

| Feature | Deliverable |
|---|---|
| See POLL-019 | Display event polling. |
| See X11-020 | X11 windows. |
| See CAIRO-021 | Cairo painting. |
| See PANGO-022 | Pango text. |
| See CODECS-023 | System image codecs. |
| LINUXDPI-178 | Handle monitor scaling on Linux. |
| LINUXINPUT-179 | Integrate cursors, clipboard and input methods. |
| LINUXDIALOG-180 | Use system dialogs on Linux. |
| See WAYLAND-028 | Wayland windows. |

### Stage 10 - macOS (P1)

| Feature | Deliverable |
|---|---|
| APPLELOOP-181 | Integrate the system run loop with Core. |
| COCOA-182 | Deliver AppKit windows and events. |
| QUARTZ-183 | Draw through Core Graphics. |
| CORETEXT-184 | Lay out and render text with Core Text. |
| IMAGEIO-185 | Use system image codecs. |
| RETINA-186 | Handle Retina scale changes. |
| APPLEINPUT-187 | Integrate clipboard, cursors and input methods. |
| APPLEDIALOG-188 | Use native macOS dialogs. |
| APPLEMENU-189 | Integrate the application menu. |

### Stage 11 - Additional controls (P2)

| Feature | Deliverable |
|---|---|
| DIAL-190 | Adjust values with a rotary control. |
| CALENDAR-191 | Navigate and select calendar dates. |
| DATEEDIT-192 | Edit dates. |
| TIMEEDIT-193 | Edit times. |
| DATETIME-194 | Edit date and time together. |
| COLORBUTTON-195 | Choose a color from a button. |
| COLORDIALOG-196 | Show a color chooser. |
| FONTDIALOG-197 | Show a font chooser. |
| TOOLBOX-198 | Expand and collapse sections. |
| RANGESLIDER-199 | Adjust both ends of a range. |
| SEARCHEDIT-200 | Edit and clear a search query. |
| BUSYINDICATOR-201 | Show a loading indicator. |

### Stage 12 - Advanced workspaces (P2)

| Feature | Deliverable |
|---|---|
| DOCK-202 | Dock a panel in a main window. |
| DOCKLAYOUT-203 | Move and arrange docked panels. |
| WINDOWSTATE-204 | Save and restore window layouts. |
| TABMOVE-205 | Reorder and detach tabs. |
| WIZARD-206 | Navigate multi-step dialogs. |
| TRAY-207 | Show a notification area icon. |
| NOTIFICATION-208 | Deliver system notifications. |

### Stage 13 - Platform services (P2)

| Feature | Deliverable |
|---|---|
| See TOUCH-030 | Touch events. |
| GESTURES-209 | Recognize touch gestures. |
| ACCESSIBILITY-210 | Expose accessible roles, names and actions. |
| SCREEN-211 | Enumerate displays and available work areas. |
| FULLSCREEN-212 | Switch windows to full screen. |
| PRINT-213 | Print through the system. |
| PDF-214 | Render Painter output to PDF through system facilities. |

### Performance priorities

Check each change against the same Release benchmarks and reference pixels.

| Priority | Feature | Deliverable |
|---|---|---|
| 1 | STROKE-219 ✓ | Reuse exact inner stroke geometry for repeated contours. |
| 2 | SIZEHINT-220 ✓ | Reuse preferred sizes until content or layout constraints change. |
| 3 | TEXTCACHE-221 ✓ | Reuse measurements and shaped single lines in the text engine. |
| 4 | UPLOAD-222 ✓ | Avoid repeated bitmap uploads during painting. |
| 5 | BRUSH-223 ✓ | Reuse Direct2D gradient resources on the same target. |
| 6 | CONTOUR-224 ✓ | Share exact built-in shape contours between paints. |
| 7 | BLUR-225 ✓ | Reuse scratch surfaces when blurring backdrops. |
| 8 | PAINTSTATE-226 ✓ | Restore native painter state without rebuilding unchanged clips. |
| 9 | TIMERS-227 ✓ | Avoid repeated tree searches for timers posted in deadline order. |
| 10 | PICK-228 ✓ | Reject out-of-bounds children before descending into the widget tree. |

### Performance audit follow-up

All eight stages are complete. The [measured results](OptimizationResults.md)
cover each change, the Fusion cache follow-up and an interleaved comparison
of the original and final libraries with Qt.

Use the [profiled workloads](PerformanceAudit.md) for each stage. Compare
each feature with its predecessor and the corresponding Qt workload where
available. Keep reference pixel checks independent of timing. Do not trade
event ordering, layout correctness or native rendering fidelity for speed.

| Stage | Feature | Deliverable |
|---|---|---|
| 1 | REFLOW-229 ✓ | Update internal editor layout before notifying external observers. |
| 1 | VISIBILITY-230 ✓ | Measure hidden pages without dropping locally visible descendants. |
| 2 | TREEROWS-231 ✓ | Avoid full tree refresh on live appends and support batched loading. |
| 2 | TABWIDTH-232 ✓ | Maintain natural tab widths and limit arrangement to visible captions. |
| 2 | ROOTS-243 ✓ | Reserve root storage on initial attachment and defer stack allocation until descent. |
| 2 | ROWKEYS-244 ✓ | Index consecutive visible keys directly, retaining a sparse map for exceptions. |
| 3 | PARAGRAPHS-233 ✓ | Reuse paragraph layout during multiline edits, preserving cursor and selection. |
| 4 | FACE-234 ✓ | Reduce repeated Fusion face rasterization with exact DPI and compositing checks. |
| 4 | REUSE-242 ✓ | Prevent repeated raster allocation when Fusion button appearances exceed the cache. |
| 5 | RETIRE-235 ✓ | Retire one-shot and stale connections without repeated vector erases. |
| 6 | WAKE-236 ✓ | Avoid redundant timer wakeups while preserving ordering and cancellation. |
| 7 | ADMISSION-237 ✓ | Admit reusable images against a total pixel budget. |
| 7 | TEXTWIDTH-238 ✓ | Keep short-text measurement predictable beyond the layout cache capacity. |
| 8 | CELLS-239 ✓ | Bound row and column work by the damaged viewport. |
| 8 | ROUTE-240 ✓ | Avoid repeated parent walks during pointer capture. |
| 8 | BLURAREA-241 ✓ | Avoid whole-window damage from disjoint blur dependencies. |

### Remaining rendering and text costs

See [rendering and text results](RenderingResults.md) for the per-change
measurements, memory checks and remaining costs.

Compare each change with the preceding revision and Qt. Include varied
input, cold rendering and steady reuse. Keep the reference pixel buffer
and exercise native fallbacks separately from timed runs.

| Feature | Deliverable |
|---|---|
| RASTER-245 ✓ | Skip empty software draw sessions and write solid backgrounds without a native command batch. |
| RESAMPLE-246 ✓ | Reuse verified opaque resampling results for repeated software image draws. |
| INTERIOR-247 ✓ | Limit Fusion item view decoration to the damaged part of the frame. |
| SHORTTEXT-248 ✓ | Reduce layout work after local changes in short multiline documents. |
| CYRILLIC-249 ✓ | Extend paragraph layout reuse to Cyrillic while retaining native shaping. |
| BRUSHES-250 ✓ | Reduce repeated border and gradient construction for varying Fusion faces. |
| PATCHES-251 ✓ | Write opaque integer rectangles without a native draw submission. |
| FIELDS-252 ✓ | Reuse stable Fusion field backgrounds while keeping text and selection dynamic. |
| RETENTION-253 ✓ | Grow native stroke and gradient caches only when recently evicted keys recur. |

### Stability and rendering follow-up

See the [Windows rendering follow-up](RenderingFollowUp.md) for the
per-change measurements and independent comparison with Qt.

The rendering baseline is `790f938`. On MinGW GCC 15.2, `core.Task` failed
or timed out when a worker finished during coroutine startup. The
[GCC frame lifetime issue](https://gcc.gnu.org/bugzilla/show_bug.cgi?id=127320)
is handled in Task.h. The new test drains the worker before checking
results, exceptions, dropped observers and cancellation.

| Priority | Work | Acceptance |
|---|---|---|
| P0 | Task completion ✓ | Reproduce the crash and the stalled result across two loops. Add a bounded regression test and verify cancellation, exceptions and thread affinity. |
| P0 | Stress ✓ | Check every exit status in 48 TaskTest runs and 40 isolated runs of the 1,000-task workload. |
| P0 | Build matrix ✓ | Pass MinGW static Debug, MinGW shared Release and both MSVC Release variants. Rebuild clients of TextEdit and check the static gallery. |
| P0 | Rendering report ✓ | Verify 852 comparisons, 71 paired workloads and 104 reference renders per build. Link the results from the roadmap and benchmarks. |
| P1 | FIRSTDRAW-254 ✓ | Separate first-use graphics and font initialization. Reuse matching stroke geometry across new targets. |
| P1 | FACES-255 ✓ | Reduce Fusion face cost across the four-to-five appearance boundary. Check 40 and 240 variants and memory use. |
| P1 | CELLPAINT-256 ✓ | Reduce work for a single clipped table cell. Measure the fill, frame and delegate separately. |
| P1 | FIELDPAINT-257 ✓ | Reduce steady field repaint time. Compare short and warmed runs with text, selection and caret changes. |
| P1 | SCALING-258 ✓ | Reduce scaling cost when the output width or source pixels change. Keep repeated draws fast. |
| P1 | SMALLFACES-260 ✓ | Reduce the cost of filling the Fusion cache on short runs. Measure the first five frames separately. |
| P2 | Resume Widgets ✓ | Add BUTTONMENU-145, TRISTATE-146, SWITCH-147 and SPINBOX-148 to the style gallery. |
| P2 | Continue Widgets | Resume stage 6 at COMBOEDIT-150, then continue stages 7 and 8 using the existing IDs. |

For each optimization compare the preceding build, the new build and Qt
on identical inputs. Record cold and warm timings, changing inputs, memory
and binary sizes. Match reference pixels across 13 styles, four scales
and two passes. Compare window damage only under equivalent visibility.

FIRSTDRAW-254 shares exact inner strokes between targets that use the
same Direct2D factory. The first draw on a fresh target benefits when a
matching contour was already drawn. The first occurrence in a new process
still pays for both native geometry intersections and font initialization.

| Open follow-up | Acceptance |
|---|---|
| COLDSTART-259 | Reduce first field draw time in a fresh process without preloading work outside the timed interval. |
| FACEPRESSURE-261 | Reduce the cost of 240 distinct faces and track private memory under churn. |
| CELLEDIT-262 | Reduce repaint time with changing cell text, selection and background. |
| FACESTART-263 | Close the remaining 5–7% gap on frames with 0–32 captions and reduce the first-frame cost of early capture. |

### Stage 14 - Continuous verification

- Exercise each control, keyboard navigation, focus, cancellation and ownership.
- Compare renders in every style at 100%, 125%, 150% and 200% scale.
  Check clipping, damage bounds and pointer picking.
- Measure painting and event throughput, allocations, memory use and binary sizes.
- Test static and shared builds on Windows, Linux and macOS as backends land.
- Keep Doxygen and runnable examples current. These checks do not reserve feature IDs.
