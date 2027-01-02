#include "gfx/programs.h"
#include "gfx/gl.h"
#include "core/output.h"
#include <string.h>


static const char Common[] = R"(#version 330 core
layout(std140) uniform State {
	mat4 Composite;
	mat4 Modelview;
	mat4 View;
	mat4 NormalMatrix;
	mat4 TexMatrix[4];
	ivec4 TexMatrixSize;
	ivec4 TexSource;
	ivec4 TexProjected;
	ivec4 TexEnabled;
	vec4 MaterialDiffuse;
	vec4 MaterialAmbient;
	vec4 MaterialEmissive;
	vec4 Ambient;
	vec4 LightColor[4];
	vec4 LightDirection[4];
	ivec4 LightEnabled;
	vec4 FogColor;
	vec4 ConstantColor;
	vec4 Window;
	vec2 DepthRange;
	vec2 FogScale;
	vec4 Fresnel;
	ivec2 UseConstant;
	int Lighting;
	int Fog;
	int AlphaTest;
	int AlphaRef;
};
)";

// Direct3D has the depth of the clip space from 0 to 1 and the centre of a pixel at 0. The pictures are stored from top to bottom, so y is negated.
static const char VertexCommon[] = R"(
layout(std140) uniform Bones {
	vec4 Bone[240];
};

layout(location = 0) in vec4 Position;
layout(location = 1) in vec4 VertexColor;
layout(location = 2) in vec2 TexCoord0;
layout(location = 3) in vec2 TexCoord1;
layout(location = 4) in vec3 Normal;
layout(location = 5) in vec2 Weights;

invariant gl_Position;
out vec4 Color;
out float FogFactor;
out vec3 Stage0;
out vec3 Stage1;
out vec3 Stage2;
out vec3 Stage3;
out vec3 Reflection;
out float Strength;

void Place(vec4 position)
{
	vec4 clip = Composite * position;
	gl_Position = vec4(clip.x + clip.w / Window.z, clip.w / Window.w - clip.y, 2.0 * clip.z - clip.w, clip.w);
}

void SetFog(float depth)
{
	FogFactor = Fog != 0 ? clamp(FogScale.x - FogScale.y * depth, 0.0, 1.0) : 1.0;
}

vec4 LightForProgram(vec3 normal)
{
	vec3 sum = Ambient.rgb;
	for (int i = 0; i < 3; i++)
		sum += max(dot(normal, LightDirection[i].xyz), 0.0) * LightColor[i].rgb;
	return clamp(vec4(sum * MaterialDiffuse.rgb, MaterialDiffuse.a), 0.0, 1.0);
}

void Start()
{
	Color = VertexColor;
	FogFactor = 1.0;
	Stage0 = vec3(TexCoord0, 1.0);
	Stage1 = vec3(TexCoord1, 1.0);
	Stage2 = Stage3 = vec3(0.0, 0.0, 1.0);
	Reflection = vec3(0.0);
	Strength = 0.0;
}
)";

static const char *const VertexSources[gfxVertexProgramCount] = {
	// gfxVertexModel
	R"(
vec3 StageCoordinates(int stage, vec4 eye, vec3 eyeNormal)
{
	int source = TexSource[stage];
	vec4 coordinates = source == 3 ? vec4(eye.xyz, 1.0) : source == 2 ? vec4(eyeNormal, 1.0) : vec4(source == 1 ? TexCoord1 : TexCoord0, 1.0, 0.0);
	if (TexMatrixSize[stage] != 0)
		coordinates = TexMatrix[stage] * coordinates;
	return vec3(coordinates.xy, TexProjected[stage] != 0 ? coordinates.z : 1.0);
}

void main()
{
	Start();
	Place(Position);
	vec4 eye = Modelview * Position;
	SetFog(abs(eye.z));
	vec3 normal = mat3(NormalMatrix) * Normal;
	if (Lighting != 0) {
		vec3 sum = vec3(0.0);
		for (int i = 0; i < 4; i++)
			if (LightEnabled[i] != 0)
				sum += max(dot(normal, LightDirection[i].xyz * LightDirection[i].w), 0.0) * LightColor[i].rgb;
		vec4 diffuse = Lighting == 2 ? VertexColor : MaterialDiffuse;
		Color = clamp(vec4(sum * diffuse.rgb + Ambient.rgb * MaterialAmbient.rgb + MaterialEmissive.rgb, diffuse.a), 0.0, 1.0);
	}
	vec3 eyeNormal = mat3(View) * normal;
	Stage0 = StageCoordinates(0, eye, eyeNormal);
	Stage1 = StageCoordinates(1, eye, eyeNormal);
	Stage2 = StageCoordinates(2, eye, eyeNormal);
	Stage3 = StageCoordinates(3, eye, eyeNormal);
}
)",
	// gfxVertexScreen: in w is 1 / w
	R"(
