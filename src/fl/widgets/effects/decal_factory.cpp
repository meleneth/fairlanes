#include "fl/widgets/ftxui_color.hpp"
#include "fl/presentation/palette.hpp"
#include "fl/widgets/effects/decal.hpp"

#include "fl/widgets/effects/archetype_decal.hpp"
#include <memory>

#include "fl/widgets/effects/blood_bloom.hpp"
#include "fl/widgets/effects/flame_wave_animation.hpp"
#include "fl/widgets/effects/frost_crack.hpp"
#include "fl/widgets/effects/hitpoint_number.hpp"
#include "fl/widgets/effects/holy_nova.hpp"
#include "fl/widgets/effects/poison_cloud.hpp"
#include "fl/widgets/effects/rocks_fall.hpp"
#include "fl/widgets/effects/shock.hpp"
#include "fl/widgets/effects/starfire.hpp"
#include "fl/widgets/effects/void_ripple.hpp"

namespace fl::widgets::effects {

std::shared_ptr<const DecalAnimation> make_decal_animation(DecalAnimationKind kind, int width,
                                                           int height, DecalConfig config) {
  switch (kind) {
  case DecalAnimationKind::FlameWave:
    return std::make_shared<FlameWaveAnimation>(width, height, config);
  case DecalAnimationKind::Shock: return std::make_shared<Shock>(width, height, config);
  case DecalAnimationKind::RocksFall: return std::make_shared<RocksFall>(width, height, config);
  case DecalAnimationKind::PoisonCloud: return std::make_shared<PoisonCloud>(width, height, config);
  case DecalAnimationKind::HolyNova: return std::make_shared<HolyNova>(width, height, config);
  case DecalAnimationKind::BloodBloom: return std::make_shared<BloodBloom>(width, height, config);
  case DecalAnimationKind::FrostCrack: return std::make_shared<FrostCrack>(width, height, config);
  case DecalAnimationKind::VoidRipple: return std::make_shared<VoidRipple>(width, height, config);
  case DecalAnimationKind::Starfire: return std::make_shared<Starfire>(width, height, config);
  case DecalAnimationKind::HitpointNumber:
    return std::make_shared<HitpointNumber>(
        width, height, fl::widgets::terminal_color(config.color.value_or(fl::presentation::RgbColor{255, 255, 255})), config.hitpoints, config);
  case DecalAnimationKind::Impact:
  case DecalAnimationKind::Slash:
  case DecalAnimationKind::Bite:
  case DecalAnimationKind::Projectile:
  case DecalAnimationKind::Sweep:
  case DecalAnimationKind::Burst:
  case DecalAnimationKind::Beam:
  case DecalAnimationKind::Heal:
  case DecalAnimationKind::Cleanse:
  case DecalAnimationKind::Glitch:
  case DecalAnimationKind::Aura:
  case DecalAnimationKind::Field:
  case DecalAnimationKind::Observe:
    return std::make_shared<ArchetypeDecal>(kind, width, height, config);
  }

  return std::make_shared<FlameWaveAnimation>(width, height, config);
}

} // namespace fl::widgets::effects
