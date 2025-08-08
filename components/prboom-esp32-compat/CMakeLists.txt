idf_component_register(SRCS i_main.c i_network.c i_sound.c i_system.c i_video.c esp_lcd_panel_gc9306.c i80_lcd.c sndhw.c dbopl.c memio.c midifile.c mus2mid.c
                       INCLUDE_DIRS include
                       REQUIRES esp_lcd esp_driver_i2s driver spiffs prboom)
