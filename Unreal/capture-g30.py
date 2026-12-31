"""Check dry and wet streets, the flood line and lake with matched cameras."""
import csv
import re

from capture_views import street_gallery

VIEWS = ('Old Dhaka evening', 'Old Dhaka market', 'Zindabahar Lane', 'Road 5 awning',
         'Gulshan at dawn', 'Hatirjheel at dawn', 'Banasree gutter', 'Filter')
SHOTS = {f'G30-{i:02d}': name for i, name in enumerate(VIEWS, 1)}
MINUTES = {'day': (1180, 970, 353200, 970), 'rain': (47260, 67210, 69520, 67210)}


def water_records(log, condition):
    samples = re.findall(r'G30 view (\d+) depth ([\d.]+) cm streams (\d+)', log)
    if [int(i) for i, _, _ in samples] != list(range(1, len(VIEWS)+1)):
        raise ValueError(f'Missing water samples for {condition}')
    result = {name: (float(d), int(n)) for name, (_, d, n) in zip(VIEWS, samples)}
    if condition == 'day' and any(d or n for d, n in result.values()):
        raise ValueError('Unexpected dry-weather water')
    if condition == 'rain' and (result['Zindabahar Lane'][0] < 12 or result['Road 5 awning'][1] < 2):
        raise ValueError(f'Expected flooded lane and canopy runoff, got {samples}')
    return result


if __name__ == '__main__':
    out = street_gallery('G30', 'Monsoon and water', SHOTS, __doc__, MINUTES)
    with (out / 'water.csv').open('w', newline='') as file:
        writer = csv.writer(file, lineterminator='\n')
        for condition in MINUTES:
            log = (out / condition / f'{condition}.log').read_text(errors='replace')
            water = water_records(log, condition)
            with (out / condition / f'{condition}.csv').open() as cameras:
                reader = csv.reader(cameras)
                header = next(reader)
                if condition == 'day':
                    writer.writerow(['condition', *header, 'target_depth_cm', 'nearby_streams'])
                for row in reader:
                    writer.writerow([condition, *row, *water[row[0]]])
    print(out.resolve() / 'index.html')
