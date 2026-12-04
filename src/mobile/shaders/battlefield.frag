#version 450
layout(location=0) in vec3 tint;
layout(location=1) in vec2 texcoord;
layout(location=2) in vec3 world_normal;
layout(set=2,binding=0) uniform sampler2D material;
layout(location=0) out vec4 color;

float hash(vec2 p) {
  return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5453);
}
float noise(vec2 p) {
  vec2 i=floor(p), f=fract(p);
  f=f*f*(3.0-2.0*f);
  return mix(mix(hash(i),hash(i+vec2(1,0)),f.x),
             mix(hash(i+vec2(0,1)),hash(i+vec2(1,1)),f.x),f.y);
}
void main() {
  // Environment UV domains are separate from ordinary model materials.
  if(texcoord.x>=2000.0) {
    color=vec4(tint,1.0);
    return;
  }
  vec3 n=normalize(world_normal);
  float light=0.53+0.47*max(dot(n,normalize(vec3(-0.4,0.85,-0.35))),0.0);
  if(texcoord.x>=1000.0) {
    vec2 p=texcoord-vec2(1000,0);
    float broad=noise(p*0.42);
    float middle=noise(p*2.1);
    float detail=mix(noise(p*12.0),0.5,smoothstep(0.025,0.18,length(fwidth(p))));
    float flecks=smoothstep(0.73,0.90,noise(p*5.0));
    vec3 base=tint*(0.65+0.30*broad+0.24*middle+0.13*detail);
    base=mix(base,base*0.65,flecks*0.42);
    color=vec4(base*light,1.0);
    return;
  }
  // Effect alpha cuts out transparent texels before they can write depth.
  if(texcoord.x>=20.0 && texcoord.x<=21.0) {
    vec4 paint=texture(material,texcoord-vec2(20,0));
    if(paint.a<0.16) discard;
    color=vec4(paint.rgb*mix(vec3(1.0),tint,0.55)*mix(0.7,1.0,paint.a),1.0);
    return;
  }
  // Only atlas-backed model surfaces receive cel lighting.
  if(texcoord.x>=10.0 && texcoord.x<=11.0) {
    float diffuse=max(dot(n,normalize(vec3(-0.4,0.85,-0.35))),0.0);
    float aa=clamp(fwidth(diffuse)*0.5,0.001,0.04);
    float shade=0.58+0.22*smoothstep(0.30-aa,0.30+aa,diffuse)
                    +0.20*smoothstep(0.68-aa,0.68+aa,diffuse);
    color=vec4(texture(material,texcoord-vec2(10,0)).rgb*tint*shade,1.0);
    return;
  }
  color=vec4(texture(material,texcoord).rgb*tint*light,1.0);
}
