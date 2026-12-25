LOCAL_PATH := $(call my-dir)
include $(CLEAR_VARS)
LOCAL_MODULE := RainUI
LOCAL_CPPFLAGS := -std=c++17 -O2 -DIMGUI_IMPL_OPENGL_ES3 -DRAIN_NATIVE -D_LIBCPP_DISABLE_AVAILABILITY
LOCAL_CPPFLAGS += -ffunction-sections -fdata-sections
LOCAL_LDFLAGS := -Wl,--gc-sections
LOCAL_C_INCLUDES := $(LOCAL_PATH)/include $(LOCAL_PATH)/include/Android_Graphics $(LOCAL_PATH)/include/Android_my_imgui $(LOCAL_PATH)/include/ImGui $(LOCAL_PATH)/include/ImGui/backends $(LOCAL_PATH)/include/My_Utils $(LOCAL_PATH)/src $(LOCAL_PATH)/third_party/liquidglass
LOCAL_SRC_FILES := src/main.cpp src/Android_Graphics/OpenGLGraphics.cpp src/Android_my_imgui/AndroidImgui.cpp src/Android_my_imgui/my_imgui_impl_android.cpp
LOCAL_SRC_FILES += src/ImGui/imgui.cpp src/ImGui/imgui_draw.cpp src/ImGui/imgui_tables.cpp src/ImGui/imgui_widgets.cpp src/ImGui/backends/imgui_impl_opengl3.cpp src/My_Utils/stb_image.cpp
LOCAL_SRC_FILES += third_party/liquidglass/Context.cpp third_party/liquidglass/Shaders.cpp third_party/liquidglass/GlassPanel.cpp third_party/liquidglass/Runtime.cpp third_party/liquidglass/ColorAdapter.cpp third_party/liquidglass/SpringSim.cpp
LOCAL_LDLIBS := -llog -landroid -lEGL -lGLESv3 -ldl -latomic -lz
include $(BUILD_EXECUTABLE)
