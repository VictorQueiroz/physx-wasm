// PhysX verification inside a plain WASI reactor (node:wasi, no
// Emscripten runtime). Falling body, contact without tunnelling, scene queries, runtime mesh cooking,
// a character controller, actor churn and repeated scene lifecycles, each against declared tolerances.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

#include "PxPhysicsAPI.h"
#include "port_physx_dispatcher.h"

using namespace physx;

namespace {

int checks = 0, failures = 0;
#define CHECK(c)                                                                                             \
  do {                                                                                                       \
    ++checks;                                                                                                \
    if (!(c)) {                                                                                              \
      ++failures;                                                                                            \
      std::fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #c);                                      \
    }                                                                                                        \
  } while (0)

struct Allocator final : PxAllocatorCallback {
  std::size_t live = 0, peak = 0, calls = 0;
  void *allocate(size_t size, const char *, const char *, int) override {
    // 16-byte aligned with a header recording the size, so live and peak bytes are measurable.
    auto *raw = static_cast<unsigned char *>(std::aligned_alloc(16, ((size + 16) + 15) & ~std::size_t(15)));
    if (!raw)
      return nullptr;
    *reinterpret_cast<std::size_t *>(raw) = size;
    live += size, ++calls;
    if (live > peak)
      peak = live;
    return raw + 16;
  }
  void deallocate(void *ptr) override {
    if (!ptr)
      return;
    auto *raw = static_cast<unsigned char *>(ptr) - 16;
    live -= *reinterpret_cast<std::size_t *>(raw);
    std::free(raw);
  }
};

struct Errors final : PxErrorCallback {
  int count = 0;
  void reportError(PxErrorCode::Enum code, const char *message, const char *file, int line) override {
    if (code == PxErrorCode::eDEBUG_INFO || code == PxErrorCode::ePERF_WARNING)
      return;
    ++count;
    std::fprintf(stderr, "PhysX error %d: %s (%s:%d)\n", int(code), message, file, line);
  }
};

Allocator gAllocator;
Errors gErrors;
port_physx::InlineDispatcher gDispatcher;
PxFoundation *gFoundation = nullptr;
PxPhysics *gPhysics = nullptr;
PxMaterial *gMaterial = nullptr;

// The default shader plus swept (CCD) contacts for bodies that enable them.
PxFilterFlags contactsWithCcd(PxFilterObjectAttributes a0, PxFilterData d0, PxFilterObjectAttributes a1,
                              PxFilterData d1, PxPairFlags &flags, const void *block, PxU32 size) {
  PxFilterFlags result = PxDefaultSimulationFilterShader(a0, d0, a1, d1, flags, block, size);
  flags |= PxPairFlag::eDETECT_CCD_CONTACT;
  return result;
}

PxScene *makeScene() {
  PxSceneDesc desc(gPhysics->getTolerancesScale());
  desc.gravity = PxVec3(0, -9.81f, 0);
  desc.cpuDispatcher = &gDispatcher;
  desc.filterShader = contactsWithCcd;
  desc.flags |= PxSceneFlag::eENABLE_CCD;
  return gPhysics->createScene(desc);
}

void stepFor(PxScene *scene, float seconds, float dt = 1.f / 120.f) {
  for (int i = 0; i < int(std::lround(seconds / dt)); ++i) {
    scene->simulate(dt);
    scene->fetchResults(true);
  }
}

void fallingBody() {
  PxScene *scene = makeScene();
  scene->addActor(*PxCreatePlane(*gPhysics, PxPlane(0, 1, 0, 0), *gMaterial));
  PxRigidDynamic *box = PxCreateDynamic(*gPhysics, PxTransform(PxVec3(0, 10, 0)),
                                        PxBoxGeometry(0.5f, 0.5f, 0.5f), *gMaterial, 10.f);
  scene->addActor(*box);
  // Free fall for 0.5 s: y = 10 - g t^2 / 2 within the integrator's first-order error.
  stepFor(scene, 0.5f);
  float expected = 10.f - 0.5f * 9.81f * 0.25f;
  CHECK(std::fabs(box->getGlobalPose().p.y - expected) < 0.05f);
  stepFor(scene, 4.f);
  // Resting on the plane at its half extent, asleep.
  CHECK(std::fabs(box->getGlobalPose().p.y - 0.5f) < 0.02f);
  CHECK(box->getLinearVelocity().magnitude() < 0.05f);
  CHECK(box->isSleeping());
  scene->release();
}

void fastContact() {
  // A 0.1 m sphere at 200 m/s toward a 0.05 m thick wall: continuous collision stops it at the wall.
  PxScene *scene = makeScene();
  scene->setGravity(PxVec3(0));
  PxRigidStatic *wall =
      PxCreateStatic(*gPhysics, PxTransform(PxVec3(10, 0, 0)), PxBoxGeometry(0.025f, 2, 2), *gMaterial);
  scene->addActor(*wall);
  PxRigidDynamic *ball =
      PxCreateDynamic(*gPhysics, PxTransform(PxVec3(0, 0, 0)), PxSphereGeometry(0.1f), *gMaterial, 1000.f);
  ball->setRigidBodyFlag(PxRigidBodyFlag::eENABLE_CCD, true);
  ball->setLinearVelocity(PxVec3(200, 0, 0));
  scene->addActor(*ball);
  stepFor(scene, 0.25f, 1.f / 60.f);
  CHECK(ball->getGlobalPose().p.x < 10.f);
  CHECK(ball->getLinearVelocity().x <= 1.f);
  scene->release();
}

void queries() {
  PxScene *scene = makeScene();
  PxRigidStatic *wall =
      PxCreateStatic(*gPhysics, PxTransform(PxVec3(5, 1, 0)), PxBoxGeometry(0.5f, 1, 2), *gMaterial);
  scene->addActor(*wall);
  stepFor(scene, 1.f / 60.f, 1.f / 60.f); // queries see the scene after its first step
  PxRaycastBuffer ray;
  CHECK(scene->raycast(PxVec3(0, 1, 0), PxVec3(1, 0, 0), 20, ray));
  CHECK(ray.hasBlock && std::fabs(ray.block.distance - 4.5f) < 1e-3f);
  CHECK(ray.block.normal.x < -0.99f);
  PxSweepBuffer sweep;
  CHECK(scene->sweep(PxSphereGeometry(0.25f), PxTransform(PxVec3(0, 1, 0)), PxVec3(1, 0, 0), 20, sweep));
  CHECK(sweep.hasBlock && std::fabs(sweep.block.distance - 4.25f) < 1e-3f);
  PxOverlapBuffer overlap;
  CHECK(scene->overlap(PxSphereGeometry(0.3f), PxTransform(PxVec3(4.6f, 1, 0)), overlap));
  CHECK(!scene->overlap(PxSphereGeometry(0.3f), PxTransform(PxVec3(3.f, 1, 0)), overlap));
  scene->release();
}

PxTriangleMesh *cookGround(int n, float step) {
  // A wavy (n x n) grid cooked at runtime.
  std::vector<PxVec3> v;
  std::vector<PxU32> idx;
  for (int z = 0; z <= n; ++z)
    for (int x = 0; x <= n; ++x)
      v.push_back(PxVec3(x * step, 0.4f * std::sin(x * 0.7f) * std::cos(z * 0.5f), z * step));
  for (int z = 0; z < n; ++z)
    for (int x = 0; x < n; ++x) {
      PxU32 a = z * (n + 1) + x, b = a + 1, c = a + (n + 1), d = c + 1;
      idx.insert(idx.end(), {a, c, b, b, c, d});
    }
  PxTriangleMeshDesc desc;
  desc.points.count = PxU32(v.size());
  desc.points.stride = sizeof(PxVec3);
  desc.points.data = v.data();
  desc.triangles.count = PxU32(idx.size() / 3);
  desc.triangles.stride = 3 * sizeof(PxU32);
  desc.triangles.data = idx.data();
  PxCookingParams params(gPhysics->getTolerancesScale());
  return PxCreateTriangleMesh(params, desc, gPhysics->getPhysicsInsertionCallback());
}

void cookedMesh() {
  PxScene *scene = makeScene();
  PxTriangleMesh *mesh = cookGround(32, 2.f);
  CHECK(mesh && mesh->getNbTriangles() == 32 * 32 * 2);
  if (!mesh)
    return scene->release();
  PxRigidStatic *ground = gPhysics->createRigidStatic(PxTransform(PxIdentity));
  PxRigidActorExt::createExclusiveShape(*ground, PxTriangleMeshGeometry(mesh), *gMaterial);
  scene->addActor(*ground);
  std::vector<PxRigidDynamic *> boxes;
  for (int i = 0; i < 16; ++i) {
    auto *b = PxCreateDynamic(*gPhysics, PxTransform(PxVec3(8 + 3 * (i % 4), 6 + i * 0.5f, 8 + 3 * (i / 4))),
                              PxBoxGeometry(0.4f, 0.4f, 0.4f), *gMaterial, 20.f);
    scene->addActor(*b);
    boxes.push_back(b);
  }
  stepFor(scene, 6.f);
  int above = 0;
  for (auto *b : boxes) {
    PxRaycastBuffer down;
    PxVec3 p = b->getGlobalPose().p;
    // Every box rests on the cooked surface: nothing fell through, and none floats above it.
    if (scene->raycast(p + PxVec3(0, 5, 0), PxVec3(0, -1, 0), 20, down, PxHitFlag::eDEFAULT,
                       PxQueryFilterData(PxQueryFlag::eSTATIC)))
      above += p.y > down.block.position.y && p.y - down.block.position.y < 0.75f;
  }
  CHECK(above == 16);
  scene->release();
  mesh->release();
}

void sparseMeshQueries() {
  // Sparse BVH34 branches contain unused child slots. On wasm32, comparing
  // their size_t sentinel to U64_MAX cooked those slots as invalid triangles.
  // Probe hits and empty space around the origin where their old bounds lay.
  std::vector<PxVec3> vertices;
  std::vector<PxU32> indices;
  for (int z = -2; z <= 2; ++z)
    for (int x = -2; x <= 2; ++x) {
      const auto first = PxU32(vertices.size());
      for (const PxVec3 &corner :
           {PxVec3(-.4f, 0, -.4f), PxVec3(-.4f, 0, .4f), PxVec3(.4f, 0, -.4f), PxVec3(.4f, 0, .4f)})
        vertices.push_back(corner + PxVec3(float(x * 3), 0, float(z * 3)));
      indices.insert(indices.end(), {first, first + 1, first + 2, first + 2, first + 1, first + 3});
    }
  for (const bool quantized : {false, true})
    for (const bool wide : {false, true}) {
      PxTriangleMeshDesc desc;
      desc.points.count = PxU32(vertices.size());
      desc.points.stride = sizeof(PxVec3);
      desc.points.data = vertices.data();
      desc.triangles.count = PxU32(indices.size() / 3);
      desc.triangles.stride = 3 * sizeof(PxU32);
      desc.triangles.data = indices.data();
      PxCookingParams params(gPhysics->getTolerancesScale());
      params.midphaseDesc.setToDefault(PxMeshMidPhase::eBVH34);
      params.midphaseDesc.mBVH34Desc.quantized = quantized;
      if (wide)
        params.meshPreprocessParams |= PxMeshPreprocessingFlag::eFORCE_32BIT_INDICES;
      auto *mesh = PxCreateTriangleMesh(params, desc, gPhysics->getPhysicsInsertionCallback());
      CHECK(mesh);
      if (!mesh)
        continue;
      PxScene *scene = makeScene();
      auto *body = gPhysics->createRigidStatic(PxTransform(PxIdentity));
      PxRigidActorExt::createExclusiveShape(*body, PxTriangleMeshGeometry(mesh), *gMaterial);
      scene->addActor(*body);
      for (float z : {-.8f, -.2f, .2f, .8f})
        for (float x : {-.8f, -.2f, .2f, .8f}) {
          const bool expected = std::abs(x) < .4f && std::abs(z) < .4f;
          PxRaycastBuffer ray;
          const bool hit = scene->raycast(PxVec3(x, 2, z), PxVec3(0, -1, 0), 4, ray);
          CHECK(hit == expected);
          if (hit) {
            CHECK(ray.hasBlock && std::abs(ray.block.distance - 2.f) < .001f);
            CHECK(ray.block.normal.y > .99f);
            CHECK(ray.block.faceIndex < mesh->getNbTriangles());
          }
          PxSweepBuffer sweep;
          CHECK(scene->sweep(PxSphereGeometry(.05f), PxTransform(PxVec3(x, 2, z)), PxVec3(0, -1, 0), 4,
                             sweep) == expected);
          PxOverlapBuffer overlap;
          CHECK(scene->overlap(PxSphereGeometry(.05f), PxTransform(PxVec3(x, .01f, z)), overlap) == expected);
        }
      scene->release();
      mesh->release();
    }
}

void controller() {
  PxScene *scene = makeScene();
  scene->addActor(*PxCreatePlane(*gPhysics, PxPlane(0, 1, 0, 0), *gMaterial));
  PxRigidStatic *wall =
      PxCreateStatic(*gPhysics, PxTransform(PxVec3(3, 1, 0)), PxBoxGeometry(0.1f, 1, 3), *gMaterial);
  scene->addActor(*wall);
  PxControllerManager *manager = PxCreateControllerManager(*scene);
  PxCapsuleControllerDesc desc;
  desc.height = 1.0f;
  desc.radius = 0.3f;
  desc.position = PxExtendedVec3(0, 1, 0);
  desc.material = gMaterial;
  desc.stepOffset = 0.3f;
  PxController *c = manager->createController(desc);
  CHECK(c != nullptr);
  if (c) {
    PxControllerFilters filters;
    for (int i = 0; i < 240; ++i)
      c->move(PxVec3(4.f / 60.f, -9.81f / 60.f, 0), 0.001f, 1.f / 60.f, filters);
    PxExtendedVec3 p = c->getFootPosition();
    // Walked into the wall and stopped at it, standing on the ground.
    CHECK(p.x < 3 - 0.1f - 0.3f + 0.02f && p.x > 2.4f);
    CHECK(std::fabs(float(p.y)) < 0.05f);
  }
  manager->release();
  scene->release();
}

void churnAndLifecycle() {
  std::size_t base = 0;
  for (int cycle = 0; cycle < 20; ++cycle) {
    PxScene *scene = makeScene();
    PxRigidStatic *plane = PxCreatePlane(*gPhysics, PxPlane(0, 1, 0, 0), *gMaterial);
    scene->addActor(*plane);
    std::vector<PxRigidDynamic *> live;
    for (int frame = 0; frame < 60; ++frame) {
      // Add four and remove two every frame: handles are reused while the scene runs.
      for (int k = 0; k < 4; ++k) {
        auto *b =
            PxCreateDynamic(*gPhysics, PxTransform(PxVec3(float(k), 2.f + frame * 0.05f, float(frame % 7))),
                            PxSphereGeometry(0.2f), *gMaterial, 5.f);
        scene->addActor(*b);
        live.push_back(b);
      }
      for (int k = 0; k < 2 && !live.empty(); ++k) {
        live.front()->release();
        live.erase(live.begin());
      }
      scene->simulate(1.f / 60.f);
      scene->fetchResults(true);
    }
    CHECK(scene->getNbActors(PxActorTypeFlag::eRIGID_DYNAMIC) == live.size());
    // Actors belong to PxPhysics, not the scene: the owner releases what it created.
    for (auto *b : live)
      b->release();
    plane->release();
    scene->release();
    if (getenv("PORT_PHYSX_TRACE"))
      std::printf("cycle %d live %zu\n", cycle, gAllocator.live);
    if (cycle == 1)
      base = gAllocator.live;
    // Twenty scene lifecycles return to the same live allocation after warm-up.
    if (cycle > 1)
      CHECK(gAllocator.live <= base + 1024);
  }
}

} // namespace

