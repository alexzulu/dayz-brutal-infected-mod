// BrutalInfected - server-only mod, loaded via -serverMod=. Never shipped to clients.
// No client assets (models/textures/sounds/particles/ui) are declared or referenced.

class CfgMods
{
  class BrutalInfected
  {
    type = "servermod";
    name = "BrutalInfected";
    dependencies[] = {"game", "world", "mission"};

    class defs
    {
      class gameScriptModule
      {
        value = "";
        files[] = {"brutal-infected/src/3_game"};
      };

      class worldScriptModule
      {
        value = "";
        files[] = {"brutal-infected/src/4_world"};
      };

      class missionScriptModule
      {
        value = "";
        files[] = {"brutal-infected/src/5_mission"};
      };
    };
  };
};

class CfgPatches
{
  class BrutalInfected
  {
    units[] = {};
    weapons[] = {};
    requiredAddons[] = {"DZ_Data", "DZ_Characters", "DZ_Scripts"};
  };
};

// Static CfgAIBehaviours knobs. These params are read once by the engine at AI-type init with no
// script setter and no runtime config-write API, so a config patch is the only lever: not in the
// $profile JSON (unlike every other feature). Toggle = add/remove the block; change = rebuild.
//
// increase_reaction_to_gunfire: infected hear gunshots from farther. Doubles the vanilla per-class
//   rangeShotMax (NoiseSystemParams). Base covers inheriting subclasses; the five that override
//   their own value are doubled explicitly.
// increase_scream_call_radius: an alerted infected gathers neighbours from a wider radius. Doubles
//   the periodic alert-noise strength (NoiseMakeAlert). Base only - covers common infected; the
//   special subtypes (soldier/hunter/priest/...) keep their vanilla values.
class CfgAIBehaviours
{
  class Infected
  {
    class NoiseSystemParams { rangeShotMax = 330; }; // vanilla rangeShotMax=110
    class BehaviourHLZombie
    {
      class SlotAlerted
      {
        class BehaviourZombieAlerted
        {
          class NoiseMakeAlert { strength = 80; }; // vanilla 40
        };
      };
    };
  };
  class InfectedMale: Infected {};
  class InfectedFemale: Infected {};
  class InfectedMSoldier: InfectedMale
  {
    class NoiseSystemParams: NoiseSystemParams { rangeShotMax = 330; }; // vanilla 110
  };
  class InfectedMParamedic: InfectedMale
  {
    class NoiseSystemParams: NoiseSystemParams { rangeShotMax = 315; }; // vanilla 105
  };
  class InfectedFParamedic: InfectedFemale
  {
    class NoiseSystemParams: NoiseSystemParams { rangeShotMax = 525; }; // vanilla 175
  };
  class InfectedMHunter: InfectedMale
  {
    class NoiseSystemParams: NoiseSystemParams { rangeShotMax = 330; }; // vanilla 110
  };
  class InfectedPriest: InfectedMale
  {
    class NoiseSystemParams: NoiseSystemParams { rangeShotMax = 270; }; // vanilla 90
  };
};
