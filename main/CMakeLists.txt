set(src_files "main.c")

if(CONFIG_CSI_DEVICE_ROLE_TX)
    list(APPEND src_files "transmitter.c")
else()
    list(APPEND src_files "csi_acquisition.c"
                          "csi_processing.c"
                          "detection_logic.c"
                          "led_control.c")
endif()

idf_component_register(SRCS "${src_files}" INCLUDE_DIRS ".")