#ifdef __wasi__
__attribute__((export_name("port_physx_smoke")))
#endif
extern "C" int port_physx_smoke() {
  gErrors.count = 0;
  checks = failures = 0;
  gFoundation = PxCreateFoundation(PX_PHYSICS_VERSION, gAllocator, gErrors);
  CHECK(gFoundation != nullptr);
  if (!gFoundation)
    return 1;
  gPhysics = PxCreatePhysics(PX_PHYSICS_VERSION, *gFoundation, PxTolerancesScale(), false, nullptr);
  CHECK(gPhysics != nullptr);
  gMaterial = gPhysics->createMaterial(0.8f, 0.7f, 0.1f);
  std::size_t before = gAllocator.live;
  fallingBody();
  fastContact();
  queries();
  cookedMesh();
  sparseMeshQueries();
  controller();
  churnAndLifecycle();
  std::printf("physx smoke: %d checks, %d failures, %d SDK errors, peak %.1f MB live, %.1f MB after scenes "
              "(from %.1f MB)\n",
              checks, failures, gErrors.count, gAllocator.peak / 1e6, gAllocator.live / 1e6, before / 1e6);
  gMaterial->release();
  gPhysics->release();
  gFoundation->release();
  std::printf("physx smoke: %.3f MB live after release\n", gAllocator.live / 1e6);
  CHECK(gAllocator.live == 0);
  std::fflush(nullptr);
  return failures + gErrors.count;
}

