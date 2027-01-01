#version 450

layout(location = 0) in vec2 vUv;
layout(location = 0) out vec4 fragColor;

// SDL_GPU Vulkan fragment uniform buffers start at set 3, binding 0
layout(set = 3, binding = 0) uniform TouchUniform {
    vec2 resolution;
    float time;
    float activeCount;
    vec4 points[10]; // x, y, pulse, activeFlag
} u;

void main() {
    vec2 uv = vec2(vUv.x, 1.0 - vUv.y);
    float aspect = u.resolution.x / max(u.resolution.y, 1.0);

    // Subtle animated grid backdrop
    vec2 gridUv = fract(uv * vec2(12.0 * aspect, 12.0));
    float gridLine = step(0.96, gridUv.x) + step(0.96, gridUv.y);
    vec3 color = vec3(0.055, 0.078, 0.125) + gridLine * vec3(0.025, 0.04, 0.065);

    // Ambient center wave when idle
    vec2 center = (uv - 0.5) * vec2(aspect, 1.0);
    float idleRing = abs(length(center) - (0.18 + 0.03 * sin(u.time * 1.8)));
    color += vec3(0.08, 0.24, 0.48) * smoothstep(0.015, 0.0, idleRing) * (1.0 - min(u.activeCount, 1.0));

    // Multitouch ripples & glow for up to 10 simultaneous fingers
    for (int i = 0; i < 10; ++i) {
        if (u.points[i].w < 0.5) continue;

        vec2 p = u.points[i].xy;
        vec2 diff = (uv - p) * vec2(aspect, 1.0);
        float d = length(diff);
        float pulse = u.points[i].z;

        float core = smoothstep(0.065 + pulse * 0.02, 0.0, d);
        float ring = smoothstep(0.012, 0.0, abs(d - (0.08 + 0.05 * sin(u.time * 4.0 + float(i)))));

        vec3 tint = mix(vec3(0.18, 0.52, 0.98), vec3(0.12, 0.80, 0.62), float(i) / 9.0);
        color += tint * (core * 0.9 + ring * 0.7);
    }

    fragColor = vec4(color, 1.0);
}
