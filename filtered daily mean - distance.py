# -*- coding: utf-8 -*-
"""
Daily mean position from a filtered GNSS CSV, and the distance between two dates.

1) Reads INPUT_CSV (needs the columns 'ts', 'latitude' and 'longitude').
2) Saves one row per day (mean latitude and longitude) to OUTPUT_CSV.
3) Lets you compute the displacement between two dates in the console, either through
   the prompts that appear after the CSV is saved, or by calling, for example:

       distance_between_dates('2026-10-01', '2026-10-27')
"""
import numpy as np
import pandas as pd

INPUT_CSV = 'GNSS_blcua_mean_filtered.csv'     # the filtered file to read (full path if elsewhere)
OUTPUT_CSV = 'GNSS_blcua_daily_median_using_mean.csv'       # saved in the folder you run the script from
METHOD = 'median'                                # 'mean' or 'median' of each day's readings
INTERACTIVE = True                             # ask for two dates in the console after saving

WGS84_A = 6378137.0                            # WGS84 semi-major axis (m)
WGS84_E2 = 0.00669437999014                    # WGS84 first eccentricity squared

DAILY = None                                   # filled in by main()
LAT_COL = f'{METHOD}_latitude'
LON_COL = f'{METHOD}_longitude'


def compute_daily_positions(df, method=METHOD):
    """One row per calendar day: the mean (or median) latitude/longitude of that day's readings."""
    df = df.dropna(subset=['ts', 'latitude', 'longitude']).copy()
    df['ts'] = pd.to_datetime(df['ts'])
    df['date'] = df['ts'].dt.date

    daily = df.groupby('date').agg(
        lat=('latitude', method),
        lon=('longitude', method),
        n_readings=('ts', 'size'),
        first_reading=('ts', 'min'),
        last_reading=('ts', 'max'),
    ).reset_index()
    daily['hours_covered'] = ((daily['last_reading'] - daily['first_reading'])
                              .dt.total_seconds() / 3600).round(1)
    daily = daily.rename(columns={'lat': f'{method}_latitude', 'lon': f'{method}_longitude'})
    daily[f'{method}_latitude'] = daily[f'{method}_latitude'].round(9)
    daily[f'{method}_longitude'] = daily[f'{method}_longitude'].round(9)
    return daily[['date', f'{method}_latitude', f'{method}_longitude', 'n_readings', 'hours_covered']]


def displacement_m(lat1, lon1, lat2, lon2):
    """
    East and north offsets (m) of point 2 from point 1, on the WGS84 ellipsoid.
    Meant for short distances (up to a few kilometres), which is all this monitoring needs.
    """
    phi = np.radians((lat1 + lat2) / 2)
    w = np.sqrt(1 - WGS84_E2 * np.sin(phi) ** 2)
    prime_vertical = WGS84_A / w                          # radius of curvature, east-west
    meridian = WGS84_A * (1 - WGS84_E2) / w ** 3          # radius of curvature, north-south
    d_north = np.radians(lat2 - lat1) * meridian
    d_east = np.radians(lon2 - lon1) * prime_vertical * np.cos(phi)
    return d_east, d_north


def compass(bearing):
    names = ['N', 'NNE', 'NE', 'ENE', 'E', 'ESE', 'SE', 'SSE',
             'S', 'SSW', 'SW', 'WSW', 'W', 'WNW', 'NW', 'NNW']
    return names[int((bearing + 11.25) // 22.5) % 16]


def distance_between_dates(date1, date2, daily=None):
    """Print and return the displacement between the daily positions of two dates (YYYY-MM-DD)."""
    daily = DAILY if daily is None else daily
    if daily is None:
        print("Run main() first so the daily positions are available.")
        return None

    rows = []
    for d in (date1, date2):
        day = pd.to_datetime(d).date()
        match = daily[daily['date'] == day]
        if match.empty:
            print(f"No data for {day}. Available dates: {daily['date'].min()} to "
                  f"{daily['date'].max()} ({len(daily)} days with data).")
            return None
        rows.append(match.iloc[0])
    p1, p2 = rows

    d_east, d_north = displacement_m(p1[LAT_COL], p1[LON_COL], p2[LAT_COL], p2[LON_COL])
    distance_cm = float(np.hypot(d_east, d_north) * 100)
    bearing = float((np.degrees(np.arctan2(d_east, d_north)) + 360) % 360)
    days_apart = abs((p2['date'] - p1['date']).days)

    print(f"\nDisplacement from {p1['date']} to {p2['date']} (daily {METHOD} positions)")
    for p in (p1, p2):
        n = int(p['n_readings'])
        print(f"  {p['date']}  lat {p[LAT_COL]:.9f}  lon {p[LON_COL]:.9f}  "
              f"({n} reading{'s' if n != 1 else ''} over {p['hours_covered']} h)")
    print(f"  Distance : {distance_cm:.2f} cm   (east {d_east * 100:+.2f} cm, north {d_north * 100:+.2f} cm)")
    if distance_cm > 0:
        print(f"  Direction: {bearing:.0f} deg ({compass(bearing)}), measured from north")
    if days_apart > 0:
        print(f"  Over {days_apart} day{'s' if days_apart != 1 else ''}: {distance_cm / days_apart:.2f} cm/day")
    return distance_cm


def ask_for_dates():
    print("\nDistance between two dates (press Enter to stop)")
    while True:
        first = input("First date (YYYY-MM-DD): ").strip()
        if not first:
            break
        second = input("Second date (YYYY-MM-DD): ").strip()
        if not second:
            break
        try:
            distance_between_dates(first, second)
        except ValueError as err:
            print(f"Could not read the dates: {err}")


def main():
    global DAILY
    df = pd.read_csv(INPUT_CSV)
    DAILY = compute_daily_positions(df)
    DAILY.to_csv(OUTPUT_CSV, index=False)

    print(f"Saved {len(DAILY)} daily {METHOD} positions ({DAILY['date'].min()} to "
          f"{DAILY['date'].max()}) to {OUTPUT_CSV}")
    if INTERACTIVE:
        ask_for_dates()
    return DAILY


if __name__ == "__main__":
    main()