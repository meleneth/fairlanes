#version 450
layout(location=0) in vec3 position;
layout(location=1) in vec3 color;
layout(location=2) in vec2 uv;
layout(location=3) in vec3 normal;
layout(location=0) out vec3 tint;
layout(location=1) out vec2 texcoord;
layout(location=2) out vec3 world_normal;
layout(set=1,binding=0,std140) uniform Camera { vec4 scale; } camera;
// Optional draw-local transform uses the spare camera lanes: yaw and vertical offset.
void main() {
  float c = cos(camera.scale.z), s = sin(camera.scale.z);
  vec3 p = vec3(position.x*c+position.z*s, position.y+camera.scale.w, -position.x*s+position.z*c);
  float view_y = p.y * 0.82 + p.z * 0.57;
  float depth = p.z * 0.82 - p.y * 0.57;
  gl_Position = vec4(p.x * camera.scale.x, (view_y - 0.7) * camera.scale.y, 0.5 + depth * 0.035, 1.0);
  tint = color;
  texcoord = uv;
  world_normal = vec3(normal.x*c+normal.z*s, normal.y, -normal.x*s+normal.z*c);
}
