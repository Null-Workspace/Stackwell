#pragma once

#include <cstddef>
#include <filesystem>
#include <memory>
#include <string>
#include <vector>

#include <stackwell/plugin/plugin_info.hpp>
#include <stackwell/plugin/plugin_api.h>

namespace stackwell
{
    struct PluginPageActionInfo { std::string id, label; };
    struct PluginPageInfo {
        std::string plugin_name, id, title;
        StackwellPluginPageContentFn get_content = nullptr;
        std::vector<PluginPageActionInfo> actions;
        StackwellPluginPageActionFn on_action = nullptr;
    };

    class PluginManager
    {
    public:
        PluginManager();

        ~PluginManager();

        PluginManager(const PluginManager&) = delete;
        PluginManager& operator=(const PluginManager&) = delete;

        PluginManager(PluginManager&&) = delete;
        PluginManager& operator=(PluginManager&&) = delete;

        void load_all(
            const std::filesystem::path& directory,
            const std::string& host_version
        );

        void unload_all();

        const std::vector<PluginInfo>& get_plugins() const;

        std::size_t get_loaded_count() const;
        const std::vector<PluginPageInfo>& get_pages() const;

    private:
        struct LoadedPlugin;
        static int STACKWELL_PLUGIN_CALL register_page(void*, const StackwellPluginPage*);

        bool load_plugin(
            const std::filesystem::path& path,
            const std::string& host_version
        );

        std::vector<PluginInfo> plugins_;
        std::vector<PluginPageInfo> pages_;

        std::vector<std::unique_ptr<LoadedPlugin>> loaded_plugins_;

        bool shutting_down_ = false;
    };
}