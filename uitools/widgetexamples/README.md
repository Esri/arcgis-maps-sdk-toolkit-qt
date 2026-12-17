# Widget Uitools Examples

Desktop Qt Widgets example application for the ArcGIS Maps SDK for Qt Toolkit.
The shell provides a resizable component list and a map area. Selecting a
component updates the heading and window title. North Arrow opens a dedicated
demo; the other five selections currently display a shared base map.

## North Arrow

The demo connects the Widgets Toolkit NorthArrow to a MapViewWidget. Its compass
tracks map rotation. The Rotation slider changes the heading from 0 to 360
degrees with a numeric readout, and the up-arrow
button resets it to north. Double-clicking the compass also resets north.
The rotation slider and reset button are keyboard accessible.

The demo is created on first selection and retains its map and rotation when
switching to another component and back.

## Requirements

- ArcGIS Maps SDK for Qt 300.3.0, installed and configured.
- Qt 6.8.9 or newer with Core, Gui, OpenGLWidgets, Svg, WebEngineWidgets,
  Widgets, Graphs, and NetworkAuth.
- CMake 3.16 or newer and a compatible C++17 compiler.
- A desktop platform supported by the SDK. macOS requires version 15.0 or newer.

## Build and Run

Open this directory's CMakeLists.txt in Qt Creator, select a compatible desktop
Qt kit, and configure an out-of-source Debug or Release build. Build and run the
WidgetUitoolsExamples target.

The SDK discovery helper uses the SDK's registered installation. An explicit
ArcGISRuntime_ROOT or ArcGISRuntime_DIR can select a different installation.
The Widgets Toolkit is built from the sibling toolkitwidgets directory.

Set ARCGIS_RUNTIME_API_KEY in the application's run environment to an API key
with access to the basemap service. Do not put credentials in source files or
commit local run settings. Without a key, the app logs a warning and the basemap
may not load.
