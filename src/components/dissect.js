const fs = require("node:fs");
const assert = require("node:assert/strict");
const { Wiregasm } = require("@goodtools/wiregasm");
const loader = require("@goodtools/wiregasm/dist/wiregasm.js");

async function inspect() {
  const ws = new Wiregasm();
  await ws.init(loader, {
    locateFile: f => require.resolve("@goodtools/wiregasm/dist/" + f),
    handleStatus: () => {}
  });
  let current = "";
  for (const lab of ["09-http-source","10-http-destination","11-firewall","12-services"]) {
    const cases = JSON.parse(fs.readFileSync("src/"+lab+"/filters.json", "utf8"));
    const log = ["Wireshark engine | ns-3 simulated packets | " + lab];
    for (const [capture, filter, expected] of cases) {
      const filename = capture + ".pcap";
      if (filename !== current) {
        const load = ws.load(filename, fs.readFileSync("output/" + filename));
        assert.equal(load.code, 0, load.error);
        current = filename;
      }
      const result = ws.frames(filter, 0, 100);
      assert.equal(result.matched, expected, filter);
      log.push("PASS " + filename + " | " + filter + " | matches " + result.matched);
      for (let i=0; i<result.frames.size(); i++) {
        const frame = result.frames.get(i);
        const c = frame.columns;
        log.push("  #" + frame.number + "  " + c.get(2) + " -> " + c.get(3));
        log.push("  " + c.get(4) + "  " + c.get(6).trim());
        c.delete();
      }
      result.frames.delete();
    }
    fs.writeFileSync("output/" + lab + ".txt", log.join("\n") + "\n");
    console.log(log.join("\n"));
  }
  ws.destroy();
}
inspect().catch(error => { console.error(error); process.exitCode = 1; });
