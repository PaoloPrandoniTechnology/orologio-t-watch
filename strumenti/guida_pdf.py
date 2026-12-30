"""La guida della pagina del telefono in PDF, da mandare a chi usa l'orologio: python strumenti/guida_pdf.py Giulia docs/corsa-guida.pdf
Pagine strette come un telefono, un argomento per pagina. Serve Microsoft Edge o Chrome."""
import json, os, pathlib, shutil, subprocess, sys, tempfile
nome, fuori = sys.argv[1], pathlib.Path(sys.argv[2]).resolve()
html = (pathlib.Path(__file__).parent.parent / 'dati/corsa.html').read_text(encoding='utf8')
dati = json.dumps({'nome': nome, 'imp': {'tema': 0}, 'sess': [], 'corse': []})
prima = f'<script>window.fetch=async()=>({{json:async()=>({dati})}})</script>'
stile = '''<style>*{animation:none!important;-webkit-print-color-adjust:exact;print-color-adjust:exact}html,body{background:none!important;padding:0!important;margin:0!important;max-width:none!important}
nav,.indice,#ciao,#sotto,#salva,.g button{display:none!important}.g section{width:420px;margin:0!important;padding:30px 24px 34px;border:0!important;border-radius:0!important;break-after:page;break-inside:avoid;backdrop-filter:none!important;
background:#1a0e1d!important}.g section:last-child{break-after:auto}.g section>p{font-size:17px}</style>'''
dopo = '''<script>setTimeout(()=>{apri('guida');const g=document.querySelector('.g');g.insertAdjacentHTML('afterbegin',`<section style="text-align:center;padding-top:70px"><svg viewBox="6 6 128 128" style="width:300px;margin:auto;display:block">${fiore(1)}<g transform="translate(70 70) scale(1.35) translate(-71.5 -60)">${scarpa}</g></svg><h2 style="font-size:42px;margin-top:34px">Ciao, ${D.nome}</h2><p style="font-size:20px">Questo è il tuo orologio per correre.<br>Il telefono resta a casa.</p><div class="dico" style="font-size:17px">Guarda le figure, prova con calma.<br><b>Non puoi rompere niente.</b></div></section>`);
let c='';g.querySelectorAll('section').forEach((s,i)=>{s.style.page='p'+i;c+=`@page p${i}{size:420px ${Math.ceil(s.getBoundingClientRect().height)+1}px;margin:0}`});const t=document.createElement('style');t.textContent=c;document.head.append(t)},400)</script>'''
edge = next(p for p in (r'C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe', shutil.which('google-chrome'), shutil.which('chromium'), r'C:\Program Files\Google\Chrome\Application\chrome.exe') if p and os.path.exists(p))
with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as d:
    p = pathlib.Path(d) / 'guida.html'
    p.write_text(html.replace('<head>', '<head>' + prima, 1).replace('</head>', stile + '</head>', 1).replace('</body>', dopo + '</body>', 1), encoding='utf8')
    subprocess.run([edge, '--headless', '--disable-gpu', f'--user-data-dir={d}/profilo', '--no-pdf-header-footer', '--virtual-time-budget=4000', f'--print-to-pdf={fuori}', p.as_uri()], check=True, timeout=60, stderr=subprocess.DEVNULL)
print(fuori, fuori.stat().st_size // 1024, 'KB')
