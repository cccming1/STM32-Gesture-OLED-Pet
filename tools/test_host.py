from pathlib import Path
import subprocess,tempfile
root=Path(__file__).resolve().parents[1]
out=Path(tempfile.mkdtemp(prefix='gesture-pet-tests-'))
base=['cc','-std=c11','-Wall','-Wextra','-Werror','-fsanitize=address,undefined','-I'+str(root/'tools/tests'),'-I'+str(root/'Core/Inc')]
for name in ['pet','oled','hand']:
    exe=out/name
    subprocess.run(base+[str(root/'tools/tests'/('test_'+name+'.c')),str(root/'Core/Src'/(name+'.c')),'-o',str(exe)],check=True)
    subprocess.run([str(exe)]+([str(out/'pet-preview.ppm')] if name=='oled' else []),check=True)
print('PREVIEW',out/'pet-preview.ppm')
