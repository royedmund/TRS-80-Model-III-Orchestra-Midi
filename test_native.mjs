// Dependency-free source-level regression harness; not a CPU emulator.
import {readFileSync} from 'node:fs';
function verify(source) {
 const R=["A","B","C","D","E","H","L"], P=["BC","DE","HL","SP"], labels={}, code={}, mem0=new Uint8Array(65536);
 function parse(s){return s.split("\n").map(x=>x.split(";")[0].trim().toUpperCase()).filter(Boolean);}
 function value(x){if(x.includes("+")){const [a,b]=x.split("+");return value(a)+value(b)}if(/^[0-9A-F]+H$/.test(x))return parseInt(x.slice(0,-1),16);if(/^\d+$/.test(x))return +x;if(x in labels)return labels[x];throw Error("unknown "+x)}
 function size(op,a,b){if(op==="DB")return a.split(",").length;if(op==="DW")return 2*a.split(",").length;if(op==="LD"){if(R.includes(a)&&R.includes(b)||a==="A"&&["(HL)","(DE)"].includes(b)||["(HL)","(DE)"].includes(a)&&b==="A")return 1;if(P.includes(a))return b.startsWith("(")?(a==="HL"?3:4):3;if(a.startsWith("(")&&a!=="(HL)")return P.includes(b)&&b!=="HL"?4:3;if(b.startsWith("(")&&b!=="(HL)")return 3;return 2}if(["CALL","JP"].includes(op))return 3;if(["JR","DJNZ","SRL","BIT","IN","OUT"].includes(op)||op==="SBC")return 2;if(op==="ADD"&&a==="HL")return 1;if(["ADD","SUB","AND","XOR","OR","CP"].includes(op))return R.includes(b||a)||(b||a)==="(HL)"?1:2;if(["RET","PUSH","POP","INC","DEC","EX"].includes(op))return 1;throw Error("size "+op);}
 let pc=0,org=0;
 for(let line of parse(source)){if(line.includes(":")){const i=line.indexOf(":");labels[line.slice(0,i).trim()]=pc;line=line.slice(i+1).trim();if(!line)continue;}const m=line.match(/^(\S+)(?:\s+(.*))?$/);const op=m[1],args=m[2]||"";const [a="",b=""]=args.split(",").map(x=>x.trim());if(op==="ORG"){pc=org=value(a);continue}const len=size(op,op==="DB"||op==="DW"?args:a,b);code[pc]={op,a,b,args,len};pc+=len;}
 const end=pc;
 for(const [k,v] of Object.entries(code)){const addr=+k;if(v.op==="DB"||v.op==="DW"){let i=addr;for(const x of v.args.split(",")){const w=value(x.trim());mem0[i++]=w&255;if(v.op==="DW")mem0[i++]=w>>8;}delete code[k]}else if(v.op==="JR"||v.op==="DJNZ"){const off=value(v.b||v.a)-(addr+2);if(off< -128||off>127)throw Error("branch range "+addr+" "+off);}}
 if(org!==0x5400||end>0x58ff)throw Error("memory budget");
 function run({stride=6,parts=[{records:[[1,0x9a,0x9a,0x38,0x38,0x38]]}],stopAfter=null,timeout=false,invalidSpan=false}={}){
  const m=mem0.slice(),r={A:0,B:0,C:0,D:0,E:0,H:0,L:0,SP:0xf000},out=[],stack=[];let z=false,c=false,ip=org,steps=0,exit=0;
  const word=(p,v)=>{m[p]=v&255;m[p+1]=v>>8};word(0x5cc5,invalidSpan?0x6bc4:0xafff);m[0x67b1]=stride;m[0x5b01]=1;word(0x6b16,0x7000);
  parts.forEach((part,i)=>{const h=0x7000+0x100*i,p=h+12;word(h,part.next===undefined?(i+1<parts.length?h+0x100:0):part.next);m[h+8]=part.unit||1;m[h+9]=1;word(h+10,p);let k=p;for(const row of part.records)for(const b of row)m[k++]=b;m[k]=255;});
  const pair=x=>x==="SP"?r.SP:(r[x[0]]<<8)|r[x[1]];
  const setPair=(x,v)=>{v&=65535;if(x==="SP")r.SP=v;else{r[x[0]]=v>>8;r[x[1]]=v&255}};
  const addr=x=>P.includes(x)?pair(x):value(x);
  function get(x){if(R.includes(x))return r[x];if(P.includes(x))return pair(x);if(x.startsWith("(")){const p=addr(x.slice(1,-1));if(p===0x3840&&stopAfter!==null&&out.length>=stopAfter)return 4;return m[p]}return value(x)}
  function set(x,v){if(R.includes(x))r[x]=v&255;else if(P.includes(x))setPair(x,v);else m[addr(x.slice(1,-1))]=v&255}
  const cond=x=>x==="Z"?z:x==="NZ"?!z:x==="C"?c:x==="NC"?!c:(()=>{throw Error("condition "+x)})();
  function jump(t){if([0x6534,0x6ab6,0x6aa2,0x6a9d].includes(t)){exit=t;return;}ip=t;}
  while(!exit){if(++steps>2000000)throw Error("step limit");const i=code[ip];if(!i)throw Error("bad pc "+ip.toString(16));const at=ip;ip+=i.len;const {op,a,b}=i;
   switch(op){
    case "LD": if(P.includes(a)&&b.startsWith("(")){const p=addr(b.slice(1,-1));set(a,m[p]+256*m[p+1]);}else if(a.startsWith("(")&&P.includes(b))word(addr(a.slice(1,-1)),pair(b));else set(a,at===labels.WAIT_COUNT&&m[at+1]?m[at+1]:get(b));break;
    case "INC":case "DEC":{let v=get(a)+(op==="INC"?1:-1);set(a,v);if(!P.includes(a))z=(v&255)===0;break;}
    case "ADD":if(a==="HL"){const v=pair(a)+pair(b);set(a,v);c=v>65535;}else{const v=r.A+get(b);r.A=v&255;c=v>255;z=!r.A;}break;
    case "SBC":{const v=pair(a)-pair(b)-Number(c);set(a,v);c=v<0;z=(v&65535)===0;break;}
    case "SUB":case "CP":{const v=r.A-get(a);c=v<0;z=(v&255)===0;if(op==="SUB")r.A=v&255;break;}
    case "OR":case "XOR":case "AND":r.A=op==="OR"?r.A|get(a):op==="XOR"?r.A^get(a):r.A&get(a);z=!r.A;c=false;break;
    case "SRL":{const v=get(a);c=!!(v&1);set(a,v>>1);z=(v>>1)===0;break;}
    case "BIT":z=!(get(b)&(1<<get(a)));break;
    case "EX":{const v=pair(a);setPair(a,pair(b));setPair(b,v);break;}
    case "PUSH":stack.push(a==="AF"?[r.A,z,c]:pair(a));break;
    case "POP":{const v=stack.pop();if(a==="AF")[r.A,z,c]=v;else setPair(a,v);break;}
    case "CALL":if(!b||cond(a)){const t=value(b||a);if(t===0x6a46){z=true;}else{stack.push(ip);jump(t)}}break;
    case "JP":case "JR":if(!b||cond(a))jump(value(b||a));break;
    case "DJNZ":r.B=(r.B-1)&255;if(r.B)jump(value(a));break;
    case "RET":if(!a||cond(a))jump(stack.pop());break;
    case "IN":r.A=timeout?0:0x40;break;
    case "OUT":if(addr(a.slice(1,-1))===0xeb)out.push(r.A);break;
    default:throw Error(op);
   }
  }
  return {out,exit,steps};
 }
 function eq(got,want,name){if(JSON.stringify(got)!==JSON.stringify(want))throw Error(name+": "+JSON.stringify(got)+" != "+JSON.stringify(want))}
 const on=(ch,p)=>[0x90+ch,p,80],off=(ch,p)=>[0x90+ch,p,0],programs=[0,48,73,71,32];
 const init=k=>[0x58,...programs.slice(0,k).flatMap((p,i)=>[0xc0+i,p])];
 let count=0;
 for(const k of [3,4,5]){const pitch=[0x9a,0x9a,0x9c,0x9e,0xa0].slice(0,k);const notes=[60,60,61,62,63].slice(0,k);const r=run({stride:k+1,parts:[{records:[[1,...pitch],[1,...pitch],[1,...pitch.map(()=>0x38)]]}]});eq(r.exit,0x6534,"normal return");eq(r.out,[...init(k),...notes.flatMap((p,i)=>on(i,p)),...notes.flatMap((p,i)=>off(i,p)),0xf4],"voice stride "+k);count++;}
 let r=run({stride:4,parts:[{records:[[1,0x9a,0x38,0x38]]},{records:[[1,0x9c,0x39,0x37],[1,0x38,0x38,0x38]]}]});eq(r.out,[...init(3),...on(0,60),...off(0,60),...on(0,61),...off(0,61),0xf4],"linked parts");count++;
 r=run({stride:4,parts:[{records:[[17,0x38,0x38,0x38]]}]});eq(r.out,[...init(3),0xfe,0xf4],"rest heartbeat");count++;
 r=run({stride:4,parts:[{records:[[1,0x9a,0x38,0x38]]}],stopAfter:10});eq(r.exit,0x6ab6,"break return");eq(r.out,[...init(3),...on(0,60),...off(0,60),0xf4],"break cleanup");count++;
 r=run({stride:7});eq(r.exit,0x6aa2,"invalid stride");eq(r.out,[],"no session for bad stride");count++;
 r=run({stride:4,parts:[{next:0x7000,records:[]}]});eq(r.exit,0x6aa2,"self-link");eq(r.out,[...init(3),0xf4],"bad link cleanup");count++;
 r=run({invalidSpan:true});eq(r.exit,0x6aa2,"bounds");eq(r.out,[...init(5),0xf4],"bounds cleanup");count++;
 r=run({timeout:true});eq(r.exit,0x6ab6,"uart timeout");eq(r.out,[],"timeout no recursion");count++;
 return {tests:count,bytes:end-org};
}
console.log(verify(readFileSync(new URL('./ORCHMIDI.ASM',import.meta.url),'utf8')));
