#!/usr/bin/env python3
"""
Generate test scene for SPLATSTORM X
Creates a simple procedural splat scene for testing
"""

import struct
import math
import random

def generate_test_scene(output_file, num_splats=1000):
    """Generate a test scene with procedural splats"""
    
    print(f"Generating test scene with {num_splats} splats...")
    
    with open(output_file, 'wb') as f:
        # Header
        f.write(struct.pack('I', num_splats))  # Splat count
        f.write(struct.pack('I', 0x53504C54))  # 'SPLT' magic
        
        # Generate splats in a spiral pattern
        for i in range(num_splats):
            t = i / num_splats * 4 * math.pi
            r = i / num_splats * 10
            
            # Position - spiral
            x = r * math.cos(t)
            y = r * math.sin(t) 
            z = math.sin(t * 2) * 2
            
            # Covariance - random orientation
            scale = 0.1 + random.random() * 0.1
            cov = [
                scale, 0, 0,      # Diagonal covariance
                scale, 0,         # for simplicity
                scale
            ]
            
            # Color - rainbow based on position
            hue = (i / num_splats) * 360
            r_col = (math.sin(math.radians(hue)) + 1) / 2
            g_col = (math.sin(math.radians(hue + 120)) + 1) / 2  
            b_col = (math.sin(math.radians(hue + 240)) + 1) / 2
            alpha = 0.8
            
            # Write splat data
            f.write(struct.pack('fff', x, y, z))                    # Position
            f.write(struct.pack('ffffff', *cov))                    # Covariance
            f.write(struct.pack('ffff', r_col, g_col, b_col, alpha)) # Color+Alpha
    
    print(f"Test scene generated: {output_file}")

if __name__ == '__main__':
    generate_test_scene('data/scene.splat', 1000)