"""Keep MinGW's intermediate object name representable by the local assembler."""
import os
import subprocess
import sys

args = sys.argv[1:]
outflag = args.index('-o')
out = os.path.relpath(args[outflag + 1])
src = next(x for x in args if x.endswith(('.c', '.cpp')))
flags = [x for x in args if x not in (src, '-o', args[outflag + 1])]
obj = out + '.o'
cc = 'gcc' if src.endswith('.c') else 'g++'
subprocess.run([cc, *flags, '-c', os.path.relpath(src), '-o', obj], check=True)
subprocess.run([cc, *flags, obj, '-o', out], check=True)