void main()
{
	Start();
	vec2 place = (Position.xy + 0.5 - Window.xy) / Window.zw * 2.0 - 1.0;
	float depth = (clamp(Position.z, 0.0, 1.0) - DepthRange.x) / (DepthRange.y - DepthRange.x) * 2.0 - 1.0;
	gl_Position = vec4(place, clamp(depth, -1.0, 1.0), 1.0) / Position.w;
}
)",
	// gfxVertexSkinned. The numbers of the bones in the vertices are registers of the old programs, from 16 on.
	R"(
void main()
{
	Start();
	int bone = int(VertexColor.x * 255.0 + 0.5) - 16;
	vec4 position = vec4(dot(Position, Bone[bone]), dot(Position, Bone[bone + 1]), dot(Position, Bone[bone + 2]), 1.0);
	Place(position);
	SetFog((Composite * position).w);
	Color = LightForProgram(vec3(dot(Normal, Bone[bone].xyz), dot(Normal, Bone[bone + 1].xyz), dot(Normal, Bone[bone + 2].xyz)));
}
)",
	// gfxVertexSkinned3
	R"(
vec3 Move(int bone)
{
	return vec3(dot(Position, Bone[bone]), dot(Position, Bone[bone + 1]), dot(Position, Bone[bone + 2]));
}

void main()
{
	Start();
	ivec3 bones = ivec3(VertexColor.xyz * 255.0 + 0.5) - 16;
	vec4 position = vec4(Move(bones.z) * (1.0 - Weights.x - Weights.y) + Move(bones.y) * Weights.y + Move(bones.x) * Weights.x, 1.0);
	Place(position);
	SetFog((Composite * position).w);
	Color = LightForProgram(vec3(dot(Normal, Bone[bones.x].xyz), dot(Normal, Bone[bones.x + 1].xyz), dot(Normal, Bone[bones.x + 2].xyz)));
}
)",
	// gfxVertexFresnel
	R"(
void main()
{
	Start();
	Place(Position);
	vec4 eye = Modelview * Position;
	SetFog(-eye.z);
	Color = LightForProgram(Normal);
	vec3 normal = mat3(Modelview) * Normal;
	Reflection = reflect(normalize(eye.xyz), normal);
	float side = (1.0 - normal.z) * Fresnel.y;
	Strength = clamp(max(min(side * side, Fresnel.z), Fresnel.w), 0.0, 1.0);
}
)",
	// gfxVertexFresnelHeadlights
	R"(
void main()
{
	Start();
	Place(Position);
	vec4 eye = Modelview * Position;
	SetFog(-eye.z);
	Color = LightForProgram(Normal);
	vec3 normal = mat3(Modelview) * Normal;
	Reflection = reflect(normalize(eye.xyz), normal);
	float side = 1.0 - normal.z;
	Strength = clamp(max(min(side * side, Fresnel.z), Fresnel.w), 0.0, 1.0);
	Stage2 = vec3((TexMatrix[2] * vec4(eye.xyz, 1.0)).xy, 1.0);
	Stage3 = vec3((TexMatrix[3] * vec4(eye.xyz, 1.0)).xy, 1.0);
}
)"
};

static const char PixelCommon[] = R"(
uniform sampler2D Texture0;
uniform sampler2D Texture1;
uniform sampler2D Texture2;
uniform sampler2D Texture3;
uniform samplerCube Environment;

