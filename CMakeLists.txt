# Only the central (left) half talks to the PC/Mac, so the module only runs there.
if(CONFIG_ZMK_AUTO_PC_MODE AND (CONFIG_ZMK_SPLIT_ROLE_CENTRAL OR NOT CONFIG_ZMK_SPLIT))
  target_sources(app PRIVATE src/auto_pc_mode.c)
endif()
