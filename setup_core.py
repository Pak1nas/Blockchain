"""Windows x64. Atsisiunčia tik patikrinus pasirašytą kontrolinių sumų sąrašą."""
from pathlib import Path
import tempfile, hashlib, subprocess, shutil, urllib.request, zipfile, os
from build import ROOT,require
VERSION='32.1'
NAME=f'bitcoin-{VERSION}-win64.zip'
SHA='b5b0c2cd007d69e96880907c79f9ae19ae82728f95fc8c923b4a07dab795b45d'
KEY='E777299FC265DD04793070EB944D35F9AC3DB76A'
HOME=Path.home()/'MIF-BTC-tools'
BIN=HOME/f'bitcoin-{VERSION}'/'bin'

def verify():
    directory=ROOT/'verify'
    gpg=shutil.which('gpg') or next((str(f) for f in [
        Path(r'C:\Program Files (x86)\GnuPG\bin\gpg.exe'),
        Path(r'C:\Program Files\GnuPG\bin\gpg.exe'),
        Path(r'C:\Program Files\Git\usr\bin\gpg.exe')] if f.exists()),None)
    require(gpg,'Įdiek Gpg4win ir atidaryk naują terminalą.')
    with tempfile.TemporaryDirectory() as temp:
        cmd=[gpg,'--batch','--homedir',temp,'--no-autostart']
        keyring=str(Path(temp)/'public.gpg')
        subprocess.run(cmd+['--output',keyring,'--dearmor','fanquake.gpg'],cwd=directory,check=True)
        cmd+=['--no-default-keyring','--keyring',keyring]
        status=subprocess.check_output(cmd+['--status-fd','1','--verify','all.SHA256SUMS.asc','all.SHA256SUMS'],cwd=directory,text=True)
        require(any(line.startswith('[GNUPG:] VALIDSIG ') and line.split()[-1]==KEY
                    for line in status.splitlines()),'Neatitinka pasirašiusio rakto atspaudas')
        sums=(directory/'all.SHA256SUMS').read_text()
        require(any(line.split()==[SHA,NAME] for line in sums.splitlines()),'Nesutampa leidimas')
    print('GPG OK',KEY)

def install():
    verify()
    require(os.name=='nt','Automatinis diegimas skirtas Windows x64')
    HOME.mkdir(exist_ok=True)
    file=HOME/NAME
    if not file.exists():
        url=f'https://bitcoincore.org/bin/bitcoin-core-{VERSION}/'+NAME
        print(url)
        with urllib.request.urlopen(url,timeout=120) as response, file.with_suffix('.part').open('wb') as out:
            shutil.copyfileobj(response,out)
        file.with_suffix('.part').replace(file)
    require(hashlib.sha256(file.read_bytes()).hexdigest()==SHA,'Bloga ZIP kontrolinė suma. Patikrink '+str(file))
    with zipfile.ZipFile(file) as z:
        for app in ['bitcoin-cli.exe','bitcoind.exe']:
            z.extract(f'bitcoin-{VERSION}/bin/'+app,HOME)
    (ROOT/'verification.txt').write_text(f'{NAME}\nSHA256 {SHA}\nVALIDSIG primary {KEY}\n')
    print('SHA256 OK',BIN)

if __name__=='__main__':
    install()
