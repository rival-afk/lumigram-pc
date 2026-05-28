# This file is part of Lumigram Desktop.

add_library(lumigram_plugins OBJECT)
init_non_host_target(lumigram_plugins)
add_library(lumigram::plugins ALIAS lumigram_plugins)

nice_target_sources(lumigram_plugins ${src_loc}
PRIVATE
	plugins/lumigram_plugin_api.h
	plugins/plugin_manager.h
	plugins/plugin_manager.cpp
	plugins/plugin_manifest.h
	plugins/plugin_manifest.cpp
	plugins/permission_manager.h
	plugins/permission_manager.cpp
	plugins/plugin_logger.h
	plugins/plugin_logger.cpp
	plugins/plugin_safe_mode.h
	plugins/plugin_safe_mode.cpp
	plugins/dev_tools.h
	plugins/dev_tools.cpp
	plugins/message_details_box.h
	plugins/message_details_box.cpp
)

target_include_directories(lumigram_plugins PUBLIC ${src_loc})
target_link_libraries(lumigram_plugins PUBLIC
	tdesktop::td_ui
	desktop-app::lib_base
	desktop-app::lib_ui
)
