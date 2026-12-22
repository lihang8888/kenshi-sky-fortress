// SPDX-License-Identifier: GPL-3.0-or-later
#define WIN32_LEAN_AND_MEAN
#include <Windows.h>
#include <Debug.h>
#include <core/Functions.h>
#include <kenshi/Globals.h>
#include <kenshi/GameWorld.h>
#include <kenshi/Renderer.h>
#include <kenshi/PlayerInterface.h>
#include <kenshi/CameraClass.h>
#include <kenshi/Building/Building.h>
#include <kenshi/Character.h>
#include <kenshi/CharMovement.h>
#include <kenshi/Animation/AnimationClass.h>
#include <kenshi/util/UtilityT.h>
#include <kenshi/util/hand.h>
#include <ogre/OgreRoot.h>
#include <ogre/OgreFrameListener.h>
#include <ogre/OgreSceneManager.h>
#include <ogre/OgreSceneNode.h>
#include <ogre/OgreMovableObject.h>
#include <ogre/OgreRay.h>
#include "PocketSpaceMath.h"

#include <vector>
#include <set>
#include <string>
#include <sstream>
#include <iomanip>
#include <cstring>
#include <cfloat>
#include <cmath>

namespace
{
    using PocketSpaceMath::Vec3;
    using PocketSpaceMath::Quat;
    using PocketSpaceMath::Aabb;
    using PocketSpaceMath::Frame;
    using PocketSpaceMath::TargetKey;
    using PocketSpaceMath::Mode;

    // ---------------------------------------------------------------------
    // Utilities: safe memory check, logging, QPC timing
    // ---------------------------------------------------------------------
    bool ReadableSpan(const void* address, size_t bytes)
    {
        if (!address || !bytes) return false;
        MEMORY_BASIC_INFORMATION mbi;
        const unsigned char* cur = static_cast<const unsigned char*>(address);
        size_t left = bytes;
        while (left > 0)
        {
            if (!VirtualQuery(cur, &mbi, sizeof(mbi))) return false;
            if (mbi.State != MEM_COMMIT) return false;
            if (mbi.Protect & (PAGE_GUARD | PAGE_NOACCESS)) return false;
            const unsigned long allow = PAGE_READONLY | PAGE_READWRITE | PAGE_WRITECOPY |
                PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;
            if (!(mbi.Protect & allow)) return false;
            const size_t avail = static_cast<size_t>(
                (static_cast<const unsigned char*>(mbi.BaseAddress) + mbi.RegionSize) - cur);
            if (!avail) return false;
            const size_t step = avail < left ? avail : left;
            cur += step;
            left -= step;
        }
        return true;
    }

    bool MatchesBytes(intptr_t address, const unsigned char* expected, size_t count)
    {
        return ReadableSpan(reinterpret_cast<const void*>(address), count) &&
            std::memcmp(reinterpret_cast<const void*>(address), expected, count) == 0;
    }

    TargetKey KeyOf(const hand& h)
    {
        return TargetKey(h.container, h.containerSerial, h.index, h.serial);
    }

    Vec3 ToVec3(const Ogre::Vector3& v)
    {
        return Vec3(static_cast<double>(v.x), static_cast<double>(v.y), static_cast<double>(v.z));
    }

    Ogre::Vector3 ToOgre3(const Vec3& v)
    {
        return Ogre::Vector3(static_cast<float>(v.x), static_cast<float>(v.y), static_cast<float>(v.z));
    }

    Quat ToQuat(const Ogre::Quaternion& q)
    {
        return Quat(static_cast<double>(q.w), static_cast<double>(q.x),
            static_cast<double>(q.y), static_cast<double>(q.z));
    }

    Ogre::Quaternion ToOgreQuat(const Quat& q)
    {
        return Ogre::Quaternion(static_cast<float>(q.w), static_cast<float>(q.x),
            static_cast<float>(q.y), static_cast<float>(q.z));
    }

    std::string g_logPath;

    void InitLogPath()
    {
        HMODULE mod = NULL;
        if (!GetModuleHandleExW(
            GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCWSTR>(&InitLogPath), &mod))
            return;
        wchar_t path[MAX_PATH];
        const DWORD len = GetModuleFileNameW(mod, path, MAX_PATH);
        if (len == 0 || len >= MAX_PATH) return;
        wchar_t* slash = std::wcsrchr(path, L'\\');
        if (!slash) return;
        ++slash;
        if (wcscpy_s(slash, MAX_PATH - (slash - path), L"pocket-poc.txt") != 0) return;
        char utf8[MAX_PATH * 3];
        const int n = WideCharToMultiByte(CP_UTF8, 0, path, -1, utf8, sizeof(utf8), NULL, NULL);
        if (n > 0) g_logPath = utf8;
    }

