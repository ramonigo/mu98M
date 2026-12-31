const test=require('node:test'),assert=require('node:assert/strict'),fs=require('node:fs'),path=require('node:path');
const root=path.resolve(__dirname,'../../server/MuServer/Data');
function sections(text){let current=null,out={};for(const line of text.split(/\r?\n/)){const t=line.split('//')[0].trim();if(!t)continue;if(current===null){current=Number(t);out[current]=[];}else if(t==='end')current=null;else out[current].push(t.split(/\s+/));}return out;}
test('golden monsters retain their guaranteed Kundun boxes without an empty advanced override',()=>{
 const bindings=fs.readFileSync(path.join(root,'EventItemBagManager.txt'),'utf8').split(/\r?\n/).map(l=>l.split('//')[0].trim()).filter(l=>l&&l!=='end').map(l=>l.split(/\s+/));
 const expected=[[23,43,8],[24,78,8],[25,54,9],[26,53,9],[27,79,10],[28,80,10],[29,81,11],[30,82,12],[31,83,11]];
 for(const [index,monster,level] of expected){
  assert.equal(Number(bindings[index][2]),monster);
  const name=fs.readdirSync(path.join(root,'EventItemBag')).find(n=>n.startsWith(String(index).padStart(3,'0')+' - '));
  const data=sections(fs.readFileSync(path.join(root,'EventItemBag',name),'utf8'));
  assert.equal(Number(data[0][0][2]),100,name);assert.equal(Number(data[0][0][3]),1,name);
  assert.equal(data[1].length,1,name);assert.equal(data[1][0][0],'14,011');assert.equal(Number(data[1][0][1]),level);assert.equal(Number(data[1][0][2]),level);
  assert.equal((data[2]||[]).length,0,'An active empty advanced group suppresses the normal drop: '+name);
 }
});
