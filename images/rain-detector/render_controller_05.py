#!/usr/bin/env python3
# SPDX-License-Identifier: LicenseRef-EnvNode-Use-and-Redistribution-1.0
# See ../../LICENSE. Referenced KiCad models retain their original rights.
"""Render Rev0.5 in the established Rain/ORing view, using PCB stackup colors."""
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
import subprocess, hashlib, json
ROOT=Path(__file__).resolve().parents[2]
PCB=ROOT/'hardware/kicad/Sensors/RainDetectorController/RainDetectorController.kicad_pcb'
def render(side):
    out=ROOT/f'images/rain-detector/RainDetectorController-Rev0.5-{side}.png'
    args=['/Applications/KiCad/KiCad.app/Contents/MacOS/kicad-cli','pcb','render','--width','2200','--height','1500','--zoom','0.8','--light-top','0.6','--light-camera','0.5','--quality','high','--background','transparent','--perspective','--rotate',('-25,0,5' if side=='top' else '-25,0,-5'),'--use-board-stackup-colors','--side',side,'--output',str(out),str(PCB)]
    result=subprocess.run(args,capture_output=True,text=True)
    if result.returncode: raise RuntimeError(result.stderr)
    print(side+': rendered',flush=True)
    return {'side':side,'command':args,'output_sha256':hashlib.sha256(out.read_bytes()).hexdigest()}
if __name__=='__main__':
    with ThreadPoolExecutor(max_workers=2) as pool: renders=list(pool.map(render,['top','bottom']))
    data={'license':'See repository LICENSE; third-party models retain original rights.','date':'2026-12-04','generator':'images/rain-detector/render_controller_05.py','style':'Existing RainDetector / ORing perspective, lighting and camera angles; native PCB stackup colors.','pcb_sha256':hashlib.sha256(PCB.read_bytes()).hexdigest(),'renders':renders,'note':'Unresolved 3D models may be absent. No ERC/DRC or functional qualification implied.'}
    (ROOT/'images/rain-detector/provenance-controller-0.5.json').write_text(json.dumps(data,indent=2)+'\n')
