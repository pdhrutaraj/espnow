idf_component_register(SRCS "lcdtest.c"
                    INCLUDE_DIRS "."
		    
		        REQUIRES
        lvgl
        esp_lcd
        esp_timer
        driver

		    )
