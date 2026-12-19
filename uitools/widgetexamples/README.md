# Widget Uitools Examples

Desktop Qt Widgets example application for the ArcGIS Maps SDK for Qt Toolkit.
The shell provides a resizable examples pane beside the demo area, with
40-pixel minimum rows. A fixed header contains the chevron toggle, Examples
label, and current demo title. The toggle stays in place when the pane is
hidden and restores its previous width when space permits. Its matching
chevron icons use the button text color, with tooltips and accessible labels.
Selecting an example leaves the pane open and updates the heading and window
title. Switching examples preserves previously created demo pages.
Basemap Gallery, Bookmarks View, Coordinate Conversion, Floor Filter,
North Arrow, and Overview Map open dedicated demos.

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

Like the Quick example, the BookmarksView sits over the map at the top-left,
with 10-pixel margins. The inset is 280 pixels wide and fits its bookmark rows,
up to 240 pixels high, scrolling longer lists rather than consuming the map's
full height or reserving a separate side pane.

The web map retains its operational layers and bookmarks. Selecting a bookmark
navigates the map through the Toolkit BookmarksView. Its viewpoint and selection
are retained when switching demos. Loading status, bookmark and operational-layer
counts, and model loading errors appear below the view.

## Coordinate Conversion

Map, Global Scene, and Local Scene tabs use the ArcGIS Community basemap,
matching the Quick CoordinateConversion example. Each view has an independent
Widgets Toolkit CoordinateConversion with its standard coordinate formats,
capture mode, coordinate editing, zoom, flash, and result context menu.

Capture is enabled initially. Selecting a point populates the standard formats
and updates one red X graphic. Flash uses a separate graphics overlay that fades
for 750 milliseconds and is then hidden. Both graphics are positioned by the
SDK renderer, not by QWidget painting over the native view.

Map Zoom to centers the selected point at 1:10,000. Scene Zoom to uses the
Toolkit controller's camera navigation. Both actions stay disabled until a
point is selected. Shared Toolkit components are unchanged.

Views are created on first selection and retain their viewpoint and conversion
state when switching tabs or demos. Model loading errors appear below the view.
Basemap access uses the application's existing API key environment setting.

## Floor Filter

This map-only demo uses the same floor-aware web map as the Quick FloorFilter
example: ArcGIS Online item `f133a698536f44c8884ad81f80b6cfc7`. The Widgets
Toolkit FloorFilter sits in a 300-by-360 inset at the top-left of the native
MapViewWidget, with 10-pixel margins.

The existing control provides site and facility filtering, level selection,
and zoom navigation. Its controller manages floor visibility and automatic
selection as the map viewpoint changes. The map and selected floor are retained
when switching examples. Map loading errors appear below the view.

The Widgets FloorFilter Zoom button is connected to its existing controller:
it targets the selected site on Sites, or the selected facility on Facilities
and Levels. This fixes the previously unconnected button in the shared widget.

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

## Overview Map

Map, Global Scene, and Local Scene tabs each connect a Widgets Toolkit
OverviewMap to their own native view. Like the Quick example, the overview is
a 300-by-200 inset at the top-left, with 10-pixel margins. The main view uses
the ArcGIS Community basemap and the overview uses the Toolkit's Topographic
basemap. Both require the application's existing API key setting.

The Toolkit synchronizes navigation between the inset and main view. A red
polygon represents the visible map area; scene views use a center crosshair.
Each tab is created on first selection and retains its state when switching
tabs or demos. Main model loading errors appear below the view.

Widgets `MapViewToolkit` now selects the native `MapViewWidget`, including the
OverviewMap inset, so it shares the main view's renderer. Quick builds retain
their existing `MapQuickView` alias.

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
