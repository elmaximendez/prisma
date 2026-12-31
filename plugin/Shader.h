#pragma once
// El cristal es la "I" del nombre: facetado, con refracción y dispersión, y la luz que lo atraviesa. Es el de prototipo/scene.js, con el reflejo de las letras más suave.
static const char* const kPrismaShader = R"glsl(#version 150
out vec4 O;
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
// En el reflejo promedia cuatro lecturas para que el desenfoque no se vea en cuadraditos.
float lw(vec2 u,float l){if(l<=0.)return textureLod(W,u,0.).r;vec2 e=exp2(l)*.75/vec2(textureSize(W,0));return .25*(textureLod(W,u+e,l).r+textureLod(W,u-e,l).r+textureLod(W,u+vec2(e.x,-e.y),l).r+textureLod(W,u+vec2(-e.x,e.y),l).r);}
void main(){
  // V: alto de la escena; lo que queda debajo es el piso, que la refleja.
  vec2 p=vec2(2.*gl_FragCoord.x-R.x,2.*(gl_FragCoord.y-R.y+V)-V)/V*Z; cut();
  float dep=max(FL-p.y,0.),lod=min(dep*6.,5.); vec2 sp=p; if(dep>0.){sp.y=2.*FL-p.y;}
  vec2 q=sp-C; float l0=lev(0.),dust,y;
  vec3 c=mix(vec3(.0085,.0035,.0125),vec3(.0025,.0012,.004),smoothstep(.1,2.,length(sp*vec2(.72,1.))));
  vec3 li=light(q,dust,y);
  // Letras: vidrio oscuro que se enciende con la luz que le pasa cerca.
  vec2 uv=vec2(sp.x/Z*V/R.x*.5+.5,.5-sp.y/Z*.5),px=vec2(0.,.007/Z);
  float w=lw(uv,lod),up=lw(uv-px*sign(y),lod),L=lev(-q.x),fd=1.-smoothstep(.25,1.05,dep); w*=fd;up*=fd;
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
})glsl";
