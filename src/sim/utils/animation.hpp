// written by bastiaan konings schuiling 2008 - 2014
// this work is public domain. the code is undocumented, scruffy, untested, and should generally not
// be used for anything important. i do not offer support, so don't ask. to be used for inspiration
// :)

#ifndef _HPP_ANIMATION
#define _HPP_ANIMATION

#include "animationextensions/animationextension.hpp"
#include "defines.hpp"
#include "scene/scene3d/node.hpp"
#include "utils/xmlloader.hpp"
#include "utils/movementhistory.hpp"
#include <functional>

namespace blunted {

struct CompareCharacterStrings {
  bool operator()(const char* a, const char* b) const { return std::strcmp(a, b) < 0; }
};

struct KeyFrame {
  Quaternion orientation;
  Vector3 position;
};

// One node's keys: (frame, key) pairs sorted by frame, one per frame. A flat vector, not a
// std::map: 32 B per key instead of a ~80 B tree node.
using KeyFrameList = std::vector<std::pair<int, KeyFrame>>;

struct WeighedKey {
  KeyFrame keyFrame;
  float influence;  // [0..1]
  int frame;
};

struct NodeAnimation {
  std::string nodeName;
  KeyFrameList animation;  // (frame, key), sorted by frame, one key per frame
};

enum e_Foot { e_Foot_Left, e_Foot_Right };

struct BiasedOffset {
  BiasedOffset() {
    bias = 0.0f;
    isRelative = false;
  }
  float bias;  // 0 .. 1
  Quaternion orientation;
  bool isRelative;
};

static std::map<std::string, BiasedOffset> emptyOffsets;

// MovementHistoryEntry / MovementHistory now live in movementhistory.hpp,
// together with the cross-thread safe buffer that owns them.
using MovementHistoryEntry = blunted::MovementHistoryEntry;
using MovementHistory = std::vector<blunted::MovementHistoryEntry>;

// usage
//
// rules:
//   - first node inserted (by using SetKeyFrame) should be root node of the animated object (for
//   optimization purposes)

class Animation {
public:
  Animation();
  Animation(const Animation& src);  // attention! this does not deep copy extensions!
  virtual ~Animation();

  void DirtyCache();  // hee hee

  int GetFrameCount() const;
  int GetEffectiveFrameCount() const { return GetFrameCount() - 1; }

  bool GetKeyFrame(const std::string& nodeName, int frame, Quaternion& orientation, Vector3& position,
                   bool getOrientation = true, bool getPosition = true) const;
  void SetKeyFrame(const std::string& nodeName, int frame, const Quaternion& orientation,
                   const Vector3& position = Vector3(0, 0, 0));
  void DeleteKeyFrame(const std::string& nodeName, int frame);
  void GetInterpolatedValues(const KeyFrameList& animation, int frame,
                             Quaternion& orientation, Vector3& position, bool getOrientation = true,
                             bool getPosition = true) const;
  void ConvertToStartFacingForwardIfIdle();
  void Invert();
  void Apply(const std::map<const std::string, boost::intrusive_ptr<Node>>& nodeMap, int frame,
             int timeOffset_ms = 0, bool smooth = true, float smoothFactor = 1.0f,
             /*const std::shared_ptr<Animation> previousAnimation, int smoothFrames, */
             const Vector3& basePos = Vector3(0), radian baseRot = 0,
             std::map<std::string, BiasedOffset>& offsets = emptyOffsets,
             MovementHistory* movementHistory = 0, int timeDiff_ms = 10, bool noPos = false,
             bool updateSpatial = true);
  void Shift(int fromFrame, int offset);

  // Keys can be released once a clip is prepared and are rebuilt by `reload` on the first key read. `reload` fills the
  // released nodes' key lists exactly as the load did (PES clips rebuild from their motion's text).
  using KeyReloader = std::function<void(const std::vector<NodeAnimation*>& nodes)>;
  void SetKeyReloader(KeyReloader reload);
  // Caches every derived value from the keys, then drops the keys. A copy of a released clip is released too.
  void ReleaseKeys();

