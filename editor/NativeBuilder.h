#pragma once

#include <deki-editor/BundledToolchain.h>
#include <deki-editor/IconsTabler.h>
#include <deki-editor/Localization.h>

#include <deki-editor/build/ExecutableCMakeGen.h>
#include <deki-editor/build/FirmwareBuilderBase.h>
#include "NativeToolchain.h"
#include <map>
#include <string>
#include <thread>

namespace DekiEditor
{

/// Builds standalone desktop executables with CMake and the system C++
/// compiler. The CMakeLists.txt (the engine, SDL3 and the game sources) is
/// CMakeGen::GenerateExecutableCMakeLists with SDL3 added. NativeToolchain
/// finds the compiler and runs the commands.
class NativeBuilder : public FirmwareBuilderBase
{
public:
    NativeBuilder();
    ~NativeBuilder() override;

    // Core operations
    void Build(const std::string& projectPath, BuildOutputCallback outputCallback = nullptr,
               BuildProgressCallback progressCallback = nullptr) override;
    // Deploy runs what was built on this machine, so there are no deploy
    // targets and the UI shows no selector.
    bool SupportsDeploy() const override { return true; }
    const char* GetDeployLabel() const override { return "Run"; }
    void Deploy(const std::string& projectPath, const std::string& deployTargetId,
                BuildOutputCallback outputCallback = nullptr,
                BuildProgressCallback progressCallback = nullptr) override;
    void Clean(const std::string& projectPath, BuildOutputCallback outputCallback = nullptr,
               BuildProgressCallback progressCallback = nullptr) override;

    // Toolchain
    bool IsToolchainInstalled() const override;
    std::string GetToolchainStatus() const override;
    // Reports the system compilers and CMake.
    std::vector<ToolchainComponent> GetToolchainComponents() const override;

    // Build file generation
    bool GenerateBuildFiles(const std::string& projectPath, const PlatformConfig& config,
                            const std::vector<std::string>& packageDefines) override;

    // Identity
    const char* GetName() const override { return "Native (Desktop)"; }
    // Shown in the platform editor's framework picker. Each backend describes
    // itself, so the editor needs no list of known backends.
    const char* GetIcon() const override { return ICON_TI_DEVICE_DESKTOP; }
    const char* GetDescription() const override
    {
        return TrMark("Run your project on this desktop, through the SDL3 simulator");
    }

    std::string GetFrameworkId() const override { return "native"; }
    // The deepest seen: a package's objects, under build/CMakeFiles/DekiGame.dir/...; CMake shortens longer ones itself
    size_t LongestBuildPath(const std::string& projectPath) const override { return projectPath.size() + 145; }
    // Seen to build under a folder named in Greek on a Western Windows,
    // with the editor's own compiler, which its download makes read any
    // path. An editor built from source uses the compiler it was built
    // with, which may not.
    bool BuildsInAnyFolder() const override
    {
#ifdef _WIN32
        return DekiEditor::HasBundledToolchain();
#else
        return true;
#endif
    }
    // DeployPartitions copies this beside the executable as flash/.
    std::string GetBootPayloadDirectory(const std::string& projectPath) const override
    {
        return GetBuildDirectory(projectPath) + "/spiffs_data";
    }
    std::string GetBuildDirectory(const std::string& projectPath) const override;

    // Platform editor UI
    std::unique_ptr<IPlatformEditorUI> CreateEditorUI(const PlatformConfig& config) const override;

protected:
    NativeToolchain m_Toolchain;

    // A third-party library the active packages declared for this build,
    // resolved by PrepareNativeDependencies(): either a prebuilt archive
    // unpacked under <project>/generated/deps (cmakeDir set) or a source
    // build at release-<version> from git.
    struct ResolvedNativeDependency
    {
        std::string version;
        std::string git;
        std::string cmakeDir;    // absolute, holds <Name>Config.cmake; empty = build from source
        std::string includeDir;  // absolute public headers of the prebuilt
    };
    std::map<std::string, ResolvedNativeDependency> m_NativeDeps;

    // Which prebuilt archive of a native dependency this build can use; null
    // for none, so every dependency is built from source.
    virtual const char* PrebuiltKey() const;
    bool PrepareNativeDependencies(const std::string& projectPath, BuildOutputCallback outputCallback);
    // SDL3 as the shared generator takes a library, from m_NativeDeps.
    CMakeGen::ExecutableLibrary Sdl3Library() const;

private:
    // Run on the build thread.
    void DoBuild(const std::string& projectPath, BuildOutputCallback outputCallback,
                 BuildProgressCallback progressCallback);
    void DoClean(const std::string& projectPath, BuildOutputCallback outputCallback,
                 BuildProgressCallback progressCallback);

    // Build file generation helpers
    bool DeployPartitions(const std::string& projectPath, const std::string& buildDir,
                          BuildOutputCallback outputCallback);
    bool GenerateCMakeLists(const std::string& projectPath, const std::string& buildDir, const PlatformConfig& config,
                            const std::vector<std::string>& packageDefines);
};

}  // namespace DekiEditor
