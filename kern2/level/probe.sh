#!/bin/sh
# Eine geaenderte Bauliste ausprobieren, ohne LISTEN.md anzufassen: probe.sh "1 PS1" [Optionen fuer billig.mjs] < Block
# Block: Zeilen wie in LISTEN.md. Beginnt er mit @, ersetzt er den ganzen Block, sonst nur gleichnamige Zeilen (T, SAND, Wege) und den Bau, falls einer dabei ist.
set -eu
h=$(cd "$(dirname "$0")" && pwd); t=$(mktemp -d); trap 'rm -rf "$t"' EXIT; w=$1; shift; cat > "$t/neu"
node -e '
const fs=require("fs"),[,wo,neu,alt,aus]=process.argv,L=fs.readFileSync(alt,"utf8").split("\n"),i=L.findIndex(z=>z.startsWith("@"+wo+" "));let j=i+1;while(L[j]!==""&&!L[j].startsWith("```"))j++;
let B=L.slice(i,j),N=fs.readFileSync(neu,"utf8").split("\n").map(s=>s.trim()).filter(Boolean);const bau=z=>/^W?[.ZHBG] \S/.test(z),name=z=>/^[A-Z]:/.test(z)?z[0]+":":z.split(" ")[0];
if(N[0][0]==="@")B=N;else{if(N.some(z=>z==="WEGE NEU")){B=B.filter(z=>!/^[A-Z]:/.test(z));N=N.filter(z=>z!=="WEGE NEU");}
 const hatBau=N.some(bau),hatN=N.some(z=>/^N /.test(z)),k=N.filter(z=>!bau(z)&&!/^N /.test(z)),teile={kopf:B[0],T:[],S:[],bau:[],n:[],w:[]};
 for(const z of B.slice(1))(bau(z)?teile.bau:/^N /.test(z)?teile.n:/^T /.test(z)?teile.T:/^(SAND|KAM)/.test(z)?teile.S:teile.w).push(z);
 if(hatBau)teile.bau=N.filter(bau);if(hatN)teile.n=N.filter(z=>/^N /.test(z));for(const z of k){const a=/^T /.test(z)?teile.T:/^(SAND|KAM)/.test(z)?teile.S:teile.w,q=a.findIndex(y=>name(y)===name(z));if(q>=0)a[q]=z;else a.push(z);}
 B=[teile.kopf,...teile.T,...teile.S,...teile.bau,...teile.n,...teile.w];}
L.splice(i,j-i,...B);fs.writeFileSync(aus,L.join("\n"));if(process.env.SCHREIB)fs.writeFileSync(alt,L.join("\n"));' "$w" "$t/neu" "$h/LISTEN.md" "$t/LISTEN.md"
export LV_ENTWURF="$t/LISTEN.md"; node "$h/erzeuge.mjs" "$t" 2>&1 | grep "^Level ${w% *} ${w#* }" || true
[ -n "${NUR:-}" ] || node "$h/billig.mjs" --konsole "${w#* }" --level "${w% *}" --kurz "$@"
