"use strict";
const assert=require("node:assert/strict"),fs=require("node:fs"),vm=require("node:vm"),cp=require("node:child_process"),crypto=require("node:crypto"),path=require("node:path");
const html=fs.readFileSync(path.join(__dirname,"home_city.html"),"utf8");
const source=html.match(/<script id="city-model">([\s\S]*?)<\/script>/)[1];
const City=vm.runInNewContext(source+"\nCity");
const event=(seq,role,code,tone,detail="")=>JSON.stringify({schema:1,seq,role,code,tone,detail});
const parsed=City.parse([event(1,"HOME","MISSION_BEGIN","active"),event(2,"HOME","MISSION_ABORT","error"),event(3,"HOME","JOURNAL_RECORDS","info")].join("\n"));
assert.equal(City.project(parsed).districts.HOME.signal,"error");
assert.equal(City.project(parsed).districts.HAKUI.signal,"unobserved");
assert.equal(City.project(parsed).observed,1);
assert.throws(()=>City.parse(event(2,"HOME","MISSION_COMMIT","success")));
assert.throws(()=>City.parse(event(1,"HOME","REJECTED","success")));
assert.throws(()=>City.parse(event(1,"PROBE","__proto__","error")));
assert.throws(()=>City.parse("null"));
assert.throws(()=>City.parse(""));
assert.throws(()=>City.parse("x".repeat(1048577)));
assert.equal(City.parse(event(1,"PROBE","REJECTED","error","<script>")).length,1);
if(process.argv[2]){
 const fixture=path.join(__dirname,"fixture.txt"),digest=crypto.createHash("sha256").update(fs.readFileSync(fixture)).digest("hex");
 for(const deny of [false,true]){
  const child=cp.spawnSync(process.argv[2],["--events-jsonl",fixture,digest,...(deny?["--observe-only"]:[])],{encoding:"utf8",timeout:15000});
  assert.equal(child.status,deny?1:0,child.stderr);
  const p=City.project(City.parse(child.stdout));
  assert.equal(p.districts.HOME.signal,deny?"unobserved":"success");
  assert.equal(p.errors,deny?1:0);
 }
}
console.log("CITY_PROJECTION_OK");
