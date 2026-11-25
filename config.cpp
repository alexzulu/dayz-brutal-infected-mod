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
