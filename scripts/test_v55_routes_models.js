const assert=require('assert'),{validate,route,dots}=require('../cef/savana/gps-route.js'),{decode}=require('../cef/savana/gallery-model.js');
// Bent route: a fake diagonal would skip the intermediate junction.
const graph=validate({version:1,nodes:[[0,0,0,[1]],[0,50,0,[2]],[50,50,0,[3]],[100,50,0,[]],[500,500,0,[5]],[520,500,0,[]]]});
const p=route(graph,[0,0,0],[100,50,0]);assert.deepEqual(p,[[0,0,0],[0,50,0],[50,50,0],[100,50,0]]);
assert(dots(p,[0,0,0]).every(([x,y])=>x===0||y===50));assert(dots(p,[0,0,0]).length<=32);
assert.deepEqual(route(graph,[0,0,0],[520,500,0]),[]);assert.deepEqual(route(graph,[100,50,0],[0,0,0]),[]);
assert.throws(()=>validate({version:1,nodes:[[0,0,0,[99]],[1,0,0,[]]]}));
// A small original test triangle, not an existing game's asset.
const coords=Buffer.alloc(36);[0,0,0,1,0,0,0,1,0].forEach((v,i)=>coords.writeFloatLE(v,i*4));
const json={asset:{version:"2.0"},buffers:[{byteLength:36}],bufferViews:[{buffer:0,byteLength:36}],accessors:[{bufferView:0,componentType:5126,count:3,type:"VEC3"}],materials:[{name:"body"}],meshes:[{primitives:[{attributes:{POSITION:0},material:0}]}],nodes:[{mesh:0}],scenes:[{nodes:[0]}],scene:0};let j=Buffer.from(JSON.stringify(json));j=Buffer.concat([j,Buffer.alloc((4-j.length%4)%4,32)]);
const h=Buffer.alloc(12);h.writeUInt32LE(0x46546c67);h.writeUInt32LE(2,4);h.writeUInt32LE(12+8+j.length+8+coords.length,8);function chunk(b,t){const c=Buffer.alloc(8);c.writeUInt32LE(b.length);c.writeUInt32LE(t,4);return Buffer.concat([c,b])}
const buf=Buffer.concat([h,chunk(j,0x4e4f534a),chunk(coords,0x004e4942)]),array=buf.buffer.slice(buf.byteOffset,buf.byteOffset+buf.byteLength);const parsed=decode(array);
assert.equal(parsed.parts[0].count,3);assert(parsed.parts[0].paint);assert(parsed.parts[0].out.every(Number.isFinite));assert.throws(()=>decode(new ArrayBuffer(20)));
console.log('PASS: linked road A* (no diagonal, no disconnected fallback), bounded route dots, GLB mesh/paint and malformed asset checks.');