#ifndef PORT_PHYSX_SMOKE_REACTOR
int main() {
  return port_physx_smoke() ? 1 : 0;
}
#endif

// Each reactor owns one independent simulation. Handles are local to that reactor.
namespace {
PxScene *world = nullptr;
std::vector<PxRigidDynamic *> bodies;
}
extern "C" {
__attribute__((export_name("open"))) int openWorld() {
  if (world) return 0;
  gFoundation = PxCreateFoundation(PX_PHYSICS_VERSION, gAllocator, gErrors);
  if (!gFoundation) return 0;
  gPhysics = PxCreatePhysics(PX_PHYSICS_VERSION, *gFoundation, PxTolerancesScale(), false, nullptr);
  if (!gPhysics) return 0;
  gMaterial = gPhysics->createMaterial(0.8f, 0.7f, 0.1f);
  world = makeScene();
  if (!world || !gMaterial) return 0;
  auto *floor = PxCreatePlane(*gPhysics, PxPlane(0, 1, 0, 0), *gMaterial);
  if (!floor) return 0;
  world->addActor(*floor);
  return 1;
}
__attribute__((export_name("box"))) int box(float x, float y, float z, float half) {
  if (!world) return -1;
  auto *actor = PxCreateDynamic(*gPhysics, PxTransform(PxVec3(x, y, z)),
                                PxBoxGeometry(half, half, half), *gMaterial, 10.f);
  if (!actor) return -1;
  world->addActor(*actor);
  bodies.push_back(actor);
  return int(bodies.size()) - 1;
}
__attribute__((export_name("step"))) int advanceWorld(float dt) {
  if (!world) return 0;
  world->simulate(dt);
  return world->fetchResults(true) && !gErrors.count;
}
__attribute__((export_name("coordinate"))) float coordinate(unsigned id, unsigned axis) {
  if (id >= bodies.size() || axis >= 3) return NAN;
  return bodies[id]->getGlobalPose().p[axis];
}
__attribute__((export_name("close"))) void closeWorld() {
  if (!world) return;
  bodies.clear();
  world->release();
  world = nullptr;
  gMaterial->release();
  gPhysics->release();
  gFoundation->release();
}
}
