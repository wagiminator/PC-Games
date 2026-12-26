#!/usr/bin/env python3
"""The launcher icon for Android from icons/tudobem-motif.svg: the green and the sun rays in the background layer, the speech
bubble in the foreground layer (Android cuts out the shape and moves the layers a little). Needs rsvg-convert."""
import os, re, subprocess
here = os.path.dirname(os.path.abspath(__file__))
m = re.sub(r"^.*?<svg[^>]*>|</svg>\s*$", "", open(here + "/../icons/tudobem-motif.svg").read(), flags=re.S)
rays, bubble = m.split("<!-- the speech bubble -->")
bg = f'''<svg xmlns="http://www.w3.org/2000/svg" width="432" height="432" viewBox="0 0 108 108"><defs><linearGradient id="g" x1="0" y1="90" x2="0" y2="18" gradientUnits="userSpaceOnUse">
<stop offset="0" stop-color="#0d5a3a"/><stop offset="1" stop-color="#2f9a5c"/></linearGradient></defs><rect width="108" height="108" fill="url(#g)"/><g transform="translate(-7.8 1.4) scale(1.3)">{rays}</g></svg>'''
fg = f'''<svg xmlns="http://www.w3.org/2000/svg" width="432" height="432" viewBox="0 0 108 108"><g transform="translate(17.8 19.2) scale(0.755)">{bubble}</g></svg>'''
for name, svg in (("ic_background", bg), ("ic_foreground", fg)):
    d = here + "/res/mipmap-xxxhdpi"; os.makedirs(d, exist_ok=True)
    subprocess.run(["rsvg-convert", "-w", "432", "-h", "432", "-o", f"{d}/{name}.png"], input=svg.encode(), check=True)
