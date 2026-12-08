"""Keep MinGW's intermediate object in the in-workspace build directory."""
import os
from pathlib import Path
import subprocess
import sys

args = [os.path.relpath(a) if os.path.isabs(a) else a for a in sys.argv[1:]]
target = args.index("-o")
output = Path(args[target + 1])
sources = [a for a in args[:target] if a.lower().endswith(".cpp")]
flags = [a for a in args[:target] if a not in sources]
objects = []
for i, source in enumerate(sources):
    obj = str(output.with_suffix(f".{i}.o"))
    subprocess.run(["g++", *flags, "-c", source, "-o", obj], check=True)
    objects.append(obj)
raise SystemExit(subprocess.call(["g++", *flags, *objects, "-o", str(output)]))
