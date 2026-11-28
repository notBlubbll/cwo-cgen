#!/usr/bin/env python3
"""
Convert Cube World .cub sprite files to JSON for the web viewer.
Format: 3x u32LE (X, Z, Y) + Y*Z*X RGB voxels
"""

import os
import struct
import json
from pathlib import Path

def parse_cub(filepath):
    """Parse a .cub file and return voxel data."""
    with open(filepath, 'rb') as f:
        data = f.read()
    
    # Read dimensions
    size_x = struct.unpack_from('<I', data, 0)[0]
    size_z = struct.unpack_from('<I', data, 4)[0]
    size_y = struct.unpack_from('<I', data, 8)[0]
    
    voxels = []
    offset = 12
    
    # Read voxels (Y, Z, X order based on file format)
    for y in range(size_y):
        for z in range(size_z):
            for x in range(size_x):
                r = data[offset]
                g = data[offset + 1]
                b = data[offset + 2]
                offset += 3
                
                # Only store non-empty voxels
                if r != 0 or g != 0 or b != 0:
                    voxels.append({
                        'x': x,
                        'y': y,
                        'z': z,
                        'c': (r << 16) | (g << 8) | b  # Pack RGB as int
                    })
    
    return {
        'dims': [size_x, size_y, size_z],
        'voxels': voxels
    }

def main():
    sprites_dir = Path(r"C:\Users\User\Desktop\EXPERIMENTS\CWO\game-lib\releases\c5c08b24fcc63a692445e9623a882440ca13b6da9241eeea74af5aed95f5c8f2\sprites")
    output_dir = Path(r"C:\Users\User\Desktop\EXPERIMENTS\CWO\viewer\sprites")
    output_dir.mkdir(exist_ok=True)
    
    # Creature parts to convert (body, head, hand, foot, tail, eyes)
    creature_sprites = [
        # Monsters
        'zombie', 'wolf', 'cat', 'dog', 'troll', 'ogre', 'bat', 'crab',
        'hedgehog', 'hornet', 'werewolf', 'vampire', 'golem', 'angel',
        'alpaca', 'bunny', 'penguin', 'chicken', 'crow', 'frog',
        'yeti', 'cyclops', 'mammoth', 'elephant', 'lion', 'shark',
        # More
        'slime-green', 'slime-blue', 'slime-pink', 'slime-yellow',
    ]
    
    all_models = {}
    
    for sprite_name in creature_sprites:
        model_data = {'name': sprite_name, 'parts': {}}
        
        # Find all parts for this creature
        for part in ['body', 'head', 'hand', 'foot', 'tail', 'eyes']:
            cub_path = sprites_dir / f"{sprite_name}-{part}.cub"
            if cub_path.exists():
                try:
                    part_data = parse_cub(cub_path)
                    model_data['parts'][part] = part_data
                    print(f"  Parsed {sprite_name}-{part}: {len(part_data['voxels'])} voxels")
                except Exception as e:
                    print(f"  Error parsing {cub_path.name}: {e}")
        
        if model_data['parts']:
            all_models[sprite_name] = model_data
            print(f"[OK] {sprite_name}: {len(model_data['parts'])} parts")
    
    # Save combined JSON
    output_file = output_dir / 'creatures.json'
    with open(output_file, 'w') as f:
        json.dump(all_models, f)
    
    print(f"\nSaved {len(all_models)} models to {output_file}")
    print(f"File size: {output_file.stat().st_size / 1024:.1f} KB")

if __name__ == '__main__':
    main()