    void LogLine(const std::string& line)
    {
        DebugLog(line.c_str());
        if (g_logPath.empty()) return;
        HANDLE f = CreateFileA(g_logPath.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ,
            NULL, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
        if (f == INVALID_HANDLE_VALUE) return;
        const std::string msg = line + "\r\n";
        DWORD written = 0;
        WriteFile(f, msg.data(), static_cast<DWORD>(msg.size()), &written, NULL);
        CloseHandle(f);
    }

    // ---------------------------------------------------------------------
    // Native layouts matching Kenshi Steam 1.0.65 (verified in FloatingBaseMovementLab)
    // ---------------------------------------------------------------------
    struct NativePhysHitItem
    {
        hand object;
        int group;
        float distance;
    };
    typedef char CheckNativePhysHitItemSize[(sizeof(NativePhysHitItem) == 40) ? 1 : -1];

    struct NativeLektorPhysHit
    {
        void* vtable;
        unsigned int count;
        unsigned int maxSize;
        NativePhysHitItem* stuff;
    };

    // ---------------------------------------------------------------------
    // POC state (owned exclusively by main/render thread)
    // ---------------------------------------------------------------------
    struct ShiftedNodeRecord
    {
        Ogre::SceneNode* node;
        Ogre::Node* parent;
        Ogre::Vector3 savedLocalPos;
        Ogre::Quaternion savedLocalOri;
        bool isStatic;
        bool parentIsRoot;
    };

    struct PerfStats
    {
        double sumUs, maxUs;
        unsigned long count;
        PerfStats() : sumUs(0.0), maxUs(0.0), count(0) {}
        void reset() { sumUs = 0.0; maxUs = 0.0; count = 0; }
        void add(double us)
        {
            sumUs += us;
            if (us > maxUs) maxUs = us;
            ++count;
        }
        double avg() const { return count ? (sumUs / static_cast<double>(count)) : 0.0; }
    };

    bool g_pocActive = false;
    Mode g_pocMode = PocketSpaceMath::MODE_STATIC_OFFSET;
    double g_pocElapsed = 0.0;
    Vec3 g_pocketAnchor;
    Aabb g_pocketBounds;
    Frame g_frame;

    std::vector<hand> g_buildingHands;
    std::vector<hand> g_crewHands;
    std::set<TargetKey> g_pocketKeys;
    std::set<TargetKey> g_crewKeys;

    std::vector<ShiftedNodeRecord> g_shiftedNodes;
    std::set<Ogre::Node*> g_shiftedNodeSet;
    Vec3 g_shiftRelativeOrigin;
    bool g_hasShiftOrigin = false;
    Ogre::SceneManager* g_shiftScene = NULL;

    bool g_listenerRegistered = false;
    DWORD g_lastF9Tick = 0;
    DWORD g_lastF10Tick = 0;
    DWORD g_lastReportTick = 0;
    LARGE_INTEGER g_qpcFreq;

    // Telemetry counters
    PerfStats g_shiftPerf, g_restorePerf;
    unsigned long g_lastNodesShifted = 0;
    unsigned long g_lastStaticNodes = 0;
    unsigned long g_lastInstancedSeen = 0;
    unsigned long g_uiMapped = 0;
    unsigned long g_onScreenForced = 0;
    unsigned long g_boxMapped = 0;
    unsigned long g_rayHits = 0;
    unsigned long g_originChanges = 0;

    // Thread-local recursion/context guards
    static __declspec(thread) int g_inPocketOnScreen = 0;
    static __declspec(thread) int g_inMouseScan = 0;
    struct ScopedFlag
    {
        int& counter;
        explicit ScopedFlag(int& c) : counter(c) { ++counter; }
        ~ScopedFlag() { if (counter > 0) --counter; }
    private:
        ScopedFlag(const ScopedFlag&);
        ScopedFlag& operator=(const ScopedFlag&);
    };

    // Original function pointers
    typedef bool (__fastcall *FrameRenderingQueuedFn)(void*, const Ogre::FrameEvent*);
    typedef bool (__fastcall *WorldToScreenRelFn)(UtilityT*, const Ogre::Vector3*, float*, float*);
    typedef bool (__fastcall *UpdateOnScreenCheckFn)(Character*);
    typedef float (__fastcall *GetSqDistFromCamFn)(const PlayerInterface*, const Ogre::Vector3*);
    typedef bool (__fastcall *CamIsVisibleVecFn)(const CameraClass*, const Ogre::Vector3*);
    typedef bool (__fastcall *CamIsVisibleRadiusFn)(const CameraClass*, const Ogre::Vector3*, float);
    typedef bool (__fastcall *SelectionBoxContainsFn)(SelectionBox*, const Ogre::Vector3*, const Ogre::Vector3*, float);
    typedef void (__fastcall *MouseScanFn)(PlayerInterface*);
    typedef void (__fastcall *MouseTraceAllFn)(NativeLektorPhysHit*, unsigned int);
    typedef void (__fastcall *TraceAllFn)(NativeLektorPhysHit*, const Ogre::Vector3*, const Ogre::Vector3*, unsigned int);
    typedef void (__fastcall *RayTraceFn)(physHit*, const Ogre::Ray*, unsigned int);

    FrameRenderingQueuedFn g_frameQueuedOriginal = NULL;
    WorldToScreenRelFn g_worldToScreenOriginal = NULL;
    UpdateOnScreenCheckFn g_onScreenOriginal = NULL;
    GetSqDistFromCamFn g_sqDistOriginal = NULL;
    CamIsVisibleVecFn g_camVisVecOriginal = NULL;
    CamIsVisibleRadiusFn g_camVisRadOriginal = NULL;
    SelectionBoxContainsFn g_selBoxOriginal = NULL;
    MouseScanFn g_mouseScanOriginal = NULL;
    MouseTraceAllFn g_mouseTraceAllOriginal = NULL;
    TraceAllFn g_traceAllFn = NULL;
    RayTraceFn g_rayTraceOriginal = NULL;

    bool g_hooksReady = false;

    double ElapsedUs(const LARGE_INTEGER& t0, const LARGE_INTEGER& t1)
    {
        if (g_qpcFreq.QuadPart <= 0) return 0.0;
        return static_cast<double>(t1.QuadPart - t0.QuadPart) * 1000000.0 /
            static_cast<double>(g_qpcFreq.QuadPart);
    }

    // ---------------------------------------------------------------------
    // Restore / Shift Ogre SceneNodes strictly around rendering boundary
    // ---------------------------------------------------------------------
    void RestoreShiftedNodes()
    {
        if (g_shiftedNodes.empty()) return;
        LARGE_INTEGER t0, t1;
        QueryPerformanceCounter(&t0);

        Renderer* rend = (ou && ou->render) ? static_cast<Renderer*>(ou->render) : NULL;
        Ogre::SceneManager* scene = rend ? rend->getSceneManager() : NULL;
        Vec3 curOrigin = g_shiftRelativeOrigin;
        if (scene && scene == g_shiftScene)
        {
            curOrigin = ToVec3(scene->getRelativeOrigin());
            if (g_hasShiftOrigin && (curOrigin - g_shiftRelativeOrigin).lengthSq() > 1e-6)
                ++g_originChanges;
        }

        for (size_t i = g_shiftedNodes.size(); i > 0; --i)
        {
            const ShiftedNodeRecord& rec = g_shiftedNodes[i - 1];
            if (!ReadableSpan(rec.node, sizeof(Ogre::SceneNode))) continue;
            if (scene && rec.node->getCreator() != scene) continue;

            const Vec3 restored = g_frame.ogreRestoreLocalPos(
                ToVec3(rec.savedLocalPos), g_shiftRelativeOrigin, curOrigin, rec.parentIsRoot);
            rec.node->setPosition(ToOgre3(restored));
            rec.node->setOrientation(rec.savedLocalOri);
            if (rec.isStatic && scene) scene->notifyStaticDirty(rec.node);
        }

        g_shiftedNodes.clear();
        g_shiftedNodeSet.clear();
        g_hasShiftOrigin = false;
        g_shiftScene = NULL;

        QueryPerformanceCounter(&t1);
        g_restorePerf.add(ElapsedUs(t0, t1));
    }

    void ClearPocCapture()
    {
        RestoreShiftedNodes();
        g_pocActive = false;
        g_pocElapsed = 0.0;
        g_buildingHands.clear();
        g_crewHands.clear();
        g_pocketKeys.clear();
        g_crewKeys.clear();
        g_pocketBounds = Aabb();
    }

    void CapturePocTargets()
    {
        ClearPocCapture();
        if (!ou || !ou->player) return;

        Building* anchorBld = ou->player->selectedObject.getBuilding();
        Ogre::Vector3 centerPos = ou->getCameraCenter();
        if (anchorBld && ReadableSpan(anchorBld, sizeof(Building)) && !anchorBld->isDestroyed())
        {
            centerPos = anchorBld->pos;
        }
        else
        {
            // Fall back to any player character's position
            const lektor<Character*>& chars = ou->player->getAllPlayerCharacters();
            for (unsigned int i = 0; i < chars.size(); ++i)
            {
                if (chars[i] && ReadableSpan(chars[i], sizeof(Character)))
                {
                    centerPos = chars[i]->pos;
                    break;
                }
            }
        }

        g_pocketAnchor = ToVec3(centerPos);
        g_pocketBounds = Aabb();
        g_pocketBounds.expand(g_pocketAnchor, 50.0);

        lektor<RootObject*> foundBuildings;
        ou->getObjectsWithinBox(foundBuildings, centerPos,
            Ogre::Vector3(650.0f, 380.0f, 650.0f), Ogre::Quaternion::IDENTITY, BUILDING, 2048, NULL);

        for (unsigned int i = 0; i < foundBuildings.size(); ++i)
        {
            Building* b = foundBuildings[i] ? foundBuildings[i]->getHandle().getBuilding() : NULL;
            if (!b || !ReadableSpan(b, sizeof(Building)) || b->isDestroyed()) continue;
            // Filter strictly inside [-650..+650] XZ and [-120..+380] Y around anchor
            const Vec3 bp = ToVec3(b->pos);
            if (std::fabs(bp.x - g_pocketAnchor.x) > 650.0 ||
                std::fabs(bp.z - g_pocketAnchor.z) > 650.0 ||
                bp.y < g_pocketAnchor.y - 120.0 || bp.y > g_pocketAnchor.y + 380.0)
                continue;

            const hand bh = b->getHandle();
            const TargetKey bk = KeyOf(bh);
            if (g_pocketKeys.insert(bk).second)
            {
                g_buildingHands.push_back(bh);
                g_pocketBounds.expand(bp, 40.0);
            }
        }

        const lektor<Character*>& chars = ou->player->getAllPlayerCharacters();
        for (unsigned int i = 0; i < chars.size(); ++i)
        {
            Character* ch = chars[i];
            if (!ch || !ReadableSpan(ch, sizeof(Character))) continue;
            const Vec3 cp = ToVec3(ch->pos);
            if (std::fabs(cp.x - g_pocketAnchor.x) > 650.0 ||
                std::fabs(cp.z - g_pocketAnchor.z) > 650.0 ||
                cp.y < g_pocketAnchor.y - 120.0 || cp.y > g_pocketAnchor.y + 380.0)
                continue;
            const hand chH = ch->getHandle();
            const TargetKey ck = KeyOf(chH);
            g_pocketKeys.insert(ck);
            if (g_crewKeys.insert(ck).second)
            {
                g_crewHands.push_back(chH);
                g_pocketBounds.expand(cp, 25.0);
            }
        }

        g_pocActive = !g_buildingHands.empty() || !g_crewHands.empty();
        g_pocElapsed = 0.0;
        g_frame = PocketSpaceMath::ComputeModeFrame(g_pocMode, g_pocketAnchor, g_pocketBounds, 0.0);

        std::ostringstream oss;
        oss << "POCKET_POC_CAPTURE active=" << (g_pocActive ? 1 : 0)
            << " mode=" << static_cast<int>(g_pocMode)
            << " buildings=" << g_buildingHands.size()
            << " crew=" << g_crewHands.size()
            << " anchor=(" << g_pocketAnchor.x << "," << g_pocketAnchor.y << "," << g_pocketAnchor.z << ")";
        LogLine(oss.str());
    }

    void ShiftNodeToVisual(Ogre::SceneManager* scene, Ogre::SceneNode* rootNode,
        Ogre::SceneNode* node, const Vec3& relOrigin, unsigned long& staticCount, unsigned long& instCount)
    {
        if (!node || !ReadableSpan(node, sizeof(Ogre::SceneNode))) return;
        if (node->getCreator() != scene) return;
        if (g_shiftedNodeSet.find(node) != g_shiftedNodeSet.end()) return;
        if (PocketSpaceMath::HasShiftedAncestor(static_cast<Ogre::Node*>(node), g_shiftedNodeSet)) return;

        // Inspect attached movable objects for InstancedEntity telemetry
        const size_t numAtt = node->numAttachedObjects();
        for (size_t ai = 0; ai < numAtt; ++ai)
        {
            Ogre::MovableObject* obj = node->getAttachedObject(ai);
            if (obj && ReadableSpan(obj, sizeof(void*)) && obj->getMovableType() == "InstancedEntity")
                ++instCount;
        }

        ShiftedNodeRecord rec;
        rec.node = node;
        rec.parent = node->getParent();
        rec.savedLocalPos = node->getPosition();
        rec.savedLocalOri = node->getOrientation();
        rec.isStatic = node->isStatic();
        rec.parentIsRoot = (rec.parent == NULL || rec.parent == rootNode);

        // Derived position in Ogre render-origin coordinates
        const Ogre::Vector3 derivedPosOgre = node->_getDerivedPositionUpdated();
        const Ogre::Quaternion derivedOriOgre = node->_getDerivedOrientationUpdated();
        const Vec3 wantedDerived = g_frame.ogreWorldToVisualDerived(ToVec3(derivedPosOgre), relOrigin);
        const Quat wantedWorldOri = g_frame.toVisualQuat(ToQuat(derivedOriOgre));

        if (rec.parent && rec.parent != rootNode)
        {
            const Ogre::Vector3 localPos = rec.parent->convertWorldToLocalPosition(ToOgre3(wantedDerived));
            const Ogre::Quaternion localOri = node->getInheritOrientation()
                ? rec.parent->convertWorldToLocalOrientation(ToOgreQuat(wantedWorldOri))
                : ToOgreQuat(wantedWorldOri);
            node->setPosition(localPos);
            node->setOrientation(localOri);
        }
        else
        {
            node->setPosition(ToOgre3(wantedDerived));
            node->setOrientation(ToOgreQuat(wantedWorldOri));
        }

        if (rec.isStatic)
        {
            scene->notifyStaticDirty(node);
            ++staticCount;
        }
        g_shiftedNodes.push_back(rec);
        g_shiftedNodeSet.insert(node);
    }

    class PocketFrameListener : public Ogre::FrameListener
    {
    public:
        virtual bool frameStarted(const Ogre::FrameEvent& evt)
        {
            (void)evt;
            if (!g_pocActive || !ou || !ou->render) return true;
            Renderer* rend = (ou && ou->render) ? static_cast<Renderer*>(ou->render) : NULL;
            Ogre::SceneManager* scene = rend ? rend->getSceneManager() : NULL;
            if (!scene) return true;

            // Defensive restore if anything remained from an aborted frame
            if (!g_shiftedNodes.empty()) RestoreShiftedNodes();

            LARGE_INTEGER t0, t1;
            QueryPerformanceCounter(&t0);

            Ogre::SceneNode* rootNode = rend->getRootSceneNode();
            const Vec3 relOrigin = ToVec3(scene->getRelativeOrigin());
            g_shiftRelativeOrigin = relOrigin;
            g_hasShiftOrigin = true;
            g_shiftScene = scene;

            unsigned long staticCount = 0;
            unsigned long instCount = 0;

            for (size_t i = 0; i < g_buildingHands.size(); ++i)
            {
                Building* b = g_buildingHands[i].getBuilding();
                if (!b || !ReadableSpan(b, sizeof(Building)) || b->isDestroyed()) continue;
                ShiftNodeToVisual(scene, rootNode, b->rootNode, relOrigin, staticCount, instCount);
            }

            for (size_t i = 0; i < g_crewHands.size(); ++i)
            {
                Character* ch = g_crewHands[i].getCharacter();
                if (!ch || !ReadableSpan(ch, sizeof(Character))) continue;
                CharMovement* mov = ch->getMovement();
                AnimationClass* anim = mov ? mov->animation : NULL;
                if (!anim || !ReadableSpan(anim, sizeof(AnimationClassBase))) continue;
                ShiftNodeToVisual(scene, rootNode, anim->node, relOrigin, staticCount, instCount);
            }

            g_lastNodesShifted = static_cast<unsigned long>(g_shiftedNodes.size());
            g_lastStaticNodes = staticCount;
            g_lastInstancedSeen = instCount;

            QueryPerformanceCounter(&t1);
            g_shiftPerf.add(ElapsedUs(t0, t1));
            return true;
        }
    };

    PocketFrameListener g_frameListener;

    void PollHotkeysAndReport(float frameDt)
    {
        const DWORD now = GetTickCount();
        const bool ctrl = (GetAsyncKeyState(VK_CONTROL) & 0x8000) != 0;
        const bool shift = (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0;

        if (ctrl && shift && (GetAsyncKeyState(VK_F9) & 0x8000) != 0)
        {
            if (now - g_lastF9Tick > 400)
            {
                g_lastF9Tick = now;
                if (g_pocActive)
                {
                    ClearPocCapture();
                    LogLine("POCKET_POC_DISABLED by hotkey");
                }
                else
                {
                    CapturePocTargets();
                }
            }
        }

        if (ctrl && shift && (GetAsyncKeyState(VK_F10) & 0x8000) != 0)
        {
            if (now - g_lastF10Tick > 400)
            {
                g_lastF10Tick = now;
                int nextMode = static_cast<int>(g_pocMode) + 1;
                if (nextMode > static_cast<int>(PocketSpaceMath::MODE_DISTANT_5000))
                    nextMode = static_cast<int>(PocketSpaceMath::MODE_STATIC_OFFSET);
                g_pocMode = static_cast<Mode>(nextMode);
                std::ostringstream oss;
                oss << "POCKET_POC_MODE mode=" << static_cast<int>(g_pocMode);
                LogLine(oss.str());
            }
        }

        if (g_pocActive && ou && !ou->isPaused() && frameDt > 0.0f && frameDt < 0.5f)
            g_pocElapsed += static_cast<double>(frameDt);

        if (g_pocActive)
            g_frame = PocketSpaceMath::ComputeModeFrame(g_pocMode, g_pocketAnchor, g_pocketBounds, g_pocElapsed);

        if (g_pocActive && (now - g_lastReportTick >= 2000))
        {
            g_lastReportTick = now;
            std::ostringstream oss;
            oss << std::fixed << std::setprecision(2)
                << "POCKET_POC_TELEMETRY mode=" << static_cast<int>(g_pocMode)
                << " buildings=" << g_buildingHands.size()
                << " crew=" << g_crewHands.size()
                << " nodesShifted=" << g_lastNodesShifted
                << " staticNodes=" << g_lastStaticNodes
                << " instancedSeen=" << g_lastInstancedSeen
                << " avgShiftUs=" << g_shiftPerf.avg()
                << " maxShiftUs=" << g_shiftPerf.maxUs
                << " avgRestoreUs=" << g_restorePerf.avg()
                << " maxRestoreUs=" << g_restorePerf.maxUs
                << " uiMapped=" << g_uiMapped
                << " onScreenForced=" << g_onScreenForced
                << " boxMapped=" << g_boxMapped
                << " rayHits=" << g_rayHits
                << " originChanges=" << g_originChanges;
            LogLine(oss.str());
            g_shiftPerf.reset();
            g_restorePerf.reset();
        }
    }

    // ---------------------------------------------------------------------
    // Detour hooks
    // ---------------------------------------------------------------------
    bool __fastcall FrameRenderingQueuedHook(void* self, const Ogre::FrameEvent* evt)
    {
        RestoreShiftedNodes();

        if (!ou || ou->gameResetting || ou->isLoadingFromASaveGame())
        {
            if (g_pocActive) ClearPocCapture();
        }
        else
        {
            Renderer* rend = ou->render ? static_cast<Renderer*>(ou->render) : NULL;
            if (!g_listenerRegistered && rend && rend->getRoot())
            {
                rend->getRoot()->addFrameListener(&g_frameListener);
                g_listenerRegistered = true;
                LogLine("POCKET_POC_LISTENER_REGISTERED");
            }
            const float dt = evt ? evt->timeSinceLastFrame : 0.0f;
            PollHotkeysAndReport(dt);
        }

        return g_frameQueuedOriginal(self, evt);
    }

    bool __fastcall WorldToScreenRelHook(UtilityT* self, const Ogre::Vector3* pos, float* x, float* y)
    {
        if (g_pocActive && pos && g_frame.pocketBounds.contains(ToVec3(*pos)))
        {
            const Ogre::Vector3 mapped = ToOgre3(g_frame.toVisualPoint(ToVec3(*pos)));
            ++g_uiMapped;
            return g_worldToScreenOriginal(self, &mapped, x, y);
        }
        return g_worldToScreenOriginal(self, pos, x, y);
    }

    bool __fastcall UpdateOnScreenCheckHook(Character* self)
    {
        if (g_pocActive && self && ReadableSpan(self, sizeof(RootObjectBase)) &&
            g_crewKeys.find(KeyOf(self->handle)) != g_crewKeys.end())
        {
            ScopedFlag guard(g_inPocketOnScreen);
            ++g_onScreenForced;
            return g_onScreenOriginal(self);
        }
        return g_onScreenOriginal(self);
    }

    float __fastcall GetSqDistFromCamHook(const PlayerInterface* self, const Ogre::Vector3* v)
    {
        if (g_pocActive && v && (g_inPocketOnScreen > 0 || g_frame.pocketBounds.contains(ToVec3(*v))))
        {
            const Ogre::Vector3 mapped = ToOgre3(g_frame.toVisualPoint(ToVec3(*v)));
            return g_sqDistOriginal(self, &mapped);
        }
        return g_sqDistOriginal(self, v);
    }

    bool __fastcall CamIsVisibleVecHook(const CameraClass* self, const Ogre::Vector3* v)
    {
        if (g_pocActive && v && (g_inPocketOnScreen > 0 || g_frame.pocketBounds.contains(ToVec3(*v))))
        {
            const Ogre::Vector3 mapped = ToOgre3(g_frame.toVisualPoint(ToVec3(*v)));
            return g_camVisVecOriginal(self, &mapped);
        }
        return g_camVisVecOriginal(self, v);
    }

    bool __fastcall CamIsVisibleRadiusHook(const CameraClass* self, const Ogre::Vector3* v, float r)
    {
        if (g_pocActive && v && (g_inPocketOnScreen > 0 || g_frame.pocketBounds.contains(ToVec3(*v))))
        {
            const Ogre::Vector3 mapped = ToOgre3(g_frame.toVisualPoint(ToVec3(*v)));
            return g_camVisRadOriginal(self, &mapped, r);
        }
        return g_camVisRadOriginal(self, v, r);
    }

    bool __fastcall SelectionBoxContainsHook(SelectionBox* self, const Ogre::Vector3* a, const Ogre::Vector3* b, float radius)
    {
        if (g_pocActive && a && b &&
            (g_frame.pocketBounds.contains(ToVec3(*a)) || g_frame.pocketBounds.contains(ToVec3(*b))))
        {
            const Ogre::Vector3 ma = ToOgre3(g_frame.toVisualPoint(ToVec3(*a)));
            const Ogre::Vector3 mb = ToOgre3(g_frame.toVisualPoint(ToVec3(*b)));
            ++g_boxMapped;
            return g_selBoxOriginal(self, &ma, &mb, radius);
        }
        return g_selBoxOriginal(self, a, b, radius);
    }

    void __fastcall MouseScanHook(PlayerInterface* self)
    {
        ScopedFlag guard(g_inMouseScan);
        g_mouseScanOriginal(self);
    }

    struct NativePhysHitCloser
    {
        bool operator()(const NativePhysHitItem& a, const NativePhysHitItem& b) const
        {
            return a.distance < b.distance;
        }
    };

    void __fastcall MouseTraceAllHook(NativeLektorPhysHit* result, unsigned int group)
    {
        g_mouseTraceAllOriginal(result, group);
        if (!g_pocActive || !result || !g_traceAllFn) return;

        const Ogre::Ray ray = UtilityT::getMouseRay();
        const Ogre::Vector3 localOrigin = ToOgre3(g_frame.toPocketPoint(ToVec3(ray.getOrigin())));
        const Ogre::Vector3 localDir = ToOgre3(g_frame.toPocketDir(ToVec3(ray.getDirection())));

        const unsigned int beforeCount = result->count;
        g_traceAllFn(result, &localOrigin, &localDir, group);

        if (result->count > beforeCount && result->stuff && result->count <= result->maxSize &&
            ReadableSpan(result->stuff, sizeof(NativePhysHitItem) * result->count))
        {
            unsigned int writeIdx = beforeCount;
            for (unsigned int i = beforeCount; i < result->count; ++i)
            {
                if (g_pocketKeys.find(KeyOf(result->stuff[i].object)) != g_pocketKeys.end())
                {
                    if (writeIdx != i) result->stuff[writeIdx] = result->stuff[i];
                    ++writeIdx;
                    ++g_rayHits;
                }
            }
            result->count = writeIdx;
            if (result->count > 1)
                std::sort(result->stuff, result->stuff + result->count, NativePhysHitCloser());
        }
    }

    void __fastcall RayTraceHook(physHit* hit, const Ogre::Ray* ray, unsigned int group)
    {
        g_rayTraceOriginal(hit, ray, group);
        if (!g_pocActive || g_inMouseScan <= 0 || !hit || !ray) return;

        Ogre::Ray localRay(
            ToOgre3(g_frame.toPocketPoint(ToVec3(ray->getOrigin()))),
            ToOgre3(g_frame.toPocketDir(ToVec3(ray->getDirection())))
        );
        physHit pocketHit(false, true, 0.0f);
        g_rayTraceOriginal(&pocketHit, &localRay, group);
        if (pocketHit.hit && g_pocketKeys.find(KeyOf(pocketHit.hitObject)) != g_pocketKeys.end())
        {
            if (!hit->hit || pocketHit.distance < hit->distance)
            {
                *hit = pocketHit;
                ++g_rayHits;
            }
        }
    }

    // ---------------------------------------------------------------------
    // Steam 1.0.65 signature verification & hook installation
    // ---------------------------------------------------------------------
    template<class Fn>
    bool VerifyAndHook(intptr_t base, unsigned int rva, const unsigned char* sig16,
        void* detour, Fn* origOut, const char* name)
    {
        const intptr_t addr = base + static_cast<intptr_t>(rva);
        if (!MatchesBytes(addr, sig16, 16))
        {
            std::ostringstream oss;
            oss << "POCKET_POC_SIG_MISMATCH name=" << name << " rva=0x" << std::hex << rva;
            LogLine(oss.str());
            return false;
        }
        if (KenshiLib::AddHook(addr, detour, origOut) != KenshiLib::SUCCESS)
        {
            std::ostringstream oss;
            oss << "POCKET_POC_HOOK_FAIL name=" << name << " rva=0x" << std::hex << rva;
            LogLine(oss.str());
            return false;
        }
        return true;
    }

    void InstallPocketPocHooks()
    {
        const intptr_t base = reinterpret_cast<intptr_t>(GetModuleHandleW(NULL));
        if (!base) return;

        static const unsigned char s_frameQueued[16] = {
            0x48, 0x89, 0xE0, 0x55, 0x41, 0x54, 0x41, 0x55,
            0x41, 0x56, 0x41, 0x57, 0x48, 0x8D, 0xA8, 0x38
        };
        // Actual bytes at 0x82AAF0: 48 8b c4 55 41 54 41 55 41 56 41 57 48 8d a8 38
        static const unsigned char s_frameQueuedExact[16] = {
            0x48, 0x8B, 0xC4, 0x55, 0x41, 0x54, 0x41, 0x55,
            0x41, 0x56, 0x41, 0x57, 0x48, 0x8D, 0xA8, 0x38
        };
        static const unsigned char s_worldToScreen[16] = {
            0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x6C,
            0x24, 0x10, 0x48, 0x89, 0x74, 0x24, 0x18, 0x57
        };
        static const unsigned char s_onScreen[16] = {
            0x40, 0x53, 0x41, 0x56, 0x48, 0x83, 0xEC, 0x68,
            0x44, 0x0F, 0xB6, 0xB1, 0xA9, 0x01, 0x00, 0x00
        };
        static const unsigned char s_sqDist[16] = {
            0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74,
            0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x50, 0x48
        };
        static const unsigned char s_camVisVec[16] = {
            0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83,
            0xEC, 0x40, 0x48, 0x8B, 0xF9, 0x48, 0x8B, 0x49
        };
        static const unsigned char s_camVisRad[16] = {
            0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83,
            0xEC, 0x50, 0x48, 0x8B, 0xF9, 0x48, 0x8B, 0x49
        };
        static const unsigned char s_selBox[16] = {
            0x48, 0x89, 0x5C, 0x24, 0x10, 0x57, 0x48, 0x83,
            0xEC, 0x50, 0x49, 0x8B, 0xC0, 0x48, 0x8B, 0xDA
        };
        static const unsigned char s_mouseScan[16] = {
            0x48, 0x8B, 0xC4, 0x55, 0x41, 0x54, 0x41, 0x55,
            0x41, 0x56, 0x41, 0x57, 0x48, 0x8D, 0xA8, 0x28
        };
        static const unsigned char s_mouseTraceAll[16] = {
            0x48, 0x89, 0x5C, 0x24, 0x08, 0x48, 0x89, 0x74,
            0x24, 0x10, 0x57, 0x48, 0x83, 0xEC, 0x50, 0xF3
        };
        static const unsigned char s_rayTrace[16] = {
            0x48, 0x89, 0x6C, 0x24, 0x18, 0x56, 0x48, 0x83,
            0xEC, 0x40, 0x48, 0x8B, 0xE9, 0x48, 0x89, 0x5C
        };
        static const unsigned char s_traceAll[16] = {
            0x48, 0x8B, 0xC4, 0x57, 0x48, 0x81, 0xEC, 0xA0,
            0x00, 0x00, 0x00, 0x48, 0xC7, 0x44, 0x24, 0x40
        };
        (void)s_frameQueued;

        const bool traceOk = MatchesBytes(base + 0x9B28D0, s_traceAll, 16);
        if (traceOk) g_traceAllFn = reinterpret_cast<TraceAllFn>(base + 0x9B28D0);

        const bool ok1 = VerifyAndHook(base, 0x82AAF0, s_frameQueuedExact, &FrameRenderingQueuedHook, &g_frameQueuedOriginal, "frameRenderingQueued");
        const bool ok2 = VerifyAndHook(base, 0x9B12C0, s_worldToScreen, &WorldToScreenRelHook, &g_worldToScreenOriginal, "worldToScreenRel");
        const bool ok3 = VerifyAndHook(base, 0x5C94D0, s_onScreen, &UpdateOnScreenCheckHook, &g_onScreenOriginal, "updateOnScreenCheck");
        const bool ok4 = VerifyAndHook(base, 0x7F1E80, s_sqDist, &GetSqDistFromCamHook, &g_sqDistOriginal, "getSquaredDistanceFromCamera");
        const bool ok5 = VerifyAndHook(base, 0x6AEEF0, s_camVisVec, &CamIsVisibleVecHook, &g_camVisVecOriginal, "CameraClass::isVisible(v)");
        const bool ok6 = VerifyAndHook(base, 0x6AEF90, s_camVisRad, &CamIsVisibleRadiusHook, &g_camVisRadOriginal, "CameraClass::isVisible(v,r)");
        const bool ok7 = VerifyAndHook(base, 0x7F1A30, s_selBox, &SelectionBoxContainsHook, &g_selBoxOriginal, "SelectionBox::contains");
        const bool ok8 = VerifyAndHook(base, 0x7FF6B0, s_mouseScan, &MouseScanHook, &g_mouseScanOriginal, "PlayerInterface::mouseScan");
        const bool ok9 = VerifyAndHook(base, 0x9B2A40, s_mouseTraceAll, &MouseTraceAllHook, &g_mouseTraceAllOriginal, "UtilityT::mouseTraceAll");
        const bool ok10 = VerifyAndHook(base, 0x9B6490, s_rayTrace, &RayTraceHook, &g_rayTraceOriginal, "UtilityT::rayTrace");

        g_hooksReady = traceOk && ok1 && ok2 && ok3 && ok4 && ok5 && ok6 && ok7 && ok8 && ok9 && ok10;

        std::ostringstream oss;
        oss << "POCKET_POC_LOADED ready=" << (g_hooksReady ? 1 : 0)
            << " traceAll=" << (traceOk ? 1 : 0)
            << " frameQueued=" << (ok1 ? 1 : 0)
            << " ui=" << (ok2 ? 1 : 0)
            << " onScreen=" << (ok3 ? 1 : 0)
            << " sqDist=" << (ok4 ? 1 : 0)
            << " camVis=" << ((ok5 && ok6) ? 1 : 0)
            << " selBox=" << (ok7 ? 1 : 0)
            << " mouse=" << ((ok8 && ok9 && ok10) ? 1 : 0);
        LogLine(oss.str());
    }
}

__declspec(dllexport) void startPlugin()
{
    QueryPerformanceFrequency(&g_qpcFreq);
    InitLogPath();
    LogLine("POCKET_POC_START Steam_1.0.65_Target");
    InstallPocketPocHooks();
}
