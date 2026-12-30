#!/usr/bin/env python3
from pathlib import Path
import os,sys,hashlib
os.chdir(Path(__file__).resolve().parent)
sys.path.insert(0,"base/tools")
import build
build.generate=lambda:None
sys.argv=["build.py","app"]
build.main()
f=Path("app/build/pocket-pouch-synth.fwsc")
print("SHA256",hashlib.sha256(f.read_bytes()).hexdigest())

