# -*- coding: utf-8 -*-
"""
THE PING PROJECT
Third itteration combining interpolted static map
with raw dynamic map with selectable layers
@author: lucie
"""

import pandas as pd
import numpy as np
import matplotlib.pyplot as plt
from shapely.geometry import Point
import geopandas as gpd
from scipy.interpolate import griddata
import contextily as cx
import folium as fol
from folium.raster_layers import ImageOverlay

# read CSV file to dataframe
csv_file = 'nighthorse_716_02.csv'
df = pd.read_csv(csv_file)

#create a geodataframe from dataframe
geometry = [Point(xy) for xy in zip(df['Lon'], df['Lat'])]
gdf = gpd.GeoDataFrame(df, geometry=geometry, crs="EPSG:4326")

#create lat/lon grid with lat and lon
grid_lat, grid_lon = np.mgrid[gdf['Lon'].min():gdf['Lon'].max():100j, gdf['Lat'].min():gdf['Lat'].max():100j]

#interpolate depth values
grid_depth = griddata((gdf['Lon'], gdf['Lat']), gdf['Depth'], (grid_lat, grid_lon), method='linear')

# plot interpolated heatmap and save
fig, ax = plt.subplots(figsize=(10, 6))
contour = ax.contourf(grid_lat, grid_lon, grid_depth, levels=100, cmap='gist_rainbow')
plt.axis('off')
plt.savefig('interp_depth.png', bbox_inches='tight', pad_inches=0, transparent=True)

### NO LONGER USED, KEEPING JUST IN CASE}
# Adding a color bar to represent depth
#cbar = plt.colorbar(contour, ax=ax, orientation="vertical")
#cbar.set_label('Depth')
# Adding labels and title
#ax.set_title('Depth Heatmap')
#ax.set_xlabel('Longitude')
#ax.set_ylabel('Latitude')
#cx.add_basemap(ax, crs="EPSG:4326", zoom=19)
# Show the plot
#plt.show()
# Close the figure
#plt.close(fig)

#create heat map from raw depth and GPS data
folmap = gdf.explore(
    column='Depth',             # column legend part of map based on depth
    name ='Raw Depth',          # name of layer
    cmap='gist_rainbow',        # colormap 
    legend=True,                # enable column legend
    legend_kwds=({'caption':'Depth(mm)'}),    # name column legend     
    tooltip=['Depth', 'Lat', 'Lon'],  # show individual point data
    tiles=None,                 # tiles added next to ensure clean layer control menu
    marker_type=('circle_marker'),    # circle marker tested to be best for map
    marker_kwds=({'radius':3,'fill':True}), #radius of 1 = ~0.15m, radius of 2 = ~0.3m, radius of 3 = ~0.4 
    style_kwds=({'fillOpacity':1}),   # ensure filled markers
    max_zoom=22)                # max zoom of MapTiler map being used is 22, that is 2m legend max zoom

#add tile layer, remove layer control from layer
fol.TileLayer(tiles='https://api.maptiler.com/maps/hybrid/256/{z}/{x}/{y}@2x.jpg?key=IlNblI2YJlurIycFGeS1',
              attr='<a href="https://www.maptiler.com/copyright/" target="_blank">&copy; MapTiler</a> <a href="https://www.openstreetmap.org/copyright" target="_blank">&copy; OpenStreetMap contributors</a>',
              control=False,
              max_zoom=22).add_to(folmap)

#add interpolated heatmap to interactive map
img_overlay = ImageOverlay(
    name="Interpolated Depth",
    image='interp_depth.png',
    bounds=[[df['Lat'].min(), df['Lon'].min()], [df['Lat'].max(), df['Lon'].max()]],
    opacity=0.75,
    interactive=True,
    cross_origin=False,
    zindex=1,
    ).add_to(folmap)

#enable layer control for availabe layers
fol.LayerControl().add_to(folmap)

folmap.save('folmap.html')
