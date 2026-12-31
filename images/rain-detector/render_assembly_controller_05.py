#!/usr/bin/env python3
# SPDX-License-Identifier: LicenseRef-EnvNode-Use-and-Redistribution-1.0
# See ../../LICENSE. Referenced KiCad library graphics retain their original rights.
"""Match main/docs_board_views.py: orthographic native bare PCB, stackup colors."""
from pathlib import Path
from tempfile import TemporaryDirectory
from concurrent.futures import ThreadPoolExecutor
import subprocess,re,json,hashlib
from PIL import Image
ROOT=Path(__file__).resolve().parents[2]
PCB=ROOT/'hardware/kicad/Sensors/RainDetectorController/RainDetectorController.kicad_pcb'
raw=PCB.read_text()
# KiCad serializes footprint model blocks at this exact indentation.
# Remove only those blocks from a temporary copy; source PCB is never written.
bare,count=re.subn(r'\n\t\t\(model .*?\n\t\t\)', '',raw,flags=re.S)
assert count>0, 'No model blocks found; inspect serialization before rendering'
with TemporaryDirectory() as tmp:
    board=Path(tmp)/'assembly.kicad_pcb';board.write_text(bare)
    def run(side):
        out=ROOT/f'images/rain-detector/RainDetectorController-Rev0.5-assembly-{side}.png'
        cmd=['/Applications/KiCad/KiCad.app/Contents/MacOS/kicad-cli','pcb','render','--width','2800','--height','2800','--side','top' if side=='front' else 'bottom','--background','transparent','--quality','high','--use-board-stackup-colors','--rotate','0,0,0','--zoom','0.78','--output',str(out),str(board)]
        subprocess.run(cmd,check=True,stdout=subprocess.DEVNULL)
        im=Image.open(out).convert('RGBA');b=im.getbbox();im.crop((max(0,b[0]-24),max(0,b[1]-24),min(im.width,b[2]+24),min(im.height,b[3]+24))).save(out)
        print(side+' rendered',flush=True)
        return {'side':side,'projection':'orthographic','rotation_deg':[0,0,0],'canvas_size_px':[2800,2800],'zoom':0.78,'stackup_colors':True,'component_models':False,'image_sha256':hashlib.sha256(out.read_bytes()).hexdigest()}
    with ThreadPoolExecutor(max_workers=2) as pool:views=list(pool.map(run,['front','back']))
    (ROOT/'images/rain-detector/provenance-assembly-controller-0.5.json').write_text(json.dumps({'license':'See repository LICENSE','pcb_sha256':hashlib.sha256(PCB.read_bytes()).hexdigest(),'removed_model_entries':count,'reference':'main/tools/docs_board_views.py; rain-controller-0.4/views.json','views':views},indent=2)+'\n')