  // returns end position - start position
  Vector3 GetTranslation() const;
  Vector3 GetIncomingMovement() const;
  float GetIncomingVelocity() const;
  Vector3 GetOutgoingMovement() const;
  Vector3 GetRangedOutgoingMovement() const;
  Vector3 GetOutgoingDirection() const;
  Vector3 GetIncomingBodyDirection() const;
  Vector3 GetOutgoingBodyDirection() const;
  float GetOutgoingVelocity() const;
  radian GetOutgoingAngle() const;
  radian GetIncomingBodyAngle() const;
  radian GetOutgoingBodyAngle() const;
  e_Foot GetCurrentFoot() const { return currentFoot; }
  e_Foot GetOutgoingFoot() const;

  void Reset();
  void LoadData(std::vector<std::vector<std::string>>& file);
  void Load(const std::string& filename);
  // The same .anim text, built in memory (clips converted from the user's PES
  // install at match start, docs/re/pes-re-contact-port.md stage A).
  void LoadText(const std::string& clipName, const std::string& text);
  void Save(const std::string& filename);
  void Mirror();
  std::string GetName() const;
  void SetName(const std::string& name) { this->name = name; }

  void AddExtension(const std::string& name, std::shared_ptr<AnimationExtension> extension);
  std::shared_ptr<AnimationExtension> GetExtension(const std::string& name);

  const std::string& GetVariable(const char* name) const;
  void SetVariable(const std::string& name, const std::string& value);
  // The clip's <type> as the selector enum, resolved once at load: the
  // per-tick selection compares this instead of the type string.
  int GetAnimFunctionType() const { return cache_AnimFunctionType; }
   const std::string& GetAnimType() const { return cache_AnimType; }
  std::shared_ptr<XMLTree> GetCustomData();

  // quick edit hax
  void Hax();

  std::vector<NodeAnimation*>& GetNodeAnimations() { return nodeAnimations; }
  std::map<std::string, std::shared_ptr<AnimationExtension>>& GetExtensions() { return extensions; }

protected:
  std::vector<NodeAnimation*> nodeAnimations;
  // Keys released by ReleaseKeys come back through keyReloader before the first key read (EnsureKeys).
  KeyReloader keyReloader;
  mutable bool keysReleased = false;
  void EnsureKeys() const;
  int frameCount;
  std::string name;

  std::map<std::string, std::shared_ptr<AnimationExtension>> extensions;

  void LoadLines(const std::string& clipName, std::vector<std::string>& file);
  std::shared_ptr<XMLTree> customData;
  std::map<const char*, std::string, CompareCharacterStrings> variableCache;

  // this hack only applies to humanoids
  // it's which foot is moving first in this anim
  e_Foot currentFoot;

  mutable bool cache_translation_dirty;
  mutable Vector3 cache_translation;
  mutable bool cache_incomingMovement_dirty;
  mutable Vector3 cache_incomingMovement;
  mutable bool cache_incomingVelocity_dirty;
  mutable float cache_incomingVelocity;
  mutable bool cache_outgoingDirection_dirty;
  mutable Vector3 cache_outgoingDirection;
  mutable bool cache_outgoingMovement_dirty;
  mutable Vector3 cache_outgoingMovement;
  mutable bool cache_rangedOutgoingMovement_dirty;
  mutable Vector3 cache_rangedOutgoingMovement;
  mutable bool cache_outgoingVelocity_dirty;
  mutable float cache_outgoingVelocity;
  mutable bool cache_angle_dirty;
  mutable radian cache_angle;
  mutable bool cache_incomingBodyAngle_dirty;
  mutable radian cache_incomingBodyAngle;
  mutable bool cache_outgoingBodyAngle_dirty;
  mutable radian cache_outgoingBodyAngle;
  mutable bool cache_incomingBodyDirection_dirty;
  mutable Vector3 cache_incomingBodyDirection;
  mutable bool cache_outgoingBodyDirection_dirty;
  mutable Vector3 cache_outgoingBodyDirection;

  // ponytail: int so this header does not need the selector enum; the value
  // is the e_FunctionType of the clip's <type> (gamedefines.hpp).
  int cache_AnimFunctionType = 0;  // e_FunctionType_None
   std::string cache_AnimType;
};

}  // namespace blunted

#endif
