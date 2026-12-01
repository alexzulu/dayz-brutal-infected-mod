#ifdef SERVER

//! Infected "hardness" scales with how long the character has been alive: the longer alive, the
//! less damage the player deals to infected and the more damage the player takes from them.
//! Linear ramp from the _at_spawn values to the _at_peak values over ramp_window_seconds, then held.
//! 1.0 == vanilla.
class BrutalInfected_HardnessByLifetimeConfig
{
  //! Master on/off switch for this feature.
  bool enabled = true;
  //! Ramp duration from spawn (seconds). At/after this, multipliers hold at the _at_peak values (14400 == 4h).
  float ramp_window_seconds = 14400;
  //! Player->infected damage multiplier at spawn (ramp start).
  float damage_dealt_at_spawn = 1.0;
  //! Player->infected damage multiplier for a fully-aged character (ramp end).
  float damage_dealt_at_peak = 0.4;
  //! Infected->player damage multiplier at spawn (ramp start).
  float damage_taken_at_spawn = 1.0;
  //! Infected->player damage multiplier for a fully-aged character (ramp end).
  float damage_taken_at_peak = 2.2;
}

//! Infected notice/aggro players from farther by scaling the engine's per-player vision-range modifier
//! (AITargetCallbacksPlayer.GetMaxVisionRangeModifier). Lifetime-scaled: linear ramp from the _at_spawn
//! value to the _at_peak value over ramp_window_seconds, then held flat. 1.0 == vanilla.
class BrutalInfected_DetectionRadiusConfig
{
  //! Master on/off switch for this feature.
  bool enabled = true;
  //! Vision-range multiplier at spawn (ramp start). 1.0 == vanilla.
  float vision_mult_at_spawn = 1.0;
  //! Vision-range multiplier for a fully-aged character (ramp end).
  float vision_mult_at_peak = 2.0;
  //! Ramp duration from spawn (seconds); held at vision_mult_at_peak after (14400 == 4h).
  float ramp_window_seconds = 14400;
}

//! An infected hit drains a flat percentage of the player's max stamina (per landed hit).
class BrutalInfected_StaminaDrainOnHitConfig
{
  //! Master on/off switch for this feature.
  bool enabled = true;
  //! Stamina drained per infected hit, as a percentage of max stamina (0..100).
  float drain_percent = 18;
}

//! Infected hear player movement (run/walk/step) noise from farther by scaling the footstep-noise
//! strength the engine feeds to AI (NoiseAIEvaluate.GetNoiseMultiplier). 1.0 == vanilla.
class BrutalInfected_MovementReactionConfig
{
  //! Master on/off switch for this feature.
  bool enabled = true;
  //! Movement-noise strength multiplier (2.0 == twice as loud to infected).
  float coefficient = 2.0;
}

//! Weaken block: a facing block no longer fully protects from an infected hit. The player still takes shock
//! (so a cornered blocking player passes out) plus a small amount of health (so the block is not absolute).
//! Vanilla block otherwise unchanged (equipment wear / no cut). Shock must out-pace shock regen (~5/s) to
//! matter. All values ramp _at_spawn -> _at_peak over ramp_window_seconds. 0 == vanilla (full block).
//! At the defaults a fully-aged character under sustained infected melee (several zombies, ~1 hit/s) withstands
//! ~20 blocked hits before shock knocks them out; with sparse hits shock regen can keep them conscious.
class BrutalInfected_WeakenBlockConfig
{
  //! Master on/off switch for this feature.
  bool enabled = true;
  //! Shock through a facing block per infected hit at spawn (ramp start).
  float shock_at_spawn = 0.0;
  //! Shock through a facing block per infected hit for a fully-aged character (ramp end).
  float shock_at_peak = 8.0;
  //! Health through a facing block per infected hit at spawn (ramp start).
  float hp_at_spawn = 0.0;
  //! Health through a facing block per infected hit for a fully-aged character (ramp end).
  float hp_at_peak = 1.5;
  //! Ramp duration from spawn (seconds); held at the _at_peak values after (14400 == 4h).
  float ramp_window_seconds = 14400;
}

//! Can open doors: a chasing infected opens a simple closed building door standing between it and its
//! player target (raycast -> door index -> OpenDoor), so a player can't hide behind a shut door. Locked
//! doors and player-built gates are left alone (vanilla CanDoorBeOpened check).
class BrutalInfected_CanOpenDoorsConfig
{
  //! Master on/off switch for this feature.
  bool enabled = true;
  //! Per-check chance (%) to open the blocking door; rolled each check tick (~1s) while not calm. Note each
  //! nearby infected rolls independently, so a pack opens a shared door noticeably faster than a lone one.
  float chance = 8;
}