in vec4 Color;
in float FogFactor;
in vec3 Stage0;
in vec3 Stage1;
in vec3 Stage2;
in vec3 Stage3;
in vec3 Reflection;
in float Strength;

out vec4 Result;

vec4 FirstStage()
{
	vec4 color = vec4(UseConstant.x != 0 ? ConstantColor.rgb : Color.rgb, UseConstant.y != 0 ? ConstantColor.a : Color.a);
	return TexEnabled.x != 0 ? color * textureProj(Texture0, Stage0) : color;
}

vec3 Headlights()
{
	vec4 mask = textureProj(Texture2, Stage2);
	return (textureProj(Texture3, Stage3).rgb * mask.a + mask.rgb) * 4.0;
}

vec4 Pixel();

void main()
{
	vec4 color = Pixel();                                // more than 1 in the light of the headlights, which the fog still takes from
	int alpha = int(color.a * 255.0 + 0.5);
	bool passes = (AlphaTest & 1) != 0 && alpha < AlphaRef || (AlphaTest & 2) != 0 && alpha == AlphaRef || (AlphaTest & 4) != 0 && alpha > AlphaRef;
	if (!passes)
		discard;
	Result = vec4(mix(FogColor.rgb, color.rgb, FogFactor), color.a);
}
)";

static const char *const PixelSources[gfxPixelProgramCount] = {
	// gfxPixelTexture
	R"(
vec4 Pixel()
{
	vec4 color = FirstStage();
	return TexEnabled.y != 0 ? color * textureProj(Texture1, Stage1) : color;
}
)",
	// gfxPixelBright
	R"(
vec4 Pixel()
{
	return vec4(Color.rgb * texture(Texture0, Stage0.xy).rgb * 2.0, Color.a);
}
)",
	// gfxPixelMasked
	R"(
vec4 Pixel()
{
	return vec4(Color.rgb * texture(Texture0, Stage0.xy).rgb, texture(Texture1, Stage1.xy).a);
}
)",
	// gfxPixelStealth
	R"(
vec4 Pixel()
{
	return vec4(texture(Texture1, Stage1.xy).rgb * (75.0 / 255.0), FirstStage().a);
}
)",
	// gfxPixelFresnel
	R"(
vec4 Pixel()
{
	vec4 color = Color * texture(Texture0, Stage0.xy);
	return vec4(Strength * texture(Environment, Reflection).rgb + color.rgb, color.a);
}
)",
	// gfxPixelHeadlights
	R"(
vec4 Pixel()
{
	vec4 color = Color * textureProj(Texture0, Stage0);
	return vec4(color.rgb * Headlights(), color.a);
}
)",
	// gfxPixelHeadlightsWindows
	R"(
vec4 Pixel()
{
	vec4 wall = textureProj(Texture0, Stage0);
	return vec4(mix(textureProj(Texture1, Stage1).rgb, Color.rgb * wall.rgb, wall.a) * Headlights(), Color.a);
}
)",
	// gfxPixelHeadlightsCar
	R"(
vec4 Pixel()
{
	vec4 paint = texture(Texture0, Stage0.xy);
	return vec4((Color.rgb * paint.rgb + Strength * texture(Environment, Reflection).rgb) * Headlights(), paint.a);
}
)",
	// gfxPixelHeadlightsDetail
	R"(
vec4 Pixel()
{
	vec4 color = Color * textureProj(Texture0, Stage0) * textureProj(Texture1, Stage1);
	return vec4(color.rgb * Headlights(), color.a);
}
)"
};

static GLuint VertexShaders[gfxVertexProgramCount];
static GLuint PixelShaders[gfxPixelProgramCount];
static GLuint Programs[gfxVertexProgramCount][gfxPixelProgramCount];	// linked when they are used first
static GLuint CurrentProgram;
static gfxStreamBuffer StateBuffer, BoneBuffer;
static GLint UniformAlignment;
static gfxProgramState LastState;                        // what is in StateBuffer, all zero for nothing

