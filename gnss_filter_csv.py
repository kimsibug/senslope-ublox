# -*- coding: utf-8 -*-
"""
Created on Fri Sep 13 14:29:21 2024
Edited to read from local CSV files instead of a MySQL database.

@author: nichm
edited by: khs
"""

import os
import math
import pandas as pd
import numpy as np
from pyproj import Transformer



DATA_DIR = r"C:\Users\kimha\OneDrive\Desktop\ublox kim\New folder" 
ROVER_NAME = "blcua"                     
GNSS_CSV_PATTERN = os.path.join(DATA_DIR, "GNSS_{rover_name}_raw.csv")
REFERENCE_POINT_CSV = os.path.join(DATA_DIR, "rover_reference_point.csv")
#ALERTS_OUTPUT_CSV = os.path.join(DATA_DIR, "ublox_alerts.csv")
FILTERED_OUTPUT_CSV = os.path.join(DATA_DIR, "GNSS_{rover_name}_mean_filtered.csv")

# Define the projection for WGS84 and UTM Zone 51N
transformer = Transformer.from_crs("epsg:4326", "epsg:32651", always_xy=True)



def sanity_filters(df, hacc=0.0141, vacc=0.0141):
    df['msl'] = np.round(df['msl'], 3)
    df = df[(df['fix_type'] == 2) & (df['sat_num'] > 20)]

    if df.empty:
        return df

    df = df[(df['hacc'] == hacc) & (df['vacc'] <= vacc)]
    return df.reset_index(drop=True).sort_values(by='ts', ascending=True, ignore_index=True)


def outlier_filter_for_latlon(df, freq='30min', rolling_window='12h', threshold=1.4):
    """
    Apply outlier filtering on latitude and longitude data using rolling statistics.

    Parameters:
    - df: DataFrame containing 'easting', 'northing', and 'distance_cm' columns.
    - freq: Resampling frequency (default is '30min').
    - rolling_window: Rolling window size as a time period (default is '12h').
    - threshold: Threshold multiplier for the rolling standard deviation (default is 1.4).

    Returns:
    - Filtered DataFrame with outliers removed.
    """

    df = df.set_index('ts').resample(freq).mean().reset_index()

    rolling_window_rows = int(pd.Timedelta(rolling_window) / pd.Timedelta(freq))  # 24 window size
    if len(df) < rolling_window_rows:
        print("DataFrame length is less than the rolling window size. Returning unfiltered DataFrame.")
        return df

    df = df.dropna(subset=['easting', 'northing', 'distance_cm'])
    rolling_mean = df[['easting', 'northing', 'distance_cm']].rolling(window=rolling_window_rows, min_periods=1).mean()
    rolling_std = df[['easting', 'northing', 'distance_cm']].rolling(window=rolling_window_rows, min_periods=1).std()
    for col in ['easting', 'northing', 'distance_cm']:
        upper_limit = rolling_mean[col] + threshold * rolling_std[col]
        lower_limit = rolling_mean[col] - threshold * rolling_std[col]
        df[col] = df[col].where((df[col] <= upper_limit) & (df[col] >= lower_limit), np.nan)
    return df.dropna(subset=['easting', 'northing', 'distance_cm'])


# ---------------------------------------------------------------------------
# CSV-based replacements for the old DB functions
# ---------------------------------------------------------------------------
def get_rover_reference_point(rover_name):
    """
    Read the reference point for `rover_name` from rover_reference_point.csv.
    Columns in the file: rover_id, site_id, rover_name, latitude, longitude,
    date_activated, date_deactivated. The rover_name match is case-insensitive
    (the CSV stores 'BLCUA', the data file is named GNSS_blcua.csv).
    """
    if not os.path.exists(REFERENCE_POINT_CSV):
        print(f"Reference point file not found: {REFERENCE_POINT_CSV}")
        return None, None, None

    ref_df = pd.read_csv(REFERENCE_POINT_CSV)
    match = ref_df[ref_df['rover_name'].str.strip().str.lower() == rover_name.lower()]

    if not match.empty:
        return (int(match.iloc[0]['rover_id']),
                float(match.iloc[0]['latitude']),
                float(match.iloc[0]['longitude']))

    print(f"No reference point found for rover '{rover_name}'")
    return None, None, None


def convert_to_utm(lon, lat):
    return transformer.transform(lon, lat)  # in meters


def euclidean_distance(easting, northing, ref_easting, ref_northing):
    return math.sqrt((easting - ref_easting) ** 2
                      + (northing - ref_northing) ** 2) * 100  # Convert to centimeters


def fetch_all_ts_data(rover_name):
    """
    Read the rover's timeseries data from GNSS_<rover_name>.csv instead of
    the `gnss_<rover_name>` table.
    """
    csv_path = GNSS_CSV_PATTERN.format(rover_name=rover_name)
    if not os.path.exists(csv_path):
        print(f"GNSS data file not found: {csv_path}")
        return pd.DataFrame()

    df = pd.read_csv(csv_path)
    df['ts'] = pd.to_datetime(df['ts'])
    return df.sort_values(by='ts').reset_index(drop=True)


def apply_filters(df):
    df_filtered = sanity_filters(df)
    return outlier_filter_for_latlon(df_filtered) \
        if not df_filtered.empty else df_filtered


def process_gnss_data():
    """Main process to read GNSS data from CSV, apply filters, compute velocity, and check alerts."""
    rover_name = ROVER_NAME

    rover_id, ref_lat, ref_lon = get_rover_reference_point(rover_name)
    if rover_id is None:
        print(f"Skipping '{rover_name}': no reference point available.")
        return

    df = fetch_all_ts_data(rover_name)
    if df.empty:
        print(f"Skipping '{rover_name}': no GNSS data available.")
        return

    ref_easting, ref_northing = convert_to_utm(ref_lon, ref_lat)
    df[['easting', 'northing']] = df.apply(lambda row:
                    convert_to_utm(row['longitude'], row['latitude']), axis=1, result_type='expand')

    # Compute difference from the reference point
    df['easting_diff'] = df['easting'] - ref_easting
    df['northing_diff'] = df['northing'] - ref_northing
    df['distance_cm'] = df.apply(lambda row:
                                 euclidean_distance(row['easting'], row['northing'],
                                                    ref_easting, ref_northing), axis=1)

    # Apply filters, resample, compute velocity and check alert
    df_filtered = apply_filters(df)
    if df_filtered.empty:
        print(f"Skipping '{rover_name}': no data left after filtering.")
        return

    '''df_filtered = resample_df(df_filtered).ffill()
    df_velocity = compute_rolling_velocity(rover_name, df_filtered, plot=False)
    df_alerts = check_alerts(df_velocity)

    write_alert_ranges_to_csv(rover_id, rover_name, df_alerts)'''

    output_path = FILTERED_OUTPUT_CSV.format(rover_name=rover_name)
    df_filtered.to_csv(output_path, index=False)
    print(f"Wrote {len(df_filtered)} filtered rows for rover '{rover_name}' to {output_path}")

if __name__ == "__main__":
    process_gnss_data()