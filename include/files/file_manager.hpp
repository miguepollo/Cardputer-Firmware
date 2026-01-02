/*
 * Cardputer ADV - File Manager
 * Gestión de archivos en SD card
 */

#ifndef FILE_MANAGER_HPP
#define FILE_MANAGER_HPP

#include <string>
#include <vector>
#include "esp_err.h"

namespace files {

// Tipos de archivos
enum class FileType : uint8_t {
    UNKNOWN,
    FILE,
    DIRECTORY,
    CONFIG,
    IMAGE,
    TEXT,
    BINARY
};

// Información de un archivo/directorio
struct FileInfo {
    std::string name;
    std::string path;
    FileType type;
    size_t size;
    uint32_t modified_time;

    bool is_dir() const { return type == FileType::DIRECTORY; }
    bool is_file() const { return type != FileType::DIRECTORY; }
};

// Resultado de operaciones
enum class FileResult : uint8_t {
    SUCCESS,
    ERROR_NOT_FOUND,
    ERROR_NO_SPACE,
    ERROR_PERMISSION,
    ERROR_IO,
    ERROR_NOT_INITIALIZED
};

// Estado del File Manager
enum class FileManagerState : uint8_t {
    NOT_MOUNTED,
    MOUNTED,
    ERROR
};

// Singleton File Manager
class FileManager {
public:
    static FileManager& getInstance() {
        static FileManager instance;
        return instance;
    }

    // No copiable
    FileManager(const FileManager&) = delete;
    FileManager& operator=(const FileManager&) = delete;

    // Inicialización
    bool init();
    void deinit();

    // Estado
    FileManagerState getState() const { return state_; }
    bool isMounted() const { return state_ == FileManagerState::MOUNTED; }
    const char* getMountPoint() const { return mount_point_; }
    uint64_t getTotalSpace() const { return total_space_; }
    uint64_t getUsedSpace() const { return used_space_; }
    uint64_t getFreeSpace() const { return total_space_ - used_space_; }

    // Navegación
    bool setCurrentPath(const std::string& path);
    const std::string& getCurrentPath() const { return current_path_; }
    std::string getParentPath() const;

    // Listado
    std::vector<FileInfo> listDirectory(const std::string& path = "");
    std::vector<FileInfo> listCurrentDirectory() { return listDirectory(current_path_); }

    // Operaciones de archivos
    FileResult createFile(const std::string& name, const std::string& content = "");
    FileResult createDirectory(const std::string& name);
    FileResult deleteFile(const std::string& path);
    FileResult deleteDirectory(const std::string& path);
    FileResult rename(const std::string& old_path, const std::string& new_name);
    FileResult copy(const std::string& src, const std::string& dst);
    FileResult move(const std::string& src, const std::string& dst);

    // Lectura/Escritura
    std::string readFile(const std::string& path);
    FileResult writeFile(const std::string& path, const std::string& content);
    FileResult appendFile(const std::string& path, const std::string& content);

    // Utilidades
    bool exists(const std::string& path);
    FileInfo getFileInfo(const std::string& path);
    FileType getFileType(const std::string& path);
    std::string getFileExtension(const std::string& path);
    std::string formatSize(size_t bytes) const;

    // Formateo
    FileResult formatCard();

    // Rutas especiales
    std::string getConfigPath() const;
    std::string getIconsPath() const;
    std::string getIRPath() const;
    std::string getWordlistsPath() const;

private:
    FileManager() = default;
    ~FileManager() = default;

    void updateSpaceInfo();
    void createDirectoryStructure();
    FileType detectFileType(const std::string& name, const std::string& extension);

    FileManagerState state_ = FileManagerState::NOT_MOUNTED;
    char mount_point_[32] = "/sd";
    std::string current_path_ = "/sd";

    uint64_t total_space_ = 0;
    uint64_t used_space_ = 0;
    bool initialized_ = false;
};

} // namespace files

#endif // FILE_MANAGER_HPP
