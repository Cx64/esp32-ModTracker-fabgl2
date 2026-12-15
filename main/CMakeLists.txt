idf_component_register(SRCS "main.cpp"
                            "mod_engine.cpp"
                            "demo_mod.cpp"
                            "skins.cpp"
                            "tracker_ui.cpp"
                       INCLUDE_DIRS "."
                       REQUIRES fabgl
                       PRIV_REQUIRES esp_app_format)
