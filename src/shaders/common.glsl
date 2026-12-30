precision highp float;

uniform vec2 bounds;
uniform vec2 canvas;
uniform vec4 slit;
uniform vec4 style;

out vec4 color;

float sweepDistance(vec2 p, vec4 rect, vec4 dir) {
    float h = max(1., rect.w - rect.z);
    float x = (p.x - rect.x) * dir.x + dir.z;
    float y = dir.y > 0. ? p.y - rect.z : rect.w - p.y;
    float t = rect.y / max(1., dir.z);
    if (dir.x == 0.)
        return y - t * h;
    if (dir.y == 0.)
        return x - t * 2. * dir.z;
    return (x + y - t * (2. * dir.z + h)) * .70710678;
}
