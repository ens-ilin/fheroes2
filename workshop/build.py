"""Build a committed revision using private local dependencies. Never replace the installed game."""
import argparse
import hashlib
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import zipfile

repo = Path(__file__).resolve().parents[1]
msbuild = Path(r'C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe')

def run(*args, cwd, **env):
    subprocess.run(args, cwd=cwd, env={**os.environ, **env}, check=True, timeout=600)

def git(*args):
    return subprocess.check_output(['git', *args], cwd=repo, encoding='utf8').strip()

def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def compile_and_test(local, dest, revision, temp):
    source = temp/'source'
    bundle = temp/'tracked.zip'
    run('git', 'archive', '--format=zip', '-o', bundle, revision, cwd=repo)
    with zipfile.ZipFile(bundle) as archive:
        archive.extractall(source)
    package = local/'Workshop/Source.zip'
    if digest(package) != (package.parent/'Source.sha256').read_text('ascii').strip():
        raise ValueError('Local dependency archive checksum mismatch')
    with zipfile.ZipFile(package) as archive:
        for member in archive.namelist():
            if member.startswith('VisualStudio/packages/') and not member.endswith('/'):
                archive.extract(member, source)
    game = temp/'Game'
    tools = temp/'Workshop'
    shutil.copytree(source/'workshop', tools)
    for folder in ('DATA','MAPS','files'):
        skip = shutil.ignore_patterns('Watch.fh2m') if folder == 'MAPS' else None
        shutil.copytree(local/'Game'/folder, game/folder, ignore=skip)
    for dll in (local/'Game').glob('*.dll'):
        shutil.copyfile(dll, game/dll.name)
    profile = Path('Profile/fheroes2/fheroes2.cfg')
    (temp/profile).parent.mkdir(parents=True)
    shutil.copyfile(local/profile, temp/profile)
    shutil.copyfile(package.parent/'ru.base.mo', tools/'ru.base.mo')
    def py(name,*args,**env):
        run(sys.executable,'-X','utf8','-B',name,*args,cwd=tools,**env)
    py('prepare.py')
    inc=source/'src/fheroes2/game/scenario.inc'
    if (tools/'scenario.inc').read_text('ascii')!=inc.read_text('ascii'):
        print('Regenerating scenario.inc from scenario.json')
    shutil.copyfile(tools/'scenario.inc', inc)
    menu=tools/'MenuRU'
    run('pwsh','-NoProfile','-File','outlines.ps1',cwd=menu)
    for script in ('boards.cjs','title.cjs'):
        run('node',script,cwd=menu)
    layers=['ru-newgame.pen']+['ru-'+k+'.ink' for k in ('title','load','scores','credits','quit')]
    for name in layers:
        shutil.copyfile(menu/name,game/'files/lang'/name)
    run(msbuild,'fheroes2-vs2019.vcxproj','/p:PlatformToolset=v143','/p:Configuration=Release-SDL2',
        '/p:Platform=x64','/p:PostBuildEventUseInBuild=false','/p:WindowsTargetPlatformVersion=10.0',
        '/m:3','/nologo','/v:minimal',cwd=source,_CL_='/MP4')
    exe=game/'fheroes2.exe'
    shutil.copyfile(source/'build/x64/Release-SDL2/fheroes2.exe',exe)
    # Generate the test scenario from this revision, then load it only in the temporary game.
    py('check.py',FH2_CHECK_LIST='0')
    shutil.copyfile(tools/'Watch.fh2m',game/'MAPS/Watch.fh2m')
    py('check.py',FH2_CHECK_LIST='1')
    py('MenuRU/preview.py','640x480','1280x720','1920x1080','en-640x480')
    py('MenuRU/verify.py')
    if dest:
        dest.mkdir(parents=True,exist_ok=False)
        for f in [exe,*(game/'files/lang'/k for k in layers+['ru.mo'])]:
            target=dest/f.relative_to(game)
            target.parent.mkdir(exist_ok=True,parents=True)
            shutil.copyfile(f,target)
        shutil.copyfile(tools/'result.txt',dest/'engine-test.txt')
        for name in ('SiegeQA.fh2m','RansomQA.fh2m','LootQA.fh2m','RadarQA.fh2m','ExperienceQA.fh2m',
                     'LandQA.sav','SeaQA.sav','SkeletonQA.sav','SurvivorQA.sav','WagonQA.sav','FlotsamQA.sav','SuppliesQA.sav',
                     'ShrinesQA.sav','FullSkillsQA.sav','BottlesQA.sav','ManaQA.sav','ManaWeekQA.sav'):
            shutil.copyfile(tools/name,dest/name)
        for name in ('skills.tsv','buildings.tsv','recruitment.tsv','spells.tsv','market.tsv','rankings.tsv','tavern.tsv'):
            (dest/name).write_text((tools/name).read_text('cp1251'),encoding='utf8')
        for suffix in ('1','2','3','4','5','6','six'):
            name = 'ranking-'+suffix+'.bmp'
            shutil.copyfile(tools/name,dest/name)
        if (dest/'ranking-5.bmp').read_bytes() != (dest/'ranking-6.bmp').read_bytes():
            raise ValueError('Oracle and five guilds must reveal the same table')
        shutil.copyfile(tools/'skills.bmp',dest/'skills.bmp')
        shutil.copyfile(tools/'spells.bmp',dest/'spells.bmp')
        shutil.copyfile(tools/'world.bmp',dest/'world.bmp')
        shutil.copyfile(tools/'radar.bmp',dest/'radar.bmp')
        shutil.copyfile(tools/'experience.bmp',dest/'experience.bmp')
        for d in ('ru-640x480','ru-1280x720','ru-1920x1080','en-640x480'):
            shutil.copytree(menu/d,dest/'reports'/d)
        (dest/'revision.txt').write_text(revision+'\n'+digest(exe)+'  fheroes2.exe\n',encoding='ascii')
    print('PASS',revision,'exe SHA256',digest(exe))

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--local',type=Path,default=repo.parent)
    parser.add_argument('--output',type=Path,help='New local directory outside the repository')
    options=parser.parse_args()
    if not __debug__:
        raise RuntimeError('Assertions must be enabled')
    if git('status','--porcelain'):
        raise RuntimeError('Commit your changes first. Only the HEAD revision is built.')
    out=options.output.resolve() if options.output else None
    if out and (out.exists() or out.is_relative_to(repo)):
        raise ValueError('Use a new folder outside the source repository')
    head=git('rev-parse','HEAD')
    print('Building Git revision',head,flush=True)
    with tempfile.TemporaryDirectory(prefix='watch-git-') as name:
        compile_and_test(options.local.resolve(),out,head,Path(name))
