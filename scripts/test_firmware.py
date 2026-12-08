from pathlib import Path
import subprocess, tempfile
root = Path(__file__).resolve().parents[1]
fw = root / 'firmware'
with tempfile.TemporaryDirectory(prefix='dfuk-tests-') as tmp:
    for name, extra in [('core',[]), ('port',[str(fw/'main/pd_port.c')])]:
        exe = str(Path(tmp)/name)
        subprocess.run(['cc','-std=c11','-Wall','-Wextra','-Werror','-fsanitize=undefined',
          '-I'+str(fw/'tests/stubs'),'-I'+str(fw/'components/dfuk_core/include'),
          '-I'+str(fw/'components/fusb302/include'),'-I'+str(fw/'main'),
          str(fw/'components/dfuk_core/dfuk_core.c'),str(fw/f'tests/{name}_test.c'),*extra,'-o',exe],check=True)
        subprocess.run([exe],check=True)
