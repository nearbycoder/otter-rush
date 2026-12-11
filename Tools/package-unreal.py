"""Package the Unreal edition on the target host with its installed Engine and SDK."""
from pathlib import Path
import argparse
import json
import os
import platform
import subprocess
import tarfile
import zipfile

ROOT = Path(__file__).resolve().parents[1]
PROJECT = ROOT / 'OtterRush.uproject'
HOSTS = {'Darwin':'Mac', 'Windows':'Win64', 'Linux':'Linux'}

def build(engine, target, dry_run=False):
    version = json.loads((engine/'Engine/Build/Build.version').read_text(encoding='utf-8-sig'))
    if (version['MajorVersion'], version['MinorVersion']) != (5, 9):
        raise SystemExit('Otter Rush requires UE 5.9.x')
    scripts = engine/'Engine/Build/BatchFiles'
    windows = target == 'Win64'
    build_tool = scripts/'Build.bat' if windows else scripts/target/'Build.sh'
    uat = scripts/('RunUAT.bat' if windows else 'RunUAT.sh')
    if not (build_tool.is_file() and uat.is_file()):
        raise SystemExit('Missing the Unreal build tools for '+target)
    run_id = os.environ.get('GITHUB_RUN_ID', 'local')+'-'+os.environ.get('GITHUB_RUN_ATTEMPT','1')
    destination = ROOT/'Saved/Native'/target/run_id
    archive = ROOT/'Saved/Archives'
    common = ['-project='+str(PROJECT)]
    commands = [
        [str(build_tool), 'OtterRushEditor',target,'Development',*common,'-NoHotReloadFromIDE'],
        [str(uat),'BuildCookRun',*common,'-nop4','-utf8output','-unattended','-skipbuildeditor',
         '-platform='+target,'-clientconfig=Shipping','-build','-cook','-map=/Engine/Maps/Entry',
         '-stage','-pak','-iostore','-compressed','-package','-archive','-archivedirectory='+str(destination)]
    ]
    for cmd in commands:
        print(subprocess.list2cmdline(cmd), flush=True)
        if not dry_run:
            subprocess.run(cmd, cwd=ROOT, check=True)
    if dry_run:
        return
    launcher = {'Win64':'OtterRush.exe','Mac':'OtterRush.app','Linux':'OtterRush.sh'}[target]
    if not any(destination.rglob(launcher)) or not any(destination.rglob('*.pak')):
        raise SystemExit('Incomplete Unreal package')
    archive.mkdir(parents=True, exist_ok=True)
    base = archive/('Otter-Rush-UE-'+target)
    if windows:
        with zipfile.ZipFile(base.with_suffix('.zip'),'w',compression=zipfile.ZIP_DEFLATED,allowZip64=True) as z:
            for item in destination.rglob('*'):
                if item.is_file():
                    z.write(item,item.relative_to(destination))
    elif target=='Mac':
        subprocess.run(['ditto','-c','-k',str(destination),str(base.with_suffix('.zip'))],check=True)
    else:
        with tarfile.open(base.with_suffix('.tar.gz'),'w:gz') as out:
            out.add(destination,arcname='OtterRush')

if __name__ == '__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--dry-run',action='store_true')
    parser.add_argument('--target',choices=list(HOSTS.values()),default=HOSTS[platform.system()])
    args=parser.parse_args()
    if HOSTS[platform.system()]!=args.target:
        parser.error('Run packaging on the target OS')
    if not os.environ.get('UE_ROOT'):
        parser.error('Set UE_ROOT to the Unreal Engine installation that contains Engine/')
    build(Path(os.environ['UE_ROOT']).resolve(),args.target,args.dry_run)
