"""Wi-Fi e Bluetooth insieme non lasciano posto nella memoria veloce (IRAM): le funzioni di calendario della libreria C passano nella memoria normale.
Lavora su una copia dello schema di Arduino dentro .pio, l'originale non si tocca."""
Import("env")
import pathlib, re
for d in env["LIBPATH"]:
    f = pathlib.Path(env.subst(str(d))) / "sections.ld"
    if f.exists() and "sdk" in f.parts: break
s = f.read_text()
for n in ("strftime", "mktime", "tzset_r", "gmtime_r"):
    s, a = re.subn(rf"\n *\*libc\.a:lib_a-{n}\.\*\(\.literal[^\n]*", "", s)
    righe = [r.replace(f" *libc.a:lib_a-{n}.*", "") if "EXCLUDE_FILE" in r and ".literal" in r else r for r in s.split("\n")]
    s = "\n".join(righe); assert a == 1, n
q = pathlib.Path(env.subst("$BUILD_DIR")) / "ld"; q.mkdir(parents=True, exist_ok=True)
if not (q / "sections.ld").exists() or (q / "sections.ld").read_text() != s: (q / "sections.ld").write_text(s)
env.Prepend(LIBPATH=[str(q)])
