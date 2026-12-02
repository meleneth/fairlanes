#version 450
layout(location=0) in vec3 position;
layout(location=1) in vec3 color;
layout(location=2) in vec2 uv;
layout(location=3) in vec3 normal;
layout(location=0) out vec3 tint;
layout(location=1) out vec2 texcoord;
layout(location=2) out vec3 world_normal;
layout(set=1,binding=0,std140) uniform Camera { vec4 rows[4]; } camera;
void main() {
  vec4 p = vec4(position, 1.0);
  gl_Position = vec4(dot(camera.rows[0],p), dot(camera.rows[1],p),
                     dot(camera.rows[2],p), dot(camera.rows[3],p));
  tint = color;
  texcoord = uv;
  // The gallery rotates the object relative to the world lighting, as before.
  vec2 yaw = normalize(camera.rows[0].xz);
  world_normal = vec3(normal.x*yaw.x+normal.z*yaw.y, normal.y,
                      -normal.x*yaw.y+normal.z*yaw.x);
}
