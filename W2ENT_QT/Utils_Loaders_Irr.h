#ifndef UTILS_LOADERS_H
#define UTILS_LOADERS_H

#include <ISkinnedMesh.h>
#include <IReadFile.h>
#include <irrArray.h>

using namespace irr;

namespace UtilsLoadersIrr
{
    // Accumulates a vertex position/normal while applying skinning on the CPU.
    struct SkinnedVertex
    {
        SkinnedVertex()
            : moved(false),
              position(0.f, 0.f, 0.f),
              normal(0.f, 0.f, 0.f)
        {
        }

        bool moved;
        core::vector3df position;
        core::vector3df normal;
    };

    // Check if what we read is still in the file size (to know if we will crash!), and log if it's the case
    void checkOutOfBound(io::IReadFile* file, size_t sizeToRead);

    template <class T>
    T readData(io::IReadFile* file)
    {
        size_t sizeToRead = sizeof(T);
        checkOutOfBound(file, sizeToRead);

        T buf;
        file->read(&buf, sizeToRead);
        return buf;
    }

    inline u32 readU32(io::IReadFile* file) { return readData<u32>(file); }
    inline s32 readS32(io::IReadFile* file) { return readData<s32>(file); }
    inline u16 readU16(io::IReadFile* file) { return readData<u16>(file); }
    inline s16 readS16(io::IReadFile* file) { return readData<s16>(file); }
    inline u8  readU8(io::IReadFile* file)  { return readData<u8>(file); }
    inline s8  readS8(io::IReadFile* file)  { return readData<s8>(file); }
    inline f32 readF32(io::IReadFile* file) { return readData<f32>(file); }

    bool readBool(io::IReadFile* file);

    template <class T>
    core::array<T> readDataArray(io::IReadFile* file, s32 arraySize)
    {
        size_t sizeToRead = arraySize * sizeof(T);
        checkOutOfBound(file, sizeToRead);

        core::array<T> values(arraySize);
        values.set_used(arraySize);
        file->read(values.pointer(), sizeToRead);
        return values;
    }

    core::stringc readString(io::IReadFile* file, u32 nbChars);
    core::stringc readStringUntilNull(io::IReadFile* file);

    void chechNaNErrors(core::vector3df& vector3);

    // for debugging purposes
    core::stringc getBinaryRepresentation(u8 byte);

    class JointHelper
    {
    public:
        static bool HasJoint(const scene::ISkinnedMesh* mesh, const core::stringc jointName);
        static scene::ISkinnedMesh::SJoint* GetJointByName(const scene::ISkinnedMesh* mesh, const core::stringc jointName);
        static scene::ISkinnedMesh::SJoint* GetParent(const scene::ISkinnedMesh* mesh, const scene::ISkinnedMesh::SJoint* joint);
        static void ComputeGlobalMatrixRecursive(const scene::ISkinnedMesh* mesh, scene::ISkinnedMesh::SJoint* joint);
        static core::array<scene::ISkinnedMesh::SJoint*> GetRoots(const scene::ISkinnedMesh* mesh);
        static void SetParent(const scene::ISkinnedMesh* mesh, scene::ISkinnedMesh::SJoint* joint, scene::ISkinnedMesh::SJoint* parent);
        static void DebugJointsHierarchy(const scene::ISkinnedMesh* mesh);

    private:
        static void DebugJointRecursive(scene::ISkinnedMesh::SJoint* joint, int depth);
    };
}

#endif // UTILS_LOADERS_H
