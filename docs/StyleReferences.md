# Widget style references

Use the exact names below with `StyleRegistry::create()` or pass one as the
first argument to `WidgetsExample`, for example `WidgetsExample "XP Luna"`.
`ControlsExample` shows fields, selection, progress and scrolling in the same
layout across styles.

| Registry name | Visual reference | Details to compare |
|---|---|---|
| Classic | [Windows 95 dialog](https://www.oocities.org/tbruin3235/dogs/cursor.html), [98.css](https://jdan.github.io/98.css/) | Square corners, raised gray buttons, reversed relief on press, navy progress blocks. |
| XP Luna | [Windows XP scroll bars](https://tipsmake.com/expand-or-collapse-the-scroll-bar-in-windows-xp), [XP.css](https://botoxparty.github.io/XP.css/) | Default blue Luna scheme, cream window, Tahoma, blue scroll grip, green checks and segmented progress. |
| Fluent | [Windows geometry](https://learn.microsoft.com/en-au/windows/apps/design/signature-experiences/geometry), [WinUI controls](https://habr.com/ru/articles/825916/) | Light buttons, subtle corner radii, thin tracks and blue selection. |
| Aqua | [Early Mac OS X Aqua](https://www.complex.com/pop-culture/2011/03/the-10-most-innovative-features-introduced-in-mac-os-x/aqua) | Glossy blue capsules, inset fields and paired scroll buttons at the trailing edge. |
| GNOME Adwaita | [GNOME examples](https://blogs.gnome.org/alicem/2023/06/15/rethinking-adaptivity/), [libadwaita](https://gnome.pages.gitlab.gnome.org/libadwaita/doc/1.3/style-classes.html) | Soft gray buttons, rounded white fields and solid blue checks. |
| KDE Breeze | [Plasma controls](https://kde.org/announcements/plasma/5/5.23.0/), [Breeze Light colors](https://github.com/KDE/breeze/blob/master/colors/BreezeLight.colors) | Thin outlines, light gray window, blue hover borders and tinted selection. |
| Holo Dark | [Android Holo controls](https://y-anz-m.blogspot.com/2011/05/androidholo-theme.html) | Charcoal relief, cyan indicators, underlined fields and a ring around the slider thumb. |
| Material 3 | [Material buttons](https://m3.material.io/components/buttons/overview/), [Material Theme Builder examples](https://www.kamo-it.org/blog/material_theme_buidler/) | Purple filled capsules, tonal surfaces, round radio marks and tinted pressed states. |
| Flat | [Designmodo Flat UI](https://dribbble.com/designmodo/projects/115875-Flat-UI) | Turquoise actions, dark blue text and flat fills. |
| Fusion | [Qt Widgets Gallery](https://doc.qt.io/qt-6/gallery.html) | Compact gray buttons, fine gradients and rectangular slider handles. |
| Brutalism | [Neo-brutalism UI components](https://dribbble.com/shots/21801782-Neo-brutalism-ui-components) | Yellow background, lime controls, black outlines and a hard shadow that disappears on press. |
| Neumorphism | [Neumorphism UI Design](https://www.behance.net/gallery/113196321/Neumorphism-UI-Design) | Opposing light and dark shadows, inset pressed surfaces and blue-to-cyan progress. |
| Glassmorphism | [Kit UI Glassmorphism](https://www.behance.net/gallery/113924121/Kit-UI-Glassmorphism-trend) | Translucent capsules, white highlights and a blue backdrop visible through the surface. |

Qotik draws the controls with `Painter`. The last three references are
individual designs, each representing one interpretation of the style.
All scroll bars retain step buttons, including on platforms where they
would normally be hidden. The OS supplies the window frame and available
fonts. Font substitution and display scaling can change the result.
