// SPDX-License-Identifier: AGPL-3.0-or-later
// Code d'accès par défi-réponse : le code ne quitte jamais le téléphone (components/pageauth).
// SHA-256 et HMAC en JavaScript : la page est servie en HTTP, où crypto.subtle n'existe pas.
// Vecteur commun avec le test PC test_sha256 : tools/test_tlauth.html.
var TLA=(function(){
const K=new Uint32Array([0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,0xe49b69c1,0xefbe4786,
0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,
0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,
0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,
0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2]);
const W=new Uint32Array(64);
function sha256(m){
  const l=m.length,n=((l+9+63)>>6)<<6,b=new Uint8Array(n);b.set(m);b[l]=0x80;
  const dv=new DataView(b.buffer);dv.setUint32(n-8,Math.floor(l/0x20000000));dv.setUint32(n-4,(l<<3)>>>0);
  let h0=0x6a09e667,h1=0xbb67ae85,h2=0x3c6ef372,h3=0xa54ff53a,h4=0x510e527f,h5=0x9b05688c,h6=0x1f83d9ab,h7=0x5be0cd19;
  const r=(x,k)=>(x>>>k)|(x<<(32-k));
  for(let o=0;o<n;o+=64){
    for(let i=0;i<16;i++)W[i]=dv.getUint32(o+4*i);
    for(let i=16;i<64;i++){const a=W[i-15],c=W[i-2];
      W[i]=(W[i-16]+(r(a,7)^r(a,18)^(a>>>3))+W[i-7]+(r(c,17)^r(c,19)^(c>>>10)))>>>0}
    let a=h0,bb=h1,c=h2,d=h3,e=h4,f=h5,g=h6,h=h7;
    for(let i=0;i<64;i++){
      const t1=(h+(r(e,6)^r(e,11)^r(e,25))+((e&f)^(~e&g))+K[i]+W[i])>>>0;
      const t2=((r(a,2)^r(a,13)^r(a,22))+((a&bb)^(a&c)^(bb&c)))>>>0;
      h=g;g=f;f=e;e=(d+t1)>>>0;d=c;c=bb;bb=a;a=(t1+t2)>>>0}
    h0=(h0+a)>>>0;h1=(h1+bb)>>>0;h2=(h2+c)>>>0;h3=(h3+d)>>>0;h4=(h4+e)>>>0;h5=(h5+f)>>>0;h6=(h6+g)>>>0;h7=(h7+h)>>>0}
  const out=new Uint8Array(32),ov=new DataView(out.buffer);
  [h0,h1,h2,h3,h4,h5,h6,h7].forEach((v,i)=>ov.setUint32(4*i,v));return out}
const cat=(...a)=>{const o=new Uint8Array(a.reduce((s,x)=>s+x.length,0));let k=0;a.forEach(x=>{o.set(x,k);k+=x.length});return o};
function hmac(key,msg){
  if(key.length>64)key=sha256(key);
  const ip=new Uint8Array(64),op=new Uint8Array(64);ip.set(key);op.set(key);
  for(let i=0;i<64;i++){ip[i]^=0x36;op[i]^=0x5c}
  return sha256(cat(op,sha256(cat(ip,msg))))}
const utf8=s=>new TextEncoder().encode(s);
const hex=b=>Array.from(b,x=>x.toString(16).padStart(2,'0')).join('');
const unhex=s=>new Uint8Array((s.match(/../g)||[]).map(x=>parseInt(x,16)));
function derive(salt,code,iter){let h=hmac(salt,utf8(code));for(let i=0;i<iter;i++)h=hmac(salt,h);return h}
return{sha256,hmac,hex,unhex,derive,
  // Défi de GET /api/challenge → {f: champs à envoyer, h: clé H (reste dans la page)}.
  login(ch,code){const h=derive(unhex(ch.salt),code,ch.iter);
    return{f:{nonce:ch.nonce,resp:hex(hmac(h,cat(utf8('TLLOGIN1'),unhex(ch.nonce))))},h}},
  change(ch,oldCode,newCode){const n=unhex(ch.nonce),hn=derive(unhex(ch.nsalt),newCode,ch.iter);
    if(!ch.code)return{f:{nonce:ch.nonce,hn:hex(hn)},h:hn};
    const h=derive(unhex(ch.salt),oldCode,ch.iter),ks=hmac(h,cat(utf8('TLNEW1'),n)),enc=hn.map((x,i)=>x^ks[i]);
    return{f:{nonce:ch.nonce,enc:hex(enc),mac:hex(hmac(h,cat(utf8('TLCHG1'),n,enc)))},h:hn}},
  // Clé de l'appareil après connexion : K = HMAC(H, "TLDEV1" ‖ nonce ‖ id), en hexadécimal.
  devKey(h,nonce,id){return hex(hmac(h,cat(utf8('TLDEV1'),unhex(nonce),unhex(id))))},
  // Signature d'une commande (pageauth.h) ; body : texte du corps ('' si aucun).
  bodyHash(body){return body?hex(sha256(utf8(body))):'-'},
  reqMac(k,method,uri,ctr,bodyHex){return hex(hmac(unhex(k),utf8('TLREQ1\n'+method+'\n'+uri+'\n'+ctr+'\n'+bodyHex)))},
  // Champ secret chiffré par la clé de l'appareil, propre à la requête (compteur).
  seal(k,ctr,field,text){const d=utf8(text),kk=unhex(k);
    for(let b=0;b*32<d.length;b++){const s=hmac(kk,utf8('TLENC1\n'+ctr+'\n'+field+'\n'+b));
      for(let i=0;i<32&&b*32+i<d.length;i++)d[b*32+i]^=s[i]}
    return hex(d)}}})();
