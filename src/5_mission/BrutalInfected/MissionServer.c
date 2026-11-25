#ifdef SERVER

//! BrutalInfected server entry point - loads config on mission init so the JSON exists in $profile.
modded class MissionServer
{
  override void OnInit()
  {
    super.OnInit();
    BrutalInfected_Config.Load();
  }
}

#endif
