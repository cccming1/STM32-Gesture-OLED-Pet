from pathlib import Path
import subprocess,concurrent.futures,json,sys
import tempfile
r=Path(__file__).resolve().parents[1]
import shutil,os
out=Path(os.environ.get('BUILD_DIR',r/'build'));out.mkdir(parents=True,exist_ok=True)
candidates=[]
if os.environ.get('ARM_GCC'):
    candidates.append(os.environ['ARM_GCC'])
else:
    on_path=shutil.which('arm-none-eabi-gcc')
    if on_path:candidates.append(on_path)
    candidates.extend(str(p) for p in sorted(Path('/Applications/STM32CubeIDE.app/Contents/Eclipse/plugins').glob('com.st.stm32cube.ide.mcu.externaltools.gnu-tools-for-stm32.*/tools/bin/arm-none-eabi-gcc'),reverse=True))
compiler=None
for candidate in candidates:
    probe=subprocess.run([candidate,'-print-file-name=nano.specs'],capture_output=True,text=True,check=True)
    specs=probe.stdout.strip()
    if specs!='nano.specs' and Path(specs).is_file():
        compiler=candidate;break
if not compiler:raise SystemExit('Install a complete Arm GNU toolchain with newlib-nano, or set ARM_GCC to STM32CubeIDE arm-none-eabi-gcc.')
tools=Path(compiler).resolve().parent
includes=['Core/Inc','Drivers/STM32F1xx_HAL_Driver/Inc/Legacy','Drivers/STM32F1xx_HAL_Driver/Inc','Drivers/CMSIS/Device/ST/STM32F1xx/Include','Drivers/CMSIS/Include']
base=[str(tools/'arm-none-eabi-gcc'),'-mcpu=cortex-m3','-mthumb','-mfloat-abi=soft','-g3','-DDEBUG','-DUSE_HAL_DRIVER','-DSTM32F103xE','--specs=nano.specs']+['-I'+str(r/x) for x in includes]
source=sorted((r/'Core/Src').rglob('*.c'))+sorted((r/'Core/Startup').glob('*.s'))+sorted((r/'Drivers/STM32F1xx_HAL_Driver/Src').glob('*.c'))
def compile(p):
 obj=out/(str(p.relative_to(r)).replace('/','_')+'.o')
 args=base+(['-std=gnu11','-O0','-ffunction-sections','-fdata-sections','-Wall','-Wextra','-Werror'] if p.suffix=='.c' else [])+['-c',str(p),'-o',str(obj)]
 res=subprocess.run(args,text=True,capture_output=True)
 return p,obj,res
results=list(concurrent.futures.ThreadPoolExecutor(max_workers=8).map(compile,source)); failed=False;logs=[]
for p,o,res in results:
 if res.stdout or res.stderr: logs.append(str(p)+'\n'+res.stdout+res.stderr)
 if res.returncode:failed=True
(out/'compile.log').write_text('\n'.join(logs));print('\n'.join(logs));
if failed:sys.exit(1)
elf=out/'Gesture_OLED_Pet.elf'
a=base+['-T'+str(r/'STM32F103ZETX_FLASH.ld'),'--specs=nosys.specs','-Wl,--gc-sections','-Wl,-Map='+str(out/'firmware.map'),'-static','-o',str(elf)]+[str(o) for p,o,res in results]+['-Wl,--start-group','-lc','-lm','-Wl,--end-group']
res=subprocess.run(a,text=True,capture_output=True);print(res.stdout,res.stderr);assert res.returncode==0
print(subprocess.check_output([str(tools/'arm-none-eabi-size'),str(elf)],text=True))
for fmt,ext in [('ihex','hex'),('binary','bin')]:
 subprocess.run([str(tools/'arm-none-eabi-objcopy'),'-O',fmt,str(elf),str(elf.with_suffix('.'+ext))],check=True)
print('FULL_BUILD_OK',len(source),'sources')
print('OUTPUT',out)
