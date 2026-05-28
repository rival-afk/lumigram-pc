#pragma once

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define LUMIGRAM_PLUGIN_API_VERSION 1

typedef struct {
	const char *plugin_id;
	const char *plugin_version;
	const char *lumigram_version;
	int api_version;
} LumigramPluginInfo;

typedef struct {
	const char *update_name;
	int account;
	const char *json_data;
} LumigramUpdate;

typedef struct {
	const char *message_id;
	int account;
	const char *json_data;
} LumigramMessageEvent;

typedef struct {
	const char *chat_id;
	int account;
} LumigramChatEvent;

typedef bool (*LumigramPluginInitFunc)(const LumigramPluginInfo *info);
typedef bool (*LumigramPluginOnLoadFunc)(void);
typedef bool (*LumigramPluginOnUnloadFunc)(void);
typedef void (*LumigramPluginOnUpdateFunc)(const LumigramUpdate *update);
typedef bool (*LumigramPluginOnMessageFunc)(const LumigramMessageEvent *event);
typedef bool (*LumigramPluginOnChatFunc)(const LumigramChatEvent *event);

typedef struct {
	LumigramPluginInitFunc init;
	LumigramPluginOnLoadFunc on_load;
	LumigramPluginOnUnloadFunc on_unload;
	LumigramPluginOnUpdateFunc on_update;
	LumigramPluginOnMessageFunc on_message;
	LumigramPluginOnMessageFunc on_message_send;
	LumigramPluginOnChatFunc on_chat_open;
	LumigramPluginOnChatFunc on_chat_close;
} LumigramPluginFuncs;

#define LUMIGRAM_PLUGIN_EXPORT __attribute__((visibility("default")))

LUMIGRAM_PLUGIN_EXPORT bool lumigram_plugin_init(const LumigramPluginInfo *info);
LUMIGRAM_PLUGIN_EXPORT bool lumigram_plugin_on_load(void);
LUMIGRAM_PLUGIN_EXPORT bool lumigram_plugin_on_unload(void);
LUMIGRAM_PLUGIN_EXPORT void lumigram_plugin_on_update(const LumigramUpdate *update);
LUMIGRAM_PLUGIN_EXPORT bool lumigram_plugin_on_message(const LumigramMessageEvent *event);
LUMIGRAM_PLUGIN_EXPORT bool lumigram_plugin_on_chat(const LumigramChatEvent *event);

#ifdef __cplusplus
}
#endif
