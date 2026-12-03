# -*- coding: utf-8 -*-
"""
Plot the filtered GNSS readings of a rover on an interactive satellite map.

Install once (in the Spyder console):   %pip install folium
Output: <rover_name>_filtered_map.html  (opens in your web browser; pan and zoom freely)

Imagery: Esri World Imagery (free satellite tiles, attribution included below).
Check Esri's terms of use for your type of use.
"""
import os
import webbrowser

import pandas as pd
import folium
from branca.colormap import LinearColormap

MAKE_SATELLITE_MAP = True        # set to False to skip the map
OPEN_MAP_IN_BROWSER = True       # set to False if you process many rovers at once

ESRI_IMAGERY_URL = ("https://server.arcgisonline.com/ArcGIS/rest/services/"
                    "World_Imagery/MapServer/tile/{z}/{y}/{x}")
ESRI_ATTRIBUTION = ("Tiles &copy; Esri &mdash; Source: Esri, Maxar, Earthstar Geographics, "
                    "and the GIS User Community")


def plot_filtered_on_satellite_map(rover_name, df_filtered, ref_lat=None, ref_lon=None,
                                   output_html=None, open_browser=OPEN_MAP_IN_BROWSER):
    """
    df_filtered : filtered readings with 'ts', 'latitude' and 'longitude' columns
                  (call it on the output of apply_filters, before resample_df).
    ref_lat/ref_lon : the rover reference point; shown as a star marker if given.
    Returns the path of the saved HTML file, or None if there was nothing to plot.
    """
    if df_filtered is None or df_filtered.empty:
        print(f"[{rover_name}] No filtered readings to plot on the map.")
        return None

    pts = df_filtered[['ts', 'latitude', 'longitude']].dropna().copy()
    pts['ts'] = pd.to_datetime(pts['ts'])
    pts = pts.sort_values('ts')

    # Satellite base map (no default tiles). Tiles beyond zoom 19 are stretched, not re-fetched.
    m = folium.Map(location=[pts['latitude'].median(), pts['longitude'].median()],
                   zoom_start=19, max_zoom=22, tiles=None, control_scale=True)
    folium.TileLayer(tiles=ESRI_IMAGERY_URL, attr=ESRI_ATTRIBUTION,
                     name='Esri World Imagery', max_native_zoom=19, max_zoom=22).add_to(m)

    # Colour each reading by how many days after the first reading it was taken.
    t0, t1 = pts['ts'].min(), pts['ts'].max()
    n_days = max((t1 - t0).total_seconds() / 86400, 1e-6)
    cmap = LinearColormap(['#2ecc71', '#f1c40f', '#e67e22', '#e74c3c'],
                          vmin=0, vmax=n_days,
                          caption=f"{rover_name}: days since {t0:%Y-%m-%d %H:%M}")

    layer = folium.FeatureGroup(name='Filtered readings')
    for ts, lat, lon in pts.itertuples(index=False):
        colour = cmap.rgb_hex_str((ts - t0).total_seconds() / 86400)
        folium.CircleMarker(location=[lat, lon], radius=3, color=colour, weight=0.5,
                            fill=True, fill_color=colour, fill_opacity=0.85,
                            tooltip=f"{ts:%Y-%m-%d %H:%M}").add_to(layer)
    layer.add_to(m)

    bounds = [[pts['latitude'].min(), pts['longitude'].min()],
              [pts['latitude'].max(), pts['longitude'].max()]]
    if ref_lat is not None and ref_lon is not None and pd.notna(ref_lat) and pd.notna(ref_lon):
        folium.Marker(location=[ref_lat, ref_lon], tooltip='Reference point',
                      icon=folium.Icon(color='blue', icon='star')).add_to(m)
        bounds = [[min(bounds[0][0], ref_lat), min(bounds[0][1], ref_lon)],
                  [max(bounds[1][0], ref_lat), max(bounds[1][1], ref_lon)]]

    cmap.add_to(m)
    folium.LayerControl().add_to(m)
    m.fit_bounds(bounds, max_zoom=20)

    path = os.path.abspath(output_html or f"{rover_name}_filtered_map.html")
    m.save(path)
    print(f"[{rover_name}] Satellite map of {len(pts)} filtered readings saved to {path}")
    if open_browser:
        webbrowser.open('file://' + path)
    return path
