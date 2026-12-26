#!/usr/bin/env python3
"""Downloads the picked CC0 art (docs/to-review/pc-asset-picks.md) into a folder outside the
repository, then Tools/import-art.py brings it into Unreal.

Usage: python3 -I Tools/get-art.py <folder>
"""
import argparse
import hashlib
import json
import pathlib
import urllib.request
import zipfile

AGENT = {'User-Agent': 'asset-shortlist/1.0'}

# Poly Haven models. Rooms are seen up close, so 2K textures; the city block is 1K.
MODELS = {
    '2k': ('vintage_day_bed wooden_table_02 painted_wooden_chair_02 pull_chain_light_socket '
           'desk_lamp_arm_01 lightbulb_01 cardboard_box_01 Television_01 boombox worn_metal_rack '
           'mounted_fluorescent_lights planter_pot_clay compost_bag_02 watering_can_metal_01 '
           'seeding_tray_01').split(),
    '1k': ('modular_urban_apartments_facade street_lamp_01 modular_chainlink_fence '
           'modular_fire_escape covered_car metal_trash_can utility_box_01').split(),
}
# Surfaces: (site, name, size)
SURFACES = [('polyhaven', 'weathered_brown_planks', '2k'), ('ambientcg', 'PaintedPlaster017', '2k'),
            ('ambientcg', 'Asphalt031', '1k'), ('ambientcg', 'Concrete034', '1k')]


def fetch(url):
    with urllib.request.urlopen(urllib.request.Request(url, headers=AGENT), timeout=120) as reply:
        return reply.read()


def save(url, target, md5=None):
    """Writes one file and returns its size. A file already there with the right sum is kept."""
    if target.exists() and md5 and hashlib.md5(target.read_bytes()).hexdigest() == md5:
        return target.stat().st_size
    data = fetch(url)
    if md5 and hashlib.md5(data).hexdigest() != md5:
        raise SystemExit(f'{url}: the file does not match its checksum')
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_bytes(data)
    return len(data)


def inside(folder, name):
    """The site names the files, so keep each one inside its own folder."""
    target = (folder / name).resolve()
    if not target.is_relative_to(folder.resolve()):
        raise SystemExit(f'refusing the file name {name!r}')
    return target


def main(root):
    total = 0
    for size, names in MODELS.items():
        for name in names:
            entry = json.loads(fetch(f'https://api.polyhaven.com/files/{name}'))['gltf'][size]['gltf']
            folder = root / 'models' / name
            total += save(entry['url'], folder / f'{name}.gltf', entry['md5'])
            for relative, part in entry.get('include', {}).items():
                total += save(part['url'], inside(folder, relative), part['md5'])
            print('got', name)
    for site, name, size in SURFACES:
        folder = root / 'surfaces' / name
        if site == 'polyhaven':
            files = json.loads(fetch(f'https://api.polyhaven.com/files/{name}'))
            for key, short in (('Diffuse', 'color'), ('nor_dx', 'normal'), ('arm', 'arm')):
                part = files[key][size]['jpg']
                total += save(part['url'], folder / f'{short}.jpg', part['md5'])
        else:
            found = json.loads(fetch(f'https://ambientcg.com/api/v2/full_json?id={name}&include=downloadData'))
            downloads = found['foundAssets'][0]['downloadFolders']['default']['downloadFiletypeCategories']['zip']['downloads']
            url = next(d['downloadLink'] for d in downloads if d['attribute'] == f'{size.upper()}-JPG')
            archive = root / 'zips' / f'{name}.zip'
            total += save(url, archive)
            folder.mkdir(parents=True, exist_ok=True)
            wanted = {'Color': 'color', 'NormalDX': 'normal', 'Roughness': 'roughness'}
            with zipfile.ZipFile(archive) as zipped:
                for member in zipped.namelist():
                    for ending, short in wanted.items():
                        if member.endswith(f'_{ending}.jpg'):
                            (folder / f'{short}.jpg').write_bytes(zipped.read(member))
        print('got', name)
    print(f'{total / 1e6:.0f} MB')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter,
                                     allow_abbrev=False)
    parser.add_argument('folder', type=pathlib.Path, help='where the originals go, outside the repository')
    main(parser.parse_args().folder)
