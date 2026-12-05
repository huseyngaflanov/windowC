#!/usr/bin/env python3
"""Cross-compile and package the game for Windows x86_64 using MinGW-w64."""
from pathlib import Path
import hashlib
import io
import shutil
import subprocess
import urllib.request
import zipfile

ROOT = Path(__file__).resolve().parents[1]
GLFW = ROOT / 'third_party' / 'glfw-win64'
URL = 'https://github.com/glfw/glfw/releases/download/3.4/glfw-3.4.bin.WIN64.zip'
SHA256 = '54efa829400f2a0537f742b2b3bdd74e437bb4f2f048e4b7d3c5557d11a611e6'
FILES = {'include/GLFW/glfw3.h':'include/GLFW/glfw3.h',
         'include/GLFW/glfw3native.h':'include/GLFW/glfw3native.h',
         'lib-mingw-w64/libglfw3.a':'lib/libglfw3.a', 'LICENSE.md':'LICENSE.md'}

def main():
    compiler = shutil.which('x86_64-w64-mingw32-gcc')
    if not compiler:
        raise SystemExit('Install MinGW-w64 first (on macOS: brew install mingw-w64).')
    if not all((GLFW / dest).exists() for dest in FILES.values()):
        print('Downloading official GLFW 3.4 Windows static library...', flush=True)
        data = urllib.request.urlopen(URL, timeout=60).read()
        if hashlib.sha256(data).hexdigest() != SHA256:
            raise SystemExit('GLFW archive checksum mismatch.')
        with zipfile.ZipFile(io.BytesIO(data)) as archive:
            for source,destination in FILES.items():
                path = GLFW / destination
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(archive.read('glfw-3.4.bin.WIN64/' + source))
    output = ROOT / 'dist' / 'windows'
    output.mkdir(parents=True, exist_ok=True)
    sources = ['main.c','engine.c','graphics.c','gpu_renderer.c','game.c','importer.c',
               'assets/objects.c','third_party/glad/src/gl.c']
    command = [compiler, '-std=c17', '-O2', '-static', '-I.',
               '-Ithird_party/glfw-win64/include', '-Ithird_party/glad/include',
               *sources, '-Lthird_party/glfw-win64/lib', '-lglfw3', '-lopengl32',
               '-lgdi32', '-luser32', '-lshell32', '-lm', '-o', str(output/'program.exe')]
    subprocess.run(command, cwd=ROOT, check=True)
    for folder,patterns in [('assets',['*.obj','*.mtl']),('shaders',['*.vert','*.frag'])]:
        destination = output/folder
        destination.mkdir(exist_ok=True)
        for pattern in patterns:
            for path in (ROOT/folder).glob(pattern):
                shutil.copy2(path,destination/path.name)
    licenses=output/'licenses';licenses.mkdir(exist_ok=True)
    shutil.copy2(GLFW/'LICENSE.md',licenses/'GLFW.txt')
    shutil.copy2(ROOT/'third_party/glad/LICENSE',licenses/'GLAD.txt')
    (output/'README.txt').write_text('Run program.exe. Keep assets and shaders beside it.\n'
        'Requires a 64-bit Windows PC with an OpenGL 3.2-capable graphics driver.\n'
        'GLFW and compiler runtime libraries are linked statically; Windows system DLLs are still required.\n')
    shutil.make_archive(str(ROOT/'dist/windowC-windows-x86_64'),'zip',output)
    print('Built '+str(output/'program.exe'))
    print('Package: '+str(ROOT/'dist/windowC-windows-x86_64.zip'))

if __name__ == '__main__':
    main()
