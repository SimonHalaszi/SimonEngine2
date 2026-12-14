#version 330 core

uniform mat4 uViewProjection;
uniform mat4 uModel;

out vec3 vCubeDirection;

void main() {
	const vec2 positions[3] = vec2[3](
		vec2(-1.0, -1.0),
		vec2(3.0, -1.0),
		vec2(-1.0, 3.0)
	);

	vec2 position = positions[gl_VertexID];
	vec4 direction = inverse(uViewProjection * uModel) * vec4(position, 1.0, 1.0);

	gl_Position = vec4(position, 0.0, 1.0);
	vCubeDirection = direction.xyz / direction.w;
}