#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
unset PYTHONOPTIMIZE
mkdir -p output build
for folder in src/01-* src/02-* src/04-* src/05-* src/06-* src/07-*; do
  log="output/$(basename "$folder").txt"
  python3 "$folder"/*.py > "$log"
  cat "$log"
done
python3 src/components/routers.py > output/router-checks.txt
cat output/router-checks.txt
java src/08-java/HelloEcho.java > output/08-java.txt
cat output/08-java.txt
sh src/03-nics/run.sh
sh src/components/capture.sh
node src/components/dissect.js
sh src/components/build.sh
for dir in src/13-* src/14-* src/15-*; do sh "$dir/run.sh"; done
python3 src/components/check_sim.py > output/13-15-checks.txt
cat output/13-15-checks.txt
python3 - <<'PY'
from pathlib import Path
logs = {'01-cables':7,'02-devices':9,'03-nics':3,'04-commands':4,'05-addresses':9,
        '06-rip':3,'07-ospf':3,'router-checks':3,'08-java':8,'09-http-source':2,
        '10-http-destination':2,'11-firewall':4,'12-services':3,'capture':2,'13-15-checks':6}
total = 0
for filename, count in logs.items():
    data=Path('output',filename+'.txt').read_text().splitlines()
    assert sum(line.startswith('PASS ') for line in data)==count, filename
    total+=count
summary=f'{total}/{sum(logs.values())} local checks passed across 15 activities.'
Path('output/summary.txt').write_text(summary+'\n')
print(summary)
PY
