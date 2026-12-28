// Draws meshes that follow bones. The vertex shader does linear blend skinning.
#pragma once
#include <glad/gl.h>
#include <SDL3/SDL.h>

#include "core/assets/model.h"
#include "core/math/math.h"
#include "core/utils/arena.h"
#include "sim/render/gl.h"

#define BONE_BINDING 0

struct gpu_mesh
{
    GLuint VertexArray;
    GLuint VertexBuffer;
    GLuint IndexBuffer;
};

struct skinned_renderer
{
    GLuint Program;
    // The bone matrices of the mesh being drawn. A uniform buffer, because OpenGL 3.3
    // promises room for 256 matrices in one, but only 64 as plain uniforms.
    GLuint BoneBuffer;
    GLint ViewProjectionLocation;
    GLint BaseColorLocation;
    GLint HasTextureLocation;
    GLint CutoffLocation;
    GLint LightLocation;

    gpu_mesh *Meshes;
    GLuint *Textures; // 0 where an image could not be read
};

internal b32
InitializeSkinned(skinned_renderer *Renderer)
{
    const char *VertexSource =
        "#version 330 core\n"
        "layout (location = 0) in vec3 aPos;\n"
        "layout (location = 1) in vec3 aNormal;\n"
        "layout (location = 2) in vec2 aUv;\n"
        "layout (location = 3) in uvec4 aJoints;\n"
        "layout (location = 4) in vec4 aWeights;\n"
        "layout (std140) uniform Bones { mat4 uBones[256]; };\n"
        "uniform mat4 uViewProjection;\n"
        "out vec3 vNormal;\n"
        "out vec2 vUv;\n"
        "void main() {\n"
        "    mat4 Skin = aWeights.x * uBones[aJoints.x] +\n"
        "                aWeights.y * uBones[aJoints.y] +\n"
        "                aWeights.z * uBones[aJoints.z] +\n"
        "                aWeights.w * uBones[aJoints.w];\n"
        "    gl_Position = uViewProjection * (Skin * vec4(aPos, 1.0));\n"
        "    vNormal = mat3(Skin) * aNormal;\n"
        "    vUv = aUv;\n"
        "}\n";

    // Colors are linear in the file and in the arithmetic, and sRGB in images and on screen.
    const char *FragmentSource =
        "#version 330 core\n"
        "uniform sampler2D uTexture;\n"
        "uniform bool uHasTexture;\n"
        "uniform vec4 uBaseColor;\n"
        "uniform float uCutoff;\n"
        "uniform vec3 uLight;\n"
        "in vec3 vNormal;\n"
        "in vec2 vUv;\n"
        "out vec4 FragColor;\n"
        "void main() {\n"
        "    vec4 Color = uBaseColor;\n"
        "    if(uHasTexture) {\n"
        "        vec4 Texel = texture(uTexture, vUv);\n"
        "        Color *= vec4(pow(Texel.rgb, vec3(2.2)), Texel.a);\n"
        "    }\n"
        "    if(Color.a < uCutoff) discard;\n"
        "    vec3 N = normalize(vNormal) * (gl_FrontFacing ? 1.0 : -1.0);\n"
        "    float Lit = 0.5 + 0.5 * dot(N, uLight);\n"
        "    float Shade = mix(0.35, 1.0, smoothstep(0.15, 0.75, Lit));\n"
        "    FragColor = vec4(pow(Color.rgb * Shade, vec3(1.0 / 2.2)), Color.a);\n"
        "}\n";

    GLuint VertexShader = CompileShader(GL_VERTEX_SHADER, VertexSource);
    GLuint FragmentShader = CompileShader(GL_FRAGMENT_SHADER, FragmentSource);

    Renderer->Program = glCreateProgram();
    glAttachShader(Renderer->Program, VertexShader);
    glAttachShader(Renderer->Program, FragmentShader);
    glLinkProgram(Renderer->Program);
    glDeleteShader(VertexShader);
    glDeleteShader(FragmentShader);

    GLint Linked = 0;
    glGetProgramiv(Renderer->Program, GL_LINK_STATUS, &Linked);
    if(!Linked)
    {
        char Log[1024];
        glGetProgramInfoLog(Renderer->Program, sizeof(Log), 0, Log);
        SDL_Log("The skinning shader did not link: %s", Log);
    }

    Renderer->ViewProjectionLocation = glGetUniformLocation(Renderer->Program, "uViewProjection");
    Renderer->BaseColorLocation = glGetUniformLocation(Renderer->Program, "uBaseColor");
    Renderer->HasTextureLocation = glGetUniformLocation(Renderer->Program, "uHasTexture");
    Renderer->CutoffLocation = glGetUniformLocation(Renderer->Program, "uCutoff");
    Renderer->LightLocation = glGetUniformLocation(Renderer->Program, "uLight");

    GLuint Block = glGetUniformBlockIndex(Renderer->Program, "Bones");
    if(Linked)
    {
        glUniformBlockBinding(Renderer->Program, Block, BONE_BINDING);
    }
    glGenBuffers(1, &Renderer->BoneBuffer);
    glBindBuffer(GL_UNIFORM_BUFFER, Renderer->BoneBuffer);
    glBufferData(GL_UNIFORM_BUFFER, MAX_MESH_JOINTS * 16 * sizeof(f32), 0, GL_DYNAMIC_DRAW);

    return Linked;
}

