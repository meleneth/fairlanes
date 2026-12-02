#version 450
layout(location=0) in vec3 tint;
layout(location=1) in vec2 texcoord;
layout(location=2) in vec3 world_normal;
layout(set=2,binding=0) uniform sampler2D material;
layout(location=0) out vec4 color;
void main() {
  vec3 n=normalize(world_normal);
  float light=0.53+0.47*max(dot(n,normalize(vec3(-0.4,0.85,-0.35))),0.0);
  color=vec4(texture(material,texcoord).rgb*tint*light,1.0);
}
