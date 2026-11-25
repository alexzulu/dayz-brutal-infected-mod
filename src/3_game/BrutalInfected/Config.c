#ifdef SERVER

//! Infected "hardness" scales with how long the character has been alive: the longer alive, the
//! less damage the player deals to infected and the more damage the player takes from them.
//! Linear ramp from spawn (1.0 / 1.0) to the extremes over ramp_window_seconds, then held.
class BrutalInfected_HardnessByLifetimeConfig
{
  //! Master on/off switch for this feature.
  bool enabled = true;
  //! Ramp duration from spawn (seconds). At/after this, multipliers hold at the extremes (14400 == 4h).
  float ramp_window_seconds = 14400;
  //! Player->infected damage multiplier at the end of the ramp (ramp start is 1.0).
  float damage_dealt_min = 0.4;
  //! Infected->player damage multiplier at the end of the ramp (ramp start is 1.0).
  float damage_taken_max = 2.2;
}

//! Feature-toggle container. Each field is one independently switchable feature.
class BrutalInfected_FeaturesConfig
{
  ref BrutalInfected_HardnessByLifetimeConfig zombie_hardness_by_lifetime = new BrutalInfected_HardnessByLifetimeConfig();
}

//! Root mod configuration, read from JSON under the server -profiles dir.
class BrutalInfected_Config
{
  //! Directory (under the server -profiles dir) holding the config file.
  static const string DIR  = "$profile:brutal-infected";
  //! Full path of the JSON config file.
  static const string FILE = "$profile:brutal-infected/config.json";
  //! Loaded singleton; null until Load() runs.
  static ref BrutalInfected_Config s_Data;

  //! All feature configuration.
  ref BrutalInfected_FeaturesConfig features = new BrutalInfected_FeaturesConfig();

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