internal GLuint
UploadTexture(texture *Texture)
{
    GLuint Result = 0;

    // SDL reads PNG and BMP. Models with JPEG images show their plain material color.
    SDL_IOStream *Stream = Texture->Size ? SDL_IOFromConstMem(Texture->Bytes, Texture->Size) : 0;
    SDL_Surface *Loaded = Stream ? SDL_LoadSurface_IO(Stream, true) : 0;
    SDL_Surface *Surface = Loaded ? SDL_ConvertSurface(Loaded, SDL_PIXELFORMAT_RGBA32) : 0;
    if(Surface)
    {
        glGenTextures(1, &Result);
        glBindTexture(GL_TEXTURE_2D, Result);
        glPixelStorei(GL_UNPACK_ROW_LENGTH, Surface->pitch / 4);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, Surface->w, Surface->h, 0,
                     GL_RGBA, GL_UNSIGNED_BYTE, Surface->pixels);
        glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    }
    else
    {
        SDL_Log("A texture could not be read: %s", SDL_GetError());
    }

    SDL_DestroySurface(Surface);
    SDL_DestroySurface(Loaded);
    return Result;
}

// Copies the model's geometry and images to the graphics card.
internal void
UploadModel(skinned_renderer *Renderer, model *Model, arena *Arena)
{
    Renderer->Meshes = PushArray(Arena, Model->MeshCount, gpu_mesh);
    for(u32 Index = 0; Index < Model->MeshCount; ++Index)
    {
        mesh *Mesh = Model->Meshes + Index;
        gpu_mesh *Gpu = Renderer->Meshes + Index;

        glGenVertexArrays(1, &Gpu->VertexArray);
        glGenBuffers(1, &Gpu->VertexBuffer);
        glGenBuffers(1, &Gpu->IndexBuffer);

        glBindVertexArray(Gpu->VertexArray);
        glBindBuffer(GL_ARRAY_BUFFER, Gpu->VertexBuffer);
        glBufferData(GL_ARRAY_BUFFER, Mesh->VertexCount * sizeof(mesh_vertex), Mesh->Vertices, GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, Gpu->IndexBuffer);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, Mesh->IndexCount * sizeof(u32), Mesh->Indices, GL_STATIC_DRAW);

        GLsizei Stride = sizeof(mesh_vertex);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, Stride, (void *)offsetof(mesh_vertex, P));
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, Stride, (void *)offsetof(mesh_vertex, N));
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, Stride, (void *)offsetof(mesh_vertex, UV));
        glVertexAttribIPointer(3, 4, GL_UNSIGNED_BYTE, Stride, (void *)offsetof(mesh_vertex, Joints));
        glVertexAttribPointer(4, 4, GL_FLOAT, GL_FALSE, Stride, (void *)offsetof(mesh_vertex, Weights));
        for(GLuint Attribute = 0; Attribute < 5; ++Attribute)
        {
            glEnableVertexAttribArray(Attribute);
        }
    }
    glBindVertexArray(0);

    // Only the images that a material shows; files also carry normal maps and others.
    Renderer->Textures = PushArray(Arena, Model->TextureCount, GLuint);
    for(u32 Index = 0; Index < Model->MaterialCount; ++Index)
    {
        s32 Texture = Model->Materials[Index].Texture;
        if((Texture != NO_TEXTURE) && !Renderer->Textures[Texture])
        {
            Renderer->Textures[Texture] = UploadTexture(Model->Textures + Texture);
        }
    }
}

