// The camera. Original file: RED\Engine\prog\cam_main.cpp. The class and the names that its
// messages do not have are ours. The functions before 0x0047f160 lie between Bbox.cpp and it, and the ones from
// 0x0047f410 on between it and obj_mstx.cpp; that they belong here is a guess.
//
// FatalError gets the path and the line of the original source, so they are written out here.
#include "../dxdraw/initlib.h"
#include "camera.h"
#include "math3d.h"

#define SOURCE "D:\\Work\\RED\\Engine\\prog\\cam_main.cpp"
#define MODE_FLAGS                                                                                 \
    "\n\tMode flags:\n\t\tm_dampening      %d\n\t\tm_position_lock  %d\n\t\tm_target_lock    %d"   \
    "\n\t\tm_follow         %d\n"

// GLOBAL: SPEL 0x005696f8
// g_cameraArray
T_ARRAY<Camera> g_cameraArray("cameras", "c_camera");

// No code of the program reads the first two.
// GLOBAL: SPEL 0x00569750
Vector3 g_unk0x569750(0.0f, 0.0f, 0.0f);

// GLOBAL: SPEL 0x00569790
Vector3 g_unk0x569790(0.0f, 0.0f, 0.0f);

// GLOBAL: SPEL 0x00569760
Vector3 g_noOffset(0.0f, 0.0f, 0.0f);

// FUNCTION: SPEL 0x0047eb30
void AllocateCameras(int count)
{
    Log("Initing T_ARRAY for cameras.\n");
    g_cameraArray.Allocate(count);
    Log("CAMERA: %d cameras inited.\n", count);
}

// FUNCTION: SPEL 0x0047eb60
int AddCamera()
{
    int camera = g_cameraArray.New();
    Log("Camera %d added. This-pointer = %08X.\n", camera, &g_cameras[camera]);
    return camera;
}

// Its code is not that of the original yet: there the second array calls T_ARRAY::Init as a function.
// It is here because T_ARRAY<Camera>::Allocate and T_ARRAY<Vector3>::New need it.
// FUNCTION: SPEL 0x0047ec20
Camera::Camera()
    : m_followPositions("Follow positions", "D3DVECTOR"), m_followMatrices("Follow orientations", "D3DMATRIX")
{
    m_unk0x00 = -1;
    m_unk0x04 = -1;
    m_position = g_noOffset;
    m_matrix = g_identityMatrix;
    m_target = g_noOffset;
    m_up = g_noOffset;
    m_dampening = 0;
    m_targetDampening = 0;
    m_position_lock = 0;
    m_target_lock = 0;
    m_follow = 0;
    m_isTilting = 1;
    m_unk0x84 = 0;
    m_dampeningFactor = Vector3(1.0f, 1.0f, 1.0f);
    m_targetDampeningFactor = Vector3(1.0f, 1.0f, 1.0f);
    m_lastPosition = g_noOffset;
    m_lastTarget = Vector3(0.0f, 0.0f, 1.0f);
    m_positionLockType = -1;
    m_positionLockOffset = g_noOffset;
    m_targetLockType = -1;
    m_targetLockOffset = g_noOffset;
    m_followType = -1;
    m_followOffset = g_noOffset;
    m_followIndex = 0;
    m_followPositions.Allocate(5);
    m_followMatrices.Allocate(5);
    for (int i = 0; i < 5; i++)
    {
        m_followPositions.New();
        m_followMatrices.New();
    }
}

// FUNCTION: SPEL 0x0047f160
void Camera::SetPosition(Vector3 position)
{
    if (m_position_lock == 1 || m_follow == 1)
        FatalError("%s(%d) : Cannot set position in current camera mode." MODE_FLAGS, SOURCE, 160, m_dampening,
                   m_position_lock, m_target_lock, m_follow);
    m_position = position;
}

// FUNCTION: SPEL 0x0047f1b0
void Camera::SetMatrix(D3DMATRIX matrix)
{
    if (m_position_lock == 1 || m_target_lock == 1 || m_follow == 1)
        FatalError("%s(%d) : Cannot set orientation in current camera mode." MODE_FLAGS, SOURCE, 189, m_dampening,
                   m_position_lock, m_target_lock, m_follow);
    m_matrix = matrix;
}

// FUNCTION: SPEL 0x0047f210
void Camera::SetDampening(Vector3 dampening)
{
    m_dampeningFactor = dampening;
    m_lastPosition = m_position;
    m_dampening = 1;
}

// FUNCTION: SPEL 0x0047f250
void Camera::StopDampening()
{
    m_dampening = 0;
    m_dampeningFactor = Vector3(1.0f, 1.0f, 1.0f);
}

// FUNCTION: SPEL 0x0047f290
void Camera::LockPosition(int objectType, Vector3 offset)
{
    m_positionLockType = objectType;
    m_positionLockOffset = offset;
    m_position_lock = 1;
}

// FUNCTION: SPEL 0x0047f2c0
Vector3 Camera::GetPositionLockOffset()
{
    if (!m_position_lock)
        FatalError("%s(%d) : Cannot get position lock offset in current camera mode." MODE_FLAGS, SOURCE, 329,
                   m_dampening, m_position_lock, m_target_lock, m_follow);
    return m_positionLockOffset;
}

// FUNCTION: SPEL 0x0047f310
void Camera::SetPositionLockOffset(Vector3 offset)
{
    if (!m_position_lock)
        FatalError("%s(%d) : Cannot set position lock offset in current camera mode." MODE_FLAGS, SOURCE, 350,
                   m_dampening, m_position_lock, m_target_lock, m_follow);
    m_positionLockOffset = offset;
}

// FUNCTION: SPEL 0x0047f360
void Camera::UnlockPosition()
{
    m_position_lock = 0;
    m_positionLockType = -1;
    m_positionLockOffset = g_noOffset;
}

// FUNCTION: SPEL 0x0047f390
void Camera::LockTarget(int objectType, Vector3 offset)
{
    m_targetLockType = objectType;
    m_targetLockOffset = offset;
    m_target_lock = 1;
}

// It prints m_targetDampening as m_dampening.
// FUNCTION: SPEL 0x0047f3c0
Vector3 Camera::GetTargetLockOffset()
{
    if (!m_target_lock)
        FatalError("%s(%d) : Cannot get target lock offset in current camera mode." MODE_FLAGS, SOURCE, 385,
                   m_targetDampening, m_position_lock, m_target_lock, m_follow);
    return m_targetLockOffset;
}

// FUNCTION: SPEL 0x0047f410
void Camera::UnlockTarget()
{
    m_target_lock = 0;
    m_targetLockType = -1;
    m_targetLockOffset = g_noOffset;
}

// The comparison needs this stub: the functions that place a camera call two that are not written
// yet.
#pragma auto_inline(off) // else the compiler copies the empty stub into its callers
// STUB: SPEL 0x0047f440
void Camera::Update()
{
}
#pragma auto_inline(on)

// TEMPLATE: SPEL 0x0047fd30
// T_ARRAY<_D3DVECTOR>::New

// TEMPLATE: SPEL 0x0047fdc0
// T_ARRAY<Camera>::Allocate

// SYNTHETIC: SPEL 0x0047ef80
// Camera::~Camera
