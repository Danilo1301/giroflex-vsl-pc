#include "pch.h"
#include "VehicleDummy.h"

static RpAtomic* CollectAtomic(RpAtomic* atomic, void* data)
{
    static_cast<std::vector<RpAtomic*>*>(data)->push_back(atomic);
    return atomic;
}

static RpMaterial* CollectMaterial(RpMaterial* material, void* data)
{
    static_cast<std::vector<RpMaterial*>*>(data)->push_back(material);
    return material;
}

std::vector<RpAtomic*> VehicleDummy::GetAtomics(CVehicle* vehicle)
{
    std::vector<RpAtomic*> atomics;
    if (vehicle && vehicle->m_pRwClump)
        RpClumpForAllAtomics(vehicle->m_pRwClump, CollectAtomic, &atomics);
    return atomics;
}

std::vector<RpMaterial*> VehicleDummy::GetMaterials(RpGeometry* geometry)
{
    std::vector<RpMaterial*> materials;
    if (geometry) RpGeometryForAllMaterials(geometry, CollectMaterial, &materials);
    return materials;
}

static void WalkFrames(RwFrame* frame, std::map<std::string, RwFrame*>& out, int depth)
{
    while (frame && depth < 64)
    {
        const std::string name = Lower(FrameName(frame));
        if (!name.empty()) out.emplace(name, frame);
        WalkFrames(frame->child, out, depth + 1);
        frame = frame->next;
    }
}

void VehicleDummy::GetFrames(CVehicle* vehicle, std::map<std::string, RwFrame*>& out)
{
    out.clear();
    if (!vehicle || !vehicle->m_pRwClump) return;
    RwFrame* root = (RwFrame*)vehicle->m_pRwClump->object.parent;
    if (root) WalkFrames(root->child, out, 0);
}

std::string VehicleDummy::AtomicName(RpAtomic* atomic)
{
    return atomic ? Lower(FrameName((RwFrame*)atomic->object.object.parent)) : std::string();
}

bool VehicleDummy::GetAtomicBounds(CVehicle* vehicle, RpAtomic* atomic, CVector& min, CVector& max,
                                   std::vector<CVector>& vertices)
{
    vertices.clear();
    if (!vehicle || !vehicle->m_pRwClump || !atomic || !atomic->geometry) return false;

    RpGeometry* geometry = atomic->geometry;
    if (!geometry->morphTarget || !geometry->morphTarget[0].verts || geometry->numVertices <= 0) return false;

    // acumula as matrizes locais ate a raiz do clump = espaco do veiculo
    RwFrame* root = (RwFrame*)vehicle->m_pRwClump->object.parent;
    RwFrame* frame = (RwFrame*)atomic->object.object.parent;

    min = CVector(1e9f, 1e9f, 1e9f);
    max = CVector(-1e9f, -1e9f, -1e9f);

    for (int i = 0; i < geometry->numVertices; i++)
    {
        const RwV3d& src = geometry->morphTarget[0].verts[i];
        CVector p(src.x, src.y, src.z);
        for (RwFrame* f = frame; f && f != root; f = (RwFrame*)f->object.parent)
        {
            const RwMatrix& m = f->modelling;
            p = CVector(m.right.x * p.x + m.up.x * p.y + m.at.x * p.z + m.pos.x,
                        m.right.y * p.x + m.up.y * p.y + m.at.y * p.z + m.pos.y,
                        m.right.z * p.x + m.up.z * p.y + m.at.z * p.z + m.pos.z);
        }
        vertices.push_back(p);
        min = CVector(std::min(min.x, p.x), std::min(min.y, p.y), std::min(min.z, p.z));
        max = CVector(std::max(max.x, p.x), std::max(max.y, p.y), std::max(max.z, p.z));
    }
    return true;
}