static GLuint Compile(GLenum type, const char *common, const char *source)
{
	const char *parts[] = { Common, common, source };
	GLuint shader = glCreateShader(type);
	glShaderSource(shader, 3, parts, 0);
	glCompileShader(shader);
	GLint works;
	glGetShaderiv(shader, GL_COMPILE_STATUS, &works);
	if (!works) {
		char log[1024];
		glGetShaderInfoLog(shader, sizeof(log), 0, log);
		Errorf("A program of the graphics card does not work: %s", log);
		glDeleteShader(shader);
		return 0;
	}
	return shader;
}

bool gfxCreatePrograms()
{
	for (int i = 0; i < gfxVertexProgramCount; i++)
		if (!(VertexShaders[i] = Compile(GL_VERTEX_SHADER, VertexCommon, VertexSources[i])))
			return false;
	for (int i = 0; i < gfxPixelProgramCount; i++)
		if (!(PixelShaders[i] = Compile(GL_FRAGMENT_SHADER, PixelCommon, PixelSources[i])))
			return false;
	glGetIntegerv(GL_UNIFORM_BUFFER_OFFSET_ALIGNMENT, &UniformAlignment);
	memset((void *)&LastState, 0, sizeof(LastState));
	StateBuffer.Create(GL_UNIFORM_BUFFER);
	BoneBuffer.Create(GL_UNIFORM_BUFFER);
	return true;
}

void gfxReleasePrograms()
{
	for (int i = 0; i < gfxVertexProgramCount; i++) {
		glDeleteShader(VertexShaders[i]);
		for (int j = 0; j < gfxPixelProgramCount; j++) {
			glDeleteProgram(Programs[i][j]);
			Programs[i][j] = 0;
		}
	}
	for (int i = 0; i < gfxPixelProgramCount; i++)
		glDeleteShader(PixelShaders[i]);
	StateBuffer.Release();
	BoneBuffer.Release();
	CurrentProgram = 0;
}

static GLuint Link(gfxVertexProgram vertex, gfxPixelProgram pixel)
{
	GLuint program = glCreateProgram();
	glAttachShader(program, VertexShaders[vertex]);
	glAttachShader(program, PixelShaders[pixel]);
	glLinkProgram(program);
	GLint works;
	glGetProgramiv(program, GL_LINK_STATUS, &works);
	if (!works) {
		char log[1024];
		glGetProgramInfoLog(program, sizeof(log), 0, log);
		Quitf("Two programs of the graphics card, %d and %d, do not fit: %s", vertex, pixel, log);
	}
	glUseProgram(program);
	CurrentProgram = program;
	static const char *const Textures[] = { "Texture0", "Texture1", "Texture2", "Texture3" };
	for (int i = 0; i < gfxStageCount; i++)
		glUniform1i(glGetUniformLocation(program, Textures[i]), i);
	glUniform1i(glGetUniformLocation(program, "Environment"), 1);
	glUniformBlockBinding(program, glGetUniformBlockIndex(program, "State"), 0);
	GLuint bones = glGetUniformBlockIndex(program, "Bones");
	if (bones != GL_INVALID_INDEX)
		glUniformBlockBinding(program, bones, 1);
	return program;
}

void gfxUseProgram(gfxVertexProgram vertex, gfxPixelProgram pixel)
{
	GLuint &program = Programs[vertex][pixel];
	if (!program)
		program = Link(vertex, pixel);
	if (program != CurrentProgram) {
		glUseProgram(program);
		CurrentProgram = program;
	}
}

void gfxUploadState(const gfxProgramState &state)
{
	if (memcmp(&LastState, &state, sizeof(state)) == 0)
		return;
	LastState = state;
	int start = StateBuffer.Write(&state, sizeof(state), UniformAlignment);
	glBindBufferRange(GL_UNIFORM_BUFFER, 0, StateBuffer.Buffer, start, sizeof(state));
}

void gfxUploadBones(const Vector4 *rows, int count)
{
	// All of the block has to be there, also what is not used.
	static Vector4 block[gfxMaxBones * 3];
	memcpy((void *)block, rows, count * 3 * sizeof(Vector4));
	int start = BoneBuffer.Write(block, sizeof(block), UniformAlignment);
	glBindBufferRange(GL_UNIFORM_BUFFER, 1, BoneBuffer.Buffer, start, sizeof(block));
}
