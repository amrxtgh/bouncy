// Loads a model file with Assimp and copies it into the plain structs of model.h.
// Nothing of Assimp is left afterwards.
//
// This is compiled on its own and not included by the programs. Assimp's headers take longer
// to read than all of our code, and this way that happens only when this file changes.

// Assimp comes first, so the macros in core/utils/types.h cannot rewrite it.
#include <assimp/GltfMaterial.h>
#include <assimp/cimport.h>
#include <assimp/material.h>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <stdio.h>

#include "core/utils/types.h"
#include "core/assets/import.h"
#include "core/assets/model.h"
#include "core/assets/vrm.h"
#include "core/utils/arena.h"
#include "core/utils/file.h"

struct importer
{
    const aiScene *Scene;
    model *Model;
    arena *Arena;
    const char *Path;
    char Error[256]; // empty while all is well
};

#define ImportError(Importer, ...) snprintf((Importer)->Error, sizeof((Importer)->Error), __VA_ARGS__)

// PushArray for sizes that come from the file. Returns null, with the error set, if the
// arena is too small.
#define ImportArray(Importer, Count, type) ((type *)ImportPush((Importer), (size_t)(Count) * sizeof(type)))

internal void *
ImportPush(importer *Importer, size_t Size)
{
    void *Result = 0;
    if(ArenaHasRoom(Importer->Arena, Size))
    {
        Result = ArenaPush(Importer->Arena, Size);
    }
    else
    {
        ImportError(Importer, "the model is too big for the memory set aside for it");
    }
    return Result;
}

internal mat4
ToMat4(const aiMatrix4x4 *A)
{
    mat4 Result = {{{A->a1, A->a2, A->a3, A->a4},
                    {A->b1, A->b2, A->b3, A->b4},
                    {A->c1, A->c2, A->c3, A->c4},
                    {A->d1, A->d2, A->d3, A->d4}}};
    return Result;
}

//
// Bones and meshes
//

internal void
ImportMesh(importer *Importer, const aiMesh *Source, s32 Node)
{
    model *Model = Importer->Model;
    mesh *Mesh = Model->Meshes + Model->MeshCount;
    *Mesh = {};
    Mesh->Material = Source->mMaterialIndex;
    Mesh->VertexCount = Source->mNumVertices;
    Mesh->IndexCount = 3 * Source->mNumFaces;
    // A mesh without a skin moves with the node it belongs to.
    Mesh->JointCount = Source->mNumBones ? Source->mNumBones : 1;
    if(Mesh->JointCount > MAX_MESH_JOINTS)
    {
        ImportError(Importer, "mesh %.60s uses %u bones; at most %d fit", Source->mName.data,
                    Mesh->JointCount, MAX_MESH_JOINTS);
        return;
    }

    Mesh->Vertices = ImportArray(Importer, Mesh->VertexCount, mesh_vertex);
    Mesh->Indices = ImportArray(Importer, Mesh->IndexCount, u32);
    Mesh->Joints = ImportArray(Importer, Mesh->JointCount, mesh_joint);
    if(!Mesh->Vertices || !Mesh->Indices || !Mesh->Joints)
    {
        return;
    }

    for(u32 Index = 0; Index < Mesh->VertexCount; ++Index)
    {
        mesh_vertex *Vertex = Mesh->Vertices + Index;
        aiVector3D P = Source->mVertices[Index];
        aiVector3D N = Source->mNormals ? Source->mNormals[Index] : aiVector3D(0.0f, 1.0f, 0.0f);
        aiVector3D UV = Source->mTextureCoords[0] ? Source->mTextureCoords[0][Index] : aiVector3D();
        *Vertex = {{P.x, P.y, P.z}, {N.x, N.y, N.z}, {UV.x, UV.y}, {}, {}};
    }

    for(u32 Face = 0; Face < Source->mNumFaces; ++Face)
    {
        for(u32 Corner = 0; Corner < 3; ++Corner)
        {
            Mesh->Indices[3*Face + Corner] = Source->mFaces[Face].mIndices[Corner];
        }
    }

    if(Source->mNumBones == 0)
    {
        Mesh->Joints[0] = {(u32)Node, Identity4()};
    }
    for(u32 Index = 0; Index < Source->mNumBones; ++Index)
    {
        const aiBone *Bone = Source->mBones[Index];
        s32 Found = FindBone(&Model->Skeleton, Bone->mName.data);
        if(Found == NO_BONE)
        {
            ImportError(Importer, "mesh %.60s needs bone %.60s, which is not in the skeleton",
                        Source->mName.data, Bone->mName.data);
            return;
        }
        Mesh->Joints[Index] = {(u32)Found, ToMat4(&Bone->mOffsetMatrix)};

        for(u32 Entry = 0; Entry < Bone->mNumWeights; ++Entry)
        {
            aiVertexWeight Weight = Bone->mWeights[Entry];
            if(Weight.mVertexId < Mesh->VertexCount)
            {
                // Assimp has already reduced each vertex to its strongest four weights.
                mesh_vertex *Vertex = Mesh->Vertices + Weight.mVertexId;
                u32 Slot = 0;
                while((Slot < WEIGHTS_PER_VERTEX) && (Vertex->Weights[Slot] > 0.0f))
                {
                    ++Slot;
                }
                if((Slot < WEIGHTS_PER_VERTEX) && (Weight.mWeight > 0.0f))
                {
                    Vertex->Joints[Slot] = (u8)Index;
                    Vertex->Weights[Slot] = Weight.mWeight;
                }
            }
        }
    }

    for(u32 Index = 0; Index < Mesh->VertexCount; ++Index)
    {
        f32 *Weights = Mesh->Vertices[Index].Weights;
        f32 Sum = Weights[0] + Weights[1] + Weights[2] + Weights[3];
        if(Sum > 0.0f)
        {
            for(u32 Slot = 0; Slot < WEIGHTS_PER_VERTEX; ++Slot)
            {
                Weights[Slot] /= Sum;
            }
        }
        else
        {
            Weights[0] = 1.0f;
        }
    }

    ++Model->MeshCount;
}