//! High attack (anti-cheese): a player perched on a low obstacle (car, container, low ledge) just out of reach
//! is no longer safe. When a chasing infected is right below a visible, elevated player, it runs its standard
//! vanilla attack toward the player (ignoring the height), and the attack's hit frame lands vanilla melee
//! damage. No real climb / custom command (server-only safe); the "hit players on obstacles" idea comes from
//! the community PvZmoD mod, driven here through the vanilla attack command so the animation plays.
class BrutalInfected_HighAttackConfig
{
  //! Master on/off switch for this feature.
  bool enabled = true;
  //! Player must be at least this much higher than the infected (m) to count as perched (below = vanilla combat).
  float min_height = 0.6;
  //! ...and no higher than this (m), so a rooftop out of reach is excluded.
  float max_height = 2.5;
  //! Max horizontal distance infected->player (m). The distance fed to the vanilla attack picker is clamped to
  //! the up-attack range, so the attack is still chosen even when the real gap is a bit larger.
  float reach = 1.9;
  //! Only reach veterans: the target's current-life playtime must be >= this (seconds). Fresh spawns below it
  //! stay safe on a low obstacle. 0 = always apply. (3600 == 1h.)
  float min_lifetime_seconds = 3600;
}

//! Infected melee damages a vehicle's replaceable parts, not its irreparable body (vanilla deals none - the
//! vehicle is a NONALIGNABLE melee target). Each hit damages ONE random target from a single pool: attachments
//! and glass (any "window" zone) driven to ruin, other body zones (Engine/FuelTank/Chassis/...) floored at
//! builtin_floor_percent so they stay repairable. Radiator excluded (its loss ruins the engine). Glass is not
//! prioritised but takes x glass_damage_multiplier when struck. Each landing hit plays the vanilla crash sound.
//! All damage reversible by repair/replace. Ref: fresh car + 6 infected -> disabled in ~4 min (scales with part count/condition).
class BrutalInfected_DamageVehiclePartsConfig
{
  //! Master on/off switch for this feature.
  bool enabled = true;
  //! Damage per hit, % of the target's max health.
  float damage_percent = 3.0;
  //! Multiplier applied when the random hit lands on glass (glass breaks faster; not prioritised). At 1.2 glass
  //! ruins in 100/(damage_percent*1.2) hits vs 100/damage_percent for other ruinable parts, i.e. ~17% faster.
  float glass_damage_multiplier = 1.2;
  //! Min health (% of max) a body zone is never damaged below (stays repairable). Attachments/glass ignore it.
  float builtin_floor_percent = 20.0;
}

//! Root mod configuration, read from JSON under the server -profiles dir. Each field is one independently
//! switchable feature, living directly at the config root.
class BrutalInfected_Config
{
  //! Directory (under the server -profiles dir) holding the config file.
  static const string DIR  = "$profile:brutal-infected";
  //! Full path of the JSON config file.
  static const string FILE = "$profile:brutal-infected/config.json";
  //! Loaded singleton; null until Load() runs.
  static ref BrutalInfected_Config s_Data;

  ref BrutalInfected_HardnessByLifetimeConfig zombie_hardness_by_lifetime = new BrutalInfected_HardnessByLifetimeConfig();
  ref BrutalInfected_DetectionRadiusConfig increase_detection_radius = new BrutalInfected_DetectionRadiusConfig();
  ref BrutalInfected_StaminaDrainOnHitConfig stamina_drain_on_hit = new BrutalInfected_StaminaDrainOnHitConfig();
  ref BrutalInfected_MovementReactionConfig increase_reaction_to_movement = new BrutalInfected_MovementReactionConfig();
  ref BrutalInfected_WeakenBlockConfig weaken_block = new BrutalInfected_WeakenBlockConfig();
  ref BrutalInfected_CanOpenDoorsConfig can_open_doors = new BrutalInfected_CanOpenDoorsConfig();
  ref BrutalInfected_HighAttackConfig high_attack = new BrutalInfected_HighAttackConfig();
  ref BrutalInfected_DamageVehiclePartsConfig damage_vehicle_parts = new BrutalInfected_DamageVehiclePartsConfig();

  //! Returns the loaded config, loading it on first access.
  static BrutalInfected_Config Get()
  {
    if (!s_Data)
      Load();

    return s_Data;
  }

  //! (Re)loads config - writes defaults if the file is missing, keeps defaults on a parse error.
  static void Load()
  {
    s_Data = new BrutalInfected_Config();
    MakeDirectory(DIR);

    string err;
    if (!FileExist(FILE))
    {
      if (!JsonFileLoader<BrutalInfected_Config>.SaveFile(FILE, s_Data, err))
        ErrorEx("BrutalInfected: cannot write default config: " + err);

      return;
    }

    // pre-seed with a defaults instance - the JSON serializer overlays ONLY the keys present in the file
    // and leaves the rest at these class defaults.
    BrutalInfected_Config loaded = new BrutalInfected_Config();
    if (JsonFileLoader<BrutalInfected_Config>.LoadFile(FILE, loaded, err))
    {
      s_Data = loaded;

      // self-healing - re-save the merged structure so fields added in a newer mod version get written
      // into an older on-disk config (missing keys load as class defaults; existing values are preserved)
      if (!JsonFileLoader<BrutalInfected_Config>.SaveFile(FILE, s_Data, err))
        ErrorEx("BrutalInfected: cannot rewrite config after load: " + err);
    }
    else
      ErrorEx("BrutalInfected: cannot read config, keeping defaults: " + err);
  }
}

#endif
