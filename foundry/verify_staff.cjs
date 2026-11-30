"use strict";
const assert=require("node:assert/strict");
const fs=require("node:fs");
const path=require("node:path");
const manifest=JSON.parse(fs.readFileSync(path.join(__dirname,"staff_registry.json"),"utf8"));
function validate(m) {
  assert.equal(m.schema_version,1);
  assert.equal(m.registry_id,"ethertech.home.staff");
  assert.equal(m.status,"experimental");
  assert.equal(m.product.display_name,"DEFACTO TOWN");
  assert.equal(m.product.world_engine,"HOME");
  assert.equal(m.capability_contract.provider_binding,"unconfigured");
  assert.equal(m.capability_contract.requires_authorization,true);
  assert.equal(m.capability_contract.grants_are_separate,true);
  const capabilities=["conversation","research","image.inspect","image.render","graphics.research","soundware.research","code.assist","artifact.review"];
  assert.deepEqual(m.capability_contract.available_for_request,capabilities);
  assert.equal(m.authority.owner,"captain.root");
  assert.deepEqual(m.authority.staff_grants,[]);
  assert.deepEqual(m.runtime_policy,{default_state:"dormant",auto_start:false,background_execution:false,identity_is_authority:false,requires_external_authorization:true,world_projection_read_only:true});
  const names=["SAELIS","OP","AXIOM","FORM","VERIS","PROBE","MERCURY","LEDGER"];
  assert.deepEqual(m.staff.map(s=>s.name),names);
  assert.equal(new Set(m.staff.map(s=>s.id)).size,8);
  assert.equal(new Set(m.staff.map(s=>s.orca.tree_ref)).size,8);
  for(const s of m.staff){
    assert.equal(s.id,"ethertech.staff."+s.name.toLowerCase());
    assert.equal(s.initial_state,"dormant");
    assert.deepEqual(s.granted_scopes,[]);
    assert.equal(s.embodiment.asset_id,null);
    assert.equal(s.orca.progression,"unassigned");
    assert.ok(s.responsibilities.length>0);
    assert.ok(s.preferred_capabilities.length>0 && s.preferred_capabilities.every(c=>capabilities.includes(c)));
  }
}
validate(manifest);
for(const edit of [m=>m.runtime_policy.auto_start=true,m=>m.staff[1].granted_scopes.push("repository:write"),m=>m.staff[0].initial_state="active",m=>m.staff[0].id=m.staff[1].id,m=>m.staff.pop(),m=>m.capability_contract.requires_authorization=false,m=>m.capability_contract.provider_binding="live",m=>m.staff[0].preferred_capabilities.push("repository:write")]){
  const bad=JSON.parse(JSON.stringify(manifest));edit(bad);assert.throws(()=>validate(bad));
}
console.log("STAFF_REGISTRY_DORMANT_OK");
