#pragma once
#include "core/utils/types.h"
#include "core/animation/constraints.h"
#include "core/animation/motion.h"
#include "core/animation/skeleton.h"
#include "core/math/math.h"
#include "core/physics/jiggle.h"

// A loaded model: plain data, with no trace of the file format or the graphics card.

// Bones that one mesh can use. A vertex stores the number in one byte.
#define MAX_MESH_JOINTS 256
#define WEIGHTS_PER_VERTEX 4
#define NO_TEXTURE (-1)

// Goes to the graphics card as it is.
struct mesh_vertex
{
    f32 P[3];
    f32 N[3];
    f32 UV[2];
    u8 Joints[WEIGHTS_PER_VERTEX]; // into mesh.Joints
    f32 Weights[WEIGHTS_PER_VERTEX]; // sum to 1
};

struct mesh_joint
{
    u32 Bone;
    mat4 InverseBind; // from the mesh to the bone, as they were when the mesh was bound
};

struct mesh
{
    mesh_vertex *Vertices;
    u32 VertexCount;
    u32 *Indices; // triangles
    u32 IndexCount;
    mesh_joint *Joints;
    u32 JointCount;
    u32 Material;
};

enum alpha_mode
{
    Alpha_Opaque,
    Alpha_Mask, // a pixel is either there or not
    Alpha_Blend,
};

struct material
{
    f32 BaseColor[4]; // linear, multiplies the texture
    s32 Texture;      // NO_TEXTURE for none
    alpha_mode Alpha;
    f32 AlphaCutoff;
    b32 TwoSided;
};

// The bytes of an image file, still compressed.
struct texture
{
    u8 *Bytes;
    size_t Size;
};

struct model
{
    skeleton Skeleton;
    mesh *Meshes;
    u32 MeshCount;
    material *Materials;
    u32 MaterialCount;
    texture *Textures;
    u32 TextureCount;

    humanoid Humanoid;
    constraint_list Constraints;
    jiggle_rig Rig;

    // The box around the rest pose.
    v3 Min;
    v3 Max;
};

//
// Linear blend skinning
//

// For each joint of the mesh, the matrix that takes a vertex from the bind pose to the world.
inline void
SkinMatrices(mesh *Mesh, mat4 *World, mat4 *Result)
{
    for(u32 Index = 0; Index < Mesh->JointCount; ++Index)
    {
        mesh_joint *Joint = Mesh->Joints + Index;
        Result[Index] = World[Joint->Bone] * Joint->InverseBind;
    }
}

// What the vertex shader does, for one vertex. Used to measure the model and in the tests.
inline v3
SkinPoint(mesh_vertex *Vertex, mat4 *Skin)
{
    v3 Result = {};
    v3 P = {Vertex->P[0], Vertex->P[1], Vertex->P[2]};
    for(u32 Index = 0; Index < WEIGHTS_PER_VERTEX; ++Index)
    {
        if(Vertex->Weights[Index] > 0.0f)
        {
            Result = Result + TransformPoint(Skin[Vertex->Joints[Index]], P) * Vertex->Weights[Index];
        }
    }
    return Result;
}

// Fills Min and Max from the rest pose.
inline void
MeasureModel(model *Model)
{
    pose Pose;
    mat4 World[MAX_BONES];
    mat4 Skin[MAX_MESH_JOINTS];
    RestPose(&Model->Skeleton, &Pose);
    WorldTransforms(&Model->Skeleton, &Pose, Identity4(), World);

    b32 Any = false;
    for(u32 MeshIndex = 0; MeshIndex < Model->MeshCount; ++MeshIndex)
    {
        mesh *Mesh = Model->Meshes + MeshIndex;
        SkinMatrices(Mesh, World, Skin);
        for(u32 Index = 0; Index < Mesh->VertexCount; ++Index)
        {
            v3 P = SkinPoint(Mesh->Vertices + Index, Skin);
            if(!Any)
            {
                Model->Min = Model->Max = P;
                Any = true;
            }
            Model->Min = {Minimum(Model->Min.x, P.x), Minimum(Model->Min.y, P.y), Minimum(Model->Min.z, P.z)};
            Model->Max = {Maximum(Model->Max.x, P.x), Maximum(Model->Max.y, P.y), Maximum(Model->Max.z, P.z)};
        }
    }
}
