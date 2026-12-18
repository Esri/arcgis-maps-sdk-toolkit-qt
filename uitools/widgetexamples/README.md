# Widget Uitools Examples

Desktop Qt Widgets example application for the ArcGIS Maps SDK for Qt Toolkit.
The shell provides a resizable component list and a map area. Selecting a
component updates the heading and window title. Basemap Gallery, Bookmarks View,
and North Arrow open dedicated demos; the other three selections currently
display a shared base map.

## Basemap Gallery

Map, Global Scene, and Local Scene tabs each connect a Widgets Toolkit
BasemapGallery to their own map or scene model. Selecting a gallery item changes
the corresponding view's basemap. Each tab is created on first selection and
retains its selected basemap and viewpoint when switching tabs or demos.

The gallery loads developer basemaps from ArcGIS Online and also requests 3D
basemaps for scene models. Basemap availability depends on the model's spatial
reference and service access. Gallery counts, portal loading errors, and selected
basemap loading errors appear below the controls. The existing Toolkit controller
does not expose basemap-list fetch failures, so those cannot be reported directly
by this demo.

## Bookmarks View

This map-only demo uses the same web map as the Quick BookmarksView example:
ArcGIS Online item `16f1b8ba37b44dc3884afc8d5f454dd2`. Bookmark names and viewpoints
come from that item rather than a separate hard-coded list.

The web map retains its operational layers and bookmarks. Selecting a bookmark
navigates the map through the Toolkit BookmarksView. Its viewpoint and selection
are retained when switching demos. Loading status, bookmark and operational-layer
counts, and model loading errors appear below the view.

## North Arrow

The demo has Map, Global Scene, and Local Scene tabs using MapViewWidget,
SceneViewWidget, and LocalSceneViewWidget respectively. Each view has a Widgets
Toolkit NorthArrow that tracks map rotation or scene camera heading.
The Rotation slider changes the heading from 0 to 360 degrees with a numeric
readout, and the up-arrow
button resets it to north. Double-clicking the compass also resets north.
The rotation slider and reset button are keyboard accessible.

Each view is created on first selection and retains its viewpoint and rotation
when switching tabs or navigating to another component and back. Scene heading
changes preserve the camera's pitch and roll. Slider feedback waits for
navigation to finish and does not override an active drag.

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
