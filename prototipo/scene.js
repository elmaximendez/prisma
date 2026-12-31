// Escena de Prisma. El cristal es la "I" del nombre: un cristal facetado con refracción y dispersión, y la luz que lo atraviesa.
window.Scene = function (canvas) {
  const gl = canvas.getContext('webgl2', { antialias: false, alpha: false, powerPreference: 'high-performance' }); if (!gl) return null;
  const FS = `#version 300 es
precision highp float; out vec4 O;
uniform vec2 R,C; uniform sampler2D W; uniform float V,Z,FL, T,F,A,CF,CA,D,ON,P; uniform float H[64];
const int N=18; vec4 pl[N];
float h1(vec2 p){p=fract(p*vec2(123.34,456.21));p+=dot(p,p+45.32);return fract(p.x*p.y);}
float ns(float x){float i=floor(x),f=fract(x);f=f*f*(3.-2.*f);return mix(h1(vec2(i,7.)),h1(vec2(i+1.,7.)),f);}
float lev(float x){float q=clamp(32.+x*15.,0.,62.);int i=int(q);float f=smoothstep(0.,1.,fract(q));vec3 u=vec3(H[max(i-1,0)]+H[i],H[i]+H[i+1],H[i+1]+H[min(i+2,63)])*.5;return mix((u.x+u.y)*.5,(u.y+u.z)*.5,f);}
vec3 cF(float t){return t<.5?mix(vec3(1.,.72,.28),vec3(1.,.33,.16),t*2.):mix(vec3(1.,.33,.16),vec3(.95,.07,.32),t*2.-1.);}
vec3 cA(float t){return t<.5?mix(vec3(.62,1.,.72),vec3(.16,.78,1.),t*2.):mix(vec3(.16,.78,1.),vec3(.45,.22,1.),t*2.-1.);}
void cut(){
  for(int i=0;i<6;i++){float a=(float(i)+.5)*1.0471976,b=float(i)*1.0471976;
    pl[i]=vec4(cos(a),0.,sin(a),.56);
    float u=mix(.42,.98,CA/2.),d=mix(.5,1.02,CF/2.);
    pl[i+6]=vec4(cos(a)*cos(u),sin(u),sin(a)*cos(u),.56*cos(u)+mix(.44,.5,CA/2.)*sin(u));
    pl[i+12]=vec4(cos(a)*cos(d),-sin(d),sin(a)*cos(d),.56*cos(d)+mix(.3,.42,CF/2.)*sin(d));
    if(i%2==0){pl[i+6].xyz=normalize(pl[i+6].xyz+vec3(0.,.12,0.));}
  }
}
vec3 env(vec3 d,float l){
  vec3 c=vec3(.022,.012,.03)+vec3(.05,.03,.075)*smoothstep(-.4,1.,d.y);
  float s1=smoothstep(.93,.97,dot(d,normalize(vec3(-.35,.75,.55)))),s2=smoothstep(.95,.98,dot(d,normalize(vec3(.6,.55,.6)))),s3=smoothstep(.9,.96,dot(d,normalize(vec3(.1,-.8,-.5))));
  c+=vec3(1.,.96,.92)*s1*1.5+vec3(.75,.85,1.)*s2*.9+vec3(.5,.3,.55)*s3*.5;
  c+=vec3(.9,.92,1.)*smoothstep(.03,.0,abs(d.y-.18))*smoothstep(.2,.9,-d.x)*.8;
  c+=vec3(1.,.97,.94)*pow(max(dot(d,normalize(vec3(-1.,-.12,.12))),0.),22.)*(1.2+3.*l);
  float df=dot(d,normalize(vec3(.8,-.55,.2))),da=dot(d,normalize(vec3(.8,.6,.2)));
  c+=cF(clamp((1.-df)*2.4,0.,1.))*pow(max(df,0.),7.)*F*(.7+2.2*l)*(1.-.6*D);
  c+=cA(clamp((1.-da)*2.4,0.,1.))*pow(max(da,0.),7.)*A*(.7+2.2*l)*(1.-.85*D);
  return c;
}
mat3 rot(float y,float z){float a=cos(y),b=sin(y),c=cos(z),s=sin(z);return mat3(a,0,b,0,1,0,-b,0,a)*mat3(c,s,0,-s,c,0,0,0,1);}
vec4 gem(vec2 p,float l){
  mat3 M=rot(T*.16+.35,-.16+.03*sin(T*.4)); vec3 ro=M*vec3(p,3.),rd=M*normalize(vec3(p*.05,-1.));
  float t0=-1e3,t1=1e3,t2=-1e3; vec3 n0=vec3(0);
  for(int i=0;i<N;i++){float k=dot(pl[i].xyz,rd),q=pl[i].w-dot(pl[i].xyz,ro);if(abs(k)<1e-5)continue;float t=q/k;if(k<0.){if(t>t0){t2=t0;t0=t;n0=pl[i].xyz;}else t2=max(t2,t);}else t1=min(t1,t);}
  float cov=smoothstep(0.,.012,t1-t0); if(t1<=t0) return vec4(0);
  mat3 I=transpose(M); vec3 pos=ro+rd*t0; float cs=max(-dot(n0,rd),0.),fr=.045+.955*pow(1.-cs,5.);
  vec3 col=env(I*reflect(rd,n0),l)*fr*1.6;
  for(int ch=0;ch<3;ch++){
    float ior=1.52+.055*float(ch),w=1.-fr,acc=0.; vec3 o=pos,d=refract(rd,n0,1./ior); float path=0.;
    for(int b=0;b<5;b++){
      float t=1e3; vec3 n=vec3(0); for(int i=0;i<N;i++){float k=dot(pl[i].xyz,d);if(k>1e-5){float q=(pl[i].w-dot(pl[i].xyz,o))/k;if(q>1e-4&&q<t){t=q;n=pl[i].xyz;}}}
      if(t>900.)break; o+=d*t;path+=t; vec3 r=refract(d,-n,ior); float f=1.;
      if(dot(r,r)>.01){float c=max(dot(d,n),0.);f=.045+.955*pow(1.-c,5.);acc+=w*(1.-f)*env(I*r,l)[ch]*exp(-path*.09);}
      w*=f; if(w<.02)break; d=reflect(d,n);
    }
    acc+=w*.05; col[ch]+=pow(acc,1.12)*1.7;
  }
  float e=1.-smoothstep(0.,.007,abs(t0-t2)*max(cs,.25)); col+=vec3(.95,.93,1.)*e*(.1+.4*l);
  col+=vec3(.9,.88,1.)*(1.-smoothstep(0.,.05,t1-t0))*.2;
  return vec4(col,cov);
}
// Luz del aire: el haz blanco y los dos abanicos.
vec3 light(vec2 q,out float dust,out float y){
  float r=length(q),l0=lev(0.),L=lev(-q.x); vec3 c=vec3(.075,.035,.1)*exp(-r*2.4)*(.25+.9*l0);
  float in_=smoothstep(.02,-.04,q.x),out_=1.-in_;
  y=q.y-q.x*(q.x<0.?.13:-.045); float wd=.006+.026*L*L+.006*L; float core=exp(-y*y/(wd*wd)),halo=.0011/(y*y*9.+.0045)*.05/(1.+abs(y)*3.);
  c+=(vec3(1.,.97,.93)*core*(1.1+1.6*L)+vec3(1.,.8,.75)*halo*(.8+5.*L))*(in_+out_*.75*exp(-max(q.x,0.)*.28));
  float th=atan(q.y,q.x)*57.29578; dust=0.;
  if(q.x>-.05){
    float Lr=lev(-r),fall=exp(-r*.38)*smoothstep(.12,.5,r);
    float a1=7.+33.*F,t=(-th-6.)/(a1-6.+.01),m=smoothstep(-.05,.1,t)*smoothstep(1.08,.86,t);
    float st=.62+.5*ns(th*2.1+T*.25)+.35*ns(th*7.-T*.4); vec3 f=cF(clamp(t,0.,1.))*m*st*fall*pow(F,.55)*(.28+1.15*Lr)*(1.-.7*P*D);
    float b1=5.+36.*A,s=(th-3.)/(b1-3.+.01),g=smoothstep(-.05,.1,s)*smoothstep(1.08,.86,s);
    float sv=.62+.5*ns(th*2.3-T*.3+40.)+.35*ns(th*8.+T*.5); f+=cA(clamp(s,0.,1.))*g*sv*fall*pow(A,.55)*(.28+1.15*Lr)*(1.-.92*P*D);
    c+=f*1.5; dust=dot(f,vec3(.5));
  }
  dust+=halo*3.*(.3+L); return c;
}
void main(){
  // V: alto de la escena; lo que queda debajo es el piso, que la refleja.
  vec2 p=vec2(2.*gl_FragCoord.x-R.x,2.*(gl_FragCoord.y-R.y+V)-V)/V*Z; cut();
  float dep=max(FL-p.y,0.),lod=min(dep*6.,5.); vec2 sp=p; if(dep>0.){sp.y=2.*FL-p.y;}
  vec2 q=sp-C; float l0=lev(0.),dust,y;
  vec3 c=mix(vec3(.0085,.0035,.0125),vec3(.0025,.0012,.004),smoothstep(.1,2.,length(sp*vec2(.72,1.))));
  vec3 li=light(q,dust,y);
  // Letras: vidrio oscuro que se enciende con la luz que le pasa cerca.
  vec2 uv=vec2(sp.x/Z*V/R.x*.5+.5,.5-sp.y/Z*.5),px=vec2(0.,.007/Z);
  float w=textureLod(W,uv,lod).r,up=textureLod(W,uv-px*sign(y),lod).r,L=lev(-q.x),fd=1.-smoothstep(.25,1.05,dep); w*=fd;up*=fd;
  vec3 lt=vec3(.075,.056,.095)+vec3(1.,.94,.95)*exp(-abs(y)*5.5)*(.24+.5*L)*exp(-dot(li,vec3(.9)))+li*1.5;
  c+=w*lt+max(w-up,0.)*(vec3(.36,.33,.4)+li*1.5);
  c+=li;
  vec2 g=sp*26.+vec2(T*.22,-T*.13),id=floor(g); float k=h1(id); vec2 o=fract(g)-.5-.35*(vec2(h1(id+3.),h1(id+9.))-.5);
  if(k>.72)c+=vec3(1.,.97,.95)*smoothstep(.09,.0,length(o))*dust*(1.2+1.2*sin(T*1.7+k*60.))*1.3;
  if(abs(q.x)<.8&&abs(q.y)<1.1){float r=length(q);
    vec4 G=gem(q/.74,l0); vec3 inn=vec3(1.,.96,.93)*exp(-y*y/.0012)*(.05+.5*l0)*exp(-r*r*6.)+vec3(1.,.93,.95)*exp(-r*r*40.)*(.02+.42*l0);
    c=mix(c,G.rgb+inn,G.a);}
  if(dep>0.){c*=.4*exp(-dep*2.3/Z);c+=vec3(.016,.008,.022)*exp(-dep*1.1/Z)*exp(-q.x*q.x*.25);}
  c=1.-exp(-c*1.55); c=pow(c,vec3(.47)); c=max(vec3(0.),mix(vec3(dot(c,vec3(.3,.6,.1))),c,1.32)); c=mix(vec3(dot(c,vec3(.3,.6,.1))),c,ON*.65+.35);
  c+=(h1(gl_FragCoord.xy+fract(T))-.5)/160.; O=vec4(c,1.);
}`;
  const sh = (t, s) => { const o = gl.createShader(t); gl.shaderSource(o, s); gl.compileShader(o); if (!gl.getShaderParameter(o, gl.COMPILE_STATUS)) throw Error(gl.getShaderInfoLog(o)); return o; };
  const pr = gl.createProgram(); gl.attachShader(pr, sh(gl.VERTEX_SHADER, '#version 300 es\nvoid main(){vec2 p=vec2(gl_VertexID%2,gl_VertexID/2)*4.-1.;gl_Position=vec4(p,0,1);}')); gl.attachShader(pr, sh(gl.FRAGMENT_SHADER, FS)); gl.linkProgram(pr); if (!gl.getProgramParameter(pr, gl.LINK_STATUS)) throw Error(gl.getProgramInfoLog(pr)); gl.useProgram(pr); gl.bindVertexArray(gl.createVertexArray());
  const U = {}; for (const n of ['R', 'C', 'W', 'V', 'Z', 'FL', 'T', 'F', 'A', 'CF', 'CA', 'D', 'ON', 'P', 'H']) U[n] = gl.getUniformLocation(pr, n);
  // PR + cristal + SMA. Trazos de Archivo (licencia OFL) en ancho angosto y ancho: se mezclan según el espacio.
  const GL = {"P":["MLLQQQQQQLLZMLQQQQQLZ",[0,0,0,1001,272,1001,376,1001,434,962,493,923,517,856,541,788,541,701,541,609,512,537,484,465,426,425,369,384,281,384,130,384,130,0,130,497,255,497,335,497,371,551,408,605,408,695,408,760,393,803,379,846,344,867,310,887,248,887,130,887],[0,0,0,1001,707,1001,802,1001,870,961,939,921,977,851,1014,781,1014,690,1014,601,977,530,939,460,870,420,801,380,705,380,153,380,153,0,153,509,669,509,762,509,811,559,859,608,859,690,859,744,837,785,814,826,772,849,730,871,669,871,153,871],541,1014],"R":["MLLQQQQQLLLLLZMLQQQQQLZ",[0,0,0,1001,281,1001,389,1001,448,963,507,926,530,863,553,800,553,722,553,617,520,545,487,473,429,441,597,0,459,0,307,398,130,398,130,0,130,512,271,512,352,512,387,565,422,618,422,710,422,769,408,808,395,847,360,867,325,887,259,887,130,887],[0,0,0,1001,748,1001,847,1001,914,961,981,921,1015,854,1049,786,1049,701,1049,607,1001,531,952,456,858,421,1075,0,903,0,703,394,153,394,153,0,153,522,713,522,799,522,846,572,894,622,894,699,894,752,873,790,851,829,811,850,771,871,713,871,153,871],597,1075],"S":["MQQQQQQLQQQQQQQQQQQQQQQQQQQQQQQQQQLLLQQQQQQQQQQQQQQQQQZ",[270,-17,210,-17,160,-4,111,9,75,42,39,75,20,133,0,192,0,282,0,289,0,296,0,302,0,308,127,308,127,301,127,294,127,286,127,279,127,213,140,172,154,132,185,114,216,96,267,96,296,96,319,102,341,109,359,122,377,136,388,156,400,176,406,205,412,233,412,270,412,316,395,348,379,380,350,402,321,423,286,441,251,458,213,475,175,491,140,513,105,534,76,565,47,595,31,639,14,683,14,747,14,818,35,869,55,921,91,954,127,987,173,1003,220,1018,272,1018,331,1018,378,1004,426,989,459,957,492,925,510,873,528,821,528,746,528,721,402,721,402,746,402,797,390,832,378,868,350,886,323,905,275,905,240,905,211,891,182,878,165,847,147,815,147,761,147,715,164,684,180,652,209,631,238,609,273,593,308,576,346,559,384,543,419,521,454,500,483,469,511,438,528,392,545,347,545,282,545,175,510,109,476,43,414,13,352,-17,270,-17],[530,-17,424,-17,328,-5,233,8,159,41,85,74,42,135,0,196,0,291,0,299,0,305,1,311,1,314,153,314,152,307,151,297,151,288,151,274,151,220,196,183,241,147,326,129,411,110,527,110,581,110,633,116,685,121,731,132,776,143,811,162,846,181,866,208,887,235,887,270,887,321,851,351,815,382,754,401,693,420,616,432,540,445,459,457,378,470,302,489,226,508,165,539,104,570,68,620,32,670,32,745,32,804,60,854,89,903,149,940,209,977,303,998,397,1018,529,1018,663,1018,754,995,845,972,900,933,955,894,978,845,1002,797,1002,746,1002,718,852,718,852,746,852,784,815,817,779,849,709,870,640,890,541,890,423,890,345,873,267,857,228,826,189,795,189,751,189,707,225,680,261,652,322,635,383,619,459,607,535,595,616,582,697,568,773,549,850,530,911,497,972,465,1008,415,1044,364,1044,290,1044,176,979,109,914,41,798,12,682,-17,530,-17],545,1044],"M":["MLLLQQQLQQQLLLLLQQQLQQQLLLQQQLQQQLZ",[0,0,0,1001,190,1001,332,370,335,355,340,330,345,304,350,276,355,249,359,225,367,225,370,244,374,268,379,293,384,320,390,347,393,369,536,1001,724,1001,724,0,598,0,598,642,598,660,599,688,599,716,600,747,601,777,601,801,594,801,592,785,587,764,583,743,578,721,574,699,569,681,411,0,309,0,151,681,148,693,144,714,140,736,135,759,131,782,127,801,120,801,121,776,121,745,122,714,122,687,123,659,123,642,123,0],[0,0,0,1001,231,1001,541,364,552,343,567,308,582,273,598,237,613,200,626,170,635,170,646,196,661,231,675,265,691,300,707,335,718,361,1029,1001,1257,1001,1257,0,1104,0,1104,647,1104,673,1105,707,1106,741,1106,775,1107,809,1108,833,1097,833,1089,814,1077,786,1066,758,1053,730,1041,702,1031,680,702,0,551,0,221,680,208,708,195,737,183,766,172,791,162,817,155,833,144,833,145,811,145,778,146,745,147,711,147,677,147,647,147,0],724,1257],"A":["MLLLLLLLZMLLQQQQLQQQZ",[0,0,239,1001,398,1001,638,0,503,0,440,266,192,266,130,0,212,378,420,378,348,705,345,718,342,736,338,754,334,774,330,795,327,815,324,835,321,851,313,851,310,831,305,804,300,777,295,750,290,723,285,705],[0,0,510,1001,687,1001,1196,0,1029,0,907,240,280,240,159,0,342,367,844,367,694,668,685,685,672,714,658,742,644,773,630,803,618,829,606,855,600,867,588,867,573,836,555,796,536,757,520,722,503,687,493,667],638,1196]};
  const tex = gl.createTexture(), CAP0 = .8, HALF = .47; let key = '', V = 1, Z = 1, C = [0, .03];
  gl.bindTexture(gl.TEXTURE_2D, tex); gl.uniform1i(U.W, 0);
  function letters(w, h) {
    const as = w / h, z = Math.max(1, 1.45 / as), full = 2 * as * z - .16 * z; let t = 1, cap = CAP0;
    const adv = (g, t) => (GL[g][3] + (GL[g][4] - GL[g][3]) * t) / 1000, gap = t => .1 + .1 * t, side = (s, t) => [...s].reduce((a, g) => a + adv(g, t), 0) + gap(t) * (s.length - 1);
    const total = () => cap * (side('PR', t) + side('SMA', t)) + 2 * HALF + 2 * .09;
    while (t > 0 && total() > full) t = Math.max(0, t - .02); while (cap > .2 && total() > full) cap -= .01;
    const x0 = -total() / 2, cx = x0 + cap * side('PR', t) + .09 + HALF; Z = z; C = [cx, .03];
    const d = Math.min(2, devicePixelRatio || 1), c = document.createElement('canvas'); c.width = Math.min(4096, Math.round(w * d)); c.height = Math.round(h * d * c.width / Math.round(w * d));
    const x = c.getContext('2d'), k = c.height / (2 * z), base = (z - (C[1] - cap / 2)) * k; x.fillStyle = '#000'; x.fillRect(0, 0, c.width, c.height); x.fillStyle = '#fff';
    const put = (s, at) => { for (const g of s) { const [ops, a, b] = GL[g]; let i = 0; const X = () => { const v = a[i] + (b[i] - a[i]) * t; i++; return c.width / 2 + (at + v / 1000 * cap) * k; }, Y = () => { const v = a[i] + (b[i] - a[i]) * t; i++; return base - v / 1000 * cap * k; }; x.beginPath(); for (const o of ops) o === 'M' ? x.moveTo(X(), Y()) : o === 'L' ? x.lineTo(X(), Y()) : o === 'Q' ? x.quadraticCurveTo(X(), Y(), X(), Y()) : x.closePath(); x.fill(); at += cap * (adv(g, t) + gap(t)); } };
    put('PR', x0); put('SMA', cx + HALF + .09);
    gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, gl.RGBA, gl.UNSIGNED_BYTE, c); gl.generateMipmap(gl.TEXTURE_2D); for (const [n, v] of [[gl.TEXTURE_MIN_FILTER, gl.LINEAR_MIPMAP_LINEAR], [gl.TEXTURE_MAG_FILTER, gl.LINEAR], [gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE], [gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE]]) gl.texParameteri(gl.TEXTURE_2D, n, v);
  }
  let q = Math.min(1.5, devicePixelRatio || 1), last = 0, slow = 0, n = 0;
  return {
    draw(s) {
      // Baja la resolución si el equipo no llega.
      const t = performance.now(), d = t - last; last = t; if (d < 200) { slow += (d - slow) * .08; if (++n > 40 && slow > 24 && q > .5) { q = Math.max(.5, q * .8); n = 0; slow = 16; } }
      const w = Math.max(1, Math.round(canvas.clientWidth * q)), h = Math.max(1, Math.round(canvas.clientHeight * q)); if (canvas.width !== w || canvas.height !== h) { canvas.width = w; canvas.height = h; } gl.viewport(0, 0, w, h);
      const cw = canvas.clientWidth, sh = s.h, k2 = cw + 'x' + sh + 'x' + devicePixelRatio; if (k2 !== key && cw && sh) { key = k2; letters(cw, sh); } V = sh * h / canvas.clientHeight;
      gl.uniform2f(U.C, C[0], C[1]); gl.uniform1f(U.V, V); gl.uniform1f(U.Z, Z); gl.uniform1f(U.FL, C[1] - .87);
      gl.uniform2f(U.R, w, h); gl.uniform1f(U.T, s.t); gl.uniform1f(U.F, s.foco); gl.uniform1f(U.A, s.aire); gl.uniform1f(U.CF, s.cf); gl.uniform1f(U.CA, s.ca); gl.uniform1f(U.D, s.duck); gl.uniform1f(U.ON, s.on); gl.uniform1f(U.P, s.guard); gl.uniform1fv(U.H, s.hist); gl.drawArrays(gl.TRIANGLES, 0, 3);
    }
  };
};