// Assimp has split the meshes, so one with triangles has nothing else.
internal b32
IsTriangles(const aiMesh *Mesh)
{
    return (Mesh->mPrimitiveTypes & aiPrimitiveType_TRIANGLE) != 0;
}

// Every node becomes a bone, parents first. A mesh can appear on several nodes.
internal void
CountNodes(const aiScene *Scene, const aiNode *Node, u32 *Bones, u32 *Meshes)
{
    ++*Bones;
    *Meshes += Node->mNumMeshes;
    for(u32 Index = 0; Index < Node->mNumChildren; ++Index)
    {
        CountNodes(Scene, Node->mChildren[Index], Bones, Meshes);
    }
}

internal void
ImportBones(importer *Importer, const aiNode *Node, s32 Parent)
{
    aiVector3D P, S;
    aiQuaternion R;
    aiDecomposeMatrix(&Node->mTransformation, &S, &R, &P);
    transform Rest = {{P.x, P.y, P.z}, Normalize(quat{R.w, R.x, R.y, R.z}), {S.x, S.y, S.z}};

    s32 Bone = AddBone(&Importer->Model->Skeleton, Node->mName.data, Parent, Rest);
    for(u32 Index = 0; Index < Node->mNumChildren; ++Index)
    {
        ImportBones(Importer, Node->mChildren[Index], Bone);
    }
}

// Walks the nodes in the same order as ImportBones, so counting gives the bone.
internal void
ImportMeshes(importer *Importer, const aiNode *Node, u32 *NextBone)
{
    s32 Bone = (s32)(*NextBone)++;
    for(u32 Index = 0; (Index < Node->mNumMeshes) && !Importer->Error[0]; ++Index)
    {
        const aiMesh *Mesh = Importer->Scene->mMeshes[Node->mMeshes[Index]];
        if(IsTriangles(Mesh))
        {
            ImportMesh(Importer, Mesh, Bone);
        }
    }
    for(u32 Index = 0; Index < Node->mNumChildren; ++Index)
    {
        ImportMeshes(Importer, Node->mChildren[Index], NextBone);
    }
}

//
// Materials
//

// Embedded images are named "*0", "*1" and so on. Others are files next to the model.
internal s32
ImportTexture(importer *Importer, const char *Name)
{
    model *Model = Importer->Model;
    const aiScene *Scene = Importer->Scene;
    texture Texture = {};

    if(Name[0] == '*')
    {
        int Index = atoi(Name + 1);
        return ((Index >= 0) && ((u32)Index < Scene->mNumTextures)) ? Index : NO_TEXTURE;
    }

    const char *Slash = strrchr(Importer->Path, '/');
    int FolderLength = Slash ? (int)(Slash - Importer->Path) + 1 : 0;
    char Path[1024];
    snprintf(Path, sizeof(Path), "%.*s%s", FolderLength, Importer->Path, Name);
    file_contents File = ReadFile(Path, Importer->Arena);
    if(!File.Bytes)
    {
        fprintf(stderr, "Could not read the texture %s\n", Path);
        return NO_TEXTURE;
    }
    Texture = {File.Bytes, File.Size};
    Model->Textures[Model->TextureCount] = Texture;
    return (s32)Model->TextureCount++;
}

