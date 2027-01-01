#!/usr/bin/env python3
"""PS-X EXE -> CD-Abbild (.bin/.cue) mit mkpsxiso. Aufruf: cd.py mkpsxiso programm.exe aus.cue
Ohne Sonys Lizenzblock: Der gehoert Sony und darf nicht beiliegen. OpenBIOS und Emulatoren stoert das nicht."""
import subprocess, sys
from pathlib import Path

werkzeug, exe, cue = sys.argv[1], Path(sys.argv[2]).resolve(), Path(sys.argv[3]).resolve()
ordner = cue.parent / "cd"; ordner.mkdir(exist_ok=True)
name = exe.stem.upper()[:8] + ".EXE"
(ordner / "SYSTEM.CNF").write_bytes(f"BOOT = cdrom:\\{name};1\r\nTCB = 4\r\nEVENT = 10\r\nSTACK = 801FFF00\r\n".encode())
(ordner / "cd.xml").write_text(f"""<?xml version="1.0" encoding="UTF-8"?>
<iso_project image_name="{cue.with_suffix('.bin')}" cue_sheet="{cue}">
  <track type="data">
    <identifiers system="PLAYSTATION" application="PLAYSTATION" volume="BRUCHLAST" volume_set="BRUCHLAST"/>
    <directory_tree>
      <file name="SYSTEM.CNF" type="data" source="{ordner / 'SYSTEM.CNF'}"/>
      <file name="{name}" type="data" source="{exe}"/>
      <dummy sectors="1024"/>
    </directory_tree>
  </track>
</iso_project>
""")
r = subprocess.run([werkzeug, "-y", str(ordner / "cd.xml")], capture_output=True, text=True)
if r.returncode or not cue.exists(): sys.exit(r.stdout + r.stderr)
print(f"{cue}: {cue.with_suffix('.bin').stat().st_size} Byte")
