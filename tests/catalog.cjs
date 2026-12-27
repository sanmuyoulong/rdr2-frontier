// Compare each menu resource with the public discovery tables. Read as text only.
const fs = require("node:fs"), assert = require("node:assert/strict");
const read = f=>fs.readFileSync("research/"+f+".lua","utf8").toLowerCase();
const models = read("peds_list"), pickups = read("pickup_list"), clothes = read("metaped_outfits"), weapons = read("weapons");
const src=fs.readFileSync("src/catalog.hpp","utf8");
const list=[...src.matchAll(/"(a_c_[a-z0-9_]+)"(?:,(0x[A-F0-9]+|0))?/g)];
const guns=[...src.matchAll(/"(weapon_[a-z0-9_]+)"/g)];
assert.equal(new Set(list.map(a=>a[1])).size,32);
assert.equal(new Set(guns.map(a=>a[1])).size,12);
for(const [,name,outfit] of list) {
    assert(models.includes('"'+name+'"'),name);
    assert(!name.includes("legendary") && !name.includes("_mp"));
    if(outfit && outfit!=="0") {
        const group=clothes.split('["'+name+'"]')[1]?.split('["')[0];
        assert(group && group.includes(outfit.toLowerCase()),name+" invalid outfit");
        assert(!group.split("\n").find(x=>x.includes(outfit.toLowerCase())).includes("legendary"));
    }
}
for(const [,name] of guns) {
    assert(weapons.includes(String.fromCharCode(96)+name+String.fromCharCode(96)),name);
    assert(pickups.includes('"pickup_'+name+'"'),name);
    assert(!name.includes("_mp") && !name.includes("exotic"));
}
console.log("PASS: 18 horse models, 14 regular animals, 12 weapon/pickup pairs");