internal void
ImportMaterials(importer *Importer)
{
    const aiScene *Scene = Importer->Scene;
    model *Model = Importer->Model;

    // Embedded images keep their numbers. At most one more per material can follow.
    Model->Textures = ImportArray(Importer, Scene->mNumTextures + Scene->mNumMaterials, texture);
    Model->Materials = ImportArray(Importer, Scene->mNumMaterials, material);
    if(!Model->Textures || !Model->Materials)
    {
        return;
    }

    Model->TextureCount = Scene->mNumTextures;
    for(u32 Index = 0; Index < Scene->mNumTextures; ++Index)
    {
        // A height of zero means the image is still compressed, and mWidth is its size.
        const aiTexture *Source = Scene->mTextures[Index];
        if(Source->mHeight == 0)
        {
            u8 *Bytes = ImportArray(Importer, Source->mWidth, u8);
            if(!Bytes)
            {
                return;
            }
            memcpy(Bytes, Source->pcData, Source->mWidth);
            Model->Textures[Index] = {Bytes, Source->mWidth};
        }
    }

    Model->MaterialCount = Scene->mNumMaterials;
    for(u32 Index = 0; Index < Scene->mNumMaterials; ++Index)
    {
        const aiMaterial *Source = Scene->mMaterials[Index];
        material *Material = Model->Materials + Index;
        *Material = {{1.0f, 1.0f, 1.0f, 1.0f}, NO_TEXTURE, Alpha_Opaque, 0.5f, false};

        aiColor4D Color;
        if((aiGetMaterialColor(Source, AI_MATKEY_BASE_COLOR, &Color) == aiReturn_SUCCESS) ||
           (aiGetMaterialColor(Source, AI_MATKEY_COLOR_DIFFUSE, &Color) == aiReturn_SUCCESS))
        {
            Material->BaseColor[0] = Color.r;
            Material->BaseColor[1] = Color.g;
            Material->BaseColor[2] = Color.b;
            Material->BaseColor[3] = Color.a;
        }

        aiString Name;
        if((aiGetMaterialTexture(Source, aiTextureType_BASE_COLOR, 0, &Name) == aiReturn_SUCCESS) ||
           (aiGetMaterialTexture(Source, aiTextureType_DIFFUSE, 0, &Name) == aiReturn_SUCCESS))
        {
            Material->Texture = ImportTexture(Importer, Name.data);
        }

        aiString Alpha;
        if(aiGetMaterialString(Source, AI_MATKEY_GLTF_ALPHAMODE, &Alpha) == aiReturn_SUCCESS)
        {
            if(strcmp(Alpha.data, "MASK") == 0) {Material->Alpha = Alpha_Mask;}
            if(strcmp(Alpha.data, "BLEND") == 0) {Material->Alpha = Alpha_Blend;}
        }
        aiGetMaterialFloatArray(Source, AI_MATKEY_GLTF_ALPHACUTOFF, &Material->AlphaCutoff, 0);
        int TwoSided = 0;
        aiGetMaterialIntegerArray(Source, AI_MATKEY_TWOSIDED, &TwoSided, 0);
        Material->TwoSided = (TwoSided != 0);
    }
}

b32
ImportModel(model *Model, const char *Path, arena *Arena, char *Error, size_t ErrorSize)
{
    *Model = {};
    for(u32 Index = 0; Index < Human_Count; ++Index)
    {
        Model->Humanoid.Bones[Index] = NO_BONE;
    }

    importer Importer = {};
    Importer.Model = Model;
    Importer.Arena = Arena;
    Importer.Path = Path;
    Importer.Scene = aiImportFile(Path, aiProcess_Triangulate |
                                        aiProcess_JoinIdenticalVertices |
                                        aiProcess_SortByPType |
                                        aiProcess_GenSmoothNormals |
                                        aiProcess_LimitBoneWeights |
                                        aiProcess_FlipUVs); // v = 0 at the top of the image
    if(!Importer.Scene || !Importer.Scene->mRootNode)
    {
        ImportError(&Importer, "%s", aiGetErrorString());
    }
    else
    {
        u32 BoneCount = 0;
        u32 MeshCount = 0;
        CountNodes(Importer.Scene, Importer.Scene->mRootNode, &BoneCount, &MeshCount);
        Model->Meshes = ImportArray(&Importer, MeshCount, mesh);
        if(BoneCount > MAX_BONES)
        {
            ImportError(&Importer, "the model has %u nodes; at most %d fit", BoneCount, MAX_BONES);
        }

        if(!Importer.Error[0])
        {
            u32 NextBone = 0;
            ImportBones(&Importer, Importer.Scene->mRootNode, NO_BONE);
            ImportMeshes(&Importer, Importer.Scene->mRootNode, &NextBone);
        }
        if(!Importer.Error[0])
        {
            ImportMaterials(&Importer);
        }
        if(!Importer.Error[0] && (Model->MeshCount == 0))
        {
            ImportError(&Importer, "there are no triangles in it");
        }
    }
    aiReleaseImport(Importer.Scene);

    if(!Importer.Error[0])
    {
        // The JSON is only needed while reading it, so give its memory back.
        size_t Used = Arena->Used;
        ReadVrm(Model, ReadGltfJson(ReadFile(Path, Arena), Arena), Arena);
        Arena->Used = Used;

        MeasureModel(Model);
    }

    snprintf(Error, ErrorSize, "%s", Importer.Error);
    return (Importer.Error[0] == 0);
}