// World holds the final world matrix of every bone.
internal void
DrawSkinned(skinned_renderer *Renderer, model *Model, mat4 *World, mat4 ViewProjection, v3 Light)
{
    f32 Elements[16];
    ToColumnMajor(ViewProjection, Elements);

    glUseProgram(Renderer->Program);
    glUniformMatrix4fv(Renderer->ViewProjectionLocation, 1, GL_FALSE, Elements);
    glUniform3f(Renderer->LightLocation, (f32)Light.x, (f32)Light.y, (f32)Light.z);
    glActiveTexture(GL_TEXTURE0);
    glBindBufferBase(GL_UNIFORM_BUFFER, BONE_BINDING, Renderer->BoneBuffer);

    // See-through parts go last, over everything that is solid.
    for(u32 Pass = 0; Pass < 2; ++Pass)
    {
        b32 Blend = (Pass == 1);
        if(Blend)
        {
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
            glDepthMask(GL_FALSE);
        }

        for(u32 Index = 0; Index < Model->MeshCount; ++Index)
        {
            mesh *Mesh = Model->Meshes + Index;
            material *Material = Model->Materials + Mesh->Material;
            if((Material->Alpha == Alpha_Blend) != Blend)
            {
                continue;
            }

            mat4 Skin[MAX_MESH_JOINTS];
            f32 Matrices[16 * MAX_MESH_JOINTS];
            SkinMatrices(Mesh, World, Skin);
            for(u32 Joint = 0; Joint < Mesh->JointCount; ++Joint)
            {
                ToColumnMajor(Skin[Joint], Matrices + 16 * Joint);
            }
            glBufferSubData(GL_UNIFORM_BUFFER, 0, Mesh->JointCount * 16 * sizeof(f32), Matrices);

            GLuint Texture = (Material->Texture == NO_TEXTURE) ? 0 : Renderer->Textures[Material->Texture];
            f32 *Color = Material->BaseColor;
            glBindTexture(GL_TEXTURE_2D, Texture);
            glUniform1i(Renderer->HasTextureLocation, Texture != 0);
            glUniform4f(Renderer->BaseColorLocation, Color[0], Color[1], Color[2], (Material->Alpha == Alpha_Opaque) ? 1.0f : Color[3]);
            glUniform1f(Renderer->CutoffLocation, (Material->Alpha == Alpha_Mask) ? Material->AlphaCutoff : 0.0f);

            if(Material->TwoSided) {glDisable(GL_CULL_FACE);} else {glEnable(GL_CULL_FACE);}
            glBindVertexArray(Renderer->Meshes[Index].VertexArray);
            glDrawElements(GL_TRIANGLES, (GLsizei)Mesh->IndexCount, GL_UNSIGNED_INT, 0);
        }
    }

    // The other renderers expect the defaults.
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
}
